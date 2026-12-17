// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CGame.h"
#include "CIO/CFont.h"
#include "CIO/CMenu.h"
#include "CIO/CWindow.h"
#include "CMap.h"
#include "Pictures.h"
#include "callbacks.h"
#include "globals.h"
#include "lua/GameDataLoader.h"
#include <glad/glad.h>
#include <boost/nowide/fstream.hpp>
#include <iostream>
#include <string>

bool CGame::CreateWindowAndGLContext()
{
    if(window_)
        return false;

    window_.reset(SDL_CreateWindow("Return to the Roots Map editor [BETA]", SDL_WINDOWPOS_CENTERED,
                                   SDL_WINDOWPOS_CENTERED, GameResolution.x, GameResolution.y,
                                   SDL_WINDOW_HIDDEN | SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE));
    if(!window_)
        return false;

    glContext_ = SDL_GL_CreateContext(window_.get());
    if(!glContext_ || !gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress))
        return false;

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDisable(GL_DEPTH_TEST);
    glClearColor(0, 0, 0, 1);

    SDL_ShowWindow(window_.get());

    ApplyWindowChanges();

    SetAppIcon();

    return true;
}

void CGame::ApplyWindowChanges()
{
    if(!window_)
        return;

    if(fullscreen)
    {
        SDL_DisplayMode dm;
        SDL_zero(dm);
        dm.w = static_cast<int>(GameResolution.x);
        dm.h = static_cast<int>(GameResolution.y);
        dm.format = 0; // let SDL pick a supported format
        dm.refresh_rate = 0;
        if(SDL_SetWindowDisplayMode(window_.get(), &dm) != 0)
        {
            std::cerr << "SDL_SetWindowDisplayMode failed: " << SDL_GetError() << std::endl;
            return;
        }

        const Uint32 flags = SDL_GetWindowFlags(window_.get());
        if(!(flags & SDL_WINDOW_FULLSCREEN))
        {
            if(SDL_SetWindowFullscreen(window_.get(), SDL_WINDOW_FULLSCREEN) != 0)
            {
                std::cerr << "SDL_SetWindowFullscreen failed: " << SDL_GetError() << std::endl;
                return;
            }
        } else if(GameResolution != appliedResolution_)
        {
            // Already fullscreen and the resolution changed. Toggle fullscreen off and
            // back on so SDL/Wayland actually applies the new display mode.
            if(SDL_SetWindowFullscreen(window_.get(), 0) != 0)
            {
                std::cerr << "SDL_SetWindowFullscreen(0) failed: " << SDL_GetError() << std::endl;
                return;
            }
            SDL_SetWindowSize(window_.get(), GameResolution.x, GameResolution.y);
            if(SDL_SetWindowFullscreen(window_.get(), SDL_WINDOW_FULLSCREEN) != 0)
            {
                std::cerr << "SDL_SetWindowFullscreen failed: " << SDL_GetError() << std::endl;
                return;
            }
        }
    } else
    {
        if(SDL_SetWindowFullscreen(window_.get(), 0) != 0)
        {
            std::cerr << "SDL_SetWindowFullscreen failed: " << SDL_GetError() << std::endl;
            return;
        }
        SDL_SetWindowSize(window_.get(), GameResolution.x, GameResolution.y);
        SDL_SetWindowPosition(window_.get(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    }

    UpdateDisplaySize(GameResolution);
}

void CGame::setGLViewport() // NOLINT(readability-make-member-function-const)
{
    if(!window_)
        return;
    int w = 0, h = 0;
    SDL_GL_GetDrawableSize(window_.get(), &w, &h);
    if(w == 0 || h == 0)
        return;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, GameResolution.x, GameResolution.y, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void CGame::UpdateDisplaySize(const Extent& newSize)
{
    GameResolution = newSize;
    appliedResolution_ = GameResolution;
    appliedFullscreen_ = fullscreen;

    setGLViewport();
}

bool CGame::Init()
{
    std::cout << "Return to the Roots Map editor\n";

    SDL_ShowCursor(SDL_DISABLE);
    // Scrolling the map uses the relative mouse mode. With this hint SDL moves the cursor back after every movement on
    // all systems. Without it, SDL reads the raw mouse input on Windows and X11, which ignores the mouse speed set in
    // the system, so the map scrolls too slowly.
    SDL_SetHint(SDL_HINT_MOUSE_RELATIVE_MODE_WARP, "1");

    std::cout << "Create Window...";
    if(!CreateWindowAndGLContext())
    {
        std::cout << "failure";
        return false;
    }
    // The position in the list must match the order in the enumeration of the pictures
    unsigned nextPicture = 0;
    const auto load = [&nextPicture](const std::string& file, unsigned palette = PAL_RESOURCE) {
        return loadPictures(file, nextPicture, palette);
    };
    // Only Gold contains all pictures. Use a similar one in other versions
    const auto loadOneOf = [&load](const std::string& file, const std::string& alternativeFile) {
        return load(file) || load(alternativeFile);
    };

    // Shown while loading
    if(!loadOneOf("GFX/PICS/SETUP997.LBM", "GFX/PICS/SETUP998.LBM"))
        return false;

    // Create texture for splash background
    splashBg_.load(global::bmpArray[SPLASHSCREEN_LOADING_S2SCREEN].surface.get(), true);

    // std::cout << "\nShow loading screen...";
    showLoadScreen = true;
    glClear(GL_COLOR_BUFFER_BIT);
    splashBg_.draw(Rect(0, 0, GameResolution.x, GameResolution.y));
    SDL_GL_SwapWindow(window_.get());

    GameDataLoader gdLoader(global::worldDesc);
    if(!gdLoader.load())
    {
        std::cerr << "Failed to load game data!" << std::endl;
        return false;
    }

    for(const std::string file :
        {"GFX/PICS/SETUP000.LBM", "GFX/PICS/SETUP010.LBM", "GFX/PICS/SETUP011.LBM", "GFX/PICS/SETUP012.LBM",
         "GFX/PICS/SETUP013.LBM", "GFX/PICS/SETUP014.LBM", "GFX/PICS/SETUP015.LBM"})
    {
        if(!loadOneOf(file, "GFX/PICS/SETUP010.LBM"))
            return false;
    }
    for(const std::string file :
        {"GFX/PICS/SETUP666.LBM", "GFX/PICS/SETUP667.LBM", "GFX/PICS/SETUP801.LBM", "GFX/PICS/SETUP802.LBM",
         "GFX/PICS/SETUP803.LBM", "GFX/PICS/SETUP804.LBM", "GFX/PICS/SETUP805.LBM", "GFX/PICS/SETUP806.LBM",
         "GFX/PICS/SETUP810.LBM", "GFX/PICS/SETUP811.LBM", "GFX/PICS/SETUP895.LBM", "GFX/PICS/SETUP896.LBM"})
    {
        if(!load(file))
            return false;
    }
    for(const std::string file : {"GFX/PICS/SETUP897.LBM", "GFX/PICS/SETUP898.LBM"})
    {
        if(!loadOneOf(file, "GFX/PICS/SETUP896.LBM"))
            return false;
    }
    for(const std::string file :
        {"GFX/PICS/SETUP899.LBM", "GFX/PICS/SETUP990.LBM", "GFX/PICS/WORLD.LBM", "GFX/PICS/WORLDMSK.LBM"})
    {
        if(!load(file))
            return false;
    }

    // Tables with the shades of all colors, only used for drawing with 8 bits per pixel
    for(unsigned i = 0; i < 3; i++)
    {
        const std::string file = "DATA/TEXTURES/GOU" + std::to_string(i + 5) + ".DAT";
        boost::nowide::ifstream stream(global::gameDataFilePath / file, std::ios::binary);
        if(!stream.read(reinterpret_cast<char*>(gouData[i]), sizeof(gouData[i])))
        {
            std::cerr << "Could not read " << file << std::endl;
            return false;
        }
    }

    // Pictures in files without a palette use the one of an earlier file
    if(!CFont::loadFonts())
        return false;
    if(!loadPalette("DATA/EDITRES.IDX", PAL_RESOURCE) || !load("DATA/EDITRES.IDX") || !load("DATA/IO/EDITIO.IDX")
       || !loadPalette("DATA/EDITBOB.LST", PAL_EDITBOB) || !load("DATA/EDITBOB.LST"))
        return false;

    for(const std::string file : {"GFX/TEXTURES/TEX5.LBM", "GFX/TEXTURES/TEX6.LBM", "GFX/TEXTURES/TEX7.LBM"})
    {
        if(!loadTerrainPicture(file, nextPicture))
            return false;
    }

    for(const std::string file : {"DATA/MIS0BOBS.LST", "DATA/MIS1BOBS.LST", "DATA/MIS2BOBS.LST", "DATA/MIS3BOBS.LST",
                                  "DATA/MIS4BOBS.LST", "DATA/MIS5BOBS.LST"})
    {
        if(!load(file, PAL_EDITBOB))
            return false;
    }

    // create the mainmenu
    callback::mainmenu(INITIALIZING_CALL);

    // Create textures for cursor
    cursor_.load(global::bmpArray[CURSOR].surface.get());
    cursorClicked_.load(global::bmpArray[CURSOR_CLICKED].surface.get());
    cross_.load(global::bmpArray[CROSS].surface.get());

    return true;
}
