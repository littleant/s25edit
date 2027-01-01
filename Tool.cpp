// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Tool.h"
#include "MapEditing.h"
#include "MapRules.h"
#include "defines.h"
#include "helpers/format.hpp"
#include <cstdlib>

namespace {
ToolValue selectValue(const std::vector<ToolValue>& values)
{
    return values[rand() % values.size()];
}

bool isGranite(const Tool& tool)
{
    return tool.kind == ToolKind::Object && ::isGranite(tool.values.front().value, tool.values.front().objectInfo);
}

ToolValue selectObject(const Tool& tool, const ToolOptions& options)
{
    if(!isGranite(tool))
        return selectValue(tool.values);
    std::vector<ToolValue> values;
    for(const ToolValue& value : tool.values)
    {
        if(value.value >= options.graniteSizes.min && value.value <= options.graniteSizes.max)
            values.push_back(value);
    }
    return selectValue(values);
}

/// Return false if the point is already marked
bool markAsChanged(const MapData& map, Position pos, std::set<unsigned>& changedPoints)
{
    return changedPoints.insert(pos.y * map.size.x + pos.x).second;
}

/// Move the heights of all points towards their average
void levelHeights(MapData& map, const ToolOptions& options, const std::vector<BrushPoint>& points,
                  std::set<unsigned>& changedPoints)
{
    int sum = 0;
    for(const BrushPoint& point : points)
        sum += map.getVertex(point.pos).h;
    const int average = sum / static_cast<int>(points.size());
    for(const BrushPoint& point : points)
    {
        if(!markAsChanged(map, point.pos, changedPoints))
            continue;
        // Only one step at a time, so that the user sees how the terrain is leveled
        if(map.getVertex(point.pos).h < average)
            raiseHeight(map, point.pos, options.heights.max);
        if(map.getVertex(point.pos).h > average)
            lowerHeight(map, point.pos, options.heights.min);
    }
}

void useTool(MapData& map, const Tool& tool, const ToolOptions& options, const BrushPoint& point)
{
    switch(tool.kind)
    {
        case ToolKind::Height:
            if(options.isReversed)
                lowerHeight(map, point.pos, options.heights.min);
            else
                raiseHeight(map, point.pos, options.heights.max);
            break;
        case ToolKind::Terrain:
            setTerrain(map, point.pos, selectValue(tool.values).value, point.fillBelow, point.fillRight);
            break;
        case ToolKind::Object:
        {
            const ToolValue object = selectObject(tool, options);
            if(canAddObject(map, point.pos, object.value, object.objectInfo))
                addObject(map, point.pos, object.value, object.objectInfo);
            break;
        }
        case ToolKind::Resource:
            if(options.isReversed)
                removeMineResource(map, point.pos, options.mineResourceAmounts.min);
            else
            {
                addMineResource(map, point.pos, selectValue(tool.values).value, options.mineResourceAmounts.min,
                                options.mineResourceAmounts.max);
            }
            break;
        case ToolKind::Animal: addAnimal(map, point.pos, selectValue(tool.values).value); break;
        case ToolKind::Headquarters:
            if(options.isReversed)
                removeHeadquarters(map, point.pos);
            else
                placeHeadquarters(map, point.pos, selectValue(tool.values).value);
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

void useTool(MapData& map, const Tool& tool, const ToolOptions& options, const std::vector<BrushPoint>& points,
             std::set<unsigned>& changedPoints)
{
    if(points.empty())
        return;
    if(tool.kind == ToolKind::Height && options.isLeveling)
    {
        levelHeights(map, options, points, changedPoints);
        return;
    }
    // Other tools leave the same result when they are used again
    const bool isCumulative = tool.kind == ToolKind::Height || tool.kind == ToolKind::Resource;
    for(const BrushPoint& point : points)
    {
        if(!isCumulative || markAsChanged(map, point.pos, changedPoints))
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
            const ToolValue& object = tool.values.front();
            return centered(getTree(object.value, object.objectInfo) ? CURSOR_SYMBOL_TREE : CURSOR_SYMBOL_LANDSCAPE);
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

ValueRange* getRange(ToolOptions& options, const Tool& tool)
{
    if(tool.kind == ToolKind::Height)
        return &options.heights;
    if(tool.kind == ToolKind::Resource)
        return &options.mineResourceAmounts;
    return isGranite(tool) ? &options.graniteSizes : nullptr;
}

std::string getLimitsText(const ToolOptions& options, const Tool& tool)
{
    const auto format = [](const char* name, const ValueRange& range, unsigned max) {
        return helpers::format("min. %s: %u/%u  max. %s: %u/%u", name, unsigned(range.min), max, name,
                               unsigned(range.max), max);
    };
    if(tool.kind == ToolKind::Resource)
        return format("resources", options.mineResourceAmounts, MAX_MINE_RESOURCE_AMOUNT);
    if(isGranite(tool))
        return format("size", options.graniteSizes, MAX_GRANITE_SIZE);
    return helpers::format("min. height: 0x%02X/0x%02X  max. height: 0x%02X/0x%02X  NormalNull: 0x%02X",
                           unsigned(options.heights.min), unsigned(MAX_VERTEX_HEIGHT), unsigned(options.heights.max),
                           unsigned(MAX_VERTEX_HEIGHT), unsigned(GROUND_VERTEX_HEIGHT));
}
