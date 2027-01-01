// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "OptionsMenu.h"
#include "CGame.h"
#include "CIO/CDropDown.h"
#include "MainMenu.h"
#include "helpers/containerUtils.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
#include <string_view>
#include <utility>

namespace {
/// Return e.g. "1920x1080 (16:9)". The aspect ratio is left out if it isn't close to a common one
std::string getResolutionText(Extent resolution)
{
    constexpr std::array commonRatios{Extent(5, 4),  Extent(4, 3),  Extent(3, 2),  Extent(16, 10),
                                      Extent(15, 9), Extent(16, 9), Extent(21, 9), Extent(32, 9)};
    // Many displays only roughly have the aspect ratio they are sold with, e.g. 3440x1440 and 3840x1600 as 21:9
    constexpr double maxDeviation = 0.03;

    std::optional<Extent> closestRatio;
    double smallestDeviation = maxDeviation;
    for(const Extent ratio : commonRatios)
    {
        const double idealWidth = static_cast<double>(resolution.y) * ratio.x / ratio.y;
        const double deviation = std::abs(resolution.x / idealWidth - 1);
        if(deviation < smallestDeviation)
        {
            closestRatio = ratio;
            smallestDeviation = deviation;
        }
    }

    std::string text = std::to_string(resolution.x) + "x" + std::to_string(resolution.y);
    if(!closestRatio)
        return text;
    // Align the aspect ratios
    constexpr size_t alignedLength = std::string_view("1234x5678").size();
    text.resize(std::max(text.size(), alignedLength), ' ');
    return text + " (" + std::to_string(closestRatio->x) + ":" + std::to_string(closestRatio->y) + ")";
}
} // namespace

OptionsMenu::OptionsMenu(CGame& game) : OptionsMenu(game, game.getSettings()) {}

OptionsMenu::OptionsMenu(CGame& game, const Settings& newSettings)
    : CMenu(game, SPLASHSCREEN_SUBMENU3), wasFullscreen_(game.getSettings().video.isFullscreen),
      newSettings_(newSettings), resolutions_({std::nullopt}), guiScales_({0, 100, 125, 150, 200, 250, 300, 400})
{
    const int middle = static_cast<int>(game.getScreenSize().x) / 2;
    addText("Options", Position(middle, 10), FontSize::Large, FontColor::Yellow, FontAlign::Middle);

    // Wide enough for the texts, but together they must fit into the smallest window
    constexpr int modeWidth = 120, resolutionWidth = 170, guiScaleWidth = 120, scrollingWidth = 140;
    constexpr int gap = 20;
    constexpr int totalWidth = modeWidth + resolutionWidth + guiScaleWidth + scrollingWidth + 3 * gap;
    const int modeX = middle - totalWidth / 2;
    const int resolutionX = modeX + modeWidth + gap;
    const int guiScaleX = resolutionX + resolutionWidth + gap;
    const int scrollingX = guiScaleX + guiScaleWidth + gap;
    constexpr int labelY = 90, dropDownY = 110, dropDownHeight = 20;
    const VideoSettings& video = newSettings_.video;

    addText("Display mode", Position(modeX, labelY), FontSize::Medium);
    const auto selectMode = [this](unsigned index) noexcept { newSettings_.video.isFullscreen = index == 1; };
    addDropDown(Position(modeX, dropDownY), Extent(modeWidth, dropDownHeight), selectMode)
      .setItems({"Window", "Fullscreen"}, video.isFullscreen ? 1 : 0);

    addText("Fullscreen resolution", Position(resolutionX, labelY), FontSize::Medium);
    for(const Extent resolution : game.getWindow().getFullscreenResolutions())
        resolutions_.push_back(resolution);
    // The stored resolution remains selectable, even if the current display doesn't support it
    if(!helpers::contains(resolutions_, video.fullscreenResolution))
        resolutions_.push_back(video.fullscreenResolution);
    std::vector<std::string> resolutionTexts;
    for(const std::optional<Extent>& resolution : resolutions_)
        resolutionTexts.push_back(resolution ? getResolutionText(*resolution) : "Desktop");
    const auto selectResolution = [this](unsigned index) noexcept {
        newSettings_.video.fullscreenResolution = resolutions_[index];
    };
    addDropDown(Position(resolutionX, dropDownY), Extent(resolutionWidth, dropDownHeight), selectResolution)
      .setItems(std::move(resolutionTexts), helpers::indexOf(resolutions_, video.fullscreenResolution));

    addText("GUI scale", Position(guiScaleX, labelY), FontSize::Medium);
    // Any other scale can be set in the settings file
    if(!helpers::contains(guiScales_, video.guiScalePercent))
    {
        guiScales_.insert(std::lower_bound(guiScales_.begin(), guiScales_.end(), video.guiScalePercent),
                          video.guiScalePercent);
    }
    std::vector<std::string> guiScaleTexts;
    for(const unsigned percent : guiScales_)
        guiScaleTexts.push_back(percent == 0 ? "Auto" : std::to_string(percent) + "%");
    const auto selectGuiScale = [this](unsigned index) noexcept {
        newSettings_.video.guiScalePercent = guiScales_[index];
    };
    addDropDown(Position(guiScaleX, dropDownY), Extent(guiScaleWidth, dropDownHeight), selectGuiScale)
      .setItems(std::move(guiScaleTexts), helpers::indexOf(guiScales_, video.guiScalePercent));

    addText("Map scrolling", Position(scrollingX, labelY), FontSize::Medium);
    const auto selectScrolling = [this](unsigned index) noexcept { newSettings_.dragScrolling = index == 1; };
    addDropDown(Position(scrollingX, dropDownY), Extent(scrollingWidth, dropDownHeight), selectScrolling)
      .setItems({"Fixed cursor", "Drag map"}, newSettings_.dragScrolling ? 1 : 0);

    addButton([this] { getGame().changeSettings(newSettings_); }, Position(middle - 100, 430), Extent(200, 20),
              BUTTON_GREEN2, "Save");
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
