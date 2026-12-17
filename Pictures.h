// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "SdlSurface.h"
#include "defines.h"
#include <boost/filesystem/path.hpp>

namespace libsiedler2 {
class Archiv;
class ArchivItem_BitmapBase;
} // namespace libsiedler2

/// Load a file with pictures. They only contain color numbers, so they don't get a useful palette
bool loadArchive(const boost::filesystem::path& file, libsiedler2::Archiv& archive);

/// Convert a picture. The parts in the color of the player start with the given color number of the palette
SdlSurface makeSurface(const libsiedler2::ArchivItem_BitmapBase& picture, const bobPAL& palette, int playerColor);

/// Load all pictures of a file of the original game into global::bmpArray, except the fonts.
/// Pictures use the palette of their file. If it has none, global::palArray[defaultPalette] is used.
/// @param file Path relative to the folder of the original game
/// @param index Position of the first picture. Set to the position after the last one
bool loadPictures(const boost::filesystem::path& file, unsigned& index, unsigned defaultPalette);

/// Load the (first) palette of a file of the original game into global::palArray
bool loadPalette(const boost::filesystem::path& file, unsigned index);

/// Load the picture with all terrains of a landscape. It is added with 8 and with 32 bits per pixel. Black is
/// transparent
bool loadTerrainPicture(const boost::filesystem::path& file, unsigned& index);
