// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CControlContainer.h"
#include <optional>
#include <string>

class CGame;

/// Each window can only be open once
enum class WindowId
{
    Help,
    EditorMenu,
    Load,
    Save,
    Confirm,
    Message,
    CreateWorld,
    Cursor,
    Terrain,
    Trees,
    Resources,
    Landscape,
    SpecialObjects,
    Animals,
    Players,
    Overview
};

class CWindow : public CControlContainer
{
public:
    /// @param pos Upper left corner. Without it, the window is shown in the middle of the screen
    /// @param flags Combination of WINDOW_MOVE etc.
    /// @param background Picture that fills the window, WINDOW_NOTHING if it draws everything itself
    CWindow(CGame& game, WindowId id, std::optional<Position> pos, Extent size, std::string title, unsigned flags,
            int background = WINDOW_BACKGROUND);

    WindowId getId() const { return id_; }
    Rect getRect() const { return Rect(pos_, size_); }
    /// Move the window, but keep it on the screen
    void setPos(Position pos);
    bool wasMovedByUser() const { return wasMovedByUser_; }
    /// The active window is the one that the user clicked last, unless the map was clicked afterwards
    void setActive(bool isActive);
    bool isActive() const { return isActive_; }

    /// The window is removed later, because it may be closed by a click on one of its own buttons
    void close();
    bool isClosed() const { return isClosed_; }

    void onMouseMotion(SDL_MouseMotionEvent motion) final;
    void onMouseButton(SDL_MouseButtonEvent button) final;
    void onMouseWheel(const SDL_MouseWheelEvent& wheel, Position mousePos) final;
    /// Called when the mouse is no longer over the window
    void onMouseLeave();
    void draw();

    /// Called after a click anywhere in the window and if the user tried to open it again
    virtual void onActivate() {}
    /// Called when the map got another landscape, also while the window is minimized
    virtual void onLandscapeChanged() {}

protected:
    CGame& getGame() const { return game_; }
    /// Return the size of the frame of all windows
    static BorderSizes getFrameSizes();
    void setSize(Extent size);
    /// Area of the screen inside the frame
    Rect getContentArea() const { return Rect(pos_ + getBorderOffset(), size_ - getBorderSize()); }
    /// Add a text that stays centered between the left and right border, even if it changes
    CFont& addCenteredText(std::string text, int y, FontSize fontsize, FontColor color = FontColor::Yellow);
    /// Draw the buttons, texts etc.
    virtual void drawContent();
    virtual void onClose() {}
    virtual void onResize() {}
    /// Called when the left button is pressed inside the content area and for each movement until it is released
    /// @param pos Position relative to the content area, which the mouse can leave meanwhile
    virtual void onDrag(Position /*pos*/) {}

private:
    enum class FrameButton
    {
        Close,
        Minimize,
        Resize
    };

    bool hasFrameButton(FrameButton button) const;
    Rect getFrameButtonRect(FrameButton button) const;
    std::optional<FrameButton> getFrameButtonAt(Position mousePos) const;
    /// The part of the frame that moves the window
    Rect getTitleRect() const;
    void resize(Extent size);
    void toggleMinimized();
    /// Stop moving, resizing, dragging the content and pressing a frame button
    void forgetPress();
    void drawFrame() const;

    CGame& game_;
    WindowId id_;
    Position pos_;
    Extent size_;
    Extent minSize_;
    std::string title_;
    unsigned flags_;
    bool isActive_ = true;
    bool isClosed_ = false;
    bool wasMovedByUser_ = false;
    /// Height before the window was minimized
    std::optional<unsigned> restoredHeight_;
    std::optional<FrameButton> hoveredButton_, pressedButton_;
    /// Whether the left button was pressed inside the frame
    bool isDraggingContent_ = false;
    /// Distance of the mouse from the upper left corner of the window while moving it
    std::optional<Position> moveOffset_;
    /// Distance of the mouse from the lower right corner of the window while resizing it
    std::optional<Position> resizeOffset_;
};
