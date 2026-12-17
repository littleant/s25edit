// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MessageWindow.h"
#include "CIO/CFont.h"
#include <algorithm>
#include <string>
#include <utility>

namespace {
constexpr int lineHeight = 12;
constexpr int textY = 20;
constexpr int detailsY = 40;
constexpr Extent buttonSize(90, 20);

int getButtonY(const std::vector<std::string>& details)
{
    return detailsY + 10 + static_cast<int>(details.size()) * lineHeight;
}

Extent getWindowSize(const std::vector<std::string>& details)
{
    unsigned width = 270;
    for(const std::string& line : details)
        width = std::max(width, CFont::getTextWidth(line, FontSize::Small) + 50);
    return Extent(width, getButtonY(details) + 60);
}
} // namespace

MessageWindow::MessageWindow(CGame& game, std::string text, FontColor color, const std::vector<std::string>& details)
    : CWindow(game, WindowId::Message, std::nullopt, getWindowSize(details), "Status",
              WINDOW_CLOSE | WINDOW_MINIMIZE | WINDOW_MOVE)
{
    addCenteredText(std::move(text), textY, FontSize::Large, color);
    Position pos(16, detailsY);
    for(const std::string& line : details)
    {
        addText(line, pos, FontSize::Small);
        pos.y += lineHeight;
    }
    const int width = static_cast<int>(getContentArea().getSize().x);
    addButton([this] { close(); }, Position((width - static_cast<int>(buttonSize.x)) / 2, getButtonY(details)),
              buttonSize, BUTTON_GREY, "OK");
}
