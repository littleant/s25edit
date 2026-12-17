// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CMap.h"
#include "MapData.h"
#include <boost/filesystem/path.hpp>
#include <vector>

namespace libsiedler2 {
class Archiv;
class ArchivItem_Map;
} // namespace libsiedler2

/// All maps that are part of RTTR
std::vector<boost::filesystem::path> getRttrMaps();
/// Read a map with libsiedler2. The map belongs to the archive
const libsiedler2::ArchivItem_Map& readMap(const boost::filesystem::path& filepath, libsiedler2::Archiv& archiv);
/// A new map like the one the editor starts with
MapData makeMap(unsigned width = 32, unsigned height = 32);

class CGame;
/// The editor that all tests share
CGame& getGame();

/// A map that is opened in the editor, but not shown
class OpenedMap : public CMap
{
public:
    explicit OpenedMap(MapData map, const boost::filesystem::path& filepath = {});
};
