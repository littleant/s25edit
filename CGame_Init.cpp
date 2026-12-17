// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CGame.h"
#include "CIO/CFont.h"
#include "CIO/CMenu.h"
#include "CMap.h"
#include "MapDrawing.h"
#include "Pictures.h"
#include "dialogs/MainMenu.h"
#include "globals.h"
#include "lua/GameDataLoader.h"
#include <glad/glad.h>
#include <iostream>
#include <string>
#include <utility>

bool CGame::Init()
{
    std::cout << "Return to the Roots Map editor\n";

    SDL_ShowCursor(SDL_DISABLE);
    // Scrolling the map uses the relative mouse mode. With this hint SDL moves the cursor back after every movement on
    // all systems. Without it, SDL reads the raw mouse input on Windows and X11, which ignores the mouse speed set in
    // the system, so the map scrolls too slowly.
    SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_MODE_WARP, "1");

    std::cout << "Create Window...";
    if(!window_.open())
    {
        std::cout << "failure";
        return false;
    }
    // Shown while loading. Only Gold contains all pictures, so use a similar one in other versions
    if(!loadPictures(FILE_SETUP997, "GFX/PICS/SETUP997.LBM", PAL_RESOURCE)
       && !loadPictures(FILE_SETUP997, "GFX/PICS/SETUP998.LBM", PAL_RESOURCE))
        return false;

    glClear(GL_COLOR_BUFFER_BIT);
    getTexture(SPLASHSCREEN_LOADING_S2SCREEN, true).draw(Rect(Position(0, 0), getScreenSize()));
    window_.swapBuffers();

    GameDataLoader gdLoader(global::worldDesc);
    if(!gdLoader.load())
    {
        std::cerr << "Failed to load game data!" << std::endl;
        return false;
    }

    if(!loadPictures(FILE_SETUP010, "GFX/PICS/SETUP010.LBM", PAL_RESOURCE))
        return false;
    if(!loadPictures(FILE_SETUP013, "GFX/PICS/SETUP013.LBM", PAL_RESOURCE)
       && !loadPictures(FILE_SETUP013, "GFX/PICS/SETUP010.LBM", PAL_RESOURCE))
        return false;

    // Pictures in files without a palette use the one of an earlier file
    if(!loadPalette("DATA/EDITRES.IDX", PAL_RESOURCE) || !CFont::loadFonts()
       || !loadPictures(FILE_EDITRES, "DATA/EDITRES.IDX", PAL_RESOURCE)
       || !loadPictures(FILE_EDITIO, "DATA/IO/EDITIO.IDX", PAL_RESOURCE)
       || !loadPalette("DATA/EDITBOB.LST", PAL_EDITBOB) || !loadPictures(FILE_EDITBOB, "DATA/EDITBOB.LST", PAL_EDITBOB))
        return false;

    if(!loadTerrainTextures())
        return false;

    for(const auto& [file, path] :
        {std::make_pair(FILE_MIS0BOBS, "DATA/MIS0BOBS.LST"), std::make_pair(FILE_MIS1BOBS, "DATA/MIS1BOBS.LST"),
         std::make_pair(FILE_MIS2BOBS, "DATA/MIS2BOBS.LST"), std::make_pair(FILE_MIS3BOBS, "DATA/MIS3BOBS.LST"),
         std::make_pair(FILE_MIS4BOBS, "DATA/MIS4BOBS.LST"), std::make_pair(FILE_MIS5BOBS, "DATA/MIS5BOBS.LST")})
    {
        if(!loadPictures(file, path, PAL_EDITBOB))
            return false;
    }

    createEditorPictures();

    showMenu(std::make_unique<MainMenu>(*this));

    return true;
}
