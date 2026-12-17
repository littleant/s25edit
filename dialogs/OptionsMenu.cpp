// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "OptionsMenu.h"
#include "CGame.h"
#include "CIO/CButton.h"
#include "CIO/CSelectBox.h"
#include "MainMenu.h"
#include "helpers/format.hpp"
#include <numeric>
#include <set>

namespace {
std::string getDragScrollingText(const CGame& game)
{
    return game.dragScrolling ? "Scrolling: Drag map" : "Scrolling: Fixed cursor";
}

/// Return the conventional aspect ratio
std::pair<int, int> getAspectRatio(int width, int height)
{
    if(width == 1360 && height == 1024)
        return {4, 3};
    if((width == 1360 || width == 1366) && height == 768)
        return {16, 9};
    const int divisor = std::gcd(width, height);
    const std::pair<int, int> ratio(width / divisor, height / divisor);
    if(ratio == std::pair(8, 5))
        return {16, 10};
    if(ratio == std::pair(5, 3))
        return {15, 9};
    return ratio;
}
} // namespace

OptionsMenu::OptionsMenu(CGame& game)
    : CMenu(game, SPLASHSCREEN_SUBMENU3),
      dragScrollingButton_(addButton([this] { toggleDragScrolling(); },
                                     Position(static_cast<int>(game.getScreenSize().x) / 2 - 100, 410), Extent(200, 20),
                                     BUTTON_RED1, getDragScrollingText(game)))
{
    const int middle = static_cast<int>(game.getScreenSize().x) / 2;
    addText("Options", Position(middle - 20, 10), FontSize::Large);
    // helpers::format would add separators for thousands
    addText("Game Resolution: " + std::to_string(game.GameResolution.x) + "*" + std::to_string(game.GameResolution.y)
              + " / " + (game.fullscreen ? "Fullscreen" : "Window"),
            Position(middle - 110, 50), FontSize::Medium);
    addResolutions(addSelectBox(Position(middle - 100, 70), Extent(200, 300), FontSize::Medium, BUTTON_GREY_DARK));
    const auto toggleFullscreen = [this] {
        getGame().fullscreen = !getGame().fullscreen;
        applyScreenSettings();
    };
    addButton(toggleFullscreen, Position(middle - 100, 380), Extent(200, 20), BUTTON_RED1,
              game.fullscreen ? "WINDOW" : "FULLSCREEN");
    addButton([&game] { game.showMenu(std::make_unique<MainMenu>(game)); }, Position(middle - 100, 440),
              Extent(200, 20), BUTTON_RED1, "back");
}

void OptionsMenu::addResolutions(CSelectBox& list)
{
    std::set<std::pair<int, int>> resolutions;
    const int numDisplays = SDL_GetNumVideoDisplays();
    for(int display = 0; display < numDisplays; display++)
    {
        const int numModes = SDL_GetNumDisplayModes(display);
        for(int i = 0; i < numModes; i++)
        {
            SDL_DisplayMode mode;
            if(SDL_GetDisplayMode(display, i, &mode) == 0)
                resolutions.emplace(mode.w, mode.h);
        }
    }
    for(const auto& resolution : resolutions)
    {
        const auto [width, height] = resolution;
        // The menus don't fit on smaller screens
        if(width < 800 && height < 600)
            continue;
        std::string text = std::to_string(width) + "x" + std::to_string(height);
        // All texts get the same length, so that the ratios are below each other
        constexpr size_t maxLength = 9;
        text.resize(std::max(text.size(), maxLength), ' ');
        const auto ratio = getAspectRatio(width, height);
        text += helpers::format(" (%d:%d)", ratio.first, ratio.second);
        list.addOption(text, [this, resolution] {
            getGame().GameResolution = Extent(resolution.first, resolution.second);
            applyScreenSettings();
        });
    }
}

void OptionsMenu::applyScreenSettings()
{
    CGame& game = getGame();
    game.ApplyWindowChanges();
    game.SaveSettings();
    // The positions depend on the resolution
    game.showMenu(std::make_unique<OptionsMenu>(game));
}

void OptionsMenu::toggleDragScrolling()
{
    CGame& game = getGame();
    game.dragScrolling = !game.dragScrolling;
    game.SaveSettings();
    dragScrollingButton_.setText(getDragScrollingText(game));
}
