// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CIO/CMenu.h"

class OptionsMenu final : public CMenu
{
public:
    explicit OptionsMenu(CGame& game);

private:
    void addResolutions(CSelectBox& list);
    /// Use the changed resolution or window mode
    void applyScreenSettings();
    void toggleDragScrolling();

    CButton& dragScrollingButton_;
};
