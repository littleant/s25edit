// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "Texture.h"
#include "defines.h"
#include <libsiedler2/ArchivItem_Palette.h>
#include <libsiedler2/PixelBufferBGRA.h>
#include <boost/filesystem/path.hpp>
#include <optional>
#include <vector>

namespace libsiedler2 {
class Archiv;
class ArchivItem_BitmapBase;
} // namespace libsiedler2

/// Load a file of S2 or RTTR with pictures, palettes or fonts
/// @param palette Palette for pictures without their own one. Without it, they only get useful color numbers, and black
/// pixels with the color number 0 can't be distinguished from transparent ones
bool loadArchive(const boost::filesystem::path& file, libsiedler2::Archiv& archive,
                 const libsiedler2::ArchivItem_Palette* palette = nullptr);

/// Return the color number of each pixel, row by row. Transparent pixels are 0, unless the picture was loaded with a
/// palette that has another transparent color.
/// @param playerColor Color number with which the parts in the color of the player start
std::vector<Uint8> getColorNumbers(const libsiedler2::ArchivItem_BitmapBase& picture, int playerColor = 0);

/// Convert a picture. The parts in the color of the player start with the given color number of the palette.
/// Shadows become translucent black.
libsiedler2::PixelBufferBGRA makePixels(const libsiedler2::ArchivItem_BitmapBase& picture,
                                        const libsiedler2::ArchivItem_Palette& palette, int playerColor);

/// A picture loaded from the files of S2 or the editor
struct Picture
{
    /// Position in the picture that is placed on the point of the map. It may lie outside of the picture
    Position origin = Position(0, 0);
    Extent size = Extent(0, 0);
    bool isShadow = false;
    /// Result of getColorNumbers
    std::vector<Uint8> colorNumbers;
    /// Only kept until the picture is drawn for the first time
    libsiedler2::PixelBufferBGRA pixels;
    /// Created when the picture is drawn for the first time
    Texture texture;
};

/// Returns an empty picture if it wasn't loaded
/// @param picture Result of makePicture
Picture& getPicture(int picture);
Texture& getTexture(int picture, bool filterLinear = false);
/// Draw the picture with its origin at this position
void drawPicture(int picture, Position pos);
/// Return the picture for the headquarters of a player. S2 only has flags for 7 players, so some look the same
int getFlagPicture(unsigned player);

/// Load all pictures of a file of S2 and replace those that were loaded for it before.
/// Pictures use the palette of their file, or defaultPalette if the file has none.
/// @param filepath Path relative to the folder of S2
bool loadPictures(PictureFile file, const boost::filesystem::path& filepath, PaletteId defaultPalette);

/// Load the pictures of a landscape
/// @param filepath Path relative to the folder of S2
bool loadMapPictures(const boost::filesystem::path& filepath);

/// Load the pictures that S2 doesn't have. Without them, the menus don't mark objects that prevent building
void loadEditorPictures();

/// Read the (first) palette of a file of S2. Returns nothing if the file is missing or has no palette
std::optional<libsiedler2::ArchivItem_Palette> readPalette(const boost::filesystem::path& file);
/// Read the palette of a file of S2 and store it for getPalette
bool loadPalette(const boost::filesystem::path& file, PaletteId id);
const libsiedler2::ArchivItem_Palette& getPalette(PaletteId id);
