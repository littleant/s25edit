// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ToolWindow.h"
#include "CGame.h"
#include "CIO/CPicture.h"
#include "CMap.h"
#include "MapRules.h"
#include "Pictures.h"
#include "Texture.h"
#include "helpers/containerUtils.h"
#include <utility>

namespace {
const MapData& getMapOf(const CGame& game)
{
    return game.getMap()->getMap();
}

bool preventsBuilding(const Tool& tool)
{
    return tool.kind == ToolKind::Object
           && isBlockingLandscapeObject(tool.values.front().value, tool.values.front().objectInfo);
}
} // namespace

ToolWindow::ToolWindow(CGame& game, WindowId id) : ToolWindow(game, id, getToolMenu(id, getMapOf(game).type)) {}

ToolWindow::ToolWindow(CGame& game, WindowId id, ToolMenu menu)
    : CWindow(game, id, menu.defaultPos, Extent(0, 0), menu.title, WINDOW_CLOSE | WINDOW_MINIMIZE | WINDOW_MOVE)
{
    setTools(std::move(menu));
    selectTool(0);
}

void ToolWindow::setTools(ToolMenu menu)
{
    menu_ = std::move(menu);
    selectedEntry_ = 0;

    const unsigned numRows = (menu_.entries.size() + menu_.numColumns - 1) / menu_.numColumns;
    // The frame around the outermost cells needs one more pixel on each side
    setSize(getBorderSize() + Extent(menu_.numColumns, numRows) * menu_.cellSize + Extent(2, 2));
    removePictures();
    for(size_t i = 0; i < menu_.entries.size(); i++)
    {
        const Rect cell = getCell(i);
        CPicture& picture = addPicture(cell.getOrigin() + Position(1, 1) - getBorderOffset(), menu_.entries[i].picture,
                                       cell.getSize() - Extent(2, 2));
        // The whole cell reacts to the mouse, so there are no gaps between small pictures
        picture.setOnClick([this, i] { selectTool(i); }, cell);
        if(preventsBuilding(menu_.entries[i].tool))
        {
            const Position distance(getPicture(PICTURE_NO_BUILDING).size.x + 3, -1);
            addPicture(cell.getOrigin() + Position(cell.getSize().x, 0) - distance - getBorderOffset(),
                       PICTURE_NO_BUILDING);
        }
    }
}

Rect ToolWindow::getCell(size_t index) const
{
    const Position cell(index % menu_.numColumns, index / menu_.numColumns);
    return Rect(getBorderOffset() + Position(1, 1) + cell * Position(menu_.cellSize), menu_.cellSize);
}

const Tool& ToolWindow::getSelectedTool() const
{
    return menu_.entries[selectedEntry_].tool;
}

void ToolWindow::selectTool(size_t entry)
{
    selectedEntry_ = entry;
    getGame().getMap()->setTool(getSelectedTool());
}

void ToolWindow::onClose()
{
    CMap& map = *getGame().getMap();
    if(map.getTool() == getSelectedTool())
        map.setTool({});
}

void ToolWindow::onLandscapeChanged()
{
    const Tool oldTool = getSelectedTool();
    const bool isToolUsed = getGame().getMap()->getTool() == oldTool;
    setTools(getToolMenu(getId(), getMapOf(getGame()).type));
    // Not every landscape has all tools
    const auto it =
      helpers::findIf(menu_.entries, [&oldTool](const ToolMenu::Entry& entry) { return entry.tool == oldTool; });
    if(it != menu_.entries.end())
        selectedEntry_ = it - menu_.entries.begin();
    if(isToolUsed)
        selectTool(selectedEntry_);
}

void ToolWindow::drawContent()
{
    CWindow::drawContent();
    if(getGame().getMap()->getActiveTool() != getSelectedTool())
        return;
    // Thin frame with the same colors as in the original editor
    constexpr unsigned colorLeftTop = 0xFFFFFF00;
    constexpr unsigned colorRightBottom = 0xFFFFDB14;
    const Rect cell = getCell(selectedEntry_);
    const Position pos = getRect().getOrigin() + cell.getOrigin() - Position(1, 1);
    const Extent size = cell.getSize() + Extent(2, 2);
    drawRect(Rect(pos, 1, size.y), colorLeftTop);
    drawRect(Rect(pos + Position(size.x - 1, 0), 1, size.y), colorRightBottom);
    drawRect(Rect(pos, size.x, 1), colorLeftTop);
    drawRect(Rect(pos + Position(0, size.y - 1), size.x, 1), colorRightBottom);
}
