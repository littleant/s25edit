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

void CGame::Render()
{
    if(window_.isMinimized())
        return;

    glClear(GL_COLOR_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // if the S2 loading screen is shown, render only this until user clicks a mouse button
    if(showLoadScreen_)
    {
        getTexture(SPLASHSCREEN_LOADING_S2SCREEN, true).draw(Rect(Position(0, 0), getScreenSize()));
        window_.swapBuffers();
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

    window_.swapBuffers();
}
