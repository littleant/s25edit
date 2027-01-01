// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2024 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CGame.h"
#include "CIO/CMenu.h"
#include "CMap.h"
#include "CollisionDetection.h"
#include "MapCheck.h"
#include "MapFile.h"
#include "dialogs/ConfirmWindow.h"
#include "dialogs/MainMenu.h"
#include "dialogs/MessageWindow.h"
#include "globals.h"
#include "helpers/containerUtils.h"
#include <boost/filesystem.hpp>
#include <algorithm>

namespace bfs = boost::filesystem;

CGame::CGame(const Settings& settings) : window_(settings.video), dragScrolling_(settings.dragScrolling) {}

CGame::~CGame() = default;

int CGame::Execute()
{
    if(!Init())
        return -1;

    while(isRunning_)
    {
        if(isMapCursorFrozen())
            window_.repeatCursorPos();

        // Every input can change the picture, so draw it at once
        SDL_Event event;
        if(SDL_WaitEventTimeout(&event, getTimeUntilNextFrame()))
        {
            do
            {
                EventHandling(event);
                removeClosedWindows();
            } while(SDL_PollEvent(&event));
        }

        autosave();
        Render();
        limitFrameRate();
    }

    // The window may have been resized or maximized since they were stored
    saveSettings(getSettingsFilepath(), getSettings());
    return 0;
}

void CGame::quit()
{
    isRunning_ = false;
}

int CGame::getTimeUntilNextFrame() const
{
    // A held tool changes the map without further input
    if(map_ && map_->isModifying())
        return 0;
    // Often enough for the trees, which are the fastest animations. Without a map, only the cursor in text fields
    // blinks
    return map_ ? 50 : 250;
}

void CGame::limitFrameRate()
{
    // Some systems ignore VSync or don't support it
    constexpr unsigned minFrameDuration = 1000 / 60;
    const unsigned duration = SDL_GetTicks() - lastFrameTime_;
    if(duration < minFrameDuration)
        SDL_Delay(minFrameDuration - duration);
    lastFrameTime_ = SDL_GetTicks();
}

void CGame::openMap(MapData map, const bfs::path& filepath)
{
    closeWindows();
    map_ = std::make_unique<CMap>(*this, std::move(map), filepath);
    showMenu(nullptr);
    const std::vector<unsigned>& players = map_->getPlayersWithRemovedHQs();
    if(!players.empty())
    {
        showMessage("HQs removed!", FontColor::Yellow,
                    {"More than one HQ for player " + getPlayerList(players), "Only the last one was kept"});
    }
}

void CGame::openMapFile(const bfs::path& filepath)
{
    if(std::optional<MapData> map = loadMapFile(filepath))
        openMap(std::move(*map), filepath);
    else
        showMessage("Loading failed!", FontColor::BrightRed);
}

void CGame::confirmDiscardMap(std::function<void()> onDiscard)
{
    if(!map_ || !map_->hasUnsavedChanges())
        onDiscard();
    else
    {
        if(CWindow* oldQuestion = findWindow(WindowId::Confirm))
            oldQuestion->close();
        addWindow(std::make_unique<ConfirmWindow>(*this, "Discard all changes?", std::move(onDiscard)));
    }
}

void CGame::closeMap()
{
    closeWindows();
    map_.reset();
    showMenu(std::make_unique<MainMenu>(*this));
}

void CGame::saveMap(const bfs::path& filepath)
{
    const MapSaveResult result = saveMapFile(filepath, map_->getMap());
    if(!result.success)
    {
        showMessage("Saving failed!", FontColor::BrightRed);
        return;
    }
    map_->setFilepath(filepath);
    map_->setSaved();
    showMessage("Map saved!", FontColor::Green, result.problems);
}

void CGame::quickSave()
{
    const bfs::path filepath = global::userMapsPath / "quicksave.swd";
    if(!saveMapFile(filepath, map_->getMap()).success)
        showMessage("Saving failed!", FontColor::BrightRed);
    // The file of the map still contains the old state, unless it is the quicksave
    else if(map_->getFilepath() == filepath)
        map_->setSaved();
}

void CGame::onLandscapeChanged()
{
    for(const auto& window : windows_)
    {
        if(!window->isClosed())
            window->onLandscapeChanged();
    }
}

void CGame::autosave()
{
    constexpr unsigned interval = 5 * 60 * 1000;
    const unsigned time = SDL_GetTicks();
    if(!map_ || !map_->wasChangedSinceAutosave())
        lastAutosaveTime_ = time;
    else if(time - lastAutosaveTime_ >= interval && !map_->isModifying())
    {
        // If it fails, there is no message as it would interrupt the user each time
        saveMapFile(global::userMapsPath / "autosave.swd", map_->getMap());
        map_->setAutosaved();
    }
}

void CGame::showMenu(std::unique_ptr<CMenu> menu)
{
    if(menu_)
        oldMenus_.push_back(std::move(menu_));
    menu_ = std::move(menu);
}

void CGame::showMessage(const std::string& text, FontColor color, const std::vector<std::string>& details)
{
    if(CWindow* oldMessage = findWindow(WindowId::Message))
        oldMessage->close();
    addWindow(std::make_unique<MessageWindow>(*this, text, color, details));
}

CWindow* CGame::findWindow(WindowId id) const
{
    const auto it =
      helpers::findIf(windows_, [id](const auto& window) { return window->getId() == id && !window->isClosed(); });
    return it == windows_.end() ? nullptr : it->get();
}

CWindow* CGame::getWindowAt(Position pos) const
{
    const auto it = std::find_if(windows_.rbegin(), windows_.rend(), [pos](const auto& window) {
        return !window->isClosed() && isPointInRect(pos, window->getRect());
    });
    return it == windows_.rend() ? nullptr : it->get();
}

CWindow* CGame::getWindowWithTextfield() const
{
    const auto it = helpers::findIf(windows_, [](const auto& window) {
        return window->isActive() && !window->isClosed() && window->hasActiveTextfield();
    });
    return it == windows_.end() ? nullptr : it->get();
}

void CGame::addWindow(std::unique_ptr<CWindow> window)
{
    const auto pos = windowPositions_.find(window->getId());
    if(pos != windowPositions_.end())
        window->setPos(pos->second);
    windows_.push_back(std::move(window));
    activateWindow(*windows_.back());
}

void CGame::activateWindow(const CWindow& window)
{
    deactivateWindows();
    const auto it = helpers::findIf(windows_, [&window](const auto& other) { return other.get() == &window; });
    std::rotate(it, it + 1, windows_.end());
    windows_.back()->setActive(true);
}

void CGame::deactivateWindows()
{
    for(const auto& window : windows_)
        window->setActive(false);
}

void CGame::closeWindows()
{
    for(const auto& window : windows_)
        window->close();
}

void CGame::removeClosedWindows()
{
    oldMenus_.clear();
    const bool wasActiveClosed =
      helpers::containsIf(windows_, [](const auto& window) { return window->isActive() && window->isClosed(); });
    for(const auto& window : windows_)
    {
        if(!window->isClosed())
            continue;
        if(window->wasMovedByUser())
            windowPositions_[window->getId()] = window->getRect().getOrigin();
        if(pressedWindow_ == window.get())
            pressedWindow_ = nullptr;
        if(hoveredWindow_ == window.get())
            hoveredWindow_ = nullptr;
    }
    const size_t oldNumWindows = windows_.size();
    helpers::eraseIf(windows_, [](const auto& window) { return window->isClosed(); });
    // The map gets no mouse movements while the cursor is over a window, so the cursor may be at another point now
    if(map_ && windows_.size() != oldNumWindows)
        map_->updateCursorPoint(cursor_.pos);
    if(wasActiveClosed && !windows_.empty())
        windows_.back()->setActive(true);
}

void CGame::changeSettings(const Settings& settings)
{
    dragScrolling_ = settings.dragScrolling;
    window_.changeSettings(settings.video);
    saveSettings(getSettingsFilepath(), getSettings());
    onScreenChanged();
}

void CGame::onScreenChanged()
{
    // The cursor stays in place, but gets another position in the view
    if(!isMapCursorFrozen())
        cursor_.pos = window_.getCursorPos();
    // Keep the windows on the screen
    for(const auto& window : windows_)
        window->setPos(window->getRect().getOrigin());
    if(menu_)
        menu_->onScreenChanged();
}
