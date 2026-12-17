// Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
//
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "MapData.h"
#include <vector>

/// Remembers the changes of a map, so that they can be undone and redone
class MapHistory
{
public:
    /// Must be called before the map is changed
    void startChange(const MapData& map);
    /// Everything changed since startChange is undone together. Returns whether something changed
    bool finishChange(const MapData& map);
    bool isChanging() const { return !oldNodes_.empty(); }

    /// Return whether there was a change to undo or redo
    bool undo(MapData& map) { return restore(map, undoable_, redoable_); }
    bool redo(MapData& map) { return restore(map, redoable_, undoable_); }

private:
    struct ChangedNode
    {
        unsigned index;
        /// The values that undo or redo puts into the map
        MapNode node;
    };
    struct Change
    {
        MapType type;
        std::vector<ChangedNode> nodes;
    };

    static bool restore(MapData& map, std::vector<Change>& from, std::vector<Change>& to);

    MapType oldType_ = MAP_GREENLAND;
    std::vector<MapNode> oldNodes_;
    std::vector<Change> undoable_;
    std::vector<Change> redoable_;
};
