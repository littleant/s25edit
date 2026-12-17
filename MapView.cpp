// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MapView.h"
#include <algorithm>
#include <cmath>

namespace {
/// The size doubles after this number of steps
constexpr float stepsPerDoubleSize = 4;
// About a fifth and three times of the normal size
constexpr int minZoomStep = -9;
constexpr int maxZoomStep = 6;
} // namespace

void MapView::showMap(const Extent& mapSize)
{
    mapSize_ = mapSize;
    origin_ = PointF(0, 0);
}

Position MapView::toMapPos(Position windowPos) const
{
    const PointF result = origin_ + PointF(windowPos) / getZoom();
    return {static_cast<int>(std::floor(result.x)), static_cast<int>(std::floor(result.y))};
}

PointF MapView::toWindowPos(Position mapPos) const
{
    return (PointF(mapPos) - origin_) * getZoom();
}

DisplayRectangle MapView::getShownArea() const
{
    const Position start = toMapPos(Position(0, 0));
    const Position end = toMapPos(Position(windowSize_));
    return DisplayRectangle(start, Extent(end - start) + Extent(1, 1));
}

void MapView::move(Position windowOffset)
{
    setOrigin(origin_ + PointF(windowOffset) / getZoom());
}

void MapView::setCenter(Position mapPos)
{
    setOrigin(PointF(mapPos) - PointF(windowSize_ / 2u) / getZoom());
}

Position MapView::getCenter() const
{
    return toMapPos(Position(windowSize_ / 2u));
}

float MapView::getZoom() const
{
    return std::exp2(zoomStep_ / stepsPerDoubleSize);
}

void MapView::zoom(int numSteps, Position windowPos)
{
    const PointF mapPos = origin_ + PointF(windowPos) / getZoom();
    zoomStep_ = std::clamp(zoomStep_ + numSteps, minZoomStep, maxZoomStep);
    setOrigin(mapPos - PointF(windowPos) / getZoom());
}

void MapView::setOrigin(PointF origin)
{
    // Only move by whole pixels of the window. Otherwise all pictures would change a bit with each movement.
    const float zoom = getZoom();
    origin_ = PointF(std::round(origin.x * zoom), std::round(origin.y * zoom)) / zoom;
    // As the map repeats, moving the view by whole map sizes shows the same
    const PointF mapSize(mapSize_);
    origin_ -= PointF(std::floor(origin_.x / mapSize.x), std::floor(origin_.y / mapSize.y)) * mapSize;
}
