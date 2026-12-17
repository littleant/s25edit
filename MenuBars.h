// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <Point.h>

class CGame;

/// Draw the bars with buttons at the bottom and at the right edge of the screen, which are shown while a map is open
void drawMenuBars(Extent screenSize);
/// Use the button at this position. Returns false if there is none
bool clickMenuBars(CGame& game, Position mousePos);
