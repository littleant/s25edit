// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MenuBars.h"
#include "CGame.h"
#include "CIO/CFont.h"
#include "CMap.h"
#include "CollisionDetection.h"
#include "Pictures.h"
#include "dialogs/CreateWorldWindow.h"
#include "dialogs/CursorWindow.h"
#include "dialogs/EditorMenuWindow.h"
#include "dialogs/OverviewWindow.h"
#include "dialogs/PlayerWindow.h"
#include "dialogs/ToolWindow.h"
#include "globals.h"
#include <vector>

struct MenuBarButton
{
    struct PlacedPicture
    {
        int picture;
        Position pos;
        /// Reduced to this size if given
        Extent size = {0, 0};
    };

    /// Distance from the middle of the bar
    int offset;
    /// Positions are relative to the button
    std::vector<PlacedPicture> pictures;
    void (*onClick)(CGame&) = nullptr;
    const char* text = "";
};

namespace {
template<WindowId T_id>
void showToolWindow(CGame& game)
{
    game.showWindow<ToolWindow>(T_id, T_id);
}

const std::vector<MenuBarButton> lowerBar = {
  {-236, {{MENUBAR_HEIGHT, {4, 1}}}, [](CGame& game) { game.getMap()->setTool({}); }},
  {-199, {{MENUBAR_TEXTURE, {4, 1}}}, showToolWindow<WindowId::Terrain>},
  {-162, {{MENUBAR_TREE, {4, -1}}}, showToolWindow<WindowId::Trees>},
  {-125, {{MENUBAR_RESOURCE, {4, 4}}}, showToolWindow<WindowId::Resources>},
  {-88, {{MENUBAR_LANDSCAPE, {4, -1}}}, showToolWindow<WindowId::Landscape>},
  {-51, {{MENUBAR_ANIMAL, {3, 0}}}, showToolWindow<WindowId::Animals>},
  {-14, {{MENUBAR_PLAYER, {4, 2}}}, [](CGame& game) { game.showWindow<PlayerWindow>(WindowId::Players); }},
  {92, {{MENUBAR_BUILDHELP, {4, 1}}}, [](CGame& game) { game.getMap()->toggleBuildHelp(); }},
  {129, {{MENUBAR_MINIMAP, {2, -1}}}, [](CGame& game) { game.showWindow<OverviewWindow>(WindowId::Overview); }},
  {166, {{MENUBAR_NEWWORLD, {0, -1}}}, [](CGame& game) { game.showWindow<CreateWorldWindow>(WindowId::CreateWorld); }},
  {203, {{MENUBAR_COMPUTER, {4, 1}}}, [](CGame& game) { game.showWindow<EditorMenuWindow>(WindowId::EditorMenu); }},
};

const std::vector<MenuBarButton> rightBar = {
  {-239,
   {{CURSOR_SYMBOL_ARROW_UP, {3, 2}},
    {CURSOR_SYMBOL_ARROW_DOWN, {16, 4}},
    {CURSOR_SYMBOL_ARROW_DOWN, {3, 19}},
    {CURSOR_SYMBOL_ARROW_UP, {16, 19}}},
   [](CGame& game) { game.showWindow<CursorWindow>(WindowId::Cursor); }},
  // S2 has no picture for this button
  {-202, {{MIS2BOBS_TENT, {0, 9}, {32, 18}}}, showToolWindow<WindowId::SpecialObjects>},
  {-165, {}},
  {-128, {}},
  {-22, {}},
  {15, {}},
  {52, {}},
  {89, {}},
  {126, {}},
  {163,
   {{MENUBAR_BUGKILL, {-1, -1}}},
   [](CGame& game) { game.confirmDiscardMap([&game] { game.openMapFile(global::userMapsPath / "quicksave.swd"); }); },
   "Load"},
  {200, {{MENUBAR_BUGKILL, {-1, 0}}}, [](CGame& game) { game.quickSave(); }, "Save"},
};

Rect getLowerButtonRect(const MenuBarButton& button, Position screenSize)
{
    return Rect(Position(screenSize.x / 2 + button.offset, screenSize.y - 36), Extent(37, 32));
}

Rect getRightButtonRect(const MenuBarButton& button, Position screenSize)
{
    return Rect(Position(screenSize.x - 36, screenSize.y / 2 + button.offset), Extent(32, 37));
}

void drawButton(const MenuBarButton& button, const Rect& area)
{
    getTexture(BUTTON_GREEN1_DARK).drawTiled(area);
    for(const MenuBarButton::PlacedPicture& picture : button.pictures)
    {
        const Position pos = area.getOrigin() + picture.pos;
        if(picture.size.x == 0)
            getTexture(picture.picture).draw(pos);
        else
            getTexture(picture.picture).drawSmooth(Rect(pos, picture.size));
    }
    CFont::draw(button.text, area.getOrigin() + Position(1, 30));
}
} // namespace

void drawMenuBars(Extent screenSize)
{
    const Texture& bar = getTexture(MENUBAR);
    const Position barSize(bar.getSize());
    const Position size(screenSize);
    bar.draw(Position(size.x / 2 - barSize.x / 2, size.y - barSize.y));
    bar.drawTurnedLeft(Position(size.x - barSize.y, size.y / 2 - barSize.x / 2));

    for(const MenuBarButton& button : lowerBar)
        drawButton(button, getLowerButtonRect(button, size));
    for(const MenuBarButton& button : rightBar)
        drawButton(button, getRightButtonRect(button, size));
}

const MenuBarButton* getMenuBarButton(Extent screenSize, Position pos)
{
    const Position size(screenSize);
    for(const auto& [bar, getRect] :
        {std::pair(&lowerBar, getLowerButtonRect), std::pair(&rightBar, getRightButtonRect)})
    {
        for(const MenuBarButton& button : *bar)
        {
            if(isPointInRect(pos, getRect(button, size)))
                return &button;
        }
    }
    return nullptr;
}

void clickMenuBarButton(CGame& game, const MenuBarButton& button)
{
    if(button.onClick)
        button.onClick(game);
}
