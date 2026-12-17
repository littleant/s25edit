// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ViewScale.h"
#include "helpers/mathFuncs.h"
#include <algorithm>
#include <cmath>

/// Keeps results that are whole numbers from being rounded to the next one because of inexact calculations
static constexpr double tolerance = 1e-6;

unsigned GuiScaleRange::getUsedScale(unsigned percent) const
{
    return percent == 0 ? recommended : std::clamp(percent, min, max);
}

GuiScaleRange getGuiScaleRange(Extent sizeInPixels, float displayScale)
{
    constexpr unsigned min = 100;
    const float maxScale = std::min(sizeInPixels.x / 800.f, sizeInPixels.y / 600.f);
    const unsigned max = std::max(min, static_cast<unsigned>(maxScale * 100.f));
    const auto recommended = helpers::iround<unsigned>(displayScale * 100.f);
    return {min, max, std::clamp(recommended, min, max)};
}

ViewScale::ViewScale(unsigned guiScalePercent, float pixelDensity)
    : factor_(guiScalePercent / 100.), windowFactor_(factor_ / pixelDensity)
{}

Position ViewScale::windowToView(Position pos) const
{
    const auto convert = [this](int value) { return static_cast<int>(std::floor(value / windowFactor_ + tolerance)); };
    return {convert(pos.x), convert(pos.y)};
}

Position ViewScale::viewToWindow(Position pos) const
{
    // Round up, so that windowToView returns the same position again
    const auto convert = [this](int value) { return static_cast<int>(std::ceil(value * windowFactor_ - tolerance)); };
    return {convert(pos.x), convert(pos.y)};
}

Position ViewScale::movementToView(Position movement)
{
    const Point<double> exactMovement = remainingMovement_ + Point<double>(movement) / windowFactor_;
    // Towards zero, so that both directions behave the same
    const auto round = [](double value) { return static_cast<int>(value + std::copysign(tolerance, value)); };
    const Position result(round(exactMovement.x), round(exactMovement.y));
    remainingMovement_ = exactMovement - Point<double>(result);
    return result;
}
