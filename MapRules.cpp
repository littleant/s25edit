// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MapRules.h"
#include "gameData/TerrainDesc.h"
#include <algorithm>
#include <cstdlib>

namespace {
/// Return the 6 triangles that touch a point
std::array<const TerrainDesc*, 6> getTerrainsAround(const MapData& map, Position pos)
{
    const MapNode& node = map.getVertex(pos);
    const MapNode& upperLeft = map.getVertex(getPointAround(map, pos, 1));
    const MapNode& upperRight = map.getVertex(getPointAround(map, pos, 2));
    const MapNode& left = map.getVertex(getPointAround(map, pos, 3));
    return {map.getTerrain(upperLeft.rsuTexture),  map.getTerrain(upperLeft.usdTexture),
            map.getTerrain(upperRight.rsuTexture), map.getTerrain(node.usdTexture),
            map.getTerrain(node.rsuTexture),       map.getTerrain(left.usdTexture)};
}

BuildingPlace getPlaceFromTerrain(const MapData& map, Position pos)
{
    const auto terrains = getTerrainsAround(map, pos);
    unsigned numBuilding = 0, numMine = 0, numFlag = 0;
    for(const TerrainDesc* terrain : terrains)
    {
        switch(terrain ? terrain->getBQ() : TerrainBQ::Nothing)
        {
            case TerrainBQ::Castle: numBuilding++; break;
            case TerrainBQ::Mine: numMine++; break;
            case TerrainBQ::Flag: numFlag++; break;
            case TerrainBQ::Danger: return BuildingPlace::Nothing;
            default: break;
        }
    }
    if(numMine == terrains.size())
        return BuildingPlace::Mine;
    if(numBuilding == terrains.size())
        return BuildingPlace::Castle;
    return (numBuilding || numMine || numFlag) ? BuildingPlace::Flag : BuildingPlace::Nothing;
}

BuildingPlace limitByHeight(const MapData& map, const std::array<Position, 19>& points, BuildingPlace place)
{
    const auto getHeightDiff = [&](unsigned i) { return map.getVertex(points[i]).h - map.getVertex(points[0]).h; };
    // The flag of a building is at the lower right
    const int flagDiff = getHeightDiff(6);
    if(place == BuildingPlace::Mine && flagDiff > 3)
        return BuildingPlace::Flag;
    if(place != BuildingPlace::Castle)
        return place;
    if(flagDiff > MAX_FLAG_RISE)
        return BuildingPlace::Flag;
    for(unsigned i = 1; i < 7; i++)
    {
        if(std::abs(getHeightDiff(i)) > MAX_CASTLE_NEIGHBOR_DIFF)
            return BuildingPlace::Flag;
    }
    for(unsigned i = 7; i < points.size(); i++)
    {
        if(std::abs(getHeightDiff(i)) > MAX_CASTLE_SURROUNDING_DIFF)
            return BuildingPlace::Small;
    }
    return place;
}

enum class Blocking
{
    None,
    Single, // blocks only its own point
    Tree,
    Granite
};

Blocking getBlocking(const MapData& map, Position pos)
{
    // RTTR removes trees and granite covered by a castle ruin, so check for the ruin first
    if(getCoveringCastleRuin(map, pos))
        return Blocking::Single;
    const MapNode& node = map.getVertex(pos);
    if(getTree(node.objectType, node.objectInfo))
        return Blocking::Tree;
    if(isGranite(node.objectType, node.objectInfo))
        return Blocking::Granite;
    return isBlockingLandscapeObject(node.objectType, node.objectInfo) ? Blocking::Single : Blocking::None;
}

BuildingPlace limitByObjects(const MapData& map, const std::array<Position, 19>& points, BuildingPlace place)
{
    if(place == BuildingPlace::Nothing || getBlocking(map, points[0]) != Blocking::None)
        return BuildingPlace::Nothing;
    for(unsigned i = 1; i < 7 && place != BuildingPlace::Flag; i++)
    {
        const Blocking blocking = getBlocking(map, points[i]);
        // the flag of a building is at the lower right
        if(blocking == Blocking::Granite || (i == 6 && blocking != Blocking::None))
            place = BuildingPlace::Flag;
        // mines are possible next to trees
        else if(blocking == Blocking::Tree && place != BuildingPlace::Mine)
            place = BuildingPlace::Small;
        // a castle also covers the points to its left, upper left and upper right
        else if(blocking == Blocking::Single && place == BuildingPlace::Castle && i <= 3)
            place = BuildingPlace::Medium;
    }
    return place;
}

BuildingPlace limitByHeadquarters(const MapData& map, const std::array<Position, 19>& points, BuildingPlace place)
{
    const auto hasHeadquarters = [&](unsigned i) { return isHeadquarters(map.getVertex(points[i])); };
    for(unsigned i = 1; i < 7; i++)
    {
        if(hasHeadquarters(i))
            return BuildingPlace::Nothing;
    }
    if(place == BuildingPlace::Nothing)
        return place;
    for(unsigned i = 7; i < points.size(); i++)
    {
        if(!hasHeadquarters(i))
            continue;
        if(i == 15 || i == 17 || i == 18)
            place = BuildingPlace::Flag;
        else if(place == BuildingPlace::Castle)
            place = BuildingPlace::Medium;
    }
    // A headquarters two points to the upper left has its flag next to this point, but flags need a free point between
    if(place == BuildingPlace::Flag && (hasHeadquarters(7) || hasHeadquarters(8) || hasHeadquarters(10)))
        return BuildingPlace::Nothing;
    return place;
}
} // namespace

BuildingPlace getBuildingPlace(const MapData& map, Position pos)
{
    const auto points = getPointsAround(map, pos);
    BuildingPlace result = getPlaceFromTerrain(map, pos);
    // A building needs a flag at the lower right
    if(result > BuildingPlace::Flag && getPlaceFromTerrain(map, points[6]) == BuildingPlace::Nothing)
        result = BuildingPlace::Flag;
    result = limitByHeight(map, points, result);
    result = limitByObjects(map, points, result);
    return limitByHeadquarters(map, points, result);
}

bool isCastleRuin(Uint8 objectType, Uint8 objectInfo)
{
    return isLandscapeObject(objectInfo) && static_cast<LandscapeObject>(objectType) == LandscapeObject::CastleRuin;
}

std::optional<unsigned> getTree(Uint8 objectType, Uint8 objectInfo)
{
    if(objectInfo < 0xC4 || objectInfo > 0xC6)
        return std::nullopt;
    // Bits 6 and 7 of the type and the lowest bits of the info select the tree. The other bits of the type must be 0x30
    // to 0x3D, which is a grown tree.
    const unsigned tree = (objectInfo - 0xC4) * 4 + (objectType >> 6);
    const Uint8 state = objectType & 0x3F;
    if(tree >= 9 || state < 0x30 || state > 0x3D)
        return std::nullopt;
    return tree;
}

bool isGranite(Uint8 objectType, Uint8 objectInfo)
{
    // The type is the size of the granite
    return (objectInfo == 0xCC || objectInfo == 0xCD) && objectType >= 0x01 && objectType <= 0x06;
}

bool isLandscapeObject(Uint8 objectInfo)
{
    // RTTR accepts both, because its random map generator used 0xC9 for some time
    return objectInfo == 0xC8 || objectInfo == 0xC9;
}

bool isBlockingLandscapeObject(Uint8 objectType, Uint8 objectInfo)
{
    if(!isLandscapeObject(objectInfo))
        return false;
    const auto object = static_cast<LandscapeObject>(objectType);
    // stranded ship, gates, stalagmites, big dead trees and rib cage
    if(object >= LandscapeObject::StrandedShip && object <= LandscapeObject::RibCage)
        return true;
    // tent, ruins, doll, viking, scrolls, whale skeletons and cave
    if(object >= LandscapeObject::Tent && object <= LandscapeObject::Cave)
        return true;
    return object == LandscapeObject::BigRock;
}

std::optional<Position> getCoveringCastleRuin(const MapData& map, Position pos)
{
    for(const unsigned i : castleRuinNeighbors)
    {
        // Seen from this point, the ruin is in the opposite direction
        const Position neighbor = getPointAround(map, pos, 7 - i);
        const MapNode& node = map.getVertex(neighbor);
        if(isCastleRuin(node.objectType, node.objectInfo))
            return neighbor;
    }
    return std::nullopt;
}

ResourceKind getPossibleResource(const MapData& map, Position pos)
{
    const auto terrains = getTerrainsAround(map, pos);
    const auto areAll = [&](ETerrain property) {
        return std::all_of(terrains.begin(), terrains.end(),
                           [property](const TerrainDesc* terrain) { return terrain && terrain->is(property); });
    };
    if(areAll(ETerrain::Buildable))
        return ResourceKind::Water;
    if(areAll(ETerrain::Mineable))
        return ResourceKind::MineResource;
    if(areAll(ETerrain::Shippable))
    {
        // Fish only live near the coast. The points 1, 2 and 3 can't be on it, as they have some of the triangles
        // checked above
        const auto isWater = [&](Uint8 texture) {
            const TerrainDesc* terrain = map.getTerrain(texture);
            return terrain && terrain->is(ETerrain::Shippable);
        };
        for(const unsigned i : {4, 5, 6, 7, 8, 9, 10, 11, 12, 14})
        {
            const MapNode& node = map.getVertex(getPointAround(map, pos, i));
            if(!isWater(node.rsuTexture) && !isWater(node.usdTexture))
                return ResourceKind::Fish;
        }
    }
    return ResourceKind::Nothing;
}

Uint8 calcShading(const MapData& map, Position pos)
{
    const int height = map.getVertex(pos).h;
    const auto getHeightDiff = [&](unsigned i) { return map.getVertex(getPointAround(map, pos, i)).h - height; };
    const int result =
      FLAT_SHADING + 9 * getHeightDiff(2) - 6 * getHeightDiff(3) - 3 * getHeightDiff(12) - 9 * getHeightDiff(14);
    return static_cast<Uint8>(std::clamp(result, 0x00, 0x80));
}
