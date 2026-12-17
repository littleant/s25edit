// Copyright (C) 2009 - 2021 Marc Vester (XaserLE)
// Copyright (C) 2009 - 2021 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CControlContainer.h"
#include "CButton.h"
#include "CDropDown.h"
#include "CFont.h"
#include "CPicture.h"
#include "CSelectBox.h"
#include "CTextfield.h"
#include "helpers/containerUtils.h"

CControlContainer::CControlContainer(int background, BorderSizes border) : background_(background), border_(border) {}

CControlContainer::~CControlContainer() noexcept = default;

void CControlContainer::onMouseMotion(const SDL_MouseMotionEvent motion)
{
    for(const auto& button : buttons_)
        button->onMouseMotion(motion);
    for(const auto& picture : pictures_)
        picture->onMouseMotion(motion);
    for(const auto& selectbox : selectboxes_)
        selectbox->onMouseMotion(motion);
    for(const auto& dropDown : dropDowns_)
        dropDown->onMouseMotion(motion);
}

void CControlContainer::onMouseButton(const SDL_MouseButtonEvent button)
{
    // Open lists are on top of everything else
    for(const auto& dropDown : dropDowns_)
    {
        if(dropDown->onMouseButton(button))
            return;
    }
    for(const auto& picture : pictures_)
        picture->onMouseButton(button);
    for(const auto& control : buttons_)
        control->onMouseButton(button);
    for(const auto& textfield : textfields_)
        textfield->onMouseButton(button);
    for(const auto& selectbox : selectboxes_)
        selectbox->onMouseButton(button);
}

void CControlContainer::onMouseWheel(const SDL_MouseWheelEvent& wheel, Position mousePos)
{
    for(const auto& dropDown : dropDowns_)
    {
        if(dropDown->onMouseWheel(wheel, mousePos))
            return;
    }
    for(const auto& selectbox : selectboxes_)
        selectbox->onMouseWheel(wheel, mousePos);
}

void CControlContainer::onKey(const SDL_KeyboardEvent& key)
{
    for(const auto& textfield : textfields_)
        textfield->onKey(key);
}

void CControlContainer::onTextInput(const SDL_TextInputEvent& input)
{
    for(const auto& textfield : textfields_)
        textfield->onTextInput(input);
}

bool CControlContainer::hasActiveTextfield() const
{
    return helpers::containsIf(textfields_, [](const auto& textfield) { return textfield->isActive(); });
}

void CControlContainer::deactivateTextfields()
{
    for(const auto& textfield : textfields_)
        textfield->setInactive();
}

CButton& CControlContainer::addButton(std::function<void()> onClick, Position pos, Extent size, int color,
                                      std::string text, int picture)
{
    return *buttons_.emplace_back(
      std::make_unique<CButton>(std::move(onClick), pos + getBorderOffset(), size, color, std::move(text), picture));
}

CFont& CControlContainer::addText(std::string text, Position pos, FontSize fontsize, FontColor color, FontAlign align)
{
    return *texts_.emplace_back(
      std::make_unique<CFont>(std::move(text), pos + getBorderOffset(), fontsize, color, align));
}

CPicture& CControlContainer::addPicture(Position pos, int picture, Extent maxSize)
{
    return *pictures_.emplace_back(std::make_unique<CPicture>(pos + getBorderOffset(), picture, maxSize));
}

void CControlContainer::removePictures()
{
    pictures_.clear();
}

CTextfield& CControlContainer::addTextfield(Position pos, unsigned cols, unsigned maxLength)
{
    return *textfields_.emplace_back(std::make_unique<CTextfield>(pos + getBorderOffset(), cols, maxLength));
}

CSelectBox& CControlContainer::addSelectBox(Position pos, Extent size, FontSize fontsize, int background)
{
    return *selectboxes_.emplace_back(
      std::make_unique<CSelectBox>(pos + getBorderOffset(), size, fontsize, background));
}

CDropDown& CControlContainer::addDropDown(Position pos, Extent size, std::function<void(unsigned)> onSelect)
{
    return *dropDowns_.emplace_back(std::make_unique<CDropDown>(pos + getBorderOffset(), size, std::move(onSelect)));
}

void CControlContainer::drawChildren(Position origin)
{
    for(const auto& button : buttons_)
        button->draw(origin);
    for(const auto& picture : pictures_)
        picture->draw(origin);
    for(const auto& text : texts_)
        text->draw(origin);
    for(const auto& textfield : textfields_)
        textfield->draw(origin);
    for(const auto& selectbox : selectboxes_)
        selectbox->draw(origin);
    for(const auto& dropDown : dropDowns_)
        dropDown->draw(origin);
    for(const auto& dropDown : dropDowns_)
        dropDown->drawList(origin);
}
