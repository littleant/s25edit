// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CGame.h"
#include "CMap.h"
#include "MapEditing.h"
#include "MapFile.h"
#include "dialogs/ToolMenus.h"
#include "dialogs/ToolWindow.h"
#include "helpers.h"
#include "gameData/TerrainDesc.h"
#include "s25util/tmpFile.h"
#include <libsiedler2/Archiv.h>
#include <libsiedler2/ArchivItem_Map.h>
#include <libsiedler2/ArchivItem_Map_Header.h>
#include <boost/test/unit_test.hpp>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <random>
#include <set>
#include <vector>

namespace bfs = boost::filesystem;
using libsiedler2::ArchivItem_Map;
using libsiedler2::ArchivItem_Map_Header;
using libsiedler2::MapLayer;

namespace {
using Content = std::vector<MapNode>;

Content getContent(const MapData& map)
{
    return map.vertex;
}

/// Returns the positions of the headquarters after checking that each player has only one
Headquarters getCheckedHQs(CMap& map)
{
    std::array<unsigned, MAXPLAYERS> numHeadquarters{};
    for(const MapNode& node : map.getMap().vertex)
    {
        if(isHeadquarters(node))
            numHeadquarters[node.objectType]++;
    }
    BOOST_TEST(*std::max_element(numHeadquarters.begin(), numHeadquarters.end()) <= 1u);
    return getHeadquarters(map.getMap());
}

struct ToolUse
{
    Tool tool;
    /// Key that is held while using the tool
    SDL_Keycode key = SDLK_UNKNOWN;
};
const Tool animalTool{ToolKind::Animal, {{0x01}}};
const std::vector<ToolUse> toolUses = {
  {{}},
  {{}, SDLK_LSHIFT},
  {{}, SDLK_LALT},
  {{}, SDLK_b},
  {{}, SDLK_h},
  {{}, SDLK_LCTRL},
  {{ToolKind::Terrain, {{TRIANGLE_TEXTURE_MINING1}}}},
  {{ToolKind::Terrain, {{TRIANGLE_TEXTURE_WATER}}}},
  {{ToolKind::Object, {{0x30, 0xC4}, {0x70, 0xC4}, {0xB0, 0xC4}}}},
  {{ToolKind::Object, {{0x01, 0xCC}, {0x02, 0xCD}}}},
  {{ToolKind::Object, {{0x05, 0xC8}}}},
  {{ToolKind::Resource, {{0x51}}}},
  {{ToolKind::Resource, {{0x51}}}, SDLK_LSHIFT},
  {animalTool},
  {{ToolKind::Headquarters, {{3}}, true}},
  {{ToolKind::Headquarters, {{3}}, true}, SDLK_LSHIFT},
};

/// Select the last tool of a window for greenland with the mouse and return it
Tool clickLastTool(ToolWindow& window)
{
    struct FrameSizes : CWindow
    {
        using CWindow::getFrameSizes;
    };

    const ToolMenu menu = getToolMenu(window.getId(), MAP_GREENLAND);
    const unsigned index = menu.entries.size() - 1;
    const Position cell(index % menu.numColumns, index / menu.numColumns);
    const BorderSizes frame = FrameSizes::getFrameSizes();
    const Position pos = window.getRect().getOrigin() + Position(frame.left, frame.top) + cell * Position(menu.cellSize)
                         + Position(menu.cellSize / 2u);
    SDL_MouseButtonEvent button{};
    button.button = SDL_BUTTON_LEFT;
    button.x = pos.x;
    button.y = pos.y;
    for(const Uint8 state : {SDL_PRESSED, SDL_RELEASED})
    {
        button.state = state;
        window.onMouseButton(button);
    }
    return menu.entries.back().tool;
}

void setKey(CMap& map, SDL_Keycode key, bool isPressed, bool isRepeated = false)
{
    SDL_KeyboardEvent event{};
    event.type = isPressed ? SDL_KEYDOWN : SDL_KEYUP;
    event.repeat = isRepeated;
    event.keysym.sym = key;
    map.onKey(event);
}

void click(CMap& map, const ToolUse& toolUse, Position pos)
{
    map.setTool(toolUse.tool);
    setKey(map, toolUse.key, true);
    map.setCursorPoint(pos);
    map.startModifying();
    map.stopModifying();
    setKey(map, toolUse.key, false);
}

Tool makeHQTool(unsigned player)
{
    return {ToolKind::Headquarters, {{static_cast<Uint8>(player)}}, true};
}

void placeHQ(CMap& map, unsigned player, Position pos)
{
    click(map, {makeHQTool(player)}, pos);
}

/// Save the map and read the file
const ArchivItem_Map& saveAndRead(CMap& map, libsiedler2::Archiv& archiv)
{
    TmpFile file(".swd");
    file.close();
    BOOST_TEST_REQUIRE(saveMapFile(file.filePath, map.getMap()).success);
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
            OpenedMap map(loadMapFile(filepath).value(), filepath);
            const Content content = getContent(map.getMap());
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
            BOOST_TEST((getContent(map.getMap()) == content));
        }
    }
}

BOOST_AUTO_TEST_CASE(MirroringKeepsOreAndCorrectsItNextToTheMirrorLines)
{
    // Upper left part: Mountain with gold up to the mirror lines
    MapData newMap = createMap(Extent(32, 32), MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0, 0);
    for(int y = 0; y < 16; y++)
    {
        for(int x = 0; x < 16; x++)
            setTerrain(newMap, {x, y}, TRIANGLE_TEXTURE_MINING1, true, true);
    }
    OpenedMap map(std::move(newMap));
    for(MapNode& node : map.getMap().vertex)
    {
        if(node.resource == 0x40)
            node.resource = 0x55;
    }
    const auto countOre = [&map] {
        const auto& nodes = map.getMap().vertex;
        return std::count_if(nodes.begin(), nodes.end(), [](const MapNode& node) { return node.resource == 0x55; });
    };
    BOOST_TEST(+map.getMap().getVertex(5, 8).resource == 0x55);
    BOOST_TEST(+map.getMap().getVertex(5, 16).resource == 0x00);
    const auto numOre = countOre();

    map.mirrorUpperHalfToLower();
    BOOST_TEST(+map.getMap().getVertex(5, 8).resource == 0x55);
    BOOST_TEST(+map.getMap().getVertex(5, 24).resource == 0x55);
    // Now inside of the mountain
    BOOST_TEST(+map.getMap().getVertex(5, 16).resource == 0x40);
    BOOST_TEST(+map.getMap().getVertex(5, 0).resource == 0x40);
    BOOST_TEST(countOre() == 2 * numOre);

    map.mirrorLeftHalfToRight();
    BOOST_TEST(+map.getMap().getVertex(26, 8).resource == 0x55);
    BOOST_TEST(+map.getMap().getVertex(15, 9).resource == 0x40);
    // The triangles centered on the mirror line keep their meadow
    BOOST_TEST(+map.getMap().getVertex(31, 9).resource == 0x00);
    BOOST_TEST(countOre() == 4 * numOre);

    map.undo();
    BOOST_TEST(countOre() == 2 * numOre);
    map.undo();
    BOOST_TEST(countOre() == numOre);
}

BOOST_AUTO_TEST_CASE(MirroringCorrectsFish)
{
    const auto hasCorrectResources = [](const MapData& map) {
        MapData corrected = map;
        for(int y = 0; y < static_cast<int>(map.size.y); y++)
        {
            for(int x = 0; x < static_cast<int>(map.size.x); x++)
                adjustResource(corrected, {x, y});
        }
        return corrected.vertex == map.vertex;
    };
    for(const Extent size : {Extent(32, 32), Extent(33, 34)})
    {
        // Land close to the mirror lines
        for(const Position land :
            {Position(10, 16), Position(10, 14), Position(10, 18), Position(10, 1), Position(16, 10), Position(14, 11),
             Position(18, 10), Position(1, 11), Position(31, 11)})
        {
            BOOST_TEST_CONTEXT("Width " << size.x << ", land at " << land.x << "," << land.y)
            {
                MapData map = createMap(size, MAP_GREENLAND, TRIANGLE_TEXTURE_WATER, 0, TRIANGLE_TEXTURE_WATER);
                setTerrain(map, land, TRIANGLE_TEXTURE_MEADOW1, true, true);
                BOOST_TEST_REQUIRE(hasCorrectResources(map));
                MapData mirrored = map;
                mirrorUpperHalf(mirrored);
                BOOST_TEST(hasCorrectResources(mirrored));
                mirrorLeftHalf(map);
                BOOST_TEST(hasCorrectResources(map));
            }
        }
    }
}

BOOST_AUTO_TEST_CASE(PaintingKeepsResourcesAroundTheBrush)
{
    MapData map = createMap(Extent(32, 32), MAP_GREENLAND, TRIANGLE_TEXTURE_WATER, 0, TRIANGLE_TEXTURE_WATER);
    // Loaded maps can have fish far away from land, where the editor doesn't place any
    for(MapNode& node : map.vertex)
        node.resource = 0x87;
    const Tool waterTool{ToolKind::Terrain, {{TRIANGLE_TEXTURE_WATER}}};
    std::set<unsigned> changedPoints;
    useTool(map, waterTool, {}, getBrushPoints({}, map, {10, 10}), changedPoints);
    BOOST_TEST(+map.getVertex(10, 10).resource == 0x00);
    // The right corner of the brush is at 11,10. Its triangles are outside of the brush
    BOOST_TEST(+map.getVertex(13, 10).resource == 0x87);
}

BOOST_AUTO_TEST_CASE(UndoOfMovedHeadquarters)
{
    OpenedMap map(createMap(Extent(128, 128), MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0, TRIANGLE_TEXTURE_MEADOW1));
    std::vector<Content> contents = {getContent(map.getMap())};
    std::vector<Headquarters> positions = {getCheckedHQs(map)};
    const auto save = [&] {
        contents.push_back(getContent(map.getMap()));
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
    map.setTool(makeHQTool(1));
    map.startModifying();
    for(int x = 40; x < 120; x += 10)
    {
        map.setCursorPoint({x, 60});
        // Can't be undone before the mouse button is released
        const Content content = getContent(map.getMap());
        map.undo();
        BOOST_TEST((getContent(map.getMap()) == content));
    }
    map.stopModifying();
    save();
    BOOST_TEST(getHeadquarters(map.getMap())[1]->x == 110);
    click(map, {makeHQTool(0), SDLK_LSHIFT}, {100, 100});
    save();
    BOOST_TEST(!getHeadquarters(map.getMap())[0]);

    const size_t numChanges = contents.size() - 1;
    for(unsigned round = 0; round < 2; round++)
    {
        for(size_t i = numChanges; i-- > 0;)
        {
            map.undo();
            BOOST_TEST((getContent(map.getMap()) == contents[i]), "Undo " << i);
            BOOST_TEST((getCheckedHQs(map) == positions[i]), "Undo " << i);
        }
        for(size_t i = 1; i <= numChanges; i++)
        {
            map.redo();
            BOOST_TEST((getContent(map.getMap()) == contents[i]), "Redo " << i);
            BOOST_TEST((getCheckedHQs(map) == positions[i]), "Redo " << i);
        }
    }
}

BOOST_AUTO_TEST_CASE(RandomChanges)
{
    std::mt19937 rng(1);
    OpenedMap map(makeMap(64, 64));
    std::vector<Content> contents = {getContent(map.getMap())};
    size_t current = 0;
    const auto saveChange = [&] {
        getCheckedHQs(map);
        Content content = getContent(map.getMap());
        // Nothing can be undone if nothing was changed
        if(content == contents[current])
            return;
        contents.resize(++current);
        contents.push_back(std::move(content));
    };
    for(unsigned round = 0; round < 20; round++)
    {
        for(unsigned i = 0; i < 40; i++)
        {
            // Place many headquarters
            const ToolUse toolUse =
              (rng() % 3 == 0) ? ToolUse{makeHQTool(rng() % 3)} : toolUses[rng() % toolUses.size()];
            click(map, toolUse, Position(rng() % 64, rng() % 64));
            saveChange();
        }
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
            BOOST_TEST_REQUIRE((getContent(map.getMap()) == contents[current]));
            getCheckedHQs(map);
        }
        for(unsigned i = 0; i < map.getMap().vertex.size(); i++)
        {
            const MapNode& node = map.getMap().vertex[i];
            const int y = i / 64, x = i % 64;
            const MapNode& right = map.getMap().getVertex((x + 1) % 64, y);
            const MapNode& lowerRight = map.getMap().getVertex((x + y % 2) % 64, (y + 1) % 64);
            const MapNode& lowerLeft = map.getMap().getVertex((x + 63 + y % 2) % 64, (y + 1) % 64);
            for(const MapNode* neighbor : {&right, &lowerRight, &lowerLeft})
                BOOST_TEST(std::abs(node.h - neighbor->h) <= 5, "Too steep at " << x << "," << y);
        }
        switch(round % 3)
        {
            case 0: map.turn(); break;
            case 1: map.mirrorUpperHalfToLower(); break;
            default: map.mirrorLeftHalfToRight(); break;
        }
        saveChange();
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
        OpenedMap edgeMap(
          createMap(Extent(size, size), MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0, TRIANGLE_TEXTURE_MEADOW1));
        OpenedMap middleMap(
          createMap(Extent(size, size), MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0, TRIANGLE_TEXTURE_MEADOW1));
        for(unsigned i = 0; i < toolUses.size(); i++)
        {
            BOOST_TEST_CONTEXT("Tool " << i << " at " << corner.x << "," << corner.y)
            {
                // Some tools use random objects
                std::srand(i);
                for(unsigned k = 0; k < 8; k++)
                    click(edgeMap, toolUses[i], corner);
                std::srand(i);
                for(unsigned k = 0; k < 8; k++)
                    click(middleMap, toolUses[i], middle);
                const Content edge = getContent(edgeMap.getMap()), center = getContent(middleMap.getMap());
                bool isEqual = true;
                for(int y = 0; y < size; y++)
                {
                    for(int x = 0; x < size; x++)
                        isEqual &= edge[y * size + x] == center[(y + offset.y) % size * size + (x + offset.x) % size];
                }
                BOOST_TEST(isEqual);
            }
        }
    }
}

BOOST_AUTO_TEST_CASE(ChangeLandscape)
{
    // A mountain meadow in Greenland, but snow in the winter world
    OpenedMap map(
      createMap(Extent(32, 32), MAP_GREENLAND, TRIANGLE_TEXTURE_MINING_MEADOW, 0, TRIANGLE_TEXTURE_MINING_MEADOW));
    const Content oldContent = getContent(map.getMap());
    const auto getKind = [&] { return map.getMap().getTerrain(TRIANGLE_TEXTURE_MINING_MEADOW)->kind; };
    BOOST_TEST((getKind() == TerrainKind::Mountain));
    map.setLandscape(MAP_WINTERLAND);
    BOOST_TEST((getKind() == TerrainKind::Snow));
    BOOST_TEST((getContent(map.getMap()) == oldContent));
    map.undo();
    BOOST_TEST((getKind() == TerrainKind::Mountain));
    map.redo();
    BOOST_TEST((getKind() == TerrainKind::Snow));
    map.setLandscape(MAP_GREENLAND);
    BOOST_TEST((getKind() == TerrainKind::Mountain));
}

BOOST_AUTO_TEST_CASE(ChangeLandscapeWithTerrainOnlyInWasteland)
{
    OpenedMap map(createMap(Extent(32, 32), MAP_WASTELAND, TRIANGLE_TEXTURE_COLOR, 0, TRIANGLE_TEXTURE_COLOR));
    const Content oldContent = getContent(map.getMap());
    map.setLandscape(MAP_GREENLAND);
    BOOST_TEST((getContent(map.getMap()) == oldContent));
    BOOST_TEST_REQUIRE(map.getMap().getTerrain(TRIANGLE_TEXTURE_COLOR));
    BOOST_TEST(map.getMap().getTerrain(TRIANGLE_TEXTURE_COLOR)->s2Id == TRIANGLE_TEXTURE_LAVA);
    // Saved as lava, so it can be opened again
    libsiedler2::Archiv archiv;
    const ArchivItem_Map& saved = saveAndRead(map, archiv);
    for(const auto layer : {MapLayer::Terrain1, MapLayer::Terrain2})
    {
        const auto& textures = saved.getLayer(layer);
        BOOST_TEST(std::all_of(textures.begin(), textures.end(),
                               [](Uint8 texture) { return texture == TRIANGLE_TEXTURE_LAVA; }));
    }
    map.setLandscape(MAP_WASTELAND);
    BOOST_TEST((getContent(map.getMap()) == oldContent));
    BOOST_TEST(map.getMap().getTerrain(TRIANGLE_TEXTURE_COLOR)->s2Id == TRIANGLE_TEXTURE_COLOR);
}

BOOST_AUTO_TEST_CASE(OpenMapWithSeveralHeadquarters)
{
    MapData newMap = makeMap(64, 64);
    for(const int x : {20, 40})
    {
        newMap.getVertex(x, 20).objectInfo = 0x80;
        newMap.getVertex(x, 20).objectType = 1;
    }
    OpenedMap map(std::move(newMap), "map.swd");
    BOOST_TEST((map.getPlayersWithRemovedHQs() == std::vector<unsigned>{1}));
    getCheckedHQs(map);
    BOOST_TEST(getHeadquarters(map.getMap())[1]->x == 40);
    // There is space for another one at the position of the removed one
    placeHQ(map, 0, {20, 20});
    BOOST_TEST(getHeadquarters(map.getMap())[0]->x == 20);
}

BOOST_AUTO_TEST_CASE(HeldKeysReplaceTheSelectedTool)
{
    OpenedMap map(makeMap());
    const Tool terrainTool{ToolKind::Terrain, {{TRIANGLE_TEXTURE_WATER}}};
    map.setTool(animalTool);
    const auto getKind = [&map] { return map.getActiveTool().kind; };

    // Released in a different order than pressed
    setKey(map, SDLK_LCTRL, true);
    BOOST_TEST((getKind() == ToolKind::Cut));
    setKey(map, SDLK_b, true);
    BOOST_TEST((getKind() == ToolKind::Cut));
    setKey(map, SDLK_LCTRL, false);
    BOOST_TEST((getKind() == ToolKind::Castle));
    setKey(map, SDLK_h, true);
    setKey(map, SDLK_b, false);
    BOOST_TEST((getKind() == ToolKind::Harbor));
    // Another tool is selected while the key is pressed
    map.setTool(terrainTool);
    BOOST_TEST((getKind() == ToolKind::Harbor));
    BOOST_TEST((map.getTool() == terrainTool));
    setKey(map, SDLK_h, false);
    BOOST_TEST((map.getActiveTool() == terrainTool));
}

BOOST_AUTO_TEST_CASE(HeldKeyChangesTheWholeMapOnce)
{
    MapData newMap = makeMap();
    newMap.vertex[0].h = MAX_VERTEX_HEIGHT;
    OpenedMap map(std::move(newMap));
    const Content oldContent = getContent(map.getMap());
    for(const SDL_Keycode key : {SDLK_r, SDLK_x, SDLK_y, SDLK_w})
    {
        setKey(map, key, true);
        setKey(map, key, true, true);
        setKey(map, key, false);
        map.undo();
        BOOST_TEST((getContent(map.getMap()) == oldContent));
        BOOST_TEST(map.getMap().type == MAP_GREENLAND);
    }
    // Repeating the key of the current landscape changes nothing anyway, so repeat the key of another one
    for(const SDL_Keycode key : {SDLK_o, SDLK_w})
    {
        setKey(map, key, true, true);
        BOOST_TEST(map.getMap().type == MAP_GREENLAND);
    }
}

BOOST_AUTO_TEST_CASE(ShiftAndAltKeysChangeTheHeightTool)
{
    OpenedMap map(makeMap());
    const Position pos(16, 16);
    const auto getHeight = [&] { return int(map.getMap().getVertex(pos).h); };
    const auto use = [&] {
        map.startModifying();
        map.stopModifying();
    };
    map.setBrush({});
    map.setCursorPoint(pos);
    const int height = getHeight();
    use();
    BOOST_TEST(getHeight() == height + 1);
    setKey(map, SDLK_LSHIFT, true);
    setKey(map, SDLK_LCTRL, true);
    use();
    BOOST_TEST(getHeight() == height + 1);
    setKey(map, SDLK_LCTRL, false);
    use();
    use();
    use();
    BOOST_TEST(getHeight() == height - 2);
    setKey(map, SDLK_LSHIFT, false);
    use();
    BOOST_TEST(getHeight() == height - 1);
}

BOOST_AUTO_TEST_CASE(HeldToolRepeatsAfterADelay)
{
    OpenedMap map(makeMap());
    const Position pos(16, 16);
    const auto getHeight = [&] { return int(map.getMap().getVertex(pos).h); };
    map.setBrush({});
    map.setCursorPoint(pos);
    const int height = getHeight();

    Uint32 time = SDL_GetTicks();
    map.startModifying();
    BOOST_TEST(getHeight() == height + 1);
    map.repeatTool(time + 200);
    BOOST_TEST(getHeight() == height + 1);
    // Much later, as it isn't known how long the calls took
    time += 10000;
    map.repeatTool(time);
    BOOST_TEST(getHeight() == height + 2);
    map.repeatTool(time + 149);
    BOOST_TEST(getHeight() == height + 2);
    map.repeatTool(time + 150);
    BOOST_TEST(getHeight() == height + 3);

    // The other direction also starts with a delay, which isn't restarted by the events of the held key
    time = SDL_GetTicks();
    setKey(map, SDLK_LSHIFT, true);
    map.repeatTool(time + 200);
    BOOST_TEST(getHeight() == height + 3);
    map.repeatTool(time + 10000);
    BOOST_TEST(getHeight() == height + 2);
    setKey(map, SDLK_LSHIFT, true, true);
    map.repeatTool(time + 10149);
    BOOST_TEST(getHeight() == height + 2);
    map.repeatTool(time + 10150);
    BOOST_TEST(getHeight() == height + 1);

    map.stopModifying();
    map.repeatTool(time + 20000);
    BOOST_TEST(getHeight() == height + 1);
    map.undo();
    BOOST_TEST(getHeight() == height);
}

BOOST_AUTO_TEST_CASE(MovedToolChangesEachPointOncePerRepeat)
{
    const Tool resourceTool{ToolKind::Resource, {{0x51}}};
    for(const ToolUse& toolUse : {ToolUse{{}}, ToolUse{{}, SDLK_LSHIFT}, ToolUse{resourceTool}})
    {
        const bool isResource = toolUse.tool == resourceTool;
        OpenedMap map(createMap(Extent(32, 32), MAP_GREENLAND, TRIANGLE_TEXTURE_MINING1, 0, TRIANGLE_TEXTURE_MINING1));
        const auto getValue = [&](int x) {
            const MapNode& node = map.getMap().getVertex(x, 16);
            return int(isResource ? node.resource : node.h);
        };
        const int step = toolUse.key == SDLK_LSHIFT ? -1 : 1;
        // The first amount of a resource is 1
        const int start = isResource ? 0x50 : GROUND_VERTEX_HEIGHT;

        map.setTool(toolUse.tool);
        setKey(map, toolUse.key, true);
        Brush brush;
        brush.size = 3;
        map.setBrush(brush);
        map.setCursorPoint({10, 16});
        const Uint32 time = SDL_GetTicks();
        map.startModifying();
        for(int x = 10; x <= 14; x++)
            map.setCursorPoint({x, 16});
        for(int x = 7; x <= 17; x++)
            BOOST_TEST(getValue(x) == start + step);
        // The points of a larger brush are changed at once
        setKey(map, SDLK_6, true);
        for(int x = 7; x <= 19; x++)
            BOOST_TEST(getValue(x) == start + step);
        map.repeatTool(time + 10000);
        BOOST_TEST(getValue(8) == start + step);
        BOOST_TEST(getValue(9) == start + 2 * step);
        BOOST_TEST(getValue(19) == start + 2 * step);
        map.stopModifying();
        setKey(map, toolUse.key, false);
    }
}

BOOST_AUTO_TEST_CASE(MovedToolLevelsEachPointOncePerRepeat)
{
    OpenedMap map(makeMap());
    const auto getHeight = [&] { return int(map.getMap().getVertex(10, 16).h); };
    map.setBrush({0});
    for(unsigned i = 0; i < 4; i++)
        click(map, {{}}, {10, 16});
    const int height = getHeight();
    map.setBrush({2});
    setKey(map, SDLK_LALT, true);
    map.startModifying();
    BOOST_TEST(getHeight() == height - 1);
    map.setCursorPoint({11, 16});
    BOOST_TEST(getHeight() == height - 1);
    map.repeatTool(SDL_GetTicks() + 10000);
    BOOST_TEST(getHeight() == height - 2);
    map.stopModifying();
}

BOOST_AUTO_TEST_CASE(MovingDoesNotDelayTheRepeat)
{
    OpenedMap map(makeMap());
    const auto getHeight = [&] { return int(map.getMap().getVertex(10, 16).h); };
    const int height = getHeight();
    map.setCursorPoint({10, 16});
    map.startModifying();
    const Uint32 time = SDL_GetTicks() + 10000;
    map.repeatTool(time);
    BOOST_TEST(getHeight() == height + 2);
    map.setCursorPoint({11, 16});
    BOOST_TEST(getHeight() == height + 2);
    map.repeatTool(time + 150);
    BOOST_TEST(getHeight() == height + 3);
    map.stopModifying();
}

BOOST_AUTO_TEST_CASE(HeldToolKeepsRandomValues)
{
    OpenedMap map(makeMap());
    Brush brush;
    brush.size = 5;
    map.setBrush(brush);
    map.setTool({ToolKind::Terrain, {{TRIANGLE_TEXTURE_MEADOW1}, {TRIANGLE_TEXTURE_MEADOW2}}});
    map.setCursorPoint({16, 16});
    const Uint32 time = SDL_GetTicks();
    map.startModifying();
    const Content content = getContent(map.getMap());
    map.repeatTool(time + 10000);
    BOOST_TEST((getContent(map.getMap()) == content));
    // The next click selects other ones
    map.stopModifying();
    map.startModifying();
    BOOST_TEST((getContent(map.getMap()) != content));
    map.stopModifying();
}

BOOST_AUTO_TEST_CASE(KeysLimitTheSelectedTool)
{
    OpenedMap map(createMap(Extent(32, 32), MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0, TRIANGLE_TEXTURE_MEADOW1));
    const auto press = [&map](SDL_Keycode key, unsigned times) {
        for(unsigned i = 0; i < times; i++)
            setKey(map, key, true);
    };
    const Tool granite = getToolMenu(WindowId::Landscape, MAP_GREENLAND).entries.front().tool;
    map.setTool(granite);
    press(SDLK_INSERT, 2);
    press(SDLK_PAGEDOWN, 2);
    std::set<unsigned> sizes;
    for(unsigned i = 0; i < 500; i++)
    {
        click(map, {granite}, {10, 10});
        sizes.insert(map.getMap().getVertex(10, 10).objectType);
        map.undo();
    }
    BOOST_TEST((sizes == std::set<unsigned>{3, 4}));
    // The smallest size can't exceed the largest one
    press(SDLK_PAGEDOWN, 10);
    click(map, {granite}, {10, 10});
    BOOST_TEST(+map.getMap().getVertex(10, 10).objectType == 4);

    // The heights have their own limits
    map.setTool({});
    press(SDLK_INSERT, 49);
    for(unsigned i = 0; i < 5; i++)
        click(map, {{}}, {20, 20});
    BOOST_TEST(+map.getMap().getVertex(20, 20).h == MAX_VERTEX_HEIGHT - 49);
}

BOOST_AUTO_TEST_CASE(UnsavedChanges)
{
    OpenedMap map(makeMap());
    BOOST_TEST(!map.hasUnsavedChanges());
    click(map, {{}}, {10, 10});
    BOOST_TEST(map.hasUnsavedChanges());
    map.undo();
    BOOST_TEST(!map.hasUnsavedChanges());
    map.redo();
    map.setSaved();
    BOOST_TEST(!map.hasUnsavedChanges());
    map.undo();
    BOOST_TEST(map.hasUnsavedChanges());
    map.setSaved();
    map.setAuthor("Author");
    BOOST_TEST(map.hasUnsavedChanges());
    map.setSaved();
    map.setLandscape(MAP_WINTERLAND);
    BOOST_TEST(map.hasUnsavedChanges());
}

BOOST_AUTO_TEST_CASE(OnlyRealChangesNeedAnAutosave)
{
    OpenedMap map(createMap(Extent(32, 32), MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0, TRIANGLE_TEXTURE_MEADOW1));
    map.undo();
    map.redo();
    BOOST_TEST(!map.wasChangedSinceAutosave());
    // There is nothing to remove and nothing that differs between both halves
    click(map, {{ToolKind::Cut}}, {10, 10});
    map.mirrorLeftHalfToRight();
    BOOST_TEST(!map.wasChangedSinceAutosave());

    click(map, {{}}, {10, 10});
    BOOST_TEST(map.wasChangedSinceAutosave());
    for(const auto change : {&CMap::undo, &CMap::redo, &CMap::mirrorLeftHalfToRight})
    {
        map.setAutosaved();
        (map.*change)();
        BOOST_TEST(map.wasChangedSinceAutosave());
    }
}

BOOST_AUTO_TEST_CASE(WindowsFollowLandscape)
{
    struct TestWindow : CWindow
    {
        TestWindow(CGame& game, unsigned& numChanges)
            : CWindow(game, WindowId::Trees, std::nullopt, Extent(100, 100), "", 0), numChanges(numChanges)
        {}
        void onLandscapeChanged() override { numChanges++; }
        unsigned& numChanges;
    };

    CGame& game = getGame();
    game.openMap(makeMap());
    unsigned numChanges = 0;
    // The window isn't drawn here, like a minimized one
    game.showWindow<TestWindow>(WindowId::Trees, numChanges);
    game.getMap()->setLandscape(MAP_WASTELAND);
    BOOST_TEST(numChanges == 1u);
    game.getMap()->undo();
    BOOST_TEST(numChanges == 2u);
    game.closeMap();
}

BOOST_AUTO_TEST_CASE(LandscapeChangeKeepsSelectedTool)
{
    CGame& game = getGame();
    game.openMap(makeMap());
    CMap& map = *game.getMap();
    for(const WindowId id : {WindowId::Terrain, WindowId::Trees, WindowId::Resources, WindowId::Landscape,
                             WindowId::SpecialObjects, WindowId::Animals})
    {
        ToolWindow window(game, id);
        const Tool tool = clickLastTool(window);
        BOOST_TEST_REQUIRE((map.getTool() == tool));

        // The winterland has the last tool of all windows except for the mixed palms
        const bool hasTool = id != WindowId::Trees;
        const Tool expected = hasTool ? tool : getToolMenu(id, MAP_WINTERLAND).entries.front().tool;
        map.setLandscape(MAP_WINTERLAND);
        window.onLandscapeChanged();
        BOOST_TEST((map.getTool() == expected));

        // The window remembers its tool while another one is used
        map.setTool({});
        map.setLandscape(MAP_GREENLAND);
        window.onLandscapeChanged();
        BOOST_TEST((map.getTool() == Tool{}));
        window.onActivate();
        BOOST_TEST((map.getTool() == expected));
    }
    game.closeMap();
}

BOOST_AUTO_TEST_CASE(ToolsInWindows)
{
    for(const MapType landscape : {MAP_GREENLAND, MAP_WASTELAND, MAP_WINTERLAND})
    {
        const MapData map = createMap(Extent(32, 32), landscape, TRIANGLE_TEXTURE_MEADOW1, 0, TRIANGLE_TEXTURE_MEADOW1);
        std::vector<Tool> allTools;
        for(const WindowId id : {WindowId::Terrain, WindowId::Trees, WindowId::Resources, WindowId::Landscape,
                                 WindowId::SpecialObjects, WindowId::Animals})
        {
            for(const ToolMenu::Entry& entry : getToolMenu(id, landscape).entries)
            {
                // A window recognizes its tool by the values
                BOOST_TEST((std::find(allTools.begin(), allTools.end(), entry.tool) == allTools.end()));
                allTools.push_back(entry.tool);
                BOOST_TEST_REQUIRE(!entry.tool.values.empty());
                for(const ToolValue& value : entry.tool.values)
                {
                    if(entry.tool.kind == ToolKind::Terrain)
                        BOOST_TEST(map.getTerrain(value.value));
                    BOOST_TEST((value.objectInfo != 0x00) == (entry.tool.kind == ToolKind::Object));
                }
            }
        }
    }
}

BOOST_AUTO_TEST_SUITE_END()
