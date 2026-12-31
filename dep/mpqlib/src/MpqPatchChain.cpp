/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#include "mpqlib/MpqPatchChain.hpp"
#include "mpqlib/MpqPatchFile.hpp"

#include <cstdio>
#include <unordered_set>

namespace mpqlib
{
    MpqPatchChain::MpqPatchChain(const std::string& basePath)
    {
        m_archives.emplace_back(basePath);
    }

    bool MpqPatchChain::addPatch(const std::string& patchPath)
    {
        MpqArchive archive(patchPath);
        if (!archive.isOpen())
            return false;

        m_archives.push_back(std::move(archive));
        return true;
    }

    bool MpqPatchChain::hasFile(std::string_view fileName) const
    {
        for (auto it = m_archives.rbegin(); it != m_archives.rend(); ++it)
        {
            const auto info = it->findFile(fileName);
            if (!info || info->isPatchFile())
                continue;

            return !info->isDeleteMarker();
        }

        return false;
    }

    bool MpqPatchChain::readFile(std::string_view fileName, std::vector<uint8_t>& out) const
    {
        // the newest whole file is the base, the patch files met on the way to it change it
        std::vector<std::vector<uint8_t>> patches;
        bool foundBase = false;

        for (auto it = m_archives.rbegin(); it != m_archives.rend() && !foundBase; ++it)
        {
            const auto info = it->findFile(fileName);
            if (!info)
                continue;

            if (info->isDeleteMarker())
                return false;

            if (info->isPatchFile())
            {
                auto& patch = patches.emplace_back();
                if (!it->readFile(*info, patch))
                {
                    std::printf("Could not read the patch of %.*s in %s\n", static_cast<int>(fileName.size()), fileName.data(), it->path().c_str());
                    return false;
                }
                continue;
            }

            foundBase = it->readFile(*info, out);
        }

        if (!foundBase)
            return false;

        for (auto patch = patches.rbegin(); patch != patches.rend(); ++patch)
        {
            if (!applyPatchFile(*patch, out))
            {
                std::printf("Could not patch %.*s, the patches do not fit the client\n", static_cast<int>(fileName.size()), fileName.data());
                return false;
            }
        }

        return true;
    }

    std::vector<std::string> MpqPatchChain::listFiles() const
    {
        std::unordered_set<std::string> unique;

        for (auto it = m_archives.rbegin(); it != m_archives.rend(); ++it)
            for (auto& name : it->listFiles())
                unique.insert(std::move(name));

        return std::vector<std::string>(unique.begin(), unique.end());
    }
}
