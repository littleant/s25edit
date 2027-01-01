// Copyright (C) 2027 - 2027 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Pictures.h"
#include <libsiedler2/ArchivItem_Bitmap_Player.h>
#include <boost/test/unit_test.hpp>
#include <array>

BOOST_AUTO_TEST_SUITE(Pictures)

BOOST_AUTO_TEST_CASE(OnlyTheTransparentColorOfThePictureIsTransparent)
{
    constexpr Uint8 outline = 0, transparent = 254;
    libsiedler2::ArchivItem_Palette palette;
    palette.set(outline, libsiedler2::ColorRGB(1, 2, 3));
    palette.setTransparentIdx(transparent);
    // The letters of the fonts have this type
    libsiedler2::ArchivItem_Bitmap_Player picture;
    const std::array<Uint8, 2> colors{outline, transparent};
    BOOST_TEST_REQUIRE(picture.create(2, 1, colors.data(), 2, 1, libsiedler2::TextureFormat::Paletted, &palette) == 0);

    const auto pixels = makePixels(picture, palette, PLAYER_BLUE);
    BOOST_TEST((pixels.get(0, 0) == libsiedler2::ColorBGRA(palette.get(outline))));
    BOOST_TEST(+pixels.get(1, 0).getAlpha() == 0);
}

BOOST_AUTO_TEST_SUITE_END()
