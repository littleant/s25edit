// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "MapData.h"
#include <string>
#include <vector>

/// Return a text like "1, 4" for player numbers that start with 0
std::string getPlayerList(const std::vector<unsigned>& players);

/// Return a description of everything that prevents playing the map in the game or in the original game
/// @param playersWithoutSpaceInS2 Players whose headquarters the original game would not place
std::vector<std::string> getMapProblems(const MapData& map, const std::vector<unsigned>& playersWithoutSpaceInS2);
