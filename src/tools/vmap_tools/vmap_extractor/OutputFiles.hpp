/*
Copyright (c) 2014-2026 AscEmu Team <http://www.ascemu.org>
This file is released under the MIT license. See README-MIT for more information.
*/

#pragma once

#include <optional>
#include <string>

// The models this run has written into the folder Buildings, with their number of vertices.
// A model stands on thousands of places: asking the drive for each of them takes longer than
// everything else when the folder is on a network share.
std::optional<int> findOutput(std::string const& path);
void addOutput(std::string const& path, int vertexCount);
