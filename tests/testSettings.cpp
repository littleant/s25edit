// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "Settings.h"
#include "ViewScale.h"
#include "s25util/tmpFile.h"
#include <boost/test/unit_test.hpp>
#include <string>

namespace {
Settings loadText(const std::string& text)
{
    TmpFile file(".ini");
    file.getStream() << text;
    file.close();
    return loadSettings(file.filePath);
}
} // namespace

BOOST_AUTO_TEST_SUITE(SettingsFile)

BOOST_AUTO_TEST_CASE(DefaultsWithoutFile)
{
    const Settings settings = loadSettings("missing.ini");
    BOOST_TEST((settings.video.windowSize == Extent(1024, 768)));
    BOOST_TEST(!settings.video.isFullscreen);
    BOOST_TEST(settings.video.guiScalePercent == 0u);
    BOOST_TEST(!settings.dragScrolling);
}

BOOST_AUTO_TEST_CASE(LoadsWhatWasSaved)
{
    Settings settings;
    settings.video.windowSize = Extent(1300, 900);
    settings.video.fullscreenResolution = Extent(1920, 1080);
    settings.video.isFullscreen = true;
    settings.video.guiScalePercent = 150;
    settings.dragScrolling = true;
    TmpFile file(".ini");
    file.close();
    saveSettings(file.filePath, settings);

    const Settings loaded = loadSettings(file.filePath);
    BOOST_TEST((loaded.video.windowSize == settings.video.windowSize));
    BOOST_TEST((loaded.video.fullscreenResolution == settings.video.fullscreenResolution));
    BOOST_TEST(loaded.video.isFullscreen);
    BOOST_TEST(loaded.video.guiScalePercent == 150u);
    BOOST_TEST(loaded.dragScrolling);
}

BOOST_AUTO_TEST_CASE(MissingValuesGetTheirDefault)
{
    const Settings settings = loadText("[editor]\nwidth=1280\nheight=720\nfullscreen=1\ndrag_scrolling=1\n");
    BOOST_TEST((settings.video.windowSize == Extent(1280, 720)));
    BOOST_TEST(settings.video.isFullscreen);
    BOOST_TEST((settings.video.fullscreenResolution == Extent(0, 0)));
    BOOST_TEST(settings.video.guiScalePercent == 0u);
    BOOST_TEST(settings.dragScrolling);
}

BOOST_AUTO_TEST_CASE(IgnoresInvalidSizes)
{
    const Settings settings = loadText("[editor]\nwidth=-5\nheight=600\ngui_scale=-100\n");
    BOOST_TEST((settings.video.windowSize == Extent(1024, 768)));
    BOOST_TEST(settings.video.guiScalePercent == 0u);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(GuiScale)

BOOST_AUTO_TEST_CASE(ScaleIsLimitedByWindowSize)
{
    const GuiScaleRange range = getGuiScaleRange(Extent(1920, 1080), 1.5f);
    BOOST_TEST(range.min == 100u);
    BOOST_TEST(range.max == 180u);
    BOOST_TEST(range.recommended == 150u);
    BOOST_TEST(range.getUsedScale(0) == 150u);
    BOOST_TEST(range.getUsedScale(120) == 120u);
    BOOST_TEST(range.getUsedScale(300) == 180u);

    // The smallest scale is also used if the window is too small
    const GuiScaleRange smallRange = getGuiScaleRange(Extent(640, 480), 1.5f);
    BOOST_TEST(smallRange.max == 100u);
    BOOST_TEST(smallRange.recommended == 100u);
}

BOOST_AUTO_TEST_CASE(PositionsRemainTheSameWhenConvertedBack)
{
    for(const float pixelDensity : {1.f, 1.25f, 1.5f, 2.f})
    {
        for(unsigned percent = 100; percent <= 400; percent++)
        {
            // The cursor can't be placed on each pixel of the view if there are more of them than window units
            if(percent < pixelDensity * 100)
                continue;
            const ViewScale scale(percent, pixelDensity);
            int numErrors = 0;
            for(int i = -100; i < 4000; i++)
            {
                const Position pos(i, 2 * i);
                if(scale.windowToView(scale.viewToWindow(pos)) != pos)
                    numErrors++;
            }
            BOOST_TEST(numErrors == 0, "Scale " << percent << " with density " << pixelDensity);
        }
    }
}

BOOST_AUTO_TEST_CASE(SmallMovementsAreNotLost)
{
    ViewScale scale(250, 1.f);
    Position sum(0, 0);
    for(int i = 0; i < 100; i++)
        sum += scale.movementToView(Position(1, -1));
    BOOST_TEST((sum == Position(40, -40)));
    // Back to the start
    for(int i = 0; i < 100; i++)
        sum += scale.movementToView(Position(-1, 1));
    BOOST_TEST((sum == Position(0, 0)));
}

BOOST_AUTO_TEST_SUITE_END()
