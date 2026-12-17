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
#include <utility>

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
    // Shown while loading. Only Gold contains all pictures, so use a similar one in other versions
    if(!loadPictures(FILE_SETUP997, "GFX/PICS/SETUP997.LBM", PAL_RESOURCE)
       && !loadPictures(FILE_SETUP997, "GFX/PICS/SETUP998.LBM", PAL_RESOURCE))
        return false;

    // Create texture for splash background
    splashBg_.load(getPicture(SPLASHSCREEN_LOADING_S2SCREEN).surface.get(), true);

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

    if(!loadPictures(FILE_SETUP010, "GFX/PICS/SETUP010.LBM", PAL_RESOURCE))
        return false;
    for(const auto& [file, path] : {std::make_pair(FILE_SETUP011, "GFX/PICS/SETUP011.LBM"),
                                    std::make_pair(FILE_SETUP013, "GFX/PICS/SETUP013.LBM")})
    {
        if(!loadPictures(file, path, PAL_RESOURCE) && !loadPictures(file, "GFX/PICS/SETUP010.LBM", PAL_RESOURCE))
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
    if(!loadPalette("DATA/EDITRES.IDX", PAL_RESOURCE) || !CFont::loadFonts()
       || !loadPictures(FILE_EDITRES, "DATA/EDITRES.IDX", PAL_RESOURCE)
       || !loadPictures(FILE_EDITIO, "DATA/IO/EDITIO.IDX", PAL_RESOURCE)
       || !loadPalette("DATA/EDITBOB.LST", PAL_EDITBOB) || !loadPictures(FILE_EDITBOB, "DATA/EDITBOB.LST", PAL_EDITBOB))
        return false;

    if(!loadTerrainPicture(FILE_TEX5, "GFX/TEXTURES/TEX5.LBM")
       || !loadTerrainPicture(FILE_TEX6, "GFX/TEXTURES/TEX6.LBM")
       || !loadTerrainPicture(FILE_TEX7, "GFX/TEXTURES/TEX7.LBM"))
        return false;

    for(const auto& [file, path] :
        {std::make_pair(FILE_MIS0BOBS, "DATA/MIS0BOBS.LST"), std::make_pair(FILE_MIS1BOBS, "DATA/MIS1BOBS.LST"),
         std::make_pair(FILE_MIS2BOBS, "DATA/MIS2BOBS.LST"), std::make_pair(FILE_MIS3BOBS, "DATA/MIS3BOBS.LST"),
         std::make_pair(FILE_MIS4BOBS, "DATA/MIS4BOBS.LST"), std::make_pair(FILE_MIS5BOBS, "DATA/MIS5BOBS.LST")})
    {
        if(!loadPictures(file, path, PAL_EDITBOB))
            return false;
    }

    // create the mainmenu
    callback::mainmenu(INITIALIZING_CALL);

    // Create textures for cursor
    cursor_.load(getPicture(CURSOR).surface.get());
    cursorClicked_.load(getPicture(CURSOR_CLICKED).surface.get());
    cross_.load(getPicture(CROSS).surface.get());

    return true;
}
