// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MainWindow.h"
#include "helpers/containerUtils.h"
#include "helpers/mathFuncs.h"
#include <glad/glad.h>
#include <algorithm>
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
/// Smallest window (in points) or fullscreen resolution in which all buttons of the menus are reachable
constexpr Extent minWindowSize(640, 480);
/// Share of the usable display size for windows that would be too large, leaving room for the title bar and borders
constexpr unsigned reducedWindowPercent = 80;

/// Return whether SDL moves the cursor back to the center of the window after each movement in the relative mouse mode
bool isCursorMovedBack()
{
    return SDL_GetHintBoolean(SDL_HINT_MOUSE_RELATIVE_MODE_WARP, SDL_FALSE) == SDL_TRUE;
}
} // namespace

MainWindow::MainWindow(const VideoSettings& settings)
    : settings_(settings), viewSize_(settings.windowSize), viewScale_(settings.windowSize, settings.windowSize)
{}

MainWindow::~MainWindow()
{
    if(glContext_)
        SDL_GL_DeleteContext(glContext_);
}

bool MainWindow::open()
{
    Extent minSize = minWindowSize;
    SDL_Rect usableArea;
    if(SDL_GetDisplayUsableBounds(0, &usableArea) == 0)
    {
        const Extent usableSize(usableArea.w, usableArea.h);
        const Extent reducedSize = usableSize * reducedWindowPercent / 100u;
        // The usual minimum may be too large for a small display
        minSize = elMin(minSize, reducedSize);
        // A window that doesn't fit the display opens maximized and can be restored to a size that fits
        if(settings_.windowSize.x > usableSize.x || settings_.windowSize.y > usableSize.y)
        {
            settings_.isMaximized = true;
            settings_.windowSize = elMin(settings_.windowSize, reducedSize);
        }
    }
    settings_.windowSize = elMax(settings_.windowSize, minSize);

    window_.reset(SDL_CreateWindow(
      "Return to the Roots Map editor [BETA]", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, settings_.windowSize.x,
      settings_.windowSize.y, SDL_WINDOW_HIDDEN | SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI));
    if(!window_)
        return false;
    SDL_SetWindowMinimumSize(window_.get(), minSize.x, minSize.y);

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
    if(settings_.isMaximized)
        SDL_MaximizeWindow(window_.get());
    applyMode();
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

void MainWindow::changeSettings(const VideoSettings& settings)
{
    // Only switch the mode if it changes, because the display flickers then
    const bool isModeChanged =
      settings.isFullscreen != settings_.isFullscreen
      || (settings.isFullscreen && settings.fullscreenResolution != settings_.fullscreenResolution);
    settings_.isFullscreen = settings.isFullscreen;
    settings_.fullscreenResolution = settings.fullscreenResolution;
    settings_.guiScalePercent = settings.guiScalePercent;
    if(isModeChanged)
        applyMode();
    else
        update();
}

std::vector<Extent> MainWindow::getFullscreenResolutions() const
{
    std::vector<Extent> resolutions;
    const int display = SDL_GetWindowDisplayIndex(window_.get());
    const int numModes = SDL_GetNumDisplayModes(display);
    for(int i = 0; i < numModes; i++)
    {
        SDL_DisplayMode mode;
        if(SDL_GetDisplayMode(display, i, &mode) != 0)
            continue;
        const Extent resolution(mode.w, mode.h);
        // Skip modes that differ only in refresh rate or pixel format
        if(resolution.x >= minWindowSize.x && resolution.y >= minWindowSize.y
           && !helpers::contains(resolutions, resolution))
            resolutions.push_back(resolution);
    }
    return resolutions;
}

void MainWindow::applyMode()
{
    // SDL 2 may keep the old window size if the resolution changes in fullscreen, so leave fullscreen first,
    // see https://github.com/libsdl-org/SDL/issues/8544
    const Uint32 oldFullscreenFlag = SDL_GetWindowFlags(window_.get()) & SDL_WINDOW_FULLSCREEN_DESKTOP;
    if(oldFullscreenFlag != 0)
        SDL_SetWindowFullscreen(window_.get(), 0);

    Uint32 fullscreenFlag = settings_.isFullscreen ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0;
    const std::optional<Extent>& resolution = settings_.fullscreenResolution;
    // The display may not support the stored resolution, e.g. after connecting another one
    if(settings_.isFullscreen && resolution && helpers::contains(getFullscreenResolutions(), *resolution))
    {
        SDL_DisplayMode wantedMode{}, mode;
        wantedMode.w = static_cast<int>(resolution->x);
        wantedMode.h = static_cast<int>(resolution->y);
        if(SDL_GetClosestDisplayMode(SDL_GetWindowDisplayIndex(window_.get()), &wantedMode, &mode)
           && SDL_SetWindowDisplayMode(window_.get(), &mode) == 0)
        {
            fullscreenFlag = SDL_WINDOW_FULLSCREEN;
#ifdef _WIN32
            // A maximized window would lose its normal size, so it is only maximized again after leaving fullscreen.
            // Fixed in SDL 3: https://github.com/libsdl-org/SDL/issues/12006
            SDL_RestoreWindow(window_.get());
#endif
        }
    }
#ifdef _WIN32
    // SDL 2 sometimes mistakes the fullscreen resolution for the one of the desktop and doesn't restore the display.
    // Restoring it right before changing to another resolution would only cause this mistake.
    // Fixed in SDL 3: https://github.com/libsdl-org/SDL/issues/12441
    if(oldFullscreenFlag == SDL_WINDOW_FULLSCREEN && fullscreenFlag != SDL_WINDOW_FULLSCREEN)
    {
        // Windows may move the window when the display is restored, which only happens while handling its messages
        Position windowPos;
        SDL_GetWindowPosition(window_.get(), &windowPos.x, &windowPos.y);
        ChangeDisplaySettingsExW(nullptr, nullptr, nullptr, 0, nullptr);
        SDL_PumpEvents();
        SDL_SetWindowPosition(window_.get(), windowPos.x, windowPos.y);
    }
#endif
    if(SDL_SetWindowFullscreen(window_.get(), fullscreenFlag) != 0)
        std::cerr << "Could not change the window: " << SDL_GetError() << "\n";
    if(!settings_.isFullscreen)
    {
        // On X11, the size of the window may get lost if the resolution was changed in fullscreen
        if(!settings_.isMaximized)
            SDL_SetWindowSize(window_.get(), settings_.windowSize.x, settings_.windowSize.y);
        else
            SDL_MaximizeWindow(window_.get());
    }
    update();
}

bool MainWindow::onWindowEvent(const SDL_WindowEvent& event)
{
    switch(event.event)
    {
        case SDL_WINDOWEVENT_SIZE_CHANGED: // Also sent if only the scaling of the display changed
        // The window can be maximized or restored without a new size
        case SDL_WINDOWEVENT_MAXIMIZED:
        case SDL_WINDOWEVENT_RESTORED:
        // When a minimized window is restored on Windows, the size in pixels may only be correct at this event
        case SDL_WINDOWEVENT_EXPOSED:
        {
            const Extent oldViewSize = viewSize_;
            const bool wasFullscreen = settings_.isFullscreen;
            update();
            return viewSize_ != oldViewSize || settings_.isFullscreen != wasFullscreen;
        }
        default: return false;
    }
}

void MainWindow::update()
{
    Position size, sizeInPixels;
    SDL_GetWindowSize(window_.get(), &size.x, &size.y);
    SDL_GL_GetDrawableSize(window_.get(), &sizeInPixels.x, &sizeInPixels.y);
    // The size can be 0 while the window is minimized
    if(size.x <= 0 || size.y <= 0 || sizeInPixels.x <= 0 || sizeInPixels.y <= 0)
        return;

    const Uint32 flags = SDL_GetWindowFlags(window_.get());
    settings_.isFullscreen = (flags & SDL_WINDOW_FULLSCREEN) != 0;
    if(!settings_.isFullscreen)
    {
        settings_.isMaximized = (flags & SDL_WINDOW_MAXIMIZED) != 0;
        if(!settings_.isMaximized)
            settings_.windowSize = Extent(size);
    }

    const auto displayScalePercent = helpers::iround<unsigned>(sizeInPixels.x * 100.f / size.x);
    viewSize_ = calcViewSize(Extent(sizeInPixels), displayScalePercent, settings_.guiScalePercent);
    viewScale_ = ViewScale(Extent(size), viewSize_);

    glViewport(0, 0, sizeInPixels.x, sizeInPixels.y);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, viewSize_.x, viewSize_.y, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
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

Position MainWindow::getCursorPos() const
{
    Position pos;
    SDL_GetMouseState(&pos.x, &pos.y);
    return viewScale_.windowToView(pos);
}

void MainWindow::moveCursor(Position pos) const
{
    const Position windowPos = viewScale_.viewToWindow(pos);
    SDL_WarpMouseInWindow(window_.get(), windowPos.x, windowPos.y);
}

void MainWindow::startRelativeMouseMode() const
{
    SDL_SetRelativeMouseMode(SDL_TRUE);
    if(!isCursorMovedBack())
        return;
    // SDL moved the cursor to the center of the window, but ignores the first movement from there as long as it doesn't
    // know the position. In this mode, setting the position only tells it to SDL and doesn't move the cursor.
    Position windowSize;
    SDL_GetWindowSize(window_.get(), &windowSize.x, &windowSize.y);
    SDL_WarpMouseInWindow(window_.get(), windowSize.x / 2, windowSize.y / 2);
}

void MainWindow::repeatCursorPos() const
{
    if(!isCursorMovedBack())
        return;
    // On Windows, SDL ignores all mouse events of the next milliseconds after moving the cursor back. With a fast
    // movement, the cursor can get so far in that time that there are no more events: It can't move any further in the
    // corner of the window, or it left the window, as it isn't always kept inside. Setting the position of the cursor
    // sends a new event.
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
