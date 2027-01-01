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
    BOOST_TEST(!settings.video.isMaximized);
    BOOST_TEST(!settings.video.isFullscreen);
    BOOST_TEST(!settings.video.fullscreenResolution);
    BOOST_TEST(settings.video.guiScalePercent == 0u);
    BOOST_TEST(!settings.dragScrolling);
}

BOOST_AUTO_TEST_CASE(LoadsWhatWasSaved)
{
    Settings settings;
    settings.video.windowSize = Extent(1300, 900);
    settings.video.isMaximized = true;
    settings.video.isFullscreen = true;
    settings.video.fullscreenResolution = Extent(1280, 720);
    settings.video.guiScalePercent = 150;
    settings.dragScrolling = true;
    TmpFile file(".ini");
    file.close();
    saveSettings(file.filePath, settings);

    const Settings loaded = loadSettings(file.filePath);
    BOOST_TEST((loaded.video.windowSize == settings.video.windowSize));
    BOOST_TEST(loaded.video.isMaximized);
    BOOST_TEST(loaded.video.isFullscreen);
    BOOST_TEST((loaded.video.fullscreenResolution == settings.video.fullscreenResolution));
    BOOST_TEST(loaded.video.guiScalePercent == 150u);
    BOOST_TEST(loaded.dragScrolling);
}

BOOST_AUTO_TEST_CASE(MissingValuesGetTheirDefault)
{
    const Settings settings = loadText("[editor]\nwidth=1280\nheight=720\nfullscreen=1\ndrag_scrolling=1\n");
    BOOST_TEST((settings.video.windowSize == Extent(1280, 720)));
    BOOST_TEST(settings.video.isFullscreen);
    BOOST_TEST(!settings.video.isMaximized);
    BOOST_TEST(settings.video.guiScalePercent == 0u);
    BOOST_TEST(settings.dragScrolling);
}

BOOST_AUTO_TEST_CASE(IgnoresInvalidValues)
{
    const Settings settings = loadText("[editor]\nwidth=-5\nheight=600\nfullscreen_width=1280\ngui_scale=-100\n");
    BOOST_TEST(!settings.video.fullscreenResolution);
    BOOST_TEST((settings.video.windowSize == Extent(1024, 768)));
    BOOST_TEST(settings.video.guiScalePercent == 0u);

    const Settings settings2 = loadText("[editor]\nwidth=wide\nheight=600\nfullscreen=yes\ngui_scale=\n");
    BOOST_TEST((settings2.video.windowSize == Extent(1024, 768)));
    BOOST_TEST(!settings2.video.isFullscreen);
    BOOST_TEST(settings2.video.guiScalePercent == 0u);
}

BOOST_AUTO_TEST_SUITE_END()

BOOST_AUTO_TEST_SUITE(GuiScale)

BOOST_AUTO_TEST_CASE(ScaleIsLimitedByWindowSize)
{
    const Extent fullHd(1920, 1080);
    BOOST_TEST((calcViewSize(fullHd, 150, 0) == Extent(1280, 720)));
    BOOST_TEST((calcViewSize(fullHd, 150, 120) == Extent(1600, 900)));
    // At least 800x600 remain visible
    BOOST_TEST((calcViewSize(fullHd, 150, 300) == Extent(1066, 600)));
    BOOST_TEST((calcViewSize(Extent(1680, 1260), 100, 400) == Extent(800, 600)));
    // The smallest scale is also used if the window is too small
    BOOST_TEST((calcViewSize(Extent(640, 480), 150, 0) == Extent(640, 480)));
}

BOOST_AUTO_TEST_CASE(PositionsRemainTheSameWhenConvertedBack)
{
    const Extent windowSize(1920, 1080);
    for(unsigned percent = 100; percent <= 180; percent++)
    {
        const Position viewSize(calcViewSize(windowSize, 100, percent));
        const ViewScale scale(windowSize, Extent(viewSize));
        int numErrors = 0;
        for(int i = 0; i < viewSize.x; i++)
        {
            const Position pos(i, i % viewSize.y);
            if(scale.windowToView(scale.viewToWindow(pos)) != pos)
                numErrors++;
        }
        BOOST_TEST(numErrors == 0, "Scale " << percent);
    }
}

BOOST_AUTO_TEST_CASE(PositionsOutsideAreMovedIntoTheWindow)
{
    const ViewScale scale(Extent(2000, 1500), Extent(800, 600));
    BOOST_TEST((scale.viewToWindow(Position(-5, 300)) == Position(0, 750)));
    BOOST_TEST((scale.viewToWindow(Position(900, 600)) == Position(1999, 1499)));
}

BOOST_AUTO_TEST_CASE(SmallMovementsAreNotLost)
{
    ViewScale scale(Extent(2000, 1500), Extent(800, 600));
    Position sum(0, 0);
    for(int i = 0; i < 100; i++)
        sum += scale.movementToView(Position(1, -1));
    BOOST_TEST((sum == Position(40, -40)));
}

BOOST_AUTO_TEST_SUITE_END()
