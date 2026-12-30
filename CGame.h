// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CIO/CWindow.h"
#include "MainWindow.h"
#include "Settings.h"
#include "defines.h"
#include <boost/filesystem/path.hpp>
#include <Point.h>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

class CMap;
class CMenu;
struct MapData;
struct MenuBarButton;

class CGame
{
public:
    explicit CGame(const Settings& settings);
    ~CGame();
    CGame(const CGame&) = delete;
    CGame& operator=(const CGame&) = delete;

    int Execute();
    /// Make Execute return
    void quit();

    Settings getSettings() const { return {window_.getSettings(), dragScrolling_}; }
    /// Use and store the settings. The size of the window is the one it has at the moment
    void changeSettings(bool isFullscreen, unsigned guiScalePercent, bool dragScrolling);
    const MainWindow& getWindow() const { return window_; }
    /// Size of the area in which everything is drawn
    Extent getScreenSize() const { return window_.getViewSize(); }
    void moveMouseCursor(Position pos) const { window_.moveCursor(pos); }

    /// The opened map or nullptr while the menu is shown
    CMap* getMap() const { return map_.get(); }
    /// Close the current map and all windows and show this one
    /// @param filepath Empty for a new map
    void openMap(MapData map, const boost::filesystem::path& filepath = {});
    void openMapFile(const boost::filesystem::path& filepath);
    /// Call the function if the map has no unsaved changes or the user doesn't need them
    void confirmDiscardMap(std::function<void()> onDiscard);
    /// Return to the main menu
    void closeMap();
    void saveMap(const boost::filesystem::path& filepath);
    void quickSave();
    /// Called when the opened map got another landscape
    void onLandscapeChanged();

    void showMenu(std::unique_ptr<CMenu> menu);
    /// Show a message to the user. It replaces an earlier one, which could be hidden behind other windows.
    /// @param details Further lines in a smaller font
    void showMessage(const std::string& text, FontColor color, const std::vector<std::string>& details = {});
    /// Bring the window to the front. Open it first if necessary
    /// @param args Arguments for the constructor of the window after the CGame reference
    template<class T_Window, class... T_Args>
    void showWindow(WindowId id, T_Args&&... args)
    {
        if(CWindow* window = findWindow(id))
        {
            activateWindow(*window);
            window->onActivate();
        } else
            addWindow(std::make_unique<T_Window>(*this, std::forward<T_Args>(args)...));
    }

private:
    bool Init();
    /// Adapt everything to the new size of the window or another display
    void onScreenChanged();

    void EventHandling(const SDL_Event& event);
    void onKeyDown(const SDL_KeyboardEvent& key);
    void onMouseMotion(SDL_MouseMotionEvent motion);
    void onMouseButtonDown(SDL_MouseButtonEvent button);
    void onMouseButtonUp(SDL_MouseButtonEvent button);
    void onMouseWheel(const SDL_MouseWheelEvent& wheel);
    void onWindowEvent(const SDL_WindowEvent& event);
    bool isMapCursorFrozen() const;
    /// The position of button events may differ slightly from the frozen cursor
    void useFrozenCursorPos(SDL_MouseButtonEvent& button) const;

    /// Return the window with this id if it is open
    CWindow* findWindow(WindowId id) const;
    CWindow* getWindowAt(Position pos) const;
    /// The active window, if the user is typing in one of its text fields
    CWindow* getWindowWithTextfield() const;
    void addWindow(std::unique_ptr<CWindow> window);
    /// Bring the window to the front and make it the only active one
    void activateWindow(const CWindow& window);
    void deactivateWindows();
    void closeWindows();
    /// Delete what was closed since the last call
    void removeClosedWindows();

    /// Maximum number of milliseconds to wait for an input before the picture is drawn again
    int getTimeUntilNextFrame() const;
    void limitFrameRate();
    /// Save a copy of a changed map regularly
    void autosave();
    void Render();

    MainWindow window_;
    bool dragScrolling_;
    bool isRunning_ = true;
    bool showLoadScreen_ = true;
    unsigned lastFrameTime_ = 0;
    unsigned lastAutosaveTime_ = 0;

    struct
    {
        Position pos = {0, 0};
        bool isClicked = false;
        bool isRightButton = false;
    } cursor_;

    /// Either a map or a menu is shown
    std::unique_ptr<CMap> map_;
    std::unique_ptr<CMenu> menu_;
    /// Menus that are no longer shown, but may still be handling the click that replaced them
    std::vector<std::unique_ptr<CMenu>> oldMenus_;
    /// The last one is on top
    std::vector<std::unique_ptr<CWindow>> windows_;
    /// Where the user moved the windows to
    std::map<WindowId, Position> windowPositions_;
    /// The window in which the left mouse button was pressed. It is used until the button is released, so windows can
    /// be moved and resized although the mouse leaves them.
    CWindow* pressedWindow_ = nullptr;
    CWindow* hoveredWindow_ = nullptr;
    /// The button at the edge of the screen on which the left mouse button was pressed. It is used when the mouse
    /// button is released on it, too
    const MenuBarButton* pressedBarButton_ = nullptr;
};
