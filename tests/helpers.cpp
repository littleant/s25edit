// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "helpers.h"
#include "CGame.h"
#include "MapEditing.h"
#include "RttrConfig.h"
#include <libsiedler2/Archiv.h>
#include <libsiedler2/ArchivItem_Map.h>
#include <libsiedler2/libsiedler2.h>
#include <boost/algorithm/string/case_conv.hpp>
#include <boost/filesystem.hpp>
#include <boost/test/unit_test.hpp>
#include <string>

namespace bfs = boost::filesystem;
using libsiedler2::ArchivItem_Map;

std::vector<boost::filesystem::path> getRttrMaps()
{
    std::vector<boost::filesystem::path> result;
    for(const auto& entry : bfs::recursive_directory_iterator(RTTRCONFIG.expandPath("<RTTR_RTTR>/MAPS")))
    {
        const std::string extension = boost::algorithm::to_lower_copy(entry.path().extension().string());
        if(extension == ".swd" || extension == ".wld")
            result.push_back(entry.path());
    }
    return result;
}

const ArchivItem_Map& readMap(const bfs::path& filepath, libsiedler2::Archiv& archiv)
{
    BOOST_TEST_REQUIRE(libsiedler2::load(filepath, archiv) == 0);
    const auto* map = dynamic_cast<const ArchivItem_Map*>(archiv[0]);
    BOOST_TEST_REQUIRE(map);
    return *map;
}

MapData makeMap(unsigned width, unsigned height)
{
    return createMap(Extent(width, height), MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 4, TRIANGLE_TEXTURE_WATER);
}

CGame& getGame()
{
    static CGame game = [] {
        Settings settings;
        settings.video.windowSize = Extent(800, 600);
        return CGame(settings);
    }();
    return game;
}

OpenedMap::OpenedMap(MapData map, const bfs::path& filepath) : CMap(getGame(), std::move(map), filepath) {}
