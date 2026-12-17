// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "Brush.h"
#include "MapData.h"
#include <vector>

enum class ToolKind
{
    Height,
    Terrain,
    /// Trees, granite and landscape objects
    Object,
    Resource,
    Animal,
    Headquarters,
    /// Remove objects and animals
    Cut,
    /// Make space for a castle
    Castle,
    /// Same for a harbor
    Harbor
};

/// What is placed on a point of the map
struct ToolValue
{
    /// Terrain, type of the object, animal, smallest amount of the resource or number of the player
    Uint8 value;
    /// Group of the object type, only used for objects
    Uint8 objectInfo = 0x00;

    bool operator==(const ToolValue& other) const { return value == other.value && objectInfo == other.objectInfo; }
};

/// What the mouse does on the map
struct Tool
{
    ToolKind kind = ToolKind::Height;
    /// For each point, one of these is selected randomly. Those that are contained several times are selected more
    /// often
    std::vector<ToolValue> values = {};
    /// Change only the point next to the cursor instead of all points of the brush
    bool usesSinglePoint = false;

    bool operator==(const Tool& other) const
    {
        return kind == other.kind && values == other.values && usesSinglePoint == other.usesSinglePoint;
    }
    bool operator!=(const Tool& other) const { return !(*this == other); }
};

struct ToolOptions
{
    /// Lower instead of raise, remove instead of add
    bool isReversed = false;
    /// Level the terrain instead of raising it
    bool isLeveling = false;
    Uint8 minHeight = MIN_VERTEX_HEIGHT;
    Uint8 maxHeight = MAX_VERTEX_HEIGHT;
};

/// Change the map with the tool at the given points
void useTool(MapData& map, const Tool& tool, const ToolOptions& options, const std::vector<BrushPoint>& points);

struct CursorPicture
{
    int picture;
    /// Position relative to the point of the map
    Position offset;
};
/// Return the pictures that are drawn at each point which the tool changes
std::vector<CursorPicture> getCursorPictures(const Tool& tool, const ToolOptions& options);
