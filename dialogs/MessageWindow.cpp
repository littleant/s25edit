// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MessageWindow.h"
#include "CIO/CFont.h"
#include <algorithm>
#include <utility>

static constexpr int lineHeight = 12;

static Extent getWindowSize(const std::vector<std::string>& details)
{
    Extent size(270, 100);
    for(const std::string& line : details)
        size.x = std::max<unsigned>(size.x, CFont::getTextWidth(line, FontSize::Small) + 50);
    size.y = std::max<unsigned>(size.y, 70 + details.size() * lineHeight);
    return size;
}

MessageWindow::MessageWindow(CGame& game, std::string text, FontColor color, const std::vector<std::string>& details)
    : CWindow(game, WindowId::Message, std::nullopt, getWindowSize(details), "Status",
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
