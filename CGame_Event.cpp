// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CGame.h"
#include "CIO/CMenu.h"
#include "CMap.h"
#include "MenuBars.h"
#include "dialogs/HelpWindow.h"

bool CGame::isMapCursorFrozen() const
{
    return map_ && map_->isCursorFrozen();
}

void CGame::useFrozenCursorPos(SDL_MouseButtonEvent& button) const
{
    if(isMapCursorFrozen())
    {
        button.x = cursor_.pos.x;
        button.y = cursor_.pos.y;
    }
}

void CGame::EventHandling(const SDL_Event& event)
{
    switch(event.type)
    {
        case SDL_KEYDOWN: onKeyDown(event.key); break;
        case SDL_KEYUP:
            if(map_)
                map_->onKey(event.key);
            break;
        case SDL_TEXTINPUT:
            if(CWindow* window = getWindowWithTextfield())
                window->onTextInput(event.text);
            break;
        case SDL_MOUSEMOTION: onMouseMotion(event.motion); break;
        case SDL_MOUSEBUTTONDOWN: onMouseButtonDown(event.button); break;
        case SDL_MOUSEBUTTONUP: onMouseButtonUp(event.button); break;
        case SDL_MOUSEWHEEL: onMouseWheel(event.wheel); break;
        case SDL_WINDOWEVENT: onWindowEvent(event.window); break;
        case SDL_QUIT: confirmDiscardMap([this] { quit(); }); break;
        default: break;
    }
}

void CGame::onKeyDown(const SDL_KeyboardEvent& key)
{
    const SDL_Keycode code = key.keysym.sym;
    if((code == SDLK_RETURN || code == SDLK_KP_ENTER) && (key.keysym.mod & KMOD_ALT))
    {
        // Switch only once while the keys are held
        if(key.repeat)
            return;
        const Settings settings = getSettings();
        changeSettings(!settings.video.isFullscreen, settings.video.guiScalePercent, settings.dragScrolling);
        return;
    }

    if(map_)
    {
        switch(code)
        {
            case SDLK_F1: showWindow<HelpWindow>(WindowId::Help); return;
            case SDLK_F5: map_->getView().zoomBy(1, cursor_.pos); return;
            case SDLK_F6: map_->getView().resetZoom(cursor_.pos); return;
            case SDLK_F7: map_->getView().zoomBy(-1, cursor_.pos); return;
            default: break;
        }
    }

    if(CWindow* window = getWindowWithTextfield())
        window->onKey(key);
    else if(map_)
        map_->onKey(key);
}

void CGame::onMouseMotion(SDL_MouseMotionEvent motion)
{
    window_.convertToView(motion);
    if(map_)
        map_->stopActionsOfReleasedButtons(motion.state);
    if(!isMapCursorFrozen())
        cursor_.pos = Position(motion.x, motion.y);

    // Keep scrolling the map when the cursor moves over a window
    if(map_ && map_->isScrolling())
    {
        map_->onMouseMotion(motion);
        return;
    }

    if(!(motion.state & SDL_BUTTON_LMASK))
    {
        pressedWindow_ = nullptr;
        pressedBarButton_ = nullptr;
    }
    CWindow* window = pressedWindow_ ? pressedWindow_ : getWindowAt(cursor_.pos);
    if(hoveredWindow_ && hoveredWindow_ != window)
        hoveredWindow_->onMouseLeave();
    hoveredWindow_ = window;

    if(window)
        window->onMouseMotion(motion);
    else if(map_)
        map_->onMouseMotion(motion);
    else if(menu_)
        menu_->onMouseMotion(motion);
}

void CGame::onMouseButtonDown(SDL_MouseButtonEvent button)
{
    window_.convertToView(button);
    useFrozenCursorPos(button);
    cursor_.isClicked = true;
    cursor_.isRightButton = button.button == SDL_BUTTON_RIGHT;

    if(showLoadScreen_)
    {
        // Don't click what is hidden behind the loading screen
        showLoadScreen_ = false;
        return;
    }

    const Position pos(button.x, button.y);
    if(CWindow* window = getWindowAt(pos))
    {
        activateWindow(*window);
        if(button.button == SDL_BUTTON_LEFT)
            pressedWindow_ = window;
        window->onMouseButton(button);
        return;
    }

    deactivateWindows();
    if(map_)
    {
        const MenuBarButton* barButton =
          button.button == SDL_BUTTON_LEFT ? getMenuBarButton(getScreenSize(), pos) : nullptr;
        if(barButton)
            pressedBarButton_ = barButton;
        else
            map_->onMouseButton(button);
    } else if(menu_)
        menu_->onMouseButton(button);
}

void CGame::onMouseButtonUp(SDL_MouseButtonEvent button)
{
    window_.convertToView(button);
    useFrozenCursorPos(button);
    cursor_.isClicked = false;

    CWindow* window = nullptr;
    const MenuBarButton* barButton = nullptr;
    if(button.button == SDL_BUTTON_LEFT)
    {
        std::swap(window, pressedWindow_);
        std::swap(barButton, pressedBarButton_);
    }
    if(window)
        window->onMouseButton(button);
    else if(map_ && barButton)
    {
        if(getMenuBarButton(getScreenSize(), Position(button.x, button.y)) == barButton)
            clickMenuBarButton(*this, *barButton);
    }
    // The map must know that the button was released even if the mouse is over a window
    else if(map_)
        map_->onMouseButton(button);
    else if(menu_)
        menu_->onMouseButton(button);
}

void CGame::onMouseWheel(const SDL_MouseWheelEvent& wheel)
{
    if(CWindow* window = getWindowAt(cursor_.pos))
        window->onMouseWheel(wheel, cursor_.pos);
    else if(map_)
        map_->getView().zoomBy(wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -wheel.y : wheel.y, cursor_.pos);
    else if(menu_)
        menu_->onMouseWheel(wheel, cursor_.pos);
}

void CGame::onWindowEvent(const SDL_WindowEvent& event)
{
    // The buttons may be released in another window (e.g. after Alt+Tab), so stop scrolling/modifying the map
    if(event.event == SDL_WINDOWEVENT_FOCUS_LOST)
    {
        cursor_.isClicked = false;
        if(map_)
        {
            map_->stopScrolling();
            map_->stopModifying();
        }
        // Also forget pressed controls, so that releasing the button later doesn't click them
        pressedBarButton_ = nullptr;
        if(pressedWindow_)
        {
            pressedWindow_->onMouseLeave();
            hoveredWindow_ = pressedWindow_ = nullptr;
        }
        if(menu_)
        {
            SDL_MouseMotionEvent motion{};
            motion.x = motion.y = -1;
            menu_->onMouseMotion(motion);
        }
    }
    if(window_.onWindowEvent(event))
        onScreenChanged();
}
