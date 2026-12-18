// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "LoadWindow.h"
#include "CGame.h"
#include "CIO/CButton.h"
#include "CIO/CSelectBox.h"
#include "globals.h"
#include "s25util/strAlgos.h"
#include <boost/filesystem.hpp>
#include <algorithm>
#include <map>
#include <string>

namespace bfs = boost::filesystem;

static constexpr Position listPos(10, 5);

LoadWindow::LoadWindow(CGame& game)
    : CWindow(game, WindowId::Load, std::nullopt, Extent(280, 320), "Load", WINDOW_CLOSE | WINDOW_MOVE | WINDOW_RESIZE),
      files_(addSelectBox(listPos, Extent(0, 0), FontSize::Medium)),
      loadButton_(addButton(
        [this] {
            if(!selectedFile_.empty())
            {
                getGame().confirmDiscardMap(
                  [&game = getGame(), filepath = global::userMapsPath / selectedFile_] { game.openMapFile(filepath); });
            }
        },
        Position(0, 0), Extent(90, 20), BUTTON_GREY, "Load")),
      abortButton_(addButton([this] { close(); }, Position(0, 0), Extent(90, 20), BUTTON_RED1, "Abort"))
{
    // Sorted without regard to upper and lower case
    std::multimap<std::string, std::string> files;
    // A maps folder that can't be read, e.g. because of broken links, must not end the editor
    boost::system::error_code ec;
    for(bfs::directory_iterator it(global::userMapsPath, ec), end; !ec && it != end; it.increment(ec))
    {
        const std::string extension = s25util::toLower(it->path().extension().string());
        boost::system::error_code statusError;
        if(is_regular_file(it->status(statusError)) && (extension == ".swd" || extension == ".wld"))
        {
            const std::string name = it->path().filename().string();
            files.emplace(s25util::toLower(name), name);
        }
    }
    for(const auto& [sortedName, name] : files)
        files_.addOption(name, [this, name = name] { selectedFile_ = name; });
    placeControls();
}

void LoadWindow::placeControls()
{
    constexpr int distance = 5;
    // From the top of the load button to the top of the abort button
    constexpr int buttonStep = 25;
    const Extent buttonSize = loadButton_.getSize();
    const Position end(getContentArea().getSize());
    files_.setSize(Extent(end - Position(listPos.x + buttonSize.x + 3 * distance, 2 * distance)));
    // Higher up if the window is too small
    const int buttonsY = std::min(140, end.y - distance - buttonStep - Position(buttonSize).y);
    // Positions of the controls include the frame
    const Position buttonPos = getBorderOffset() + Position(end.x - distance - buttonSize.x, buttonsY);
    loadButton_.setPos(buttonPos);
    abortButton_.setPos(buttonPos + Position(0, buttonStep));
}
