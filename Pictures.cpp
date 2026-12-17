// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Pictures.h"
#include "defines.h"
#include "globals.h"
#include <libsiedler2/Archiv.h>
#include <libsiedler2/ArchivItem_BitmapBase.h>
#include <libsiedler2/ArchivItem_Bitmap_Player.h>
#include <libsiedler2/ArchivItem_Palette.h>
#include <libsiedler2/ErrorCodes.h>
#include <libsiedler2/libsiedler2.h>
#include <array>
#include <iostream>
#include <string_view>
#include <utility>
#include <vector>

using libsiedler2::Archiv;
using libsiedler2::ArchivItem_Bitmap_Player;
using libsiedler2::ArchivItem_BitmapBase;
using libsiedler2::ArchivItem_Palette;
using libsiedler2::BobType;
using libsiedler2::ColorBGRA;
using libsiedler2::PixelBufferBGRA;

bool loadArchive(const boost::filesystem::path& file, Archiv& archive)
{
    // The pictures only contain color numbers, so this palette is not used for them. The first color is transparent.
    // Shadows need any white color.
    ArchivItem_Palette palette;
    palette.set(255, libsiedler2::ColorRGB(255, 255, 255));
    std::cout << "\nLoading file: " << file.string() << "...";
    if(const int errorCode = libsiedler2::load(file, archive, &palette))
    {
        std::cout << "failure: " << libsiedler2::getErrorString(errorCode);
        return false;
    }
    return true;
}

PixelBufferBGRA makePixels(const ArchivItem_BitmapBase& picture, const ArchivItem_Palette& palette, int playerColor)
{
    const BobType type = picture.getBobType();
    const bool isShadow = type == BobType::BitmapShadow;
    const bool hasTransparency = type == BobType::BitmapRLE || type == BobType::BitmapPlayer || isShadow;
    const auto* playerPicture = dynamic_cast<const ArchivItem_Bitmap_Player*>(&picture);
    PixelBufferBGRA result(picture.getWidth(), picture.getHeight());
    for(unsigned y = 0; y < picture.getHeight(); y++)
    {
        for(unsigned x = 0; x < picture.getWidth(); x++)
        {
            Uint8 color = picture.getPixelClrIdx(x, y);
            if(playerPicture && playerPicture->isPlayerColor(x, y))
                color = static_cast<Uint8>(playerColor + playerPicture->getPlayerColorIdx(x, y));
            if(color != ArchivItem_Palette::DEFAULT_TRANSPARENT_IDX || !hasTransparency)
                result.set(x, y, isShadow ? ColorBGRA(0, 0, 0, 0x40) : ColorBGRA(palette.get(color)));
        }
    }
    return result;
}

namespace {
const ArchivItem_Palette* findPalette(const boost::filesystem::path& file, const Archiv& archive)
{
    // These files contain a single picture with its palette
    if(file.extension() == ".LBM")
        return dynamic_cast<const ArchivItem_BitmapBase&>(*archive[0]).getPalette();
    for(unsigned i = 0; i < archive.size(); i++)
    {
        if(const auto* palette = dynamic_cast<const ArchivItem_Palette*>(archive[i]))
            return palette;
    }
    return nullptr;
}

std::array<ArchivItem_Palette, NUM_PALETTES> palettes;
/// The pictures of each file, in the same order as in the file
std::array<std::vector<Picture>, NUM_PICTURE_FILES> pictures;
} // namespace

Picture& getPicture(int picture)
{
    static Picture emptyPicture;
    const int file = picture / MAX_PICTURES_PER_FILE;
    const int number = picture % MAX_PICTURES_PER_FILE;
    if(picture < 0 || file >= NUM_PICTURE_FILES || number >= static_cast<int>(pictures[file].size()))
        return emptyPicture;
    return pictures[file][number];
}

Texture& getTexture(int picture, bool filterLinear)
{
    Picture& result = getPicture(picture);
    if(!result.texture.isValid() && result.pixels.size())
    {
        result.texture.load(result.pixels.getPixelPtr(), result.size, filterLinear);
        result.pixels = {};
    }
    return result.texture;
}

static Picture convertPicture(const ArchivItem_BitmapBase& item, const ArchivItem_Palette& palette)
{
    Picture result;
    result.origin = Position(item.getNx(), item.getNy());
    result.size = Extent(item.getWidth(), item.getHeight());
    result.pixels = makePixels(item, palette, PLAYER_BLUE);
    return result;
}

static void convertPictures(PictureFile file, const Archiv& archive, const ArchivItem_Palette& palette)
{
    pictures[file].clear();
    pictures[file].resize(archive.size());
    for(unsigned i = 0; i < archive.size(); i++)
    {
        if(const auto* item = dynamic_cast<const ArchivItem_BitmapBase*>(archive[i]))
            pictures[file][i] = convertPicture(*item, palette);
    }
}

bool loadPictures(PictureFile file, const boost::filesystem::path& filepath, PaletteId defaultPalette)
{
    pictures[file].clear();
    Archiv archive;
    if(!loadArchive(global::gameDataFilePath / filepath, archive))
        return false;
    const ArchivItem_Palette* ownPalette = findPalette(filepath, archive);
    convertPictures(file, archive, ownPalette ? *ownPalette : palettes[defaultPalette]);
    return true;
}

bool loadMapPictures(const boost::filesystem::path& filepath)
{
    pictures[FILE_MAP].clear();
    pictures[FILE_OPEN_GATE].clear();
    Archiv archive, paletteArchive;
    if(!loadArchive(global::gameDataFilePath / filepath, archive))
        return false;
    const ArchivItem_Palette* palette = findPalette(filepath, archive);
    if(!palette)
        return false;
    convertPictures(FILE_MAP, archive, *palette);

    // The light in the gate uses 4 neighboring colors, which move by one color with each step. The palettes of the
    // landscapes contain the moving water there.
    const boost::filesystem::path gatePaletteFile = "GFX/PALETTE/PAL5.BBM";
    const auto* gate =
      dynamic_cast<const ArchivItem_BitmapBase*>(archive.get(MAPPIC_DOOR_OPEN % MAX_PICTURES_PER_FILE));
    if(!gate || !loadArchive(global::gameDataFilePath / gatePaletteFile, paletteArchive))
        return false;
    palette = findPalette(gatePaletteFile, paletteArchive);
    if(!palette)
        return false;
    for(int step = 0; step < NUM_OPEN_GATES; step++)
    {
        constexpr int firstColor = 248;
        ArchivItem_Palette stepPalette = *palette;
        for(int i = 0; i < NUM_OPEN_GATES; i++)
            stepPalette.set(firstColor + i, palette->get(firstColor + (i + step) % NUM_OPEN_GATES));
        pictures[FILE_OPEN_GATE].push_back(convertPicture(*gate, stepPalette));
    }
    return true;
}

void createEditorPictures()
{
    // Each digit is the index of a color: The red line crosses a house like those of the building help
    constexpr std::array<std::string_view, 8> pixels = {
      "000111122", //
      "001344220", //
      "016342210", //
      "166622451", //
      "161227771", //
      "162271171", //
      "022671171", //
      "221111110", //
    };
    const std::array<ColorBGRA, 8> colors = {
      ColorBGRA(0, 0, 0, 0),
      ColorBGRA(0x00, 0x00, 0x00, 0xFF),
      ColorBGRA(0x20, 0x20, 0xFF, 0xFF),
      ColorBGRA(0x00, 0xFF, 0xFF, 0xFF),
      ColorBGRA(0x17, 0xDB, 0xFF, 0xFF),
      ColorBGRA(0x33, 0xBF, 0xFF, 0xFF),
      ColorBGRA(0x4B, 0x9F, 0xFB, 0xFF),
      ColorBGRA(0x00, 0x4B, 0x9F, 0xFF),
    };
    Picture picture;
    picture.size = Extent(pixels[0].size(), pixels.size());
    picture.pixels = PixelBufferBGRA(picture.size.x, picture.size.y);
    for(unsigned y = 0; y < picture.size.y; y++)
    {
        for(unsigned x = 0; x < picture.size.x; x++)
            picture.pixels.set(x, y, colors[pixels[y][x] - '0']);
    }
    pictures[FILE_EDITOR].clear();
    pictures[FILE_EDITOR].push_back(std::move(picture));
}

bool loadPalette(const boost::filesystem::path& file, PaletteId id)
{
    Archiv archive;
    if(!loadArchive(global::gameDataFilePath / file, archive))
        return false;
    const ArchivItem_Palette* palette = findPalette(file, archive);
    if(!palette)
        return false;
    palettes[id] = *palette;
    return true;
}

const ArchivItem_Palette& getPalette(PaletteId id)
{
    return palettes[id];
}
