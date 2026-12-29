// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MapFile.h"
#include "MapCheck.h"
#include "S2Layers.h"
#include "gameData/TerrainDesc.h"
#include "s25util/fileFuncs.h"
#include "s25util/strAlgos.h"
#include "s25util/utf8.h"
#include <libsiedler2/ArchivItem_Map.h>
#include <libsiedler2/ArchivItem_Map_Header.h>
#include <libsiedler2/ErrorCodes.h>
#include <libsiedler2/oem.h>
#include <boost/filesystem/operations.hpp>
#include <boost/nowide/fstream.hpp>
#include <algorithm>
#include <array>
#include <exception>
#include <iostream>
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
    const Headquarters headquarters = getHeadquarters(map);
    for(unsigned i = 0; i < ArchivItem_Map_Header::maxPlayers; i++)
    {
        const Position pos = headquarters[i].value_or(Position(0xFFFF, 0xFFFF));
        header.setPlayerHQ(i, pos.x, pos.y);
    }
    header.setNumPlayers(static_cast<uint8_t>(
      std::count_if(headquarters.begin(), headquarters.end(), [](const auto& pos) { return pos.has_value(); })));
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

std::string toMapText(const std::string& text)
{
    std::string result = s25util::utf8ToAnsi(text).substr(0, MAX_MAP_TEXT_LENGTH);
    for(char& c : result)
    {
        // Map files have fewer characters. A missing one would end the text there
        if(libsiedler2::AnsiToOem(std::string(1, c)).front() == '\0')
            c = '?';
    }
    return result;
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
        // height is even. RTTR rejects odd heights, too.
        if(header.getGfxSet() >= NUM_LANDSCAPES || !isValidSize(header.getWidth()) || !isValidSize(header.getHeight())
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
    // RTTR can't open a map with terrain that its landscape doesn't have
    for(const MapLayer layer : {MapLayer::Terrain1, MapLayer::Terrain2})
    {
        for(auto& texture : fileMap.getLayer(layer))
        {
            if(const TerrainDesc* terrain = map.getTerrain(texture))
                texture = (texture & TERRAIN_FLAGS_MASK) | terrain->s2Id;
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
