// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CTextfield.h"
#include "../Pictures.h"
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

CTextfield::CTextfield(Position pos, unsigned cols, unsigned maxLength, FontSize fontsize, FontColor text_color)
    : textObj(std::make_unique<CFont>("", pos, fontsize, text_color)),
      // One more character for the cursor
      size_(getAverageWidth(cols + 1, fontsize) + 2 * padding, getLineHeight(fontsize) + 2 * padding),
      maxLength_(maxLength), isActive_(false)
{}

Position CTextfield::getPos() const
{
    return textObj->getPos();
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
    text_ += s25util::utf8to32(text);
    if(text_.size() > maxLength_)
        text_.resize(maxLength_);
}

void CTextfield::onMouseButton(const SDL_MouseButtonEvent& button)
{
    // A press on the field activates it, a press anywhere else deactivates it
    if(button.button == SDL_BUTTON_LEFT && button.state == SDL_PRESSED)
        isActive_ = isPointInRect(button.x, button.y, Rect(getPos(), size_));
}

void CTextfield::onKey(const SDL_KeyboardEvent& key)
{
    if(isActive_ && key.type == SDL_KEYDOWN && key.keysym.sym == SDLK_BACKSPACE && !text_.empty())
        text_.pop_back();
}

void CTextfield::onTextInput(const SDL_TextInputEvent& input)
{
    if(isActive_)
        addText(input.text);
}

void CTextfield::draw(Position parentOrigin)
{
    const Position absPos = parentOrigin + getPos();
    const Rect area(absPos, size_);

    // Update cursor blink state
    static unsigned lastTime = 0; // Shared timer is OK here
    if(isActive_)
    {
        const unsigned currentTime = SDL_GetTicks();
        if(lastTime == 0)
            lastTime = currentTime;
        if(currentTime - lastTime > 500)
        {
            lastTime = currentTime;
            showsCursor_ = !showsCursor_;
        }
    } else
    {
        showsCursor_ = false;
    }

    drawRect(area, 0xFF000000);

    std::u32string displayText = text_;
    if(showsCursor_ && isActive_)
        displayText += U'>';

    // The end is where the user types, but the beginning says more about the text
    const unsigned maxWidth = size_.x - 2 * padding;
    while(CFont::getTextWidth(s25util::utf32to8(displayText), textObj->getFontsize()) > maxWidth)
        displayText.erase(isActive_ ? displayText.begin() : std::prev(displayText.end()));

    textObj->setText(s25util::utf32to8(displayText));
    textObj->draw(parentOrigin + Position(padding, 2 * padding));
}
