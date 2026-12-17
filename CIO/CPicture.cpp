// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CPicture.h"
#include "../Pictures.h"
#include "CollisionDetection.h"
#include <utility>

CPicture::CPicture(Position pos, int picture, Extent maxSize) : pos_(pos), maxSize_(maxSize)
{
    setPicture(picture);
}

void CPicture::setPicture(int picture)
{
    picture_ = picture;
    Extent size(getPicture(picture).getSize());
    area_ = Rect(pos_, size);
    if(maxSize_.x == 0 || size.x == 0 || size.y == 0)
        return;
    if(size.x > maxSize_.x)
        size = Extent(maxSize_.x, size.y * maxSize_.x / size.x);
    if(size.y > maxSize_.y)
        size = Extent(size.x * maxSize_.y / size.y, maxSize_.y);
    area_ = Rect(pos_ + Position(maxSize_ - size) / 2, size);
}

void CPicture::setOnClick(std::function<void()> onClick, const Rect& mouseArea)
{
    onClick_ = std::move(onClick);
    mouseArea_ = mouseArea;
}

void CPicture::onMouseMotion(const SDL_MouseMotionEvent& motion)
{
    // Without the left mouse button held, a press is over, even if its release didn't arrive
    if((motion.state & SDL_BUTTON_LMASK) == 0)
        isPressed_ = false;
}

void CPicture::onMouseButton(const SDL_MouseButtonEvent& button)
{
    if(button.button != SDL_BUTTON_LEFT || !onClick_)
        return;
    const bool isOnPicture = isPointInRect(button.x, button.y, mouseArea_);
    if(button.state == SDL_PRESSED)
        isPressed_ = isOnPicture;
    else if(std::exchange(isPressed_, false) && isOnPicture)
        onClick_();
}

void CPicture::draw(Position parentOrigin) const
{
    if(!isVisible_)
        return;
    const Texture& texture = getTexture(picture_);
    const Rect area(parentOrigin + area_.getOrigin(), area_.getSize());
    if(area.getSize() == texture.getSize())
        texture.draw(area);
    else
        texture.drawSmooth(area);
}
