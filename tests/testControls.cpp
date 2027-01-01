// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CIO/CButton.h"
#include "CIO/CPicture.h"
#include "CIO/CSelectBox.h"
#include <boost/test/unit_test.hpp>

namespace {
/// Inside of each control and on the first entry of a list
constexpr Position mousePos(5, 10);

template<class T_Control>
void setButton(T_Control& control, Uint8 state)
{
    SDL_MouseButtonEvent event{};
    event.button = SDL_BUTTON_LEFT;
    event.state = state;
    event.x = mousePos.x;
    event.y = mousePos.y;
    control.onMouseButton(event);
}

template<class T_Control>
void move(T_Control& control, bool isLeftButtonHeld)
{
    SDL_MouseMotionEvent motion{};
    motion.x = mousePos.x;
    motion.y = mousePos.y;
    motion.state = isLeftButtonHeld ? SDL_BUTTON_LMASK : 0;
    control.onMouseMotion(motion);
}

/// The control must count its clicks in the given variable
template<class T_Control>
void checkClicks(T_Control& control, unsigned& clicks)
{
    clicks = 0;
    setButton(control, SDL_PRESSED);
    move(control, true);
    setButton(control, SDL_RELEASED);
    BOOST_TEST(clicks == 1u);
    // Without a press
    setButton(control, SDL_RELEASED);
    BOOST_TEST(clicks == 1u);
    // A release outside of the editor is missed, and the mouse moves over the control without holding the button
    setButton(control, SDL_PRESSED);
    move(control, false);
    setButton(control, SDL_RELEASED);
    BOOST_TEST(clicks == 1u);
}
} // namespace

BOOST_AUTO_TEST_SUITE(Controls)

BOOST_AUTO_TEST_CASE(ControlsClickOnlyAfterPressAndRelease)
{
    unsigned clicks = 0;
    const auto onClick = [&clicks]() noexcept { clicks++; };
    CButton button(onClick, Position(0, 0), Extent(20, 20), BUTTON_GREY);
    checkClicks(button, clicks);
    CPicture picture(Position(0, 0), -1);
    picture.setOnClick(onClick, Rect(Position(0, 0), Extent(20, 20)));
    checkClicks(picture, clicks);
    CSelectBox list(Position(0, 0), Extent(200, 100));
    list.addOption("Entry", onClick);
    checkClicks(list, clicks);
}

BOOST_AUTO_TEST_CASE(SelectBoxScrollsOnlyAsFarAsNeeded)
{
    CSelectBox list(Position(0, 0), Extent(200, CSelectBox::getHeightForLines(5, FontSize::Large)));
    int clickedEntry = -1;
    for(int i = 0; i < 20; i++)
        list.addOption("Entry", [&clickedEntry, i]() noexcept { clickedEntry = i; });
    const auto getFirstVisibleEntry = [&] {
        setButton(list, SDL_PRESSED);
        setButton(list, SDL_RELEASED);
        return clickedEntry;
    };
    list.scrollToEntry(4);
    BOOST_TEST(getFirstVisibleEntry() == 0);
    list.scrollToEntry(10);
    BOOST_TEST(getFirstVisibleEntry() == 6);
    list.scrollToEntry(8);
    BOOST_TEST(getFirstVisibleEntry() == 6);
    list.scrollToEntry(3);
    BOOST_TEST(getFirstVisibleEntry() == 3);
    list.scrollToEntry(19);
    BOOST_TEST(getFirstVisibleEntry() == 15);
}

BOOST_AUTO_TEST_SUITE_END()
