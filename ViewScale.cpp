// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ViewScale.h"
#include <algorithm>
#include <cmath>

Extent calcViewSize(Extent sizeInPixels, unsigned displayScalePercent, unsigned guiScalePercent)
{
    constexpr Extent minScaledViewSize(800, 600);
    const Extent maxPercentPerAxis = sizeInPixels * 100u / minScaledViewSize;
    const unsigned maxPercent = std::max(MIN_GUI_SCALE_PERCENT, std::min(maxPercentPerAxis.x, maxPercentPerAxis.y));
    const unsigned wantedPercent = guiScalePercent == 0 ? displayScalePercent : guiScalePercent;
    return sizeInPixels * 100u / std::clamp(wantedPercent, MIN_GUI_SCALE_PERCENT, maxPercent);
}

Position ViewScale::windowToView(Position pos) const
{
    const auto viewPos = Point<double>(pos) * viewSize_ / windowSize_;
    return Position(static_cast<int>(std::floor(viewPos.x)), static_cast<int>(std::floor(viewPos.y)));
}

Position ViewScale::viewToWindow(Position pos) const
{
    // Round up, so that windowToView returns the same position again
    const auto windowPos = Point<double>(pos) * windowSize_ / viewSize_;
    const Position roundedPos(static_cast<int>(std::ceil(windowPos.x)), static_cast<int>(std::ceil(windowPos.y)));
    // The position may be outside, e.g. if the window became smaller after storing it
    return elMin(elMax(roundedPos, Position(0, 0)), Position(windowSize_) - Position(1, 1));
}

Position ViewScale::movementToView(Position movement)
{
    remainingMovement_ += PointF(movement) * viewSize_ / windowSize_;
    const Position result(Position::Truncate, remainingMovement_);
    remainingMovement_ -= PointF(result);
    return result;
}
