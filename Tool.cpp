// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Tool.h"
#include "MapEditing.h"
#include "defines.h"
#include <cstdlib>

namespace {
ToolValue selectValue(const Tool& tool)
{
    return tool.values[rand() % tool.values.size()];
}

/// Move the heights of all points towards their average
void levelHeights(MapData& map, const ToolOptions& options, const std::vector<BrushPoint>& points)
{
    int sum = 0;
    for(const BrushPoint& point : points)
        sum += map.getVertex(point.pos).h;
    const int average = sum / static_cast<int>(points.size());
    for(const BrushPoint& point : points)
    {
        // Only one step at a time, so that the user sees how the terrain is leveled
        if(map.getVertex(point.pos).h < average)
            raiseHeight(map, point.pos, options.maxHeight);
        if(map.getVertex(point.pos).h > average)
            lowerHeight(map, point.pos, options.minHeight);
    }
}

void useTool(MapData& map, const Tool& tool, const ToolOptions& options, const BrushPoint& point)
{
    switch(tool.kind)
    {
        case ToolKind::Height:
            if(options.isReversed)
                lowerHeight(map, point.pos, options.minHeight);
            else
                raiseHeight(map, point.pos, options.maxHeight);
            break;
        case ToolKind::Terrain:
            setTerrain(map, point.pos, selectValue(tool).value, point.fillBelow, point.fillRight);
            break;
        case ToolKind::Object:
        {
            const ToolValue object = selectValue(tool);
            if(canAddObject(map, point.pos, object.value, object.objectInfo))
                addObject(map, point.pos, object.value, object.objectInfo);
            break;
        }
        case ToolKind::Resource:
            if(options.isReversed)
                removeOre(map, point.pos);
            else
                addOre(map, point.pos, selectValue(tool).value);
            break;
        case ToolKind::Animal: addAnimal(map, point.pos, selectValue(tool).value); break;
        case ToolKind::Headquarters:
            if(options.isReversed)
                removeHeadquarters(map, point.pos);
            else
                placeHeadquarters(map, point.pos, selectValue(tool).value);
            break;
        case ToolKind::Cut:
            removeObject(map, point.pos);
            map.getVertex(point.pos).animal = 0x00;
            break;
        case ToolKind::Castle: makeSpaceForCastle(map, point.pos); break;
        case ToolKind::Harbor:
            makeSpaceForCastle(map, point.pos);
            addHarbor(map, point.pos);
            break;
    }
}
} // namespace

void useTool(MapData& map, const Tool& tool, const ToolOptions& options, const std::vector<BrushPoint>& points)
{
    if(points.empty())
        return;
    if(tool.kind == ToolKind::Height && options.isLeveling)
        levelHeights(map, options, points);
    else
    {
        for(const BrushPoint& point : points)
            useTool(map, tool, options, point);
    }
}

std::vector<CursorPicture> getCursorPictures(const Tool& tool, const ToolOptions& options)
{
    const auto centered = [](int picture) { return std::vector<CursorPicture>{{picture, Position(-10, -10)}}; };
    switch(tool.kind)
    {
        case ToolKind::Height:
            if(options.isLeveling)
                return {{CURSOR_SYMBOL_ARROW_UP, Position(-10, -10)}, {CURSOR_SYMBOL_ARROW_DOWN, Position(0, -7)}};
            return centered(options.isReversed ? CURSOR_SYMBOL_ARROW_DOWN : CURSOR_SYMBOL_ARROW_UP);
        case ToolKind::Terrain: return centered(CURSOR_SYMBOL_TEXTURE);
        case ToolKind::Object:
        {
            const Uint8 group = tool.values.front().objectInfo;
            const bool isTree = group >= 0xC4 && group <= 0xC6;
            return centered(isTree ? CURSOR_SYMBOL_TREE : CURSOR_SYMBOL_LANDSCAPE);
        }
        case ToolKind::Resource:
            return centered(options.isReversed ? CURSOR_SYMBOL_PICKAXE_MINUS : CURSOR_SYMBOL_PICKAXE_PLUS);
        case ToolKind::Animal: return centered(CURSOR_SYMBOL_ANIMAL);
        case ToolKind::Headquarters: return centered(CURSOR_SYMBOL_FLAG);
        case ToolKind::Cut: return centered(CURSOR_SYMBOL_SCISSORS);
        case ToolKind::Castle: return centered(MAPPIC_ARROWCROSS_RED_HOUSE_BIG);
        case ToolKind::Harbor: return centered(MAPPIC_ARROWCROSS_RED_HOUSE_HARBOUR);
    }
    return {};
}
