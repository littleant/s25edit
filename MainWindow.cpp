// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MainWindow.h"
#include "helpers/mathFuncs.h"
#include <glad/glad.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#ifdef _WIN32
#    include "s25editResource.h"
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    include <windows.h>
#    include <SDL_syswm.h>
#endif

namespace {
float getDisplayScale([[maybe_unused]] int displayIndex)
{
#ifdef _WIN32
    float dpi = 0;
    if(SDL_GetDisplayDPI(displayIndex, nullptr, &dpi, nullptr) == 0 && dpi > 0)
        return dpi / 96.f;
#endif
    return 1.f;
}

Extent scaleSize(Extent size, float factor)
{
    return {helpers::iround<unsigned>(size.x * factor), helpers::iround<unsigned>(size.y * factor)};
}
} // namespace

MainWindow::MainWindow(const VideoSettings& settings)
    : settings_(settings), size_(settings.windowSize), sizeInPixels_(settings.windowSize),
      viewSize_(settings.windowSize)
{}

MainWindow::~MainWindow()
{
    if(glContext_)
        SDL_GL_DeleteContext(glContext_);
}

bool MainWindow::open()
{
    // The window opens on the primary display. This is also used for fullscreen, which is entered afterwards
    displayScale_ = getDisplayScale(0);
    settings_.windowSize = scaleSize(settings_.windowSize, displayScale_);
    limitToUsableArea(settings_.windowSize, 0);
    if(settings_.fullscreenResolution == Extent(0, 0))
        settings_.fullscreenResolution = getDesktopSize();

    window_.reset(SDL_CreateWindow(
      "Return to the Roots Map editor [BETA]", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, settings_.windowSize.x,
      settings_.windowSize.y, SDL_WINDOW_HIDDEN | SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI));
    if(!window_)
        return false;

    glContext_ = SDL_GL_CreateContext(window_.get());
    if(!glContext_ || !gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress))
        return false;

    // Draw at most as often as the screen can show it
    SDL_GL_SetSwapInterval(1);

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);
    glClearColor(0, 0, 0, 1);

    SDL_ShowWindow(window_.get());
    // Before fullscreen might use another display mode
    updatePixelDensity();
    applySettings(settings_);
    setIcon();
    return true;
}

void MainWindow::setIcon()
{
#ifdef _WIN32
    LPARAM icon = (LPARAM)LoadIcon(GetModuleHandle(nullptr), MAKEINTRESOURCE(IDI_SYMBOL));
    SendMessage(GetConsoleWindow(), WM_SETICON, ICON_BIG, icon);
    SendMessage(GetConsoleWindow(), WM_SETICON, ICON_SMALL, icon);

    SDL_SysWMinfo info;
    SDL_VERSION(&info.version);
    if(SDL_GetWindowWMInfo(window_.get(), &info) != 1)
        return;
    SendMessage(info.info.win.window, WM_SETICON, ICON_BIG, icon);
    SendMessage(info.info.win.window, WM_SETICON, ICON_SMALL, icon);
#endif
}

VideoSettings MainWindow::getSettingsToStore() const
{
    VideoSettings result = settings_;
    result.windowSize = scaleSize(result.windowSize, 1 / displayScale_);
    return result;
}

void MainWindow::applySettings(const VideoSettings& settings)
{
    settings_ = settings;
    if(settings_.isFullscreen ? showFullscreen() : showAsWindow())
        updateView(settings_.isFullscreen ? getSize() : settings_.windowSize);
    else
    {
        std::cerr << "Could not change the window: " << SDL_GetError() << "\n";
        settings_.isFullscreen = isFullscreen();
        updateView(getSize());
    }
}

bool MainWindow::showFullscreen()
{
    // The resolution of the desktop doesn't need another display mode, so switching is faster and the display scaling
    // remains
    const bool isDesktopResolution = settings_.fullscreenResolution == getDesktopSize();
    const bool wasDisplayModeUsed = usesDisplayMode();
    // Don't touch the display mode if the resolution remains, e.g. when only the GUI scale was changed
    if(!isDesktopResolution && !(wasDisplayModeUsed && settings_.fullscreenResolution == getSize()))
    {
        // SDL uses the closest mode of the display
        SDL_DisplayMode mode{};
        mode.w = static_cast<int>(settings_.fullscreenResolution.x);
        mode.h = static_cast<int>(settings_.fullscreenResolution.y);
        if(SDL_SetWindowDisplayMode(window_.get(), &mode) != 0)
            return false;
        // SDL doesn't resize a window that is already fullscreen
        if(wasDisplayModeUsed)
            SDL_SetWindowSize(window_.get(), mode.w, mode.h);
    }
    // With Wayland, SDL keeps the size of the display mode when switching directly to the resolution of the desktop
    if(isDesktopResolution && wasDisplayModeUsed)
        SDL_SetWindowFullscreen(window_.get(), 0);
    return SDL_SetWindowFullscreen(window_.get(),
                                   isDesktopResolution ? SDL_WINDOW_FULLSCREEN_DESKTOP : SDL_WINDOW_FULLSCREEN)
           == 0;
}

bool MainWindow::showAsWindow()
{
    const bool wasFullscreen = isFullscreen();
    // Don't touch the window if it remains the same, e.g. when only the GUI scale was changed: Windows would resize and
    // move a maximized window, but keep it maximized, which shows a part of the frame that is normally off-screen
    if(!wasFullscreen && settings_.windowSize == size_ && settings_.windowSize == getSize())
        return true;

    // Stay on this display
    const int displayIndex = getDisplayIndex();
    if(SDL_SetWindowFullscreen(window_.get(), 0) != 0)
        return false;

    // Windows may use another scaling for the display mode that was used in fullscreen. Then the window size was
    // adapted to it
    const float displayScale = getDisplayScale(displayIndex);
    if(wasFullscreen && displayScale != displayScale_)
    {
        settings_.windowSize = scaleSize(settings_.windowSize, displayScale / displayScale_);
        displayScale_ = displayScale;
    }

    // Windows maximizes the window again when leaving fullscreen
    const bool isMaximized = (SDL_GetWindowFlags(window_.get()) & SDL_WINDOW_MAXIMIZED) != 0;
    if(isMaximized)
    {
        if(settings_.windowSize == getSize())
            return true;
        // A maximized window can't be resized
        SDL_RestoreWindow(window_.get());
    }
    const std::optional<SDL_Rect> area = limitToUsableArea(settings_.windowSize, displayIndex);
    const Extent size = settings_.windowSize;
    SDL_SetWindowSize(window_.get(), size.x, size.y);
    if(area)
    {
        SDL_SetWindowPosition(window_.get(), area->x + (area->w - static_cast<int>(size.x)) / 2,
                              area->y + (area->h - static_cast<int>(size.y)) / 2);
    } else
    {
        SDL_SetWindowPosition(window_.get(), SDL_WINDOWPOS_CENTERED_DISPLAY(displayIndex),
                              SDL_WINDOWPOS_CENTERED_DISPLAY(displayIndex));
    }
    return true;
}

bool MainWindow::onWindowEvent(const SDL_WindowEvent& event)
{
    if(event.event == SDL_WINDOWEVENT_RESIZED)
    {
        const Extent newSize(event.data1, event.data2);
        // macOS reports a change of the display scaling with the same size, but with another number of pixels
        if(newSize == size_ && getSizeInPixels() == sizeInPixels_)
            return false;
        updateView(newSize);
        return true;
    }
#if SDL_VERSION_ATLEAST(2, 0, 18)
    if(event.event == SDL_WINDOWEVENT_DISPLAY_CHANGED)
    {
        adaptToDisplayScale();
        return true;
    }
#endif
    return false;
}

void MainWindow::adaptToDisplayScale()
{
    const int displayIndex = getDisplayIndex();
    const float newDisplayScale = getDisplayScale(displayIndex);
    const Extent oldSize = settings_.windowSize;
    Extent newSize = settings_.isFullscreen ? getSize() : oldSize;
    if(newDisplayScale != displayScale_
       && !(SDL_GetWindowFlags(window_.get()) & (SDL_WINDOW_FULLSCREEN | SDL_WINDOW_MAXIMIZED)))
    {
        newSize = scaleSize(oldSize, newDisplayScale / displayScale_);
        const std::optional<SDL_Rect> area = limitToUsableArea(newSize, displayIndex);
        // The center determines to which display the window belongs, so keep it
        Position pos;
        SDL_GetWindowPosition(window_.get(), &pos.x, &pos.y);
        pos += (Position(oldSize) - Position(newSize)) / 2;
        if(area)
        {
            // The title bar must remain visible, even if the window is too large
            const Position start(area->x, area->y);
            const Position maxPos = start + Position(area->w, area->h) - Position(newSize);
            pos = elMax(start, elMin(pos, maxPos));
        }
        SDL_SetWindowSize(window_.get(), newSize.x, newSize.y);
        SDL_SetWindowPosition(window_.get(), pos.x, pos.y);
    }
    updateView(newSize);
}

std::optional<SDL_Rect> MainWindow::limitToUsableArea(Extent& size, int displayIndex) const
{
    SDL_Rect area;
    if(SDL_GetDisplayUsableBounds(displayIndex, &area) != 0)
        return std::nullopt;
    // Without a window, the size of its frame isn't known
    int top = 0, left = 0, bottom = 0, right = 0;
    if(window_)
        SDL_GetWindowBordersSize(window_.get(), &top, &left, &bottom, &right);
    area = {area.x + left, area.y + top, std::max(1, area.w - left - right), std::max(1, area.h - top - bottom)};
    size = elMin(size, Extent(area.w, area.h));
    return area;
}

void MainWindow::updateView(Extent size)
{
    size_ = size;
    const float displayScale = getDisplayScale(getDisplayIndex());
    if(!settings_.isFullscreen)
        settings_.windowSize = size;
    else if(displayScale != displayScale_)
        settings_.windowSize = scaleSize(settings_.windowSize, displayScale / displayScale_);
    displayScale_ = displayScale;
    updatePixelDensity();

    const unsigned guiScale = getGuiScaleRange(size, pixelDensity_).getUsedScale(settings_.guiScalePercent);
    viewScale_ = ViewScale(guiScale, pixelDensity_);

    sizeInPixels_ = size == getSize() ? getSizeInPixels() : scaleSize(size, pixelDensity_);
    const PointF exactViewSize = PointF(sizeInPixels_) / static_cast<float>(viewScale_.getFactor());
    // The last row and column may be shown partly
    viewSize_ =
      Extent(static_cast<unsigned>(std::ceil(exactViewSize.x)), static_cast<unsigned>(std::ceil(exactViewSize.y)));

    glViewport(0, 0, sizeInPixels_.x, sizeInPixels_.y);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, exactViewSize.x, exactViewSize.y, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void MainWindow::updatePixelDensity()
{
    const Extent size = getSize();
    const Extent pixels = getSizeInPixels();
    if(size.x > 0 && pixels.x > 0)
        pixelDensity_ = static_cast<float>(pixels.x) / size.x;
    if(!usesDisplayMode())
        desktopPixelDensity_ = pixelDensity_;
}

float MainWindow::getPixelDensity() const
{
    // Wayland uses multiples of 1/120. The measured value is inexact for small windows
    return std::round(desktopPixelDensity_ * 120.f) / 120.f;
}

GuiScaleRange MainWindow::getGuiScaleRange(const VideoSettings& settings) const
{
    // Other display modes have one pixel per window unit, even if the display is scaled
    if(settings.isFullscreen && settings.fullscreenResolution != getDesktopSize())
        return getGuiScaleRange(settings.fullscreenResolution, 1.f);
    return getGuiScaleRange(settings.isFullscreen ? settings.fullscreenResolution : settings.windowSize,
                            desktopPixelDensity_);
}

GuiScaleRange MainWindow::getGuiScaleRange(Extent size, float pixelDensity) const
{
    // Never multiply both, as the DPI reported by sdl2-compat already include the pixel density
    return ::getGuiScaleRange(scaleSize(size, pixelDensity), pixelDensity > 1.f ? pixelDensity : displayScale_);
}

void MainWindow::convertToView(SDL_MouseMotionEvent& motion)
{
    const Position pos = viewScale_.windowToView(Position(motion.x, motion.y));
    const Position movement = viewScale_.movementToView(Position(motion.xrel, motion.yrel));
    motion.x = pos.x;
    motion.y = pos.y;
    motion.xrel = movement.x;
    motion.yrel = movement.y;
}

void MainWindow::convertToView(SDL_MouseButtonEvent& button) const
{
    const Position pos = viewScale_.windowToView(Position(button.x, button.y));
    button.x = pos.x;
    button.y = pos.y;
}

void MainWindow::moveCursor(Position pos) const
{
    const Position windowPos = viewScale_.viewToWindow(pos);
    SDL_WarpMouseInWindow(window_.get(), windowPos.x, windowPos.y);
}

void MainWindow::startRelativeMouseMode() const
{
    SDL_SetRelativeMouseMode(SDL_TRUE);
    // SDL moved the cursor to the center of the window, but ignores the first movement from there as long as it doesn't
    // know the position. In this mode, setting the position only tells it to SDL and doesn't move the cursor.
    Position windowSize;
    SDL_GetWindowSize(window_.get(), &windowSize.x, &windowSize.y);
    SDL_WarpMouseInWindow(window_.get(), windowSize.x / 2, windowSize.y / 2);
}

void MainWindow::repeatCursorPos() const
{
    // In the relative mouse mode, SDL moves the cursor back to the center of the window after each movement. On
    // Windows, it ignores all mouse events of the next milliseconds then. With a fast movement, the cursor can get so
    // far in that time that there are no more events: It can't move any further in the corner of the window, or it left
    // the window, as it isn't always kept inside. Setting the position of the cursor sends a new event.
    Position cursorPos, windowPos, windowSize;
    SDL_GetGlobalMouseState(&cursorPos.x, &cursorPos.y);
    SDL_GetWindowPosition(window_.get(), &windowPos.x, &windowPos.y);
    SDL_GetWindowSize(window_.get(), &windowSize.x, &windowSize.y);
    const Position lastPos = windowPos + windowSize - Position(1, 1);
    SDL_WarpMouseGlobal(std::clamp(cursorPos.x, windowPos.x, lastPos.x),
                        std::clamp(cursorPos.y, windowPos.y, lastPos.y));
}

bool MainWindow::isMinimized() const
{
    return (SDL_GetWindowFlags(window_.get()) & SDL_WINDOW_MINIMIZED) != 0;
}

void MainWindow::swapBuffers() const
{
    SDL_GL_SwapWindow(window_.get());
}

Extent MainWindow::getSize() const
{
    Position size(0, 0);
    SDL_GetWindowSize(window_.get(), &size.x, &size.y);
    return Extent(size);
}

Extent MainWindow::getSizeInPixels() const
{
    Position size(0, 0);
    SDL_GL_GetDrawableSize(window_.get(), &size.x, &size.y);
    return Extent(size);
}

bool MainWindow::isFullscreen() const
{
    return (SDL_GetWindowFlags(window_.get()) & SDL_WINDOW_FULLSCREEN) != 0;
}

bool MainWindow::usesDisplayMode() const
{
    // SDL_WINDOW_FULLSCREEN_DESKTOP includes the other flag
    return (SDL_GetWindowFlags(window_.get()) & SDL_WINDOW_FULLSCREEN_DESKTOP) == SDL_WINDOW_FULLSCREEN;
}

int MainWindow::getDisplayIndex() const
{
    return window_ ? std::max(0, SDL_GetWindowDisplayIndex(window_.get())) : 0;
}

Extent MainWindow::getDesktopSize() const
{
    // Remains the same while another display mode is used in fullscreen
    SDL_DisplayMode mode;
    if(SDL_GetDesktopDisplayMode(getDisplayIndex(), &mode) != 0)
        return size_;
    return Extent(mode.w, mode.h);
}
