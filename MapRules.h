// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "MapData.h"
#include <optional>

/// What can be built at a point according to the rules of RTTR
enum class BuildingPlace
{
    Nothing,
    Flag,
    Small,
    Medium,
    Castle,
    Mine
};
/// Objects and headquarters are respected, but not a headquarters at the point itself
BuildingPlace getBuildingPlace(const MapData& map, Position pos);

bool isCastleRuin(Uint8 objectType, Uint8 objectInfo);
/// Return which of the 9 kinds of trees the object is, or nothing if RTTR doesn't place a tree for it
std::optional<unsigned> getTree(Uint8 objectType, Uint8 objectInfo);
/// Return whether RTTR places granite for the object
bool isGranite(Uint8 objectType, Uint8 objectInfo);
/// Return whether the object type is a LandscapeObject. Trees and granite don't count, because settlers can
/// remove them
bool isLandscapeObject(Uint8 objectInfo);
/// Return whether a landscape object prevents building on its point
bool isBlockingLandscapeObject(Uint8 objectType, Uint8 objectInfo);

/// Return whether the point is covered by a castle ruin that stands on another point
bool isCoveredByCastleRuin(const MapData& map, Position pos);

enum class ResourceKind
{
    Nothing,
    Water,
    Fish,
    MineResource
};
/// Return what the terrain around the point can contain
ResourceKind getPossibleResource(const MapData& map, Position pos);

/// Return the shading (brightness) of a point, which depends on the heights of its neighbors
Uint8 calcShading(const MapData& map, Position pos);
