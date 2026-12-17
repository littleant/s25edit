// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CButton.h"
#include "../Pictures.h"
#include "CFont.h"
#include "CollisionDetection.h"
#include <stdexcept>
#include <utility>

namespace {
struct ButtonPictures
{
    int normal, hovered, background;
};

ButtonPictures getButtonPictures(int color)
{
    switch(color)
    {
        case BUTTON_GREY: return {BUTTON_GREY_DARK, BUTTON_GREY_BRIGHT, BUTTON_GREY_BACKGROUND};
        case BUTTON_RED1: return {BUTTON_RED1_DARK, BUTTON_RED1_BRIGHT, BUTTON_RED1_BACKGROUND};
        case BUTTON_GREEN1: return {BUTTON_GREEN1_DARK, BUTTON_GREEN1_BRIGHT, BUTTON_GREEN1_BACKGROUND};
        case BUTTON_GREEN2: return {BUTTON_GREEN2_DARK, BUTTON_GREEN2_BRIGHT, BUTTON_GREEN2_BACKGROUND};
        case BUTTON_RED2: return {BUTTON_RED2_DARK, BUTTON_RED2_BRIGHT, BUTTON_RED2_BACKGROUND};
        case BUTTON_STONE: return {BUTTON_STONE_DARK, BUTTON_STONE_BRIGHT, BUTTON_STONE_BACKGROUND};
        default: throw std::invalid_argument("Invalid color of a button");
    }
}
} // namespace

CButton::CButton(std::function<void()> onClick, Position pos, Extent size, int color, std::string text, int picture)
    : pos_(pos), size_(size), color_(color), text_(std::move(text)), picture_(picture), onClick_(std::move(onClick))
{}

void CButton::onMouseMotion(const SDL_MouseMotionEvent& motion)
{
    isHovered_ = isPointInRect(motion.x, motion.y, getRect());
    // Without the left mouse button held, a press is over, even if its release didn't arrive
    if((motion.state & SDL_BUTTON_LMASK) == 0)
        isPressed_ = false;
}

void CButton::onMouseButton(const SDL_MouseButtonEvent& button)
{
    if(button.button != SDL_BUTTON_LEFT)
        return;
    const bool isOnButton = isPointInRect(button.x, button.y, getRect());
    if(button.state == SDL_PRESSED)
        isPressed_ = isOnButton;
    else if(std::exchange(isPressed_, false) && isOnButton && onClick_)
        onClick_();
}

void CButton::draw(Position parentOrigin) const
{
    const Position absPos = parentOrigin + pos_;
    const ButtonPictures pictures = getButtonPictures(color_);
    drawButtonBox(Rect(absPos, size_), isPressed_, pictures.background,
                  (isHovered_ && !isPressed_) ? pictures.hovered : pictures.normal);

    if(picture_ >= 0)
    {
        const Texture& texture = getTexture(picture_);
        texture.draw(absPos + size_ / 2 - Position(texture.getSize()) / 2);
    } else
    {
        const Extent textSize(CFont::getTextWidth(text_, FontSize::Medium), getFontHeight(FontSize::Medium));
        CFont::draw(text_, absPos + (Position(size_) - textSize) / 2, FontSize::Medium);
    }
}
