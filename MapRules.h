// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "MapData.h"
#include <array>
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
/// Largest height differences between a castle and the points around it
constexpr int MAX_CASTLE_NEIGHBOR_DIFF = 3;
constexpr int MAX_CASTLE_SURROUNDING_DIFF = 2;
/// How much higher than the building its flag can be
constexpr int MAX_FLAG_RISE = 1;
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

/// Neighbors that a castle ruin covers in addition to its own point, as numbers of getPointsAround
constexpr std::array<unsigned, 3> castleRuinNeighbors = {1, 2, 3};
/// Return the position of a castle ruin on another point that covers this one, if there is one
std::optional<Position> getCoveringCastleRuin(const MapData& map, Position pos);

enum class ResourceKind
{
    Nothing,
    Water,
    Fish,
    MineResource
};
/// Return what the terrain around the point can contain
ResourceKind getPossibleResource(const MapData& map, Position pos);

/// Shading of flat ground
constexpr int FLAT_SHADING = 0x40;
/// Return the shading (brightness) of a point, which depends on the heights of its neighbors
Uint8 calcShading(const MapData& map, Position pos);
