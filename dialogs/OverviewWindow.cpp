// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "OverviewWindow.h"
#include "CGame.h"
#include "CIO/CFont.h"
#include "CMap.h"
#include "Pictures.h"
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

/// Size of the frame around the overview
Extent getFrameSize()
{
    return Extent(getPicture(WINDOW_LEFT_FRAME).w + getPicture(WINDOW_RIGHT_FRAME).w,
                  getPicture(WINDOW_UPPER_FRAME).h + getPicture(WINDOW_LOWER_FRAME).h);
}
} // namespace

OverviewWindow::Layout OverviewWindow::getLayout(const CGame& game)
{
    const MapData& map = game.getMap()->getMap();
    const Extent mapSize(map.width, map.height);
    const Extent maxSize = elMin(game.getScreenSize() - getFrameSize(), Extent(511, 511));
    const auto fits = [&maxSize](const Extent& size) { return size.x <= maxSize.x && size.y <= maxSize.y; };

    Layout result{mapSize};
    while(!fits(result.pictureSize))
    {
        result.scale++;
        result.pictureSize = Extent(map.width / result.scale, map.height / result.scale);
    }
    constexpr unsigned minSize = 128;
    while(std::max(mapSize.x, mapSize.y) * result.pixelSize < minSize)
        result.pixelSize++;
    return result;
}

OverviewWindow::OverviewWindow(CGame& game) : OverviewWindow(game, getLayout(game)) {}

OverviewWindow::OverviewWindow(CGame& game, const Layout& layout)
    : CWindow(game, WindowId::Overview, std::nullopt,
              layout.pictureSize * static_cast<unsigned>(layout.pixelSize) + getFrameSize(), "Overview",
              WINDOW_CLOSE | WINDOW_MOVE, WINDOW_NOTHING),
      layout_(layout)
{}

void OverviewWindow::onDrag(Position pos)
{
    const Position lastPos = Position(getContentArea().getSize()) - Position(1, 1);
    getGame().getMap()->centerOn(elMax(elMin(pos, lastPos), Position(0, 0)) * layout_.scale / layout_.pixelSize);
}

void OverviewWindow::drawContent()
{
    CMap& editor = *getGame().getMap();
    const MapData& map = editor.getMap();
    const Rect area = getContentArea();
    if(!picture_.isValid())
        picture_.createEmpty(layout_.pictureSize);
    picture_.upload(getMinimap(map, layout_.pictureSize, layout_.scale).data());
    picture_.draw(area);

    const auto getScreenPos = [&](Position point) {
        return area.getOrigin() + point * layout_.pixelSize / layout_.scale;
    };
    const auto drawOnPoint = [](int picture, Position pos) {
        getTexture(picture).draw(pos - Position(getPicture(picture).nx, getPicture(picture).ny));
    };
    const Headquarters headquarters = getHeadquarters(map);
    for(int i = 0; i < MAXPLAYERS; i++)
    {
        if(!headquarters[i])
            continue;
        const Position pos = getScreenPos(*headquarters[i]);
        drawOnPoint(FLAG_BLUE_DARK + i % 7, pos);
        CFont::draw(std::to_string(i + 1), pos, FontSize::Small, FontColor::MintGreen);
    }

    // The middle of the part that is shown in the editor
    const Position center = editor.getView().getCenter() / Position(TRIANGLE_WIDTH, TRIANGLE_HEIGHT);
    drawOnPoint(MAPPIC_ARROWCROSS_ORANGE, getScreenPos(map.wrap(center)));
}
