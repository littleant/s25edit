// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MapEditing.h"
#include "MapRules.h"
#include "helpers.h"
#include <boost/test/unit_test.hpp>
#include <algorithm>
#include <array>
#include <map>
#include <random>
#include <utility>
#include <vector>

namespace {
/// Position on the map that also has distinct values for the centers of the triangles:
/// x in halves of a triangle, y in thirds of a row
using FinePos = std::pair<int, int>;

/// Everything that belongs to a point or a triangle, by its position
struct MapContent
{
    /// Height, object type, animal and the flags stored with the terrain
    std::map<FinePos, std::array<int, 5>> points;
    std::map<FinePos, int> terrains;
};

MapContent getContent(const MapData& map)
{
    MapContent result;
    const Position size(map.size);
    const auto wrap = [size](int x, int y) {
        return FinePos(positiveModulo(x, 2 * size.x), positiveModulo(y, 3 * size.y));
    };
    for(int y = 0; y < size.y; y++)
    {
        for(int x = 0; x < size.x; x++)
        {
            const MapNode& node = map.getVertex(x, y);
            const int fineX = 2 * x + y % 2;
            const int fineY = 3 * y;
            result.points[wrap(fineX, fineY)] = {node.h, node.objectType, node.animal, node.rsuTexture >> 6,
                                                 node.usdTexture >> 6};
            // Corners: This point and its lower left and lower right neighbors
            result.terrains[wrap((fineX + (fineX - 1) + (fineX + 1)) / 3, (3 * fineY + 2 * 3) / 3)] =
              node.rsuTexture & TERRAIN_ID_MASK;
            // Corners: This point and its right and lower right neighbors
            result.terrains[wrap((fineX + (fineX + 2) + (fineX + 1)) / 3, (3 * fineY + 3) / 3)] =
              node.usdTexture & TERRAIN_ID_MASK;
        }
    }
    BOOST_TEST_REQUIRE(result.points.size() == map.vertex.size());
    BOOST_TEST_REQUIRE(result.terrains.size() == 2 * map.vertex.size());
    return result;
}

MapData createRandomMap(int width, int height)
{
    static std::mt19937 rng(42);
    MapData map = makeMap(width, height);
    for(MapNode& node : map.vertex)
    {
        node.h = rng() % 60;
        node.objectType = rng();
        node.animal = rng();
        node.rsuTexture = rng();
        node.usdTexture = rng();
    }
    return map;
}

const std::vector<std::pair<int, int>> mapSizes = {{8, 6}, {12, 8}, {6, 14}, {7, 10}};

/// Compare with the original content moved by the given function. Points and triangles on the kept side stay the same.
template<class T_GetSource>
void checkMoved(const MapData& original, const MapData& result, const T_GetSource& getSource)
{
    const MapContent before = getContent(original), after = getContent(result);
    for(const auto& [pos, value] : after.points)
        BOOST_TEST((value == before.points.at(getSource(pos))), "Point " << pos.first << "," << pos.second);
    for(const auto& [pos, value] : after.terrains)
        BOOST_TEST(value == before.terrains.at(getSource(pos)), "Triangle " << pos.first << "," << pos.second);
}
} // namespace

BOOST_AUTO_TEST_SUITE(MapEditing)

BOOST_AUTO_TEST_CASE(Turn)
{
    for(const auto& [width, height] : mapSizes)
    {
        const MapData original = createRandomMap(width, height);
        MapData map = original;
        turnMap(map);
        BOOST_TEST((map.size == original.size));
        const int lastX = 2 * width - 1, lastY = 3 * (height - 1), sizeY = 3 * height;
        checkMoved(original, map,
                   [=](FinePos pos) { return FinePos(lastX - pos.first, positiveModulo(lastY - pos.second, sizeY)); });
        // Turning it again gives the original map
        turnMap(map);
        checkMoved(original, map, [](FinePos pos) { return pos; });
    }
}

BOOST_AUTO_TEST_CASE(MirrorUpperHalf)
{
    for(const auto& [width, height] : mapSizes)
    {
        const MapData original = createRandomMap(width, height);
        MapData map = original;
        mirrorUpperHalf(map);
        const int sizeY = 3 * height;
        checkMoved(original, map,
                   [=](FinePos pos) { return 2 * pos.second > sizeY ? FinePos(pos.first, sizeY - pos.second) : pos; });
    }
}

BOOST_AUTO_TEST_CASE(MirrorLeftHalf)
{
    for(const auto& [width, height] : mapSizes)
    {
        const MapData original = createRandomMap(width, height);
        MapData map = original;
        mirrorLeftHalf(map);
        const int middle = width - 1, sizeX = 2 * width;
        checkMoved(original, map, [=](FinePos pos) {
            return pos.first > middle ? FinePos(positiveModulo(2 * middle - pos.first, sizeX), pos.second) : pos;
        });
    }
}

BOOST_AUTO_TEST_CASE(MirroringKeepsHeadquarters)
{
    const auto setObject = [](MapData& map, int x, int y, int type, int info) {
        map.getVertex(x, y).objectType = type;
        map.getVertex(x, y).objectInfo = info;
    };
    const auto hasObject = [](const MapData& map, int x, int y, int type, int info) {
        return map.getVertex(x, y).objectType == type && map.getVertex(x, y).objectInfo == info;
    };
    MapData map = makeMap(32, 32);
    setObject(map, 4, 5, 0, 0x80);     // in the kept half
    setObject(map, 27, 5, 0x30, 0xC4); // the same point mirrored to the right (odd rows: 30 - x)
    setObject(map, 4, 27, 0x30, 0xC4); // and down
    setObject(map, 20, 20, 1, 0x80);   // in both overwritten halves
    setObject(map, 20, 12, 0x30, 0xC4);
    setObject(map, 11, 20, 0x30, 0xC4);
    setObject(map, 8, 8, 0x30, 0xC4);

    MapData upper = map;
    mirrorUpperHalf(upper);
    BOOST_TEST(hasObject(upper, 4, 5, 0, 0x80));
    BOOST_TEST(hasObject(upper, 4, 27, 0, 0));
    BOOST_TEST(hasObject(upper, 20, 20, 1, 0x80));
    BOOST_TEST(hasObject(upper, 8, 24, 0x30, 0xC4));

    MapData left = map;
    mirrorLeftHalf(left);
    BOOST_TEST(hasObject(left, 4, 5, 0, 0x80));
    BOOST_TEST(hasObject(left, 26, 5, 0, 0));
    BOOST_TEST(hasObject(left, 20, 20, 1, 0x80));
    BOOST_TEST(hasObject(left, 23, 8, 0x30, 0xC4));
}

BOOST_AUTO_TEST_CASE(Heights)
{
    MapData map = makeMap(32, 32);
    for(int i = 0; i < 8; i++)
        raiseHeight(map, {10, 10});
    BOOST_TEST(+map.getVertex(10, 10).h == GROUND_VERTEX_HEIGHT + 8);
    // The neighbors are raised too, because slopes are limited
    for(unsigned i = 1; i < 19; i++)
    {
        const int expected = GROUND_VERTEX_HEIGHT + (i < 7 ? 3 : 0);
        BOOST_TEST(+map.getVertex(getPointAround(map, {10, 10}, i)).h == expected);
    }
    BOOST_TEST(+map.getVertex(9, 10).shading != 0x40);

    for(int i = 0; i < 100; i++)
        raiseHeight(map, {10, 10}, 0x20);
    BOOST_TEST(+map.getVertex(10, 10).h == 0x20);
    for(int i = 0; i < 100; i++)
        raiseHeight(map, {10, 10});
    BOOST_TEST(+map.getVertex(10, 10).h == MAX_VERTEX_HEIGHT);
    for(int i = 0; i < 100; i++)
        lowerHeight(map, {10, 10}, 0x05);
    BOOST_TEST(+map.getVertex(10, 10).h == 0x05);
    for(int i = 0; i < 100; i++)
        lowerHeight(map, {10, 10});
    BOOST_TEST(+map.getVertex(10, 10).h == MIN_VERTEX_HEIGHT);
}

BOOST_AUTO_TEST_CASE(SpaceForCastleAndHarbor)
{
    std::mt19937 rng(7);
    for(int round = 0; round < 50; round++)
    {
        MapData map = createMap(Extent(32, 32), MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0, TRIANGLE_TEXTURE_MEADOW1);
        for(int i = 0; i < 2000; i++)
            raiseHeight(map, Position(rng() % 32, rng() % 32));
        const Position pos(rng() % 32, rng() % 32);
        makeSpaceForCastle(map, pos);
        BOOST_TEST((getBuildingPlace(map, pos) == BuildingPlace::Castle));
        addHarbor(map, pos);
        BOOST_TEST(+map.getVertex(pos).rsuTexture == (TRIANGLE_TEXTURE_MEADOW1 | 0x40));
        makeSpaceForCastle(map, pos);
        BOOST_TEST(+map.getVertex(pos).rsuTexture == TRIANGLE_TEXTURE_MEADOW1);
        setTerrain(map, pos, TRIANGLE_TEXTURE_WATER, true, false);
        addHarbor(map, pos);
        BOOST_TEST(+map.getVertex(pos).rsuTexture == TRIANGLE_TEXTURE_WATER);
    }
}

BOOST_AUTO_TEST_CASE(ObjectsAndAnimals)
{
    MapData map = makeMap(32, 32);
    const Position pos(10, 10);
    addObject(map, pos, 0x30, 0xC4);
    BOOST_TEST(!canAddObject(map, pos, 0x30, 0xC4));
    removeObject(map, pos);
    BOOST_TEST(canAddObject(map, pos, 0x30, 0xC4));
    addAnimal(map, pos, 0x01);
    addAnimal(map, pos, 0x02);
    BOOST_TEST(+map.getVertex(pos).animal == 0x01);
    // Some maps contain invalid values, which aren't shown
    map.getVertex(pos).animal = 0xFF;
    addAnimal(map, pos, 0x02);
    BOOST_TEST(+map.getVertex(pos).animal == 0x02);
    // A headquarters is only removed by its own tool
    placeHeadquarters(map, pos, 3);
    removeObject(map, pos);
    BOOST_TEST((getHeadquarters(map)[3] == pos));
    removeHeadquarters(map, pos);
    BOOST_TEST(!getHeadquarters(map)[3]);
}

BOOST_AUTO_TEST_CASE(CastleRuinsDontOverlap)
{
    MapData map = makeMap(32, 32);
    const Position pos(10, 10);
    addObject(map, pos, 0x2F, 0xC8);
    // This one would also cover the point to the left of the first one
    const Position otherPos = getPointAround(map, getPointAround(map, pos, 3), 5);
    BOOST_TEST(!canAddObject(map, otherPos, 0x2F, 0xC8));
    BOOST_TEST(canAddObject(map, otherPos, 0x30, 0xC4));
}

BOOST_AUTO_TEST_CASE(TurningAndMirroringRemoveCastleRuinsOverHeadquarters)
{
    const auto countRuins = [](const MapData& map) {
        return std::count_if(map.vertex.begin(), map.vertex.end(),
                             [](const MapNode& node) { return isCastleRuin(node.objectType, node.objectInfo); });
    };
    const auto setHeadquarters = [](MapData& map, Position pos) {
        MapNode& node = map.getVertex(pos);
        node.objectType = 0x00;
        node.objectInfo = 0x80;
    };
    // After turning, the headquarters to the right of the castle ruin is on its left
    MapData map = makeMap(32, 32);
    const Position pos(10, 10);
    addObject(map, pos, 0x2F, 0xC8);
    setHeadquarters(map, getPointAround(map, pos, 4));
    turnMap(map);
    BOOST_TEST(countRuins(map) == 0);
    BOOST_TEST(getHeadquarters(map)[0].has_value());

    // Only the copied castle ruin covers the headquarters in the lower half
    map = makeMap(32, 32);
    addObject(map, pos, 0x2F, 0xC8);
    setHeadquarters(map, getPointAround(map, Position(10, 22), 3));
    mirrorUpperHalf(map);
    BOOST_TEST(countRuins(map) == 1);
    BOOST_TEST(getHeadquarters(map)[0].has_value());

    // Other objects stay, RTTR removes them
    map = makeMap(32, 32);
    addObject(map, pos, 0x2F, 0xC8);
    addObject(map, getPointAround(map, pos, 4), 0x30, 0xC4);
    turnMap(map);
    BOOST_TEST(countRuins(map) == 1);
}

BOOST_AUTO_TEST_CASE(PlaceHeadquarters)
{
    MapData map = makeMap(64, 64);
    placeHeadquarters(map, {20, 20}, 0);
    placeHeadquarters(map, {40, 20}, 0);
    BOOST_TEST((getHeadquarters(map)[0] == Position(40, 20)));
    BOOST_TEST(+map.getVertex(20, 20).objectInfo == 0);
    // Not enough space: next to another headquarters, on the same point and in the water
    for(const Position pos : {Position(41, 20), Position(40, 20), Position(1, 1)})
    {
        placeHeadquarters(map, pos, 1);
        BOOST_TEST(!getHeadquarters(map)[1]);
    }
    placeHeadquarters(map, {20, 20}, MAXPLAYERS);
    BOOST_TEST(+map.getVertex(20, 20).objectInfo == 0);
    // A headquarters with an invalid player number is an object that can be replaced or removed
    addObject(map, {20, 20}, MAXPLAYERS, 0x80);
    placeHeadquarters(map, {20, 20}, 1);
    BOOST_TEST((getHeadquarters(map)[1] == Position(20, 20)));
    addObject(map, {10, 10}, MAXPLAYERS, 0x80);
    removeObject(map, {10, 10});
    BOOST_TEST(+map.getVertex(10, 10).objectInfo == 0);
}

BOOST_AUTO_TEST_CASE(MineResources)
{
    MapData map = makeMap(32, 32);
    const Position pos(10, 10);
    const auto getResource = [&] { return static_cast<int>(map.getVertex(pos).resource); };
    BOOST_TEST(getResource() == 0x21);
    addMineResource(map, pos, 0x51);
    BOOST_TEST(getResource() == 0x21);
    for(const Position point : getPointsAround(map, pos))
        setTerrain(map, point, TRIANGLE_TEXTURE_MINING1, true, true);
    BOOST_TEST(getResource() == 0x40);
    for(int i = 1; i < 10; i++)
    {
        addMineResource(map, pos, 0x51);
        BOOST_TEST(getResource() == 0x50 + std::min(i, 7));
    }
    addMineResource(map, pos, 0x41);
    BOOST_TEST(getResource() == 0x41);
    removeMineResource(map, pos);
    BOOST_TEST(getResource() == 0x40);
    // Some maps contain 0 units of iron. Removing one must not change it to coal
    map.getVertex(pos).resource = 0x48;
    removeMineResource(map, pos);
    BOOST_TEST(getResource() == 0x40);

    // With limits. Values that are outside already are not changed in the wrong direction
    for(const int expected : {0x53, 0x54, 0x55, 0x55})
    {
        addMineResource(map, pos, 0x51, 3, 5);
        BOOST_TEST(getResource() == expected);
    }
    addMineResource(map, pos, 0x51, 1, 2);
    BOOST_TEST(getResource() == 0x55);
    for(const int expected : {0x54, 0x53, 0x53})
    {
        removeMineResource(map, pos, 3);
        BOOST_TEST(getResource() == expected);
    }
    removeMineResource(map, pos, 6);
    BOOST_TEST(getResource() == 0x53);
    addMineResource(map, pos, 0x41, 0, 0);
    BOOST_TEST(getResource() == 0x53);

    // Fish or water on a mountain, e.g. at the mirror line, becomes a mine resource without units
    for(const Uint8 resource : {0x21, 0x87})
    {
        map.getVertex(pos).resource = resource;
        removeMineResource(map, pos);
        BOOST_TEST(getResource() == 0x40);
    }
}

BOOST_AUTO_TEST_CASE(OnlyLastHeadquartersIsKept)
{
    MapData map = makeMap(32, 32);
    const auto setHQ = [&](int x, int y, int player) {
        map.getVertex(x, y).objectType = player;
        map.getVertex(x, y).objectInfo = 0x80;
    };
    BOOST_TEST(removeExtraHeadquarters(map).empty());
    setHQ(8, 8, 2);
    setHQ(16, 8, 0);
    BOOST_TEST(removeExtraHeadquarters(map).empty());
    setHQ(24, 8, 2);
    setHQ(8, 24, 2);
    setHQ(4, 4, 0);
    BOOST_TEST((removeExtraHeadquarters(map) == std::vector<unsigned>{0, 2}));
    for(int y = 0; y < static_cast<int>(map.size.y); y++)
    {
        for(int x = 0; x < static_cast<int>(map.size.x); x++)
        {
            const MapNode& node = map.getVertex(x, y);
            const bool hasHQ0 = x == 16 && y == 8, hasHQ2 = x == 8 && y == 24;
            BOOST_TEST(node.objectInfo == (hasHQ0 || hasHQ2 ? 0x80 : 0));
            BOOST_TEST(node.objectType == (hasHQ2 ? 2 : 0));
        }
    }
    // RTTR ignores invalid player numbers
    setHQ(4, 12, 0xFF);
    setHQ(4, 20, 0xFF);
    BOOST_TEST(removeExtraHeadquarters(map).empty());
    BOOST_TEST(+map.getVertex(4, 12).objectInfo == 0x80);
}

BOOST_AUTO_TEST_SUITE_END()
