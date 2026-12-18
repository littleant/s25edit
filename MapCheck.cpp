// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MapCheck.h"
#include <algorithm>

std::string getPlayerList(const std::vector<unsigned>& players)
{
    std::string result;
    for(const unsigned player : players)
    {
        if(!result.empty())
            result += ", ";
        result += std::to_string(player + 1);
    }
    return result;
}

std::vector<std::string> getMapProblems(const MapData& map, const std::vector<unsigned>& playersWithoutSpaceInS2)
{
    constexpr unsigned maxPlayersInRTTR = 8;
    constexpr unsigned maxPlayersInS2 = libsiedler2::ArchivItem_Map_Header::maxPlayers;
    const Headquarters headquarters = getHeadquarters(map);
    const auto lastPlayer =
      std::find_if(headquarters.rbegin(), headquarters.rend(), [](const auto& hq) { return !!hq; });
    const auto numPlayers = static_cast<unsigned>(headquarters.rend() - lastPlayer);
    if(numPlayers == 0)
        return {"There are no players"};

    std::vector<std::string> result;
    std::vector<unsigned> missingPlayers;
    for(unsigned i = 0; i < numPlayers; i++)
    {
        if(!headquarters[i])
            missingPlayers.push_back(i);
    }
    if(!missingPlayers.empty())
        result.push_back("No HQ for player " + getPlayerList(missingPlayers));
    if(numPlayers > maxPlayersInRTTR)
        result.push_back("Only " + std::to_string(maxPlayersInRTTR) + " players are possible");
    else if(numPlayers > maxPlayersInS2)
        result.push_back("S2: Only " + std::to_string(maxPlayersInS2) + " players are possible");
    if(!playersWithoutSpaceInS2.empty())
        result.push_back("S2: No space for the HQ of player " + getPlayerList(playersWithoutSpaceInS2));
    return result;
}
