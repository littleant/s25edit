// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <boost/filesystem/path.hpp>

/// Load all pictures of a file of the original game into global::bmpArray.
/// Pictures use the palette of their file. If it has none, global::palArray[defaultPalette] is used.
/// @param file Path relative to the folder of the original game
/// @param index Position of the first picture. Set to the position after the last one
bool loadPictures(const boost::filesystem::path& file, unsigned& index, unsigned defaultPalette);

/// Load the (first) palette of a file of the original game into global::palArray
bool loadPalette(const boost::filesystem::path& file, unsigned index);

/// Load the picture with all terrains of a landscape. It is added with 8 and with 32 bits per pixel. Black is
/// transparent
bool loadTerrainPicture(const boost::filesystem::path& file, unsigned& index);
