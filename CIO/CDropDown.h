// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CButton.h"
#include "CSelectBox.h"
#include "defines.h"
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

/// Shows the selected item. A click opens a list in which another one can be selected
class CDropDown
{
public:
    /// @param onSelect Called with the index of the item that the user selected
    CDropDown(Position pos, Extent size, std::function<void(unsigned)> onSelect);

    /// @param selection Index of the selected item, if it is one of them
    void setItems(std::vector<std::string> items, std::optional<unsigned> selection);

    void onMouseMotion(const SDL_MouseMotionEvent& motion);
    /// Return whether the open list used the event, so it must not be passed to other controls
    bool onMouseButton(const SDL_MouseButtonEvent& button);
    /// Return whether the open list used the event
    bool onMouseWheel(const SDL_MouseWheelEvent& wheel, Position mousePos);
    void draw(Position parentOrigin) const;
    /// Draw the list if it is open. It covers other controls, so call this after drawing them
    void drawList(Position parentOrigin) const;

private:
    Rect getListRect() const;
    void select(unsigned index);

    Position pos_;
    Extent size_;
    std::function<void(unsigned)> onSelect_;
    std::vector<std::string> items_;
    std::optional<unsigned> selection_;
    bool isOpen_ = false;
    CButton arrowButton_;
    std::unique_ptr<CSelectBox> list_;
};
