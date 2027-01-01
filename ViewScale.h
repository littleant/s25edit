// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "defines.h"

constexpr unsigned MIN_GUI_SCALE_PERCENT = 100;

/// Return the size of the view in which everything is drawn: the size in pixels divided by the GUI scale. The scale is
/// limited, so that at least 800x600 remain visible if the window is large enough
/// @param guiScalePercent 0 for the scaling of the display
Extent calcViewSize(Extent sizeInPixels, unsigned displayScalePercent, unsigned guiScalePercent);

/// Converts between the positions in the window and those in the view
class ViewScale
{
public:
    /// @param windowSize Size in the unit that SDL uses for the mouse, which can be larger than a pixel
    ViewScale(Extent windowSize, Extent viewSize) : windowSize_(windowSize), viewSize_(viewSize) {}

    Position windowToView(Position pos) const;
    /// The result is always inside of the window
    Position viewToWindow(Position pos) const;
    /// Convert a movement of the mouse. The part that is smaller than a pixel of the view is added to the next
    /// movement, so slow movements don't get lost
    Position movementToView(Position movement);

private:
    Extent windowSize_;
    Extent viewSize_;
    PointF remainingMovement_ = PointF(0, 0);
};
