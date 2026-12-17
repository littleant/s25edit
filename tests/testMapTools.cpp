// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CMap.h"
#include "MapFile.h"
#include "gameData/TerrainDesc.h"
#include "helpers.h"
#include "s25util/tmpFile.h"
#include <libsiedler2/Archiv.h>
#include <libsiedler2/ArchivItem_Map.h>
#include <libsiedler2/ArchivItem_Map_Header.h>
#include <boost/test/unit_test.hpp>
#include <algorithm>
#include <cstdlib>
#include <random>

namespace bfs = boost::filesystem;
using libsiedler2::ArchivItem_Map;
using libsiedler2::ArchivItem_Map_Header;
using libsiedler2::MapLayer;

namespace {
/// Everything the editor changes, calculates and shows
using Content = std::vector<std::array<int, 10>>;

Content getContent(const bobMAP& map)
{
    Content result;
    for(const MapNode& node : map.vertex)
    {
        result.push_back({node.h, node.z, node.rsuTexture, node.usdTexture, node.objectType, node.objectInfo,
                          node.animal, node.resource, node.shading, node.build});
    }
    return result;
}

using HQPositions = std::pair<std::array<Uint16, MAXPLAYERS>, std::array<Uint16, MAXPLAYERS>>;

/// Returns the known positions of the headquarters after checking them
HQPositions getCheckedHQs(CMap& map)
{
    HQPositions expected;
    expected.first.fill(0xFFFF);
    expected.second.fill(0xFFFF);
    for(const MapNode& node : map.getMap()->vertex)
    {
        // Some maps contain invalid player numbers, which the game ignores too
        if(node.objectInfo != 0x80 || node.objectType >= MAXPLAYERS)
            continue;
        BOOST_TEST(expected.first[node.objectType] == 0xFFFF, "Player " << +node.objectType << " has several HQs");
        expected.first[node.objectType] = node.VertexX;
        expected.second[node.objectType] = node.VertexY;
    }
    BOOST_TEST((expected.first == map.getPlayerHQx()));
    BOOST_TEST((expected.second == map.getPlayerHQy()));
    return expected;
}

struct Tool
{
    int mode, content = 0, content2 = 0;
};
const std::vector<Tool> tools = {{EDITOR_MODE_HEIGHT_RAISE},
                                 {EDITOR_MODE_HEIGHT_REDUCE},
                                 {EDITOR_MODE_HEIGHT_PLANE},
                                 {EDITOR_MODE_HEIGHT_MAKE_BIG_HOUSE},
                                 {EDITOR_MODE_TEXTURE_MAKE_HARBOUR},
                                 {EDITOR_MODE_TEXTURE, TRIANGLE_TEXTURE_MINING1},
                                 {EDITOR_MODE_TEXTURE, TRIANGLE_TEXTURE_WATER},
                                 {EDITOR_MODE_TREE, 0xFF, 0xC4},
                                 {EDITOR_MODE_LANDSCAPE, 0x01, 0xCC},
                                 {EDITOR_MODE_LANDSCAPE, 0x05, 0xC8},
                                 {EDITOR_MODE_CUT},
                                 {EDITOR_MODE_RESOURCE_RAISE, 0x51},
                                 {EDITOR_MODE_ANIMAL, 0x01},
                                 {EDITOR_MODE_FLAG, 3},
                                 {EDITOR_MODE_FLAG_DELETE}};

void selectTool(CMap& map, const Tool& tool)
{
    map.setMode(tool.mode);
    map.setModeContent(tool.content);
    map.setModeContent2(tool.content2);
}

void click(CMap& map, const Tool& tool, Position pos)
{
    selectTool(map, tool);
    map.setCursorVertex(pos);
    map.startModifying();
    map.modifyVertex();
    map.stopModifying();
}

void placeHQ(CMap& map, int player, Position pos)
{
    click(map, {EDITOR_MODE_FLAG, player}, pos);
}

/// Save the map and read the file
const ArchivItem_Map& saveAndRead(CMap& map, libsiedler2::Archiv& archiv)
{
    TmpFile file(".swd");
    file.close();
    BOOST_TEST_REQUIRE(saveMapFile(file.filePath, *map.getMap()).success);
    return readMap(file.filePath, archiv);
}

/// Types and sizes of all areas
std::vector<std::pair<int, unsigned>> getAreas(const ArchivItem_Map& map)
{
    std::vector<std::pair<int, unsigned>> result;
    for(unsigned i = 0; i < ArchivItem_Map_Header::maxAreas; i++)
    {
        const auto area = map.getHeader().getArea(i);
        result.emplace_back(static_cast<int>(area.type), area.size);
    }
    std::sort(result.begin(), result.end());
    return result;
}
} // namespace

BOOST_AUTO_TEST_SUITE(MapTools)

BOOST_AUTO_TEST_CASE(TurnRttrMaps)
{
    for(const bfs::path& filepath : getRttrMaps())
    {
        BOOST_TEST_CONTEXT("Map " << filepath)
        {
            CMap map(CMap::loadMap(filepath), filepath);
            const Content content = getContent(*map.getMap());
            libsiedler2::Archiv archiv, turnedArchiv;
            const ArchivItem_Map& original = saveAndRead(map, archiv);

            map.turn();
            getCheckedHQs(map);
            const ArchivItem_Map& turned = saveAndRead(map, turnedArchiv);
            // The same land and water areas are found, so all triangles still fit together
            BOOST_TEST((getAreas(original) == getAreas(turned)));
            BOOST_TEST(original.getHeader().getNumPlayers() == turned.getHeader().getNumPlayers());
            for(const auto layer : {MapLayer::Resources, MapLayer::Animals, MapLayer::ObjectType})
            {
                auto before = original.getLayer(layer);
                std::reverse(before.begin(), before.end());
                BOOST_TEST((before == turned.getLayer(layer)));
            }

            map.turn();
            BOOST_TEST((getContent(*map.getMap()) == content));
        }
    }
}

BOOST_AUTO_TEST_CASE(MirroringCorrectsResourcesOnlyOnTheMirrorLines)
{
    // Upper left part: Mountain with gold up to the mirror lines
    const auto createMap = [] {
        auto newMap = CMap::generateMap(32, 32, MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0);
        for(int y = 0; y < 16; y++)
        {
            for(int x = 0; x < 16; x++)
            {
                newMap->getVertex(x, y).rsuTexture = TRIANGLE_TEXTURE_MINING1;
                newMap->getVertex(x, y).usdTexture = TRIANGLE_TEXTURE_MINING1;
            }
        }
        return newMap;
    };
    CMap map(createMap(), "");
    for(MapNode& node : map.getMap()->vertex)
    {
        if(node.resource == 0x40)
            node.resource = 0x55;
    }
    const auto countOre = [&map] {
        const auto& nodes = map.getMap()->vertex;
        return std::count_if(nodes.begin(), nodes.end(), [](const MapNode& node) { return node.resource == 0x55; });
    };
    BOOST_TEST(+map.getMap()->getVertex(5, 8).resource == 0x55);
    BOOST_TEST(+map.getMap()->getVertex(5, 16).resource == 0x00);
    const auto numOre = countOre();

    map.mirrorUpperHalfToLower();
    BOOST_TEST(+map.getMap()->getVertex(5, 8).resource == 0x55);
    BOOST_TEST(+map.getMap()->getVertex(5, 24).resource == 0x55);
    // Now inside of the mountain
    BOOST_TEST(+map.getMap()->getVertex(5, 16).resource == 0x40);
    BOOST_TEST(+map.getMap()->getVertex(5, 0).resource == 0x40);
    BOOST_TEST(countOre() == 2 * numOre);

    map.mirrorLeftHalfToRight();
    BOOST_TEST(+map.getMap()->getVertex(26, 8).resource == 0x55);
    BOOST_TEST(+map.getMap()->getVertex(15, 9).resource == 0x40);
    // The triangles centered on the mirror line keep their meadow
    BOOST_TEST(+map.getMap()->getVertex(31, 9).resource == 0x00);
    BOOST_TEST(countOre() == 4 * numOre);

    // Can't be undone, so older changes can't either
    const Content content = getContent(*map.getMap());
    map.undo();
    BOOST_TEST((getContent(*map.getMap()) == content));
}

BOOST_AUTO_TEST_CASE(UndoOfMovedHeadquarters)
{
    CMap map(CMap::generateMap(128, 128, MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0), "");
    std::vector<Content> contents = {getContent(*map.getMap())};
    std::vector<HQPositions> positions = {getCheckedHQs(map)};
    const auto save = [&] {
        contents.push_back(getContent(*map.getMap()));
        positions.push_back(getCheckedHQs(map));
    };
    placeHQ(map, 0, {20, 20});
    save();
    placeHQ(map, 1, {60, 20});
    save();
    // Far away from the old position
    placeHQ(map, 0, {100, 100});
    save();
    // Dragged away from the clicked point
    selectTool(map, {EDITOR_MODE_FLAG, 1});
    map.startModifying();
    for(int x = 40; x < 120; x += 10)
    {
        map.setCursorVertex({x, 60});
        map.modifyVertex();
        // Can't be undone before the mouse button is released
        const Content content = getContent(*map.getMap());
        map.undo();
        BOOST_TEST((getContent(*map.getMap()) == content));
    }
    map.stopModifying();
    save();
    BOOST_TEST(map.getPlayerHQx()[1] == 110);
    click(map, {EDITOR_MODE_FLAG_DELETE}, {100, 100});
    save();
    BOOST_TEST(map.getPlayerHQx()[0] == 0xFFFF);

    const size_t numChanges = contents.size() - 1;
    for(unsigned round = 0; round < 2; round++)
    {
        for(size_t i = numChanges; i-- > 0;)
        {
            map.undo();
            BOOST_TEST((getContent(*map.getMap()) == contents[i]), "Undo " << i);
            BOOST_TEST((getCheckedHQs(map) == positions[i]), "Undo " << i);
        }
        for(size_t i = 1; i <= numChanges; i++)
        {
            map.redo();
            BOOST_TEST((getContent(*map.getMap()) == contents[i]), "Redo " << i);
            BOOST_TEST((getCheckedHQs(map) == positions[i]), "Redo " << i);
        }
    }
}

BOOST_AUTO_TEST_CASE(RandomChanges)
{
    std::mt19937 rng(1);
    CMap map(CMap::generateMap(64, 64), "");
    for(unsigned round = 0; round < 20; round++)
    {
        std::vector<Content> contents = {getContent(*map.getMap())};
        for(unsigned i = 0; i < 40; i++)
        {
            // Place many headquarters
            Tool tool = (rng() % 3 == 0) ? Tool{EDITOR_MODE_FLAG} : tools[rng() % tools.size()];
            if(tool.mode == EDITOR_MODE_FLAG)
                tool.content = rng() % 3;
            click(map, tool, Position(rng() % 64, rng() % 64));
            getCheckedHQs(map);
            contents.push_back(getContent(*map.getMap()));
        }
        size_t current = contents.size() - 1;
        for(unsigned i = 0; i < 200; i++)
        {
            if(rng() % 2 == 0)
            {
                map.undo();
                if(current > 0)
                    current--;
            } else
            {
                map.redo();
                if(current + 1 < contents.size())
                    current++;
            }
            BOOST_TEST_REQUIRE((getContent(*map.getMap()) == contents[current]));
            getCheckedHQs(map);
        }
        for(unsigned i = 0; i < map.getMap()->vertex.size(); i++)
        {
            const MapNode& node = map.getMap()->vertex[i];
            const int y = node.VertexY, x = node.VertexX;
            const MapNode& right = map.getMap()->getVertex((x + 1) % 64, y);
            const MapNode& lowerRight = map.getMap()->getVertex((x + y % 2) % 64, (y + 1) % 64);
            const MapNode& lowerLeft = map.getMap()->getVertex((x + 63 + y % 2) % 64, (y + 1) % 64);
            for(const MapNode* neighbor : {&right, &lowerRight, &lowerLeft})
                BOOST_TEST(std::abs(node.h - neighbor->h) <= 5, "Too steep at " << x << "," << y);
        }
        switch(round % 3)
        {
            case 0: map.turn(); break;
            case 1: map.mirrorUpperHalfToLower(); break;
            default: map.mirrorLeftHalfToRight(); break;
        }
        getCheckedHQs(map);
    }
}

BOOST_AUTO_TEST_CASE(SameResultAtTheMapEdge)
{
    constexpr int size = 64;
    for(const Position corner : {Position(0, 0), Position(size - 1, size - 1), Position(0, size - 1)})
    {
        // An even number of rows, because odd rows are shifted
        const Position offset(size / 2, size / 2);
        const Position middle = Position((corner.x + offset.x) % size, (corner.y + offset.y) % size);
        CMap edgeMap(CMap::generateMap(size, size, MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0), "");
        CMap middleMap(CMap::generateMap(size, size, MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0), "");
        for(unsigned i = 0; i < tools.size(); i++)
        {
            BOOST_TEST_CONTEXT("Tool " << i << " at " << corner.x << "," << corner.y)
            {
                // Some tools use random objects
                std::srand(i);
                for(unsigned k = 0; k < 8; k++)
                    click(edgeMap, tools[i], corner);
                std::srand(i);
                for(unsigned k = 0; k < 8; k++)
                    click(middleMap, tools[i], middle);
                const Content edge = getContent(*edgeMap.getMap()), center = getContent(*middleMap.getMap());
                bool isEqual = true;
                for(int y = 0; y < size; y++)
                {
                    for(int x = 0; x < size; x++)
                    {
                        isEqual &= edge[y * size + x] == center[(y + offset.y) % size * size + (x + offset.x) % size];
                    }
                }
                BOOST_TEST(isEqual);
            }
        }
    }
}

BOOST_AUTO_TEST_CASE(ChangeLandscape)
{
    // A mountain meadow in Greenland, but snow in the winter world
    CMap map(CMap::generateMap(32, 32, MAP_GREENLAND, TRIANGLE_TEXTURE_MINING_MEADOW, 0), "");
    const Content oldContent = getContent(*map.getMap());
    const auto getKind = [&] { return map.getMap()->getTerrain(TRIANGLE_TEXTURE_MINING_MEADOW)->kind; };
    BOOST_TEST((getKind() == TerrainKind::Mountain));
    map.setLandscape(MAP_WINTERLAND);
    BOOST_TEST((getKind() == TerrainKind::Snow));
    map.setLandscape(MAP_GREENLAND);
    BOOST_TEST((getContent(*map.getMap()) == oldContent));
}

BOOST_AUTO_TEST_CASE(OpenMapWithSeveralHeadquarters)
{
    auto newMap = CMap::generateMap(64, 64);
    for(const int x : {20, 40})
    {
        newMap->getVertex(x, 20).objectInfo = 0x80;
        newMap->getVertex(x, 20).objectType = 1;
    }
    CMap map(std::move(newMap), "map.swd");
    BOOST_TEST((map.getPlayersWithRemovedHQs() == std::vector<unsigned>{1}));
    getCheckedHQs(map);
    BOOST_TEST(map.getPlayerHQx()[1] == 40);
    // There is space for another one at the position of the removed one
    placeHQ(map, 0, {20, 20});
    BOOST_TEST(map.getPlayerHQx()[0] == 20);
}

BOOST_AUTO_TEST_SUITE_END()
