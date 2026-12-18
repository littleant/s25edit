// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Brush.h"
#include <cstdlib>

std::vector<BrushPoint> getBrushPoints(const Brush& brush, const MapData& map, Position center)
{
    const auto flipCoin = [] { return rand() % 2 == 1; };
    const int size = brush.size;
    std::vector<BrushPoint> result;
    for(int row = -size; row <= size; row++)
    {
        const bool isShifted = row % 2 != 0;
        // A hexagon gets shorter by one point with each row
        const int indent = brush.isHexagon ? std::abs(row) / 2 : 0;
        const int left = -size + indent;
        const int right = size - indent - (isShifted ? 1 : 0);
        for(int column = left; column <= right; column++)
        {
            const bool isActive = !brush.usesRandomPoints || flipCoin();
            BrushPoint point;
            point.fillBelow = brush.fillsBelow || (brush.fillsRandom && flipCoin());
            point.fillRight = brush.fillsRight || (brush.fillsRandom && flipCoin());
            if(!isActive)
                continue;
            // The triangles of the outermost points may be outside the shape
            if(size > 0)
            {
                const bool isRight = column == right;
                const bool isAtEdge = column == left || isRight;
                // The lower half of a hexagon gets narrower, a square is only narrower in its shifted rows
                const bool isNextRowNarrower = brush.isHexagon ? row >= 0 : !isShifted;
                if(row == size || (isAtEdge && isNextRowNarrower))
                    point.fillBelow = false;
                if(row == size || isRight)
                    point.fillRight = false;
            }
            const int shift = (isShifted && center.y % 2 != 0) ? 1 : 0;
            point.pos = map.wrap(center + Position(column + shift, row));
            result.push_back(point);
        }
    }
    return result;
}
