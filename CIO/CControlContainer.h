// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "defines.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>

class CButton;
class CFont;
class CPicture;
class CTextfield;
class CSelectBox;
class CDropDown;

/// Pixel thickness of a window's frame border on each edge.
struct BorderSizes
{
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
};

/// Contains buttons, texts etc. Their positions are relative to the area inside the border
class CControlContainer
{
public:
    explicit CControlContainer(int background, BorderSizes border = {});
    virtual ~CControlContainer() noexcept;
    CControlContainer(const CControlContainer&) = delete;
    CControlContainer& operator=(const CControlContainer&) = delete;

    virtual void onMouseMotion(SDL_MouseMotionEvent motion);
    virtual void onMouseButton(SDL_MouseButtonEvent button);
    virtual void onMouseWheel(const SDL_MouseWheelEvent& wheel, Position mousePos);
    void onKey(const SDL_KeyboardEvent& key);
    void onTextInput(const SDL_TextInputEvent& input);
    /// Whether the user is typing in a text field
    bool hasActiveTextfield() const;

protected:
    CButton& addButton(std::function<void()> onClick, Position pos, Extent size, int color, std::string text = "",
                       int picture = -1);
    CFont& addText(std::string text, Position pos, FontSize fontsize, FontColor color = FontColor::Yellow,
                   FontAlign align = FontAlign::Left);
    CPicture& addPicture(Position pos, int picture, Extent maxSize = {0, 0});
    CTextfield& addTextfield(Position pos, unsigned cols, unsigned maxLength);
    CSelectBox& addSelectBox(Position pos, Extent size, FontSize fontsize = FontSize::Large, int background = -1);
    /// @param onSelect Called with the index of the item that the user selected
    CDropDown& addDropDown(Position pos, Extent size, std::function<void(unsigned)> onSelect);
    void removePictures();
    void deactivateTextfields();

    /// @param origin Position of the container on the screen
    void drawChildren(Position origin);
    int getBackground() const { return background_; }
    BorderSizes getBorderSizes() const { return border_; }
    Position getBorderOffset() const { return Position(border_.left, border_.top); }
    Extent getBorderSize() const { return Extent(border_.left + border_.right, border_.top + border_.bottom); }

private:
    int background_;
    BorderSizes border_;
    std::vector<std::unique_ptr<CButton>> buttons_;
    std::vector<std::unique_ptr<CFont>> texts_;
    std::vector<std::unique_ptr<CPicture>> pictures_;
    std::vector<std::unique_ptr<CTextfield>> textfields_;
    std::vector<std::unique_ptr<CSelectBox>> selectboxes_;
    std::vector<std::unique_ptr<CDropDown>> dropDowns_;
};
