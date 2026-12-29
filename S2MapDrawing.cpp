// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "S2MapDrawing.h"
#include "MapDrawing.h"
#include "MapRules.h"
#include "MapView.h"
#include "Pictures.h"
#include "globals.h"
#include "gameData/TerrainDesc.h"
#include <libsiedler2/Archiv.h>
#include <libsiedler2/ArchivItem_BitmapBase.h>
#include <libsiedler2/ArchivItem_Palette.h>
#include <boost/nowide/fstream.hpp>
#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>
#include <string>
#include <utility>

namespace {
// The color numbers of water and lava. These colors move by one in each step, which animates water and lava.
constexpr unsigned firstWaterColor = 240;
constexpr unsigned numWaterColors = 8;
constexpr unsigned firstLavaColor = firstWaterColor + numWaterColors;
constexpr unsigned numLavaColors = 4;

// Durations of the animations in ticks
constexpr unsigned ticksPerColorStep = 9;
constexpr unsigned ticksPerTreePicture = 8;

/// Terrain groups that decide where edges are drawn
enum class EdgeGroup : Uint8
{
    Meadow,
    Savannah,
    Mountain1,
    Mountain2,
    Snow,
    Swamp,
    Desert,
    Water,
    ShallowWater,
    Desert2,
    Steppe,
    Lava,
    Lava2,
    ReefWater,
};
constexpr unsigned numEdgeGroups = static_cast<unsigned>(EdgeGroup::ReefWater) + 1;

using TextureCorners = std::array<TexturePos, 3>;

/// The parts of the terrain picture that a terrain shows on the two triangles of a map vertex
struct S2Texture
{
    /// Corners for the right-side-up triangle (tip at the top), clockwise from the tip
    TextureCorners rsu;
    /// Corners for the upside-down triangle (tip at the bottom), clockwise from the upper left corner
    TextureCorners usd;
    /// Whether the colors of the terrain picture are drawn unchanged, without the shading of the map
    bool isUnshaded;
};

// The three shapes that textures have, placed at the upper left corner of the terrain picture. Each corner is {u, v} in
// hex: the first 2 digits are the pixel and the last 2 are the fraction.
constexpr S2Texture landTexture = {{{{0x1000, 0x0010}, {0x1fef, 0x1fef}, {0x0010, 0x1fef}}}, // rsu
                                   {{{0x0010, 0x0010}, {0x1fef, 0x0010}, {0x1000, 0x1fef}}}, // usd
                                   false};                                                   // isUnshaded
// Also used by lava 0x10
constexpr S2Texture waterTexture = {{{{0x017f, 0x1a7f}, {0x1b7f, 0x007f}, {0x357f, 0x1a7f}}},     // rsu
                                    {{{0x1b7f, 0x357f}, {0x017f, 0x1b7f}, {0x357f, 0x1b7f}}},     // usd
                                    true};                                                        // isUnshaded
constexpr S2Texture smallLavaTexture = {{{{0x0f00, 0x0010}, {0x1def, 0x0eef}, {0x0010, 0x0eef}}}, // rsu
                                        {{{0x0010, 0x1010}, {0x1def, 0x1010}, {0x0f00, 0x1eef}}}, // usd
                                        true};                                                    // isUnshaded

/// Texture of the second lava 0x11, a single color (pink in greenland, dark red in wasteland, black in winter)
constexpr S2Texture lava2Texture = {{{{0x0100, 0xfe00}, {0x0000, 0xfe00}, {0x0000, 0xff00}}},
                                    {{{0x0100, 0xfe00}, {0x0000, 0xfe00}, {0x0000, 0xff00}}},
                                    false};

/// Return `texture` moved by (x, y) pixels in the terrain picture
constexpr S2Texture moveTexture(S2Texture texture, int x, int y)
{
    for(auto* triangle : {&texture.rsu, &texture.usd})
    {
        for(TexturePos& corner : *triangle)
        {
            corner.u += x * 256;
            corner.v += y * 256;
        }
    }
    return texture;
}

struct S2Terrain
{
    EdgeGroup edgeGroup;
    S2Texture texture;
    /// Index of the edge picture that is drawn over neighboring terrain, for each landscape
    std::array<Uint8, NUM_LANDSCAPES> edgePictures;
};

/// The terrains, indexed by the terrain ID in the map
constexpr std::array<S2Terrain, 23> terrains = {{
  {EdgeGroup::Savannah, moveTexture(landTexture, 0, 96), {{3, 3, 3}}},        // 0x00
  {EdgeGroup::Mountain1, moveTexture(landTexture, 0, 48), {{1, 3, 1}}},       // 0x01
  {EdgeGroup::Snow, moveTexture(landTexture, 0, 0), {{0, 0, 4}}},             // 0x02
  {EdgeGroup::Swamp, moveTexture(landTexture, 96, 0), {{3, 0, 4}}},           // 0x03
  {EdgeGroup::Desert, moveTexture(landTexture, 48, 0), {{2, 2, 2}}},          // 0x04
  {EdgeGroup::Water, moveTexture(waterTexture, 192, 49), {{4, 1, 4}}},        // 0x05
  {EdgeGroup::ShallowWater, moveTexture(waterTexture, 192, 49), {{4, 4, 4}}}, // 0x06
  {EdgeGroup::Desert2, moveTexture(landTexture, 48, 0), {{2, 2, 2}}},         // 0x07
  {EdgeGroup::Meadow, moveTexture(landTexture, 48, 96), {{3, 3, 3}}},         // 0x08
  {EdgeGroup::Meadow, moveTexture(landTexture, 96, 96), {{3, 3, 3}}},         // 0x09
  {EdgeGroup::Meadow, moveTexture(landTexture, 144, 96), {{3, 3, 3}}},        // 0x0A
  {EdgeGroup::Mountain2, moveTexture(landTexture, 48, 48), {{1, 3, 1}}},      // 0x0B
  {EdgeGroup::Mountain1, moveTexture(landTexture, 96, 48), {{1, 3, 1}}},      // 0x0C
  {EdgeGroup::Mountain2, moveTexture(landTexture, 144, 48), {{1, 3, 1}}},     // 0x0D
  {EdgeGroup::Steppe, moveTexture(landTexture, 0, 144), {{2, 2, 3}}},         // 0x0E
  {EdgeGroup::Meadow, moveTexture(landTexture, 144, 0), {{3, 3, 3}}},         // 0x0F: flower meadow
  {EdgeGroup::Lava, moveTexture(waterTexture, 192, 105), {{2, 4, 0}}},        // 0x10
  {EdgeGroup::Lava2, lava2Texture, {{2, 2, 2}}},                              // 0x11
  // Mountain meadow, which has the same edge rules as shallow water
  {EdgeGroup::ShallowWater, moveTexture(landTexture, 48, 144), {{1, 0, 0}}}, // 0x12
  {EdgeGroup::ReefWater, moveTexture(waterTexture, 192, 49), {{4, 4, 4}}},   // 0x13
  {EdgeGroup::Lava, moveTexture(smallLavaTexture, 66, 223), {{2, 2, 0}}},    // 0x14
  {EdgeGroup::Lava, moveTexture(smallLavaTexture, 99, 223), {{2, 2, 0}}},    // 0x15
  {EdgeGroup::Lava, moveTexture(smallLavaTexture, 132, 223), {{2, 2, 0}}},   // 0x16
}};

/// Tells whether the edge of a neighboring terrain is drawn (0) or skipped (1) on a triangle.
/// - Block: edge group of the triangle
/// - Row: landscape
/// - Column: edge group of the neighbor, in the same order as the blocks:
///   Meadow, Savannah, Mountain1, Mountain2, Snow, Swamp, Desert, Water, ShallowWater, Desert2, Steppe, Lava, Lava2,
///   ReefWater
/// Example: The first row has a 1 for Swamp, Water, Lava and Lava2, so their edges are not drawn on greenland meadow.
constexpr Uint8 skipEdge[numEdgeGroups][NUM_LANDSCAPES][numEdgeGroups] = {
  // Meadow
  {{0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 1, 0},  // Greenland
   {1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0},  // Wasteland
   {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0}}, // Winter
  // Savannah
  {{0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 1, 0},  // Greenland
   {1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0},  // Wasteland
   {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0}}, // Winter
  // Mountain1
  {{1, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 1, 0},  // Greenland
   {0, 0, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 0},  // Wasteland
   {1, 1, 0, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0}}, // Winter
  // Mountain2
  {{1, 1, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 1, 0},  // Greenland
   {0, 0, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 0},  // Wasteland
   {1, 1, 0, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0}}, // Winter
  // Snow
  {{1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0},  // Greenland
   {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0},  // Wasteland
   {1, 1, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0}}, // Winter
  // Swamp
  {{0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 1, 0},  // Greenland
   {1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 0},  // Wasteland
   {1, 1, 0, 0, 1, 0, 1, 1, 1, 1, 1, 1, 1, 0}}, // Winter
  // Desert
  {{1, 1, 1, 1, 0, 1, 0, 1, 0, 0, 0, 1, 1, 1},  // Greenland
   {1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 1, 1},  // Wasteland
   {1, 1, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1}}, // Winter
  // Water
  {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0},  // Greenland
   {1, 1, 0, 0, 1, 0, 1, 0, 0, 1, 1, 1, 1, 0},  // Wasteland
   {1, 1, 0, 0, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1}}, // Winter
  // ShallowWater
  {{1, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 1, 1},  // Greenland
   {1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1},  // Wasteland
   {1, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1}}, // Winter
  // Desert2
  {{1, 1, 1, 1, 0, 1, 0, 1, 0, 0, 0, 1, 1, 1},  // Greenland
   {1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 1, 1},  // Wasteland
   {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1}}, // Winter
  // Steppe
  {{1, 1, 1, 1, 0, 1, 0, 1, 0, 0, 0, 1, 0, 0},  // Greenland
   {1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 1, 0},  // Wasteland
   {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1}}, // Winter
  // Lava
  {{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0},  // Greenland
   {0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1},  // Wasteland
   {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1}}, // Winter
  // Lava2
  {{1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1},  // Greenland
   {1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1},  // Wasteland
   {1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1}}, // Winter
  // ReefWater
  {{1, 1, 1, 1, 1, 1, 0, 1, 0, 0, 0, 1, 1, 1},  // Greenland
   {1, 1, 1, 1, 1, 1, 0, 1, 0, 0, 0, 1, 1, 1},  // Wasteland
   {1, 1, 1, 1, 1, 1, 0, 1, 0, 0, 0, 1, 1, 1}}, // Winter
};

/// Shading at which the colors of the terrain picture are drawn unchanged, in 1/256 steps
constexpr int neutralShade = FLAT_SHADING << 8;
/// The edge pictures are stacked in the lower right corner of the terrain picture. They are triangles with the tip at
/// the bottom.
constexpr Rect firstEdgePicture(Position(192, 176), Extent(64, 16));
/// Index of the edge picture that is drawn without shading
constexpr int unshadedEdgePicture = 4;
/// Color number of the background, which is visible in the small gaps on steep slopes
constexpr Uint8 backgroundColor = 160;

/// Return the time since the start in ticks of 1/60 second
unsigned getS2Ticks()
{
    return static_cast<unsigned>(Uint64(SDL_GetTicks()) * 60 / 1000);
}

Position toScreenPos(const MapView& view, Position mapPos)
{
    const PointF pos = view.toWindowPos(mapPos);
    return {static_cast<int>(std::lround(pos.x)), static_cast<int>(std::lround(pos.y))};
}

struct ScreenPoint
{
    Position pos;
    /// Shading in 1/256 steps
    int shade;
};

class S2TerrainDrawing
{
public:
    S2TerrainDrawing(S2Rasterizer rasterizer, const MapData& map, const MapView& view, bool showBorders)
        : rasterizer_(std::move(rasterizer)), map_(map), view_(view), showBorders_(showBorders)
    {}

    /// Draw the 2 triangles of a point and the edges of the neighboring terrains over them
    void drawPoint(int x, int y)
    {
        // Odd rows are shifted half a triangle to the right
        const int xSouthEast = x + positiveModulo(y, 2);
        const ScreenPoint point = getScreenPoint(x, y);
        const ScreenPoint east = getScreenPoint(x + 1, y);
        const ScreenPoint southEast = getScreenPoint(xSouthEast, y + 1);
        const ScreenPoint southWest = getScreenPoint(xSouthEast - 1, y + 1);

        const unsigned rsuTerrain = getRSUTerrain(x, y);
        const unsigned usdTerrain = getUSDTerrain(x, y);
        // Enlarge each triangle by a pixel to avoid gaps
        S2TriangleCorners rsuCorners = {
          {makeCorner(point, 0, -1), makeCorner(southEast, 1, 1), makeCorner(southWest, -1, 1)}};
        S2TriangleCorners usdCorners = {
          {makeCorner(point, -1, -1), makeCorner(east, 1, -1), makeCorner(southEast, 0, 1)}};

        const S2Texture& rsuTexture = terrains[rsuTerrain].texture;
        const S2Texture& usdTexture = terrains[usdTerrain].texture;
        drawTerrainTriangle(rsuCorners, rsuTexture.rsu, rsuTexture.isUnshaded);
        drawTerrainTriangle(usdCorners, usdTexture.usd, usdTexture.isUnshaded);

        if(!showBorders_)
            return;
        const S2Corner rsuCenter = makeCenter(point, southEast, southWest);
        drawEdge(rsuTerrain, usdTerrain, rsuCorners[0], rsuCorners[1], rsuCenter);
        drawEdge(rsuTerrain, getUSDTerrain(xSouthEast - 1, y + 1), rsuCorners[1], rsuCorners[2], rsuCenter);
        drawEdge(rsuTerrain, getUSDTerrain(x - 1, y), rsuCorners[2], rsuCorners[0], rsuCenter);
        const S2Corner usdCenter = makeCenter(point, east, southEast);
        drawEdge(usdTerrain, getRSUTerrain(xSouthEast, y - 1), usdCorners[0], usdCorners[1], usdCenter);
        drawEdge(usdTerrain, getRSUTerrain(x + 1, y), usdCorners[1], usdCorners[2], usdCenter);
        drawEdge(usdTerrain, rsuTerrain, usdCorners[2], usdCorners[0], usdCenter);
    }

private:
    ScreenPoint getScreenPoint(int x, int y) const
    {
        const Position point(x, y);
        return {toScreenPos(view_, map_.getPixelPos(point)), map_.getVertex(map_.wrap(point)).shading << 8};
    }

    unsigned getTerrainIndex(Uint8 texture) const
    {
        const TerrainDesc* terrain = map_.getTerrain(texture);
        if(!terrain)
            return TRIANGLE_TEXTURE_LAVA;
        // S2 doesn't have the buildable mountain 0x22 of RTTR, so draw it as mountain
        if(terrain->s2Id >= terrains.size())
            return TRIANGLE_TEXTURE_MINING2;
        return terrain->s2Id;
    }
    unsigned getRSUTerrain(int x, int y) const { return getTerrainIndex(map_.getVertex(map_.wrap({x, y})).rsuTexture); }
    unsigned getUSDTerrain(int x, int y) const { return getTerrainIndex(map_.getVertex(map_.wrap({x, y})).usdTexture); }

    static S2Corner makeCorner(const ScreenPoint& point, int offsetX, int offsetY)
    {
        return {point.pos.x + offsetX, point.pos.y + offsetY, {}, point.shade};
    }

    static S2Corner makeCenter(const ScreenPoint& a, const ScreenPoint& b, const ScreenPoint& c)
    {
        const Position pos = (a.pos + b.pos + c.pos) / 3;
        return {pos.x, pos.y, {}, (a.shade + b.shade + c.shade) / 3};
    }

    void drawTerrainTriangle(S2TriangleCorners corners, const TextureCorners& textureCorners, bool isUnshaded)
    {
        for(unsigned i = 0; i < corners.size(); i++)
        {
            corners[i].tex = textureCorners[i];
            if(isUnshaded)
                corners[i].shade = neutralShade;
        }
        rasterizer_.drawTriangle(corners, false);
    }

    /// Draw the edge of the terrain `neighbor` over a triangle with `terrain`, if these terrains have an edge there.
    /// The edge reaches from the side between `from` and `to` to the `center` of the triangle.
    void drawEdge(unsigned terrain, unsigned neighbor, const S2Corner& from, const S2Corner& to, const S2Corner& center)
    {
        const EdgeGroup group = terrains[terrain].edgeGroup;
        const EdgeGroup neighborGroup = terrains[neighbor].edgeGroup;
        if(terrain == neighbor
           || skipEdge[static_cast<unsigned>(group)][map_.type][static_cast<unsigned>(neighborGroup)])
            return;

        const int edgePicture = terrains[neighbor].edgePictures[map_.type];
        S2TriangleCorners corners = {{from, to, center}};
        const int height = static_cast<int>(firstEdgePicture.getSize().y);
        const int top = firstEdgePicture.top + edgePicture * height;
        const int middle = (firstEdgePicture.left + firstEdgePicture.right) / 2;
        corners[0].tex = {firstEdgePicture.left << 8, top << 8};
        corners[1].tex = {(firstEdgePicture.right - 1) << 8, top << 8};
        corners[2].tex = {middle << 8, (top + height - 1) << 8};
        if(edgePicture == unshadedEdgePicture)
        {
            for(S2Corner& corner : corners)
                corner.shade = neutralShade;
        }
        rasterizer_.drawTriangle(corners, true);
    }

    S2Rasterizer rasterizer_;
    const MapData& map_;
    const MapView& view_;
    const bool showBorders_;
};

/// Return the color as a VGA card shows it, with only 6 bits per color component
libsiedler2::ColorRGB toVgaColor(libsiedler2::ColorRGB color)
{
    // Spread the 6 bits over the full range, so that white stays white
    const auto toVga = [](Uint8 value) { return static_cast<Uint8>((value & 0xFC) | (value >> 6)); };
    return {toVga(color.r), toVga(color.g), toVga(color.b)};
}

/// Return the number of the darkened color used in shadows, for each color number
std::array<Uint8, 256> makeShadowColorNumbers(const libsiedler2::ArchivItem_Palette& palette)
{
    std::array<Uint8, 256> result{};
    for(unsigned i = 0; i < result.size(); i++)
    {
        // Shadows have 3/4 of the brightness
        const auto color = palette.get(i);
        const int r = color.r * 3 / 4;
        const int g = color.g * 3 / 4;
        const int b = color.b * 3 / 4;

        // Find the most similar color of the palette. Differences in green count most, in blue least.
        int minDifference = std::numeric_limits<int>::max();
        for(unsigned j = 0; j < result.size(); j++)
        {
            const auto otherColor = palette.get(j);
            const int diffR = (r - otherColor.r) * 29;
            const int diffG = (g - otherColor.g) * 65;
            const int diffB = (b - otherColor.b) * 15;
            const int difference = diffR * diffR + diffG * diffG + diffB * diffB;
            if(difference < minDifference)
            {
                minDifference = difference;
                result[i] = static_cast<Uint8>(j);
            }
        }
    }
    return result;
}

bool loadShades(const boost::filesystem::path& file, ShadeTable& shades)
{
    std::cout << "\nLoading file: " << file.string() << "...";
    boost::nowide::ifstream stream(file, std::ios::binary);
    for(auto& row : shades)
    {
        if(!stream.read(reinterpret_cast<char*>(row.data()), row.size()))
        {
            std::cout << "failure";
            return false;
        }
    }
    return true;
}
} // namespace

std::unique_ptr<S2MapDrawing> S2MapDrawing::load(MapType landscape)
{
    // The files of the landscapes are numbered from 5 to 7
    const std::string number = std::to_string(5 + landscape);
    libsiedler2::Archiv archive;
    if(!loadArchive(global::gameDataFilePath / ("GFX/TEXTURES/TEX" + number + ".LBM"), archive))
        return nullptr;
    const auto* terrainPicture = dynamic_cast<const libsiedler2::ArchivItem_BitmapBase*>(archive.get(0));
    if(!terrainPicture
       || Extent(terrainPicture->getWidth(), terrainPicture->getHeight()) != Extent::all(terrainPictureSize))
        return nullptr;

    std::unique_ptr<S2MapDrawing> result(new S2MapDrawing);
    result->terrains_ = {Extent::all(terrainPictureSize), getColorNumbers(*terrainPicture)};
    const auto palette = readPalette("GFX/PALETTE/PAL" + number + ".BBM");
    if(!palette || !loadShades(global::gameDataFilePath / ("DATA/TEXTURES/GOU" + number + ".DAT"), result->shades_))
        return nullptr;
    for(unsigned i = 0; i < result->colors_.size(); i++)
    {
        const auto color = toVgaColor(palette->get(i));
        result->colors_[i] = 0xFF000000 | color.r << 16 | color.g << 8 | color.b;
    }
    result->shadowColorNumbers_ = makeShadowColorNumbers(*palette);
    return result;
}

S2MapDrawing::Colors S2MapDrawing::getCurrentColors() const
{
    const unsigned step = getS2Ticks() / ticksPerColorStep;
    Colors result = colors_;
    for(unsigned i = 0; i < numWaterColors; i++)
        result[firstWaterColor + i] = colors_[firstWaterColor + (i + step) % numWaterColors];
    for(unsigned i = 0; i < numLavaColors; i++)
        result[firstLavaColor + i] = colors_[firstLavaColor + (i + step) % numLavaColors];
    return result;
}

void S2MapDrawing::draw(const MapData& map, const MapView& view, bool showBorders, bool showBuildHelp)
{
    if(screen_.size != view.getWindowSize())
    {
        screen_.size = view.getWindowSize();
        texture_.createEmpty(screen_.size);
    }
    screen_.pixels.assign(screen_.size.x * screen_.size.y, backgroundColor);

    const Rect shownArea = view.getShownArea();
    S2TerrainDrawing terrainDrawing(S2Rasterizer(screen_, terrains_, shades_), map, view, showBorders);
    const Rect points = getShownPoints(shownArea, 0);
    // The order matters, because the triangles overlap
    for(int y = points.top; y < points.bottom; y++)
    {
        for(int x = points.left; x < points.right; x++)
            terrainDrawing.drawPoint(x, y);
    }

    const auto getTreeStep = [](unsigned, const MapNode& node, Position) {
        // The lower 3 bits of the object type are the first picture
        return node.objectType + getS2Ticks() / ticksPerTreePicture;
    };
    for(const MapPicture& picture : getMapPictures(map, shownArea, showBuildHelp, getTreeStep))
        drawPicture(picture, view);

    const Colors colors = getCurrentColors();
    pixels_.resize(screen_.pixels.size());
    std::transform(screen_.pixels.begin(), screen_.pixels.end(), pixels_.begin(),
                   [&colors](Uint8 color) { return colors[color]; });
    texture_.upload(pixels_.data());
    texture_.draw(Position(0, 0));
}

void S2MapDrawing::drawPicture(const MapPicture& mapPicture, const MapView& view)
{
    const Picture& picture = getPicture(mapPicture.picture);
    const float zoom = view.getZoom();
    const Position pos = toScreenPos(view, mapPicture.pos);
    const auto toPicture = [zoom](int offset, int origin) {
        return static_cast<int>(std::floor((offset + 0.5f) / zoom)) + origin;
    };
    const PointF startOffset = PointF(-picture.origin) * zoom;
    const PointF endOffset = PointF(Position(picture.size) - picture.origin) * zoom;
    const Position start(std::max(0, pos.x + static_cast<int>(std::floor(startOffset.x))),
                         std::max(0, pos.y + static_cast<int>(std::floor(startOffset.y))));
    const Position end(std::min(static_cast<int>(screen_.size.x), pos.x + static_cast<int>(std::ceil(endOffset.x))),
                       std::min(static_cast<int>(screen_.size.y), pos.y + static_cast<int>(std::ceil(endOffset.y))));
    for(int y = start.y; y < end.y; y++)
    {
        const int pictureY = toPicture(y - pos.y, picture.origin.y);
        if(pictureY < 0 || pictureY >= static_cast<int>(picture.size.y))
            continue;
        for(int x = start.x; x < end.x; x++)
        {
            const int pictureX = toPicture(x - pos.x, picture.origin.x);
            if(pictureX < 0 || pictureX >= static_cast<int>(picture.size.x))
                continue;
            // Color 0 is transparent
            if(const Uint8 color = picture.colorNumbers[pictureY * picture.size.x + pictureX])
            {
                Uint8& pixel = screen_.pixels[y * screen_.size.x + x];
                pixel = picture.isShadow ? shadowColorNumbers_[pixel] : color;
            }
        }
    }
}
