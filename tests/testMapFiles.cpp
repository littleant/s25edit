// Copyright (C) 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CMap.h"
#include "MapFile.h"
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
using libsiedler2::ArchivItem_Map_Header;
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
            BOOST_TEST_REQUIRE(saveMapFile(savedFile.filePath, *editorMap.getMap()));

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
            BOOST_TEST(original.getHeader().getName() == saved.getHeader().getName());
            BOOST_TEST(original.getHeader().getAuthor() == saved.getHeader().getAuthor());
            BOOST_TEST(original.getHeader().getGfxSet() == saved.getHeader().getGfxSet());
            for(unsigned i = 0; i < ArchivItem_Map_Header::maxPlayers; i++)
            {
                uint16_t x, y, savedX, savedY;
                original.getHeader().getPlayerHQ(i, x, y);
                saved.getHeader().getPlayerHQ(i, savedX, savedY);
                // Some maps contain (0, 0) or only a part of the mark for missing players
                const bool hasPlayer = x != 0xFFFF && (x != 0 || y != 0);
                BOOST_TEST(((hasPlayer ? x : 0xFFFF) == savedX && (hasPlayer ? y : 0xFFFF) == savedY),
                           "HQ of player " << i << " differs");
            }
        }
    }
}

BOOST_AUTO_TEST_CASE(UnusualFiles)
{
    TmpFile file(".swd");
    file.close();
    auto map = CMap::generateMap();
    map->header.setName("12345678901234567890");
    map->getVertex(5, 5).rsuTexture |= 0x80;
    BOOST_TEST_REQUIRE(saveMapFile(file.filePath, *map));
    map = CMap::loadMap(file.filePath);
    BOOST_TEST_REQUIRE(!!map);
    BOOST_TEST(map->header.getName() == "12345678901234567890");
    BOOST_TEST(CMap(std::move(map), file.filePath).getMap()->getVertex(5, 5).rsuTexture
               == (TRIANGLE_TEXTURE_MEADOW1 | 0x80));

    // Only the mark for the end of the file is missing
    const uintmax_t fileSize = bfs::file_size(file.filePath);
    bfs::resize_file(file.filePath, fileSize - 1);
    BOOST_TEST(!!CMap::loadMap(file.filePath));
    // Incomplete layer, incomplete header, empty and missing file
    for(const uintmax_t newSize : {fileSize - 2, uintmax_t(1000), uintmax_t(0)})
    {
        bfs::resize_file(file.filePath, newSize);
        BOOST_TEST(!CMap::loadMap(file.filePath));
    }
    BOOST_TEST(!CMap::loadMap(file.filePath.parent_path() / "missing.swd"));
}

BOOST_AUTO_TEST_CASE(NewMapHasNoOwner)
{
    TmpFile file(".swd");
    file.close();
    CMap map(CMap::generateMap(64, 48), "");
    BOOST_TEST_REQUIRE(saveMapFile(file.filePath, *map.getMap()));
    libsiedler2::Archiv archiv;
    const ArchivItem_Map& saved = readMap(file.filePath, archiv);
    BOOST_TEST(saved.getHeader().getWidth() == 64);
    BOOST_TEST(saved.getHeader().getHeight() == 48);
    BOOST_TEST(saved.getHeader().getNumPlayers() == 0);
    // In the original game, the value 0 would mean that the point belongs to the first player
    BOOST_TEST((saved.getLayer(MapLayer::Unknown9) == std::vector<uint8_t>(64 * 48, 0x07)));
}

BOOST_AUTO_TEST_CASE(LongNamesAreCut)
{
    CMap map(CMap::generateMap(), "");
    map.getMap()->header.setName("A name with 23 letters.");
    map.setMapname("A name with 23 letters.");
    BOOST_TEST(map.getMapname() == "A name with 23 letters.");
    map.setMapname("B name with 23 letters.");
    BOOST_TEST(map.getMapname() == "B name with 23 lett");
    map.setAuthor("An author with 26 letters.");
    BOOST_TEST(map.getAuthor() == "An author with 26 l");
}

BOOST_AUTO_TEST_CASE(FailedSavingKeepsTheOldFile)
{
    TmpFile file(".swd");
    file.close();
    const auto map = CMap::generateMap();
    BOOST_TEST_REQUIRE(saveMapFile(file.filePath, *map));
    const uintmax_t fileSize = bfs::file_size(file.filePath);

    // The temporary file can't be created if a folder with this name exists
    bfs::path blockingFolder = file.filePath;
    blockingFolder += ".tmp";
    bfs::create_directories(blockingFolder / "content");
    const bool saved = saveMapFile(file.filePath, *CMap::generateMap(64, 64));
    BOOST_TEST(bfs::exists(blockingFolder / "content"));
    bfs::remove_all(blockingFolder);
    BOOST_TEST(!saved);
    BOOST_TEST(bfs::file_size(file.filePath) == fileSize);

    BOOST_TEST(!saveMapFile(file.filePath.parent_path() / "missing folder" / "map.swd", *map));
}

BOOST_AUTO_TEST_SUITE_END()
