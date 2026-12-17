// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "PlayerWindow.h"
#include "CGame.h"
#include "CIO/CFont.h"
#include "CMap.h"
#include <algorithm>
#include <string>

PlayerWindow::PlayerWindow(CGame& game)
    : CWindow(game, WindowId::Players, Position(0, 210), Extent(100, 80), "Players",
              WINDOW_CLOSE | WINDOW_MINIMIZE | WINDOW_MOVE),
      number_(addText("", Position(26, 4), FontSize::Large, FontColor::Orange))
{
    addButton([this] { setPlayer(player_ - 1); }, Position(0, 0), Extent(20, 20), BUTTON_GREY, "-");
    addButton([this] { setPlayer(player_ + 1); }, Position(40, 0), Extent(20, 20), BUTTON_GREY, "+");
    addButton([this] { goToHeadquarters(); }, Position(0, 20), Extent(60, 20), BUTTON_GREY, "Go to");
    setPlayer(0);
    selectTool();
}

void PlayerWindow::setPlayer(int player)
{
    player_ = std::clamp(player, 0, MAXPLAYERS - 1);
    number_.setText(std::to_string(player_ + 1));
}

void PlayerWindow::selectTool()
{
    getGame().getMap()->setTool({ToolKind::Headquarters, {{static_cast<Uint8>(player_)}}, true});
}

void PlayerWindow::goToHeadquarters()
{
    CMap& map = *getGame().getMap();
    if(const auto headquarters = getHeadquarters(map.getMap())[player_])
        map.centerOn(*headquarters);
}

void PlayerWindow::onClose()
{
    CMap& map = *getGame().getMap();
    if(map.getTool().kind == ToolKind::Headquarters)
        map.setTool({});
}
