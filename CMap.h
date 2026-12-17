// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "Brush.h"
#include "MapData.h"
#include "MapHistory.h"
#include "MapView.h"
#include "defines.h"
#include <boost/filesystem/path.hpp>
#include <Point.h>
#include <SDL.h>
#include <array>
#include <optional>
#include <string>
#include <vector>

class CMap
{
    friend class CDebug;

private:
    boost::filesystem::path filepath_;
    MapData map_;
    MapHistory history_;
    MapView view_;
    bool active;
    /// Last mouse position in the window
    Position lastMousePos_ = Position(0, 0);
    /// Point of the map next to the mouse
    Position cursorPoint_;
    Brush brush_;
    /// Size before a tool changed it
    int lastBrushSize_;
    /// Points that are changed by the current tool
    std::vector<BrushPoint> brushPoints_;
    /// Whether the tool was already used since the mouse button was pressed
    bool wasToolUsed_ = false;
    bool RenderBuildHelp;
    bool RenderBorders;
    // editor mode variables
    int mode;
    // necessary for release the EDITOR_MODE_CUT (set back to last used mode)
    int lastMode;
    // these variables are used by the callback functions to define what new data should go into the vertex
    int modeContent;
    int modeContent2;
    std::vector<unsigned> playersWithRemovedHQs_;
    // maximum value of height (user can modify this)
    Uint8 MaxRaiseHeight;
    Uint8 MinReduceHeight;
    // lock vertical or horizontal movement
    bool HorizontalMovementLocked;
    bool VerticalMovementLocked;
    std::optional<Position> startScrollPos;
    /// Drag the map with the cursor instead of keeping the cursor at startScrollPos
    bool dragScrolling_ = false;

    void startScrolling(Position pos);

public:
    CMap(MapData newMap, const boost::filesystem::path& filepath);
    ~CMap();
    /// Replace the map and reset the tools. The path is empty for a new map
    void openMap(MapData newMap, const boost::filesystem::path& filepath = {});

    bool isScrolling() const { return startScrollPos.has_value(); }
    /// While scrolling (unless dragging the map), the cursor stays at the start position. SDL moves the real cursor to
    /// the center of the window after each movement, so only the movements in the mouse events are used, not their
    /// positions.
    bool isCursorFrozen() const { return isScrolling() && !dragScrolling_; }
    void stopScrolling();
    /// Stop scrolling or modifying the map if the mouse button for it is no longer held
    void stopActionsOfReleasedButtons(Uint32 heldButtons);
    /// Select the point that is changed by the current tool
    void setCursorPoint(Position point);
    Position getCursorPoint() const { return cursorPoint_; }
    const Brush& getBrush() const { return brush_; }
    void setBrush(const Brush& brush);
    /// Start using the current tool. Everything that is changed until stopModifying is undone together
    void startModifying();
    void stopModifying();
    bool isModifying() const { return history_.isChanging(); }
    void useTool();
    void undo() { undoOrRedo(&MapHistory::undo); }
    void redo() { undoOrRedo(&MapHistory::redo); }
    /// Change the landscape, but keep the terrain numbers and everything else on the map
    void setLandscape(MapType type);
    /// Turn the map by 180 degrees
    void turn();
    void mirrorUpperHalfToLower();
    void mirrorLeftHalfToRight();
    void onMouseMotion(const SDL_MouseMotionEvent& motion);
    void onMouseButton(const SDL_MouseButtonEvent& button);
    void onKey(const SDL_KeyboardEvent& key);
    void setActive() { active = true; }
    void setInactive() { active = false; }
    bool isActive() const { return active; }
    /// Show the point in the middle of the window
    void centerOn(Position point);
    void setMode(int mode) { this->mode = mode; }
    int getMode() const { return mode; }
    void setModeContent(int modeContent) { this->modeContent = modeContent; }
    void setModeContent2(int modeContent2) { this->modeContent2 = modeContent2; }
    int getModeContent() const { return modeContent; }
    int getModeContent2() const { return modeContent2; }
    /// Return the mode and its contents, which define what a click on the map does
    std::array<int, 3> getTool() const
    {
        // Shift only changes the direction, the selected resource stays the same
        const int toolMode = (mode == EDITOR_MODE_RESOURCE_REDUCE) ? EDITOR_MODE_RESOURCE_RAISE : mode;
        // Only trees and landscape objects use the second value, for the other modes it can have any value
        const bool usesContent2 = (mode == EDITOR_MODE_TREE || mode == EDITOR_MODE_LANDSCAPE);
        return {toolMode, modeContent, usesContent2 ? modeContent2 : 0};
    }
    MapData& getMap() { return map_; }
    MapView& getView() { return view_; }
    /// Players that had more than one headquarters when the map was opened. Only the last one is kept
    const std::vector<unsigned>& getPlayersWithRemovedHQs() const { return playersWithRemovedHQs_; }
    const boost::filesystem::path& getFilepath() const { return filepath_; }
    void setFilepath(boost::filesystem::path filepath) { filepath_ = std::move(filepath); }
    // Name and author are UTF-8 here, but use the Windows character set in the map
    std::string getMapname() const;
    void setMapname(const std::string& name);
    std::string getAuthor() const;
    void setAuthor(const std::string& author);

    /// Draw the map with its frame and menu bars
    void draw();

private:
    /// Apply a change that can be undone
    template<class T_Change>
    void changeMap(const T_Change& change);
    void undoOrRedo(void (MapHistory::*action)(MapData&));
    void onLandscapeChanged();
    /// Load the pictures of the landscape of the map
    void loadMapPics();
    void moveCursor(Position windowPos);
    void setBrushSize(int size);
    void updateBrushPoints();
    void useTool(const BrushPoint& point);
    /// Move the heights of all points towards their average
    void levelHeights();
    /// Draw the symbols of the selected tool
    void drawCursor(const DisplayRectangle& shownArea) const;
    void drawStatusText() const;
    void onLeftMouseDown(const Point32& pos);
};
