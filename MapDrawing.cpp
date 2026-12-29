// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MapDrawing.h"
#include "MapRules.h"
#include "Pictures.h"
#include "RttrConfig.h"
#include "globals.h"
#include "gameData/EdgeDesc.h"
#include "gameData/LandscapeDesc.h"
#include "gameData/TerrainDesc.h"
#include <libsiedler2/Archiv.h>
#include <libsiedler2/ArchivItem_BitmapBase.h>
#include <libsiedler2/ArchivItem_Palette.h>
#include <libsiedler2/ArchivItem_PaletteAnimation.h>
#include <libsiedler2/enumTypes.h>
#include <glad/glad.h>
#include <SDL.h>
#include <algorithm>
#include <array>
#include <memory>
#include <numeric>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {
/// All pictures of the animated terrain of each landscape. Each contains all terrains of the landscape
std::array<std::vector<Texture>, NUM_LANDSCAPES> terrainTextures;

struct TerrainPoint
{
    PointF pos;
    float brightness;
};

/// Corner of a triangle as read by OpenGL
struct Corner
{
    PointF pos;
    /// Position in the terrain picture in pixels
    PointF texturePos;
    /// Factors for red, green and blue of the picture
    std::array<float, 3> color;
};
using Triangles = std::vector<Corner>;

/// A point of the repeated map, which may lie outside the map
struct RepeatedPoint
{
    const MapNode* node;
    Position pos;
};

RepeatedPoint getRepeatedPoint(const MapData& map, Position point)
{
    return {&map.getVertex(map.wrap(point)), map.getPixelPos(point)};
}

/// Return the brightness for the shading of a point. 1 is twice as bright as the picture
float getBrightness(const MapNode& node)
{
    const float shading = node.shading;
    return (shading / 90.f - shading * shading / 65536.f + 0.38f) / 2;
}

TerrainPoint getMiddle(const TerrainPoint& a, const TerrainPoint& b, const TerrainPoint& c)
{
    return {(a.pos + b.pos + c.pos) / 3.f, (a.brightness + b.brightness + c.brightness) / 3};
}

void addTriangle(Triangles& triangles, const std::array<TerrainPoint, 3>& corners,
                 const std::array<PointF, 3>& texturePos)
{
    for(unsigned i = 0; i < corners.size(); i++)
    {
        const float brightness = corners[i].brightness;
        triangles.push_back({corners[i].pos, texturePos[i], {brightness, brightness, brightness}});
    }
}

/// The terrain with the higher priority covers a part of the other one next to their common edge
/// @param terrain1 Terrain to the left of the edge when looking from its start to its end
/// @param middle1, middle2 The middle of the triangles with these terrains
void addBorder(Triangles& triangles, const TerrainDesc& terrain1, const TerrainDesc& terrain2,
               const TerrainPoint& edgeStart, const TerrainPoint& edgeEnd, const TerrainPoint& middle1,
               const TerrainPoint& middle2)
{
    if(terrain1.edgePriority == terrain2.edgePriority)
        return;
    const bool isFirstAbove = terrain1.edgePriority > terrain2.edgePriority;
    const auto edgeType = (isFirstAbove ? terrain1 : terrain2).edgeType;
    if(!edgeType)
        return;
    // Use the middle of the pixels like the terrain, so that nothing of the next picture is shown
    const Rect& area = global::worldDesc.get(edgeType).posInTexture;
    const float left = area.left + 0.5f;
    const float right = area.right - 0.5f;
    std::array<TerrainPoint, 3> corners = {edgeStart, edgeEnd, isFirstAbove ? middle2 : middle1};
    std::array<PointF, 3> texturePos = {PointF(left, area.top + 0.5f), PointF(right, area.top + 0.5f),
                                        PointF((left + right) / 2, area.bottom - 0.5f)};
    // Use the same direction as for the terrain, because OpenGL recognizes by it which triangles face away
    if(isFirstAbove)
    {
        std::swap(corners[0], corners[1]);
        std::swap(texturePos[0], texturePos[1]);
    }
    addTriangle(triangles, corners, texturePos);
}

void drawTriangles(const Triangles& triangles)
{
    if(triangles.empty())
        return;
    glVertexPointer(2, GL_FLOAT, sizeof(Corner), &triangles[0].pos);
    glTexCoordPointer(2, GL_FLOAT, sizeof(Corner), &triangles[0].texturePos);
    glColorPointer(3, GL_FLOAT, sizeof(Corner), &triangles[0].color);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(triangles.size()));
}

/// First picture of each tree type
constexpr std::array<int, 9> treePictures = {MAPPIC_TREE_PINE,    MAPPIC_TREE_BIRCH,  MAPPIC_TREE_OAK,
                                             MAPPIC_TREE_PALM1,   MAPPIC_TREE_PALM2,  MAPPIC_TREE_PINEAPPLE,
                                             MAPPIC_TREE_CYPRESS, MAPPIC_TREE_CHERRY, MAPPIC_TREE_FIR};
/// Number of pictures in the animation of each tree
constexpr unsigned numTreePictures = 8;

/// The pictures of objects and their shadows reach at most this many pixels beyond their point. The shadow of a palm
/// (DATA/MAP00.LST, number 364) reaches the farthest, 82 pixels to the right.
constexpr int objectMarginPx = 82;

/// Return the picture for a landscape object or 0 if it is unknown
int getLandscapeObjectPicture(LandscapeObject object)
{
    switch(object)
    {
        case LandscapeObject::Mushroom1: return MAPPIC_MUSHROOM1;
        case LandscapeObject::Mushroom2: return MAPPIC_MUSHROOM2;
        case LandscapeObject::Stone1: return MAPPIC_STONE1;
        case LandscapeObject::Stone2: return MAPPIC_STONE2;
        case LandscapeObject::Stone3: return MAPPIC_STONE3;
        case LandscapeObject::DeadTreeTrunk: return MAPPIC_TREE_TRUNK_DEAD;
        case LandscapeObject::DeadTree: return MAPPIC_TREE_DEAD;
        case LandscapeObject::Bone1: return MAPPIC_BONE1;
        case LandscapeObject::Bone2: return MAPPIC_BONE2;
        case LandscapeObject::Flowers: return MAPPIC_FLOWERS;
        case LandscapeObject::Bush1: return MAPPIC_BUSH1;
        case LandscapeObject::Bush2: return MAPPIC_BUSH2;
        case LandscapeObject::Bush3: return MAPPIC_BUSH3;
        case LandscapeObject::Bush4: return MAPPIC_BUSH4;
        case LandscapeObject::BigRock: return MAPPIC_ROCK4;
        case LandscapeObject::Cactus1: return MAPPIC_CACTUS1;
        case LandscapeObject::Cactus2: return MAPPIC_CACTUS2;
        case LandscapeObject::Shrub1: return MAPPIC_SHRUB1;
        case LandscapeObject::Shrub2: return MAPPIC_SHRUB2;
        case LandscapeObject::Shrub3: return MAPPIC_SHRUB3;
        case LandscapeObject::Shrub4: return MAPPIC_SHRUB4;
        case LandscapeObject::StrandedShip: return MIS0BOBS_SHIP;
        case LandscapeObject::Gate: return MAPPIC_GATE;
        case LandscapeObject::OpenGate:
        {
            // Milliseconds until the pictures repeat
            constexpr unsigned duration = 630 * 5 / 4;
            return OPEN_GATE + (SDL_GetTicks() % duration * NUM_OPEN_GATES / duration + 1) % NUM_OPEN_GATES;
        }
        case LandscapeObject::Stalagmite1: return MIS1BOBS_STONE1;
        case LandscapeObject::Stalagmite2: return MIS1BOBS_STONE2;
        case LandscapeObject::Stalagmite3: return MIS1BOBS_STONE3;
        case LandscapeObject::Stalagmite4: return MIS1BOBS_STONE4;
        case LandscapeObject::Stalagmite5: return MIS1BOBS_STONE5;
        case LandscapeObject::Stalagmite6: return MIS1BOBS_STONE6;
        case LandscapeObject::Stalagmite7: return MIS1BOBS_STONE7;
        case LandscapeObject::BigDeadTree1: return MIS1BOBS_TREE1;
        case LandscapeObject::BigDeadTree2: return MIS1BOBS_TREE2;
        case LandscapeObject::RibCage: return MIS1BOBS_SKELETON;
        case LandscapeObject::Mushroom3: return MAPPIC_MUSHROOM3;
        case LandscapeObject::Stone4: return MAPPIC_STONE4;
        case LandscapeObject::Stone5: return MAPPIC_STONE5;
        case LandscapeObject::Pebble1: return MAPPIC_PEBBLE1;
        case LandscapeObject::Pebble2: return MAPPIC_PEBBLE2;
        case LandscapeObject::Pebble3: return MAPPIC_PEBBLE3;
        case LandscapeObject::BigGrass: return MAPPIC_SHRUB5;
        case LandscapeObject::BlueFlowers: return MAPPIC_SHRUB6;
        case LandscapeObject::SmallGrass: return MAPPIC_SHRUB7;
        case LandscapeObject::Snowman: return MAPPIC_SNOWMAN;
        case LandscapeObject::Tent: return MIS2BOBS_TENT;
        case LandscapeObject::GuardhouseRuin: return MIS2BOBS_GUARDHOUSE;
        case LandscapeObject::GuardTowerRuin: return MIS2BOBS_GUARDTOWER;
        case LandscapeObject::CastleRuin: return MIS2BOBS_FORTRESS;
        case LandscapeObject::Doll: return MIS2BOBS_PUPPY;
        case LandscapeObject::VikingWithBoat: return MIS3BOBS_VIKING;
        case LandscapeObject::Scrolls: return MIS4BOBS_SCROLLS;
        case LandscapeObject::WhaleSkeleton1: return MIS5BOBS_SKELETON1;
        case LandscapeObject::WhaleSkeleton2: return MIS5BOBS_SKELETON2;
        case LandscapeObject::Cave: return MIS5BOBS_CAVE;
    }
    return 0;
}

/// Return the picture for an object of the map or 0 if nothing is shown
int getObjectPicture(const MapData& map, Position point, const GetTreeStep& getTreeStep)
{
    const MapNode& node = map.getVertex(point);
    const Uint8 objectType = node.objectType;
    const Uint8 objectInfo = node.objectInfo;
    if(isHeadquarters(node))
        return getFlagPicture(objectType);
    // RTTR removes objects on points covered by a castle ruin
    if(getCoveringCastleRuin(map, point))
        return 0;
    if(const auto tree = getTree(objectType, objectInfo))
        return treePictures.at(*tree) + static_cast<int>(getTreeStep(*tree, node, point) % numTreePictures);
    if(isGranite(objectType, objectInfo))
        return (objectInfo == 0xCC ? MAPPIC_GRANITE_1_1 : MAPPIC_GRANITE_2_1) + (objectType - 0x01);
    if(isLandscapeObject(objectInfo))
        return getLandscapeObjectPicture(static_cast<LandscapeObject>(objectType));
    return 0;
}

/// Return the shadow of a picture that is shown for an object
int getShadowPicture(int objectPicture)
{
    if(objectPicture / MAX_PICTURES_PER_FILE == FILE_OPEN_GATE)
        return MAPPIC_GATE_OPEN + 100;
    if(objectPicture / MAX_PICTURES_PER_FILE != FILE_MAP)
        return objectPicture + 1;
    return objectPicture + (objectPicture < MAPPIC_MUSHROOM1 ? 150 : 100);
}

/// Return the picture for a resource or 0 if it is not shown
int getResourcePicture(Uint8 resource)
{
    switch(resource & 0xF8)
    {
        case 0x40: return PICTURE_RESOURCE_COAL;
        case 0x48: return PICTURE_RESOURCE_ORE;
        case 0x50: return PICTURE_RESOURCE_GOLD;
        case 0x58: return PICTURE_RESOURCE_GRANITE;
        default: return 0;
    }
}

/// Return the picture for the building help or 0 if nothing can be built
int getBuildHelpPicture(const MapData& map, Position point)
{
    switch(getBuildingPlace(map, point))
    {
        case BuildingPlace::Flag: return MAPPIC_FLAG;
        case BuildingPlace::Small: return MAPPIC_HOUSE_SMALL;
        case BuildingPlace::Medium: return MAPPIC_HOUSE_MIDDLE;
        case BuildingPlace::Castle:
            return (map.getVertex(point).rsuTexture & libsiedler2::HARBOR_MASK) ? MAPPIC_HOUSE_HARBOUR :
                                                                                  MAPPIC_HOUSE_BIG;
        case BuildingPlace::Mine: return MAPPIC_MINE;
        default: return 0;
    }
}
} // namespace

Rect getShownPoints(const Rect& view, int margin)
{
    // Raised terrain is shown further up and lowered terrain further down. Damaged maps may contain any height
    const int maxRaised = PIXELS_PER_HEIGHT * (0xFF - GROUND_VERTEX_HEIGHT);
    const int maxLowered = PIXELS_PER_HEIGHT * GROUND_VERTEX_HEIGHT;
    Rect result;
    result.left = floorDiv(view.left - margin, TRIANGLE_WIDTH) - 1;
    result.right = floorDiv(view.right + margin, TRIANGLE_WIDTH) + 2;
    result.top = floorDiv(view.top - margin - maxLowered, TRIANGLE_HEIGHT) - 1;
    result.bottom = floorDiv(view.bottom + margin + maxRaised, TRIANGLE_HEIGHT) + 2;
    return result;
}

bool loadTerrainTextures()
{
    for(const LandscapeDesc& landscape : global::worldDesc.landscapes)
    {
        if(landscape.s2Id >= terrainTextures.size())
            continue;
        std::string file;
        std::set<int> usedAnimations;
        for(const TerrainDesc& terrain : global::worldDesc.terrain)
        {
            if(&global::worldDesc.get(terrain.landscape) != &landscape)
                continue;
            file = terrain.texturePath;
            if(terrain.palAnimIdx >= 0)
                usedAnimations.insert(terrain.palAnimIdx);
        }

        libsiedler2::Archiv archive;
        if(!loadArchive(RTTRCONFIG.expandPath(file), archive))
            return false;
        const auto* picture = dynamic_cast<const libsiedler2::ArchivItem_BitmapBase*>(archive[0]);
        if(!picture || !picture->getPalette())
            return false;

        // An animation moves some colors of the palette by one in each step
        unsigned numFrames = 1;
        std::vector<libsiedler2::ArchivItem_PaletteAnimation> animations;
        for(const int number : usedAnimations)
        {
            if(const auto* animation =
                 dynamic_cast<const libsiedler2::ArchivItem_PaletteAnimation*>(archive.get(number)))
            {
                animations.push_back(*animation);
                animations.back().isActive = true;
                animations.back().moveUp = false;
                numFrames = std::lcm(numFrames, animation->lastClr - animation->firstClr + 1u);
            }
        }

        auto& textures = terrainTextures[landscape.s2Id];
        textures.clear();
        const Extent size(picture->getWidth(), picture->getHeight());
        auto palette = std::make_unique<libsiedler2::ArchivItem_Palette>(*picture->getPalette());
        for(unsigned frame = 0; frame < numFrames; frame++)
        {
            std::vector<uint32_t> pixels;
            pixels.reserve(size.x * size.y);
            for(unsigned y = 0; y < size.y; y++)
            {
                for(unsigned x = 0; x < size.x; x++)
                {
                    const uint8_t index = picture->getPixelClrIdx(x, y);
                    const auto color = palette->get(index);
                    const uint32_t alpha = palette->isTransparent(index) ? 0x00 : 0xFF;
                    pixels.push_back(alpha << 24 | color.r << 16 | color.g << 8 | color.b);
                }
            }
            textures.emplace_back().load(pixels.data(), size);
            for(const auto& animation : animations)
                palette = animation.apply(*palette);
        }
    }
    return std::none_of(terrainTextures.begin(), terrainTextures.end(), [](const auto& t) { return t.empty(); });
}

void drawTerrain(const MapData& map, const Rect& view, bool showBorders)
{
    Triangles triangles, borders;
    const int viewHeight = static_cast<int>(view.getSize().y);
    const auto area = getShownPoints(view, 0);
    for(int row = area.top; row < area.bottom; row++)
    {
        // Odd rows are shifted half a triangle to the right
        const int shift = positiveModulo(row, 2);
        for(int column = area.left; column < area.right; column++)
        {
            const std::array<RepeatedPoint, 6> points = {
              getRepeatedPoint(map, {column, row}),
              getRepeatedPoint(map, {column + 1, row}),
              getRepeatedPoint(map, {column + shift - 1, row + 1}),
              getRepeatedPoint(map, {column + shift, row + 1}),
              getRepeatedPoint(map, {column + shift + 1, row + 1}),
              getRepeatedPoint(map, {column, row + 2}),
            };
            std::array<TerrainPoint, points.size()> corners;
            for(unsigned i = 0; i < points.size(); i++)
                corners[i] = {PointF(points[i].pos - view.getOrigin()), getBrightness(*points[i].node)};
            const auto [minY, maxY] = std::minmax_element(
              corners.begin(), corners.end(), [](const auto& a, const auto& b) { return a.pos.y < b.pos.y; });
            if(minY->pos.y > viewHeight || maxY->pos.y < 0)
                continue;

            // Two triangles belong to each point: one below it and one to the right
            const auto& [point, east, southWest, southEast, southEast2, south] = corners;
            const TerrainDesc* below = map.getTerrain(points[0].node->rsuTexture);
            const TerrainDesc* right = map.getTerrain(points[0].node->usdTexture);
            const TerrainDesc* belowEast = map.getTerrain(points[1].node->rsuTexture);
            const TerrainDesc* rightOfSouthWest = map.getTerrain(points[2].node->usdTexture);
            if(!below || !right || !belowEast || !rightOfSouthWest)
                continue;

            const auto rsuPos = below->getRSUTriangle();
            const auto usdPos = right->getUSDTriangle();
            addTriangle(triangles, {point, southWest, southEast}, {rsuPos.tip, rsuPos.left, rsuPos.right});
            addTriangle(triangles, {point, southEast, east}, {usdPos.left, usdPos.tip, usdPos.right});

            if(showBorders)
            {
                const TerrainPoint middleBelow = getMiddle(point, southWest, southEast);
                const TerrainPoint middleRight = getMiddle(point, southEast, east);
                addBorder(borders, *right, *below, point, southEast, middleRight, middleBelow);
                addBorder(borders, *right, *belowEast, southEast, east, middleRight,
                          getMiddle(east, southEast, southEast2));
                addBorder(borders, *below, *rightOfSouthWest, southWest, southEast, middleBelow,
                          getMiddle(southWest, south, southEast));
            }
        }
    }

    const auto& textures = terrainTextures[map.type];
    const Texture& texture = textures[SDL_GetTicks() / 197 % textures.size()];
    glBindTexture(GL_TEXTURE_2D, texture.getHandle());
    // Use positions in pixels for the texture
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glScalef(1.f / texture.getSize().x, 1.f / texture.getSize().y, 1.f);
    // Double the brightness
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    glTexEnvf(GL_TEXTURE_ENV, GL_RGB_SCALE, 2.f);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);

    // On slopes that are steeper than the editor allows, some triangles face away and are hidden by others
    glEnable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    drawTriangles(triangles);
    glEnable(GL_BLEND);
    drawTriangles(borders);
    glDisable(GL_CULL_FACE);

    glDisableClientState(GL_COLOR_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glColor4f(1.f, 1.f, 1.f, 1.f);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
}

std::vector<MapPicture> getMapPictures(const MapData& map, const Rect& view, bool showBuildHelp,
                                       const GetTreeStep& getTreeStep)
{
    std::vector<MapPicture> result;
    const auto area = getShownPoints(view, objectMarginPx);
    for(int row = area.top; row < area.bottom; row++)
    {
        for(int column = area.left; column < area.right; column++)
        {
            const Position pos = map.getPixelPos({column, row});
            if(pos.y < view.top - objectMarginPx || pos.y > view.bottom + objectMarginPx)
                continue;

            const Position point = map.wrap({column, row});
            const MapNode& node = map.getVertex(point);
            if(const int picture = getObjectPicture(map, point, getTreeStep))
            {
                if(!isHeadquarters(node)) // The flag of a headquarters has no shadow
                    result.push_back({getShadowPicture(picture), pos});
                result.push_back({picture, pos});
            }
            if(const int picture = getResourcePicture(node.resource))
            {
                for(int i = 0; i < node.resource % 8; i++)
                    result.push_back({picture, pos - Position(0, 4 * i)});
            }
            if(node.hasAnimal())
                result.push_back({PICTURE_SMALL_BEAR + node.animal, pos});
            if(showBuildHelp)
            {
                if(const int picture = getBuildHelpPicture(map, point))
                    result.push_back({picture, pos});
            }
        }
    }
    return result;
}

void drawObjects(const MapData& map, const Rect& view, bool showBuildHelp)
{
    const auto getTreeStep = [](unsigned tree, const MapNode&, Position point) {
        // Neighboring trees move at different speeds and start with different pictures
        const unsigned x = point.x;
        const unsigned y = point.y;
        const unsigned duration = 630 * (7 - x % 2) / (3 + y % 3);
        const unsigned offset = x * y * 10 * tree;
        return SDL_GetTicks() % duration * numTreePictures / duration + offset;
    };
    for(const MapPicture& picture : getMapPictures(map, view, showBuildHelp, getTreeStep))
        drawPicture(picture.picture, picture.pos - view.getOrigin());
}

void drawMapFrame(Extent screenSize)
{
    const Position size(screenSize);
    if(screenSize == Extent(800, 600))
        getTexture(MAINFRAME_800_600).draw(Position(0, 0));
    else if(screenSize == Extent(1024, 768))
        getTexture(MAINFRAME_1024_768).draw(Position(0, 0));
    else if(screenSize == Extent(1280, 1024))
    {
        getTexture(MAINFRAME_LEFT_1280_1024).draw(Position(0, 0));
        getTexture(MAINFRAME_RIGHT_1280_1024).draw(Position(640, 0));
    } else
    {
        const Texture& frame = getTexture(MAINFRAME_640_480);
        const Position frameSize(640, 480);
        constexpr int cornerSize = 150;
        constexpr int edgeWidth = 12;
        // Repeat the edges between the corners
        for(int x = cornerSize; x < size.x - cornerSize; x += cornerSize)
        {
            const Extent partSize(std::min(cornerSize, size.x - cornerSize - x), edgeWidth);
            frame.draw(Position(x, 0), Rect(Position(cornerSize, 0), partSize));
            frame.draw(Position(x, size.y - edgeWidth), Rect(Position(cornerSize, 0), partSize));
        }
        for(int y = cornerSize; y < size.y - cornerSize; y += cornerSize)
        {
            const Extent partSize(edgeWidth, std::min(cornerSize, size.y - cornerSize - y));
            frame.draw(Position(0, y), Rect(Position(0, cornerSize), partSize));
            frame.draw(Position(size.x - edgeWidth, y), Rect(Position(0, cornerSize), partSize));
        }
        const Extent corner = Extent::all(cornerSize);
        for(const Position side : {Position(0, 0), Position(1, 0), Position(0, 1), Position(1, 1)})
            frame.draw(side * (size - Position(corner)), Rect(side * (frameSize - Position(corner)), corner));
    }

    // Statues in the corners of the frame
    for(const auto& [picture, side] :
        {std::pair{STATUE_UP_LEFT, Position(0, 0)}, std::pair{STATUE_UP_RIGHT, Position(1, 0)},
         std::pair{STATUE_DOWN_LEFT, Position(0, 1)}, std::pair{STATUE_DOWN_RIGHT, Position(1, 1)}})
    {
        const Texture& statue = getTexture(picture);
        const Position distance(12, 12);
        statue.draw(distance + side * (size - distance * 2 - Position(statue.getSize())));
    }
}
