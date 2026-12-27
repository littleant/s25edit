// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "Texture.h"
#include "defines.h"
#include <libsiedler2/PixelBufferBGRA.h>
#include <boost/filesystem/path.hpp>

namespace libsiedler2 {
class Archiv;
class ArchivItem_BitmapBase;
class ArchivItem_Palette;
} // namespace libsiedler2

/// Load a file with pictures. They only contain color numbers, so they don't get a useful palette
bool loadArchive(const boost::filesystem::path& file, libsiedler2::Archiv& archive);

/// Convert a picture. The parts in the color of the player start with the given color number of the palette.
/// Shadows get the same darkness as in the game.
libsiedler2::PixelBufferBGRA makePixels(const libsiedler2::ArchivItem_BitmapBase& picture,
                                        const libsiedler2::ArchivItem_Palette& palette, int playerColor);

/// A picture of the original game
struct Picture
{
    /// Position in the picture that is placed on the point of the map. It may lie outside of the picture
    Position origin = Position(0, 0);
    Extent size = Extent(0, 0);
    /// Only kept until the picture is drawn for the first time
    libsiedler2::PixelBufferBGRA pixels;
    /// Created when the picture is drawn for the first time
    Texture texture;
};

/// Returns an empty picture if it wasn't loaded
/// @param picture Result of makePicture
Picture& getPicture(int picture);
Texture& getTexture(int picture, bool filterLinear = false);

/// Load all pictures of a file of the original game and replace those that were loaded for it before.
/// Pictures use the palette of their file. If it has none, the default palette is used.
/// @param filepath Path relative to the folder of the original game
bool loadPictures(PictureFile file, const boost::filesystem::path& filepath, PaletteId defaultPalette);

/// Load the pictures of a landscape
/// @param filepath Path relative to the folder of the original game
bool loadMapPictures(const boost::filesystem::path& filepath);

/// Load the pictures that S2 doesn't have. Without them, the menus don't mark objects that prevent building
void loadEditorPictures();

/// Load the (first) palette of a file of the original game
bool loadPalette(const boost::filesystem::path& file, PaletteId id);
const libsiedler2::ArchivItem_Palette& getPalette(PaletteId id);
