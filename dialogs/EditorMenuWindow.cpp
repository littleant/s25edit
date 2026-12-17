// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "EditorMenuWindow.h"
#include "CGame.h"
#include "LoadWindow.h"
#include "SaveWindow.h"

EditorMenuWindow::EditorMenuWindow(CGame& game)
    : CWindow(game, WindowId::EditorMenu, std::nullopt, Extent(220, 320), "Main menu", WINDOW_CLOSE | WINDOW_MOVE)
{
    addButton([&game] { game.showWindow<LoadWindow>(WindowId::Load); }, Position(8, 100), Extent(190, 20),
              BUTTON_GREEN2, "Load map");
    addButton([&game] { game.showWindow<SaveWindow>(WindowId::Save); }, Position(8, 125), Extent(190, 20),
              BUTTON_GREEN2, "Save map");
    addButton([&game] { game.showWindow<QuitWindow>(WindowId::Quit); }, Position(8, 260), Extent(190, 20),
              BUTTON_GREEN2, "Leave editor");
}

QuitWindow::QuitWindow(CGame& game) : CWindow(game, WindowId::Quit, std::nullopt, Extent(212, 110), "Exit?", 0)
{
    addButton([&game] { game.closeMap(); }, Position(0, 0), Extent(100, 80), BUTTON_GREEN2, "", PICTURE_SMALL_TICK);
    addButton([this] { close(); }, Position(100, 0), Extent(100, 80), BUTTON_RED1, "", PICTURE_SMALL_CROSS);
}
