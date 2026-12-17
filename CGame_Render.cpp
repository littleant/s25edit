// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2024 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CGame.h"
#include "CIO/CMenu.h"
#include "CMap.h"
#include "MenuBars.h"
#include "Pictures.h"
#include <glad/glad.h>
#ifdef _WIN32
#    include "s25editResource.h"
#    ifndef WIN32_LEAN_AND_MEAN
#        define WIN32_LEAN_AND_MEAN
#    endif
#    include <windows.h>
#    include <SDL_syswm.h>
#endif

void CGame::SetAppIcon()
{
#ifdef _WIN32
    LPARAM icon = (LPARAM)LoadIcon(GetModuleHandle(nullptr), MAKEINTRESOURCE(IDI_SYMBOL));
    SendMessage(GetConsoleWindow(), WM_SETICON, ICON_BIG, icon);
    SendMessage(GetConsoleWindow(), WM_SETICON, ICON_SMALL, icon);

    SDL_SysWMinfo info;
    // get window handle from SDL
    SDL_VERSION(&info.version);
    if(SDL_GetWindowWMInfo(window_.get(), &info) != 1)
        return;
    SendMessage(info.info.win.window, WM_SETICON, ICON_BIG, icon);
    SendMessage(info.info.win.window, WM_SETICON, ICON_SMALL, icon);
#endif // _WIN32
}

void CGame::Render()
{
    if(SDL_GetWindowFlags(window_.get()) & SDL_WINDOW_MINIMIZED)
        return;

    glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // if the S2 loading screen is shown, render only this until user clicks a mouse button
    if(showLoadScreen)
    {
        getTexture(SPLASHSCREEN_LOADING_S2SCREEN, true).draw(Rect(0, 0, GameResolution.x, GameResolution.y));
        SDL_GL_SwapWindow(window_.get());
        return;
    }

    if(map_)
    {
        map_->draw();
        drawMenuBars(getScreenSize());
    } else if(menu_)
        menu_->draw();

    for(const auto& window : windows_)
    {
        if(!window->isClosed())
            window->draw();
    }

    const int cursor = !cursor_.isClicked ? CURSOR : cursor_.isRightButton ? CROSS : CURSOR_CLICKED;
    getTexture(cursor).draw(cursor_.pos);

    SDL_GL_SwapWindow(window_.get());
}
