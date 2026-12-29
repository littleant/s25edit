// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "MapData.h"
#include "S2Rasterizer.h"
#include "Texture.h"
#include <array>
#include <memory>
#include <vector>

class MapView;
struct MapPicture;

/// Draws the map with the 256 colors, the terrain edges, the rounding and the animation speed of S2
class S2MapDrawing
{
public:
    /// Load the files of S2 for this landscape. Returns nullptr if one of them can't be read
    static std::unique_ptr<S2MapDrawing> load(MapType landscape);

    /// Draw the terrain and everything that stands on the points of the map, like drawTerrain and drawObjects.
    /// The landscape of the map must be the loaded one.
    void draw(const MapData& map, const MapView& view, bool showBorders, bool showBuildHelp);

private:
    using Colors = std::array<Uint32, 256>;

    S2MapDrawing() = default;
    /// Return the colors in the format BGRA after moving those of water and lava
    Colors getCurrentColors() const;
    void drawPicture(const MapPicture& mapPicture, const MapView& view);

    PalettePicture terrains_;
    ShadeTable shades_;
    Colors colors_;
    /// Color number of the darker color in a shadow, for each color number
    std::array<Uint8, 256> shadowColorNumbers_;
    /// The map as shown in the window
    PalettePicture screen_;
    std::vector<Uint32> pixels_;
    Texture texture_;
};
