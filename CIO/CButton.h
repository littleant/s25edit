// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "defines.h"
#include <SDL.h>
#include <functional>
#include <string>

class CButton
{
public:
    /// @param color One of BUTTON_GREY etc.
    /// @param picture Shown instead of the text
    CButton(std::function<void()> onClick, Position pos, Extent size, int color, std::string text = "",
            int picture = -1);

    Position getPos() const { return pos_; }
    void setPos(Position pos) { pos_ = pos; }
    Extent getSize() const { return size_; }
    void setText(std::string text) { text_ = std::move(text); }
    void onMouseMotion(const SDL_MouseMotionEvent& motion);
    void onMouseButton(const SDL_MouseButtonEvent& button);
    void draw(Position parentOrigin) const;

private:
    Rect getRect() const { return Rect(pos_, size_); }

    Position pos_;
    Extent size_;
    int color_;
    std::string text_;
    int picture_;
    std::function<void()> onClick_;
    bool isHovered_ = false;
    bool isPressed_ = false;
};
