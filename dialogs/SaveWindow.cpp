// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "SaveWindow.h"
#include "CGame.h"
#include "CIO/CTextfield.h"
#include "CMap.h"
#include "MapFile.h"
#include "globals.h"
#include "s25util/fileFuncs.h"
#include "s25util/strAlgos.h"

namespace bfs = boost::filesystem;

SaveWindow::SaveWindow(CGame& game)
    : CWindow(game, WindowId::Save, std::nullopt, Extent(280, 200), "Save", WINDOW_CLOSE | WINDOW_MOVE),
      filename_(addTextfield(Position(10, 13), 21, 200)),
      mapName_(addTextfield(Position(10, 50), 21, MAX_MAP_TEXT_LENGTH)),
      author_(addTextfield(Position(10, 87), 21, MAX_MAP_TEXT_LENGTH))
{
    const CMap& map = *game.getMap();
    addText("Filename", Position(100, 2), FontSize::Small);
    filename_.setText(map.getFilepath().empty() ? "MyMap" : map.getFilepath().filename().string());
    addText("Mapname", Position(100, 38), FontSize::Small);
    mapName_.setText(map.getMapname());
    addText("Author", Position(100, 75), FontSize::Small);
    author_.setText(map.getAuthor());
    addButton([this] { save(); }, Position(170, 120), Extent(90, 20), BUTTON_GREY, "Save");
    addButton([this] { close(); }, Position(170, 145), Extent(90, 20), BUTTON_RED1, "Abort");
}

void SaveWindow::save()
{
    CMap& map = *getGame().getMap();
    bfs::path filename = map.getFilepath().filename();
    if(filename_.isTextChanged() || filename.empty())
    {
        filename = filename_.getText();
        // Only files with these extensions can be loaded
        const std::string extension = s25util::toLower(filename.extension().string());
        if(extension != ".swd" && extension != ".wld")
            filename += ".SWD";
        if(filename_.getText().empty() || !isValidFileName(filename.string()))
        {
            getGame().showMessage("Invalid filename!", FontColor::BrightRed);
            return;
        }
    }
    // The fields don't show everything if the map contains longer texts than the original editor allows
    if(mapName_.isTextChanged())
        map.setMapname(mapName_.getText());
    if(author_.isTextChanged())
        map.setAuthor(author_.getText());
    getGame().saveMap(global::userMapsPath / filename);
    close();
}
