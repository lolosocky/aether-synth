// LGN Brass: the players (one instrument or a section). Shared by the desktop plugin (BrassPlugin.cpp) and the
// MPC port (suite/mpc/Brass).
#pragma once
#include "../dsp/Brass.h"

namespace lgn {
struct Player { const char* name; const char* line; std::vector<BrassMember> members; };
inline const std::vector<Player>& players() {
    using namespace brass;
    static const std::vector<Player> p = {
        { "Trumpet", "Solo trumpet", { { Trumpet, 0, 0, 0 } } },
        { "Trombone", "1950s Olds trombone", { { Trombone, 0, 0, 0 } } },
        { "French Horn", "Solo horn", { { Horn, 0, 0, 0 } } },
        { "Tuba", "Solo tuba", { { Tuba, 0, 0, 0 } } },
        { "Tenor Sax", "Solo tenor sax", { { Sax, 0, 0, 0 } } },
        { "Soul Horns", "Trumpet, sax and trombone an octave down", { { Trumpet, 0, -2, -0.35, 0, 3 }, { Sax, -1, -3, 0.35, 6, -4 }, { Trombone, -1, -3, 0.05, 11, 2 } } },
        { "Brass Section", "Trumpet, horn, trombone, tuba", { { Trumpet, 0, -3, -0.3, 0, 2 }, { Horn, -1, -4, 0.4, 9, -3 }, { Trombone, -1, -4, -0.1, 5, 4 }, { Tuba, -2, -5, 0.1, 13, -2 } } },
        { "Low Brass", "Trombone with tuba an octave down", { { Trombone, 0, -1, -0.2, 0, 0 }, { Tuba, -1, -2, 0.2, 8, -3 } } },
    };
    return p;
}
} // namespace lgn
