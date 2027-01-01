// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CMap.h"
#include "MapEditing.h"
#include "MapView.h"
#include "helpers.h"
#include <boost/test/unit_test.hpp>
#include <algorithm>
#include <cmath>

namespace {
const Extent mapSize(64 * TRIANGLE_WIDTH, 48 * TRIANGLE_HEIGHT);

MapView makeView()
{
    MapView view;
    view.setWindowSize(Extent(800, 600));
    view.showMap(mapSize);
    return view;
}

/// Distance on the repeated map
int getDistance(Position a, Position b)
{
    const int x = positiveModulo(a.x - b.x, mapSize.x);
    const int y = positiveModulo(a.y - b.y, mapSize.y);
    return std::max(std::min<int>(x, mapSize.x - x), std::min<int>(y, mapSize.y - y));
}
} // namespace

BOOST_AUTO_TEST_SUITE(MapViews)

BOOST_AUTO_TEST_CASE(NormalSize)
{
    MapView view = makeView();
    BOOST_TEST((view.getShownArea().getOrigin() == Position(0, 0)));
    view.moveBy(Position(100, 50));
    BOOST_TEST((view.toMapPos(Position(10, 20)) == Position(110, 70)));
    BOOST_TEST((view.toWindowPos(Position(110, 70)) == PointF(10, 20)));
    BOOST_TEST((view.getCenter() == Position(500, 350)));
    view.setCenter(Position(1000, 900));
    BOOST_TEST((view.getShownArea().getOrigin() == Position(600, 600)));
}

BOOST_AUTO_TEST_CASE(RepeatsAtTheMapEdge)
{
    MapView view = makeView();
    view.moveBy(Position(-10, -20));
    BOOST_TEST((view.getShownArea().getOrigin() == Position(mapSize) - Position(10, 20)));
    view.moveBy(Position(30, 50));
    BOOST_TEST((view.getShownArea().getOrigin() == Position(20, 30)));
}

BOOST_AUTO_TEST_CASE(ZoomKeepsMapUnderCursor)
{
    const Position cursor(650, 123);
    for(const int step : {1, -1})
    {
        MapView view = makeView();
        view.setCenter(Position(1500, 700));
        const Position expected = view.toMapPos(cursor);
        for(int i = 0; i < 20; i++)
        {
            const float oldZoom = view.getZoom();
            view.zoomBy(step, cursor);
            BOOST_TEST((step > 0 ? view.getZoom() >= oldZoom : view.getZoom() <= oldZoom));
            // As the view only moves by whole pixels of the window, it isn't exact
            BOOST_TEST(getDistance(view.toMapPos(cursor), expected) <= 10);
        }
        BOOST_TEST((view.getZoom() != 1.f));
        view.resetZoom(cursor);
        BOOST_TEST(view.getZoom() == 1.f);
    }
}

BOOST_AUTO_TEST_CASE(ShownAreaCoversWindow)
{
    MapView view = makeView();
    view.setCenter(Position(1500, 700));
    for(const int steps : {-20, 1, 1, 1, 3, 2, 20})
    {
        view.zoomBy(steps, Position(0, 0));
        const auto area = view.getShownArea();
        const PointF start = view.toWindowPos(area.getOrigin());
        const PointF end = view.toWindowPos(Position(area.right, area.bottom));
        BOOST_TEST((start.x <= 0 && start.y <= 0 && end.x >= 800 && end.y >= 600));
        BOOST_TEST((start.x > -1 - view.getZoom() && end.x < 801 + 2 * view.getZoom()));
    }
}

BOOST_AUTO_TEST_CASE(SelectsNearestVertex)
{
    OpenedMap map(createMap(Extent(64, 48), MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0, TRIANGLE_TEXTURE_MEADOW1));
    for(const int steps : {0, 4, -8, -20, 20})
    {
        map.getView().resetZoom(Position(0, 0));
        map.getView().zoomBy(steps, Position(0, 0));
        map.centerOn(Position(20, 11));
        SDL_MouseMotionEvent motion{};
        motion.x = 400;
        motion.y = 300;
        map.onMouseMotion(motion);
        BOOST_TEST(map.getCursorPoint().x == 20);
        BOOST_TEST(map.getCursorPoint().y == 11);
        motion.x += static_cast<int>(std::lround(2 * TRIANGLE_WIDTH * map.getView().getZoom()));
        map.onMouseMotion(motion);
        BOOST_TEST(map.getCursorPoint().x == 22);
    }
}

BOOST_AUTO_TEST_CASE(ScrollingWithKeysSelectsThePointUnderTheCursor)
{
    OpenedMap map(createMap(Extent(64, 48), MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0, TRIANGLE_TEXTURE_MEADOW1));
    const Position mousePos(400, 300);
    map.updateCursorPoint(mousePos);
    for(const SDL_Keycode code : {SDLK_RIGHT, SDLK_DOWN, SDLK_LEFT, SDLK_UP})
    {
        const Position oldPoint = map.getCursorPoint();
        SDL_KeyboardEvent key{};
        key.type = SDL_KEYDOWN;
        key.keysym.sym = code;
        map.onKey(key);
        BOOST_TEST((map.getCursorPoint() != oldPoint));
        BOOST_TEST((map.getCursorPoint() == map.getMap().findNearestPoint(map.getView().toMapPos(mousePos))));
    }
}

BOOST_AUTO_TEST_CASE(TurningTheMapSelectsThePointUnderTheCursor)
{
    MapData newMap = createMap(Extent(64, 48), MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0, TRIANGLE_TEXTURE_MEADOW1);
    // The upper half is higher
    for(unsigned i = 0; i < newMap.vertex.size() / 2; i++)
        newMap.vertex[i].h = MAX_VERTEX_HEIGHT;
    OpenedMap map(std::move(newMap));
    const Position mousePos(400, 300);
    map.updateCursorPoint(mousePos);
    const Position oldPoint = map.getCursorPoint();
    map.turn();
    BOOST_TEST((map.getCursorPoint() != oldPoint));
    BOOST_TEST((map.getCursorPoint() == map.getMap().findNearestPoint(map.getView().toMapPos(mousePos))));
}

BOOST_AUTO_TEST_SUITE_END()
