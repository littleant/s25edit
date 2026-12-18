// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MapFile.h"
#include "MapCheck.h"
#include "S2Layers.h"
#include "gameData/TerrainDesc.h"
#include "s25util/fileFuncs.h"
#include "s25util/strAlgos.h"
#include <libsiedler2/ArchivItem_Map.h>
#include <libsiedler2/ArchivItem_Map_Header.h>
#include <libsiedler2/ErrorCodes.h>
#include <boost/filesystem/operations.hpp>
#include <boost/nowide/fstream.hpp>
#include <array>
#include <exception>
#include <iostream>
#include <set>
#include <utility>

namespace bfs = boost::filesystem;
using libsiedler2::ArchivItem_Map;
using libsiedler2::ArchivItem_Map_Header;
using libsiedler2::MapLayer;

namespace {
/// All layers that are kept when opening and saving a map. The others are calculated when saving
constexpr std::array<std::pair<MapLayer, Uint8 MapNode::*>, ArchivItem_Map::NUM_SWD_LAYERS - 2> nodeLayers = {{
  {MapLayer::Altitude, &MapNode::h},
  {MapLayer::Terrain1, &MapNode::rsuTexture},
  {MapLayer::Terrain2, &MapNode::usdTexture},
  {MapLayer::RoadsOld, &MapNode::road},
  {MapLayer::ObjectIndex, &MapNode::objectType},
  {MapLayer::ObjectType, &MapNode::objectInfo},
  {MapLayer::Animals, &MapNode::animal},
  {MapLayer::Unknown7, &MapNode::unknown1},
  {MapLayer::Unknown9, &MapNode::unknown2},
  {MapLayer::Unknown10, &MapNode::unknown3},
  {MapLayer::Resources, &MapNode::resource},
  {MapLayer::Shadows, &MapNode::shading},
}};

/// The header contains the number of players and the headquarters of the first players
void setPlayers(ArchivItem_Map_Header& header, const MapData& map)
{
    for(unsigned i = 0; i < ArchivItem_Map_Header::maxPlayers; i++)
        header.setPlayerHQ(i, 0xFFFF, 0xFFFF);
    std::set<unsigned> players;
    for(unsigned y = 0; y < map.size.y; y++)
    {
        for(unsigned x = 0; x < map.size.x; x++)
        {
            const MapNode& node = map.getVertex(x, y);
            const unsigned player = node.objectType;
            // The game ignores invalid player numbers, which some maps contain
            if(node.objectInfo != 0x80 || player >= MAXPLAYERS)
                continue;
            players.insert(player);
            if(player < ArchivItem_Map_Header::maxPlayers)
                header.setPlayerHQ(player, x, y);
        }
    }
    header.setNumPlayers(static_cast<uint8_t>(players.size()));
}

bool writeMap(const bfs::path& filepath, const ArchivItem_Map& map)
{
    boost::nowide::ofstream file(filepath, std::ios::binary);
    if(map.write(file) != libsiedler2::ErrorCode::NONE)
        return false;
    // Write the buffered data now, so that errors like a full disk are noticed
    file.close();
    return !file.fail();
}
} // namespace

std::optional<bfs::path> makeMapFilename(const std::string& name)
{
    bfs::path filename = name;
    const std::string extension = s25util::toLower(filename.extension().string());
    if(extension != ".swd" && extension != ".wld")
        filename += ".SWD";
    if(!isValidFileName(name) || !isValidFileName(filename.string()))
        return std::nullopt;
    return filename;
}

std::optional<MapData> loadMapFile(const bfs::path& filepath)
{
    try
    {
        boost::nowide::ifstream file(filepath, std::ios::binary);
        ArchivItem_Map fileMap;
        if(const int errorCode = fileMap.load(file, false))
        {
            std::cerr << "Could not read " << filepath << ": " << libsiedler2::getErrorString(errorCode) << "\n";
            return std::nullopt;
        }

        const ArchivItem_Map_Header& header = fileMap.getHeader();
        const auto isValidSize = [](int size) { return size >= MIN_MAP_SIZE && size <= MAX_MAP_SIZE; };
        // Maps repeat in all directions. Every other row is shifted, so the last row only fits to the first one if the
        // height is even. The game doesn't support other maps either.
        if(header.getGfxSet() > MAP_WINTERLAND || !isValidSize(header.getWidth()) || !isValidSize(header.getHeight())
           || header.getHeight() % 2 != 0)
        {
            std::cerr << "Invalid landscape or size in " << filepath << "\n";
            return std::nullopt;
        }
        MapData map;
        map.header = header;
        map.size = Extent(header.getWidth(), header.getHeight());
        map.setLandscape(MapType(header.getGfxSet()));
        map.vertex.resize(map.size.x * map.size.y);
        for(const auto& [layer, member] : nodeLayers)
        {
            // Throws an exception if the layer is missing
            const auto& values = fileMap.getLayer(layer);
            for(size_t i = 0; i < map.vertex.size(); i++)
                map.vertex[i].*member = values[i];
        }
        for(const MapNode& node : map.vertex)
        {
            if(!map.getTerrain(node.rsuTexture) || !map.getTerrain(node.usdTexture))
            {
                std::cerr << "Unknown terrain in " << filepath << "\n";
                return std::nullopt;
            }
        }
        return map;
    } catch(const std::exception& e)
    {
        std::cerr << "Could not read " << filepath << ": " << e.what() << "\n";
        return std::nullopt;
    }
}

MapSaveResult saveMapFile(const bfs::path& filepath, const MapData& map)
{
    auto header = std::make_unique<ArchivItem_Map_Header>(map.header);
    header->setWidth(map.size.x);
    header->setHeight(map.size.y);
    header->setGfxSet(map.type);
    setPlayers(*header, map);

    ArchivItem_Map fileMap;
    fileMap.init(std::move(header));
    for(const auto& [layer, member] : nodeLayers)
    {
        auto& values = fileMap.getLayer(layer);
        for(size_t i = 0; i < map.vertex.size(); i++)
            values[i] = map.vertex[i].*member;
    }
    // The game can't open a map with terrain that its landscape doesn't have
    for(const MapLayer layer : {MapLayer::Terrain1, MapLayer::Terrain2})
    {
        for(auto& texture : fileMap.getLayer(layer))
        {
            if(const TerrainDesc* terrain = map.getTerrain(texture))
                texture = (texture & 0xC0) | terrain->s2Id;
        }
    }
    calcS2Layers(fileMap);
    MapSaveResult result;
    result.problems = getMapProblems(map, getPlayersWithoutSpaceInS2(fileMap));
    fileMap.getHeader().setMarkedInvalid(!result.problems.empty());

    bfs::path tmpFilepath = filepath;
    tmpFilepath += ".tmp";
    boost::system::error_code ec;
    if(writeMap(tmpFilepath, fileMap))
    {
        bfs::rename(tmpFilepath, filepath, ec);
        result.success = !ec;
        if(ec)
            std::cerr << "Could not replace " << filepath << ": " << ec.message() << "\n";
    } else
        std::cerr << "Could not write " << tmpFilepath << "\n";
    if(!result.success)
        bfs::remove(tmpFilepath, ec);
    return result;
}
