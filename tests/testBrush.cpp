// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Brush.h"
#include "helpers.h"
#include <boost/test/unit_test.hpp>
#include <algorithm>
#include <array>
#include <vector>

namespace {
/// Corners of the triangle below a point or to its right
std::array<Position, 3> getCorners(const MapData& map, Position point, bool below)
{
    if(below)
        return {point, getPointAround(map, point, 5), getPointAround(map, point, 6)};
    return {point, getPointAround(map, point, 4), getPointAround(map, point, 6)};
}
} // namespace

BOOST_AUTO_TEST_SUITE(Brushes)

BOOST_AUTO_TEST_CASE(FillsAllTrianglesInside)
{
    const MapData map = makeMap(64, 64);
    for(const Position center : {Position(20, 20), Position(20, 21), Position(0, 0), Position(63, 63)})
    {
        for(int size = 1; size < 6; size++)
        {
            for(const bool isHexagon : {true, false})
            {
                Brush brush;
                brush.size = size;
                brush.isHexagon = isHexagon;
                const auto brushPoints = getBrushPoints(brush, map, center);
                std::vector<Position> points;
                for(const BrushPoint& point : brushPoints)
                    points.push_back(point.pos);
                const int width = 2 * size + 1;
                BOOST_TEST(
                  points.size()
                  == static_cast<size_t>(isHexagon ? 3 * size * (size + 1) + 1 : width * width - (size + 1) / 2 * 2));
                // A triangle is filled if all of its corners belong to the brush
                for(const BrushPoint& point : brushPoints)
                {
                    for(const bool below : {true, false})
                    {
                        const auto corners = getCorners(map, point.pos, below);
                        const bool isInside = std::all_of(corners.begin(), corners.end(), [&](Position corner) {
                            return std::find(points.begin(), points.end(), corner) != points.end();
                        });
                        BOOST_TEST((below ? point.fillBelow : point.fillRight) == isInside,
                                   "Point " << point.pos.x << "," << point.pos.y << " below " << below);
                    }
                }
            }
        }
    }
}

BOOST_AUTO_TEST_CASE(SmallestBrushFillsBothTriangles)
{
    Brush brush;
    brush.size = 0;
    auto points = getBrushPoints(brush, makeMap(), {5, 5});
    BOOST_TEST_REQUIRE(points.size() == 1u);
    BOOST_TEST((points[0].pos == Position(5, 5)));
    BOOST_TEST((points[0].fillBelow && points[0].fillRight));
    brush.fillsBelow = false;
    points = getBrushPoints(brush, makeMap(), {5, 5});
    BOOST_TEST((!points[0].fillBelow && points[0].fillRight));
}

BOOST_AUTO_TEST_CASE(RandomSelection)
{
    const MapData map = makeMap(64, 64);
    Brush brush;
    brush.size = 10;
    const size_t numPoints = getBrushPoints(brush, map, {30, 30}).size();
    brush.usesRandomPoints = true;
    brush.fillsBelow = brush.fillsRight = false;
    brush.fillsRandom = true;
    const auto points = getBrushPoints(brush, map, {30, 30});
    BOOST_TEST(points.size() > numPoints / 4);
    BOOST_TEST(points.size() < numPoints * 3 / 4);
    const auto numBelow =
      std::count_if(points.begin(), points.end(), [](const auto& point) { return point.fillBelow; });
    BOOST_TEST(numBelow > 0);
    BOOST_TEST(static_cast<size_t>(numBelow) < points.size());
}

BOOST_AUTO_TEST_SUITE_END()
