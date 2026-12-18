// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MapEditing.h"
#include "MapRules.h"
#include "gameData/TerrainDesc.h"
#include <map>
#include <set>

// Each point stores the terrain of two triangles:
// - rsuTexture: The triangle below the point, between the point and its lower left and lower right neighbors
// - usdTexture: The triangle between the point and its right and lower right neighbors
// Turning the map or mirroring it vertically swaps both kinds, so the terrain moves to another point than the rest.

namespace {
/// The lower 6 bits are the terrain of the triangle. The upper bits are flags of the point, e.g. for harbors
constexpr Uint8 TERRAIN_MASK = 0x3F;

void replaceTerrain(Uint8& texture, Uint8 newTexture)
{
    texture = (texture & ~TERRAIN_MASK) | (newTexture & TERRAIN_MASK);
}

/// Copy everything except the terrain of the two triangles
void copyPoint(const MapNode& from, MapNode& to)
{
    const Uint8 rsuTexture = to.rsuTexture;
    const Uint8 usdTexture = to.usdTexture;
    to = from;
    replaceTerrain(to.rsuTexture, rsuTexture);
    replaceTerrain(to.usdTexture, usdTexture);
}

void copyPointWithoutHeadquarters(const MapNode& from, MapNode& to)
{
    const MapNode old = to;
    copyPoint(from, to);
    if(old.objectInfo == 0x80)
    {
        to.objectType = old.objectType;
        to.objectInfo = old.objectInfo;
    } else if(to.objectInfo == 0x80)
    {
        to.objectType = 0x00;
        to.objectInfo = 0x00;
    }
}

const MapNode& getLeft(const MapData& map, int x, int y)
{
    return map.getVertex(getPointAround(map, {x, y}, 3));
}

const MapNode& getUpperLeft(const MapData& map, int x, int y)
{
    return map.getVertex(getPointAround(map, {x, y}, 1));
}

const MapNode& getUpperRight(const MapData& map, int x, int y)
{
    return map.getVertex(getPointAround(map, {x, y}, 2));
}

/// Maximum difference between the heights of two neighbors
constexpr int MAX_SLOPE = 5;

void updateShadingAround(MapData& map, Position pos)
{
    for(const Position point : getPointsAround(map, pos))
        map.getVertex(point).shading = calcShading(map, point);
}

/// Change the height until it differs by less than the given values from the wanted height
void limitHeightDiff(MapData& map, Position pos, int height, int maxLower, int maxHigher)
{
    for(int i = height - map.getVertex(pos).h; i > maxLower; i--)
        raiseHeight(map, pos);
    for(int i = map.getVertex(pos).h - height; i > maxHigher; i--)
        lowerHeight(map, pos);
}
} // namespace

MapData createMap(Extent mapSize, MapType type, Uint8 terrain, int borderWidth, Uint8 borderTerrain)
{
    MapData map;
    map.header.setName("Ohne Namen");
    map.header.setAuthor("Niemand");
    map.size = mapSize;
    map.setLandscape(type);

    MapNode node{};
    node.h = GROUND_VERTEX_HEIGHT;
    // Nobody owns the point
    node.unknown2 = 0x07;
    map.vertex.resize(mapSize.x * mapSize.y, node);
    const Position size(mapSize);
    for(int y = 0; y < size.y; y++)
    {
        for(int x = 0; x < size.x; x++)
        {
            const bool isBorder =
              x < borderWidth || y < borderWidth || size.x - x <= borderWidth || size.y - y <= borderWidth;
            map.getVertex(x, y).rsuTexture = map.getVertex(x, y).usdTexture = isBorder ? borderTerrain : terrain;
        }
    }
    for(int y = 0; y < size.y; y++)
    {
        for(int x = 0; x < size.x; x++)
            adjustResource(map, {x, y});
    }
    updateShading(map);
    return map;
}

void raiseHeight(MapData& map, Position pos, Uint8 maxHeight)
{
    MapNode& node = map.getVertex(pos);
    if(node.h >= maxHeight || node.h >= MAX_VERTEX_HEIGHT)
        return;
    node.h++;
    for(unsigned i = 1; i < 7; i++)
    {
        const Position neighbor = getPointAround(map, pos, i);
        if(map.getVertex(neighbor).h < node.h - MAX_SLOPE)
            raiseHeight(map, neighbor, maxHeight);
    }
    updateShadingAround(map, pos);
}

void lowerHeight(MapData& map, Position pos, Uint8 minHeight)
{
    MapNode& node = map.getVertex(pos);
    if(node.h <= minHeight || node.h <= MIN_VERTEX_HEIGHT)
        return;
    node.h--;
    for(unsigned i = 1; i < 7; i++)
    {
        const Position neighbor = getPointAround(map, pos, i);
        if(map.getVertex(neighbor).h > node.h + MAX_SLOPE)
            lowerHeight(map, neighbor, minHeight);
    }
    updateShadingAround(map, pos);
}

void makeSpaceForCastle(MapData& map, Position pos)
{
    const auto points = getPointsAround(map, pos);
    const int height = map.getVertex(pos).h;
    for(unsigned i = 1; i < 6; i++)
        limitHeightDiff(map, points[i], height, 3, 3);
    // The flag must not be much higher than the building
    limitHeightDiff(map, points[6], height, 3, 1);
    for(unsigned i = 7; i < points.size(); i++)
        limitHeightDiff(map, points[i], height, 2, 2);
    map.getVertex(pos).rsuTexture &= ~0x40; // harbor
}

void setTerrain(MapData& map, Position pos, Uint8 terrain, bool below, bool right)
{
    MapNode& node = map.getVertex(pos);
    if(below)
        node.rsuTexture = terrain;
    if(right)
        node.usdTexture = terrain;
    for(const Position point : getPointsAround(map, pos))
        adjustResource(map, point);
}

void addHarbor(MapData& map, Position pos)
{
    Uint8& texture = map.getVertex(pos).rsuTexture;
    const TerrainDesc* terrain = map.getTerrain(texture);
    if(terrain && terrain->kind == TerrainKind::Land && terrain->is(ETerrain::Buildable))
        texture |= 0x40;
}

bool canAddObject(const MapData& map, Position pos, Uint8 objectType, Uint8 objectInfo)
{
    if(map.getVertex(pos).objectInfo != 0x00 || isCoveredByCastleRuin(map, pos))
        return false;
    if(!isCastleRuin(objectType, objectInfo))
        return true;
    // It covers the points to its left, upper left and upper right
    const std::array<unsigned, 3> coveredPoints = {1, 2, 3};
    return std::all_of(coveredPoints.begin(), coveredPoints.end(), [&](unsigned i) {
        const Position point = getPointAround(map, pos, i);
        return map.getVertex(point).objectInfo == 0x00 && !isCoveredByCastleRuin(map, point);
    });
}

void addObject(MapData& map, Position pos, Uint8 objectType, Uint8 objectInfo)
{
    MapNode& node = map.getVertex(pos);
    node.objectType = objectType;
    node.objectInfo = objectInfo;
}

void removeObject(MapData& map, Position pos)
{
    MapNode& node = map.getVertex(pos);
    if(node.objectInfo != 0x80)
        node.objectType = node.objectInfo = 0x00;
}

void addAnimal(MapData& map, Position pos, Uint8 animal)
{
    MapNode& node = map.getVertex(pos);
    if(!node.hasAnimal())
        node.animal = animal;
}

void addOre(MapData& map, Position pos, Uint8 firstUnit, Uint8 minAmount, Uint8 maxAmount)
{
    adjustResource(map, pos);
    if(getPossibleResource(map, pos) != ResourceKind::Ore)
        return;
    const int noUnit = firstUnit - 1;
    Uint8& resource = map.getVertex(pos).resource;
    const bool hasOre = resource > noUnit && resource <= noUnit + MAX_ORE_AMOUNT;
    const int oldAmount = hasOre ? resource - noUnit : 0;
    const int amount = std::min<int>(std::max<int>(oldAmount + 1, minAmount), maxAmount);
    if(amount > oldAmount)
        resource = static_cast<Uint8>(noUnit + amount);
}

void removeOre(MapData& map, Position pos, Uint8 minAmount)
{
    adjustResource(map, pos);
    if(getPossibleResource(map, pos) != ResourceKind::Ore)
        return;
    Uint8& resource = map.getVertex(pos).resource;
    const int amount = resource % 8;
    if(amount > minAmount)
        resource--;
    // Every ore has its own value without units
    if(resource % 8 == 0)
        resource = 0x40;
}

void adjustResource(MapData& map, Position pos)
{
    Uint8& resource = map.getVertex(pos).resource;
    switch(getPossibleResource(map, pos))
    {
        case ResourceKind::Water: resource = 0x21; break;
        case ResourceKind::Fish: resource = 0x87; break;
        case ResourceKind::Ore:
            // Keep the ore, but not water or fish of the terrain before
            if(resource < 0x40 || resource > 0x5F)
                resource = 0x40;
            break;
        case ResourceKind::Nothing: resource = 0x00; break;
    }
}

void placeHeadquarters(MapData& map, Position pos, unsigned player)
{
    MapNode& node = map.getVertex(pos);
    if(player >= MAXPLAYERS || node.objectInfo == 0x80 || getBuildingPlace(map, pos) != BuildingPlace::Castle)
        return;
    if(const auto oldPos = getHeadquarters(map)[player])
        removeHeadquarters(map, *oldPos);
    node.objectType = static_cast<Uint8>(player);
    node.objectInfo = 0x80;
}

void removeHeadquarters(MapData& map, Position pos)
{
    MapNode& node = map.getVertex(pos);
    if(node.objectInfo == 0x80)
        node.objectType = node.objectInfo = 0x00;
}

namespace {
/// The game can't place a headquarters on a point that a castle ruin covers
void removeCastleRuinsOverHeadquarters(MapData& map)
{
    for(const auto& headquarters : getHeadquarters(map))
    {
        if(!headquarters)
            continue;
        // A castle ruin covers the points to its left, upper left and upper right
        for(const unsigned i : {4, 5, 6})
        {
            const Position pos = getPointAround(map, *headquarters, i);
            const MapNode& node = map.getVertex(pos);
            if(isCastleRuin(node.objectType, node.objectInfo))
                removeObject(map, pos);
        }
    }
}
} // namespace

void updateShading(MapData& map)
{
    const Position size(map.size);
    for(int y = 0; y < size.y; y++)
    {
        for(int x = 0; x < size.x; x++)
            map.getVertex(x, y).shading = calcShading(map, {x, y});
    }
}

void turnMap(MapData& map)
{
    const MapData old = map;
    const Position size(map.size);
    for(int y = 0; y < size.y; y++)
    {
        for(int x = 0; x < size.x; x++)
        {
            const int oldX = size.x - 1 - x;
            const int oldY = size.y - 1 - y;
            MapNode& node = map.getVertex(x, y);
            copyPoint(old.getVertex(oldX, oldY), node);
            replaceTerrain(node.rsuTexture, getUpperLeft(old, oldX, oldY).usdTexture);
            replaceTerrain(node.usdTexture, getUpperLeft(old, oldX, oldY).rsuTexture);
        }
    }
    removeCastleRuinsOverHeadquarters(map);
    updateShading(map);
}

namespace {
/// Resources are copied with their points, but next to the mirror lines the terrain around a point differs from the
/// terrain around the original one. Only correct them there, so that all others remain as they are in the file.
/// @param getOldPos Returns where a point was copied from
template<class T_GetOldPos>
void correctCopiedResources(MapData& map, const MapData& old, const T_GetOldPos& getOldPos)
{
    const Position size(map.size);
    for(int y = 0; y < size.y; y++)
    {
        for(int x = 0; x < size.x; x++)
        {
            const Position pos(x, y);
            if(getPossibleResource(map, pos) != getPossibleResource(old, getOldPos(pos)))
                adjustResource(map, pos);
        }
    }
}
} // namespace

void mirrorUpperHalf(MapData& map)
{
    const MapData old = map;
    const Position size(map.size);
    const int middle = size.y / 2;
    for(int y = middle; y < size.y; y++)
    {
        const int oldY = size.y - y;
        for(int x = 0; x < size.x; x++)
        {
            MapNode& node = map.getVertex(x, y);
            if(y != middle)
                copyPointWithoutHeadquarters(old.getVertex(x, oldY), node);
            replaceTerrain(node.rsuTexture, getUpperLeft(old, x, oldY).usdTexture);
            replaceTerrain(node.usdTexture, getUpperRight(old, x, oldY).rsuTexture);
        }
    }
    correctCopiedResources(map, old,
                           [&](Position pos) { return pos.y > middle ? Position(pos.x, size.y - pos.y) : pos; });
    removeCastleRuinsOverHeadquarters(map);
    updateShading(map);
}

void mirrorLeftHalf(MapData& map)
{
    const MapData old = map;
    const Position size(map.size);
    // Horizontal positions in halves of a triangle, because odd rows are shifted by that to the right
    const int middle = size.x - 1;
    const int last = 2 * size.x - 1;
    const auto isBetweenLines = [&](int halves) { return halves > middle && halves < last; };
    const auto isRightHalf = [&](Position pos) { return isBetweenLines(2 * pos.x + pos.y % 2); };
    const auto getMirroredX = [&](Position pos) { return positiveModulo(size.x - 1 - pos.y % 2 - pos.x, size.x); };
    for(int y = 0; y < size.y; y++)
    {
        for(int x = 0; x < size.x; x++)
        {
            const Position pos(x, y);
            const int oldX = getMirroredX(pos);
            MapNode& node = map.getVertex(pos);
            // The first triangle is centered at the point, the second one half a triangle further to the right
            if(isRightHalf(pos))
            {
                copyPointWithoutHeadquarters(old.getVertex(oldX, y), node);
                replaceTerrain(node.rsuTexture, old.getVertex(oldX, y).rsuTexture);
            }
            if(isBetweenLines(2 * x + y % 2 + 1))
                replaceTerrain(node.usdTexture, getLeft(old, oldX, y).usdTexture);
        }
    }
    correctCopiedResources(map, old,
                           [&](Position pos) { return isRightHalf(pos) ? Position(getMirroredX(pos), pos.y) : pos; });
    removeCastleRuinsOverHeadquarters(map);
    updateShading(map);
}

std::vector<unsigned> removeExtraHeadquarters(MapData& map)
{
    std::map<unsigned, MapNode*> headquarters;
    std::set<unsigned> players;
    for(MapNode& node : map.vertex)
    {
        // The game ignores invalid player numbers, which some maps contain
        if(node.objectInfo != 0x80 || node.objectType >= MAXPLAYERS)
            continue;
        MapNode*& lastHeadquarters = headquarters[node.objectType];
        if(lastHeadquarters)
        {
            lastHeadquarters->objectType = 0x00;
            lastHeadquarters->objectInfo = 0x00;
            players.insert(node.objectType);
        }
        lastHeadquarters = &node;
    }
    return {players.begin(), players.end()};
}
