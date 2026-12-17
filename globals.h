// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "gameData/WorldDescription.h"
#include <boost/filesystem/path.hpp>

class CGame;

namespace global {
// the game object
extern CGame* s2;
// Path to game data (must not be empty!)
extern boost::filesystem::path gameDataFilePath;
// Path where maps will be stored (must not be empty!)
extern boost::filesystem::path userMapsPath;
extern WorldDescription worldDesc;
} // namespace global

/// Size of a triangle in pixels
constexpr int TRIANGLE_WIDTH = 56;
constexpr int TRIANGLE_HEIGHT = 28;
/// Number of pixels that a point is moved up when its height is raised by 1
constexpr int PIXELS_PER_HEIGHT = 5;
