// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "SdlWindow.h"
#include "Settings.h"
#include "ViewScale.h"
#include "defines.h"
#include <SDL.h>
#include <vector>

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
    /// Use the new settings, except for the size of the window and whether it is maximized
    void changeSettings(const VideoSettings& settings);
    /// Return the resolutions of the display that are large enough for the menus
    std::vector<Extent> getFullscreenResolutions() const;
    /// Return whether the size of the view or the mode changed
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
    /// Move the cursor to its current position, or the closest one in the window, to trigger a mouse event.
    /// Required once per frame in the relative mouse mode
    void repeatCursorPos() const;

    bool isMinimized() const;
    /// Show what was drawn
    void swapBuffers() const;

private:
    void setIcon();
    /// Switch to the mode in the settings
    void applyMode();
    /// Adopt the size and the mode from SDL, as the system can change both
    void update();

    SdlWindow window_;
    SDL_GLContext glContext_ = nullptr;
    VideoSettings settings_;
    Extent viewSize_;
    ViewScale viewScale_;
};
