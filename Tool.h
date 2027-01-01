// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "Brush.h"
#include "MapData.h"
#include "MapEditing.h"
#include <set>
#include <string>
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
    /// Make space for a harbor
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
    /// Change only the point nearest to the cursor instead of all points of the brush
    bool usesSinglePoint = false;

    bool operator==(const Tool& other) const
    {
        return kind == other.kind && values == other.values && usesSinglePoint == other.usesSinglePoint;
    }
    bool operator!=(const Tool& other) const { return !(*this == other); }
};

struct ValueRange
{
    Uint8 min;
    Uint8 max;
};

struct ToolOptions
{
    /// Lower instead of raise, remove instead of add
    bool isReversed = false;
    /// Level the terrain instead of raising it
    bool isLeveling = false;
    // The tools only create values in these ranges. Each limit can be set by the user
    ValueRange heights{MIN_VERTEX_HEIGHT, MAX_VERTEX_HEIGHT};
    ValueRange mineResourceAmounts{0, MAX_MINE_RESOURCE_AMOUNT};
    ValueRange graniteSizes{1, MAX_GRANITE_SIZE};
};

/// Return the range of the options that limits the tool or nullptr if there is none
ValueRange* getRange(ToolOptions& options, const Tool& tool);
/// Describe the limits of the tool, or the height limits if the tool has none of its own
std::string getLimitsText(const ToolOptions& options, const Tool& tool);

/// Change the map with the tool at the given points
/// @param changedPoints Indices of points whose height or resource must not be changed again. Those that are changed
/// now are added
void useTool(MapData& map, const Tool& tool, const ToolOptions& options, const std::vector<BrushPoint>& points,
             std::set<unsigned>& changedPoints);

struct CursorPicture
{
    int picture;
    /// Position relative to the point of the map
    Position offset;
};
/// Return the pictures that are drawn at each point which the tool changes
std::vector<CursorPicture> getCursorPictures(const Tool& tool, const ToolOptions& options);
