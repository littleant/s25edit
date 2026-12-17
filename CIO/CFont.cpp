// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CFont.h"
#include "../CSurface.h"
#include "../Pictures.h"
#include "../Texture.h"
#include "../globals.h"
#include "CollisionDetection.h"
#include "RttrConfig.h"
#include "files.h"
#include "s25util/utf8.h"
#include <libsiedler2/Archiv.h>
#include <libsiedler2/ArchivItem_BitmapBase.h>
#include <libsiedler2/ArchivItem_Font.h>
#include <map>
#include <stdexcept>
#include <tuple>
#include <utility>

CFont::CFont(std::string text, Position pos, FontSize fontsize, FontColor color)
    : pos_(pos), string_(std::move(text)), fontsize_(fontsize), color_(color), initialColor_(color), clickedParam(0)
{}

Extent CFont::getSize() const
{
    return Extent(getTextWidth(string_, fontsize_), getLineHeight(fontsize_));
}

void CFont::setColor(FontColor color)
{
    initialColor_ = color_ = color;
}

void CFont::onMouseButton(SDL_MouseButtonEvent button, const Rect& clickArea)
{
    if(!callback)
        return;
    // left button is pressed
    if(button.button == SDL_BUTTON_LEFT)
    {
        if(isPointInRect(button.x, button.y, clickArea))
        {
            if(button.state == SDL_PRESSED && getColor() == initialColor_)
            {
                const auto tmpInitialColor = initialColor_;
                setColor(FontColor::Orange);
                initialColor_ = tmpInitialColor;
            } else if(button.state == SDL_RELEASED && getColor() == FontColor::Orange)
            {
                callback(clickedParam);
            }
        } else if(getColor() != initialColor_)
            setColor(initialColor_);
    }
}

namespace {
struct Glyph
{
    SdlSurface surface;
    Texture texture;
};

/// Contains one font for each FontSize
libsiedler2::Archiv fonts;
std::map<std::tuple<FontSize, FontColor, char32_t>, Glyph> glyphs;

const libsiedler2::ArchivItem_BitmapBase& getPicture(char32_t c, FontSize fontsize)
{
    const auto& font = static_cast<const libsiedler2::ArchivItem_Font&>(*fonts[static_cast<unsigned>(fontsize)]);
    // Characters missing in the font are shown as the official replacement character
    for(const char32_t character : {c, U'\uFFFD', U'?'})
    {
        if(character < font.size() && font[character])
            return dynamic_cast<const libsiedler2::ArchivItem_BitmapBase&>(*font[character]);
    }
    throw std::runtime_error("The font has no question mark");
}

int getPaletteColor(FontColor color)
{
    switch(color)
    {
        case FontColor::Blue: return PLAYER_BLUE;
        case FontColor::Red: return PLAYER_RED;
        case FontColor::Orange: return PLAYER_ORANGE;
        case FontColor::Green: return PLAYER_GREEN;
        case FontColor::MintGreen: return PLAYER_MINTGREEN;
        case FontColor::Yellow: return PLAYER_YELLOW;
        case FontColor::BrightRed: return PLAYER_RED_BRIGHT;
    }
    return PLAYER_YELLOW;
}

/// The fonts contain thousands of characters, so only those that are used get converted
Glyph& getGlyph(char32_t c, FontSize fontsize, FontColor color)
{
    Glyph& glyph = glyphs[std::make_tuple(fontsize, color, c)];
    if(!glyph.surface)
        glyph.surface = makeSurface(getPicture(c, fontsize), global::palArray[PAL_RESOURCE], getPaletteColor(color));
    return glyph;
}

const Texture& getGlyphTexture(char32_t c, FontSize fontsize, FontColor color)
{
    Glyph& glyph = getGlyph(c, fontsize, color);
    if(!glyph.texture.isValid())
        glyph.texture.load(glyph.surface.get());
    return glyph.texture;
}

std::u32string getCharacters(const std::string& text)
{
    // File names aren't always valid UTF-8 on Linux
    return s25util::utf8to32(s25util::ansiToUTF8(text));
}
} // namespace

unsigned getFontHeight(FontSize size)
{
    return getPicture(U'A', size).getHeight();
}

unsigned getLineHeight(FontSize size)
{
    switch(size)
    {
        case FontSize::Small: return getFontHeight(size) + 1;
        case FontSize::Medium: return getFontHeight(size) + 2;
        case FontSize::Large: break;
    }
    return getFontHeight(size) + 3;
}

bool CFont::loadFonts()
{
    glyphs.clear();
    if(!loadArchive(RTTRCONFIG.expandPath(s25::folders::assetsBase) / "fonts.lst", fonts))
        return false;
    for(const FontSize size : {FontSize::Small, FontSize::Medium, FontSize::Large})
    {
        if(!dynamic_cast<const libsiedler2::ArchivItem_Font*>(fonts.get(static_cast<unsigned>(size))))
            return false;
    }
    return true;
}

void CFont::draw(Position parentOrigin) const
{
    if(string_.empty())
        return;
    draw(string_, parentOrigin + pos_, fontsize_, color_, FontAlign::Left);
}

void CFont::draw(const std::string& string, Position pos, FontSize fontsize, FontColor color, FontAlign align)
{
    if(string.empty())
        return;

    const unsigned totalWidth = getTextWidth(string, fontsize);
    // Apply alignment
    switch(align)
    {
        case FontAlign::Middle: pos.x -= static_cast<int>(totalWidth / 2); break;
        case FontAlign::Right: pos.x -= static_cast<int>(totalWidth); break;
        case FontAlign::Left: break; // no adjustment
    }

    // Draw each character as a textured quad
    Position curPos = pos;
    for(const char32_t c : getCharacters(string))
    {
        const Texture& tex = getGlyphTexture(c, fontsize, color);
        tex.draw(curPos);
        curPos.x += static_cast<int>(tex.getSize().x);
    }
}

void CFont::writeText(SDL_Surface* destination, const std::string& string, Position pos, FontSize fontsize,
                      FontColor color)
{
    for(const char32_t c : getCharacters(string))
    {
        SDL_Surface* picture = getGlyph(c, fontsize, color).surface.get();
        if(!picture || pos.x + picture->w > destination->w || pos.y + picture->h > destination->h)
            return;
        CSurface::Draw(destination, picture, pos.x, pos.y);
        pos.x += picture->w;
    }
}

unsigned CFont::getTextWidth(const std::string& string, FontSize fontsize)
{
    unsigned width = 0;
    for(const char32_t c : getCharacters(string))
        width += getPicture(c, fontsize).getWidth();
    return width;
}
