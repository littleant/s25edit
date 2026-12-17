// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Settings.h"
#include "RttrConfig.h"
#include <libsiedler2/Archiv.h>
#include <libsiedler2/ArchivItem_Ini.h>
#include <libsiedler2/ErrorCodes.h>
#include <libsiedler2/libsiedler2.h>
#include <boost/filesystem.hpp>
#include <iostream>
#include <string>

namespace bfs = boost::filesystem;
using libsiedler2::ArchivItem_Ini;

// The sections, names and values are the same as in the settings of the game
namespace {
constexpr int DISPLAY_MODE_WINDOW = 0;
constexpr int DISPLAY_MODE_FULLSCREEN = 1;
constexpr int SCROLL_WITH_FIXED_CURSOR = 1;
constexpr int SCROLL_BY_DRAGGING = 2;

void readSize(const ArchivItem_Ini& ini, const std::string& widthName, const std::string& heightName, Extent& size)
{
    const int width = ini.getValue(widthName, 0);
    const int height = ini.getValue(heightName, 0);
    if(width > 0 && height > 0)
        size = Extent(width, height);
}

ArchivItem_Ini& addSection(libsiedler2::Archiv& archiv, const std::string& name)
{
    auto section = std::make_unique<ArchivItem_Ini>(name);
    ArchivItem_Ini& result = *section;
    archiv.push(std::move(section));
    return result;
}
} // namespace

bfs::path getSettingsFilepath()
{
    return RTTRCONFIG.expandPath("<RTTR_USERDATA>/s25edit.ini");
}

Settings loadSettings(const bfs::path& filepath)
{
    Settings settings;
    VideoSettings& video = settings.video;
    libsiedler2::Archiv archiv;
    if(libsiedler2::load(filepath, archiv) != 0)
        return settings;

    // Older versions used only this section
    if(const auto* ini = dynamic_cast<const ArchivItem_Ini*>(archiv.find("editor")))
    {
        readSize(*ini, "width", "height", video.windowSize);
        video.isFullscreen = ini->getValue("fullscreen", video.isFullscreen);
        settings.dragScrolling = ini->getValue("drag_scrolling", settings.dragScrolling);
    }
    if(const auto* ini = dynamic_cast<const ArchivItem_Ini*>(archiv.find("video")))
    {
        readSize(*ini, "windowed_width", "windowed_height", video.windowSize);
        readSize(*ini, "fullscreen_width", "fullscreen_height", video.fullscreenResolution);
        video.isFullscreen = ini->getValue("displayMode", DISPLAY_MODE_WINDOW) == DISPLAY_MODE_FULLSCREEN;
        video.guiScalePercent = std::max(0, ini->getValue("gui_scale", 0));
    }
    if(const auto* ini = dynamic_cast<const ArchivItem_Ini*>(archiv.find("interface")))
        settings.dragScrolling = ini->getValue("map_scroll_mode", SCROLL_WITH_FIXED_CURSOR) == SCROLL_BY_DRAGGING;
    return settings;
}

void saveSettings(const bfs::path& filepath, const Settings& settings)
{
    libsiedler2::Archiv archiv;
    const VideoSettings& video = settings.video;
    ArchivItem_Ini& iniVideo = addSection(archiv, "video");
    iniVideo.setValue("fullscreen_width", static_cast<int>(video.fullscreenResolution.x));
    iniVideo.setValue("fullscreen_height", static_cast<int>(video.fullscreenResolution.y));
    iniVideo.setValue("windowed_width", static_cast<int>(video.windowSize.x));
    iniVideo.setValue("windowed_height", static_cast<int>(video.windowSize.y));
    iniVideo.setValue("displayMode", video.isFullscreen ? DISPLAY_MODE_FULLSCREEN : DISPLAY_MODE_WINDOW);
    iniVideo.setValue("gui_scale", static_cast<int>(video.guiScalePercent));
    ArchivItem_Ini& iniInterface = addSection(archiv, "interface");
    iniInterface.setValue("map_scroll_mode", settings.dragScrolling ? SCROLL_BY_DRAGGING : SCROLL_WITH_FIXED_CURSOR);

    // The user data directory does not exist if the game was never started
    boost::system::error_code ec;
    bfs::create_directories(filepath.parent_path(), ec);
    if(ec)
    {
        std::cerr << "Could not create directory " << filepath.parent_path() << ": " << ec.message() << std::endl;
        return;
    }
    if(const int result = libsiedler2::write(filepath, archiv))
    {
        std::cerr << "Could not save settings to " << filepath << ": " << libsiedler2::getErrorString(result)
                  << std::endl;
    }
}
