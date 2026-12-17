// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "defines.h"
#include <SDL.h>
#include <functional>
#include <memory>
#include <string>

/// Height of the letters without those parts that go below the line
unsigned getFontHeight(FontSize size);
/// Height of 1 line for the given font including vertical spacing
unsigned getLineHeight(FontSize size);

/// Text on the screen. All strings are UTF-8
class CFont
{
    friend class CDebug;

private:
    Position pos_; ///< Position of the text (top-left)
    std::string string_;
    FontSize fontsize_;
    FontColor color_, initialColor_;
    std::function<void(int)> callback;
    int clickedParam;

public:
    CFont(std::string text, Position pos = {0, 0}, FontSize fontsize = FontSize::Small,
          FontColor color = FontColor::Yellow);
    // Access
    Position getPos() const { return pos_; }
    Extent getSize() const;
    void setPos(Position pos) { pos_ = pos; }
    FontSize getFontsize() const { return fontsize_; }
    void setFontsize(FontSize fontsize) { fontsize_ = fontsize; }
    void setColor(FontColor color);
    FontColor getColor() const { return color_; }
    void setText(std::string text) { string_ = std::move(text); }
    void setCallback(std::function<void(int)> callback, int param)
    {
        this->callback = std::move(callback);
        clickedParam = param;
    }
    void unsetCallback()
    {
        callback = nullptr;
        clickedParam = 0;
    }
    void onMouseButton(SDL_MouseButtonEvent button) { onMouseButton(button, Rect(pos_, getSize())); }
    /// Handle a click in a custom clickable area (e.g. a full row), in the same coordinate system as pos_
    void onMouseButton(SDL_MouseButtonEvent button, const Rect& clickArea);

    /// Draw this font's text at the given absolute position
    void draw(Position parentOrigin) const;

    /// Draw text directly
    /// @param pos  Absolute position (top-left of the text, adjusted for alignment).
    static void draw(const std::string& string, Position pos, FontSize fontsize = FontSize::Small,
                     FontColor color = FontColor::Yellow, FontAlign align = FontAlign::Left);

    /// Draw text onto a surface, as long as it fits on it
    static void writeText(SDL_Surface* destination, const std::string& string, Position pos,
                          FontSize fontsize = FontSize::Small, FontColor color = FontColor::Yellow);

    /// Load the fonts. Must be called before using any text
    static bool loadFonts();

    /// Compute the pixel width of a string without drawing it.
    static unsigned getTextWidth(const std::string& string, FontSize fontsize);
};
