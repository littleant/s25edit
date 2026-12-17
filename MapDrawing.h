// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "MapData.h"

// The map is drawn as players will see it, including the brightness, the shadows and the speed of the animations.

/// Load the pictures with the terrains of all landscapes
bool loadTerrainTextures();
/// Draw the terrain and the borders between different terrains
/// @param view The shown part of the map, which may go beyond the map edges
void drawTerrain(const MapData& map, const Rect& view, bool showBorders);
/// Draw everything that stands on the points of the map: objects, resources, animals and, if wanted, the building help
/// @param view The shown part of the map, which may go beyond the map edges
void drawObjects(const MapData& map, const Rect& view, bool showBuildHelp);
/// Draw the frame around the map
void drawMapFrame(Extent screenSize);
