// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "MapData.h"
#include <vector>

/// Which points around the cursor are changed by a tool
struct Brush
{
    /// Distance from the cursor to the farthest points
    int size = 1;
    /// Shape: hexagon or square
    bool isHexagon = true;
    /// Use only some of the points, which are selected randomly
    bool usesRandomPoints = false;
    /// Change the terrain of the triangles below the points and to the right of them
    bool fillsBelow = true;
    bool fillsRight = true;
    /// Select the triangles randomly
    bool fillsRandom = false;
};

struct BrushPoint
{
    Position pos;
    bool fillBelow;
    bool fillRight;
};

/// Return the points of the map. The terrain is only filled for triangles inside of the shape
std::vector<BrushPoint> getBrushPoints(const Brush& brush, const MapData& map, Position center);
