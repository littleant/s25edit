// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Settings.h"
#include "RttrConfig.h"
#include "ViewScale.h"
#include "s25util/StringConversion.h"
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

/// Return the default value for invalid numbers, as the user can edit the file
int getInt(const ArchivItem_Ini& ini, const std::string& name, int defaultValue)
{
    return s25util::fromStringClassicDef(ini.getValue(name, std::string()), defaultValue);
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
        const int width = getInt(*ini, "width", 0);
        const int height = getInt(*ini, "height", 0);
        if(width > 0 && height > 0)
            video.windowSize = Extent(width, height);
        video.isMaximized = getInt(*ini, "maximized", video.isMaximized) != 0;
        video.isFullscreen = getInt(*ini, "fullscreen", video.isFullscreen) != 0;
        const int fullscreenWidth = getInt(*ini, "fullscreen_width", 0);
        const int fullscreenHeight = getInt(*ini, "fullscreen_height", 0);
        if(fullscreenWidth > 0 && fullscreenHeight > 0)
            video.fullscreenResolution = Extent(fullscreenWidth, fullscreenHeight);
        const int guiScale = getInt(*ini, "gui_scale", 0);
        if(guiScale >= static_cast<int>(MIN_GUI_SCALE_PERCENT))
            video.guiScalePercent = guiScale;
        settings.dragScrolling = getInt(*ini, "drag_scrolling", settings.dragScrolling) != 0;
    }
    return settings;
}

void saveSettings(const bfs::path& filepath, const Settings& settings)
{
    const VideoSettings& video = settings.video;
    auto ini = std::make_unique<ArchivItem_Ini>(sectionName);
    ini->setValue("width", static_cast<int>(video.windowSize.x));
    ini->setValue("height", static_cast<int>(video.windowSize.y));
    ini->setValue("maximized", static_cast<int>(video.isMaximized));
    ini->setValue("fullscreen", static_cast<int>(video.isFullscreen));
    const Extent fullscreenResolution = video.fullscreenResolution.value_or(Extent(0, 0));
    ini->setValue("fullscreen_width", static_cast<int>(fullscreenResolution.x));
    ini->setValue("fullscreen_height", static_cast<int>(fullscreenResolution.y));
    ini->setValue("gui_scale", static_cast<int>(video.guiScalePercent));
    ini->setValue("drag_scrolling", static_cast<int>(settings.dragScrolling));
    libsiedler2::Archiv archiv;
    archiv.push(std::move(ini));

    // The user data directory does not exist if RTTR was never started
    boost::system::error_code ec;
    bfs::create_directories(filepath.parent_path(), ec);
    if(ec)
    {
        std::cerr << "Could not create directory " << filepath.parent_path() << ": " << ec.message() << "\n";
        return;
    }
    if(const int result = libsiedler2::write(filepath, archiv))
        std::cerr << "Could not save settings to " << filepath << ": " << libsiedler2::getErrorString(result) << "\n";
}
