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

namespace {
constexpr auto sectionName = "editor";

void readSize(const ArchivItem_Ini& ini, const std::string& widthName, const std::string& heightName, Extent& size)
{
    const int width = ini.getValue(widthName, 0);
    const int height = ini.getValue(heightName, 0);
    if(width > 0 && height > 0)
        size = Extent(width, height);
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

    if(const auto* ini = dynamic_cast<const ArchivItem_Ini*>(archiv.find(sectionName)))
    {
        readSize(*ini, "width", "height", video.windowSize);
        readSize(*ini, "fullscreen_width", "fullscreen_height", video.fullscreenResolution);
        video.isFullscreen = ini->getValue("fullscreen", video.isFullscreen);
        video.guiScalePercent = std::max(0, ini->getValue("gui_scale", 0));
        settings.dragScrolling = ini->getValue("drag_scrolling", settings.dragScrolling);
    }
    return settings;
}

void saveSettings(const bfs::path& filepath, const Settings& settings)
{
    const VideoSettings& video = settings.video;
    auto ini = std::make_unique<ArchivItem_Ini>(sectionName);
    ini->setValue("width", static_cast<int>(video.windowSize.x));
    ini->setValue("height", static_cast<int>(video.windowSize.y));
    ini->setValue("fullscreen", static_cast<int>(video.isFullscreen));
    ini->setValue("fullscreen_width", static_cast<int>(video.fullscreenResolution.x));
    ini->setValue("fullscreen_height", static_cast<int>(video.fullscreenResolution.y));
    ini->setValue("gui_scale", static_cast<int>(video.guiScalePercent));
    ini->setValue("drag_scrolling", static_cast<int>(settings.dragScrolling));
    libsiedler2::Archiv archiv;
    archiv.push(std::move(ini));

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
