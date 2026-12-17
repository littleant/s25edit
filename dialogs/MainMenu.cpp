// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MainMenu.h"
#include "CGame.h"
#include "LoadWindow.h"
#include "MapEditing.h"
#include "OptionsMenu.h"

MainMenu::MainMenu(CGame& game) : CMenu(game, SPLASHSCREEN_MAINMENU)
{
    const auto startEditor = [&game] {
        game.openMap(createMap(Extent(32, 32), MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 4, TRIANGLE_TEXTURE_WATER));
    };
    constexpr Extent size(200, 20);
    addButton(startEditor, Position(50, 160), size, BUTTON_RED1, "Start editor");
    addButton([&game] { game.showWindow<LoadWindow>(WindowId::Load); }, Position(50, 200), size, BUTTON_GREEN2,
              "Load map");
    addButton([&game] { game.showMenu(std::make_unique<OptionsMenu>(game)); }, Position(50, 370), size, BUTTON_GREEN2,
              "Options");
    addButton([&game] { game.quit(); }, Position(50, 400), size, BUTTON_RED1, "Quit program");
}
