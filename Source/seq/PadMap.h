// Midnight Zero - Copyright (C) 2026 LexLongcoding
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include <array>

namespace PadMap
{
    enum Pad { Kick = 0, Rim, Snare, Clap, ClosedHat, OpenHat, LowTom, MidTom, HighTom, Crash, Ride, Cowbell, Conga, Shaker, Clave, Zap, numPads };
    constexpr std::array<const char*, numPads> names { "Kick", "Rim", "Snare", "Clap", "Closed Hat", "Open Hat", "Low Tom", "Mid Tom",
                                                       "High Tom", "Crash", "Ride", "Cowbell", "Conga", "Shaker", "Clave", "Zap" };
}
