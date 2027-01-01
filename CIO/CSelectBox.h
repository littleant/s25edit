// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CButton.h"
#include "defines.h"
#include <functional>
#include <optional>
#include <string>
#include <vector>

/// List of texts, which may be selectable
class CSelectBox
{
public:
    /// @param background Picture that fills the box, -1 for black
    CSelectBox(Position pos, Extent size, FontSize fontsize = FontSize::Large, int background = -1);

    /// Height of a box in which this number of lines is visible
    static unsigned getHeightForLines(unsigned numLines, FontSize fontsize);

    /// @param onSelect Called when the text is clicked. Without it, the text can't be selected
    void addOption(std::string text, std::function<void()> onSelect = nullptr);
    void setPos(Position pos) { pos_ = pos; }
    void setSize(Extent size);
    /// Scroll as little as needed to make the entry visible
    void scrollToEntry(int index);
    void onMouseButton(SDL_MouseButtonEvent button);
    void onMouseMotion(SDL_MouseMotionEvent motion);
    void onMouseWheel(const SDL_MouseWheelEvent& wheel, Position mousePos);
    void draw(Position parentOrigin) const;

private:
    struct Entry
    {
        std::string text;
        std::function<void()> onSelect;
    };

    /// Width and height of the scroll buttons, also the width of the scrollbar
    static constexpr int scrollButtonSize = 20;
    /// Distance of the entries from the left and top border
    static constexpr int textPadding = 10;
    /// Minimum height of the scrollbar slider, so it stays grabbable with many entries
    static constexpr int minSliderHeight = scrollButtonSize;

    /// Scroll by lineDelta entries (negative = up), clamped to the valid range
    void scrollBy(int lineDelta);
    /// Number of fully visible entries
    int getPageSize() const;
    /// Largest valid scroll position, i.e. the index of the first visible entry when scrolled to the bottom
    int getMaxScrollPos() const;
    bool hasScrollbar() const;
    /// Return the visible entry at a position relative to the select box
    std::optional<int> getEntryAt(Position pos) const;
    void placeScrollButtons();
    /// Area between the scroll buttons, relative to the select box
    Rect getScrollTrack() const;
    /// Height of the slider: Proportional to the visible part of the entries, but at least minSliderHeight
    int getSliderHeight() const;
    /// Slider offset (from the track top) when the slider is at the bottom of the track
    int getMaxSliderPos() const;
    /// Slider offset (from the track top) for the current scroll position.
    int getSliderPosFromScroll() const;

    Position pos_;
    Extent size_;
    FontSize fontsize_;
    int background_;
    std::vector<Entry> entries_;
    std::optional<int> selectedEntry_;
    std::optional<int> pressedEntry_;
    CButton scrollUpButton_, scrollDownButton_;
    int scrollPos_ = 0; ///< Index of the first visible entry
    // Scrollbar slider between the scroll buttons
    bool sliderDragging_ = false;
    int sliderPos_ = 0; ///< Position of the slider in the track while dragging
    int dragStartSliderPos_ = 0;
    int dragStartScrollPos_ = 0;
    int dragStartMouseY_ = 0;
};
