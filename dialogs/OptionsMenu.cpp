// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "OptionsMenu.h"
#include "CGame.h"
#include "CIO/CButton.h"
#include "CIO/CDropDown.h"
#include "CIO/CFont.h"
#include "MainMenu.h"
#include "helpers/containerUtils.h"
#include "helpers/mathFuncs.h"
#include <algorithm>
#include <numeric>
#include <optional>
#include <string>
#include <tuple>

namespace {
constexpr int dropDownY = 110;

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
    if(ratio == std::pair(64, 27) || ratio == std::pair(43, 18))
        return {21, 9};
    return ratio;
}

std::string getResolutionText(Extent pixels)
{
    // helpers::format would add separators for thousands
    std::string text = std::to_string(pixels.x) + "x" + std::to_string(pixels.y);
    const auto [width, height] = getAspectRatio(static_cast<int>(pixels.x), static_cast<int>(pixels.y));
    // The ratios of windows resized by the user are usually meaningless
    if(width > 32 || height > 32)
        return text;
    // All texts get the same length, so that the ratios are below each other
    constexpr size_t maxLength = 9;
    text.resize(std::max(text.size(), maxLength), ' ');
    return text + " (" + std::to_string(width) + ":" + std::to_string(height) + ")";
}

std::vector<Extent> getDisplayModes(int displayIndex)
{
    std::vector<Extent> result;
    const int numModes = SDL_GetNumDisplayModes(displayIndex);
    for(int i = 0; i < numModes; i++)
    {
        SDL_DisplayMode mode;
        // The menus don't fit on smaller screens
        if(SDL_GetDisplayMode(displayIndex, i, &mode) == 0 && mode.w >= 800 && mode.h >= 600)
            result.emplace_back(mode.w, mode.h);
    }
    return result;
}

/// Sort the resolutions and keep the first of those with the same size
template<class T_Resolution>
void sortUnique(std::vector<T_Resolution>& resolutions)
{
    std::stable_sort(resolutions.begin(), resolutions.end(), [](const auto& lhs, const auto& rhs) {
        return std::tie(lhs.size.x, lhs.size.y) < std::tie(rhs.size.x, rhs.size.y);
    });
    resolutions.erase(std::unique(resolutions.begin(), resolutions.end(),
                                  [](const auto& lhs, const auto& rhs) { return lhs.size == rhs.size; }),
                      resolutions.end());
}

template<class T_Container, class T_Predicate>
std::optional<unsigned> findIndex(const T_Container& container, const T_Predicate& predicate)
{
    const auto it = helpers::findIf(container, predicate);
    return it == container.end() ? std::nullopt : std::make_optional<unsigned>(it - container.begin());
}

Position getDropDownPos(const CGame& game, int offset)
{
    return {static_cast<int>(game.getScreenSize().x) / 2 + offset, dropDownY};
}
} // namespace

OptionsMenu::OptionsMenu(CGame& game) : OptionsMenu(game, game.getSettings()) {}

OptionsMenu::OptionsMenu(CGame& game, const Settings& newSettings)
    : CMenu(game, SPLASHSCREEN_SUBMENU3), oldSettings_(game.getSettings()), newSettings_(newSettings),
      resolutionText_(addText("", getDropDownPos(game, -180) - Position(0, 20), FontSize::Medium)),
      resolutions_(addDropDown(getDropDownPos(game, -180), Extent(200, 20),
                               [this](unsigned index) { selectResolution(shownResolutions_[index].size); })),
      guiScales_(addDropDown(getDropDownPos(game, 40), Extent(140, 20), [this](unsigned index) noexcept {
          newSettings_.video.guiScalePercent = shownGuiScales_[index];
      }))
{
    const int middle = static_cast<int>(game.getScreenSize().x) / 2;
    addText("Options", Position(middle - 20, 10), FontSize::Large);

    const Position modePos = getDropDownPos(game, -340);
    addText("Mode", modePos - Position(0, 20), FontSize::Medium);
    CDropDown& modes = addDropDown(modePos, Extent(140, 20), [this](unsigned index) { selectMode(index == 1); });
    modes.setItems({"Window", "Fullscreen"}, newSettings_.video.isFullscreen ? 1 : 0);

    addText("GUI scale", getDropDownPos(game, 40) - Position(0, 20), FontSize::Medium);

    const Position scrollingPos = getDropDownPos(game, 200);
    addText("Scrolling", scrollingPos - Position(0, 20), FontSize::Medium);
    const auto selectScrolling = [this](unsigned index) noexcept { newSettings_.dragScrolling = index == 1; };
    addDropDown(scrollingPos, Extent(140, 20), selectScrolling)
      .setItems({"Fixed cursor", "Drag map"}, newSettings_.dragScrolling ? 1 : 0);

    addButton(
      [this] {
          // The window can get another size than selected, which the options show then
          oldSettings_ = newSettings_;
          getGame().changeSettings(newSettings_);
      },
      Position(middle - 100, 430), Extent(200, 20), BUTTON_GREEN2, "Save");
    addButton([&game] { game.showMenu(std::make_unique<MainMenu>(game)); }, Position(middle - 100, 460),
              Extent(200, 20), BUTTON_RED1, "Back");

    updateResolutions();
    updateGuiScales();
}

void OptionsMenu::onScreenChanged()
{
    // Keep what the user selected, unless it was changed by resizing the window or with Alt+Enter
    Settings settings = newSettings_;
    const Settings current = getGame().getSettings();
    if(current.video.windowSize != oldSettings_.video.windowSize)
        settings.video.windowSize = current.video.windowSize;
    if(current.video.isFullscreen != oldSettings_.video.isFullscreen)
        settings.video.isFullscreen = current.video.isFullscreen;
    getGame().showMenu(std::unique_ptr<OptionsMenu>(new OptionsMenu(getGame(), settings)));
}

std::vector<OptionsMenu::Resolution> OptionsMenu::getWindowSizes() const
{
    const MainWindow& window = getGame().getWindow();
    const float pixelDensity = window.getPixelDensity();
    const auto scaleSize = [](Extent size, float factor) {
        return Extent(helpers::iround<unsigned>(size.x * factor), helpers::iround<unsigned>(size.y * factor));
    };
    std::vector<Resolution> result;
    const int numDisplays = SDL_GetNumVideoDisplays();
    for(int display = 0; display < numDisplays; display++)
    {
        for(const Extent pixels : getDisplayModes(display))
            result.push_back({scaleSize(pixels, 1 / pixelDensity), pixels});
    }
    for(const Extent size : {newSettings_.video.windowSize, window.getDesktopSize()})
        result.push_back({size, scaleSize(size, pixelDensity)});
    sortUnique(result);
    return result;
}

std::vector<OptionsMenu::Resolution> OptionsMenu::getFullscreenResolutions() const
{
    std::vector<Resolution> result;
    for(const Extent size : getDisplayModes(getGame().getWindow().getDisplayIndex()))
        result.push_back({size, size});
    sortUnique(result);
    return result;
}

void OptionsMenu::selectMode(bool isFullscreen)
{
    newSettings_.video.isFullscreen = isFullscreen;
    updateResolutions();
    updateGuiScales();
}

void OptionsMenu::selectResolution(Extent size)
{
    VideoSettings& video = newSettings_.video;
    (video.isFullscreen ? video.fullscreenResolution : video.windowSize) = size;
    updateGuiScales();
}

void OptionsMenu::updateResolutions()
{
    const VideoSettings& video = newSettings_.video;
    resolutionText_.setText(video.isFullscreen ? "Fullscreen resolution" : "Window size");
    shownResolutions_ = video.isFullscreen ? getFullscreenResolutions() : getWindowSizes();
    const Extent selectedSize = video.isFullscreen ? video.fullscreenResolution : video.windowSize;

    std::vector<std::string> texts;
    for(const Resolution& resolution : shownResolutions_)
        texts.push_back(getResolutionText(resolution.pixels));
    resolutions_.setItems(std::move(texts), findIndex(shownResolutions_, [selectedSize](const Resolution& resolution) {
                              return resolution.size == selectedSize;
                          }));
}

void OptionsMenu::updateGuiScales()
{
    // The possible scales depend on the size
    const GuiScaleRange range = getGame().getWindow().getGuiScaleRange(newSettings_.video);
    shownGuiScales_ = {0};
    std::vector<std::string> texts = {"Auto (" + std::to_string(range.recommended) + "%)"};
    for(unsigned percent = range.min; percent <= range.max; percent += 10)
    {
        shownGuiScales_.push_back(percent);
        texts.push_back(std::to_string(percent) + "%");
    }
    // A larger scale than the window allows becomes the largest one in the list
    unsigned& guiScale = newSettings_.video.guiScalePercent;
    guiScale = std::min(guiScale, shownGuiScales_.back());
    guiScales_.setItems(std::move(texts),
                        findIndex(shownGuiScales_, [guiScale](unsigned percent) { return percent == guiScale; }));
}
