// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#define BOOST_TEST_MODULE s25edit_Test

#include "CGame.h"
#include "CIO/CFont.h"
#include "RttrConfig.h"
#include "globals.h"
#include "lua/GameDataLoader.h"
#include "s25util/LocaleHelper.h"
#include <boost/test/unit_test.hpp>

/// Everything a map needs. Works without a window and without the files of the original game
struct EditorFixture
{
    CGame game{Extent(800, 600), false};

    EditorFixture()
    {
        BOOST_TEST_REQUIRE(LocaleHelper::init());
        BOOST_TEST_REQUIRE(RTTRCONFIG.init());
        // The data files are only copied to the build directory when the game is built
        RTTRCONFIG.overridePathMapping("RTTR", RttrConfig::getSourceDir() / "data/RTTR");
        GameDataLoader gdLoader(global::worldDesc);
        BOOST_TEST_REQUIRE(gdLoader.load());
        BOOST_TEST_REQUIRE(CFont::loadFonts());
    }
};

BOOST_TEST_GLOBAL_FIXTURE(EditorFixture);
