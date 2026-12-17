// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "defines.h"

/// The part of the map that is shown in the window of the editor.
/// Map positions are in pixels of the map without zoom. As the map repeats, they may lie outside of it.
class MapView
{
public:
    /// Show the upper left corner of a map
    void showMap(const Extent& mapSize);
    void setWindowSize(const Extent& windowSize) { windowSize_ = windowSize; }
    const Extent& getWindowSize() const { return windowSize_; }

    Position toMapPos(Position windowPos) const;
    PointF toWindowPos(Position mapPos) const;
    /// All map positions that are at least partly shown
    DisplayRectangle getShownArea() const;

    /// Move the view by a distance in the window
    void move(Position windowOffset);
    void setCenter(Position mapPos);
    /// Position on the map that is shown in the middle of the window
    Position getCenter() const;

    float getZoom() const;
    /// Zoom in (positive) or out (negative) and keep the map under the given position in place
    void zoom(int numSteps, Position windowPos);
    void resetZoom(Position windowPos) { zoom(-zoomStep_, windowPos); }

private:
    void setOrigin(PointF origin);

    Extent mapSize_ = Extent(1, 1);
    Extent windowSize_ = Extent(1, 1);
    /// Upper left corner of the window on the map
    PointF origin_ = PointF(0, 0);
    /// 0 is the normal size
    int zoomStep_ = 0;
};
