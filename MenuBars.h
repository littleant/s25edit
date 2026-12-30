// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <Point.h>

class CGame;
struct MenuBarButton;

/// Draw the bars with buttons at the bottom and at the right edge of the screen, which are shown while a map is open
void drawMenuBars(Extent screenSize);
/// Return the button at this position or nullptr if there is none
const MenuBarButton* getMenuBarButton(Extent screenSize, Position pos);
void clickMenuBarButton(CGame& game, const MenuBarButton& button);
