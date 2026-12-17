// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CIO/CWindow.h"
#include "MapData.h"
#include "Tool.h"
#include <array>
#include <string>
#include <vector>

/// The tools that are shown together in a window
struct ToolMenu
{
    struct Entry
    {
        int picture;
        Tool tool;
    };

    std::string title;
    Position defaultPos;
    unsigned numColumns;
    /// Size of the cell for each picture
    Extent cellSize;
    std::vector<Entry> entries;
};
ToolMenu getToolMenu(WindowId id, MapType landscape);

/// Terrains that can be selected, in the order of their pictures
constexpr std::array<Uint8, 16> selectableTerrains = {
  TRIANGLE_TEXTURE_SNOW,           TRIANGLE_TEXTURE_STEPPE,        TRIANGLE_TEXTURE_SWAMP,   TRIANGLE_TEXTURE_FLOWER,
  TRIANGLE_TEXTURE_MINING1,        TRIANGLE_TEXTURE_MINING2,       TRIANGLE_TEXTURE_MINING3, TRIANGLE_TEXTURE_MINING4,
  TRIANGLE_TEXTURE_STEPPE_MEADOW1, TRIANGLE_TEXTURE_MEADOW1,       TRIANGLE_TEXTURE_MEADOW2, TRIANGLE_TEXTURE_MEADOW3,
  TRIANGLE_TEXTURE_STEPPE_MEADOW2, TRIANGLE_TEXTURE_MINING_MEADOW, TRIANGLE_TEXTURE_WATER,   TRIANGLE_TEXTURE_LAVA};
/// Return the picture of a terrain
/// @param index Index of the terrain in selectableTerrains
int getTerrainPicture(MapType landscape, unsigned index);
