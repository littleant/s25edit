// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CursorWindow.h"
#include "CGame.h"
#include "CIO/CButton.h"
#include "CIO/CPicture.h"
#include "CMap.h"

namespace {
/// Select the next combination of triangles: both, random, only below, only to the right
void selectNextTriangles(Brush& brush)
{
    if(brush.fillsRandom)
    {
        brush.fillsRandom = false;
        brush.fillsBelow = true;
    } else if(brush.fillsBelow && brush.fillsRight)
    {
        brush.fillsBelow = brush.fillsRight = false;
        brush.fillsRandom = true;
    } else if(brush.fillsBelow)
    {
        brush.fillsBelow = false;
        brush.fillsRight = true;
    } else
        brush.fillsBelow = true;
}
} // namespace

CursorWindow::CursorWindow(CGame& game)
    : CWindow(game, WindowId::Cursor, Position(0, 0), Extent(210, 130), "Cursor",
              WINDOW_CLOSE | WINDOW_MINIMIZE | WINDOW_MOVE),
      shapeButton_(addButton([this] { changeBrush([](Brush& brush) { brush.isHexagon = !brush.isHexagon; }); },
                             Position(2, 2), Extent(96, 32), BUTTON_GREY)),
      activityButton_(
        addButton([this] { changeBrush([](Brush& brush) { brush.usesRandomPoints = !brush.usesRandomPoints; }); },
                  Position(2, 34), Extent(196, 32), BUTTON_GREY)),
      trianglesButton_(
        addButton([this] { changeBrush(selectNextTriangles); }, Position(2, 66), Extent(32, 32), BUTTON_GREY)),
      triangleBelow_(addPicture(Position(8, 74), CURSOR_SYMBOL_ARROW_UP)),
      triangleRight_(addPicture(Position(17, 77), CURSOR_SYMBOL_ARROW_DOWN))
{
    updateControls(game.getMap()->getBrush());
}

template<class T_Change>
void CursorWindow::changeBrush(const T_Change& change)
{
    CMap& map = *getGame().getMap();
    Brush brush = map.getBrush();
    change(brush);
    map.setBrush(brush);
    updateControls(brush);
}

void CursorWindow::updateControls(const Brush& brush)
{
    shapeButton_.setText(brush.isHexagon ? "Hexagon" : "Square");
    activityButton_.setText(brush.usesRandomPoints ? "Cursor-Activity: random" : "Cursor-Activity: static");
    trianglesButton_.setText(brush.fillsRandom ? "?" : "");
    triangleBelow_.setVisible(brush.fillsBelow);
    triangleRight_.setVisible(brush.fillsRight);
}
