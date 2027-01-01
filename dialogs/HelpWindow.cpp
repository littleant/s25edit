// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "HelpWindow.h"
#include "CGame.h"
#include "CIO/CFont.h"
#include "CIO/CSelectBox.h"
#include "globals.h"
#include <algorithm>
#include <string>

HelpWindow::HelpWindow(CGame& game)
    // Wide enough for the longest line with a key
    : CWindow(game, WindowId::Help, std::nullopt, Extent(std::min(680u, game.getScreenSize().x), 380), "Help",
              WINDOW_CLOSE | WINDOW_MOVE | WINDOW_RESIZE | WINDOW_MINIMIZE, BUTTON_GREEN1_DARK),
      list_(addSelectBox(Position(0, 0), getContentArea().getSize(), FontSize::Medium, BUTTON_GREEN1_DARK))
{
    const auto addLine = [this](std::string text, const std::string& keys) {
        constexpr unsigned keysPos = 470;
        while(CFont::getTextWidth(text, FontSize::Medium) < keysPos)
            text += '.';
        list_.addOption(text + keys);
    };
    list_.addOption("User map path: " + global::userMapsPath.string());
    list_.addOption("A changed map is also saved as autosave.swd every 5 minutes");
    list_.addOption("");
    addLine("Help-Menu", "F1");
    addLine("Window/Fullscreen", "Alt+Enter");
    addLine("Zoom in/normal/out", "F5/F6/F7");
    addLine("Scroll", "Arrow keys");
    addLine("Cursor size 1-9 (of 11)", "1-9");
    addLine("Make Cursor bigger/smaller", "+/-");
    addLine("Scissors-Mode", "Ctrl");
    addLine("Invert mode", "Shift");
    list_.addOption("(e.g. Lower altitude, remove player, lower resources)");
    addLine("Plane mode", "Alt");
    addLine("Reduce/default/enlarge maximum height", "Ins/Home/PageUp");
    list_.addOption("(can't increase beyond this)");
    addLine("Reduce/default/enlarge minimum height", "Del/End/PageDown");
    list_.addOption("(can't decrease below this)");
    list_.addOption("(these keys also limit resources and the size of granite)");
    addLine("Undo", "Q");
    addLine("Redo", "Shift+Q");
    addLine("Build help on/off", "Space");
    addLine("Castle-Mode", "B");
    list_.addOption("(planes the surrounding terrain");
    list_.addOption(" so a castle can be built)");
    addLine("Harbor-Mode", "H");
    list_.addOption("(changes the surrounding terrain,");
    list_.addOption(" so that a harbor can be built)");
    addLine("Turn map by 180 degrees", "R");
    addLine("Mirror upper half of map onto lower half", "X");
    addLine("Mirror left half of map onto right half", "Y");
    list_.addOption("(overwrites the other half)");
    addLine("Convert map \"on-the-fly\"  (Greenland/Winterworld/Wasteland)", "G/W/O");
    addLine("Draw the map like The Settlers II", "P");
    addLine("Lock/Unlock horizontal movement", "F9");
    addLine("Lock/Unlock vertical movement", "F10");
    addLine("Turn borders on/off", "F11");
}

void HelpWindow::onResize()
{
    list_.setSize(getContentArea().getSize());
}
