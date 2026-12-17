// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CIO/CWindow.h"

/// Saves the map under a name
class SaveWindow final : public CWindow
{
public:
    explicit SaveWindow(CGame& game);

private:
    void save();

    CTextfield& filename_;
    CTextfield& mapName_;
    CTextfield& author_;
};
