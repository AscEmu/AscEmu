/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

// The patch archives of Cata and Mop hold most files as a difference to the
// version the archives before them end up with. Such a "PTCH" file names the
// MD5 of the version it starts from and of the version it leads to, followed
// by either the whole new content (COPY) or a binary difference (BSD0).

#pragma once

#include <cstdint>
#include <span>
#include <vector>

namespace mpqlib
{
    // Brings `content` to the version `patch` leads to. Returns false and
    // leaves `content` alone when the patch is damaged or belongs to another
    // version of the file.
    bool applyPatchFile(std::span<const uint8_t> patch, std::vector<uint8_t>& content);
}
