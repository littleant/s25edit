// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "S2Layers.h"
#include "helpers.h"
#include <libsiedler2/Archiv.h>
#include <libsiedler2/ArchivItem_Map.h>
#include <libsiedler2/ArchivItem_Map_Header.h>
#include <boost/test/unit_test.hpp>
#include <algorithm>

using libsiedler2::ArchivItem_Map;
using libsiedler2::ArchivItem_Map_Header;
using libsiedler2::MapArea;
using libsiedler2::MapLayer;

namespace {
constexpr uint8_t TERRAIN_WATER = 0x05;
constexpr uint8_t TERRAIN_MEADOW = 0x08;
constexpr uint8_t TERRAIN_MOUNTAIN = 0x01;
constexpr uint8_t TERRAIN_LAVA = 0x10;
constexpr uint8_t GROUND = 0x0A;

/// Flat map with only one terrain
struct MapFixture
{
    ArchivItem_Map map;

    void create(uint16_t width, uint16_t height, uint8_t terrain)
    {
        auto header = std::make_unique<ArchivItem_Map_Header>();
        header->setWidth(width);
        header->setHeight(height);
        map.init(std::move(header));
        for(const auto layer : {MapLayer::Terrain1, MapLayer::Terrain2})
            std::fill(map.getLayer(layer).begin(), map.getLayer(layer).end(), terrain);
        std::fill(map.getLayer(MapLayer::Altitude).begin(), map.getLayer(MapLayer::Altitude).end(), GROUND);
    }
    void checkArea(unsigned index, MapArea::Type type, unsigned x, unsigned y, unsigned size) const
    {
        const MapArea area = map.getHeader().getArea(index);
        BOOST_TEST((area.type == type));
        BOOST_TEST(area.x == x);
        BOOST_TEST(area.y == y);
        BOOST_TEST(area.size == size);
    }
    unsigned place(unsigned short x, unsigned short y) const
    {
        return map.getMapDataAt(MapLayer::BuildingQuality, x, y);
    }
};
} // namespace

BOOST_FIXTURE_TEST_SUITE(S2Layers, MapFixture)

BOOST_AUTO_TEST_CASE(SameAsInFilesOfOriginalEditor)
{
    unsigned numIdentical = 0;
    const auto maps = getRttrMaps();
    for(const auto& filepath : maps)
    {
        libsiedler2::Archiv archiv, expectedArchiv;
        readMap(filepath, archiv);
        const ArchivItem_Map& expected = readMap(filepath, expectedArchiv);
        auto& calculated = dynamic_cast<ArchivItem_Map&>(*archiv[0]);
        calcS2Layers(calculated);
        if(calculated.getLayer(MapLayer::BuildingQuality) == expected.getLayer(MapLayer::BuildingQuality)
           && calculated.getLayer(MapLayer::Lakes) == expected.getLayer(MapLayer::Lakes))
            numIdentical++;
    }
    // The other maps were created with other programs that don't calculate these values
    BOOST_TEST(numIdentical > maps.size() * 3 / 4);
}

BOOST_AUTO_TEST_CASE(Animals)
{
    create(32, 20, TERRAIN_MEADOW);
    map.extraInfo = {{1, 2, 3}};
    map.setMapDataAt(MapLayer::Animals, 31, 2, 6);
    map.setMapDataAt(MapLayer::Animals, 5, 19, 1);
    // Invalid values
    map.setMapDataAt(MapLayer::Animals, 6, 5, 7);
    map.setMapDataAt(MapLayer::Animals, 7, 5, 0xFF);
    calcS2Layers(map);
    BOOST_TEST_REQUIRE(map.extraInfo.size() == 2u);
    BOOST_TEST(map.extraInfo[0].id == 6);
    BOOST_TEST(map.extraInfo[0].x == 31);
    BOOST_TEST(map.extraInfo[0].y == 2);
    BOOST_TEST(map.extraInfo[1].id == 1);
    BOOST_TEST(map.extraInfo[1].x == 5);
    BOOST_TEST(map.extraInfo[1].y == 19);
}

BOOST_AUTO_TEST_CASE(Areas)
{
    create(32, 32, TERRAIN_WATER);
    calcS2Layers(map);
    checkArea(0, MapArea::Type::Water, 0, 0, 32 * 32);
    checkArea(1, MapArea::Type::Unused, 0, 0, 0);

    // A single triangle of land touches 3 points. The bits for harbors are ignored
    map.setMapDataAt(MapLayer::Terrain2, 8, 8, TERRAIN_MEADOW | 0x40);
    map.getHeader().setArea(2, {MapArea::Type::Land, 1, 2, 3});
    calcS2Layers(map);
    checkArea(0, MapArea::Type::Water, 0, 0, 32 * 32 - 3);
    checkArea(1, MapArea::Type::Land, 8, 8, 3);
    checkArea(2, MapArea::Type::Unused, 0, 0, 0);
    BOOST_TEST(map.getMapDataAt(MapLayer::Lakes, 0, 0) == 0);
    BOOST_TEST(map.getMapDataAt(MapLayer::Lakes, 8, 8) == 1);

    // Lava is neither land nor water
    create(32, 32, TERRAIN_LAVA);
    calcS2Layers(map);
    checkArea(0, MapArea::Type::Unused, 0, 0, 0);
    BOOST_TEST(map.getMapDataAt(MapLayer::Lakes, 5, 5) == 254);
}

BOOST_AUTO_TEST_CASE(TooManyAreas)
{
    create(64, 64, TERRAIN_WATER);
    // 16 * 16 = 256 islands, the last one is larger
    for(unsigned short y = 0; y < 64; y += 4)
        for(unsigned short x = 0; x < 64; x += 4)
            map.setMapDataAt(MapLayer::Terrain2, x, y, TERRAIN_MEADOW);
    map.setMapDataAt(MapLayer::Terrain1, 60, 60, TERRAIN_MEADOW);
    calcS2Layers(map);
    unsigned numLand = 0, numWater = 0;
    for(unsigned i = 0; i < ArchivItem_Map_Header::maxAreas; i++)
    {
        const auto type = map.getHeader().getArea(i).type;
        numLand += type == MapArea::Type::Land;
        numWater += type == MapArea::Type::Water;
    }
    BOOST_TEST(numWater == 1u);
    BOOST_TEST(numLand == 249u);
    checkArea(249, MapArea::Type::Land, 60, 60, 4);
    BOOST_TEST(map.getMapDataAt(MapLayer::Lakes, 60, 60) == 249);
    BOOST_TEST(map.getMapDataAt(MapLayer::Lakes, 56, 60) == 254);
}

BOOST_AUTO_TEST_CASE(BuildingPlaces)
{
    create(32, 32, TERRAIN_MEADOW);
    map.setMapDataAt(MapLayer::ObjectType, 10, 10, 0xCC); // granite
    map.setMapDataAt(MapLayer::ObjectType, 20, 10, 0xC4); // tree
    map.setMapDataAt(MapLayer::Altitude, 10, 20, GROUND + 3);
    calcS2Layers(map);
    BOOST_TEST(place(1, 1) == 0x04u);
    BOOST_TEST(place(10, 10) == 0x78u);
    BOOST_TEST(place(11, 10) == 0x09u);
    BOOST_TEST(place(20, 10) == 0x68u);
    BOOST_TEST(place(21, 10) == 0x02u);
    // The flag of this building would be at the tree
    BOOST_TEST(place(19, 9) == 0x01u);
    BOOST_TEST(place(8, 20) == 0x02u);

    create(32, 32, TERRAIN_MOUNTAIN);
    calcS2Layers(map);
    BOOST_TEST(place(1, 1) == 0x0Du);
    create(32, 32, TERRAIN_WATER);
    calcS2Layers(map);
    BOOST_TEST(place(1, 1) == 0x78u);

    // Terrain 0x11 next to water, then next to water and swamp
    map.setMapDataAt(MapLayer::Terrain1, 8, 8, 0x11);
    calcS2Layers(map);
    BOOST_TEST(place(8, 8) == 0x09u);
    map.setMapDataAt(MapLayer::Terrain2, 8, 8, 0x03);
    calcS2Layers(map);
    BOOST_TEST(place(8, 8) == 0x78u);
}

BOOST_AUTO_TEST_CASE(HeadquartersWithoutSpace)
{
    create(32, 32, TERRAIN_MEADOW);
    const auto placeHQ = [this](unsigned short x, unsigned short y, uint8_t player) {
        map.setMapDataAt(MapLayer::ObjectType, x, y, 0x80);
        map.setMapDataAt(MapLayer::ObjectIndex, x, y, player);
    };
    placeHQ(5, 5, 2);
    placeHQ(15, 5, 1);
    placeHQ(25, 5, 0);
    calcS2Layers(map);
    BOOST_TEST(getPlayersWithoutSpaceInS2(map).empty());
    // Granite next to two of them
    map.setMapDataAt(MapLayer::ObjectType, 6, 5, 0xCC);
    map.setMapDataAt(MapLayer::ObjectType, 14, 5, 0xCC);
    calcS2Layers(map);
    BOOST_TEST((getPlayersWithoutSpaceInS2(map) == std::vector<unsigned>{1, 2}));
    // Players that the original game doesn't have
    placeHQ(5, 15, 7);
    placeHQ(15, 15, 0xFF);
    map.setMapDataAt(MapLayer::ObjectType, 6, 15, 0xCC);
    map.setMapDataAt(MapLayer::ObjectType, 14, 15, 0xCC);
    calcS2Layers(map);
    BOOST_TEST((getPlayersWithoutSpaceInS2(map) == std::vector<unsigned>{1, 2}));
}

BOOST_AUTO_TEST_SUITE_END()
