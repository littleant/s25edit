// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Pictures.h"
#include "RttrConfig.h"
#include "defines.h"
#include "globals.h"
#include <libsiedler2/Archiv.h>
#include <libsiedler2/ArchivItem_BitmapBase.h>
#include <libsiedler2/ArchivItem_Bitmap_Player.h>
#include <libsiedler2/ArchivItem_Map_Header.h>
#include <libsiedler2/ErrorCodes.h>
#include <libsiedler2/libsiedler2.h>
#include <array>
#include <iostream>
#include <utility>
#include <vector>

using libsiedler2::Archiv;
using libsiedler2::ArchivItem_Bitmap_Player;
using libsiedler2::ArchivItem_BitmapBase;
using libsiedler2::ArchivItem_Palette;
using libsiedler2::BobType;
using libsiedler2::ColorBGRA;
using libsiedler2::PixelBufferBGRA;

bool loadArchive(const boost::filesystem::path& file, Archiv& archive, const ArchivItem_Palette* palette)
{
    // Most pictures only contain color numbers, so this palette is not used for them. The first color is transparent.
    // Shadows need any white color.
    ArchivItem_Palette defaultPalette;
    defaultPalette.set(255, libsiedler2::ColorRGB(255, 255, 255));
    std::cout << "\nLoading file: " << file.string() << "...";
    if(const int errorCode = libsiedler2::load(file, archive, palette ? palette : &defaultPalette))
    {
        std::cout << "failure: " << libsiedler2::getErrorString(errorCode);
        return false;
    }
    return true;
}

std::vector<Uint8> getColorNumbers(const ArchivItem_BitmapBase& picture, int playerColor)
{
    const auto* playerPicture = dynamic_cast<const ArchivItem_Bitmap_Player*>(&picture);
    std::vector<Uint8> result;
    result.reserve(picture.getWidth() * picture.getHeight());
    for(unsigned y = 0; y < picture.getHeight(); y++)
    {
        for(unsigned x = 0; x < picture.getWidth(); x++)
        {
            if(playerPicture && playerPicture->isPlayerColor(x, y))
                result.push_back(static_cast<Uint8>(playerColor + playerPicture->getPlayerColorIdx(x, y)));
            else
                result.push_back(picture.getPixelClrIdx(x, y));
        }
    }
    return result;
}

PixelBufferBGRA makePixels(const ArchivItem_BitmapBase& picture, const ArchivItem_Palette& palette, int playerColor)
{
    const BobType type = picture.getBobType();
    const bool isShadow = type == BobType::BitmapShadow;
    const bool hasTransparency = type == BobType::BitmapRLE || type == BobType::BitmapPlayer || isShadow;
    const Uint8 transparentColor =
      picture.getPalette() ? picture.getPalette()->getTransparentIdx() : ArchivItem_Palette::DEFAULT_TRANSPARENT_IDX;
    const std::vector<Uint8> colorNumbers = getColorNumbers(picture, playerColor);
    PixelBufferBGRA result(picture.getWidth(), picture.getHeight());
    for(unsigned y = 0; y < picture.getHeight(); y++)
    {
        for(unsigned x = 0; x < picture.getWidth(); x++)
        {
            const Uint8 color = colorNumbers[y * picture.getWidth() + x];
            if(color != transparentColor || !hasTransparency)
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

void drawPicture(int picture, Position pos)
{
    getTexture(picture).draw(pos - getPicture(picture).origin);
}

int getFlagPicture(unsigned player)
{
    return FLAG_BLUE_DARK + static_cast<int>(player % libsiedler2::ArchivItem_Map_Header::maxPlayers);
}

static Picture convertPicture(const ArchivItem_BitmapBase& item, const ArchivItem_Palette& palette)
{
    Picture result;
    result.origin = Position(item.getNx(), item.getNy());
    result.size = Extent(item.getWidth(), item.getHeight());
    result.isShadow = item.getBobType() == BobType::BitmapShadow;
    result.colorNumbers = getColorNumbers(item, PLAYER_BLUE);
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
    Archiv archive;
    if(!loadArchive(global::gameDataFilePath / filepath, archive))
        return false;
    const ArchivItem_Palette* palette = findPalette(filepath, archive);
    if(!palette)
        return false;
    convertPictures(FILE_MAP, archive, *palette);

    // The light in the gate uses 4 neighboring colors, which move by one color with each step. The palettes in the
    // files with the landscape pictures have the colors of moving water there, so another palette is needed.
    const auto gatePalette = readPalette("GFX/PALETTE/PAL5.BBM");
    const auto* gate =
      dynamic_cast<const ArchivItem_BitmapBase*>(archive.get(MAPPIC_GATE_OPEN % MAX_PICTURES_PER_FILE));
    if(!gate || !gatePalette)
        return false;
    for(int step = 0; step < NUM_OPEN_GATES; step++)
    {
        constexpr int firstColor = 248;
        ArchivItem_Palette stepPalette = *gatePalette;
        for(int i = 0; i < NUM_OPEN_GATES; i++)
            stepPalette.set(firstColor + i, gatePalette->get(firstColor + (i + step) % NUM_OPEN_GATES));
        pictures[FILE_OPEN_GATE].push_back(convertPicture(*gate, stepPalette));
    }
    return true;
}

void loadEditorPictures()
{
    pictures[FILE_EDITOR].clear();
    Archiv archive;
    if(!loadArchive(RTTRCONFIG.expandPath("<RTTR_RTTR>/editor/not_removable.bmp"), archive))
        return;
    const auto* item = dynamic_cast<const ArchivItem_BitmapBase*>(archive.get(0));
    if(!item || !item->getPalette())
        return;
    Picture picture = convertPicture(*item, *item->getPalette());
    for(unsigned y = 0; y < picture.size.y; y++)
    {
        for(unsigned x = 0; x < picture.size.x; x++)
        {
            // Color 0 is transparent
            if(item->getPixelClrIdx(x, y) == 0)
                picture.pixels.set(x, y, ColorBGRA(0, 0, 0, 0));
        }
    }
    pictures[FILE_EDITOR].push_back(std::move(picture));
}

std::optional<ArchivItem_Palette> readPalette(const boost::filesystem::path& file)
{
    Archiv archive;
    if(!loadArchive(global::gameDataFilePath / file, archive))
        return std::nullopt;
    const ArchivItem_Palette* palette = findPalette(file, archive);
    return palette ? std::make_optional(*palette) : std::nullopt;
}

bool loadPalette(const boost::filesystem::path& file, PaletteId id)
{
    const auto palette = readPalette(file);
    if(!palette)
        return false;
    palettes[id] = *palette;
    return true;
}

const ArchivItem_Palette& getPalette(PaletteId id)
{
    return palettes[id];
}
