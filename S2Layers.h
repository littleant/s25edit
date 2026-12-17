// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <vector>

namespace libsiedler2 {
class ArchivItem_Map;
}

/// Calculate the parts of a map file that are only used by the original game. It doesn't check them, so wrong values
/// cause e.g. ships that don't move or figures that walk through granite. RTTR ignores them.
/// - list of animals
/// - land and water areas (list in the header and layer "Lakes")
/// - building places (layer "BuildingQuality")
void calcS2Layers(libsiedler2::ArchivItem_Map& map);

/// Returns the players whose headquarters the original game would not place, because there isn't enough space.
/// Uses the result of calcS2Layers
std::vector<unsigned> getPlayersWithoutSpaceInS2(const libsiedler2::ArchivItem_Map& map);
