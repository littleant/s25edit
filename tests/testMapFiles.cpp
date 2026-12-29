// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "CGame.h"
#include "CMap.h"
#include "MapEditing.h"
#include "MapFile.h"
#include "helpers.h"
#include "gameData/TerrainDesc.h"
#include "s25util/tmpFile.h"
#include <libsiedler2/Archiv.h>
#include <libsiedler2/ArchivItem_Map.h>
#include <libsiedler2/ArchivItem_Map_Header.h>
#include <boost/filesystem.hpp>
#include <boost/nowide/fstream.hpp>
#include <boost/test/unit_test.hpp>
#include <array>
#include <string>
#include <vector>

namespace bfs = boost::filesystem;
using libsiedler2::ArchivItem_Map;
using libsiedler2::ArchivItem_Map_Header;
using libsiedler2::MapLayer;

BOOST_AUTO_TEST_SUITE(MapFiles)

BOOST_AUTO_TEST_CASE(OpeningAndSavingKeepsTheMap)
{
    const std::vector<bfs::path> maps = getRttrMaps();
    BOOST_TEST(!maps.empty());
    for(const bfs::path& filepath : maps)
    {
        BOOST_TEST_CONTEXT("Map " << filepath)
        {
            auto loadedMap = loadMapFile(filepath);
            BOOST_TEST_REQUIRE(!!loadedMap);
            OpenedMap editorMap(std::move(*loadedMap), filepath);
            TmpFile savedFile(".swd");
            savedFile.close();
            BOOST_TEST_REQUIRE(saveMapFile(savedFile.filePath, editorMap.getMap()).success);

            libsiedler2::Archiv originalArchiv, savedArchiv;
            const ArchivItem_Map& original = readMap(filepath, originalArchiv);
            const ArchivItem_Map& saved = readMap(savedFile.filePath, savedArchiv);
            for(unsigned i = 0; i < ArchivItem_Map::NUM_SWD_LAYERS; i++)
            {
                const auto layer = static_cast<MapLayer>(i);
                // Calculated when saving
                if(layer != MapLayer::BuildingQuality && layer != MapLayer::Lakes)
                    BOOST_TEST((original.getLayer(layer) == saved.getLayer(layer)), "Layer " << i << " differs");
            }
            BOOST_TEST(original.getHeader().getName() == saved.getHeader().getName());
            BOOST_TEST(original.getHeader().getAuthor() == saved.getHeader().getAuthor());
            BOOST_TEST(original.getHeader().getGfxSet() == saved.getHeader().getGfxSet());
            BOOST_TEST(original.getHeader().getNumPlayers() == saved.getHeader().getNumPlayers());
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
    MapData map = makeMap();
    map.header.setName("12345678901234567890");
    map.getVertex(5, 5).rsuTexture |= 0x80;
    BOOST_TEST_REQUIRE(saveMapFile(file.filePath, map).success);
    const auto loaded = loadMapFile(file.filePath);
    BOOST_TEST_REQUIRE(!!loaded);
    BOOST_TEST(loaded->header.getName() == "12345678901234567890");
    BOOST_TEST(loaded->getVertex(5, 5).rsuTexture == (TRIANGLE_TEXTURE_MEADOW1 | 0x80));

    // Missing mark for the end of the file, incomplete layer, incomplete header, empty and missing file
    const uintmax_t fileSize = bfs::file_size(file.filePath);
    for(const uintmax_t newSize : {fileSize - 1, fileSize - 2, uintmax_t(1000), uintmax_t(0)})
    {
        bfs::resize_file(file.filePath, newSize);
        BOOST_TEST(!loadMapFile(file.filePath));
    }
    BOOST_TEST(!loadMapFile(file.filePath.parent_path() / "missing.swd"));

    // RTTR can't use maps with an odd height. An odd width is possible
    BOOST_TEST_REQUIRE(saveMapFile(file.filePath, makeMap(33, 32)).success);
    BOOST_TEST(!!loadMapFile(file.filePath));
    BOOST_TEST_REQUIRE(saveMapFile(file.filePath, makeMap(32, 33)).success);
    BOOST_TEST(!loadMapFile(file.filePath));

    const auto canBeLoaded = [&file](unsigned width, unsigned height) {
        BOOST_TEST_REQUIRE(saveMapFile(file.filePath, makeMap(width, height)).success);
        return !!loadMapFile(file.filePath);
    };
    BOOST_TEST(canBeLoaded(32, 2048));
    BOOST_TEST(canBeLoaded(2048, 32));
    BOOST_TEST(!canBeLoaded(31, 32));
    BOOST_TEST(!canBeLoaded(32, 30));
    BOOST_TEST(!canBeLoaded(2049, 32));
    BOOST_TEST(!canBeLoaded(32, 2050));
}

BOOST_AUTO_TEST_CASE(NewMapHasNoOwner)
{
    TmpFile file(".swd");
    file.close();
    OpenedMap map(makeMap(64, 48));
    BOOST_TEST_REQUIRE(saveMapFile(file.filePath, map.getMap()).success);
    libsiedler2::Archiv archiv;
    const ArchivItem_Map& saved = readMap(file.filePath, archiv);
    BOOST_TEST(saved.getHeader().getWidth() == 64);
    BOOST_TEST(saved.getHeader().getHeight() == 48);
    BOOST_TEST(saved.getHeader().getNumPlayers() == 0);
    // In S2, the value 0 would mean that the point belongs to the first player
    BOOST_TEST((saved.getLayer(MapLayer::Unknown9) == std::vector<uint8_t>(64 * 48, 0x07)));
}

BOOST_AUTO_TEST_CASE(LongNamesAreCut)
{
    OpenedMap map(makeMap());
    map.setMapname("A name with 23 letters.");
    BOOST_TEST(map.getMapname() == "A name with 23 lett");
    map.setAuthor("An author with 26 letters.");
    BOOST_TEST(map.getAuthor() == "An author with 26 l");
}

BOOST_AUTO_TEST_CASE(NamesWithUmlauts)
{
    OpenedMap map(makeMap());
    // 19 characters, but 25 bytes
    const std::string name = u8"\u00C4\u00D6\u00DC\u00DF\u00E9 Gro\u00DFe Inseln!";
    map.setMapname(name);
    map.setAuthor(u8"J\u00F6rg \u0416");
    BOOST_TEST(map.getMapname() == name);

    TmpFile file(".swd");
    BOOST_TEST_REQUIRE(saveMapFile(file.filePath, map.getMap()).success);
    // The file contains the characters of S2
    std::array<char, 56> header;
    boost::nowide::ifstream stream(file.filePath, std::ios::binary);
    BOOST_TEST_REQUIRE(stream.read(header.data(), header.size()).good());
    BOOST_TEST(std::string(&header[10], 19)
               == "\x8E\x99\x9A\xE1\x82 Gro\xE1"
                  "e Inseln!");
    BOOST_TEST(std::string(&header[36]) == "J\x94rg ?");

    OpenedMap loaded(loadMapFile(file.filePath).value());
    BOOST_TEST(loaded.getMapname() == name);
    BOOST_TEST(loaded.getAuthor() == u8"J\u00F6rg ?");

    // Characters that Windows-1252 has, but not the map file
    map.setMapname(u8"5\u20AC \u201EInsel\u201C");
    BOOST_TEST(map.getMapname() == "5? ?Insel?");
    map.setAuthor(u8"\u0160.");
    BOOST_TEST(map.getAuthor() == "?.");
}

BOOST_AUTO_TEST_CASE(FailedSavingKeepsTheOldFile)
{
    TmpFile file(".swd");
    file.close();
    const auto map = makeMap();
    BOOST_TEST_REQUIRE(saveMapFile(file.filePath, map).success);
    const uintmax_t fileSize = bfs::file_size(file.filePath);

    // The temporary file can't be created if a folder with this name exists
    bfs::path blockingFolder = file.filePath;
    blockingFolder += ".tmp";
    bfs::create_directories(blockingFolder / "content");
    const bool saved = saveMapFile(file.filePath, makeMap(64, 64)).success;
    BOOST_TEST(bfs::exists(blockingFolder / "content"));
    bfs::remove_all(blockingFolder);
    BOOST_TEST(!saved);
    BOOST_TEST(bfs::file_size(file.filePath) == fileSize);

    BOOST_TEST(!saveMapFile(file.filePath.parent_path() / "missing folder" / "map.swd", map).success);
}

BOOST_AUTO_TEST_CASE(FailedSavingKeepsTheFileOfTheMap)
{
    TmpFile file(".swd");
    file.close();
    CGame& game = getGame();
    game.openMap(makeMap(), file.filePath);
    game.getMap()->turn();
    game.saveMap(file.filePath.parent_path() / "missing folder" / "map.swd");
    BOOST_TEST(game.getMap()->getFilepath() == file.filePath);
    BOOST_TEST(game.getMap()->hasUnsavedChanges());
    game.saveMap(file.filePath);
    BOOST_TEST(!game.getMap()->hasUnsavedChanges());
    game.closeMap();
}

BOOST_AUTO_TEST_CASE(TerrainOfOtherLandscapes)
{
    TmpFile file(".swd");
    file.close();
    BOOST_TEST_REQUIRE(saveMapFile(file.filePath, makeMap()).success);
    libsiedler2::Archiv archiv;
    readMap(file.filePath, archiv);
    auto& map = dynamic_cast<ArchivItem_Map&>(*archiv[0]);
    const auto openWithTerrain = [&](Uint8 terrain) {
        map.getLayer(MapLayer::Terrain1)[0] = terrain;
        {
            boost::nowide::ofstream stream(file.filePath, std::ios::binary);
            BOOST_TEST_REQUIRE(map.write(stream) == 0);
        }
        return loadMapFile(file.filePath);
    };
    // The second lava of the wasteland is lava in a greenland map
    const auto loaded = openWithTerrain(TRIANGLE_TEXTURE_COLOR);
    BOOST_TEST_REQUIRE(!!loaded);
    BOOST_TEST(loaded->vertex[0].rsuTexture == TRIANGLE_TEXTURE_COLOR);
    BOOST_TEST(loaded->getTerrain(TRIANGLE_TEXTURE_COLOR)->s2Id == TRIANGLE_TEXTURE_LAVA);
    // No landscape has this terrain
    BOOST_TEST(!openWithTerrain(0x3F));
}

BOOST_AUTO_TEST_CASE(ProblemsAreFoundWhenSaving)
{
    using Problems = std::vector<std::string>;
    MapData map = createMap(Extent(128, 128), MAP_GREENLAND, TRIANGLE_TEXTURE_MEADOW1, 0, TRIANGLE_TEXTURE_MEADOW1);
    const auto save = [&map] {
        TmpFile file(".swd");
        file.close();
        const MapSaveResult result = saveMapFile(file.filePath, map);
        BOOST_TEST_REQUIRE(result.success);
        libsiedler2::Archiv archiv;
        const ArchivItem_Map& saved = readMap(file.filePath, archiv);
        BOOST_TEST(saved.getHeader().isMarkedInvalid() == !result.problems.empty());
        return result.problems;
    };
    const auto getPos = [](unsigned player) { return Position(player % 4 * 30 + 5, player / 4 * 30 + 5); };

    BOOST_TEST((save() == Problems{"There are no players"}));
    placeHeadquarters(map, getPos(0), 0);
    BOOST_TEST((save() == Problems{}));
    placeHeadquarters(map, getPos(3), 3);
    BOOST_TEST((save() == Problems{"No HQ for player 2, 3"}));
    for(unsigned i = 1; i < 7; i++)
        placeHeadquarters(map, getPos(i), i);
    BOOST_TEST((save() == Problems{}));
    placeHeadquarters(map, getPos(7), 7);
    BOOST_TEST((save() == Problems{"S2: Only 7 players are possible"}));
    placeHeadquarters(map, getPos(8), 8);
    BOOST_TEST((save() == Problems{"Only 8 players are possible"}));
    removeHeadquarters(map, getPos(7));
    removeHeadquarters(map, getPos(8));
    // Granite next to the headquarters of player 2
    for(const Position offset : {Position(1, 0), Position(0, 1), Position(1, 1)})
        addObject(map, getPos(1) + offset, 0x01, 0xCC);
    BOOST_TEST((save() == Problems{"S2: No space for the HQ of player 2"}));
}

BOOST_AUTO_TEST_CASE(FilenamesForMaps)
{
    BOOST_TEST((makeMapFilename("MyMap") == bfs::path("MyMap.SWD")));
    BOOST_TEST((makeMapFilename("MyMap.v2") == bfs::path("MyMap.v2.SWD")));
    BOOST_TEST((makeMapFilename("MyMap.swd") == bfs::path("MyMap.swd")));
    BOOST_TEST((makeMapFilename("MyMap.WLD") == bfs::path("MyMap.WLD")));
    for(const char* name : {"", "   ", "MyMap.", "MyMap ", ".hidden", "a/b", "NUL", "NUL.swd"})
        BOOST_TEST(!makeMapFilename(name).has_value(), "Name: " << name);
}

BOOST_AUTO_TEST_SUITE_END()
