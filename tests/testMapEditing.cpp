// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CMap.h"
#include "MapEditing.h"
#include <boost/test/unit_test.hpp>
#include <map>
#include <random>
#include <utility>

namespace {
/// Position on the map that also has distinct values for the centers of the triangles:
/// x in halves of a triangle, y in thirds of a row
using FinePos = std::pair<int, int>;

/// Everything that belongs to a point or a triangle, by its position
struct MapContent
{
    /// Height, object type, resource and the flags stored with the terrain
    std::map<FinePos, std::array<int, 5>> points;
    std::map<FinePos, int> terrains;
};

MapContent getContent(const bobMAP& map)
{
    MapContent result;
    const auto wrap = [&](int x, int y) {
        return FinePos(positiveModulo(x, 2 * map.width), positiveModulo(y, 3 * map.height));
    };
    for(int y = 0; y < map.height; y++)
    {
        for(int x = 0; x < map.width; x++)
        {
            const MapNode& node = map.getVertex(x, y);
            const int fineX = 2 * x + y % 2;
            const int fineY = 3 * y;
            result.points[wrap(fineX, fineY)] = {node.h, node.objectType, node.resource, node.rsuTexture >> 6,
                                                 node.usdTexture >> 6};
            // Corners: This point and its lower left and lower right neighbors
            result.terrains[wrap((fineX + (fineX - 1) + (fineX + 1)) / 3, (3 * fineY + 2 * 3) / 3)] =
              node.rsuTexture & 0x3F;
            // Corners: This point and its right and lower right neighbors
            result.terrains[wrap((fineX + (fineX + 2) + (fineX + 1)) / 3, (3 * fineY + 3) / 3)] =
              node.usdTexture & 0x3F;
        }
    }
    BOOST_TEST_REQUIRE(result.points.size() == map.vertex.size());
    BOOST_TEST_REQUIRE(result.terrains.size() == 2 * map.vertex.size());
    return result;
}

std::unique_ptr<bobMAP> createRandomMap(int width, int height)
{
    static std::mt19937 rng(42);
    auto map = CMap::generateMap(width, height);
    for(MapNode& node : map->vertex)
    {
        node.h = rng() % 60;
        node.objectType = rng();
        node.resource = rng();
        node.rsuTexture = rng();
        node.usdTexture = rng();
    }
    return map;
}

const std::vector<std::pair<int, int>> mapSizes = {{8, 6}, {12, 8}, {6, 14}, {7, 10}};

/// Compare with the original content moved by the given function. Points and triangles on the kept side stay the same.
template<class T_GetSource>
void checkMoved(const bobMAP& original, const bobMAP& result, const T_GetSource& getSource)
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
        const auto original = createRandomMap(width, height);
        bobMAP map = *original;
        turnMap(map);
        BOOST_TEST(map.width == width);
        BOOST_TEST(map.height == height);
        const int lastX = 2 * width - 1, lastY = 3 * (height - 1), sizeY = 3 * height;
        checkMoved(*original, map,
                   [=](FinePos pos) { return FinePos(lastX - pos.first, positiveModulo(lastY - pos.second, sizeY)); });
        // Turning it again gives the original map
        turnMap(map);
        checkMoved(*original, map, [](FinePos pos) { return pos; });
    }
}

BOOST_AUTO_TEST_CASE(MirrorUpperHalf)
{
    for(const auto& [width, height] : mapSizes)
    {
        const auto original = createRandomMap(width, height);
        bobMAP map = *original;
        mirrorUpperHalf(map);
        const int sizeY = 3 * height;
        checkMoved(*original, map,
                   [=](FinePos pos) { return 2 * pos.second > sizeY ? FinePos(pos.first, sizeY - pos.second) : pos; });
    }
}

BOOST_AUTO_TEST_CASE(MirrorLeftHalf)
{
    for(const auto& [width, height] : mapSizes)
    {
        const auto original = createRandomMap(width, height);
        bobMAP map = *original;
        mirrorLeftHalf(map);
        const int middle = width - 1, sizeX = 2 * width;
        checkMoved(*original, map, [=](FinePos pos) {
            return pos.first > middle ? FinePos(positiveModulo(2 * middle - pos.first, sizeX), pos.second) : pos;
        });
    }
}

BOOST_AUTO_TEST_CASE(MirroringKeepsHeadquarters)
{
    const auto setObject = [](bobMAP& map, int x, int y, int type, int info) {
        map.getVertex(x, y).objectType = type;
        map.getVertex(x, y).objectInfo = info;
    };
    const auto hasObject = [](const bobMAP& map, int x, int y, int type, int info) {
        return map.getVertex(x, y).objectType == type && map.getVertex(x, y).objectInfo == info;
    };
    const auto map = CMap::generateMap(32, 32);
    setObject(*map, 4, 5, 0, 0x80);     // in the kept half
    setObject(*map, 27, 5, 0x30, 0xC4); // the same point mirrored to the right (odd rows: 30 - x)
    setObject(*map, 4, 27, 0x30, 0xC4); // and down
    setObject(*map, 20, 20, 1, 0x80);   // in both overwritten halves
    setObject(*map, 20, 12, 0x30, 0xC4);
    setObject(*map, 11, 20, 0x30, 0xC4);
    setObject(*map, 8, 8, 0x30, 0xC4);

    bobMAP upper = *map;
    mirrorUpperHalf(upper);
    BOOST_TEST(hasObject(upper, 4, 5, 0, 0x80));
    BOOST_TEST(hasObject(upper, 4, 27, 0, 0));
    BOOST_TEST(hasObject(upper, 20, 20, 1, 0x80));
    BOOST_TEST(hasObject(upper, 8, 24, 0x30, 0xC4));

    bobMAP left = *map;
    mirrorLeftHalf(left);
    BOOST_TEST(hasObject(left, 4, 5, 0, 0x80));
    BOOST_TEST(hasObject(left, 26, 5, 0, 0));
    BOOST_TEST(hasObject(left, 20, 20, 1, 0x80));
    BOOST_TEST(hasObject(left, 23, 8, 0x30, 0xC4));
}

BOOST_AUTO_TEST_CASE(OnlyLastHeadquartersIsKept)
{
    const auto map = CMap::generateMap(32, 32);
    const auto setHQ = [&](int x, int y, int player) {
        map->getVertex(x, y).objectType = player;
        map->getVertex(x, y).objectInfo = 0x80;
    };
    BOOST_TEST(removeExtraHeadquarters(*map).empty());
    setHQ(8, 8, 2);
    setHQ(16, 8, 0);
    BOOST_TEST(removeExtraHeadquarters(*map).empty());
    setHQ(24, 8, 2);
    setHQ(8, 24, 2);
    setHQ(4, 4, 0);
    BOOST_TEST((removeExtraHeadquarters(*map) == std::vector<unsigned>{0, 2}));
    for(int y = 0; y < map->height; y++)
    {
        for(int x = 0; x < map->width; x++)
        {
            const MapNode& node = map->getVertex(x, y);
            const bool hasHQ0 = x == 16 && y == 8, hasHQ2 = x == 8 && y == 24;
            BOOST_TEST(node.objectInfo == (hasHQ0 || hasHQ2 ? 0x80 : 0));
            BOOST_TEST(node.objectType == (hasHQ2 ? 2 : 0));
        }
    }
}

BOOST_AUTO_TEST_SUITE_END()
