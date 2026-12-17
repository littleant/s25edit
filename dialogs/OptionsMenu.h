// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CIO/CMenu.h"
#include "Settings.h"
#include <vector>

/// The settings are used when the user clicks on "Save"
class OptionsMenu final : public CMenu
{
public:
    explicit OptionsMenu(CGame& game);

    void onScreenChanged() override;

private:
    struct Resolution
    {
        /// In the units of MainWindow
        Extent size;
        /// Shown to the user
        Extent pixels;
    };

    /// @param newSettings Settings that aren't saved yet
    OptionsMenu(CGame& game, const Settings& newSettings);

    /// Sizes of all display modes, the current window and the desktop
    std::vector<Resolution> getWindowSizes() const;
    /// Display modes of the current display
    std::vector<Resolution> getFullscreenResolutions() const;

    void selectMode(bool isFullscreen);
    void selectResolution(Extent size);
    void updateResolutions();
    void updateGuiScales();

    Settings oldSettings_, newSettings_;
    CFont& resolutionText_;
    CDropDown& resolutions_;
    CDropDown& guiScales_;
    std::vector<Resolution> shownResolutions_;
    std::vector<unsigned> shownGuiScales_;
};
