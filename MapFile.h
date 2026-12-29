// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "MapData.h"
#include <boost/filesystem/path.hpp>
#include <optional>
#include <string>
#include <vector>

/// Maximum length of the name and the author of a map. The map file has 20 bytes for each, but S2 needs a zero at the
/// end
constexpr unsigned MAX_MAP_TEXT_LENGTH = 19;

/// Convert UTF-8 text to Windows-1252 for the map header. Characters that a map file can't contain become "?", and the
/// text is cut to the maximum length
std::string toMapText(const std::string& text);

/// Return the file name for a name entered by the user, or nothing if it isn't allowed. ".SWD" is added if necessary,
/// as only files with a known extension can be loaded
std::optional<boost::filesystem::path> makeMapFilename(const std::string& name);

/// Read a map (*.SWD or *.WLD). Returns nothing if the file is missing or damaged
std::optional<MapData> loadMapFile(const boost::filesystem::path& filepath);

struct MapSaveResult
{
    bool success = false;
    /// Descriptions of everything that prevents playing the map. S2 marks such maps in its list
    std::vector<std::string> problems;
};
/// Write a map. An existing file is only replaced if everything could be written
MapSaveResult saveMapFile(const boost::filesystem::path& filepath, const MapData& map);
