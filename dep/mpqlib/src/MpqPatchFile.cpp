/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "mpqlib/MpqPatchFile.hpp"

#include "hashes/md5.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <optional>
#include <type_traits>

namespace mpqlib
{
    namespace
    {
        using Md5Digest = std::array<uint8_t, 16>;

        constexpr uint32_t PATCH_SIGNATURE = 0x48435450;    // 'PTCH'
        constexpr uint32_t MD5_SIGNATURE = 0x5F35444D;      // 'MD5_'
        constexpr uint32_t XFRM_SIGNATURE = 0x4D524658;     // 'XFRM'
        constexpr uint32_t PATCH_TYPE_COPY = 0x59504F43;    // 'COPY'
        constexpr uint32_t PATCH_TYPE_DIFF = 0x30445342;    // 'BSD0'
        constexpr uint64_t DIFF_SIGNATURE = 0x3034464649445342; // 'BSDIFF40'

        // a client file is far smaller, a larger size comes from a damaged patch
        constexpr uint64_t MAX_CONTENT_SIZE = 512ull * 1024 * 1024;

        // Hands out the values of a byte range in order and refuses to go past its end.
        class ByteReader
        {
        public:
            explicit ByteReader(std::span<const uint8_t> data) : m_data(data) {}

            template <typename T>
            bool read(T& value)
            {
                static_assert(std::is_trivially_copyable_v<T>);
                if (m_data.size() < sizeof(T))
                    return false;

                std::memcpy(&value, m_data.data(), sizeof(T));
                m_data = m_data.subspan(sizeof(T));
                return true;
            }

            bool take(uint64_t size, std::span<const uint8_t>& part)
            {
                if (m_data.size() < size)
                    return false;

                part = m_data.first(static_cast<size_t>(size));
                m_data = m_data.subspan(static_cast<size_t>(size));
                return true;
            }

            std::span<const uint8_t> rest() const { return m_data; }

        private:
            std::span<const uint8_t> m_data;
        };

        struct PatchHeader
        {
            uint32_t patchSize = 0;     // the whole patch with an unpacked difference
            uint32_t sizeBefore = 0;
            uint32_t sizeAfter = 0;
            Md5Digest md5Before{};
            Md5Digest md5After{};
            uint32_t type = 0;
        };

        Md5Digest md5Of(std::span<const uint8_t> data)
        {
            MD5_CTX context;
            Md5Digest digest{};
            MD5_Init(&context);
            MD5_Update(&context, data.data(), static_cast<unsigned long>(data.size()));
            MD5_Final(digest.data(), &context);
            return digest;
        }

        bool readHeader(ByteReader& reader, PatchHeader& header)
        {
            uint32_t signature = 0;
            uint32_t blockSize = 0;

            if (!reader.read(signature) || signature != PATCH_SIGNATURE)
                return false;
            if (!reader.read(header.patchSize) || !reader.read(header.sizeBefore) || !reader.read(header.sizeAfter))
                return false;
            if (!reader.read(signature) || signature != MD5_SIGNATURE || !reader.read(blockSize))
                return false;
            if (!reader.read(header.md5Before) || !reader.read(header.md5After))
                return false;

            return reader.read(signature) && signature == XFRM_SIGNATURE && reader.read(blockSize) && reader.read(header.type);
        }

        // Runs of zeros are packed: a byte below 0x80 stands for that many zeros
        // plus one, any other byte is followed by its low bits plus one bytes.
        std::optional<std::vector<uint8_t>> unpackZeroRuns(std::span<const uint8_t> packed)
        {
            ByteReader reader(packed);
            uint32_t size = 0;
            if (!reader.read(size) || size > MAX_CONTENT_SIZE)
                return std::nullopt;

            std::vector<uint8_t> unpacked;
            unpacked.reserve(size);

            uint8_t control = 0;
            while (unpacked.size() < size && reader.read(control))
            {
                const size_t count = (control & 0x7Fu) + 1u;
                if (control & 0x80u)
                {
                    std::span<const uint8_t> bytes;
                    if (!reader.take(count, bytes))
                        return std::nullopt;
                    unpacked.insert(unpacked.end(), bytes.begin(), bytes.end());
                }
                else
                {
                    unpacked.resize(unpacked.size() + count, 0);
                }
            }

            // zeros at the end may be left out
            unpacked.resize(size, 0);
            return unpacked;
        }

        std::optional<std::vector<uint8_t>> applyDifference(std::span<const uint8_t> difference, std::span<const uint8_t> before, uint32_t sizeAfter)
        {
            ByteReader reader(difference);
            uint64_t signature = 0;
            uint64_t controlSize = 0;
            uint64_t changeSize = 0;
            uint64_t newSize = 0;
            if (!reader.read(signature) || signature != DIFF_SIGNATURE)
                return std::nullopt;
            if (!reader.read(controlSize) || !reader.read(changeSize) || !reader.read(newSize) || newSize != sizeAfter)
                return std::nullopt;

            std::span<const uint8_t> controlPart;
            std::span<const uint8_t> changePart;
            if (!reader.take(controlSize, controlPart) || !reader.take(changeSize, changePart))
                return std::nullopt;

            ByteReader controls(controlPart);
            ByteReader changes(changePart);
            ByteReader additions(reader.rest());

            std::vector<uint8_t> after;
            after.reserve(sizeAfter);

            int64_t oldPosition = 0;
            const auto oldSize = static_cast<int64_t>(before.size());

            while (after.size() < sizeAfter)
            {
                uint32_t changeCount = 0;
                uint32_t additionCount = 0;
                uint32_t oldStep = 0;
                if (!controls.read(changeCount) || !controls.read(additionCount) || !controls.read(oldStep))
                    return std::nullopt;

                std::span<const uint8_t> changed;
                std::span<const uint8_t> added;
                if (!changes.take(changeCount, changed) || !additions.take(additionCount, added))
                    return std::nullopt;
                if (after.size() + changed.size() + added.size() > sizeAfter)
                    return std::nullopt;

                // bytes that differ from the old version by the stored amount
                for (const uint8_t change : changed)
                {
                    const uint8_t old = oldPosition >= 0 && oldPosition < oldSize ? before[static_cast<size_t>(oldPosition)] : uint8_t{ 0 };
                    after.push_back(static_cast<uint8_t>(change + old));
                    ++oldPosition;
                }

                after.insert(after.end(), added.begin(), added.end());

                // the highest bit marks a step backwards
                if (oldStep & 0x80000000u)
                    oldPosition -= static_cast<int64_t>(oldStep & 0x7FFFFFFFu);
                else
                    oldPosition += static_cast<int64_t>(oldStep);
            }

            return after;
        }
    }

    bool applyPatchFile(std::span<const uint8_t> patch, std::vector<uint8_t>& content)
    {
        ByteReader reader(patch);
        PatchHeader header;
        if (!readHeader(reader, header) || header.sizeAfter > MAX_CONTENT_SIZE)
            return false;

        if (content.size() != header.sizeBefore || md5Of(content) != header.md5Before)
            return false;

        std::vector<uint8_t> after;
        if (header.type == PATCH_TYPE_COPY)
        {
            std::span<const uint8_t> bytes;
            if (!reader.take(header.sizeAfter, bytes))
                return false;
            after.assign(bytes.begin(), bytes.end());
        }
        else if (header.type == PATCH_TYPE_DIFF)
        {
            std::span<const uint8_t> difference = reader.rest();
            std::optional<std::vector<uint8_t>> unpacked;

            // a patch smaller than its header says has its zeros packed
            if (header.patchSize > patch.size())
            {
                unpacked = unpackZeroRuns(difference);
                if (!unpacked)
                    return false;
                difference = *unpacked;
            }

            auto result = applyDifference(difference, content, header.sizeAfter);
            if (!result)
                return false;
            after = std::move(*result);
        }
        else
        {
            return false;
        }

        if (md5Of(after) != header.md5After)
            return false;

        content = std::move(after);
        return true;
    }
}
