// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2024 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CGame.h"
#include "CIO/CMenu.h"
#include "CIO/CWindow.h"
#include "CMap.h"
#include "Pictures.h"
#include "RttrConfig.h"
#include "callbacks.h"
#include "globals.h"
#include <libsiedler2/ArchivItem_Ini.h>
#include <libsiedler2/ErrorCodes.h>
#include <libsiedler2/libsiedler2.h>
#include <glad/glad.h>
#include <boost/filesystem.hpp>
#include <iostream>

namespace bfs = boost::filesystem;

CGame::CGame(Extent GameResolution_, bool fullscreen_)
    : GameResolution(GameResolution_), fullscreen(fullscreen_), Running(true), showLoadScreen(true)
{
    global::s2 = this;
}

CGame::~CGame()
{
    if(glContext_)
    {
        SDL_GL_DeleteContext(glContext_);
        glContext_ = nullptr;
    }
    global::s2 = nullptr;
}

int CGame::Execute()
{
    if(!Init())
        return -1;

    while(Running)
    {
        // Every input can change the picture, so draw it at once
        SDL_Event event;
        if(SDL_WaitEventTimeout(&event, getTimeUntilNextFrame()))
        {
            do
            {
                EventHandling(&event);
            } while(SDL_PollEvent(&event));
        }

        GameLoop();
        Render();
        limitFrameRate();
    }

    return 0;
}

int CGame::getTimeUntilNextFrame() const
{
    const bool isMapShown = MapObj && MapObj->isActive();
    // The map changes continuously while a mouse button is pressed
    if(isMapShown && MapObj->isModifying())
        return 0;
    // Often enough for the trees, which are the fastest animations. Without a map, only the cursor in text fields
    // blinks
    return isMapShown ? 50 : 250;
}

void CGame::limitFrameRate()
{
    // Some systems ignore VSync or don't support it
    constexpr Uint32 minFrameDuration = 1000 / 60;
    const Uint32 duration = SDL_GetTicks() - lastFrameTime;
    if(duration < minFrameDuration)
        SDL_Delay(minFrameDuration - duration);
    lastFrameTime = SDL_GetTicks();
}

void CGame::RenderPresent()
{
    const auto& cursorImg = getTexture(Cursor.clicked ? (Cursor.button.right ? CROSS : CURSOR_CLICKED) : CURSOR);
    cursorImg.draw(Cursor.pos);

    SDL_GL_SwapWindow(window_.get());
}

CMenu* CGame::RegisterMenu(std::unique_ptr<CMenu> Menu)
{
    for(auto& i : Menus)
        i->setInactive();

    Menu->setActive();
    Menus.emplace_back(std::move(Menu));

    return Menus.back().get();
}

bool CGame::UnregisterMenu(CMenu* Menu)
{
    auto it = std::find_if(Menus.begin(), Menus.end(), [Menu](const auto& cur) { return cur.get() == Menu; });
    if(it == Menus.end())
        return false;
    if(it != Menus.begin())
        it[-1]->setActive();
    Menus.erase(it);
    return true;
}

CWindow* CGame::RegisterWindow(std::unique_ptr<CWindow> Window)
{
    // first find the highest priority
    const auto itHighestPriority =
      std::max_element(Windows.cbegin(), Windows.cend(),
                       [](const auto& lhs, const auto& rhs) { return lhs->getPriority() < rhs->getPriority(); });
    const int highestPriority = itHighestPriority == Windows.cend() ? 0 : (*itHighestPriority)->getPriority();

    for(auto& i : Windows)
        i->setInactive();

    Window->setActive();
    Window->setPriority(highestPriority + 1);
    Windows.emplace_back(std::move(Window));

    return Windows.back().get();
}

bool CGame::UnregisterWindow(CWindow* Window)
{
    auto it = std::find_if(Windows.begin(), Windows.end(), [Window](const auto& cur) { return cur.get() == Window; });
    if(it == Windows.end())
        return false;
    if(it != Windows.begin())
        it[-1]->setActive();
    Windows.erase(it);
    return true;
}

void CGame::RegisterCallback(void (*callback)(int))
{
    assert(callback);
    Callbacks.push_back(callback);
}

bool CGame::UnregisterCallback(void (*callback)(int))
{
    auto it = std::find(Callbacks.begin(), Callbacks.end(), callback);
    if(it == Callbacks.end())
        return false;
    Callbacks.erase(it);
    return true;
}

void CGame::setMapObj(std::unique_ptr<CMap> MapObj)
{
    this->MapObj = std::move(MapObj);
}

CMap* CGame::getMapObj()
{
    return MapObj.get();
}

void CGame::delMapObj()
{
    MapObj.reset();
}

void CGame::enterEditor(std::unique_ptr<bobMAP> newMap, const boost::filesystem::path& filepath)
{
    for(auto& menu : Menus)
        menu->setWaste();
    callback::ShowStatus(MAP_QUIT);
    // Close the old map first. Closing it later would delete the pictures of the new map.
    delMapObj();
    setMapObj(std::make_unique<CMap>(std::move(newMap), filepath));
    if(!getMapObj()->getPlayersWithRemovedHQs().empty())
    {
        callback::ShowStatus(INITIALIZING_CALL);
        callback::ShowStatus(callback::SHOW_HQS_REMOVED);
    }
}

void CGame::LoadSettings()
{
    const bfs::path settingsPath = RTTRCONFIG.expandPath("<RTTR_USERDATA>/s25edit.ini");
    libsiedler2::Archiv settings;
    if(libsiedler2::load(settingsPath, settings) != 0)
        return;
    const auto* ini = dynamic_cast<const libsiedler2::ArchivItem_Ini*>(settings.find("editor"));
    if(!ini)
        return;
    GameResolution.x = ini->getValue("width", static_cast<int>(GameResolution.x));
    GameResolution.y = ini->getValue("height", static_cast<int>(GameResolution.y));
    fullscreen = ini->getValue("fullscreen", fullscreen);
    dragScrolling = ini->getValue("drag_scrolling", dragScrolling);
}

void CGame::SaveSettings() const
{
    libsiedler2::Archiv settings;
    settings.push(std::make_unique<libsiedler2::ArchivItem_Ini>("editor"));
    auto& ini = dynamic_cast<libsiedler2::ArchivItem_Ini&>(*settings.find("editor"));
    ini.setValue("width", GameResolution.x);
    ini.setValue("height", GameResolution.y);
    ini.setValue("fullscreen", static_cast<int>(fullscreen));
    ini.setValue("drag_scrolling", static_cast<int>(dragScrolling));
    const bfs::path settingsPath = RTTRCONFIG.expandPath("<RTTR_USERDATA>/s25edit.ini");
    // The user data directory does not exist if the game was never started
    boost::system::error_code ec;
    bfs::create_directories(settingsPath.parent_path(), ec);
    if(ec)
    {
        std::cerr << "Could not create directory " << settingsPath.parent_path() << ": " << ec.message() << std::endl;
        return;
    }
    if(const int result = libsiedler2::write(settingsPath, settings))
    {
        std::cerr << "Could not save settings to " << settingsPath << ": " << libsiedler2::getErrorString(result)
                  << std::endl;
    }
}

void CGame::GameLoop()
{
    for(auto&& callback : Callbacks)
        callback(CALL_FROM_GAMELOOP);
    const auto isWaste = [](const auto& p) { return p->isWaste(); };
    auto itMenu = std::find_if(Menus.begin(), Menus.end(), isWaste);
    while(itMenu != Menus.end())
    {
        UnregisterMenu(itMenu->get());
        itMenu = std::find_if(Menus.begin(), Menus.end(), isWaste);
    }
    auto itWnd = std::find_if(Windows.begin(), Windows.end(), isWaste);
    while(itWnd != Windows.end())
    {
        UnregisterWindow(itWnd->get());
        itWnd = std::find_if(Windows.begin(), Windows.end(), isWaste);
    }
}
