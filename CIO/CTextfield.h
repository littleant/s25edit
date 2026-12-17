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
private:
    void addText(const std::string& text);

    std::unique_ptr<CFont> textObj;
    Extent size_;
    unsigned maxLength_;
    std::u32string text_;
    /// Text before the user changed it
    std::u32string initialText_;
    /// Whether the user types in this field
    bool isActive_;
    /// The cursor is only shown half of the time, so that it blinks
    bool showsCursor_ = false;

public:
    /// @param cols Width of the field in characters
    /// @param maxLength Maximum number of characters. If they don't fit into the field, only a part is shown
    CTextfield(Position pos, unsigned cols, unsigned maxLength, FontSize fontsize = FontSize::Large,
               FontColor text_color = FontColor::Yellow);
    // Access
    Position getPos() const;
    Extent getSize() const { return size_; };
    void setText(const std::string& text);
    /// Whether the user changed the text. A text that was too long for the field or not valid UTF-8 differs from
    /// getText() even if it wasn't changed
    bool isTextChanged() const { return text_ != initialText_; }
    void setInactive() { isActive_ = false; }
    bool isActive() const { return isActive_; }
    void onMouseButton(const SDL_MouseButtonEvent& button);
    void onKey(const SDL_KeyboardEvent& key);
    void onTextInput(const SDL_TextInputEvent& input);
    void draw(Position parentOrigin);
    std::string getText() const;
};
