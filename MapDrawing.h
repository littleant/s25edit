// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "MapData.h"
#include <functional>
#include <vector>

// The map is drawn as players will see it, including the brightness, the shadows and the speed of the animations.

/// Return all points (column and row) of the repeated map that may be shown in the view.
/// @param margin Number of pixels around the view that is also included
Rect getShownPoints(const Rect& view, int margin);

/// Load the pictures with the terrains of all landscapes
bool loadTerrainTextures();
/// Draw the terrain and the borders between different terrains
/// @param view The shown part of the map, which may go beyond the map edges
void drawTerrain(const MapData& map, const Rect& view, bool showBorders);

/// Picture that is placed on the map
struct MapPicture
{
    int picture;
    /// Position of its origin. As the map repeats, it may lie outside of the map
    Position pos;
};
/// Returns which picture of the animation a tree shows. Gets the number of the tree type, the point of the map and its
/// position. The animation repeats every 8 pictures
using GetTreeStep = std::function<unsigned(unsigned tree, const MapNode& node, Position point)>;
/// Return everything that stands on the points of the map in the order in which it must be drawn: objects, resources,
/// animals and, if wanted, the building help
/// @param view The shown part of the map, which may go beyond the map edges
std::vector<MapPicture> getMapPictures(const MapData& map, const Rect& view, bool showBuildHelp,
                                       const GetTreeStep& getTreeStep);
/// Draw the pictures returned by getMapPictures with the animations of RTTR
void drawObjects(const MapData& map, const Rect& view, bool showBuildHelp);
/// Draw the frame around the map
void drawMapFrame(Extent screenSize);
