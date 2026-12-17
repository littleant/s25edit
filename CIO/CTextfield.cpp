// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CTextfield.h"
#include "../Texture.h"
#include "../globals.h"
#include "CFont.h"
#include "CollisionDetection.h"
#include "s25util/utf8.h"
#include <iterator>

/// Distance between the border and the text
constexpr int padding = 2;

/// Width of a text with letters of average width
static unsigned getAverageWidth(unsigned numCharacters, FontSize fontsize)
{
    const std::string letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    return numCharacters * CFont::getTextWidth(letters, fontsize) / static_cast<unsigned>(letters.size());
}

CTextfield::CTextfield(Position pos, unsigned cols, unsigned maxLength, FontSize fontsize, FontColor text_color,
                       int bg_color, bool button_style)
    : textObj(std::make_unique<CFont>("", pos, fontsize, text_color)),
      // One more character for the cursor
      size_(getAverageWidth(cols + 1, fontsize) + 2 * padding, getLineHeight(fontsize) + 2 * padding),
      maxLength_(maxLength), active(false), button_style(button_style)
{
    setColor(bg_color);
}

Position CTextfield::getPos() const
{
    return textObj->getPos();
}

void CTextfield::setPos(Position pos)
{
    textObj->setPos(pos);
}

void CTextfield::setColor(int color)
{
    switch(color)
    {
        case BUTTON_GREY:
            pic_foreground = BUTTON_GREY_DARK;
            pic_background = BUTTON_GREY_BACKGROUND;
            break;

        case BUTTON_RED1:
            pic_foreground = BUTTON_RED1_DARK;
            pic_background = BUTTON_RED1_BACKGROUND;
            break;

        case BUTTON_GREEN1:
            pic_foreground = BUTTON_GREEN1_DARK;
            pic_background = BUTTON_GREEN1_BACKGROUND;
            break;

        case BUTTON_GREEN2:
            pic_foreground = BUTTON_GREEN2_DARK;
            pic_background = BUTTON_GREEN2_BACKGROUND;
            break;

        case BUTTON_RED2:
            pic_foreground = BUTTON_RED2_DARK;
            pic_background = BUTTON_RED2_BACKGROUND;
            break;

        case BUTTON_STONE:
            pic_foreground = BUTTON_STONE_DARK;
            pic_background = BUTTON_STONE_BACKGROUND;
            break;

        default:
            pic_foreground = -1;
            pic_background = -1;
            break;
    }
}

void CTextfield::setTextColor(FontColor color)
{
    textObj->setColor(color);
}

void CTextfield::setText(const std::string& text)
{
    text_.clear();
    addText(text);
    initialText_ = text_;
}

std::string CTextfield::getText() const
{
    return s25util::utf32to8(text_);
}

void CTextfield::addText(const std::string& text)
{
    text_ += s25util::utf8to32(s25util::ansiToUTF8(text));
    if(text_.size() > maxLength_)
        text_.resize(maxLength_);
}

void CTextfield::setMouseData(SDL_MouseButtonEvent button)
{
    // left button is pressed
    if(button.button == SDL_BUTTON_LEFT)
    {
        // if mouse button is pressed ON the textfield, set active=true
        if(button.state == SDL_PRESSED)
        {
            active = isPointInRect(button.x, button.y, Rect(getPos(), size_));
        }
    }
}

void CTextfield::setKeyboardData(const SDL_KeyboardEvent& key)
{
    if(active && key.type == SDL_KEYDOWN && key.keysym.sym == SDLK_BACKSPACE && !text_.empty())
        text_.pop_back();
}

void CTextfield::setTextInput(const SDL_TextInputEvent& input)
{
    if(active)
        addText(input.text);
}

void CTextfield::draw(Position parentOrigin)
{
    const Position absPos = parentOrigin + getPos();
    const Rect area(absPos, size_);

    // Update cursor blink state
    static Uint32 lastTime = 0; // Shared timer is OK here
    if(active)
    {
        const Uint32 currentTime = SDL_GetTicks();
        if(lastTime == 0)
            lastTime = currentTime;
        if(currentTime - lastTime > 500)
        {
            lastTime = currentTime;
            blinking_chiffre = !blinking_chiffre;
        }
    } else
    {
        blinking_chiffre = false;
    }

    // Draw the background / foreground
    if(pic_background >= 0 && pic_foreground >= 0)
    {
        if(button_style)
            drawButtonBox(area, active, pic_background, pic_foreground);
        else
            getBmpTexture(pic_foreground).drawTiled(area);
    } else
    {
        // Fill with black
        drawRect(area, 0xFF000000);
    }

    std::u32string displayText = text_;
    if(blinking_chiffre && active)
        displayText += U'>';

    // The end is where the user types, but the beginning says more about the text
    const unsigned maxWidth = size_.x - 2 * padding;
    while(CFont::getTextWidth(s25util::utf32to8(displayText), textObj->getFontsize()) > maxWidth)
        displayText.erase(active ? displayText.begin() : std::prev(displayText.end()));

    textObj->setText(s25util::utf32to8(displayText));
    textObj->draw(parentOrigin + Position(padding, 2 * padding));
}
