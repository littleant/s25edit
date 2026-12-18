// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MapEditing.h"
#include "MapRules.h"
#include "helpers.h"
#include <boost/test/unit_test.hpp>
#include <array>
#include <ostream>

// Boost.Test prints the values of failed checks
static std::ostream& operator<<(std::ostream& out, BuildingPlace place)
{
    return out << "building place " << static_cast<int>(place);
}
static std::ostream& operator<<(std::ostream& out, ResourceKind kind)
{
    return out << "resource kind " << static_cast<int>(kind);
}

namespace {
MapData makeMeadow()
{
    return createMap(Extent(32, 32), MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0, TRIANGLE_TEXTURE_MEADOW1);
}

void fill(MapData& map, Uint8 terrain)
{
    for(MapNode& node : map.vertex)
        node.rsuTexture = node.usdTexture = terrain;
}
/// The numbers in the tests are the ones of getPointsAround
const Position center(10, 11);
} // namespace

BOOST_AUTO_TEST_SUITE(MapRules)

BOOST_AUTO_TEST_CASE(PointsAround)
{
    const MapData map = makeMeadow();
    const std::array<Position, 19> evenRow = {{{10, 10},
                                               {9, 9},
                                               {10, 9},
                                               {9, 10},
                                               {11, 10},
                                               {9, 11},
                                               {10, 11},
                                               {9, 8},
                                               {10, 8},
                                               {11, 8},
                                               {8, 9},
                                               {11, 9},
                                               {8, 10},
                                               {12, 10},
                                               {8, 11},
                                               {11, 11},
                                               {9, 12},
                                               {10, 12},
                                               {11, 12}}};
    BOOST_TEST((getPointsAround(map, {10, 10}) == evenRow));
    for(const Position point : {Position(5, 5), Position(0, 0), Position(31, 31), Position(0, 31)})
    {
        // The neighbors in opposite directions
        for(const auto& [there, back] : {std::pair(1, 6), std::pair(2, 5), std::pair(3, 4)})
        {
            BOOST_TEST((getPointAround(map, getPointAround(map, point, there), back) == point));
            BOOST_TEST((getPointAround(map, getPointAround(map, point, back), there) == point));
        }
        // Two steps
        BOOST_TEST((getPointAround(map, getPointAround(map, point, 1), 1) == getPointAround(map, point, 7)));
        BOOST_TEST((getPointAround(map, getPointAround(map, point, 4), 6) == getPointAround(map, point, 15)));
    }
}

BOOST_AUTO_TEST_CASE(NearestPointToPosition)
{
    MapData map = makeMeadow();
    // Steep slopes
    for(int i = 0; i < 100; i++)
    {
        raiseHeight(map, {0, 0});
        lowerHeight(map, {16, 31});
    }
    const Position size(map.size);
    for(int y = 0; y < size.y; y++)
    {
        for(int x = 0; x < size.x; x++)
        {
            const Position pos = map.getPixelPos({x, y});
            BOOST_TEST((map.findNearestPoint(pos) == Position(x, y)), x << "," << y);
            BOOST_TEST((map.findNearestPoint(pos - Position(map.getSizeInPixels())) == Position(x, y)));
        }
    }
    BOOST_TEST((map.findNearestPoint(map.getPixelPos({16, 10}) + Position(15, 9)) == Position(16, 10)));
}

BOOST_AUTO_TEST_CASE(BuildingPlaceDependsOnTerrain)
{
    MapData map = makeMeadow();
    BOOST_TEST(getBuildingPlace(map, center) == BuildingPlace::Castle);
    setTerrain(map, center, TRIANGLE_TEXTURE_MINING1, true, false);
    BOOST_TEST(getBuildingPlace(map, center) == BuildingPlace::Flag);
    setTerrain(map, center, TRIANGLE_TEXTURE_LAVA, true, false);
    BOOST_TEST(getBuildingPlace(map, center) == BuildingPlace::Nothing);
    for(const int terrain : {TRIANGLE_TEXTURE_MEADOW1, TRIANGLE_TEXTURE_MINING1})
    {
        fill(map, terrain);
        BOOST_TEST(getBuildingPlace(map, center)
                   == (terrain == TRIANGLE_TEXTURE_MINING1 ? BuildingPlace::Mine : BuildingPlace::Castle));
        // Only touches the flag of the building
        const Position flag = getPointAround(map, center, 6);
        setTerrain(map, flag, TRIANGLE_TEXTURE_LAVA, true, false);
        BOOST_TEST(getBuildingPlace(map, center) == BuildingPlace::Flag);
        setTerrain(map, flag, TRIANGLE_TEXTURE_WATER, true, false);
        BOOST_TEST(getBuildingPlace(map, center) > BuildingPlace::Flag);
    }
    fill(map, TRIANGLE_TEXTURE_WATER);
    BOOST_TEST(getBuildingPlace(map, center) == BuildingPlace::Nothing);
}

BOOST_AUTO_TEST_CASE(BuildingPlaceDependsOnHeight)
{
    const auto getPlace = [](Uint8 terrain, unsigned number, int heightDiff) {
        MapData map = makeMeadow();
        fill(map, terrain);
        map.getVertex(getPointAround(map, center, number)).h += heightDiff;
        return getBuildingPlace(map, center);
    };
    for(unsigned i = 1; i < 19; i++)
    {
        BOOST_TEST_CONTEXT("Point " << i)
        {
            const int maxHigher = i == 6 ? 1 : (i < 7 ? 3 : 2);
            const int maxLower = i < 7 ? 3 : 2;
            const BuildingPlace smaller = i < 7 ? BuildingPlace::Flag : BuildingPlace::Small;
            BOOST_TEST(getPlace(TRIANGLE_TEXTURE_MEADOW1, i, maxHigher) == BuildingPlace::Castle);
            BOOST_TEST(getPlace(TRIANGLE_TEXTURE_MEADOW1, i, maxHigher + 1) == smaller);
            BOOST_TEST(getPlace(TRIANGLE_TEXTURE_MEADOW1, i, -maxLower) == BuildingPlace::Castle);
            BOOST_TEST(getPlace(TRIANGLE_TEXTURE_MEADOW1, i, -maxLower - 1) == smaller);
            BOOST_TEST(getPlace(TRIANGLE_TEXTURE_MINING1, i, 4)
                       == (i == 6 ? BuildingPlace::Flag : BuildingPlace::Mine));
        }
    }
}

BOOST_AUTO_TEST_CASE(BuildingPlaceDependsOnObjects)
{
    const auto getPlace = [](unsigned number, Uint8 type, Uint8 info) {
        MapData map = makeMeadow();
        addObject(map, getPointAround(map, center, number), type, info);
        return getBuildingPlace(map, center);
    };
    BOOST_TEST(getPlace(0, 0x30, 0xC4) == BuildingPlace::Nothing);
    BOOST_TEST(getPlace(3, 0x30, 0xC4) == BuildingPlace::Small);
    BOOST_TEST(getPlace(6, 0x30, 0xC4) == BuildingPlace::Flag);
    BOOST_TEST(getPlace(3, 0x01, 0xCC) == BuildingPlace::Flag);
    BOOST_TEST(getPlace(12, 0x01, 0xCC) == BuildingPlace::Castle);
    // RTTR ignores trees and granite with other values
    BOOST_TEST(getPlace(0, 0x70, 0xC6) == BuildingPlace::Castle);
    BOOST_TEST(getPlace(0, 0x20, 0xC4) == BuildingPlace::Castle);
    BOOST_TEST(getPlace(3, 0x07, 0xCC) == BuildingPlace::Castle);
    // Mushrooms don't block, a stalagmite does
    BOOST_TEST(getPlace(0, 0x00, 0xC8) == BuildingPlace::Castle);
    BOOST_TEST(getPlace(0, 0x18, 0xC8) == BuildingPlace::Nothing);
    BOOST_TEST(getPlace(3, 0x18, 0xC8) == BuildingPlace::Medium);
    BOOST_TEST(getPlace(4, 0x18, 0xC8) == BuildingPlace::Castle);
    // Other headquarters
    BOOST_TEST(getPlace(0, 1, 0x80) == BuildingPlace::Castle);
    BOOST_TEST(getPlace(5, 1, 0x80) == BuildingPlace::Nothing);
    BOOST_TEST(getPlace(7, 1, 0x80) == BuildingPlace::Medium);
    BOOST_TEST(getPlace(17, 1, 0x80) == BuildingPlace::Flag);
    BOOST_TEST(getPlace(5, MAXPLAYERS, 0x80) == BuildingPlace::Castle);
    // No flag next to the flag of a headquarters
    for(const unsigned number : {7, 8, 10})
    {
        MapData map = makeMeadow();
        addObject(map, getPointAround(map, center, number), 1, 0x80);
        addObject(map, getPointAround(map, center, 18), 2, 0x80);
        BOOST_TEST(getBuildingPlace(map, center) == BuildingPlace::Nothing);
        addObject(map, getPointAround(map, center, 18), 0x00, 0x00);
        addObject(map, getPointAround(map, center, 4), 0x01, 0xCC);
        BOOST_TEST(getBuildingPlace(map, center) == BuildingPlace::Nothing);
    }
}

BOOST_AUTO_TEST_CASE(CastleRuinCoversSeveralPoints)
{
    MapData map = makeMeadow();
    addObject(map, center, 0x2F, 0xC8);
    for(unsigned i = 1; i < 19; i++)
    {
        const Position point = getPointAround(map, center, i);
        BOOST_TEST(!!getCoveringCastleRuin(map, point) == (i <= 3));
        BOOST_TEST(canAddObject(map, point, 0x30, 0xC4) == (i > 3));
        BOOST_TEST((getBuildingPlace(map, point) == BuildingPlace::Nothing) == (i <= 3));
    }
    removeObject(map, center);

    // It can't be placed if one of these points already has an object
    BOOST_TEST(canAddObject(map, center, 0x2F, 0xC8));
    for(unsigned i = 1; i < 19; i++)
    {
        const Position point = getPointAround(map, center, i);
        addObject(map, point, 0x00, 0xC8);
        BOOST_TEST(canAddObject(map, center, 0x2F, 0xC8) == (i > 3));
        BOOST_TEST(canAddObject(map, center, 0x2E, 0xC8));
        removeObject(map, point);
    }
}

BOOST_AUTO_TEST_CASE(Resources)
{
    MapData map = makeMeadow();
    BOOST_TEST(getPossibleResource(map, center) == ResourceKind::Water);
    fill(map, TRIANGLE_TEXTURE_MINING1);
    BOOST_TEST(getPossibleResource(map, center) == ResourceKind::MineResource);
    setTerrain(map, center, TRIANGLE_TEXTURE_MEADOW1, true, false);
    BOOST_TEST(getPossibleResource(map, center) == ResourceKind::Nothing);
    fill(map, TRIANGLE_TEXTURE_WATER);
    BOOST_TEST(getPossibleResource(map, center) == ResourceKind::Nothing);
    // The coast is near
    setTerrain(map, getPointAround(map, center, 12), TRIANGLE_TEXTURE_MEADOW1, true, true);
    BOOST_TEST(getPossibleResource(map, center) == ResourceKind::Fish);
}

BOOST_AUTO_TEST_CASE(Shading)
{
    MapData map = makeMeadow();
    BOOST_TEST(calcShading(map, center) == 0x40);
    map.getVertex(getPointAround(map, center, 2)).h += 2;
    BOOST_TEST(calcShading(map, center) == 0x40 + 18);
    map.getVertex(getPointAround(map, center, 2)).h += 20;
    BOOST_TEST(calcShading(map, center) == 0x80);
    map.getVertex(getPointAround(map, center, 14)).h += 50;
    BOOST_TEST(calcShading(map, center) == 0x00);
}

BOOST_AUTO_TEST_SUITE_END()
