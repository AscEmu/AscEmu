/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace visibility
{
    //////////////////////////////////////////////////////////////////////////////////////////
    /// A table "guid -> set of guids" that several threads may use at the same time.
    ///
    /// The keys are spread over parts and every part has its own lock, so two threads only
    /// wait for each other when their keys fall into the same part. No function hands out a
    /// reference into the table: a caller gets a copy of a set, or the answer of one change.
    //////////////////////////////////////////////////////////////////////////////////////////
    class GuidSetTable
    {
    public:
        /// adds value to the set of key, false when it was in it already
        bool insert(std::uint64_t key, std::uint64_t value)
        {
            Part& part = partOf(key);
            std::lock_guard<std::mutex> guard(part.mutex);
            return part.sets[key].insert(value).second;
        }

        /// takes value out of the set of key (an empty set is dropped), false when it was not in it
        bool erase(std::uint64_t key, std::uint64_t value)
        {
            Part& part = partOf(key);
            std::lock_guard<std::mutex> guard(part.mutex);

            const auto itr = part.sets.find(key);
            if (itr == part.sets.end() || itr->second.erase(value) == 0)
                return false;

            if (itr->second.empty())
                part.sets.erase(itr);

            return true;
        }

        /// appends the set of key to out
        void copyTo(std::uint64_t key, std::vector<std::uint64_t>& out) const
        {
            const Part& part = partOf(key);
            std::lock_guard<std::mutex> guard(part.mutex);

            const auto itr = part.sets.find(key);
            if (itr == part.sets.end())
                return;

            out.reserve(out.size() + itr->second.size());
            for (const std::uint64_t value : itr->second)
                out.push_back(value);
        }

        /// appends the set of key to out and drops the key, false when there was no such key
        bool take(std::uint64_t key, std::vector<std::uint64_t>& out)
        {
            Part& part = partOf(key);
            std::lock_guard<std::mutex> guard(part.mutex);

            const auto itr = part.sets.find(key);
            if (itr == part.sets.end())
                return false;

            out.reserve(out.size() + itr->second.size());
            for (const std::uint64_t value : itr->second)
                out.push_back(value);

            part.sets.erase(itr);
            return true;
        }

        /// the number of keys and of values in all sets, for the memory report
        void count(std::size_t& keys, std::size_t& values) const
        {
            keys = 0;
            values = 0;

            for (const Part& part : m_parts)
            {
                std::lock_guard<std::mutex> guard(part.mutex);
                keys += part.sets.size();
                for (const auto& [key, set] : part.sets)
                    values += set.size();
            }
        }

    private:
        static constexpr std::size_t PartBits = 6;
        static constexpr std::size_t PartCount = std::size_t{ 1 } << PartBits;

        struct alignas(64) Part
        {
            mutable std::mutex mutex;
            std::unordered_map<std::uint64_t, std::unordered_set<std::uint64_t>> sets;
        };

        // the low bits of a guid count up, the high bits are its type: mix them first
        static std::size_t indexOf(std::uint64_t key) noexcept
        {
            return static_cast<std::size_t>((key * 0x9E3779B97F4A7C15ull) >> (64 - PartBits));
        }

        Part& partOf(std::uint64_t key) noexcept { return m_parts[indexOf(key)]; }
        const Part& partOf(std::uint64_t key) const noexcept { return m_parts[indexOf(key)]; }

        std::array<Part, PartCount> m_parts{};
    };
} /// namespace visibility
