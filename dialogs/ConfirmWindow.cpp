// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ConfirmWindow.h"
#include <string>
#include <utility>

ConfirmWindow::ConfirmWindow(CGame& game, std::string question, std::function<void()> onConfirm)
    : CWindow(game, WindowId::Confirm, std::nullopt, Extent(212, 110), std::move(question), 0)
{
    const auto confirm = [this, onConfirm = std::move(onConfirm)] {
        close();
        onConfirm();
    };
    addButton(confirm, Position(0, 0), Extent(100, 80), BUTTON_GREEN2, "", PICTURE_SMALL_TICK);
    addButton([this] { close(); }, Position(100, 0), Extent(100, 80), BUTTON_RED1, "", PICTURE_SMALL_CROSS);
}
