// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CIO/CFile.h"
#include "CMap.h"
#include "RttrConfig.h"
#include "s25util/tmpFile.h"
#include <libsiedler2/Archiv.h>
#include <libsiedler2/ArchivItem_Map.h>
#include <libsiedler2/ArchivItem_Map_Header.h>
#include <libsiedler2/libsiedler2.h>
#include <boost/algorithm/string/case_conv.hpp>
#include <boost/filesystem.hpp>
#include <boost/test/unit_test.hpp>

namespace bfs = boost::filesystem;
using libsiedler2::ArchivItem_Map;
using libsiedler2::MapLayer;

namespace {
/// All maps that are part of RTTR
std::vector<bfs::path> getRttrMaps()
{
    std::vector<bfs::path> result;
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
} // namespace

BOOST_AUTO_TEST_SUITE(MapFiles)

BOOST_AUTO_TEST_CASE(OpeningAndSavingKeepsTheMap)
{
    const std::vector<bfs::path> maps = getRttrMaps();
    BOOST_TEST(!maps.empty());
    for(const bfs::path& filepath : maps)
    {
        BOOST_TEST_CONTEXT("Map " << filepath)
        {
            auto loadedMap = CMap::loadMap(filepath);
            BOOST_TEST_REQUIRE(!!loadedMap);
            CMap editorMap(std::move(loadedMap), filepath);
            TmpFile savedFile(".swd");
            savedFile.close();
            BOOST_TEST_REQUIRE(CFile::save_file(savedFile.filePath, WLD, editorMap.getMap()));

            libsiedler2::Archiv originalArchiv, savedArchiv;
            const ArchivItem_Map& original = readMap(filepath, originalArchiv);
            const ArchivItem_Map& saved = readMap(savedFile.filePath, savedArchiv);
            for(unsigned i = 0; i < ArchivItem_Map::NUM_SWD_LAYERS; i++)
            {
                const auto layer = static_cast<MapLayer>(i);
                // Calculated by the editor
                if(layer != MapLayer::BuildingQuality)
                    BOOST_TEST((original.getLayer(layer) == saved.getLayer(layer)), "Layer " << i << " differs");
            }
        }
    }
}

BOOST_AUTO_TEST_SUITE_END()
