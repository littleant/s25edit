// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CIO/CWindow.h"
#include <string>

/// Lists the maps in the folder of the user
class LoadWindow final : public CWindow
{
public:
    explicit LoadWindow(CGame& game);

private:
    void onResize() override { placeControls(); }
    void placeControls();

    std::string selectedFile_;
    CSelectBox& files_;
    CButton& loadButton_;
    CButton& abortButton_;
};
