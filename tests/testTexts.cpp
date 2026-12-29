// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CIO/CFont.h"
#include "CIO/CTextfield.h"
#include <boost/test/unit_test.hpp>
#include <algorithm>
#include <string>

namespace {
void click(CTextfield& textfield)
{
    SDL_MouseButtonEvent event{};
    event.button = SDL_BUTTON_LEFT;
    event.state = SDL_PRESSED;
    event.x = textfield.getPos().x + 1;
    event.y = textfield.getPos().y + 1;
    textfield.onMouseButton(event);
}

void type(CTextfield& textfield, const std::string& text)
{
    SDL_TextInputEvent event{};
    BOOST_TEST_REQUIRE(text.size() < sizeof(event.text));
    std::copy(text.begin(), text.end(), event.text);
    textfield.onTextInput(event);
}

void pressBackspace(CTextfield& textfield)
{
    SDL_KeyboardEvent event{};
    event.type = SDL_KEYDOWN;
    event.keysym.sym = SDLK_BACKSPACE;
    textfield.onKey(event);
}
} // namespace

BOOST_AUTO_TEST_SUITE(Texts)

BOOST_AUTO_TEST_CASE(TypeText)
{
    CTextfield textfield(Position(10, 20), 5, 8);
    type(textfield, "a");
    BOOST_TEST(textfield.getText().empty());

    click(textfield);
    for(const std::string text : {"a", u8"\u00DF", "B", u8"\u0416", u8"\U0001F600"})
        type(textfield, text);
    BOOST_TEST(textfield.getText() == u8"a\u00DFB\u0416\U0001F600");
    // Each key press removes a whole character
    pressBackspace(textfield);
    BOOST_TEST(textfield.getText() == u8"a\u00DFB\u0416");
    pressBackspace(textfield);
    pressBackspace(textfield);
    pressBackspace(textfield);
    BOOST_TEST(textfield.getText() == "a");
    pressBackspace(textfield);
    pressBackspace(textfield);
    BOOST_TEST(textfield.getText().empty());

    // Not more characters than allowed
    type(textfield, u8"\u00DF\u00DF\u00DF\u00DF\u00DF\u00DF");
    type(textfield, "abcdef");
    BOOST_TEST(textfield.getText() == u8"\u00DF\u00DF\u00DF\u00DF\u00DF\u00DFab");
}

BOOST_AUTO_TEST_CASE(ChangedText)
{
    CTextfield textfield(Position(0, 0), 5, 5);
    textfield.setText("too long");
    BOOST_TEST(textfield.getText() == "too l");
    BOOST_TEST(!textfield.isTextChanged());
    click(textfield);
    type(textfield, "x");
    BOOST_TEST(!textfield.isTextChanged());
    pressBackspace(textfield);
    BOOST_TEST(textfield.isTextChanged());
    textfield.setText("new");
    BOOST_TEST(!textfield.isTextChanged());
}

BOOST_AUTO_TEST_CASE(InvalidText)
{
    CTextfield textfield(Position(0, 0), 5, 5);
    textfield.setText("a\xFC.b");
    BOOST_TEST(textfield.getText() == u8"a\uFFFD.b");
    BOOST_TEST(!textfield.isTextChanged());
}

BOOST_AUTO_TEST_CASE(TextWidth)
{
    for(const FontSize size : {FontSize::Small, FontSize::Medium, FontSize::Large})
    {
        BOOST_TEST(CFont::getTextWidth("", size) == 0u);
        const unsigned width = CFont::getTextWidth("a", size);
        BOOST_TEST(width > 0u);
        BOOST_TEST(CFont::getTextWidth("aaa", size) == 3 * width);
        // File names aren't always valid UTF-8 on Linux
        BOOST_TEST(CFont::getTextWidth("\xFC", size) == CFont::getTextWidth(u8"\uFFFD", size));
        // A character that no font has
        BOOST_TEST(CFont::getTextWidth(u8"\U0010FFFF", size) == CFont::getTextWidth(u8"\uFFFD", size));
        BOOST_TEST(getLineHeight(size) > getFontHeight(size));
    }
    BOOST_TEST(getFontHeight(FontSize::Small) < getFontHeight(FontSize::Medium));
    BOOST_TEST(getFontHeight(FontSize::Medium) < getFontHeight(FontSize::Large));
}

BOOST_AUTO_TEST_SUITE_END()
