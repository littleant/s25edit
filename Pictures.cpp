// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Pictures.h"
#include "CSurface.h"
#include "defines.h"
#include "globals.h"
#include <libsiedler2/Archiv.h>
#include <libsiedler2/ArchivItem_BitmapBase.h>
#include <libsiedler2/ArchivItem_Bitmap_Player.h>
#include <libsiedler2/ArchivItem_Bitmap_Shadow.h>
#include <libsiedler2/ArchivItem_Font.h>
#include <libsiedler2/ArchivItem_Palette.h>
#include <libsiedler2/ErrorCodes.h>
#include <libsiedler2/libsiedler2.h>
#include <iostream>
#include <utility>

using libsiedler2::Archiv;
using libsiedler2::ArchivItem_Bitmap_Player;
using libsiedler2::ArchivItem_BitmapBase;
using libsiedler2::ArchivItem_Palette;
using libsiedler2::BobType;

namespace {
bool loadArchive(const boost::filesystem::path& file, Archiv& archive)
{
    // The pictures only contain color numbers, so this palette is not used for them. The first color is transparent.
    // Shadows need any white color.
    ArchivItem_Palette palette;
    palette.set(255, libsiedler2::ColorRGB(255, 255, 255));
    std::cout << "\nLoading file: " << file.string() << "...";
    if(const int errorCode = libsiedler2::load(global::gameDataFilePath / file, archive, &palette))
    {
        std::cout << "failure: " << libsiedler2::getErrorString(errorCode);
        return false;
    }
    return true;
}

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

bobPAL convertPalette(const ArchivItem_Palette& palette)
{
    bobPAL result;
    for(unsigned i = 0; i < result.colors.size(); i++)
    {
        const auto color = palette.get(i);
        result.colors[i] = {color.r, color.g, color.b, 255};
    }
    return result;
}

/// Add a picture. The parts in the color of the player start with the given color number of the palette
bool addPicture(const ArchivItem_BitmapBase& picture, const bobPAL& palette, unsigned& index,
                int playerColor = PLAYER_BLUE)
{
    if(index >= global::bmpArray.size())
        return false;
    bobBMP& result = global::bmpArray[index];
    result.nx = picture.getNx();
    result.ny = picture.getNy();
    result.w = picture.getWidth();
    result.h = picture.getHeight();
    result.surface = makePalSurface(result.w, result.h, palette.colors);
    if(!result.surface)
        return false;
    const auto* playerPicture = dynamic_cast<const ArchivItem_Bitmap_Player*>(&picture);
    for(unsigned y = 0; y < result.h; y++)
    {
        Uint8* row = static_cast<Uint8*>(result.surface->pixels) + y * result.surface->pitch;
        for(unsigned x = 0; x < result.w; x++)
        {
            if(playerPicture && playerPicture->isPlayerColor(x, y))
                row[x] = static_cast<Uint8>(playerColor + playerPicture->getPlayerColorIdx(x, y));
            else
                row[x] = picture.getPixelClrIdx(x, y);
        }
    }
    const BobType type = picture.getBobType();
    if(type == BobType::BitmapRLE || type == BobType::BitmapPlayer)
        SDL_SetColorKey(result.surface.get(), SDL_TRUE, SDL_MapRGB(result.surface->format, 0, 0, 0));
    index++;
    return true;
}

/// Add each character in all colors
bool addFont(const libsiedler2::ArchivItem_Font& font, const bobPAL& palette, unsigned& index)
{
    // The list of pictures has no space for the others
    constexpr unsigned maxCharacters = 115;
    unsigned numCharacters = 0;
    for(unsigned i = 0; i < font.size() && numCharacters < maxCharacters; i++)
    {
        const auto* character = dynamic_cast<const ArchivItem_BitmapBase*>(font[i]);
        if(!character)
            continue;
        numCharacters++;
        // Same order as FontColor
        for(const int color :
            {PLAYER_BLUE, PLAYER_RED, PLAYER_ORANGE, PLAYER_GREEN, PLAYER_MINTGREEN, PLAYER_YELLOW, PLAYER_RED_BRIGHT})
        {
            if(!addPicture(*character, palette, index, color))
                return false;
        }
    }
    return true;
}
} // namespace

bool loadPictures(const boost::filesystem::path& file, unsigned& index, unsigned defaultPalette)
{
    Archiv archive;
    if(!loadArchive(file, archive))
        return false;
    const ArchivItem_Palette* ownPalette = findPalette(file, archive);
    const bobPAL palette = ownPalette ? convertPalette(*ownPalette) : global::palArray[defaultPalette];
    for(unsigned i = 0; i < archive.size(); i++)
    {
        const auto* item = archive[i];
        if(!item || item->getBobType() == BobType::BitmapShadow)
            continue;
        if(const auto* font = dynamic_cast<const libsiedler2::ArchivItem_Font*>(item))
        {
            if(!addFont(*font, palette, index))
                return false;
        } else if(const auto* picture = dynamic_cast<const ArchivItem_BitmapBase*>(item))
        {
            if(!addPicture(*picture, palette, index))
                return false;
        }
    }
    return true;
}

bool loadPalette(const boost::filesystem::path& file, unsigned index)
{
    Archiv archive;
    if(!loadArchive(file, archive))
        return false;
    const ArchivItem_Palette* palette = findPalette(file, archive);
    if(!palette)
        return false;
    global::palArray[index] = convertPalette(*palette);
    return true;
}

bool loadTerrainPicture(const boost::filesystem::path& file, unsigned& index)
{
    const unsigned first = index;
    if(!loadPictures(file, index, PAL_RESOURCE) || index >= global::bmpArray.size())
        return false;
    bobBMP& picture = global::bmpArray[first];
    bobBMP& rgbPicture = global::bmpArray[index];
    rgbPicture.w = picture.w;
    rgbPicture.h = picture.h;
    rgbPicture.surface = makeRGBSurface(picture.w, picture.h);
    if(!rgbPicture.surface)
        return false;
    for(SDL_Surface* surface : {picture.surface.get(), rgbPicture.surface.get()})
        SDL_SetColorKey(surface, SDL_TRUE, SDL_MapRGB(surface->format, 0, 0, 0));
    CSurface::Draw(rgbPicture.surface, picture.surface);
    index++;
    return true;
}
