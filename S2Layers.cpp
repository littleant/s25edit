// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "S2Layers.h"
#include "MapData.h"
#include <libsiedler2/ArchivItem_Map.h>
#include <libsiedler2/ArchivItem_Map_Header.h>
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <numeric>
#include <utility>

using libsiedler2::ArchivItem_Map;
using libsiedler2::ArchivItem_Map_Header;
using libsiedler2::MapArea;
using libsiedler2::MapLayer;

namespace {
/// How the original game uses a terrain. Combined as bits to check several triangles at once
enum Terrain : unsigned
{
    Buildable = 1 << 0, // also allows planting trees
    Mountain = 1 << 1,
    Snow = 1 << 2,
    Swamp = 1 << 3,
    Steppe = 1 << 4, // walkable, but nothing can be built
    Water = 1 << 5,
    BuildableWithoutTrees = 1 << 6,
    Lava = 1 << 7,
    Impassable = 1 << 8,
    Blocker = 1 << 9 // like Impassable, but also blocks the points around it
};
constexpr unsigned ANY_LAND = Buildable | Mountain | Steppe | BuildableWithoutTrees;

Terrain getTerrain(uint8_t textureId)
{
    // The upper bits are flags, e.g. for harbors
    switch(textureId & 0x3F)
    {
        case 0x01:
        case 0x0B:
        case 0x0C:
        case 0x0D: return Mountain;
        case 0x02: return Snow;
        case 0x03: return Swamp;
        case 0x04: return Steppe;
        case 0x05: return Water;
        case 0x06:
        case 0x12: return BuildableWithoutTrees;
        case 0x07: return Steppe;
        case 0x10:
        case 0x14:
        case 0x15:
        case 0x16: return Lava;
        case 0x11: return Impassable;
        case 0x13: return Blocker;
        default: return Buildable;
    }
}

enum Direction : unsigned
{
    East,
    SouthEast,
    SouthWest,
    West,
    NorthWest,
    NorthEast
};
constexpr unsigned NUM_DIRECTIONS = 6;

class S2Map
{
public:
    explicit S2Map(const ArchivItem_Map& map)
        : width(map.getHeader().getWidth()), height(map.getHeader().getHeight()), terrains(width * height)
    {
        const auto& rsu = map.getLayer(MapLayer::Terrain1);
        const auto& usd = map.getLayer(MapLayer::Terrain2);
        for(unsigned i = 0; i < size(); i++)
        {
            const unsigned nw = neighbour(i, NorthWest);
            terrains[i] = {getTerrain(rsu[neighbour(i, NorthEast)]), getTerrain(usd[i]),  getTerrain(rsu[i]),
                           getTerrain(usd[neighbour(i, West)]),      getTerrain(rsu[nw]), getTerrain(usd[nw])};
        }
    }

    unsigned size() const { return width * height; }

    unsigned neighbour(unsigned index, unsigned direction) const
    {
        unsigned x = index % width;
        unsigned y = index / width;
        // Odd rows are shifted to the right
        const bool isOdd = y % 2u == 1u;
        const bool isEast = direction == East || direction == SouthEast || direction == NorthEast;
        const bool sameRow = direction == East || direction == West;
        if(isEast && (sameRow || isOdd))
            x = (x + 1) % width;
        else if(!isEast && (sameRow || !isOdd))
            x = (x + width - 1) % width;
        if(direction == SouthEast || direction == SouthWest)
            y = (y + 1) % height;
        else if(!sameRow)
            y = (y + height - 1) % height;
        return y * width + x;
    }

    /// Terrain of the 6 triangles around a point
    unsigned terrainsAround(unsigned index) const
    {
        const auto& t = terrains[index];
        return std::accumulate(t.begin(), t.end(), 0u, [](unsigned a, Terrain b) { return a | b; });
    }
    /// Terrain of the 2 triangles next to the edge in this direction
    unsigned terrainsAtEdge(unsigned index, unsigned direction) const
    {
        return terrains[index][direction] | terrains[index][(direction + 1) % NUM_DIRECTIONS];
    }

    const unsigned width, height;

private:
    std::vector<std::array<Terrain, NUM_DIRECTIONS>> terrains;
};

void calcAnimals(ArchivItem_Map& map)
{
    const unsigned width = map.getHeader().getWidth();
    const auto& animals = map.getLayer(MapLayer::Animals);
    map.extraInfo.clear();
    for(unsigned i = 0; i < animals.size(); i++)
    {
        // The animals are 0x01 to 0x06. Some maps contain other values, 0xFF would even end the list
        if(animals[i] >= 0x01 && animals[i] <= 0x06)
            map.extraInfo.push_back({animals[i], static_cast<uint16_t>(i % width), static_cast<uint16_t>(i / width)});
    }
}

void calcAreas(ArchivItem_Map& map, const S2Map& s2Map)
{
    constexpr int NOT_VISITED = -2;
    constexpr int NONE = -1;

    // Water needs water on all sides, land only on one
    const auto isWater = [&](unsigned index) { return s2Map.terrainsAround(index) == Water; };
    const auto isLand = [&](unsigned index) { return (s2Map.terrainsAround(index) & ANY_LAND) != 0; };

    std::vector<MapArea> areas;
    std::vector<int> areaIds(s2Map.size(), NOT_VISITED);
    std::vector<unsigned> todo;
    for(unsigned start = 0; start < s2Map.size(); start++)
    {
        if(areaIds[start] != NOT_VISITED)
            continue;
        const bool water = isWater(start);
        if(!water && !isLand(start))
        {
            areaIds[start] = NONE;
            continue;
        }
        const int areaId = static_cast<int>(areas.size());
        MapArea area;
        area.type = water ? MapArea::Type::Water : MapArea::Type::Land;
        area.x = static_cast<uint16_t>(start % s2Map.width);
        area.y = static_cast<uint16_t>(start / s2Map.width);
        areaIds[start] = areaId;
        todo.push_back(start);
        while(!todo.empty())
        {
            const unsigned current = todo.back();
            todo.pop_back();
            area.size++;
            for(unsigned dir = 0; dir < NUM_DIRECTIONS; dir++)
            {
                const unsigned next = s2Map.neighbour(current, dir);
                if(areaIds[next] != NOT_VISITED)
                    continue;
                // Land is only connected if a figure could walk along the edge
                const bool isConnected =
                  water ? isWater(next) :
                          isLand(next) && (s2Map.terrainsAtEdge(current, dir) & ~(Water | Impassable | Blocker));
                if(isConnected)
                {
                    areaIds[next] = areaId;
                    todo.push_back(next);
                }
            }
        }
        areas.push_back(area);
    }

    // The file only has room for some areas, so keep the largest ones in the order of the map
    std::vector<unsigned> usedAreas(areas.size());
    std::iota(usedAreas.begin(), usedAreas.end(), 0u);
    if(usedAreas.size() > ArchivItem_Map_Header::maxAreas)
    {
        std::stable_sort(usedAreas.begin(), usedAreas.end(),
                         [&](unsigned a, unsigned b) { return areas[a].size > areas[b].size; });
        usedAreas.resize(ArchivItem_Map_Header::maxAreas);
        std::sort(usedAreas.begin(), usedAreas.end());
    }
    // 0xFE marks points without an area in the file
    std::vector<uint8_t> fileIds(areas.size(), 0xFE);
    for(unsigned i = 0; i < ArchivItem_Map_Header::maxAreas; i++)
    {
        const bool isUsed = i < usedAreas.size();
        map.getHeader().setArea(i, isUsed ? areas[usedAreas[i]] : MapArea{});
        if(isUsed)
            fileIds[usedAreas[i]] = static_cast<uint8_t>(i);
    }
    auto& layer = map.getLayer(MapLayer::Lakes);
    for(unsigned i = 0; i < layer.size(); i++)
        layer[i] = areaIds[i] == NONE ? 0xFE : fileIds[areaIds[i]];
}

/// The lower 3 bits of a building place contain the size, the other bits what is not possible there
enum BuildingPlace : uint8_t
{
    PLACE_FLAG = 0x01,
    PLACE_HUT = 0x02,
    PLACE_CASTLE = 0x04,
    PLACE_MINE = 0x05,
    PLACE_SIZE_MASK = 0x07,
    NO_TREE = 0x08,
    NOT_WALKABLE = 0x10,
    NO_FLAG = 0x20,
    NO_ROAD = 0x40
};

enum class Object
{
    None, // or an object that doesn't matter
    Tree,
    Granite,
    Blocking
};

Object getObject(uint8_t type, uint8_t index)
{
    // The original editor ignores headquarters (0x80) in this calculation
    switch(type & 0xFC)
    {
        case 0xC4: return Object::Tree;
        case 0xCC: return Object::Granite;
        case 0xC8:
        {
            // RTTR has other rules, e.g. for the snowman and the cave
            const auto object = static_cast<LandscapeObject>(index);
            const bool isBlocking = object == LandscapeObject::BigRock
                                    || (object >= LandscapeObject::StrandedShip && object <= LandscapeObject::RibCage)
                                    || (object >= LandscapeObject::Snowman && object <= LandscapeObject::Scrolls);
            return isBlocking ? Object::Blocking : Object::None;
        }
        default: return Object::None;
    }
}

/// How much higher than the building its flag may be
constexpr int MAX_MINE_FLAG_RISE = 3;
constexpr int MAX_HOUSE_FLAG_RISE = 1;
/// Allowed height difference between a hut or castle and the points next to it
constexpr int MAX_HOUSE_HEIGHT_DIFFERENCE = 3;
/// Allowed height difference between a castle and the points in the second ring around it
constexpr int MAX_CASTLE_HEIGHT_DIFFERENCE = 2;

void calcBuildingPlaces(ArchivItem_Map& map, const S2Map& s2Map)
{
    const auto& altitudes = map.getLayer(MapLayer::Altitude);
    const auto& objectTypes = map.getLayer(MapLayer::ObjectType);
    const auto& objectIndices = map.getLayer(MapLayer::ObjectIndex);
    auto& places = map.getLayer(MapLayer::BuildingQuality);

    const auto altitudeAt = [&](unsigned index) { return altitudes[index] & 0x7F; };
    const auto objectAt = [&](unsigned index) { return getObject(objectTypes[index], objectIndices[index]); };
    const auto consistsOf = [](unsigned terrains, unsigned allowed) { return (terrains & ~allowed) == 0; };

    /// What is not possible at a point where even a flag can't be placed, otherwise 0
    const auto getRestrictions = [&](unsigned index) -> unsigned {
        const unsigned terrains = s2Map.terrainsAround(index);
        // Terrain 0x11 makes a point next to water or swamp usable, but not if it is next to both
        const bool isBlockedByWaterOrSwamp =
          consistsOf(terrains, Water | Swamp) || terrains == (Water | Swamp | Impassable);
        if((terrains & (Snow | Lava | Blocker)) || isBlockedByWaterOrSwamp)
            return NO_TREE | NOT_WALKABLE | NO_FLAG | NO_ROAD;
        const Object object = objectAt(index);
        if(object == Object::Tree)
            return NO_TREE | NO_FLAG | NO_ROAD;
        if(object != Object::None)
            return NO_TREE | NOT_WALKABLE | NO_FLAG | NO_ROAD;
        return 0;
    };

    const auto calcPlace = [&](unsigned index) -> unsigned {
        if(const unsigned restrictions = getRestrictions(index))
            return restrictions;

        bool nextToTree = false, nextToGranite = false;
        for(unsigned dir = 0; dir < NUM_DIRECTIONS; dir++)
        {
            const Object neighbour = objectAt(s2Map.neighbour(index, dir));
            nextToTree |= neighbour == Object::Tree;
            nextToGranite |= neighbour == Object::Granite;
        }
        const unsigned terrains = s2Map.terrainsAround(index);
        const unsigned flags = (consistsOf(terrains, Buildable) && !nextToGranite) ? 0 : NO_TREE;

        // The flag of a building is at the lower right
        const unsigned flagPos = s2Map.neighbour(index, SouthEast);
        if(nextToGranite || getRestrictions(flagPos))
            return flags | PLACE_FLAG;
        const int altitude = altitudeAt(index);
        if(consistsOf(terrains, Mountain))
            return flags | (altitudeAt(flagPos) <= altitude + MAX_MINE_FLAG_RISE ? PLACE_MINE : PLACE_FLAG);
        if(!consistsOf(terrains, Buildable | BuildableWithoutTrees)
           || altitudeAt(flagPos) > altitude + MAX_HOUSE_FLAG_RISE)
            return flags | PLACE_FLAG;
        for(unsigned dir = 0; dir < NUM_DIRECTIONS; dir++)
        {
            if(std::abs(altitude - altitudeAt(s2Map.neighbour(index, dir))) > MAX_HOUSE_HEIGHT_DIFFERENCE)
                return flags | PLACE_FLAG;
        }
        if(nextToTree)
            return flags | PLACE_HUT;
        // A castle also needs flat ground in the second ring around it
        unsigned ringPos = s2Map.neighbour(s2Map.neighbour(index, NorthWest), NorthWest);
        for(unsigned i = 0; i < NUM_DIRECTIONS * 2; i++)
        {
            if(std::abs(altitude - altitudeAt(ringPos)) > MAX_CASTLE_HEIGHT_DIFFERENCE)
                return flags | PLACE_HUT;
            ringPos = s2Map.neighbour(ringPos, i / 2);
        }
        return flags | PLACE_CASTLE;
    };

    for(unsigned i = 0; i < places.size(); i++)
        places[i] = static_cast<uint8_t>(calcPlace(i));
}
} // namespace

void calcS2Layers(ArchivItem_Map& map)
{
    const S2Map s2Map(map);
    calcAnimals(map);
    calcAreas(map, s2Map);
    calcBuildingPlaces(map, s2Map);
}

std::vector<unsigned> getPlayersWithoutSpaceInS2(const ArchivItem_Map& map)
{
    const auto& objectTypes = map.getLayer(MapLayer::ObjectType);
    const auto& objectIndices = map.getLayer(MapLayer::ObjectIndex);
    const auto& places = map.getLayer(MapLayer::BuildingQuality);
    std::vector<unsigned> result;
    for(unsigned i = 0; i < places.size(); i++)
    {
        // Players that the original game doesn't have are reported in another message
        if(objectTypes[i] == 0x80 && objectIndices[i] < ArchivItem_Map_Header::maxPlayers
           && (places[i] & PLACE_SIZE_MASK) < PLACE_HUT)
            result.push_back(objectIndices[i]);
    }
    std::sort(result.begin(), result.end());
    return result;
}
