// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CIO/CWindow.h"
#include "Texture.h"

/// Shows the whole map. Clicking it shows this part in the editor
class OverviewWindow final : public CWindow
{
public:
    explicit OverviewWindow(CGame& game);

private:
    /// A picture of the map that fits on the screen. Only some of the points are shown if the map is too large
    struct Layout
    {
        Extent pictureSize;
        /// Number of points of the map for each pixel of the picture
        int pointsPerPixel = 1;
        /// Size of a pixel of the picture on the screen, so that small maps are not shown too small
        int pixelSize = 1;
    };
    static Layout getLayout(const CGame& game);
    OverviewWindow(CGame& game, const Layout& layout);
    void onDrag(Position pos) override;
    void drawContent() override;

    Layout layout_;
    Texture picture_;
};
