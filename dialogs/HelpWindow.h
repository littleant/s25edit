// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CIO/CWindow.h"

/// Lists the keys of the editor
class HelpWindow final : public CWindow
{
public:
    explicit HelpWindow(CGame& game);

private:
    void onResize() override;

    CSelectBox& list_;
};
