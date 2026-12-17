// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MapEditing.h"
#include "defines.h"
#include <map>
#include <set>

// Each point stores the terrain of two triangles:
// - rsuTexture: The triangle below the point, between the point and its lower left and lower right neighbors
// - usdTexture: The triangle between the point and its right and lower right neighbors
// Turning the map or mirroring it vertically swaps both kinds, so the terrain moves to another point than the rest.

namespace {
/// The lower 6 bits are the terrain of the triangle. The upper bits are flags of the point, e.g. for harbors
constexpr Uint8 TERRAIN_MASK = 0x3F;

void setTerrain(Uint8& texture, Uint8 newTexture)
{
    texture = (texture & ~TERRAIN_MASK) | (newTexture & TERRAIN_MASK);
}

/// Copy everything except the terrain of the two triangles
void copyPoint(const MapNode& from, MapNode& to)
{
    const Uint8 rsuTexture = to.rsuTexture;
    const Uint8 usdTexture = to.usdTexture;
    to = from;
    setTerrain(to.rsuTexture, rsuTexture);
    setTerrain(to.usdTexture, usdTexture);
}

void copyPointWithoutHeadquarters(const MapNode& from, MapNode& to)
{
    const MapNode old = to;
    copyPoint(from, to);
    if(old.objectInfo == 0x80)
    {
        to.objectType = old.objectType;
        to.objectInfo = old.objectInfo;
    } else if(to.objectInfo == 0x80)
    {
        to.objectType = 0x00;
        to.objectInfo = 0x00;
    }
}

const MapNode& getLeft(const bobMAP& map, int x, int y)
{
    return map.getVertex(positiveModulo(x - 1, map.width), y);
}

const MapNode& getUpperLeft(const bobMAP& map, int x, int y)
{
    return map.getVertex(positiveModulo(y % 2 == 0 ? x - 1 : x, map.width), positiveModulo(y - 1, map.height));
}

const MapNode& getUpperRight(const bobMAP& map, int x, int y)
{
    return map.getVertex(positiveModulo(y % 2 == 0 ? x : x + 1, map.width), positiveModulo(y - 1, map.height));
}
} // namespace

void turnMap(bobMAP& map)
{
    const bobMAP old = map;
    for(int y = 0; y < map.height; y++)
    {
        for(int x = 0; x < map.width; x++)
        {
            const int oldX = map.width - 1 - x;
            const int oldY = map.height - 1 - y;
            MapNode& node = map.getVertex(x, y);
            copyPoint(old.getVertex(oldX, oldY), node);
            setTerrain(node.rsuTexture, getUpperLeft(old, oldX, oldY).usdTexture);
            setTerrain(node.usdTexture, getUpperLeft(old, oldX, oldY).rsuTexture);
        }
    }
}

void mirrorUpperHalf(bobMAP& map)
{
    const bobMAP old = map;
    const int middle = map.height / 2;
    for(int y = middle; y < map.height; y++)
    {
        const int oldY = map.height - y;
        for(int x = 0; x < map.width; x++)
        {
            MapNode& node = map.getVertex(x, y);
            if(y != middle)
                copyPointWithoutHeadquarters(old.getVertex(x, oldY), node);
            setTerrain(node.rsuTexture, getUpperLeft(old, x, oldY).usdTexture);
            setTerrain(node.usdTexture, getUpperRight(old, x, oldY).rsuTexture);
        }
    }
}

void mirrorLeftHalf(bobMAP& map)
{
    const bobMAP old = map;
    // Horizontal positions in halves of a triangle, because odd rows are shifted by that to the right
    const int middle = map.width - 1;
    const int last = 2 * map.width - 1;
    for(int y = 0; y < map.height; y++)
    {
        const int shift = y % 2;
        for(int x = 0; x < map.width; x++)
        {
            const int pos = 2 * x + shift;
            const int oldX = positiveModulo(map.width - 1 - shift - x, map.width);
            MapNode& node = map.getVertex(x, y);
            // The first triangle is centered at the point, the second one half a triangle further to the right
            if(pos > middle && pos < last)
            {
                copyPointWithoutHeadquarters(old.getVertex(oldX, y), node);
                setTerrain(node.rsuTexture, old.getVertex(oldX, y).rsuTexture);
            }
            if(pos + 1 > middle && pos + 1 < last)
                setTerrain(node.usdTexture, getLeft(old, oldX, y).usdTexture);
        }
    }
}

std::vector<unsigned> removeExtraHeadquarters(bobMAP& map)
{
    std::map<unsigned, MapNode*> headquarters;
    std::set<unsigned> players;
    for(MapNode& node : map.vertex)
    {
        if(node.objectInfo != 0x80)
            continue;
        MapNode*& lastHeadquarters = headquarters[node.objectType];
        if(lastHeadquarters)
        {
            lastHeadquarters->objectType = 0x00;
            lastHeadquarters->objectInfo = 0x00;
            players.insert(node.objectType);
        }
        lastHeadquarters = &node;
    }
    return {players.begin(), players.end()};
}
