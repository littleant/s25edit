// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "defines.h"

/// Draw everything that stands on the points of the map: objects, resources, animals and, if wanted, the building help
/// @param view The shown part of the map, which may go beyond the map edges
void drawObjects(const bobMAP& map, const DisplayRectangle& view, bool showBuildHelp);
/// Draw the frame around the map and the menu bars
void drawMapFrame(const Extent& screenSize);
