// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CDropDown.h"
#include "../Pictures.h"
#include "CFont.h"
#include "CollisionDetection.h"
#include <algorithm>
#include <utility>

static constexpr FontSize fontSize = FontSize::Medium;
static constexpr unsigned maxVisibleItems = 15;

CDropDown::CDropDown(Position pos, Extent size, std::function<void(unsigned)> onSelect)
    : pos_(pos), size_(size), onSelect_(std::move(onSelect)),
      arrowButton_(nullptr, pos + Position(size.x - size.y, 0), Extent::all(size.y), BUTTON_GREY, "",
                   PICTURE_SMALL_ARROW_DOWN)
{
    setItems({}, std::nullopt);
}

void CDropDown::setItems(std::vector<std::string> items, std::optional<unsigned> selection)
{
    items_ = std::move(items);
    selection_ = selection;
    const Rect listRect = getListRect();
    list_ = std::make_unique<CSelectBox>(listRect.getOrigin(), listRect.getSize(), fontSize, BUTTON_GREY_DARK);
    for(unsigned i = 0; i < items_.size(); i++)
        list_->addOption(items_[i], [this, i] { select(i); });
}

Rect CDropDown::getListRect() const
{
    const unsigned numVisibleItems = std::min(static_cast<unsigned>(items_.size()), maxVisibleItems);
    return Rect(pos_ + Position(0, size_.y + 2),
                Extent(size_.x, CSelectBox::getHeightForLines(numVisibleItems, fontSize)));
}

void CDropDown::select(unsigned index)
{
    isOpen_ = false;
    selection_ = index;
    onSelect_(index);
}

void CDropDown::onMouseMotion(const SDL_MouseMotionEvent& motion)
{
    arrowButton_.onMouseMotion(motion);
    if(isOpen_)
        list_->onMouseMotion(motion);
}

bool CDropDown::onMouseButton(const SDL_MouseButtonEvent& button)
{
    arrowButton_.onMouseButton(button);
    if(button.button != SDL_BUTTON_LEFT)
        return false;

    const Position mousePos(button.x, button.y);
    const bool isInList = isOpen_ && isPointInRect(mousePos, getListRect());
    if(button.state == SDL_PRESSED && !isInList)
    {
        // A click anywhere else closes the list. Other lists have to close too, so they also need this event
        isOpen_ = !isOpen_ && isPointInRect(mousePos, Rect(pos_, size_));
        if(isOpen_ && selection_)
            list_->scrollToEntry(static_cast<int>(*selection_));
        return false;
    }
    if(isOpen_)
        list_->onMouseButton(button);
    return isInList;
}

bool CDropDown::onMouseWheel(const SDL_MouseWheelEvent& wheel, Position mousePos)
{
    if(!isOpen_ || !isPointInRect(mousePos, getListRect()))
        return false;
    list_->onMouseWheel(wheel, mousePos);
    return true;
}

void CDropDown::draw(Position parentOrigin) const
{
    const Position absPos = parentOrigin + pos_;
    drawButtonBox(Rect(absPos, Extent(size_.x - size_.y, size_.y)), true, BUTTON_GREY_BACKGROUND, BUTTON_GREY_DARK);
    if(selection_)
    {
        const int textY = (static_cast<int>(size_.y) - static_cast<int>(getFontHeight(fontSize))) / 2;
        CFont::draw(items_[*selection_], absPos + Position(4, textY), fontSize);
    }
    arrowButton_.draw(parentOrigin);
}

void CDropDown::drawList(Position parentOrigin) const
{
    if(isOpen_)
        list_->draw(parentOrigin);
}
