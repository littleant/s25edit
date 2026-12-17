// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CMinimapWindow.h"
#include "../CGame.h"
#include "../CMap.h"
#include "../Pictures.h"
#include "../globals.h"
#include "CFont.h"
#include "gameData/TerrainDesc.h"
#include <algorithm>
#include <vector>

namespace {
/// Return the color of each point, or of only some of them if the map is larger than the overview
std::vector<uint32_t> getMinimap(const MapData& map, const Extent& size, int scale)
{
    std::vector<uint32_t> pixels(size.x * size.y);
    for(unsigned y = 0; y < size.y && y * scale < map.height; y++)
    {
        for(unsigned x = 0; x < size.x && x * scale < map.width; x++)
        {
            const MapNode& node = map.getVertex(x * scale, y * scale);
            // Same colors as in the game
            const TerrainDesc* terrain = map.getTerrain(node.rsuTexture);
            const unsigned terrainColor = terrain ? terrain->minimapColor : 0x808080;
            unsigned color = 0xFF;
            for(const int shift : {16, 8, 0})
            {
                const int value = static_cast<int>((terrainColor >> shift) & 0xFF) + node.shading - 0x40;
                color = (color << 8) | std::clamp(value, 0, 0xFF);
            }
            pixels[y * size.x + x] = color;
        }
    }
    return pixels;
}
} // namespace

void CMinimapWindow::draw(Position /*parentOrigin*/)
{
    // Draw window chrome (frame, title, close button, background, child elements)
    CWindow::draw(pos_);

    // Compute content area (inside the frames)
    const auto& b = getBorderSizes();
    const Position contentPos = pos_ + Position(b.left, b.top);
    const auto contentSize = getSize() - getBorderSize();
    if(static_cast<int>(contentSize.x) <= 0 || static_cast<int>(contentSize.y) <= 0)
        return;

    auto* mapObj = global::s2->getMapObj();
    if(!mapObj)
        return;
    const MapData& map = mapObj->getMap();
    const int scale = std::max({map.width / 256, map.height / 256, 1});

    if(!minimapTex_.isValid() || minimapTex_.getSize() != contentSize)
        minimapTex_.createEmpty(contentSize);
    minimapTex_.upload(getMinimap(map, contentSize, scale).data());
    minimapTex_.draw(Rect(contentPos, contentSize));

    // Draw player flags and numbers on top
    const Headquarters headquarters = getHeadquarters(map);
    for(int i = 0; i < MAXPLAYERS; i++)
    {
        if(!headquarters[i])
            continue;

        const int flagIdx = FLAG_BLUE_DARK + i % 7;
        const Position hqPos = *headquarters[i] / scale;
        const Position flagOffset(getPicture(flagIdx).nx, getPicture(flagIdx).ny);
        getTexture(flagIdx).draw(contentPos + hqPos - flagOffset);

        // Player number
        CFont::draw(std::to_string(i + 1), contentPos + hqPos, FontSize::Small, FontColor::MintGreen);
    }

    // Draw the position arrow
    {
        const int arrowIdx = MAPPIC_ARROWCROSS_ORANGE;
        const Position center = mapObj->getView().getCenter() / Position(TRIANGLE_WIDTH, TRIANGLE_HEIGHT);
        const Position centerOnMap(center.x % map.width, center.y % map.height);
        const Position arrowPos =
          contentPos + centerOnMap / scale - Position(getPicture(arrowIdx).nx, getPicture(arrowIdx).ny);
        getTexture(arrowIdx).draw(arrowPos);
    }
}
