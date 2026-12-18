// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "defines.h"
#include "gameData/DescIdx.h"
#include <libsiedler2/ArchivItem_Map_Header.h>
#include <array>
#include <optional>
#include <vector>

struct TerrainDesc;

/// Range of the vertex heights and the height of flat ground
constexpr Uint8 MIN_VERTEX_HEIGHT = 0x00;
constexpr Uint8 GROUND_VERTEX_HEIGHT = 0x0A;
constexpr Uint8 MAX_VERTEX_HEIGHT = 0x3C;
/// Size of a triangle in pixels
constexpr int TRIANGLE_WIDTH = 56;
constexpr int TRIANGLE_HEIGHT = 28;
/// Number of pixels that a point is moved up when its height is raised by 1
constexpr int PIXELS_PER_HEIGHT = 5;

// maximum players for a map
constexpr auto MAXPLAYERS = 16;
/// Limits for the width and the height of a map. RTTR rejects larger maps
constexpr int MIN_MAP_SIZE = 32;
constexpr int MAX_MAP_SIZE = 2048;

/// Parts of the value that stores the terrain of a triangle. The flags belong to the point: 0x40 is a harbor in
/// rsuTexture and a mountain road in usdTexture, 0x80 is a border in usdTexture
constexpr Uint8 TERRAIN_ID_MASK = 0x3F;
constexpr Uint8 TERRAIN_FLAGS_MASK = 0xC0;

enum TriangleTerrainType
{
    TRIANGLE_TEXTURE_STEPPE_MEADOW1 = 0x00,
    TRIANGLE_TEXTURE_MINING1 = 0x01,
    TRIANGLE_TEXTURE_SNOW = 0x02,
    TRIANGLE_TEXTURE_SWAMP = 0x03,
    TRIANGLE_TEXTURE_STEPPE = 0x04,
    TRIANGLE_TEXTURE_WATER = 0x05,
    TRIANGLE_TEXTURE_WATER_ = 0x06,
    TRIANGLE_TEXTURE_STEPPE_ = 0x07,
    TRIANGLE_TEXTURE_MEADOW1 = 0x08,
    TRIANGLE_TEXTURE_MEADOW2 = 0x09,
    TRIANGLE_TEXTURE_MEADOW3 = 0x0A,
    TRIANGLE_TEXTURE_MINING2 = 0x0B,
    TRIANGLE_TEXTURE_MINING3 = 0x0C,
    TRIANGLE_TEXTURE_MINING4 = 0x0D,
    TRIANGLE_TEXTURE_STEPPE_MEADOW2 = 0x0E,
    TRIANGLE_TEXTURE_FLOWER = 0x0F,
    TRIANGLE_TEXTURE_LAVA = 0x10,
    TRIANGLE_TEXTURE_COLOR = 0x11,
    TRIANGLE_TEXTURE_MINING_MEADOW = 0x12,
    TRIANGLE_TEXTURE_WATER__ = 0x13,
    TRIANGLE_TEXTURE_STEPPE__ = 0x80,
    TRIANGLE_TEXTURE_STEPPE___ = 0x84
};

enum MapType
{
    MAP_GREENLAND = 0x00,
    MAP_WASTELAND = 0x01,
    MAP_WINTERLAND = 0x02
};
constexpr unsigned NUM_LANDSCAPES = MAP_WINTERLAND + 1;

/// Object types of the landscape objects, which have the object info 0xC8 (blocks 5 and 6 in WLD_reference.md)
enum class LandscapeObject : Uint8
{
    Mushroom1 = 0x00,
    Mushroom2 = 0x01,
    Stone1 = 0x02,
    Stone2 = 0x03,
    Stone3 = 0x04,
    DeadTreeTrunk = 0x05,
    DeadTree = 0x06,
    Bone1 = 0x07,
    Bone2 = 0x08,
    Flowers = 0x09,
    Bush1 = 0x0A,
    BigRock = 0x0B,
    Cactus1 = 0x0C,
    Cactus2 = 0x0D,
    Shrub1 = 0x0E,
    Shrub2 = 0x0F,
    Bush2 = 0x10,
    Bush3 = 0x11,
    Bush4 = 0x12,
    Shrub3 = 0x13,
    Shrub4 = 0x14,
    StrandedShip = 0x15,
    Gate = 0x16,
    OpenGate = 0x17,
    Stalagmite1 = 0x18,
    Stalagmite2 = 0x19,
    Stalagmite3 = 0x1A,
    Stalagmite4 = 0x1B,
    Stalagmite5 = 0x1C,
    Stalagmite6 = 0x1D,
    Stalagmite7 = 0x1E,
    BigDeadTree1 = 0x1F,
    BigDeadTree2 = 0x20,
    RibCage = 0x21,
    Mushroom3 = 0x22,
    Stone4 = 0x23,
    Stone5 = 0x24,
    Pebble1 = 0x25,
    Pebble2 = 0x26,
    Pebble3 = 0x27,
    BigGrass = 0x28,
    BlueFlowers = 0x29,
    SmallGrass = 0x2A,
    Snowman = 0x2B,
    Tent = 0x2C,
    GuardhouseRuin = 0x2D,
    GuardTowerRuin = 0x2E,
    CastleRuin = 0x2F,
    Doll = 0x30,
    VikingWithBoat = 0x31,
    Scrolls = 0x32,
    WhaleSkeleton1 = 0x33,
    WhaleSkeleton2 = 0x34,
    Cave = 0x35,
};

/// Everything a map file stores about a point. Values that can be calculated from it are in MapRules.h.
struct MapNode
{
    Uint8 h;          /* section 1 */
    Uint8 rsuTexture; /* section 2 */
    Uint8 usdTexture; /* section 3 */
    Uint8 road;       /* section 4 */
    Uint8 objectType; /* section 5 */
    Uint8 objectInfo; /* section 6 */
    Uint8 animal;     /* section 7 */
    Uint8 unknown1;   /* section 8 */
    Uint8 unknown2;   /* section 10 */
    Uint8 unknown3;   /* section 11 */
    Uint8 resource;   /* section 12 */
    Uint8 shading;    /* section 13 */

    /// Returns whether this node has an animal. A few maps contain higher values, which are meaningless leftovers.
    bool hasAnimal() const { return animal >= 0x01 && animal <= 0x06; }

    bool operator==(const MapNode& other) const;
    bool operator!=(const MapNode& other) const { return !(*this == other); }
};

/// The object type of a headquarters is the number of its player, starting at 0. RTTR ignores headquarters with invalid
/// numbers, which some maps contain.
inline bool isHeadquarters(const MapNode& node)
{
    return node.objectInfo == 0x80 && node.objectType < MAXPLAYERS;
}

/// The map repeats in all directions
struct MapData
{
    /// Header of the map file. The landscape, the size and the players are only updated when saving
    libsiedler2::ArchivItem_Map_Header header;
    /// Number of columns and rows
    Extent size;
    MapType type;
    std::vector<MapNode> vertex;

    MapNode& getVertex(unsigned x, unsigned y) { return vertex[y * size.x + x]; }
    MapNode& getVertex(Position pos) { return getVertex(pos.x, pos.y); }
    const MapNode& getVertex(unsigned x, unsigned y) const { return vertex[y * size.x + x]; }
    const MapNode& getVertex(Position pos) const { return getVertex(pos.x, pos.y); }
    /// Return the point of the map that is shown at this column and row of the repeated map
    Position wrap(Position point) const;

    /// Change the landscape, but keep the terrain numbers
    void setLandscape(MapType newType);
    /// Return the terrain of a triangle or nullptr if no landscape has it. Terrain that only another landscape has is
    /// lava.
    /// @param texture rsuTexture or usdTexture, which also contain flags
    const TerrainDesc* getTerrain(Uint8 texture) const;

    Extent getSizeInPixels() const { return size * Extent(TRIANGLE_WIDTH, TRIANGLE_HEIGHT); }
    /// Return where a point of the repeated map is drawn, which depends on its height
    Position getPixelPos(Position point) const;
    /// Return the point of the map that is drawn closest to this position
    Position findNearestPoint(Position pixelPos) const;
    /// Returns the position closest to `ref` that shows the same point of the repeated map as `pos`. Both are in pixels
    Position nearestCopy(Position pos, Position ref) const;

private:
    std::vector<DescIdx<TerrainDesc>> s2IdToTerrain;
};

/// Return the point, its 6 neighbors and the 12 points around them:
///              7       8       9
///          10      1       2       11
///      12      3       0       4       13
///          14      5       6       15
///              16      17      18
std::array<Position, 19> getPointsAround(const MapData& map, Position center);
/// Return the point with this number of getPointsAround
Position getPointAround(const MapData& map, Position center, unsigned number);

/// Positions of the headquarters of all players
using Headquarters = std::array<std::optional<Position>, MAXPLAYERS>;
Headquarters getHeadquarters(const MapData& map);
