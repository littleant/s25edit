// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "Rect.h"
#include "defines.h"
#include <SDL.h>
#include <functional>

/// Picture that can react to clicks
class CPicture
{
public:
    /// @param maxSize If given, the picture is centered in this area and scaled down if it is larger
    CPicture(Position pos, int picture, Extent maxSize = {0, 0});

    void setPicture(int picture);
    void setVisible(bool isVisible) { isVisible_ = isVisible; }
    /// @param mouseArea Area in which the picture reacts to the mouse. It can be larger than the picture
    void setOnClick(std::function<void()> onClick, const Rect& mouseArea);
    void onMouseMotion(const SDL_MouseMotionEvent& motion);
    void onMouseButton(const SDL_MouseButtonEvent& button);
    void draw(Position parentOrigin) const;

private:
    Position pos_;
    Extent maxSize_;
    int picture_ = -1;
    /// Where the picture is drawn
    Rect area_;
    std::function<void()> onClick_;
    Rect mouseArea_;
    bool isPressed_ = false;
    bool isVisible_ = true;
};
