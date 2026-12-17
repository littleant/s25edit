// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "SdlWindow.h"
#include "Settings.h"
#include "ViewScale.h"
#include "defines.h"
#include <SDL.h>

/// The window of the program and the conversion between its size and the view in which everything is drawn.
///
/// SDL uses points for sizes and positions. A point is larger than a pixel if the scaling of the display is more than
/// 100%.
class MainWindow
{
public:
    explicit MainWindow(const VideoSettings& settings);
    ~MainWindow();
    MainWindow(const MainWindow&) = delete;
    MainWindow& operator=(const MainWindow&) = delete;

    /// Open the window and make OpenGL usable
    bool open();
    /// Settings that open the window like it is now
    const VideoSettings& getSettings() const { return settings_; }
    void setFullscreen(bool isFullscreen);
    void setGuiScale(unsigned percent);
    /// Return whether the size, the display or the mode may have changed
    bool onWindowEvent(const SDL_WindowEvent& event);

    /// Size of the area in which everything is drawn
    Extent getViewSize() const { return viewSize_; }
    /// Convert the positions of a mouse event from the window to the view
    void convertToView(SDL_MouseMotionEvent& motion);
    void convertToView(SDL_MouseButtonEvent& button) const;
    /// Position in the view
    Position getCursorPos() const;
    /// Move the cursor to the position in the view
    void moveCursor(Position pos) const;
    /// Keep the cursor in place from now on and only get its movement
    void startRelativeMouseMode() const;
    /// Get a mouse event for the current position of the cursor, or the closest one in the window if it is outside.
    /// Required once per frame in the relative mouse mode
    void repeatCursorPos() const;

    bool isMinimized() const;
    /// Show what was drawn
    void swapBuffers() const;

private:
    void setIcon();
    /// Adopt the size and the mode from SDL, as the system can change both
    void update();

    SdlWindow window_;
    SDL_GLContext glContext_ = nullptr;
    VideoSettings settings_;
    Extent viewSize_;
    ViewScale viewScale_;
};
