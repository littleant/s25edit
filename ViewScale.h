// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "defines.h"

/// GUI scales in percent that can be used
struct GuiScaleRange
{
    unsigned min, max, recommended;

    /// Return the scale to use for the one in the settings, where 0 is the recommended one
    unsigned getUsedScale(unsigned percent) const;
};

/// The scale is limited, so that at least 800x600 remain visible
/// @param displayScale The scale that is set in the system (1 = 100%)
GuiScaleRange getGuiScaleRange(Extent sizeInPixels, float displayScale);

/// Converts between the positions used by SDL and the view in which everything is drawn. One pixel of the view covers
/// several pixels of the screen if the GUI is enlarged.
class ViewScale
{
public:
    ViewScale() = default;
    /// @param pixelDensity Pixels per unit of SDL's window size. It is more than 1 on high DPI displays with macOS and
    /// Wayland
    ViewScale(unsigned guiScalePercent, float pixelDensity);

    /// Pixels of the screen per pixel of the view
    double getFactor() const { return factor_; }
    Position windowToView(Position pos) const;
    Position viewToWindow(Position pos) const;
    /// Convert a movement of the mouse. The part that is smaller than a pixel of the view is added to the next
    /// movement, so slow movements don't get lost.
    Position movementToView(Position movement);

private:
    double factor_ = 1;
    /// Units of SDL's window size per pixel of the view
    double windowFactor_ = 1;
    Point<double> remainingMovement_ = Point<double>(0, 0);
};
