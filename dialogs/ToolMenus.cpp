// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ToolMenus.h"
#include "defines.h"
#include <stdexcept>
#include <utility>

namespace {
using Object = LandscapeObject;

const std::vector<ToolValue> pine = {{0x30, 0xC4}};
const std::vector<ToolValue> birch = {{0x70, 0xC4}};
const std::vector<ToolValue> oak = {{0xB0, 0xC4}};
const std::vector<ToolValue> palm1 = {{0xF0, 0xC4}};
const std::vector<ToolValue> palm2 = {{0x30, 0xC5}};
const std::vector<ToolValue> pineapple = {{0x70, 0xC5}};
const std::vector<ToolValue> cypress = {{0xB0, 0xC5}};
const std::vector<ToolValue> cherry = {{0xF0, 0xC5}};
const std::vector<ToolValue> fir = {{0x30, 0xC6}};
const std::vector<ToolValue> mixedWood = {{0x30, 0xC4}, {0x70, 0xC4}, {0xB0, 0xC4}};
const std::vector<ToolValue> mixedPalms = {{0x30, 0xC5}, {0xF0, 0xC4}};

Tool makeTreeTool(const std::vector<ToolValue>& trees)
{
    // The lowest bits are the picture the tree starts with, so that not all trees move in the same way
    constexpr unsigned numStartPictures = 8;
    Tool tool{ToolKind::Object};
    for(const ToolValue& tree : trees)
    {
        for(unsigned i = 0; i < numStartPictures; i++)
            tool.values.push_back({static_cast<Uint8>(tree.value + i), tree.objectInfo});
    }
    return tool;
}

Tool makeGraniteTool()
{
    Tool tool{ToolKind::Object};
    for(const Uint8 group : {0xCC, 0xCD})
    {
        for(Uint8 size = 1; size <= MAX_GRANITE_SIZE; size++)
            tool.values.push_back({size, group});
    }
    return tool;
}

/// Tool for similar landscape objects
Tool makeObjectTool(const std::vector<Object>& objects)
{
    Tool tool{ToolKind::Object};
    for(const Object object : objects)
        tool.values.push_back({static_cast<Uint8>(object), 0xC8});
    return tool;
}

std::vector<ToolMenu::Entry> getTerrainTools(MapType landscape)
{
    std::vector<ToolMenu::Entry> result;
    for(unsigned i = 0; i < selectableTerrains.size(); i++)
        result.push_back({getTerrainPicture(landscape, i), {ToolKind::Terrain, {{selectableTerrains[i]}}}});
    // There is no picture for this tool in the wasteland
    if(landscape != MAP_WASTELAND)
    {
        result.push_back(
          {getTerrainPicture(landscape, selectableTerrains.size()),
           {ToolKind::Terrain, {{TRIANGLE_TEXTURE_MEADOW1}, {TRIANGLE_TEXTURE_MEADOW2}, {TRIANGLE_TEXTURE_MEADOW3}}}});
    }
    return result;
}

std::vector<ToolMenu::Entry> getTreeTools(MapType landscape)
{
    switch(landscape)
    {
        case MAP_WASTELAND:
            return {{PICTURE_TREE_FLAPHAT, makeTreeTool(birch)},
                    {PICTURE_TREE_SPIDER, makeTreeTool(pine)},
                    {PICTURE_TREE_PINEAPPLE, makeTreeTool(pineapple)},
                    {PICTURE_TREE_CHERRY, makeTreeTool(cherry)}};
        case MAP_WINTERLAND:
            return {{PICTURE_TREE_PINE, makeTreeTool(pine)},
                    {PICTURE_TREE_BIRCH, makeTreeTool(birch)},
                    {PICTURE_TREE_CYPRESS, makeTreeTool(cypress)},
                    {PICTURE_TREE_FIR, makeTreeTool(fir)},
                    {PICTURE_TREE_WOOD_MIXED, makeTreeTool(mixedWood)}};
        default:
            return {{PICTURE_TREE_PINE, makeTreeTool(pine)},
                    {PICTURE_TREE_BIRCH, makeTreeTool(birch)},
                    {PICTURE_TREE_OAK, makeTreeTool(oak)},
                    {PICTURE_TREE_PALM1, makeTreeTool(palm1)},
                    {PICTURE_TREE_PALM2, makeTreeTool(palm2)},
                    {PICTURE_TREE_PINEAPPLE, makeTreeTool(pineapple)},
                    {PICTURE_TREE_CYPRESS, makeTreeTool(cypress)},
                    {PICTURE_TREE_CHERRY, makeTreeTool(cherry)},
                    {PICTURE_TREE_FIR, makeTreeTool(fir)},
                    {PICTURE_TREE_WOOD_MIXED, makeTreeTool(mixedWood)},
                    {PICTURE_TREE_PALM_MIXED, makeTreeTool(mixedPalms)}};
    }
}

std::vector<ToolMenu::Entry> getLandscapeTools(MapType landscape)
{
    const Tool deadTrees = makeObjectTool({Object::DeadTreeTrunk, Object::DeadTree});
    const Tool stones = makeObjectTool({Object::Stone1, Object::Stone2, Object::Stone3});
    const Tool cacti = makeObjectTool({Object::Cactus1, Object::Cactus2});
    const Tool pebbles = makeObjectTool({Object::Pebble1, Object::Pebble2, Object::Pebble3});
    const Tool bushes = makeObjectTool({Object::Bush2, Object::Bush3, Object::Bush4, Object::Bush1});
    const Tool shrubs = makeObjectTool({Object::Shrub1, Object::Shrub2, Object::Shrub3, Object::Shrub4});
    const Tool bones = makeObjectTool({Object::Bone1, Object::Bone2});
    const Tool mushrooms = makeObjectTool({Object::Mushroom1, Object::Mushroom2, Object::Mushroom3});
    // Same chances as in the original editor
    const Tool stalagmites = makeObjectTool({Object::Stalagmite1, Object::Stalagmite2, Object::Stalagmite2,
                                             Object::Stalagmite3, Object::Stalagmite3, Object::Stalagmite4,
                                             Object::Stalagmite5, Object::Stalagmite6, Object::Stalagmite7});

    const bool hasStalagmites = landscape == MAP_WASTELAND;
    std::vector<ToolMenu::Entry> result;
    if(landscape == MAP_WINTERLAND)
    {
        result = {{PICTURE_LANDSCAPE_GRANITE_WINTER, makeGraniteTool()},
                  {PICTURE_LANDSCAPE_TREE_DEAD_WINTER, deadTrees},
                  {PICTURE_LANDSCAPE_STONE_WINTER, stones},
                  {PICTURE_LANDSCAPE_PEBBLE_WINTER, pebbles},
                  {PICTURE_LANDSCAPE_BONE_WINTER, bones},
                  {PICTURE_LANDSCAPE_MUSHROOM_WINTER, mushrooms}};
    } else
    {
        result = {{PICTURE_LANDSCAPE_GRANITE, makeGraniteTool()},
                  {PICTURE_LANDSCAPE_TREE_DEAD, deadTrees},
                  {PICTURE_LANDSCAPE_STONE, stones},
                  {hasStalagmites ? PICTURE_LANDSCAPE_STALAGMITE : PICTURE_LANDSCAPE_CACTUS,
                   hasStalagmites ? stalagmites : cacti},
                  {PICTURE_LANDSCAPE_PEBBLE, pebbles},
                  {PICTURE_LANDSCAPE_BUSH, bushes},
                  {PICTURE_LANDSCAPE_SHRUB, shrubs},
                  {PICTURE_LANDSCAPE_BONE, bones},
                  {PICTURE_LANDSCAPE_MUSHROOM, mushrooms}};
    }
    // The original editor has no pictures for these objects
    for(const ToolMenu::Entry& entry : {
          ToolMenu::Entry{MAPPIC_FLOWERS, makeObjectTool({Object::Flowers})},
          ToolMenu::Entry{MAPPIC_ROCK4, makeObjectTool({Object::BigRock})},
          ToolMenu::Entry{MIS1BOBS_TREE2, makeObjectTool({Object::BigDeadTree1, Object::BigDeadTree2})},
          ToolMenu::Entry{MAPPIC_STONE5, makeObjectTool({Object::Stone4, Object::Stone5})},
          ToolMenu::Entry{MIS1BOBS_SKELETON, makeObjectTool({Object::RibCage})},
          // Much small grass, some big grass and a few blue flowers
          ToolMenu::Entry{MAPPIC_SHRUB5,
                          makeObjectTool({Object::SmallGrass, Object::SmallGrass, Object::SmallGrass,
                                          Object::SmallGrass, Object::SmallGrass, Object::SmallGrass, Object::BigGrass,
                                          Object::BigGrass, Object::BigGrass, Object::BlueFlowers})},
          ToolMenu::Entry{MAPPIC_SNOWMAN, makeObjectTool({Object::Snowman})},
        })
        result.push_back(entry);
    return result;
}

std::vector<ToolMenu::Entry> getSpecialObjectTools()
{
    std::vector<ToolMenu::Entry> result = {
      {MIS2BOBS_GUARDHOUSE, makeObjectTool({Object::GuardhouseRuin})},
      {MIS2BOBS_GUARDTOWER, makeObjectTool({Object::GuardTowerRuin})},
      {MIS2BOBS_FORTRESS, makeObjectTool({Object::CastleRuin})},
      {MIS2BOBS_TENT, makeObjectTool({Object::Tent})},
      {MAPPIC_GATE, makeObjectTool({Object::Gate})},
      {MAPPIC_GATE_OPEN, makeObjectTool({Object::OpenGate})},
      {MIS5BOBS_CAVE, makeObjectTool({Object::Cave})},
      {MIS0BOBS_SHIP, makeObjectTool({Object::StrandedShip})},
      {MIS3BOBS_VIKING, makeObjectTool({Object::VikingWithBoat})},
      {MIS5BOBS_SKELETON1, makeObjectTool({Object::WhaleSkeleton1, Object::WhaleSkeleton2})},
      {MIS2BOBS_PUPPY, makeObjectTool({Object::Doll})},
      {MIS4BOBS_SCROLLS, makeObjectTool({Object::Scrolls})}};
    // Most of them are too large to place several next to each other
    for(ToolMenu::Entry& entry : result)
        entry.tool.usesSinglePoint = true;
    return result;
}

std::vector<ToolMenu::Entry> getResourceTools()
{
    return {{PICTURE_RESOURCE_GOLD, {ToolKind::Resource, {{0x51}}}},
            {PICTURE_RESOURCE_ORE, {ToolKind::Resource, {{0x49}}}},
            {PICTURE_RESOURCE_COAL, {ToolKind::Resource, {{0x41}}}},
            {PICTURE_RESOURCE_GRANITE, {ToolKind::Resource, {{0x59}}}}};
}

std::vector<ToolMenu::Entry> getAnimalTools()
{
    return {
      {PICTURE_ANIMAL_RABBIT, {ToolKind::Animal, {{0x01}}}}, {PICTURE_ANIMAL_FOX, {ToolKind::Animal, {{0x02}}}},
      {PICTURE_ANIMAL_STAG, {ToolKind::Animal, {{0x03}}}},   {PICTURE_ANIMAL_ROE, {ToolKind::Animal, {{0x04}}}},
      {PICTURE_ANIMAL_DUCK, {ToolKind::Animal, {{0x05}}}},   {PICTURE_ANIMAL_SHEEP, {ToolKind::Animal, {{0x06}}}}};
}
} // namespace

int getTerrainPicture(MapType landscape, unsigned index)
{
    const int firstPicture = landscape == MAP_WASTELAND  ? PICTURE_WASTELAND_TEXTURE_SNOW :
                             landscape == MAP_WINTERLAND ? PICTURE_WINTERLAND_TEXTURE_SNOW :
                                                           PICTURE_GREENLAND_TEXTURE_SNOW;
    return firstPicture + static_cast<int>(index);
}

ToolMenu getToolMenu(WindowId id, MapType landscape)
{
    constexpr Extent cellSize(34, 34);
    switch(id)
    {
        case WindowId::Terrain: return {"Terrain", {0, 0}, 6, cellSize, getTerrainTools(landscape)};
        case WindowId::Trees: return {"Trees", {230, 0}, 4, cellSize, getTreeTools(landscape)};
        case WindowId::Landscape: return {"Landscape", {390, 0}, 3, cellSize, getLandscapeTools(landscape)};
        case WindowId::SpecialObjects: return {"Special objects", {480, 245}, 4, {64, 58}, getSpecialObjectTools()};
        case WindowId::Animals: return {"Animals", {510, 0}, 3, cellSize, getAnimalTools()};
        case WindowId::Resources: return {"Resources", {0, 140}, 4, cellSize, getResourceTools()};
        default: throw std::invalid_argument("This window has no tools");
    }
}
