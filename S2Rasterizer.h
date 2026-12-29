// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "defines.h"
#include <array>
#include <vector>

/// Picture whose pixels are color numbers of a palette
struct PalettePicture
{
    Extent size = Extent(0, 0);
    std::vector<Uint8> pixels;
};

/// Shaded color number for each shading and color number
using ShadeTable = std::array<std::array<Uint8, 256>, 256>;

/// Width and height of the picture that contains all terrains of a landscape
constexpr unsigned terrainPictureSize = 256;

/// Position in the terrain picture in 1/256 pixels. The last 2 hex digits are the fraction, so 0x1f80 is pixel 31.5.
struct TexturePos
{
    int u, v;
};

/// Corner of a triangle on the screen. S2Rasterizer converts x and y from pixels to 1/16 pixels.
struct S2Corner
{
    int x, y;
    TexturePos tex;
    /// Shading in 1/256 steps
    int shade;
};
using S2TriangleCorners = std::array<S2Corner, 3>;

/// Draws triangles with the same pixels as S2. Keep the small inaccuracies, because they can decide which pixel of the
/// terrain picture is drawn.
class S2Rasterizer
{
public:
    /// @param terrains Picture with the width and height terrainPictureSize
    S2Rasterizer(PalettePicture& screen, const PalettePicture& terrains, const ShadeTable& shades);

    /// Draw a triangle whose corners are in clockwise order. Triangles in the other order face away and are not drawn.
    /// With hasTransparency, color 0 of the terrain picture is not drawn.
    void drawTriangle(const S2TriangleCorners& triangle, bool hasTransparency);

private:
    /// Left or right end of the polygon in one row: x in pixels, u, v and shade in 1/256 units
    struct RowEnd
    {
        Uint16 x, u, v, shade;
    };
    struct Row
    {
        RowEnd right, left;
    };

    /// Store the polygon side from the upper to the lower corner in rows_
    void storeSide(const S2Corner& from, const S2Corner& to, RowEnd Row::*side);
    void drawRow(int y, bool hasTransparency);

    PalettePicture& screen_;
    const PalettePicture& terrains_;
    const ShadeTable& shades_;
    std::vector<Row> rows_;
};
