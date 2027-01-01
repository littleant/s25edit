// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CIO/CMenu.h"
#include "Settings.h"
#include <optional>
#include <vector>

/// The settings are used when the user clicks on "Save"
class OptionsMenu final : public CMenu
{
public:
    explicit OptionsMenu(CGame& game);

    void onScreenChanged() override;

private:
    /// @param newSettings Settings that aren't saved yet
    OptionsMenu(CGame& game, const Settings& newSettings);

    /// Whether the window was fullscreen when the menu was created
    bool wasFullscreen_;
    Settings newSettings_;
    /// Empty for the resolution of the desktop
    std::vector<std::optional<Extent>> resolutions_;
    std::vector<unsigned> guiScales_;
};
