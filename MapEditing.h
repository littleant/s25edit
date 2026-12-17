// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <vector>

struct bobMAP;

// These functions only change the values that are stored in a map file. Everything that is calculated from them, such
// as the positions, the light and the building help, has to be updated afterwards.

/// Turn the map by 180 degrees
void turnMap(bobMAP& map);

/// Replace the lower half of the map with the mirrored upper half. The first and the middle row are the mirror lines,
/// so only the terrain on one side of them changes. Headquarters are not copied and those in the lower half stay there,
/// because a player can only have one.
void mirrorUpperHalf(bobMAP& map);

/// Same for the left and the right half. The mirror lines go through the middle and the last point of each odd row.
void mirrorLeftHalf(bobMAP& map);

/// Keep only the last headquarters of each player, which is the one the game uses. Returns the players that had more.
std::vector<unsigned> removeExtraHeadquarters(bobMAP& map);
