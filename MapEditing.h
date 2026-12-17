// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "MapData.h"
#include <vector>

/// Create a flat map without objects
MapData createMap(Extent mapSize, MapType type, Uint8 terrain, int borderWidth, Uint8 borderTerrain);

/// Raise a point by 1. Steep slopes aren't possible, so neighbors that are too low are raised, too.
void raiseHeight(MapData& map, Position pos, Uint8 maxHeight = MAX_VERTEX_HEIGHT);
void lowerHeight(MapData& map, Position pos, Uint8 minHeight = MIN_VERTEX_HEIGHT);
/// Level the surroundings so that they allow a castle
void makeSpaceForCastle(MapData& map, Position pos);

/// Change the terrain of the triangle below the point and/or of the one to its right
void setTerrain(MapData& map, Position pos, Uint8 terrain, bool below, bool right);
/// Allow a harbor at this point if the terrain is suitable
void addHarbor(MapData& map, Position pos);

/// Return whether there is neither another object nor a castle ruin that covers this point. A castle ruin needs the
/// points that it covers itself too
bool canAddObject(const MapData& map, Position pos, Uint8 objectType, Uint8 objectInfo);
void addObject(MapData& map, Position pos, Uint8 objectType, Uint8 objectInfo);
/// Remove everything except a headquarters
void removeObject(MapData& map, Position pos);
/// Place an animal if there is none yet
void addAnimal(MapData& map, Position pos, Uint8 animal);

constexpr Uint8 MAX_MINE_RESOURCE_AMOUNT = 7;
constexpr Uint8 MAX_GRANITE_SIZE = 6;
/// Add one unit of coal, iron, gold or granite, or more if the amount is too small otherwise. Another of these
/// resources is replaced by it.
/// @param firstUnit Value in the map for the smallest amount of the resource
void addMineResource(MapData& map, Position pos, Uint8 firstUnit, Uint8 minAmount = 0,
                     Uint8 maxAmount = MAX_MINE_RESOURCE_AMOUNT);
void removeMineResource(MapData& map, Position pos, Uint8 minAmount = 0);
/// Set water and fish where they belong and remove the resources of mines outside of mountains
void adjustResource(MapData& map, Position pos);

/// Move the headquarters of the player to this point if there is enough space
void placeHeadquarters(MapData& map, Position pos, unsigned player);
void removeHeadquarters(MapData& map, Position pos);

void updateShading(MapData& map);

/// Turn the map by 180 degrees
void turnMap(MapData& map);

/// Replace the lower half of the map with the mirrored upper half. The first and the middle row are the mirror lines,
/// so only the terrain on one side of them changes. Headquarters are not copied and those in the lower half stay there,
/// because a player can only have one.
void mirrorUpperHalf(MapData& map);

/// Replace the right half of the map with the mirrored left half. The mirror lines go through the middle and the last
/// point of each odd row. Headquarters are not copied and those in the right half stay there.
void mirrorLeftHalf(MapData& map);

/// Keep only the last headquarters of each player, which is the one RTTR uses. Returns the players that had more.
std::vector<unsigned> removeExtraHeadquarters(MapData& map);
