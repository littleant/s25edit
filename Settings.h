// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "defines.h"
#include <boost/filesystem/path.hpp>
#include <optional>

struct VideoSettings
{
    /// Size in points while the window is neither maximized nor fullscreen
    Extent windowSize = {1024, 768};
    bool isMaximized = false;
    bool isFullscreen = false;
    /// Empty for the resolution of the desktop
    std::optional<Extent> fullscreenResolution;
    /// 0 for the scaling of the display
    unsigned guiScalePercent = 0;
};

struct Settings
{
    VideoSettings video;
    /// Scroll the map by dragging it with the cursor instead of keeping the cursor in place
    bool dragScrolling = false;
};

boost::filesystem::path getSettingsFilepath();
/// Everything that isn't in the file gets its default value
Settings loadSettings(const boost::filesystem::path& filepath);
void saveSettings(const boost::filesystem::path& filepath, const Settings& settings);
