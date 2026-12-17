// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include "MapHistory.h"
#include <utility>

void MapHistory::startChange(const MapData& map)
{
    oldType_ = map.type;
    oldNodes_ = map.vertex;
}

void MapHistory::finishChange(const MapData& map)
{
    if(!isChanging())
        return;
    Change change{oldType_, {}};
    for(unsigned i = 0; i < oldNodes_.size(); i++)
    {
        if(oldNodes_[i] != map.vertex[i])
            change.nodes.push_back({i, oldNodes_[i]});
    }
    oldNodes_.clear();
    if(change.nodes.empty() && change.type == map.type)
        return;
    undoable_.push_back(std::move(change));
    redoable_.clear();
}

void MapHistory::clear()
{
    oldNodes_.clear();
    undoable_.clear();
    redoable_.clear();
}

void MapHistory::restore(MapData& map, std::vector<Change>& from, std::vector<Change>& to)
{
    if(from.empty())
        return;
    Change change = std::move(from.back());
    from.pop_back();
    for(ChangedNode& changed : change.nodes)
        std::swap(changed.node, map.vertex[changed.index]);
    const MapType type = std::exchange(change.type, map.type);
    if(type != map.type)
        map.setLandscape(type);
    to.push_back(std::move(change));
}
