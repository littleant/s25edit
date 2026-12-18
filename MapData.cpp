// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MapData.h"
#include "globals.h"
#include "gameData/LandscapeDesc.h"
#include "gameData/TerrainDesc.h"
#include <limits>
#include <tuple>

namespace {
/// Distance to the center for each number, see getPointsAround
struct PointOffset
{
    /// In halves of a triangle, because every second row is shifted by that
    int halfColumns;
    int rows;
};
constexpr std::array<PointOffset, 19> pointOffsets = {{{0, 0},
                                                       {-1, -1},
                                                       {1, -1},
                                                       {-2, 0},
                                                       {2, 0},
                                                       {-1, 1},
                                                       {1, 1},
                                                       {-2, -2},
                                                       {0, -2},
                                                       {2, -2},
                                                       {-3, -1},
                                                       {3, -1},
                                                       {-4, 0},
                                                       {4, 0},
                                                       {-3, 1},
                                                       {3, 1},
                                                       {-2, 2},
                                                       {0, 2},
                                                       {2, 2}}};

int wrapValue(int value, int size)
{
    // Most points are inside of the map
    return (value >= 0 && value < size) ? value : positiveModulo(value, size);
}
} // namespace

bool MapNode::operator==(const MapNode& other) const
{
    const auto tie = [](const MapNode& node) {
        return std::tie(node.h, node.rsuTexture, node.usdTexture, node.road, node.objectType, node.objectInfo,
                        node.animal, node.unknown1, node.unknown2, node.unknown3, node.resource, node.shading);
    };
    return tie(*this) == tie(other);
}

Position MapData::wrap(Position point) const
{
    const Position mapSize(size);
    return {wrapValue(point.x, mapSize.x), wrapValue(point.y, mapSize.y)};
}

void MapData::setLandscape(MapType newType)
{
    type = newType;
    s2IdToTerrain.clear();
    DescIdx<LandscapeDesc> landscape(0);
    for(DescIdx<LandscapeDesc> i(0); i.value < global::worldDesc.landscapes.size(); i.value++)
    {
        if(global::worldDesc.get(i).s2Id == type)
        {
            landscape = i;
            break;
        }
    }
    for(DescIdx<TerrainDesc> i(0); i.value < global::worldDesc.terrain.size(); i.value++)
    {
        const TerrainDesc& terrain = global::worldDesc.get(i);
        if(terrain.landscape == landscape)
        {
            if(s2IdToTerrain.size() <= terrain.s2Id)
                s2IdToTerrain.resize(terrain.s2Id + 1);
            s2IdToTerrain[terrain.s2Id] = i;
        }
    }
    // Only the wasteland has terrain that the other landscapes don't have, a second kind of lava. It stays on the map
    // when the landscape changes, but is shown, handled and saved as lava.
    const DescIdx<TerrainDesc> lava = s2IdToTerrain.at(TRIANGLE_TEXTURE_LAVA);
    for(DescIdx<TerrainDesc> i(0); i.value < global::worldDesc.terrain.size(); i.value++)
    {
        const Uint8 s2Id = global::worldDesc.get(i).s2Id;
        if(s2IdToTerrain.size() <= s2Id)
            s2IdToTerrain.resize(s2Id + 1);
        if(!s2IdToTerrain[s2Id])
            s2IdToTerrain[s2Id] = lava;
    }
}

const TerrainDesc* MapData::getTerrain(Uint8 texture) const
{
    // Lower 6 bits: terrain, upper 2 bits: flags (RSU: 0x40 harbor, USD: 0x40 mountain road, 0x80 border)
    const Uint8 s2Id = texture & 0x3F;
    if(s2Id < s2IdToTerrain.size() && s2IdToTerrain[s2Id])
        return &global::worldDesc.get(s2IdToTerrain[s2Id]);
    return nullptr;
}

Position MapData::getPixelPos(Position point) const
{
    // Odd rows are shifted half a triangle to the right
    const int shift = positiveModulo(point.y, 2) * TRIANGLE_WIDTH / 2;
    const int raised = PIXELS_PER_HEIGHT * (getVertex(wrap(point)).h - GROUND_VERTEX_HEIGHT);
    return {point.x * TRIANGLE_WIDTH + shift, point.y * TRIANGLE_HEIGHT - raised};
}

Position MapData::findNearestPoint(Position pixelPos) const
{
    // Raised terrain is shown further up and lowered terrain further down. Damaged maps may contain any height
    const int firstRow = floorDiv(pixelPos.y - PIXELS_PER_HEIGHT * GROUND_VERTEX_HEIGHT, TRIANGLE_HEIGHT) - 1;
    const int lastRow = floorDiv(pixelPos.y + PIXELS_PER_HEIGHT * (0xFF - GROUND_VERTEX_HEIGHT), TRIANGLE_HEIGHT) + 2;
    Position result;
    int minDistance = std::numeric_limits<int>::max();
    for(int row = firstRow; row <= lastRow; row++)
    {
        // Odd rows are shifted half a triangle to the right
        const int shift = positiveModulo(row, 2) * TRIANGLE_WIDTH / 2;
        const int column = floorDiv(pixelPos.x - shift, TRIANGLE_WIDTH);
        for(const Position point : {Position(column, row), Position(column + 1, row)})
        {
            const Position diff = getPixelPos(point) - pixelPos;
            const int distance = diff.x * diff.x + diff.y * diff.y;
            if(distance < minDistance)
            {
                minDistance = distance;
                result = point;
            }
        }
    }
    return wrap(result);
}

Position MapData::nearestCopy(Position pos, Position ref) const
{
    const Position pixelSize(getSizeInPixels());
    const Position offset = ref - pos + pixelSize / 2;
    return pos + Position(floorDiv(offset.x, pixelSize.x), floorDiv(offset.y, pixelSize.y)) * pixelSize;
}

Position getPointAround(const MapData& map, Position center, unsigned number)
{
    const PointOffset& offset = pointOffsets[number];
    const int row = center.y + offset.rows;
    const int halfColumn = 2 * center.x + center.y % 2 + offset.halfColumns;
    return map.wrap({(halfColumn - positiveModulo(row, 2)) / 2, row});
}

std::array<Position, 19> getPointsAround(const MapData& map, Position center)
{
    std::array<Position, 19> result;
    for(unsigned i = 0; i < result.size(); i++)
        result[i] = getPointAround(map, center, i);
    return result;
}

Headquarters getHeadquarters(const MapData& map)
{
    const Position size(map.size);
    Headquarters result;
    for(int y = 0; y < size.y; y++)
    {
        for(int x = 0; x < size.x; x++)
        {
            const MapNode& node = map.getVertex(x, y);
            // objectType is the number of the player
            if(node.objectInfo == 0x80 && node.objectType < result.size())
                result[node.objectType] = Position(x, y);
        }
    }
    return result;
}
