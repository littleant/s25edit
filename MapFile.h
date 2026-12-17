// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <boost/filesystem/path.hpp>
#include <memory>
#include <vector>

struct bobMAP;

/// Maximum length of the name and the author in a map file
constexpr unsigned MAX_MAP_TEXT_LENGTH = 19;

/// Read a map (*.SWD or *.WLD). Returns nullptr if the file is missing or damaged
std::unique_ptr<bobMAP> loadMapFile(const boost::filesystem::path& filepath);

struct MapSaveResult
{
    bool success = false;
    /// Players whose headquarters the original game would not place, because there isn't enough space
    std::vector<unsigned> playersWithoutSpaceInS2;
};
/// Write a map. An existing file is only replaced if everything could be written
MapSaveResult saveMapFile(const boost::filesystem::path& filepath, const bobMAP& map);
