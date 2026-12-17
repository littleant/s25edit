// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "CIO/CWindow.h"
#include "MapData.h"

class CButton;
class CFont;
class CPicture;

/// Creates a new map with the selected size and terrain
class CreateWorldWindow final : public CWindow
{
public:
    explicit CreateWorldWindow(CGame& game);

private:
    /// Add buttons that change a side length of the map
    void addSizeButtons(int y, unsigned& length);
    /// Add buttons that select a terrain and return its picture
    CPicture& addTerrainButtons(int y, unsigned& terrain);
    void selectNextLandscape();
    void changeBorderWidth(int change);
    void updateControls();
    void createWorld();

    Extent size_;
    MapType landscape_;
    int borderWidth_ = 4;
    // Indices in selectableTerrains
    unsigned terrain_, borderTerrain_;

    CFont& widthText_;
    CFont& heightText_;
    CFont& borderWidthText_;
    CButton& landscapeButton_;
    CPicture& terrainPicture_;
    CPicture& borderTerrainPicture_;
};
