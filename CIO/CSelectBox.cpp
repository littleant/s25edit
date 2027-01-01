// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CSelectBox.h"
#include "../Pictures.h"
#include "CFont.h"
#include "CollisionDetection.h"
#include <algorithm>
#include <cmath>
#include <utility>

CSelectBox::CSelectBox(Position pos, Extent size, FontSize fontsize, int background)
    : pos_(pos), size_(size), fontsize_(fontsize), background_(background),
      scrollUpButton_([this] { scrollBy(-1); }, {}, Extent::all(scrollButtonSize), BUTTON_GREY, "",
                      PICTURE_SMALL_ARROW_UP),
      scrollDownButton_([this] { scrollBy(1); }, {}, Extent::all(scrollButtonSize), BUTTON_GREY, "",
                        PICTURE_SMALL_ARROW_DOWN)
{
    placeScrollButtons();
}

unsigned CSelectBox::getHeightForLines(unsigned numLines, FontSize fontsize)
{
    return numLines * getLineHeight(fontsize) + textPadding;
}

void CSelectBox::placeScrollButtons()
{
    const Position lowerRight = Position(size_) - Position::all(1 + scrollButtonSize);
    scrollUpButton_.setPos(Position(lowerRight.x, 0));
    scrollDownButton_.setPos(lowerRight);
}

void CSelectBox::addOption(std::string text, std::function<void()> onSelect)
{
    entries_.push_back({std::move(text), std::move(onSelect)});
}

void CSelectBox::setSize(Extent size)
{
    size_ = size;
    placeScrollButtons();
    // Re-clamp the scroll position to the new page size (a taller box may not stay scrolled as far down)
    scrollBy(0);
}

int CSelectBox::getPageSize() const
{
    return std::max(1, (static_cast<int>(size_.y) - textPadding) / static_cast<int>(getLineHeight(fontsize_)));
}

int CSelectBox::getMaxScrollPos() const
{
    return std::max(0, static_cast<int>(entries_.size()) - getPageSize());
}

void CSelectBox::scrollBy(int lineDelta)
{
    scrollPos_ = std::clamp(scrollPos_ + lineDelta, 0, getMaxScrollPos());
}

void CSelectBox::scrollToEntry(int index)
{
    const int firstScrollPos = index - (getPageSize() - 1);
    scrollBy(std::clamp(scrollPos_, firstScrollPos, index) - scrollPos_);
}

bool CSelectBox::hasScrollbar() const
{
    return static_cast<int>(entries_.size()) > getPageSize();
}

std::optional<int> CSelectBox::getEntryAt(Position pos) const
{
    // The whole row is clickable: From the left border to the scrollbar or right border
    const int rowWidth = hasScrollbar() ? getScrollTrack().left : static_cast<int>(size_.x);
    if(pos.x < 0 || pos.x >= rowWidth || pos.y < textPadding)
        return std::nullopt;
    const int row = (pos.y - textPadding) / static_cast<int>(getLineHeight(fontsize_));
    const int index = scrollPos_ + row;
    if(row >= getPageSize() || index >= static_cast<int>(entries_.size()))
        return std::nullopt;
    return index;
}

Rect CSelectBox::getScrollTrack() const
{
    const int height = std::max(0, static_cast<int>(size_.y) - 1 - 2 * scrollButtonSize);
    return Rect(Position(static_cast<int>(size_.x) - 1 - scrollButtonSize, scrollButtonSize),
                Extent(scrollButtonSize, height));
}

int CSelectBox::getSliderHeight() const
{
    const int trackHeight = static_cast<int>(getScrollTrack().getSize().y);
    const int proportionalHeight = trackHeight * getPageSize() / static_cast<int>(entries_.size());
    return std::min(trackHeight, std::max(minSliderHeight, proportionalHeight));
}

int CSelectBox::getMaxSliderPos() const
{
    return std::max(0, static_cast<int>(getScrollTrack().getSize().y) - getSliderHeight());
}

int CSelectBox::getSliderPosFromScroll() const
{
    // Map the scroll range onto the slider range, so the slider reaches both ends of the track exactly
    const int maxScrollPos = getMaxScrollPos();
    if(maxScrollPos == 0)
        return 0;
    return getMaxSliderPos() * scrollPos_ / maxScrollPos;
}

void CSelectBox::onMouseWheel(const SDL_MouseWheelEvent& wheel, Position mousePos)
{
    if(isPointInRect(mousePos, Rect(pos_, size_)))
        scrollBy((wheel.direction == SDL_MOUSEWHEEL_FLIPPED) ? wheel.y : -wheel.y);
}

void CSelectBox::onMouseMotion(SDL_MouseMotionEvent motion)
{
    // Make the coordinates relative to the select box, like the positions of the scroll buttons and entries
    motion.x -= pos_.x;
    motion.y -= pos_.y;
    // Without the left mouse button held, a press is over, even if its release didn't arrive
    if((motion.state & SDL_BUTTON_LMASK) == 0)
    {
        sliderDragging_ = false;
        pressedEntry_ = std::nullopt;
    }
    if(sliderDragging_)
    {
        const int dy = motion.y - dragStartMouseY_;
        const int maxSliderPos = getMaxSliderPos();
        sliderPos_ = std::clamp(dragStartSliderPos_ + dy, 0, maxSliderPos);
        // Derive the scroll position from the distance moved since grabbing the slider. Converting the slider position
        // back and forth would lose a line due to rounding as soon as the slider is grabbed.
        if(maxSliderPos > 0)
        {
            const auto lines = static_cast<int>(
              std::lround(static_cast<double>(dy) * static_cast<double>(getMaxScrollPos()) / maxSliderPos));
            scrollBy(dragStartScrollPos_ + lines - scrollPos_);
        }
    }
    scrollUpButton_.onMouseMotion(motion);
    scrollDownButton_.onMouseMotion(motion);
}

void CSelectBox::onMouseButton(SDL_MouseButtonEvent button)
{
    if(button.button != SDL_BUTTON_LEFT)
        return;

    // Make the coordinates relative to the select box, like the positions of the scroll buttons and entries
    button.x -= pos_.x;
    button.y -= pos_.y;
    const Position mousePos(button.x, button.y);
    const std::optional<int> entry = getEntryAt(mousePos);

    if(button.state == SDL_PRESSED)
    {
        pressedEntry_ = entry;
        if(hasScrollbar() && isPointInRect(mousePos, getScrollTrack()))
        {
            const int sliderPos = getSliderPosFromScroll();
            const int y = mousePos.y - getScrollTrack().top;
            if(y >= sliderPos && y < sliderPos + getSliderHeight())
            {
                sliderDragging_ = true;
                sliderPos_ = dragStartSliderPos_ = sliderPos;
                dragStartScrollPos_ = scrollPos_;
                dragStartMouseY_ = mousePos.y;
            } else
            {
                // Above/below the slider: scroll up/down by half a page
                const int halfPage = std::max(1, getPageSize() / 2);
                scrollBy(y < sliderPos ? -halfPage : halfPage);
            }
        }
    } else
    {
        sliderDragging_ = false;
        const std::optional<int> pressedEntry = std::exchange(pressedEntry_, std::nullopt);
        if(entry && entry == pressedEntry && entries_[*entry].onSelect)
        {
            selectedEntry_ = entry;
            // Copy the function, because calling it may replace this list
            const auto onSelect = entries_[*entry].onSelect;
            onSelect();
            return;
        }
    }
    if(hasScrollbar())
    {
        scrollUpButton_.onMouseButton(button);
        scrollDownButton_.onMouseButton(button);
    }
}

void CSelectBox::draw(Position parentOrigin) const
{
    const Position absPos = parentOrigin + pos_;
    const Rect area(absPos, size_);

    if(background_ >= 0)
        getTexture(background_).drawTiled(area);
    else
        drawRect(area, 0xFF000000);

    {
        const ScopedClipArea clipArea(area);
        const int end = std::min(scrollPos_ + getPageSize(), static_cast<int>(entries_.size()));
        Position textPos = absPos + Position::all(textPadding);
        for(int i = scrollPos_; i < end; i++)
        {
            CFont::draw(entries_[i].text, textPos, fontsize_,
                        i == selectedEntry_ ? FontColor::Orange : FontColor::Yellow);
            textPos.y += static_cast<int>(getLineHeight(fontsize_));
        }
    }

    if(!hasScrollbar())
        return;
    const Rect track = getScrollTrack();
    // Skip drawing the track and the slider if the track is shorter than the minimum slider height
    if(static_cast<int>(track.getSize().y) >= minSliderHeight)
    {
        drawButtonBox(Rect(absPos + track.getOrigin(), track.getSize()), true, BUTTON_GREY_BACKGROUND,
                      BUTTON_GREY_DARK);
        const int sliderPos = sliderDragging_ ? sliderPos_ : getSliderPosFromScroll();
        drawButtonBox(Rect(absPos + track.getOrigin() + Position(0, sliderPos),
                           Extent(track.getSize().x, static_cast<unsigned>(getSliderHeight()))),
                      false, BUTTON_GREY_BACKGROUND, BUTTON_GREY_DARK);
    }
    scrollUpButton_.draw(absPos);
    scrollDownButton_.draw(absPos);
}
