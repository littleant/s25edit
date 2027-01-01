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
#include "S2MapDrawing.h"
#include "helpers/format.hpp"
#include "s25util/utf8.h"
#include <glad/glad.h>
#include <algorithm>
#include <string>
#include <utility>

CMap::CMap(CGame& game, MapData newMap, boost::filesystem::path filepath)
    : game_(game), filepath_(std::move(filepath)), map_(std::move(newMap)),
      playersWithRemovedHQs_(removeExtraHeadquarters(map_))
{
    view_.setWindowSize(game_.getScreenSize());
    view_.showMap(map_.getSizeInPixels());
    loadLandscapePictures();
    updateShading(map_);
    updateBrushPoints();
    setSaved();
}

CMap::~CMap()
{
    // Make sure the cursor is unstuck
    stopScrolling();
}

std::string CMap::getMapname() const
{
    return s25util::ansiToUTF8(map_.header.getName());
}

void CMap::setMapname(const std::string& name)
{
    map_.header.setName(toMapText(name));
}

std::string CMap::getAuthor() const
{
    return s25util::ansiToUTF8(map_.header.getAuthor());
}

void CMap::setAuthor(const std::string& author)
{
    map_.header.setAuthor(toMapText(author));
}

bool CMap::hasUnsavedChanges() const
{
    return map_.vertex != savedMap_.vertex || map_.type != savedMap_.type
           || map_.header.getName() != savedMap_.header.getName()
           || map_.header.getAuthor() != savedMap_.header.getAuthor();
}

void CMap::setSaved()
{
    savedMap_ = map_;
    setAutosaved();
}

template<class T_Change>
void CMap::changeMap(const T_Change& change)
{
    stopModifying();
    history_.startChange(map_);
    change(map_);
    if(history_.finishChange(map_))
        wasChangedSinceAutosave_ = true;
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
    if(type == map_.type)
        return;
    changeMap([type](MapData& map) { map.setLandscape(type); });
    onLandscapeChanged();
}

void CMap::undoOrRedo(bool (MapHistory::*action)(MapData&))
{
    // A change is only complete after the mouse button was released
    if(isModifying())
        return;
    const MapType oldType = map_.type;
    if(!(history_.*action)(map_))
        return;
    wasChangedSinceAutosave_ = true;
    if(map_.type != oldType)
        onLandscapeChanged();
}

void CMap::onLandscapeChanged()
{
    loadLandscapePictures();
    if(s2Drawing_)
        startS2Mode();
    game_.onLandscapeChanged();
}

void CMap::startS2Mode()
{
    s2Drawing_ = S2MapDrawing::load(map_.type);
    if(!s2Drawing_)
        game_.showMessage("Files missing!", FontColor::BrightRed, {"This mode needs the files of S2"});
}

void CMap::loadLandscapePictures()
{
    loadMapPictures("DATA/MAP0" + std::to_string(map_.type) + ".LST");
}

void CMap::startScrolling(Position pos)
{
    startScrollPos_ = pos;
    dragScrolling_ = game_.getSettings().dragScrolling;
    // The cursor stays in place while the mouse motion moves the map
    if(!dragScrolling_)
        game_.getWindow().startRelativeMouseMode();
}

void CMap::scrollBy(Position offset)
{
    view_.moveBy(offset);
    // The cursor stays in place, so it is over another point now
    updateCursorPoint(lastMousePos_);
}

void CMap::stopScrolling()
{
    if(startScrollPos_ && !dragScrolling_)
    {
        SDL_SetRelativeMouseMode(SDL_FALSE);
        // SDL may have moved the cursor while the map was scrolled. When another window has the focus, the cursor
        // belongs to it.
        if(SDL_GetKeyboardFocus())
            game_.moveMouseCursor(*startScrollPos_);
    }
    startScrollPos_ = std::nullopt;
}

void CMap::stopActionsOfReleasedButtons(Uint32 buttonState)
{
    // A button can be released outside of the window or while another window has the focus
    if(!(buttonState & SDL_BUTTON_RMASK))
        stopScrolling();
    if(!(buttonState & SDL_BUTTON_LMASK))
        stopModifying();
}

void CMap::onMouseMotion(const SDL_MouseMotionEvent& motion)
{
    if(startScrollPos_)
    {
        // The map moves by the mouse motion while the cursor stays at the start position.
        // When dragging, the map follows the cursor instead, so the part of the map under it stays there.
        Position offset(motion.xrel, motion.yrel);
        if(dragScrolling_)
            offset = -offset;
        if(isHorizontalLocked_)
            offset.x = 0;
        if(isVerticalLocked_)
            offset.y = 0;
        view_.moveBy(offset);
    }

    updateCursorPoint(isCursorFrozen() ? *startScrollPos_ : Position(motion.x, motion.y));
}

void CMap::onMouseButton(const SDL_MouseButtonEvent& button)
{
    if(button.button == SDL_BUTTON_LEFT)
    {
        if(button.state == SDL_PRESSED)
            startModifying();
        else
            stopModifying();
    } else if(button.button == SDL_BUTTON_RIGHT)
    {
        if(button.state == SDL_PRESSED)
            startScrolling(Position(button.x, button.y));
        else
            stopScrolling();
    }
}

void CMap::onKey(const SDL_KeyboardEvent& key)
{
    setHeldKey(key.keysym.sym, key.type == SDL_KEYDOWN);
    if(key.type == SDL_KEYDOWN)
        onKeyDown(key);
}

void CMap::setHeldKey(SDL_Keycode key, bool isPressed)
{
    switch(key)
    {
        case SDLK_LSHIFT: toolOptions_.isReversed = isPressed; break;
        case SDLK_LALT: toolOptions_.isLeveling = isPressed; break;
        case SDLK_LCTRL: heldTools_.cut = isPressed; break;
        case SDLK_b: heldTools_.castle = isPressed; break;
        case SDLK_h: heldTools_.harbor = isPressed; break;
        default: return;
    }
    updateBrushPoints();
}

void CMap::onKeyDown(const SDL_KeyboardEvent& key)
{
    const SDL_Keycode code = key.keysym.sym;
    // Holding a key that changes the whole map would store a copy of the map for each repetition
    if(!key.repeat)
    {
        switch(code)
        {
            case SDLK_r: turn(); return;
            case SDLK_x: mirrorUpperHalfToLower(); return;
            case SDLK_y: mirrorLeftHalfToRight(); return;
            case SDLK_g: setLandscape(MAP_GREENLAND); return;
            case SDLK_o: setLandscape(MAP_WASTELAND); return;
            case SDLK_w: setLandscape(MAP_WINTERLAND); return;
            case SDLK_p:
                if(s2Drawing_)
                    s2Drawing_.reset();
                else
                    startS2Mode();
                return;
            default: break;
        }
    }
    switch(code)
    {
        case SDLK_INSERT:
        case SDLK_HOME:
        case SDLK_PAGEUP:
        case SDLK_DELETE:
        case SDLK_END:
        case SDLK_PAGEDOWN: changeLimit(code); break;
        case SDLK_q:
            if(key.keysym.mod & KMOD_SHIFT)
                redo();
            else
                undo();
            break;
        case SDLK_PLUS:
        case SDLK_EQUALS: // Has the plus sign on US keyboards
        case SDLK_KP_PLUS: setBrushSize(brush_.size + 1); break;
        case SDLK_MINUS:
        case SDLK_KP_MINUS: setBrushSize(brush_.size - 1); break;
        case SDLK_SPACE: toggleBuildHelp(); break;
        case SDLK_F9: isHorizontalLocked_ = !isHorizontalLocked_; break;
        case SDLK_F10: isVerticalLocked_ = !isVerticalLocked_; break;
        case SDLK_F11: showsBorders_ = !showsBorders_; break;
        case SDLK_UP: scrollBy(Position(0, -100)); break;
        case SDLK_DOWN: scrollBy(Position(0, 100)); break;
        case SDLK_LEFT: scrollBy(Position(-100, 0)); break;
        case SDLK_RIGHT: scrollBy(Position(100, 0)); break;
        default:
            if(code >= SDLK_1 && code <= SDLK_9)
                setBrushSize(code - SDLK_1);
            else if(code >= SDLK_KP_1 && code <= SDLK_KP_9)
                setBrushSize(code - SDLK_KP_1);
            break;
    }
}

void CMap::changeLimit(SDL_Keycode key)
{
    ValueRange* range = getRange(toolOptions_, getActiveTool());
    if(!range)
        return;
    ToolOptions defaultOptions;
    const ValueRange allowed = *getRange(defaultOptions, getActiveTool());
    switch(key)
    {
        case SDLK_INSERT: range->max = std::max<int>(range->max - 1, range->min); break;
        case SDLK_HOME: range->max = allowed.max; break;
        case SDLK_PAGEUP: range->max = std::min<int>(range->max + 1, allowed.max); break;
        case SDLK_DELETE: range->min = std::max<int>(range->min - 1, allowed.min); break;
        case SDLK_END: range->min = allowed.min; break;
        case SDLK_PAGEDOWN: range->min = std::min<int>(range->min + 1, range->max); break;
        default: break;
    }
}

void CMap::setTool(Tool tool)
{
    tool_ = std::move(tool);
    updateBrushPoints();
}

const Tool& CMap::getActiveTool() const
{
    static const Tool cut{ToolKind::Cut};
    static const Tool castle{ToolKind::Castle, {}, true};
    static const Tool harbor{ToolKind::Harbor, {}, true};
    if(heldTools_.cut)
        return cut;
    if(heldTools_.castle)
        return castle;
    if(heldTools_.harbor)
        return harbor;
    return tool_;
}

void CMap::updateCursorPoint(Position windowPos)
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
    brush_.size = std::clamp(size, 0, MAX_CHANGE_SECTION);
    updateBrushPoints();
}

void CMap::updateBrushPoints()
{
    Brush singlePoint;
    singlePoint.size = 0;
    brushPoints_ = getBrushPoints(getActiveTool().usesSinglePoint ? singlePoint : brush_, map_, cursorPoint_);
}

void CMap::centerOn(Position point)
{
    view_.setCenter(map_.getPixelPos(point));
}

void CMap::draw()
{
    view_.setWindowSize(game_.getScreenSize());

    if(isModifying())
        useTool();

    if(s2Drawing_)
        s2Drawing_->draw(map_, view_, showsBorders_, showsBuildHelp_);

    const Rect shownArea = view_.getShownArea();
    const PointF start = view_.toWindowPos(shownArea.getOrigin());
    glPushMatrix();
    glTranslatef(start.x, start.y, 0.f);
    glScalef(view_.getZoom(), view_.getZoom(), 1.f);
    if(!s2Drawing_)
    {
        drawTerrain(map_, shownArea, showsBorders_);
        drawObjects(map_, shownArea, showsBuildHelp_);
    }
    drawCursor(shownArea);
    glPopMatrix();
    drawMapFrame(view_.getWindowSize());
    drawStatusText();
}

void CMap::drawCursor(const Rect& shownArea) const
{
    const std::vector<CursorPicture> pictures = getCursorPictures(getActiveTool(), toolOptions_);
    const Position mousePos = view_.toMapPos(lastMousePos_);
    // The symbols grow with the map when zooming in, but keep their normal size when zooming out, so they stay visible
    const float scale = std::max(1.f, 1.f / view_.getZoom());
    // Positioned at draw time so that the symbols move with points being raised or lowered
    for(const BrushPoint& point : brushPoints_)
    {
        const Position pos = map_.nearestCopy(map_.getPixelPos(point.pos), mousePos) - shownArea.getOrigin();
        glPushMatrix();
        glTranslatef(pos.x, pos.y, 0.f);
        glScalef(scale, scale, 1.f);
        for(const CursorPicture& picture : pictures)
            getTexture(picture.picture).draw(picture.offset);
        glPopMatrix();
    }
}

void CMap::drawStatusText() const
{
    CFont::draw(helpers::format("%d    %d", cursorPoint_.x, cursorPoint_.y), Position(20, 20));
    CFont::draw(getLimitsText(toolOptions_, getActiveTool()), Position(100, 20));
    const char* lockText = nullptr;
    if(isHorizontalLocked_ && isVerticalLocked_)
        lockText = "Movement locked (F9 or F10 to unlock)";
    else if(isHorizontalLocked_)
        lockText = "Horizontal movement locked (F9 to unlock)";
    else if(isVerticalLocked_)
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
    if(history_.finishChange(map_))
        wasChangedSinceAutosave_ = true;
}

void CMap::useTool()
{
    wasToolUsed_ = true;
    ::useTool(map_, getActiveTool(), toolOptions_, brushPoints_);
}
