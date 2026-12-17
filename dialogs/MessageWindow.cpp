// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MessageWindow.h"
#include <algorithm>
#include <utility>

static constexpr int lineHeight = 12;

MessageWindow::MessageWindow(CGame& game, std::string text, FontColor color, const std::vector<std::string>& details)
    : CWindow(game, WindowId::Message, std::nullopt,
              Extent(310, std::max<unsigned>(100, 70 + details.size() * lineHeight)), "Status",
              WINDOW_CLOSE | WINDOW_MINIMIZE | WINDOW_MOVE)
{
    addText(std::move(text), Position(26, 20), FontSize::Large, color);
    Position pos(16, 40);
    for(const std::string& line : details)
    {
        addText(line, pos, FontSize::Small);
        pos.y += lineHeight;
    }
}
