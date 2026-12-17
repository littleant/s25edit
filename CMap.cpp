// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CMap.h"
#include "CGame.h"
#include "CIO/CFont.h"
#include "MapDrawing.h"
#include "MapEditing.h"
#include "MapFile.h"
#include "Pictures.h"
#include "callbacks.h"
#include "globals.h"
#include "helpers/format.hpp"
#include "s25util/utf8.h"
#include <glad/glad.h>
#include <array>
#include <cstdlib>
#include <string>

CMap::CMap(MapData newMap, const boost::filesystem::path& filepath)
{
    openMap(std::move(newMap), filepath);
}

CMap::~CMap()
{
    // Make sure the cursor is unstuck
    stopScrolling();
}

void CMap::openMap(MapData newMap, const boost::filesystem::path& filepath)
{
    map_ = std::move(newMap);
    history_.clear();
    filepath_ = filepath;
    view_.setWindowSize(global::s2->GameResolution);
    view_.showMap(map_.getSizeInPixels());
    loadMapPics();

    playersWithRemovedHQs_ = removeExtraHeadquarters(map_);
    updateShading(map_);

    active = true;
    cursorPoint_ = {10, 10};
    RenderBuildHelp = false;
    RenderBorders = true;
    brush_ = {};
    lastBrushSize_ = brush_.size;
    updateBrushPoints();
    mode = EDITOR_MODE_HEIGHT_RAISE;
    lastMode = EDITOR_MODE_HEIGHT_RAISE;
    modeContent = 0x00;
    modeContent2 = 0x00;
    MaxRaiseHeight = MAX_VERTEX_HEIGHT;
    MinReduceHeight = MIN_VERTEX_HEIGHT;
    HorizontalMovementLocked = false;
    VerticalMovementLocked = false;
}

std::string CMap::getMapname() const
{
    return s25util::ansiToUTF8(map_.header.getName());
}

void CMap::setMapname(const std::string& name)
{
    map_.header.setName(s25util::utf8ToAnsi(name).substr(0, MAX_MAP_TEXT_LENGTH));
}

std::string CMap::getAuthor() const
{
    return s25util::ansiToUTF8(map_.header.getAuthor());
}

void CMap::setAuthor(const std::string& author)
{
    map_.header.setAuthor(s25util::utf8ToAnsi(author).substr(0, MAX_MAP_TEXT_LENGTH));
}

template<class T_Change>
void CMap::changeMap(const T_Change& change)
{
    stopModifying();
    history_.startChange(map_);
    change(map_);
    history_.finishChange(map_);
}

void CMap::turn()
{
    changeMap(turnMap);
}

void CMap::mirrorUpperHalfToLower()
{
    changeMap(mirrorUpperHalf);
}

void CMap::mirrorLeftHalfToRight()
{
    changeMap(mirrorLeftHalf);
}

void CMap::setLandscape(MapType type)
{
    changeMap([type](MapData& map) { map.setLandscape(type); });
    onLandscapeChanged();
}

void CMap::onLandscapeChanged()
{
    // These windows show pictures of the landscape
    callback::EditorCursorMenu(MAP_QUIT);
    callback::EditorTextureMenu(MAP_QUIT);
    callback::EditorTreeMenu(MAP_QUIT);
    callback::EditorLandscapeMenu(MAP_QUIT);
    callback::MinimapMenu(MAP_QUIT);
    callback::EditorResourceMenu(MAP_QUIT);
    callback::EditorAnimalMenu(MAP_QUIT);
    callback::EditorPlayerMenu(MAP_QUIT);
    loadMapPics();
}

void CMap::undoOrRedo(void (MapHistory::*action)(MapData&))
{
    // A change is only complete after the mouse button was released
    if(isModifying())
        return;
    const MapType oldType = map_.type;
    (history_.*action)(map_);
    if(map_.type != oldType)
        onLandscapeChanged();
}

void CMap::loadMapPics()
{
    const std::string picFile = "DATA/MAP0" + std::to_string(map_.type) + ".LST";
    loadPalette(picFile, PAL_MAPxx);
    loadPictures(FILE_MAP, picFile, PAL_MAPxx);
}

void CMap::startScrolling(Position pos)
{
    startScrollPos = pos;
    dragScrolling_ = global::s2->dragScrolling;
    // The cursor stays in place while the mouse motion moves the map
    if(!dragScrolling_)
        SDL_SetRelativeMouseMode(SDL_TRUE);
}

void CMap::stopScrolling()
{
    if(startScrollPos && !dragScrolling_)
    {
        SDL_SetRelativeMouseMode(SDL_FALSE);
        // SDL moved the cursor while the map was scrolled. When another window has the focus, the cursor belongs to it.
        if(SDL_GetKeyboardFocus())
            SDL_WarpMouseInWindow(nullptr, startScrollPos->x, startScrollPos->y);
    }
    startScrollPos = std::nullopt;
}

void CMap::onMouseMotion(const SDL_MouseMotionEvent& motion)
{
    // The right button was released outside of the window or while another one had the focus
    if(!(motion.state & SDL_BUTTON_RMASK))
        stopScrolling();
    // Same for the left button, otherwise we would keep changing the map
    if(!(motion.state & SDL_BUTTON_LMASK))
        stopModifying();
}

void CMap::setMouseData(const SDL_MouseMotionEvent& motion)
{
    // following code important for blitting the right field of the map
    // Are we scrolling? (right mouse button held)
    if(startScrollPos)
    {
        // The map moves by the mouse motion while the cursor stays at the start position.
        // When dragging, the map follows the cursor instead, so the part of the map under it stays there.
        Position offset(motion.xrel, motion.yrel);
        if(dragScrolling_)
            offset = -offset;
        if(HorizontalMovementLocked)
            offset.x = 0;
        if(VerticalMovementLocked)
            offset.y = 0;
        view_.move(offset);
    }

    moveCursor(isCursorFrozen() ? *startScrollPos : Position(motion.x, motion.y));
}

void CMap::onLeftMouseDown(const Point32& pos)
{ // find out if user clicked on one of the game menu pictures
    // we start with lower menubar
    const Point32 displaySize(view_.getWindowSize());
    if(pos.x >= (displaySize.x / 2 - 236) && pos.x <= (displaySize.x / 2 - 199) && pos.y >= (displaySize.y - 35)
       && pos.y <= (displaySize.y - 3))
    {
        // the height-mode picture was clicked
        mode = EDITOR_MODE_HEIGHT_RAISE;
    } else if(pos.x >= (displaySize.x / 2 - 199) && pos.x <= (displaySize.x / 2 - 162) && pos.y >= (displaySize.y - 35)
              && pos.y <= (displaySize.y - 3))
    {
        // the texture-mode picture was clicked
        callback::EditorTextureMenu(INITIALIZING_CALL);
    } else if(pos.x >= (displaySize.x / 2 - 162) && pos.x <= (displaySize.x / 2 - 125) && pos.y >= (displaySize.y - 35)
              && pos.y <= (displaySize.y - 3))
    {
        // the tree-mode picture was clicked
        callback::EditorTreeMenu(INITIALIZING_CALL);
    } else if(pos.x >= (displaySize.x / 2 - 125) && pos.x <= (displaySize.x / 2 - 88) && pos.y >= (displaySize.y - 35)
              && pos.y <= (displaySize.y - 3))
    {
        // the resource-mode picture was clicked
        callback::EditorResourceMenu(INITIALIZING_CALL);
    } else if(pos.x >= (displaySize.x / 2 - 88) && pos.x <= (displaySize.x / 2 - 51) && pos.y >= (displaySize.y - 35)
              && pos.y <= (displaySize.y - 3))
    {
        // the landscape-mode picture was clicked
        callback::EditorLandscapeMenu(INITIALIZING_CALL);
    } else if(pos.x >= (displaySize.x / 2 - 51) && pos.x <= (displaySize.x / 2 - 14) && pos.y >= (displaySize.y - 35)
              && pos.y <= (displaySize.y - 3))
    {
        // the animal-mode picture was clicked
        callback::EditorAnimalMenu(INITIALIZING_CALL);
    } else if(pos.x >= (displaySize.x / 2 - 14) && pos.x <= (displaySize.x / 2 + 23) && pos.y >= (displaySize.y - 35)
              && pos.y <= (displaySize.y - 3))
    {
        // the player-mode picture was clicked
        setBrushSize(0);
        callback::EditorPlayerMenu(INITIALIZING_CALL);
    } else if(pos.x >= (displaySize.x / 2 + 96) && pos.x <= (displaySize.x / 2 + 133) && pos.y >= (displaySize.y - 35)
              && pos.y <= (displaySize.y - 3))
    {
        // the build-help picture was clicked
        RenderBuildHelp = !RenderBuildHelp;
    } else if(pos.x >= (displaySize.x / 2 + 131) && pos.x <= (displaySize.x / 2 + 168) && pos.y >= (displaySize.y - 35)
              && pos.y <= (displaySize.y - 3))
    {
        // the minimap picture was clicked
        callback::MinimapMenu(INITIALIZING_CALL);
    } else if(pos.x >= (displaySize.x / 2 + 166) && pos.x <= (displaySize.x / 2 + 203) && pos.y >= (displaySize.y - 35)
              && pos.y <= (displaySize.y - 3))
    {
        // the create-world picture was clicked
        callback::EditorCreateMenu(INITIALIZING_CALL);
    } else if(pos.x >= (displaySize.x / 2 + 203) && pos.x <= (displaySize.x / 2 + 240) && pos.y >= (displaySize.y - 35)
              && pos.y <= (displaySize.y - 3))
    {
        // the editor-main-menu picture was clicked
        callback::EditorMainMenu(INITIALIZING_CALL);
    }
    // now we check the right menubar
    else if(pos.x >= (displaySize.x - 37) && pos.x <= (displaySize.x) && pos.y >= (displaySize.y / 2 + 162)
            && pos.y <= (displaySize.y / 2 + 199))
    {
        // the bugkill picture was clicked for quickload
        const auto filepath = global::userMapsPath / "quicksave.swd";
        auto newMap = loadMapFile(filepath);
        if(!newMap)
        {
            callback::ShowStatus(INITIALIZING_CALL);
            callback::ShowStatus(callback::SHOW_LOADING_FAILED);
            return;
        }
        callback::PleaseWait(INITIALIZING_CALL);
        // we have to close the windows and initialize them again to prevent failures
        callback::EditorCursorMenu(MAP_QUIT);
        callback::EditorTextureMenu(MAP_QUIT);
        callback::EditorTreeMenu(MAP_QUIT);
        callback::EditorLandscapeMenu(MAP_QUIT);
        callback::MinimapMenu(MAP_QUIT);
        callback::EditorResourceMenu(MAP_QUIT);
        callback::EditorAnimalMenu(MAP_QUIT);
        callback::EditorPlayerMenu(MAP_QUIT);
        callback::EditorSaveMenu(MAP_QUIT);
        callback::ShowStatus(MAP_QUIT);

        openMap(std::move(*newMap), filepath);
        callback::PleaseWait(WINDOW_QUIT_MESSAGE);
        if(!playersWithRemovedHQs_.empty())
        {
            callback::ShowStatus(INITIALIZING_CALL);
            callback::ShowStatus(callback::SHOW_HQS_REMOVED);
        }
    } else if(pos.x >= (displaySize.x - 37) && pos.x <= (displaySize.x) && pos.y >= (displaySize.y / 2 + 200)
              && pos.y <= (displaySize.y / 2 + 237))
    {
        // the bugkill picture was clicked for quicksave
        callback::PleaseWait(INITIALIZING_CALL);
        callback::ShowStatus(MAP_QUIT);
        if(!saveMapFile(global::userMapsPath / "quicksave.swd", map_).success)
        {
            callback::ShowStatus(INITIALIZING_CALL);
            callback::ShowStatus(callback::SHOW_SAVING_FAILED);
        }
        callback::PleaseWait(WINDOW_QUIT_MESSAGE);
    } else if(pos.x >= (displaySize.x - 37) && pos.x <= (displaySize.x) && pos.y >= (displaySize.y / 2 - 239)
              && pos.y <= (displaySize.y / 2 - 202))
    {
        // the cursor picture was clicked
        callback::EditorCursorMenu(INITIALIZING_CALL);
    } else
    {
        // no picture was clicked
        // change the map
        startModifying();
    }
}

void CMap::setMouseData(const SDL_MouseButtonEvent& button)
{
    if(button.state == SDL_PRESSED)
    {
        if(button.button == SDL_BUTTON_LEFT)
            onLeftMouseDown({button.x, button.y});
        else if(button.button == SDL_BUTTON_RIGHT)
            startScrolling(Position(button.x, button.y));
    } else if(button.state == SDL_RELEASED)
    {
        if(button.button == SDL_BUTTON_LEFT)
            stopModifying();
        else if(button.button == SDL_BUTTON_RIGHT)
            stopScrolling();
    }
}

void CMap::setKeyboardData(const SDL_KeyboardEvent& key)
{
    if(key.type == SDL_KEYDOWN)
    {
        switch(key.keysym.sym)
        {
            case SDLK_LSHIFT:
                if(mode == EDITOR_MODE_HEIGHT_RAISE)
                    mode = EDITOR_MODE_HEIGHT_REDUCE;
                else if(mode == EDITOR_MODE_RESOURCE_RAISE)
                    mode = EDITOR_MODE_RESOURCE_REDUCE;
                else if(mode == EDITOR_MODE_FLAG)
                    mode = EDITOR_MODE_FLAG_DELETE;
                break;
            case SDLK_LALT:
                if(mode == EDITOR_MODE_HEIGHT_RAISE)
                    mode = EDITOR_MODE_HEIGHT_PLANE;
                break;
            case SDLK_INSERT:
                if(mode == EDITOR_MODE_HEIGHT_RAISE || mode == EDITOR_MODE_HEIGHT_REDUCE)
                {
                    if(MaxRaiseHeight > MIN_VERTEX_HEIGHT)
                        MaxRaiseHeight--;
                }
                break;
            case SDLK_HOME:
                if(mode == EDITOR_MODE_HEIGHT_RAISE || mode == EDITOR_MODE_HEIGHT_REDUCE)
                {
                    MaxRaiseHeight = MAX_VERTEX_HEIGHT;
                }
                break;
            case SDLK_PAGEUP:
                if(mode == EDITOR_MODE_HEIGHT_RAISE || mode == EDITOR_MODE_HEIGHT_REDUCE)
                {
                    if(MaxRaiseHeight < MAX_VERTEX_HEIGHT)
                        MaxRaiseHeight++;
                }
                break;
            case SDLK_DELETE:
                if(mode == EDITOR_MODE_HEIGHT_RAISE || mode == EDITOR_MODE_HEIGHT_REDUCE)
                {
                    if(MinReduceHeight > MIN_VERTEX_HEIGHT)
                        MinReduceHeight--;
                }
                break;
            case SDLK_END:
                if(mode == EDITOR_MODE_HEIGHT_RAISE || mode == EDITOR_MODE_HEIGHT_REDUCE)
                {
                    MinReduceHeight = MIN_VERTEX_HEIGHT;
                }
                break;
            case SDLK_PAGEDOWN:
                if(mode == EDITOR_MODE_HEIGHT_RAISE || mode == EDITOR_MODE_HEIGHT_REDUCE)
                {
                    if(MinReduceHeight < MAX_VERTEX_HEIGHT)
                        MinReduceHeight++;
                }
                break;
            case SDLK_LCTRL:
                if(!key.repeat)
                {
                    lastMode = mode;
                    mode = EDITOR_MODE_CUT;
                }
                break;
            case SDLK_b:
                if(mode != EDITOR_MODE_HEIGHT_MAKE_BIG_HOUSE && mode != EDITOR_MODE_TEXTURE_MAKE_HARBOUR)
                {
                    lastMode = mode;
                    lastBrushSize_ = brush_.size;
                    setBrushSize(0);
                    mode = EDITOR_MODE_HEIGHT_MAKE_BIG_HOUSE;
                }
                break;
            case SDLK_h:
                if(mode != EDITOR_MODE_HEIGHT_MAKE_BIG_HOUSE && mode != EDITOR_MODE_TEXTURE_MAKE_HARBOUR)
                {
                    lastMode = mode;
                    lastBrushSize_ = brush_.size;
                    setBrushSize(0);
                    mode = EDITOR_MODE_TEXTURE_MAKE_HARBOUR;
                }
                break;
            case SDLK_r:
                callback::PleaseWait(INITIALIZING_CALL);
                turn();
                callback::PleaseWait(WINDOW_QUIT_MESSAGE);
                break;
            case SDLK_x:
                callback::PleaseWait(INITIALIZING_CALL);
                mirrorUpperHalfToLower();
                callback::PleaseWait(WINDOW_QUIT_MESSAGE);
                break;
            case SDLK_y:
                callback::PleaseWait(INITIALIZING_CALL);
                mirrorLeftHalfToRight();
                callback::PleaseWait(WINDOW_QUIT_MESSAGE);
                break;
            case SDLK_KP_PLUS: setBrushSize(std::min(brush_.size + 1, MAX_CHANGE_SECTION)); break;
            case SDLK_KP_MINUS: setBrushSize(std::max(brush_.size - 1, 0)); break;
            case SDLK_SPACE: RenderBuildHelp = !RenderBuildHelp; break;
            case SDLK_F11: RenderBorders = !RenderBorders; break;
            case SDLK_q:
                if(SDL_GetModState() & (KMOD_LSHIFT | KMOD_RSHIFT))
                    redo();
                else
                    undo();
                break;
            case SDLK_UP:
            case SDLK_DOWN:
            case SDLK_LEFT:
            case SDLK_RIGHT:
            {
                Position offset{key.keysym.sym == SDLK_LEFT ? -100 : (key.keysym.sym == SDLK_RIGHT ? 100 : 0),
                                key.keysym.sym == SDLK_UP ? -100 : (key.keysym.sym == SDLK_DOWN ? 100 : 0)};
                view_.move(offset);
            }
            break;
            case SDLK_F1: // help menu
                callback::EditorHelpMenu(INITIALIZING_CALL);
                break;
            case SDLK_g: setLandscape(MAP_GREENLAND); break;
            case SDLK_o: setLandscape(MAP_WASTELAND); break;
            case SDLK_w: setLandscape(MAP_WINTERLAND); break;
            case SDLK_F9: // lock horizontal movement
                HorizontalMovementLocked = !HorizontalMovementLocked;

                break;
            case SDLK_F10: // lock vertical movement
                VerticalMovementLocked = !VerticalMovementLocked;
                break;
            default:
                if(key.keysym.sym >= SDLK_1 && key.keysym.sym <= SDLK_9)
                    setBrushSize(key.keysym.sym - SDLK_1);
                else if(key.keysym.sym >= SDLK_KP_1 && key.keysym.sym <= SDLK_KP_9)
                    setBrushSize(key.keysym.sym - SDLK_KP_1);
                break;
        }
    } else if(key.type == SDL_KEYUP)
    {
        switch(key.keysym.sym)
        {
            case SDLK_LSHIFT: // user probably released EDITOR_MODE_HEIGHT_REDUCE
                if(mode == EDITOR_MODE_HEIGHT_REDUCE)
                    mode = EDITOR_MODE_HEIGHT_RAISE;
                else if(mode == EDITOR_MODE_RESOURCE_REDUCE)
                    mode = EDITOR_MODE_RESOURCE_RAISE;
                else if(mode == EDITOR_MODE_FLAG_DELETE)
                    mode = EDITOR_MODE_FLAG;
                break;
            case SDLK_LALT: // user probably released EDITOR_MODE_HEIGHT_PLANE
                if(mode == EDITOR_MODE_HEIGHT_PLANE)
                    mode = EDITOR_MODE_HEIGHT_RAISE;
                break;
            case SDLK_LCTRL: // user probably released EDITOR_MODE_CUT
                if(mode == EDITOR_MODE_CUT)
                    mode = lastMode;
                break;
            case SDLK_b: // user probably released EDITOR_MODE_HEIGHT_MAKE_BIG_HOUSE
            case SDLK_h: // user probably released EDITOR_MODE_TEXTURE_MAKE_HARBOUR
                // Keep a tool that was selected while the key was pressed
                if(mode == EDITOR_MODE_HEIGHT_MAKE_BIG_HOUSE || mode == EDITOR_MODE_TEXTURE_MAKE_HARBOUR)
                    mode = lastMode;
                setBrushSize(lastBrushSize_);
                break;
            default: break;
        }
    }
}

void CMap::moveCursor(Position windowPos)
{
    lastMousePos_ = windowPos;
    setCursorPoint(map_.findNearestPoint(view_.toMapPos(windowPos)));
}

void CMap::setCursorPoint(Position point)
{
    cursorPoint_ = point;
    updateBrushPoints();
}

void CMap::setBrush(const Brush& brush)
{
    brush_ = brush;
    updateBrushPoints();
}

void CMap::setBrushSize(int size)
{
    brush_.size = size;
    updateBrushPoints();
}

void CMap::updateBrushPoints()
{
    brushPoints_ = getBrushPoints(brush_, map_, cursorPoint_);
}

void CMap::centerOn(Position point)
{
    view_.setCenter(map_.getPixelPos(point));
}

void CMap::draw()
{
    view_.setWindowSize(global::s2->GameResolution);

    if(isModifying())
        useTool();

    const DisplayRectangle shownArea = view_.getShownArea();
    const PointF start = view_.toWindowPos(shownArea.getOrigin());
    glPushMatrix();
    glTranslatef(start.x, start.y, 0.f);
    glScalef(view_.getZoom(), view_.getZoom(), 1.f);
    drawTerrain(map_, shownArea, RenderBorders);
    drawObjects(map_, shownArea, RenderBuildHelp);
    drawCursor(shownArea);
    glPopMatrix();
    drawMapFrame(view_.getWindowSize());
    drawStatusText();
}

void CMap::drawCursor(const DisplayRectangle& shownArea) const
{
    int symbol_index, symbol_index2 = -1;
    switch(mode)
    {
        case EDITOR_MODE_CUT: symbol_index = CURSOR_SYMBOL_SCISSORS; break;
        case EDITOR_MODE_TREE: symbol_index = CURSOR_SYMBOL_TREE; break;
        case EDITOR_MODE_HEIGHT_RAISE: symbol_index = CURSOR_SYMBOL_ARROW_UP; break;
        case EDITOR_MODE_HEIGHT_REDUCE: symbol_index = CURSOR_SYMBOL_ARROW_DOWN; break;
        case EDITOR_MODE_HEIGHT_PLANE:
            symbol_index = CURSOR_SYMBOL_ARROW_UP;
            symbol_index2 = CURSOR_SYMBOL_ARROW_DOWN;
            break;
        case EDITOR_MODE_HEIGHT_MAKE_BIG_HOUSE: symbol_index = MAPPIC_ARROWCROSS_RED_HOUSE_BIG; break;
        case EDITOR_MODE_TEXTURE: symbol_index = CURSOR_SYMBOL_TEXTURE; break;
        case EDITOR_MODE_TEXTURE_MAKE_HARBOUR: symbol_index = MAPPIC_ARROWCROSS_RED_HOUSE_HARBOUR; break;
        case EDITOR_MODE_LANDSCAPE: symbol_index = CURSOR_SYMBOL_LANDSCAPE; break;
        case EDITOR_MODE_FLAG:
        case EDITOR_MODE_FLAG_DELETE: symbol_index = CURSOR_SYMBOL_FLAG; break;
        case EDITOR_MODE_RESOURCE_REDUCE: symbol_index = CURSOR_SYMBOL_PICKAXE_MINUS; break;
        case EDITOR_MODE_RESOURCE_RAISE: symbol_index = CURSOR_SYMBOL_PICKAXE_PLUS; break;
        case EDITOR_MODE_ANIMAL: symbol_index = CURSOR_SYMBOL_ANIMAL; break;
        default: symbol_index = CURSOR_SYMBOL_ARROW_UP; break;
    }
    const Position mousePos = view_.toMapPos(lastMousePos_);
    // Positioned at draw time so that the symbols move with points being raised or lowered
    for(const BrushPoint& point : brushPoints_)
    {
        const Position pos = map_.nearestCopy(map_.getPixelPos(point.pos), mousePos) - shownArea.getOrigin();
        getTexture(symbol_index).draw(pos - Position::all(10));
        if(symbol_index2 >= 0)
            getTexture(symbol_index2).draw(pos - Position(0, 7));
    }
}

void CMap::drawStatusText() const
{
    CFont::draw(helpers::format("%d    %d", cursorPoint_.x, cursorPoint_.y), Position(20, 20));
    CFont::draw(helpers::format("min. height: %#04x/0x3C  max. height: %#04x/0x3C  NormalNull: 0x0A",
                                unsigned(MinReduceHeight), unsigned(MaxRaiseHeight)),
                Position(100, 20));
    const char* lockText = nullptr;
    if(HorizontalMovementLocked && VerticalMovementLocked)
        lockText = "Movement locked (F9 or F10 to unlock)";
    else if(HorizontalMovementLocked)
        lockText = "Horizontal movement locked (F9 to unlock)";
    else if(VerticalMovementLocked)
        lockText = "Vertical movement locked (F10 to unlock)";
    if(lockText)
        CFont::draw(lockText, Position(20, 40), FontSize::Large, FontColor::Orange);
}

void CMap::startModifying()
{
    history_.startChange(map_);
    wasToolUsed_ = false;
}

void CMap::stopModifying()
{
    if(!isModifying())
        return;
    // A short click can end before the map is drawn
    if(!wasToolUsed_)
        useTool();
    history_.finishChange(map_);
}

void CMap::useTool()
{
    wasToolUsed_ = true;
    switch(mode)
    {
        case EDITOR_MODE_HEIGHT_MAKE_BIG_HOUSE: makeSpaceForCastle(map_, cursorPoint_); break;
        case EDITOR_MODE_TEXTURE_MAKE_HARBOUR:
            makeSpaceForCastle(map_, cursorPoint_);
            addHarbor(map_, cursorPoint_);
            break;
        case EDITOR_MODE_FLAG: placeHeadquarters(map_, cursorPoint_, modeContent); break;
        case EDITOR_MODE_FLAG_DELETE: removeHeadquarters(map_, cursorPoint_); break;
        case EDITOR_MODE_HEIGHT_PLANE: levelHeights(); break;
        default:
            for(const BrushPoint& point : brushPoints_)
                useTool(point);
    }
}

void CMap::levelHeights()
{
    if(brushPoints_.empty())
        return;
    int sum = 0;
    for(const BrushPoint& point : brushPoints_)
        sum += map_.getVertex(point.pos).h;
    const int average = sum / static_cast<int>(brushPoints_.size());
    for(const BrushPoint& point : brushPoints_)
    {
        // Only one step at a time, so that the user sees how the terrain is leveled
        if(map_.getVertex(point.pos).h < average)
            raiseHeight(map_, point.pos, MaxRaiseHeight);
        if(map_.getVertex(point.pos).h > average)
            lowerHeight(map_, point.pos, MinReduceHeight);
    }
}

namespace {
/// Return the terrain number that is written to the map
Uint8 selectTerrain(int content)
{
    switch(content)
    {
        case TRIANGLE_TEXTURE_MEADOW_MIXED: return TRIANGLE_TEXTURE_MEADOW1 + rand() % 3;
        case TRIANGLE_TEXTURE_MEADOW_MIXED_HARBOUR: return TRIANGLE_TEXTURE_MEADOW1_HARBOUR + rand() % 3;
        default: return content;
    }
}

struct ObjectValues
{
    int type, info;
};

ObjectValues selectTree(int type, int info)
{
    if(type == 0xFF)
    {
        if(info == 0xC4) // mixed wood
            type = std::array{0x30, 0x70, 0xB0}[rand() % 3];
        else if(rand() % 2 == 0) // mixed palms
            type = 0x30;
        else
        {
            type = 0xF0;
            info = 0xC4;
        }
    }
    // The lowest bits are the picture the tree starts with, so that not all trees move in the same way
    return {type + rand() % 8, info};
}

/// Return one of the similar objects that belong to the selected one
ObjectValues selectLandscapeObject(int type, int info)
{
    switch(type)
    {
        case 0x00: return {std::array{0x00, 0x01, 0x22}[rand() % 3], info};
        case 0x01: // granite
            type += rand() % 6;
            return {type, 0xCC + rand() % 2};
        case 0x02:
        case 0x25: return {type + rand() % 3, info};
        case 0x05:
        case 0x07:
        case 0x0C: return {type + rand() % 2, info};
        case 0x0E: return {std::array{0x0E, 0x0F, 0x13, 0x14}[rand() % 4], info};
        case 0x10: return {std::array{0x10, 0x11, 0x12, 0x0A}[rand() % 4], info};
        case 0x18: return {type + rand() % 7, info};
        default: return {type, info};
    }
}
} // namespace

void CMap::useTool(const BrushPoint& point)
{
    switch(mode)
    {
        case EDITOR_MODE_HEIGHT_RAISE: raiseHeight(map_, point.pos, MaxRaiseHeight); break;
        case EDITOR_MODE_HEIGHT_REDUCE: lowerHeight(map_, point.pos, MinReduceHeight); break;
        case EDITOR_MODE_CUT:
            removeObject(map_, point.pos);
            map_.getVertex(point.pos).animal = 0x00;
            break;
        case EDITOR_MODE_TEXTURE:
            setTerrain(map_, point.pos, selectTerrain(modeContent), point.fillBelow, point.fillRight);
            break;
        case EDITOR_MODE_TREE:
        case EDITOR_MODE_LANDSCAPE:
        {
            if(!canAddObject(map_, point.pos))
                break;
            const auto [type, info] = (mode == EDITOR_MODE_TREE) ? selectTree(modeContent, modeContent2) :
                                                                   selectLandscapeObject(modeContent, modeContent2);
            addObject(map_, point.pos, type, info);
            break;
        }
        case EDITOR_MODE_RESOURCE_RAISE: addOre(map_, point.pos, modeContent); break;
        case EDITOR_MODE_RESOURCE_REDUCE: removeOre(map_, point.pos); break;
        case EDITOR_MODE_ANIMAL: addAnimal(map_, point.pos, modeContent); break;
        default: break;
    }
}
