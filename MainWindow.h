// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "SdlWindow.h"
#include "Settings.h"
#include "ViewScale.h"
#include "defines.h"
#include <SDL.h>
#include <optional>

/// The window of the program and the conversion between its size and the view in which everything is drawn.
///
/// SDL uses pixels for sizes and positions on most systems, but on macOS and Wayland a larger unit if the scaling of
/// the display is more than 100%. These are called window units here.
class MainWindow
{
public:
    /// @param settings As stored in the file
    explicit MainWindow(const VideoSettings& settings);
    ~MainWindow();
    MainWindow(const MainWindow&) = delete;
    MainWindow& operator=(const MainWindow&) = delete;

    /// Open the window and make OpenGL usable
    bool open();
    /// The window size is in window units
    const VideoSettings& getSettings() const { return settings_; }
    VideoSettings getSettingsToStore() const;
    /// @param settings With the window size in window units
    void applySettings(const VideoSettings& settings);
    /// Return whether the size or the display changed
    bool onWindowEvent(const SDL_WindowEvent& event);

    /// Size of the area in which everything is drawn
    Extent getViewSize() const { return viewSize_; }
    /// Convert the positions of a mouse event from window units to the view
    void convertToView(SDL_MouseMotionEvent& motion);
    void convertToView(SDL_MouseButtonEvent& button) const;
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

    /// Scales that can be used with this window size or fullscreen resolution
    GuiScaleRange getGuiScaleRange(const VideoSettings& settings) const;
    /// Size of the display in window units
    Extent getDesktopSize() const;
    int getDisplayIndex() const;
    /// Pixels per window unit when the window isn't fullscreen
    float getPixelDensity() const;

private:
    void setIcon();
    /// Current size in window units
    Extent getSize() const;
    Extent getSizeInPixels() const;
    bool isFullscreen() const;
    /// Whether another display mode than the one of the desktop is used
    bool usesDisplayMode() const;
    bool showFullscreen();
    bool showAsWindow();
    /// Keep the size and center of the window the same for the user when it was moved to a display with another scaling
    void adaptToDisplayScale();
    /// Limit the size of the window to the area of the display that isn't covered e.g. by the task bar. Return the area
    /// that remains for the content of the window
    std::optional<SDL_Rect> limitToUsableArea(Extent& size, int displayIndex) const;
    /// Use the new size, which X11 and Wayland may apply to the window only later
    void updateView(Extent size);
    void updatePixelDensity();
    GuiScaleRange getGuiScaleRange(Extent size, float pixelDensity) const;

    SdlWindow window_;
    SDL_GLContext glContext_ = nullptr;
    VideoSettings settings_;
    /// Last size that was used for the view in window units
    Extent size_;
    Extent sizeInPixels_;
    Extent viewSize_;
    ViewScale viewScale_;
    float pixelDensity_ = 1;
    /// The density when no other display mode is used
    float desktopPixelDensity_ = 1;
    /// Scaling of the display set in Windows. The window has to be enlarged by it, as window units are pixels there.
    /// 1 on other systems
    float displayScale_ = 1;
};
