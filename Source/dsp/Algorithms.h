// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Operator routing. A routing is: for each operator, a bitmask of the operators that modulate it; a bitmask of
// carriers (heard); and one feedback connection. The first 32 are the classic 6-operator algorithms (operators 7 and
// 8 stay free), the rest use all eight. Any connection can be changed by hand afterwards.
#pragma once
#include <array>
#include <cstdint>
#include <initializer_list>
#include <utility>
#include <vector>

namespace mz
{
struct Routing
{
    std::array<uint8_t, 8> mods {};   // mods[i] bit j: operator j+1 modulates operator i+1
    uint8_t carriers = 1;
    int fbSrc = 5, fbDst = 5;
};

inline Routing makeRouting (std::initializer_list<std::pair<int, int>> links, std::initializer_list<int> carriers, int fbSrc, int fbDst)
{
    Routing r; r.carriers = 0;
    for (auto& l : links) r.mods[(size_t) (l.second - 1)] |= (uint8_t) (1u << (l.first - 1));
    for (int c : carriers) r.carriers |= (uint8_t) (1u << (c - 1));
    r.fbSrc = fbSrc - 1; r.fbDst = fbDst - 1;
    return r;
}

inline const std::vector<Routing>& algorithms()
{
    static const std::vector<Routing> a {
        // 1-32: the DX7 set. {modulator, target} pairs, carriers, feedback from / to
        makeRouting ({{2,1},{4,3},{5,4},{6,5}}, {1,3}, 6, 6),
        makeRouting ({{2,1},{4,3},{5,4},{6,5}}, {1,3}, 2, 2),
        makeRouting ({{2,1},{3,2},{5,4},{6,5}}, {1,4}, 6, 6),
        makeRouting ({{2,1},{3,2},{5,4},{6,5}}, {1,4}, 4, 6),
        makeRouting ({{2,1},{4,3},{6,5}}, {1,3,5}, 6, 6),
        makeRouting ({{2,1},{4,3},{6,5}}, {1,3,5}, 5, 6),
        makeRouting ({{2,1},{4,3},{5,3},{6,5}}, {1,3}, 6, 6),
        makeRouting ({{2,1},{4,3},{5,3},{6,5}}, {1,3}, 4, 4),
        makeRouting ({{2,1},{4,3},{5,3},{6,5}}, {1,3}, 2, 2),
        makeRouting ({{2,1},{3,2},{5,4},{6,4}}, {1,4}, 3, 3),
        makeRouting ({{2,1},{3,2},{5,4},{6,4}}, {1,4}, 6, 6),
        makeRouting ({{2,1},{4,3},{5,3},{6,3}}, {1,3}, 2, 2),
        makeRouting ({{2,1},{4,3},{5,3},{6,3}}, {1,3}, 6, 6),
        makeRouting ({{2,1},{4,3},{5,4},{6,4}}, {1,3}, 6, 6),
        makeRouting ({{2,1},{4,3},{5,4},{6,4}}, {1,3}, 2, 2),
        makeRouting ({{2,1},{3,1},{5,1},{4,3},{6,5}}, {1}, 6, 6),
        makeRouting ({{2,1},{3,1},{5,1},{4,3},{6,5}}, {1}, 2, 2),
        makeRouting ({{2,1},{3,1},{4,1},{5,4},{6,5}}, {1}, 3, 3),
        makeRouting ({{2,1},{3,2},{6,4},{6,5}}, {1,4,5}, 6, 6),
        makeRouting ({{3,1},{3,2},{5,4},{6,4}}, {1,2,4}, 3, 3),
        makeRouting ({{3,1},{3,2},{6,4},{6,5}}, {1,2,4,5}, 3, 3),
        makeRouting ({{2,1},{6,3},{6,4},{6,5}}, {1,3,4,5}, 6, 6),
        makeRouting ({{3,2},{6,4},{6,5}}, {1,2,4,5}, 6, 6),
        makeRouting ({{6,3},{6,4},{6,5}}, {1,2,3,4,5}, 6, 6),
        makeRouting ({{6,4},{6,5}}, {1,2,3,4,5}, 6, 6),
        makeRouting ({{3,2},{5,4},{6,4}}, {1,2,4}, 6, 6),
        makeRouting ({{3,2},{5,4},{6,4}}, {1,2,4}, 3, 3),
        makeRouting ({{2,1},{4,3},{5,4}}, {1,3,6}, 5, 5),
        makeRouting ({{4,3},{6,5}}, {1,2,3,5}, 6, 6),
        makeRouting ({{4,3},{5,4}}, {1,2,3,6}, 5, 5),
        makeRouting ({{6,5}}, {1,2,3,4,5}, 6, 6),
        makeRouting ({}, {1,2,3,4,5,6}, 6, 6),
        // 33-56: eight operators
        makeRouting ({{2,1},{4,3},{6,5},{8,7}}, {1,3,5,7}, 8, 8),              // 33 four pairs
        makeRouting ({{2,1},{3,2},{4,3},{6,5},{7,6},{8,7}}, {1,5}, 8, 8),      // 34 two deep stacks
        makeRouting ({{2,1},{3,2},{5,4},{6,5},{8,7}}, {1,4,7}, 8, 8),          // 35 two stacks and a pair
        makeRouting ({{2,1},{3,1},{5,4},{6,4},{8,7}}, {1,4,7}, 8, 8),          // 36 two Y shapes and a pair
        makeRouting ({{2,1},{3,1},{4,1},{6,5},{7,5},{8,5}}, {1,5}, 8, 8),      // 37 two tripods
        makeRouting ({{8,1},{8,2},{8,3},{8,4},{8,5},{8,6},{8,7}}, {1,2,3,4,5,6,7}, 8, 8), // 38 one drives seven
        makeRouting ({{7,1},{7,2},{7,3},{8,4},{8,5},{8,6}}, {1,2,3,4,5,6}, 8, 8),         // 39 two drive six
        makeRouting ({{4,1},{4,2},{4,3},{8,5},{8,6},{8,7}}, {1,2,3,5,6,7}, 8, 8),         // 40 twin fans
        makeRouting ({{2,1},{3,2},{4,3},{5,4},{6,5},{7,6},{8,7}}, {1}, 8, 8),  // 41 one tall stack
        makeRouting ({{2,1},{3,1},{4,2},{5,2},{6,3},{7,3},{8,7}}, {1}, 8, 8),  // 42 tree
        makeRouting ({{2,1},{4,3},{5,4},{6,4},{8,7}}, {1,3,7}, 8, 8),          // 43 e-piano plus body
        makeRouting ({{2,1},{4,3},{6,5}}, {1,3,5,7,8}, 6, 6),                  // 44 three pairs, two sines
        makeRouting ({{6,1},{6,2},{7,3},{7,4},{8,5}}, {1,2,3,4,5}, 8, 8),      // 45 string section
        makeRouting ({{2,1},{3,2},{4,1},{6,5},{7,6},{8,5}}, {1,5}, 8, 8),      // 46 twin hooks
        makeRouting ({}, {1,2,3,4,5,6,7,8}, 8, 8),                             // 47 eight-drawbar organ
        makeRouting ({{8,7}}, {1,2,3,4,5,6,7}, 8, 8),                          // 48 seven bars and growl
        makeRouting ({{2,1},{4,3},{6,5},{8,2},{8,4},{8,6}}, {1,3,5,7}, 8, 8),  // 49 shared breath
        makeRouting ({{3,1},{3,2},{4,3},{7,5},{7,6},{8,7}}, {1,2,5,6}, 8, 8),  // 50 split stacks
        makeRouting ({{2,1},{3,1},{4,1},{5,1},{6,1},{7,1},{8,1}}, {1}, 8, 8),  // 51 seven into one
        makeRouting ({{2,1},{3,2},{4,3},{6,5},{8,7}}, {1,5,7}, 4, 4),          // 52 lead with halo
        makeRouting ({{5,1},{6,2},{7,3},{8,4},{6,1},{5,2},{8,3},{7,4}}, {1,2,3,4}, 8, 8), // 53 crossed pairs
        makeRouting ({{2,1},{3,2},{5,4},{7,6},{8,7}}, {1,4,6}, 8, 8),          // 54 bell choir
        makeRouting ({{2,1},{3,1},{5,4},{6,5},{7,5},{8,7}}, {1,4}, 8, 8),      // 55 bass and bite
        makeRouting ({{3,1},{4,2},{5,3},{5,4},{6,5},{8,7}}, {1,2,7}, 8, 8)     // 56 diamond
    };
    return a;
}
} // namespace mz
