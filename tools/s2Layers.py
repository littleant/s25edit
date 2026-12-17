#!/usr/bin/env python3
# Copyright (C) 2026 - 2026 Settlers Freaks <sf-team at siedler25.org>
#
# SPDX-License-Identifier: GPL-3.0-or-later

"""Calculate the parts of a WLD/SWD map that only the original S2 reads, and
compare them with the values stored in the file. S2Layers.cpp does the same when
the editor saves a map.

- land and water areas: list in the header and layer 13 (index from 0)
- building places: layer 8 (without roads and objects that only appear while
  playing, such as flags and fields)

Usage: s2Layers.py <folder with maps>...
"""
import os
import struct
import sys

# Terrain value (lower 6 bits) -> terrain class of the original S2
TERRAIN_CLASS = {
    0x00: 1, 0x01: 2, 0x02: 4, 0x03: 5, 0x04: 6, 0x05: 7, 0x06: 8, 0x07: 9,
    0x08: 0, 0x09: 0, 0x0A: 0, 0x0B: 3, 0x0C: 2, 0x0D: 3, 0x0E: 10, 0x0F: 0,
    0x10: 11, 0x11: 12, 0x12: 8, 0x13: 13, 0x14: 11, 0x15: 11, 0x16: 11,
}
SNOW, SWAMP, WATER, LAVA, BLOCKER = 4, 5, 7, 11, 13
MOUNTAIN = {2, 3}
TREE_SOIL = {0, 1, 10}
BUILDLAND = {0, 1, 8, 10}
LAND = {0, 1, 2, 3, 6, 8, 9, 10}
NOT_CONNECTING_LAND = {7, 12, 13}

# Landscape objects (type 0xC8) that nothing can be built on
BLOCKING_OBJECTS = {0x0B, *range(0x15, 0x22), *range(0x2B, 0x33)}

E, SE, SW, W, NW, NE = range(6)
NO_AREA = 254
MAX_AREAS = 250

# Upper bits of a building place. The lower 3 bits are the size:
# 0 nothing, 1 flag, 2 hut, 3 house, 4 castle, 5 mine
NO_TREE, NOT_WALKABLE, NO_FLAG, NO_ROAD = 0x08, 0x10, 0x20, 0x40


class Map:
    def __init__(self, path):
        data = open(path, "rb").read()
        self.w, self.h = struct.unpack_from("<HH", data, 2348)
        size = self.w * self.h
        offset = 2352
        self.layers = []
        for _ in range(14):
            self.layers.append(data[offset + 16:offset + 16 + size])
            offset += 16 + size
        self.areas = [struct.unpack_from("<BHHI", data, 92 + 9 * i) for i in range(MAX_AREAS)]
        # Classes of the 6 triangles around each point. The edge in direction d
        # lies between triangle d and triangle d + 1.
        self.classes = [self._classes(i % self.w, i // self.w) for i in range(size)]

    def index(self, p):
        return p[1] * self.w + p[0]

    def step(self, p, d):
        x, y = p
        if d == E:
            return (x + 1) % self.w, y
        if d == W:
            return (x - 1) % self.w, y
        odd = y & 1
        dx = odd if d in (SE, NE) else odd - 1
        dy = 1 if d in (SE, SW) else -1
        return (x + dx) % self.w, (y + dy) % self.h

    def _classes(self, x, y):
        p = (x, y)
        up = lambda q: self.layers[1][self.index(q)] & 0x3F
        down = lambda q: self.layers[2][self.index(q)] & 0x3F
        nw = self.step(p, NW)
        triangles = (up(self.step(p, NE)), down(p), up(p), down(self.step(p, W)), up(nw), down(nw))
        return [TERRAIN_CLASS.get(t, 0) for t in triangles]


def calc_areas(m):
    """Return the list entries (type, x, y, size) and the area number of each point"""
    size = m.w * m.h
    water = [all(c == WATER for c in k) for k in m.classes]
    land = [any(c in LAND for c in k) for k in m.classes]
    number = [None] * size
    areas = []
    for start in range(size):
        if number[start] is not None:
            continue
        if not water[start] and not land[start]:
            number[start] = -1
            continue
        is_water = water[start]
        number[start] = len(areas)
        todo = [start]
        count = 1
        while todo:
            i = todo.pop()
            for d in range(6):
                n = m.index(m.step((i % m.w, i // m.w), d))
                if number[n] is not None:
                    continue
                if is_water:
                    connected = water[n]
                else:
                    sides = {m.classes[i][d], m.classes[i][(d + 1) % 6]}
                    connected = land[n] and not sides <= NOT_CONNECTING_LAND
                if connected:
                    number[n] = len(areas)
                    count += 1
                    todo.append(n)
        areas.append((2 if is_water else 1, start % m.w, start // m.w, count))
    if len(areas) > MAX_AREAS:
        # The file has no room for more: keep the largest areas in map order
        largest = sorted(range(len(areas)), key=lambda i: -areas[i][3])[:MAX_AREAS]
        new_number = {old: new for new, old in enumerate(sorted(largest))}
        areas = [areas[i] for i in sorted(largest)]
        number = [new_number.get(n, NO_AREA) for n in number]
    return areas, [NO_AREA if n == -1 else n for n in number]


def calc_building_places(m):
    height = lambda p: m.layers[0][m.index(p)] & 0x7F
    places = [NO_TREE | NOT_WALKABLE | NO_FLAG | NO_ROAD] * (m.w * m.h)

    def object_at(p):
        kind = m.layers[5][m.index(p)]
        # The original editor ignores headquarters (0x80) in this calculation
        return (0, 0) if kind == 0x80 else (kind & 0xFC, m.layers[4][m.index(p)])

    def calc(p):
        classes = set(m.classes[m.index(p)])
        bits = NO_TREE | NOT_WALKABLE | NO_FLAG | NO_ROAD
        if classes & {SNOW, LAVA, BLOCKER} or classes <= {WATER, SWAMP}:
            return bits
        kind, value = object_at(p)
        if kind == 0xC4:  # tree
            return bits & ~NOT_WALKABLE
        if kind == 0xCC or (kind == 0xC8 and value in BLOCKING_OBJECTS):
            return bits
        around = {object_at(m.step(p, d))[0] for d in range(6)}
        granite, tree = 0xCC in around, 0xC4 in around
        bits &= ~(NOT_WALKABLE | NO_FLAG | NO_ROAD)
        if classes <= TREE_SOIL and not granite:
            bits &= ~NO_TREE
        flag, castle, mine, hut = 1 | bits, 4 | bits, 5 | bits, 2 | bits
        se = m.step(p, SE)
        # A building needs a flag at the point to the south-east
        if granite or places[m.index(se)] & NO_FLAG:
            return flag
        if classes <= MOUNTAIN:
            return mine if height(se) < height(p) + 4 else flag
        if not classes <= BUILDLAND or height(se) >= height(p) + 2:
            return flag
        if max(abs(height(p) - height(m.step(p, d))) for d in range(6)) > 3:
            return flag
        if tree:
            return hut
        # A castle also needs flat ground in the second ring
        q = m.step(m.step(p, NW), NW)
        for d in range(6):
            for _ in range(2):
                if abs(height(p) - height(q)) > 2:
                    return hut
                q = m.step(q, d)
        return castle

    # Twice, because a point depends on the flag bit of another point
    for _ in range(2):
        for i in range(m.w * m.h):
            places[i] = calc((i % m.w, i // m.w))
    return places


def main():
    total = same_list = same_layer = same_places = 0
    for root in sys.argv[1:]:
        for folder, _, files in os.walk(root):
            for name in sorted(files):
                if not name.lower().endswith((".swd", ".wld")):
                    continue
                m = Map(os.path.join(folder, name))
                areas, number = calc_areas(m)
                results = (
                    [a for a in m.areas if a[0]] == areas,
                    number == list(m.layers[13]),
                    calc_building_places(m) == list(m.layers[8]),
                )
                total += 1
                same_list += results[0]
                same_layer += results[1]
                same_places += results[2]
                if not all(results):
                    print(f"{name}: area list {results[0]}, area layer {results[1]}, building places {results[2]}")
    print(f"{total} maps, identical: area list {same_list}, area layer {same_layer}, building places {same_places}")


if __name__ == "__main__":
    main()
