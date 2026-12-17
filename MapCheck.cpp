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
    constexpr unsigned maxPlayersInGame = 8;
    constexpr unsigned maxPlayersInS2 = 7;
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
    if(numPlayers > maxPlayersInGame)
        result.push_back("Only " + std::to_string(maxPlayersInGame) + " players are possible");
    else if(numPlayers > maxPlayersInS2)
        result.push_back("Original game: Only " + std::to_string(maxPlayersInS2) + " players are possible");
    if(!playersWithoutSpaceInS2.empty())
        result.push_back("Original game: No space for the HQ of player " + getPlayerList(playersWithoutSpaceInS2));
    return result;
}
