// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MapDrawing.h"
#include "CIO/CFont.h"
#include "Pictures.h"
#include "globals.h"
#include <SDL.h>
#include <algorithm>
#include <array>

namespace {
/// Object pictures (trees, stones, ...) reach at most this many pixels beyond their point: The picture of the door
/// (DATA/MAP00.LST, number 560) reaches the farthest, 79 pixels above its point.
constexpr int objectMarginPx = 79;

/// Draw the picture so that it stands on the given point
void drawOnPoint(int picture, Position pos)
{
    const Picture& pic = getPicture(picture);
    getTexture(picture).draw(pos - Position(pic.nx, pic.ny));
}

/// Return the picture for an object of the map or 0 if nothing is shown
int getObjectPicture(Uint8 objectType, Uint8 objectInfo)
{
    switch(objectInfo)
    {
        // trees
        case 0xC4:
        case 0xC5:
        case 0xC6:
        {
            // Bits 6 and 7 of the type and the lowest bits of the info select the tree, bits 0 to 2 the first picture
            // of its animation
            constexpr std::array<int, 9> trees = {MAPPIC_TREE_PINE,    MAPPIC_TREE_BIRCH,  MAPPIC_TREE_OAK,
                                                  MAPPIC_TREE_PALM1,   MAPPIC_TREE_PALM2,  MAPPIC_TREE_PINEAPPLE,
                                                  MAPPIC_TREE_CYPRESS, MAPPIC_TREE_CHERRY, MAPPIC_TREE_FIR};
            const unsigned tree = (objectInfo - 0xC4) * 4 + (objectType >> 6);
            if((objectType & 0x38) != 0x30 || tree >= trees.size())
                return 0;
            return trees[tree] + (objectType + SDL_GetTicks() / 33) % 8;
        }
        // landscape objects
        case 0xC8:
            if(objectType <= 0x0F && objectType != 0x0B)
                return MAPPIC_MUSHROOM1 + objectType;
            if(objectType >= 0x10 && objectType <= 0x14)
                return MAPPIC_BUSH2 + (objectType - 0x10);
            if(objectType >= 0x18 && objectType <= 0x1E)
                return MIS1BOBS_STONE1 + (objectType - 0x18) * 2; // The shadows are in between
            if(objectType >= 0x25 && objectType <= 0x27)
                return MAPPIC_PEBBLE1 + (objectType - 0x25);
            if(objectType == 0x16)
                return MAPPIC_DOOR;
            return (objectType == 0x22) ? MAPPIC_MUSHROOM3 : 0;
        // granite
        case 0xCC: return MAPPIC_GRANITE_1_1 + (objectType - 0x01);
        case 0xCD: return MAPPIC_GRANITE_2_1 + (objectType - 0x01);
        // headquarters, the type is the number of the player. The original game has only 7 players with different flags
        case 0x80: return FLAG_BLUE_DARK + objectType % 7;
        default: return 0;
    }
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
int getBuildHelpPicture(const MapNode& node)
{
    switch(node.build % 8)
    {
        case 0x01: return MAPPIC_FLAG;
        case 0x02: return MAPPIC_HOUSE_SMALL;
        case 0x03: return MAPPIC_HOUSE_MIDDLE;
        case 0x04: return (node.rsuTexture & 0x40) ? MAPPIC_HOUSE_HARBOUR : MAPPIC_HOUSE_BIG;
        case 0x05: return MAPPIC_MINE;
        default: return 0;
    }
}

void drawFrame(const Extent& screenSize)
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
        {
            frame.draw(side * (size - Position(corner)), Rect(side * (frameSize - Position(corner)), corner));
        }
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

void drawLowerMenuBar(const Position& bottomCenter)
{
    const Texture& bar = getTexture(MENUBAR);
    bar.draw(bottomCenter - Position(bar.getSize().x / 2, bar.getSize().y));

    for(const int x : {-236, -199, -162, -125, -88, -51, -14, 92, 129, 166, 203})
        getTexture(BUTTON_GREEN1_DARK).drawTiled(Rect(bottomCenter + Position(x, -36), Extent(37, 32)));

    getTexture(MENUBAR_HEIGHT).draw(bottomCenter + Position(-232, -35));
    getTexture(MENUBAR_TEXTURE).draw(bottomCenter + Position(-195, -35));
    getTexture(MENUBAR_TREE).draw(bottomCenter + Position(-158, -37));
    getTexture(MENUBAR_RESOURCE).draw(bottomCenter + Position(-121, -32));
    getTexture(MENUBAR_LANDSCAPE).draw(bottomCenter + Position(-84, -37));
    getTexture(MENUBAR_ANIMAL).draw(bottomCenter + Position(-48, -36));
    getTexture(MENUBAR_PLAYER).draw(bottomCenter + Position(-10, -34));

    getTexture(MENUBAR_BUILDHELP).draw(bottomCenter + Position(96, -35));
    getTexture(MENUBAR_MINIMAP).draw(bottomCenter + Position(131, -37));
    getTexture(MENUBAR_NEWWORLD).draw(bottomCenter + Position(166, -37));
    getTexture(MENUBAR_COMPUTER).draw(bottomCenter + Position(207, -35));
}

void drawRightMenuBar(const Position& rightCenter)
{
    const Texture& bar = getTexture(MENUBAR);
    bar.drawTurnedLeft(rightCenter - Position(bar.getSize().y, bar.getSize().x / 2));

    for(const int y : {-239, -202, -165, -128, -22, 15, 52, 89, 126, 163, 200})
        getTexture(BUTTON_GREEN1_DARK).drawTiled(Rect(rightCenter + Position(-36, y), Extent(32, 37)));

    // Cursor menu
    getTexture(CURSOR_SYMBOL_ARROW_UP).draw(rightCenter + Position(-33, -237));
    getTexture(CURSOR_SYMBOL_ARROW_DOWN).draw(rightCenter + Position(-20, -235));
    getTexture(CURSOR_SYMBOL_ARROW_DOWN).draw(rightCenter + Position(-33, -220));
    getTexture(CURSOR_SYMBOL_ARROW_UP).draw(rightCenter + Position(-20, -220));
    // Quickload and quicksave
    getTexture(MENUBAR_BUGKILL).draw(rightCenter + Position(-37, 162));
    CFont::draw("Load", rightCenter + Position(-35, 193));
    getTexture(MENUBAR_BUGKILL).draw(rightCenter + Position(-37, 200));
    CFont::draw("Save", rightCenter + Position(-35, 231));
}
} // namespace

void drawObjects(const bobMAP& map, const DisplayRectangle& view, bool showBuildHelp)
{
    // Raised terrain is shown further up and lowered terrain further down. Damaged maps may contain any height
    const int maxRaised = triangleIncrease * (0xFF - GROUND_VERTEX_HEIGHT);
    const int maxLowered = triangleIncrease * GROUND_VERTEX_HEIGHT;
    const int firstRow = floorDiv(view.top - objectMarginPx - maxLowered, triangleHeight);
    const int lastRow = floorDiv(view.bottom + objectMarginPx + maxRaised, triangleHeight) + 1;
    const int firstColumn = floorDiv(view.left - objectMarginPx, triangleWidth) - 1;
    const int lastColumn = floorDiv(view.right + objectMarginPx, triangleWidth) + 1;

    for(int row = firstRow; row <= lastRow; row++)
    {
        for(int column = firstColumn; column <= lastColumn; column++)
        {
            // The map repeats beyond its edges
            const MapNode& node = map.getVertex(positiveModulo(column, map.width), positiveModulo(row, map.height));
            const Position pos = Position(node.x, node.y)
                                 + Position(floorDiv(column, map.width), floorDiv(row, map.height))
                                     * Position(map.width_pixel, map.height_pixel)
                                 - view.getOrigin();
            if(pos.y < -objectMarginPx || pos.y > static_cast<int>(view.getSize().y) + objectMarginPx)
                continue;

            if(const int picture = getObjectPicture(node.objectType, node.objectInfo))
                drawOnPoint(picture, pos);
            if(const int picture = getResourcePicture(node.resource))
            {
                for(int i = 1; i <= node.resource % 8; i++)
                    drawOnPoint(picture, pos - Position(0, 4 * i));
            }
            if(node.animal > 0x00 && node.animal <= 0x06)
                drawOnPoint(PICTURE_SMALL_BEAR + node.animal, pos);
            if(showBuildHelp)
            {
                if(const int picture = getBuildHelpPicture(node))
                    drawOnPoint(picture, pos);
            }
        }
    }
}

void drawMapFrame(const Extent& screenSize)
{
    drawFrame(screenSize);
    drawLowerMenuBar(Position(screenSize.x / 2, screenSize.y));
    drawRightMenuBar(Position(screenSize.x, screenSize.y / 2));
}
