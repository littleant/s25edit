// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "OptionsMenu.h"
#include "CGame.h"
#include "CIO/CButton.h"
#include "CIO/CDropDown.h"
#include "MainMenu.h"
#include "helpers/containerUtils.h"
#include <algorithm>
#include <string>

OptionsMenu::OptionsMenu(CGame& game) : OptionsMenu(game, game.getSettings()) {}

OptionsMenu::OptionsMenu(CGame& game, const Settings& newSettings)
    : CMenu(game, SPLASHSCREEN_SUBMENU3), wasFullscreen_(game.getSettings().video.isFullscreen),
      newSettings_(newSettings), guiScales_({0, 100, 125, 150, 200, 250, 300, 400})
{
    const int middle = static_cast<int>(game.getScreenSize().x) / 2;
    addText("Options", Position(middle - 20, 10), FontSize::Large);

    constexpr Extent dropDownSize(140, 20);
    constexpr Position labelOffset(0, -20);
    const Position columnOffset(dropDownSize.x + 20, 0);
    const Position guiScalePos(middle - static_cast<int>(dropDownSize.x) / 2, 110);
    const Position modePos = guiScalePos - columnOffset;
    const Position scrollingPos = guiScalePos + columnOffset;

    addText("Display mode", modePos + labelOffset, FontSize::Medium);
    const auto selectMode = [this](unsigned index) noexcept { newSettings_.video.isFullscreen = index == 1; };
    addDropDown(modePos, dropDownSize, selectMode)
      .setItems({"Window", "Fullscreen"}, newSettings_.video.isFullscreen ? 1 : 0);

    addText("GUI scale", guiScalePos + labelOffset, FontSize::Medium);
    const unsigned guiScale = newSettings_.video.guiScalePercent;
    // Any other scale can be set in the settings file
    if(!helpers::contains(guiScales_, guiScale))
        guiScales_.insert(std::lower_bound(guiScales_.begin(), guiScales_.end(), guiScale), guiScale);
    std::vector<std::string> guiScaleTexts;
    for(const unsigned percent : guiScales_)
        guiScaleTexts.push_back(percent == 0 ? "Auto" : std::to_string(percent) + "%");
    const auto selectGuiScale = [this](unsigned index) noexcept {
        newSettings_.video.guiScalePercent = guiScales_[index];
    };
    addDropDown(guiScalePos, dropDownSize, selectGuiScale)
      .setItems(std::move(guiScaleTexts), helpers::indexOf(guiScales_, guiScale));

    addText("Map scrolling", scrollingPos + labelOffset, FontSize::Medium);
    const auto selectScrolling = [this](unsigned index) noexcept { newSettings_.dragScrolling = index == 1; };
    addDropDown(scrollingPos, dropDownSize, selectScrolling)
      .setItems({"Fixed cursor", "Drag map"}, newSettings_.dragScrolling ? 1 : 0);

    const auto save = [this] {
        getGame().changeSettings(newSettings_.video.isFullscreen, newSettings_.video.guiScalePercent,
                                 newSettings_.dragScrolling);
    };
    addButton(save, Position(middle - 100, 430), Extent(200, 20), BUTTON_GREEN2, "Save");
    addButton([&game] { game.showMenu(std::make_unique<MainMenu>(game)); }, Position(middle - 100, 460),
              Extent(200, 20), BUTTON_RED1, "Back");
}

void OptionsMenu::onScreenChanged()
{
    // Keep what the user selected, unless the mode was changed outside the menu, e.g. with Alt+Enter
    const bool isFullscreen = getGame().getSettings().video.isFullscreen;
    if(isFullscreen != wasFullscreen_)
        newSettings_.video.isFullscreen = isFullscreen;
    getGame().showMenu(std::unique_ptr<OptionsMenu>(new OptionsMenu(getGame(), newSettings_)));
}
