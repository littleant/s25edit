// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "S2Rasterizer.h"
#include <boost/test/unit_test.hpp>
#include <memory>
#include <string>
#include <vector>

using boost::test_tools::per_element;

namespace {
using Rows = std::vector<std::string>;

constexpr Uint8 backgroundColor = 0xFF;
/// Shading that doesn't change the colors
constexpr int neutralShade = 0x40 << 8;

struct RasterizerFixture
{
    PalettePicture screen{Extent(8, 6), std::vector<Uint8>(8 * 6, backgroundColor)};
    PalettePicture terrains{Extent::all(terrainPictureSize),
                            std::vector<Uint8>(terrainPictureSize* terrainPictureSize)};
    std::unique_ptr<ShadeTable> shades = std::make_unique<ShadeTable>();

    RasterizerFixture()
    {
        // The color is the column plus the shading above the neutral one
        for(unsigned i = 0; i < terrains.pixels.size(); i++)
            terrains.pixels[i] = static_cast<Uint8>(i % 256);
        for(unsigned shade = 0; shade < shades->size(); shade++)
        {
            for(unsigned color = 0; color < 256; color++)
                (*shades)[shade][color] = static_cast<Uint8>(color + shade - 0x40);
        }
    }

    void draw(const S2TriangleCorners& corners, bool hasTransparency = false)
    {
        S2Rasterizer(screen, terrains, *shades).drawTriangle(corners, hasTransparency);
    }

    /// Return the rows with a hex digit for each pixel and a period for the background
    Rows getRows() const
    {
        Rows result(screen.size.y);
        for(unsigned i = 0; i < screen.pixels.size(); i++)
        {
            const Uint8 color = screen.pixels[i];
            result[i / screen.size.x] += color == backgroundColor ? '.' : "0123456789ABCDEF"[color % 16];
        }
        return result;
    }
};
} // namespace

BOOST_FIXTURE_TEST_SUITE(S2RasterizerTests, RasterizerFixture)

BOOST_AUTO_TEST_CASE(ShowsTerrainPicture)
{
    draw({{{0, 0, {0, 0}, neutralShade}, {6, 0, {6 << 8, 0}, neutralShade}, {0, 6, {0, 6 << 8}, neutralShade}}});
    // Colors are calculated from the right end of a row, where the triangle shows column 6
    BOOST_TEST(getRows() == Rows({"123456..", "12345...", "1234....", "123.....", "12......", "1......."}),
               per_element());
}

BOOST_AUTO_TEST_CASE(HidesTrianglesThatFaceAway)
{
    draw({{{0, 0, {0, 0}, neutralShade}, {0, 6, {0, 6 << 8}, neutralShade}, {6, 0, {6 << 8, 0}, neutralShade}}});
    BOOST_TEST(getRows() == Rows(6, "........"), per_element());
}

BOOST_AUTO_TEST_CASE(CutsAtTheEdges)
{
    draw({{{-4, -3, {0, 0}, neutralShade}, {12, -3, {16 << 8, 0}, neutralShade}, {4, 13, {8 << 8, 0}, neutralShade}}});
    BOOST_TEST(getRows() == Rows({"56789ABC", "56789ABC", "56789ABC", "56789ABC", "56789ABC", "56789ABC"}),
               per_element());
}

BOOST_AUTO_TEST_CASE(Transparency)
{
    // Make column 3 transparent
    for(unsigned y = 0; y < terrains.size.y; y++)
        terrains.pixels[y * terrains.size.x + 3] = 0;
    const S2TriangleCorners corners = {
      {{0, 0, {0, 0}, neutralShade}, {6, 0, {6 << 8, 0}, neutralShade}, {0, 6, {0, 6 << 8}, neutralShade}}};
    draw(corners, true);
    BOOST_TEST(getRows() == Rows({"12.456..", "12.45...", "12.4....", "12......", "12......", "1......."}),
               per_element());
    draw(corners);
    BOOST_TEST(getRows() == Rows({"120456..", "12045...", "1204....", "120.....", "12......", "1......."}),
               per_element());
}

BOOST_AUTO_TEST_CASE(Shading)
{
    // The shading gets 4 steps brighter from the top to the bottom, and all corners show the same column
    draw({{{0, 0, {1 << 8, 0}, neutralShade},
           {8, 0, {1 << 8, 0}, neutralShade},
           {0, 4, {1 << 8, 0}, neutralShade + (4 << 8)}}});
    BOOST_TEST(getRows() == Rows({"11111111", "222222..", "3333....", "44......", "........", "........"}),
               per_element());
}

BOOST_AUTO_TEST_SUITE_END()
