// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "defines.h"
#include <SDL.h>
#include <memory>
#include <string>

class CFont;

class CTextfield
{
    friend class CDebug;

private:
    void addText(const std::string& text);

    std::unique_ptr<CFont> textObj;
    Extent size_;
    unsigned maxLength_;
    int pic_background;
    int pic_foreground;
    std::u32string text_;
    /// Text before the user changed it
    std::u32string initialText_;
    // if active, keyboard data will be delivered and the cursor is blinking
    bool active;
    // if true, the textfield looks like a button
    bool button_style;
    // Cursor blink state
    bool blinking_chiffre = false;

public:
    /// @param cols Width of the field in characters
    /// @param maxLength Maximum number of characters. If they don't fit into the field, only a part is shown
    CTextfield(Position pos, unsigned cols, unsigned maxLength, FontSize fontsize = FontSize::Large,
               FontColor text_color = FontColor::Yellow, int bg_color = -1, bool button_style = false);
    // Access
    Position getPos() const;
    void setPos(Position pos);
    Extent getSize() const { return size_; };
    void setText(const std::string& text);
    /// Whether the user changed the text. A text that was too long for the field or not valid UTF-8 differs from
    /// getText() even if it wasn't changed
    bool isTextChanged() const { return text_ != initialText_; }
    void setActive() { active = true; }
    void setInactive() { active = false; }
    bool isActive() const { return active; }
    void setMouseData(SDL_MouseButtonEvent button);
    void setKeyboardData(const SDL_KeyboardEvent& key);
    void setTextInput(const SDL_TextInputEvent& input);
    void draw(Position parentOrigin);
    void setColor(int color);
    void setTextColor(FontColor color);
    std::string getText() const;
};
