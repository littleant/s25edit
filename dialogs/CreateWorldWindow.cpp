// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CreateWorldWindow.h"
#include "CGame.h"
#include "CIO/CButton.h"
#include "CIO/CFont.h"
#include "CIO/CPicture.h"
#include "CMap.h"
#include "MapEditing.h"
#include "ToolMenus.h"
#include "helpers/containerUtils.h"
#include <algorithm>
#include <cstdlib>

namespace {
constexpr int minLength = 32;
constexpr int maxBorderWidth = 12;

std::string getName(MapType landscape)
{
    switch(landscape)
    {
        case MAP_GREENLAND: return "Greenland";
        case MAP_WASTELAND: return "Wasteland";
        case MAP_WINTERLAND: return "Winterworld";
    }
    return "";
}

unsigned getTerrainIndex(Uint8 terrain)
{
    return helpers::indexOf(selectableTerrains, terrain);
}
} // namespace

CreateWorldWindow::CreateWorldWindow(CGame& game)
    : CWindow(game, WindowId::CreateWorld, std::nullopt, Extent(250, 350), "Create world",
              WINDOW_CLOSE | WINDOW_MOVE | WINDOW_MINIMIZE),
      // The size and the landscape of the current map are more likely to be useful than any fixed values
      width_(game.getMap()->getMap().width), height_(game.getMap()->getMap().height),
      landscape_(game.getMap()->getMap().type), terrain_(getTerrainIndex(TRIANGLE_TEXTURE_MEADOW1)),
      borderTerrain_(getTerrainIndex(TRIANGLE_TEXTURE_WATER)),
      widthText_(addText("", Position(105, 17), FontSize::Large)),
      heightText_(addText("", Position(105, 51), FontSize::Large)),
      borderWidthText_(addText("", Position(112, 188), FontSize::Large)),
      landscapeButton_(addButton([this] { selectNextLandscape(); }, Position(64, 93), Extent(110, 20), BUTTON_GREY)),
      terrainPicture_(addTerrainButtons(139, terrain_)), borderTerrainPicture_(addTerrainButtons(234, borderTerrain_))
{
    addText("Width", Position(95, 4), FontSize::Small);
    addSizeButtons(15, width_);
    addText("Height", Position(100, 40), FontSize::Small);
    addSizeButtons(49, height_);
    addText("Landscape", Position(85, 80), FontSize::Small);
    addText("Main area", Position(82, 120), FontSize::Small);
    addText("Border size", Position(103, 175), FontSize::Small);
    addButton([this] { changeBorderWidth(-1); }, Position(45, 186), Extent(35, 20), BUTTON_GREY, "-");
    addButton([this] { changeBorderWidth(1); }, Position(158, 186), Extent(35, 20), BUTTON_GREY, "+");
    addText("Border area", Position(65, 215), FontSize::Small);
    addButton([this] { createWorld(); }, Position(44, 275), Extent(150, 40), BUTTON_GREY, "Create world");
    showValues();
}

void CreateWorldWindow::addSizeButtons(int y, int& length)
{
    struct SizeButton
    {
        int x;
        unsigned width;
        int change;
    };
    for(const SizeButton& button : {SizeButton{0, 35, -128}, SizeButton{35, 35, -16}, SizeButton{70, 25, -2},
                                    SizeButton{143, 25, 2}, SizeButton{168, 35, 16}, SizeButton{203, 35, 128}})
    {
        const auto changeLength = [this, &length, change = button.change] {
            static_assert(MAXMAPWIDTH == MAXMAPHEIGHT);
            length = std::clamp(length + change, minLength, MAXMAPWIDTH);
            showValues();
        };
        const std::string number = std::to_string(std::abs(button.change));
        addButton(changeLength, Position(button.x, y), Extent(button.width, 20), BUTTON_GREY,
                  button.change < 0 ? number + "<-" : "->" + number);
    }
}

CPicture& CreateWorldWindow::addTerrainButtons(int y, unsigned& terrain)
{
    const auto selectPrevious = [this, &terrain] {
        if(terrain > 0)
            terrain--;
        showValues();
    };
    const auto selectNext = [this, &terrain] {
        if(terrain + 1 < selectableTerrains.size())
            terrain++;
        showValues();
    };
    addButton(selectPrevious, Position(45, y), Extent(35, 20), BUTTON_GREY, "-");
    addButton(selectNext, Position(158, y), Extent(35, 20), BUTTON_GREY, "+");
    return addPicture(Position(102, y - 6), getTerrainPicture(landscape_, terrain));
}

void CreateWorldWindow::selectNextLandscape()
{
    landscape_ = landscape_ == MAP_GREENLAND ? MAP_WASTELAND :
                 landscape_ == MAP_WASTELAND ? MAP_WINTERLAND :
                                               MAP_GREENLAND;
    showValues();
}

void CreateWorldWindow::changeBorderWidth(int change)
{
    borderWidth_ = std::clamp(borderWidth_ + change, 0, maxBorderWidth);
    showValues();
}

void CreateWorldWindow::showValues()
{
    widthText_.setText(std::to_string(width_));
    heightText_.setText(std::to_string(height_));
    borderWidthText_.setText(std::to_string(borderWidth_));
    landscapeButton_.setText(getName(landscape_));
    terrainPicture_.setPicture(getTerrainPicture(landscape_, terrain_));
    borderTerrainPicture_.setPicture(getTerrainPicture(landscape_, borderTerrain_));
}

void CreateWorldWindow::createWorld()
{
    // This window may already be closed when the map is created
    getGame().discardMap([&game = getGame(), size = Extent(width_, height_), landscape = landscape_,
                          terrain = selectableTerrains[terrain_], borderWidth = borderWidth_,
                          borderTerrain = selectableTerrains[borderTerrain_]] {
        game.openMap(createMap(size, landscape, terrain, borderWidth, borderTerrain));
    });
}
