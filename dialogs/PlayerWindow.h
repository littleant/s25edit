// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CIO/CWindow.h"

class CFont;

/// Selects the player whose headquarters is placed
class PlayerWindow final : public CWindow
{
public:
    explicit PlayerWindow(CGame& game);

    void onActivate() override { selectTool(); }

private:
    void setPlayer(int player);
    void selectTool();
    void goToHeadquarters();
    void onClose() override;

    int player_ = 0;
    CFont& number_;
};
