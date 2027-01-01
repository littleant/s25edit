// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "Brush.h"
#include "MapData.h"
#include "MapHistory.h"
#include "MapView.h"
#include "Tool.h"
#include <boost/filesystem/path.hpp>
#include <Point.h>
#include <SDL.h>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

class CGame;
class S2MapDrawing;

/// The opened map and everything that is needed to show and change it
class CMap
{
public:
    /// @param filepath Empty for a new map
    CMap(CGame& game, MapData newMap, boost::filesystem::path filepath);
    ~CMap();
    CMap(const CMap&) = delete;
    CMap& operator=(const CMap&) = delete;

    MapData& getMap() { return map_; }
    MapView& getView() { return view_; }
    /// Players that had more than one headquarters when the map was opened. Only the last one is kept
    const std::vector<unsigned>& getPlayersWithRemovedHQs() const { return playersWithRemovedHQs_; }
    const boost::filesystem::path& getFilepath() const { return filepath_; }
    void setFilepath(boost::filesystem::path filepath) { filepath_ = std::move(filepath); }
    // Name and author are UTF-8 here, but Windows-1252 in the header of the map
    std::string getMapname() const;
    void setMapname(const std::string& name);
    std::string getAuthor() const;
    void setAuthor(const std::string& author);

    /// Whether the map differs from the saved one
    bool hasUnsavedChanges() const;
    void setSaved();
    bool wasChangedSinceAutosave() const { return wasChangedSinceAutosave_; }
    void setAutosaved() { wasChangedSinceAutosave_ = false; }

    const Tool& getTool() const { return tool_; }
    void setTool(Tool tool);
    /// Return the tool that a click uses. While some keys are pressed, it is not the selected one
    const Tool& getActiveTool() const;
    const Brush& getBrush() const { return brush_; }
    void setBrush(const Brush& brush);
    /// Select the point that is changed by the tool. If it is another one while the map is being modified, also use the
    /// tool there
    void setCursorPoint(Position point);
    Position getCursorPoint() const { return cursorPoint_; }
    /// Use the tool and keep using it for each point that the cursor reaches until stopModifying is called. All these
    /// changes are undone together
    void startModifying();
    void stopModifying();
    bool isModifying() const { return history_.isChanging(); }
    /// Use the tool again if the mouse button has been held for long enough
    /// @param currentTime Time in ms as in SDL_GetTicks
    void repeatTool(Uint32 currentTime);

    void undo() { undoOrRedo(&MapHistory::undo); }
    void redo() { undoOrRedo(&MapHistory::redo); }
    /// Change the landscape, but keep the terrain numbers and everything else on the map
    void setLandscape(MapType type);
    /// Turn the map by 180 degrees
    void turn();
    void mirrorUpperHalfToLower();
    void mirrorLeftHalfToRight();

    bool isScrolling() const { return startScrollPos_.has_value(); }
    /// While scrolling (unless dragging the map), the cursor stays at the start position. Only the movements in the
    /// mouse events are valid then, not their positions.
    bool isCursorFrozen() const { return isScrolling() && !dragScrolling_; }
    void stopScrolling();
    /// Show the point in the middle of the window
    void centerOn(Position point);
    void toggleBuildHelp() { showsBuildHelp_ = !showsBuildHelp_; }

    /// Stop scrolling or changing the map if its mouse button is no longer pressed. Called for every mouse motion, even
    /// over windows
    /// @param buttonState Pressed buttons as in SDL_MouseMotionEvent
    void stopActionsOfReleasedButtons(Uint32 buttonState);
    void onMouseMotion(const SDL_MouseMotionEvent& motion);
    void onMouseButton(const SDL_MouseButtonEvent& button);
    void onKey(const SDL_KeyboardEvent& key);
    /// Draw the map with its frame
    void draw();

private:
    /// Apply a change that can be undone
    template<class T_Change>
    void changeMap(const T_Change& change);
    void undoOrRedo(bool (MapHistory::*action)(MapData&));
    void onLandscapeChanged();
    void loadLandscapePictures();
    /// Draw the map like S2 from now on
    void startS2Mode();
    void startScrolling(Position pos);
    /// Move the view while the cursor stays in place
    void scrollBy(Position offset);
    /// Select the point next to this position in the window
    void updateCursorPoint(Position windowPos);
    void setBrushSize(int size);
    void updateBrushPoints();
    void useTool();
    void restartRepeatDelay();
    void onKeyDown(const SDL_KeyboardEvent& key);
    /// Remember whether a key is pressed that changes the tool
    void setHeldKey(SDL_Keycode key, bool isPressed);
    void changeLimit(SDL_Keycode key);
    void drawCursor(const Rect& shownArea) const;
    void drawStatusText() const;

    CGame& game_;
    boost::filesystem::path filepath_;
    MapData map_;
    std::vector<unsigned> playersWithRemovedHQs_;
    MapHistory history_;
    /// The map when it was opened or saved for the last time
    MapData savedMap_;
    bool wasChangedSinceAutosave_ = false;
    MapView view_;

    Tool tool_;
    ToolOptions toolOptions_;
    /// Pressed keys that replace the selected tool
    struct
    {
        bool cut = false;
        bool castle = false;
        bool harbor = false;
    } heldTools_;
    Brush brush_;
    /// Last mouse position in the window
    Position lastMousePos_ = Position(0, 0);
    /// Point of the map next to the mouse
    Position cursorPoint_ = Position(10, 10);
    /// Points that are changed by the active tool
    std::vector<BrushPoint> brushPoints_;
    /// Time in ms from which a held tool is used again
    Uint32 nextRepeatTime_ = 0;
    /// Indices of the points whose height or resource was changed since the last repeat. A large brush covers a point
    /// for many mouse positions. If each of them changed the point, moving the mouse would change the map much faster
    /// than holding it still.
    std::set<unsigned> changedPoints_;

    bool showsBuildHelp_ = false;
    bool showsBorders_ = true;
    // Directions in which the map can't be scrolled
    bool isHorizontalLocked_ = false;
    bool isVerticalLocked_ = false;
    /// Only exists in the S2 mode
    std::unique_ptr<S2MapDrawing> s2Drawing_;
    std::optional<Position> startScrollPos_;
    /// Drag the map with the cursor instead of keeping the cursor at startScrollPos_
    bool dragScrolling_ = false;
};
