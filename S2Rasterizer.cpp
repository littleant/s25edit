// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "S2Rasterizer.h"
#include <boost/container/static_vector.hpp>
#include <algorithm>
#include <cassert>
#include <limits>
#include <tuple>

namespace {
constexpr int subpixelBits = 4;
constexpr int subpixelsPerPixel = 1 << subpixelBits;

/// Corners of a triangle after clipping. Each of the 2 clipping passes can at most double the number of corners
using PolygonCorners = boost::container::static_vector<S2Corner, std::tuple_size_v<S2TriangleCorners> * 2 * 2>;

/// Return the point between `from` and `to` where `axis` is `limit`. The other values are rounded toward `from`.
S2Corner cutLine(const S2Corner& from, const S2Corner& to, int S2Corner::*axis, int limit)
{
    const Sint64 distance = limit - from.*axis;
    const Sint64 length = to.*axis - from.*axis;
    const auto interpolate = [&](int a, int b) { return a + static_cast<int>((b - a) * distance / length); };
    S2Corner result;
    result.x = interpolate(from.x, to.x);
    result.y = interpolate(from.y, to.y);
    result.tex.u = interpolate(from.tex.u, to.tex.u);
    result.tex.v = interpolate(from.tex.v, to.tex.v);
    result.shade = interpolate(from.shade, to.shade);
    result.*axis = limit;
    return result;
}

/// Return the part of the polygon that lies between `min` and `max` on `axis`.
/// The corner from which a cut is calculated matters, because the result is rounded toward it.
PolygonCorners clip(const PolygonCorners& corners, int S2Corner::*axis, int min, int max)
{
    PolygonCorners result;
    for(unsigned i = 0; i < corners.size(); i++)
    {
        S2Corner from = corners[i];
        const S2Corner& to = corners[(i + 1) % corners.size()];
        if((from.*axis <= min && to.*axis <= min) || (from.*axis >= max && to.*axis >= max))
            continue;

        // Cut at `min` before `max`, because the order changes the rounding
        S2Corner end = to;
        if(to.*axis <= min)
            end = cutLine(from, to, axis, min);
        else if(from.*axis <= min)
            from = cutLine(to, from, axis, min);

        if(to.*axis >= max)
            end = cutLine(from, to, axis, max);
        else if(from.*axis >= max)
            from = cutLine(to, from, axis, max);

        result.push_back(from);
        // Only add `end` if this side leaves the visible range. Otherwise the next side adds the same corner.
        if(to.*axis <= min || to.*axis >= max)
            result.push_back(end);
    }
    return result;
}

/// Add `value` and `carry` to `target`. Afterwards `carry` tells whether the addition overflowed.
void addWithCarry(Uint32& target, Uint32 value, bool& carry)
{
    const Uint64 sum = Uint64(target) + value + (carry ? 1u : 0u);
    target = static_cast<Uint32>(sum);
    carry = sum > std::numeric_limits<Uint32>::max();
}

/// Return how much a value changes per row, in 1/65536 of its unit
Uint32 getStep(int difference, int numRows)
{
    const int halfStep = difference * (1 << 15) / numRows;
    // Keep this rounding, because the exact step would draw other pixels
    return (static_cast<Uint32>(halfStep) << 1) | (halfStep < 0 ? 1u : 0u);
}
} // namespace

S2Rasterizer::S2Rasterizer(PalettePicture& screen, const PalettePicture& terrains, const ShadeTable& shades)
    : screen_(screen), terrains_(terrains), shades_(shades), rows_(screen.size.y)
{
    assert(terrains.size == Extent::all(terrainPictureSize));
}

void S2Rasterizer::drawTriangle(const S2TriangleCorners& triangle, bool hasTransparency)
{
    PolygonCorners corners(triangle.begin(), triangle.end());
    for(S2Corner& corner : corners)
    {
        corner.x *= subpixelsPerPixel;
        corner.y *= subpixelsPerPixel;
    }
    corners = clip(corners, &S2Corner::x, 0, static_cast<int>(screen_.size.x) * subpixelsPerPixel);
    corners = clip(corners, &S2Corner::y, 0, static_cast<int>(screen_.size.y) * subpixelsPerPixel);

    int firstRow = static_cast<int>(screen_.size.y);
    int endRow = 0;
    for(unsigned i = 0; i < corners.size(); i++)
    {
        const S2Corner& from = corners[i];
        const S2Corner& to = corners[(i + 1) % corners.size()];
        const int fromRow = from.y / subpixelsPerPixel;
        const int toRow = to.y / subpixelsPerPixel;
        // In clockwise order, lines going down are at the right side
        if(fromRow < toRow)
            storeSide(from, to, &Row::right);
        else if(fromRow > toRow)
            storeSide(to, from, &Row::left);
        else
            continue;
        firstRow = std::min({firstRow, fromRow, toRow});
        endRow = std::max({endRow, fromRow, toRow});
    }

    for(int y = firstRow; y < endRow; y++)
        drawRow(y, hasTransparency);
}

void S2Rasterizer::storeSide(const S2Corner& from, const S2Corner& to, RowEnd Row::*side)
{
    const int fromRow = from.y / subpixelsPerPixel;
    const int numRows = to.y / subpixelsPerPixel - fromRow;
    const Uint32 stepX = static_cast<Uint32>((to.x - from.x) * (1 << 16) / (to.y - from.y));
    const Uint32 stepU = getStep(to.tex.u - from.tex.u, numRows);
    const Uint32 stepV = getStep(to.tex.v - from.tex.v, numRows);
    const Uint32 stepShade = getStep(to.shade - from.shade, numRows);

    // Each variable holds one value in the lower 16 bits and the fraction of the next value in the upper 16 bits.
    // When the fraction overflows, the carry goes to the value in the next variable.
    // An overflow of the lower 16 bits also changes the fraction above them, so the values must stay combined.
    Uint32 xAndFractionU = from.x / subpixelsPerPixel;
    Uint32 uAndFractionV = from.tex.u;
    Uint32 vAndFractionShade = from.tex.v;
    Uint32 shadeAndFractionX =
      (static_cast<Uint32>(from.x % subpixelsPerPixel) << (32 - subpixelBits)) | static_cast<Uint16>(from.shade);
    for(int i = 0; i < numRows; i++)
    {
        rows_[fromRow + i].*side = {static_cast<Uint16>(xAndFractionU), static_cast<Uint16>(uAndFractionV),
                                    static_cast<Uint16>(vAndFractionShade), static_cast<Uint16>(shadeAndFractionX)};
        bool carry = false;
        addWithCarry(xAndFractionU, (stepU << 16) | (stepX >> 16), carry);
        addWithCarry(uAndFractionV, (stepV << 16) | (stepU >> 16), carry);
        addWithCarry(vAndFractionShade, (stepShade << 16) | (stepV >> 16), carry);
        addWithCarry(shadeAndFractionX, (stepX << 16) | (stepShade >> 16), carry);
        addWithCarry(xAndFractionU, 0, carry);
    }
}

void S2Rasterizer::drawRow(int y, bool hasTransparency)
{
    const RowEnd& left = rows_[y].left;
    const RowEnd& right = rows_[y].right;
    const int width = right.x - left.x;
    // The corners are in counterclockwise order if a slope faces away from the viewer
    if(width <= 0)
        return;

    // Go from the right to the left, because the direction changes the rounding
    const Uint32 stepU = static_cast<Uint32>((left.u - right.u) * 256 / width);
    const Uint32 stepV = static_cast<Uint32>((left.v - right.v) * 256 / width);
    const Uint32 stepShade = static_cast<Uint32>((left.shade - right.shade) * 256 / width);
    const Uint8 integerStepU = stepU >> 16;
    const Uint8 integerStepV = stepV >> 16;
    const Uint8 integerStepShade = stepShade >> 16;

    // Position in the terrain picture and shading
    Uint8 u = right.u >> 8;
    Uint8 v = right.v >> 8;
    Uint8 shade = right.shade >> 8;
    // packedFractionU holds the fraction of u in the upper 16 bits. The lower 16 bits are needed because their
    // overflow changes the fraction.
    Uint32 packedFractionU = (static_cast<Uint32>(right.u & 0xFF) << 24) | u;
    const Uint32 packedFractionStepU = (stepU << 16) | (integerStepV << 8) | integerStepU;
    Uint32 fractionV = (right.v & 0xFF) << 8;
    Uint32 fractionShade = (right.shade & 0xFF) << 8;

    Uint8* const pixels = &screen_.pixels[y * screen_.size.x];
    for(int x = right.x - 1; x >= left.x; x--)
    {
        const Uint8 color = terrains_.pixels[v * terrains_.size.x + u];
        if(color != 0 || !hasTransparency)
            pixels[x] = shades_[shade][color];

        bool carry = false;
        addWithCarry(packedFractionU, packedFractionStepU, carry);
        u += integerStepU + (carry ? 1 : 0);
        fractionV = (fractionV & 0xFFFF) + (stepV & 0xFFFF);
        v += integerStepV + (fractionV >> 16);
        fractionShade = (fractionShade & 0xFFFF) + (stepShade & 0xFFFF);
        shade += integerStepShade + (fractionShade >> 16);
    }
}
