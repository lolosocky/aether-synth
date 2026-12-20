// LGN Mallets: instruments, articulations and players (the SamplerConfig). Shared by the desktop plugin
// (MalletsPlugin.cpp, with common/SamplerPlugin.h) and the MPC port (suite/mpc/Mallets, with mpc/common/SamplerMpc.h).
#pragma once
namespace {
enum { Vibes, SoftVibes, Marimba, Glock, Xylo, Tubular, Kalimba, Chimes, MusicBox, Celesta };
const SamplerConfig& samplerConfig() {
    static const SamplerConfig c = [] {
        SamplerConfig c;
        c.product = "Mallets"; c.subtitle = "Mallets, bells and music box"; c.accent = juce::Colour(0xff7fb4d8);
        c.stateId = "LGNMallets"; c.magic = "LGNMALLT"; c.envVar = "LGN_MALLETS_SAMPLES"; c.code = "ML";
        c.insts = { "Vibraphone", "Soft Vibes", "Marimba", "Glockenspiel", "Xylophone", "Tubular Bells", "Kalimba", "Hand Chimes", "Music Box", "Celesta" };
        c.arts = { "Hit" };
        c.fallback = { {} };
        c.players = {
            { "Vibraphone", "Hard mallets, bright", { { Vibes } } },
            { "Soft Vibes", "Soft mallets, round", { { SoftVibes } } },
            { "Marimba", "Rosewood marimba", { { Marimba } } },
            { "Glockenspiel", "Steel bars, sparkle", { { Glock } } },
            { "Xylophone", "Hard and woody", { { Xylo } } },
            { "Tubular Bells", "Orchestral chimes", { { Tubular } } },
            { "Kalimba", "Kenyan thumb piano", { { Kalimba } } },
            { "Hand Chimes", "Tuned hand chimes", { { Chimes } } },
            { "Music Box", "Wind-up comb and drum", { { MusicBox } } },
            { "Celesta", "Felt hammers on steel plates", { { Celesta } } },
            { "Vibes & Glock", "Vibraphone with glockenspiel on top", { { Vibes, 0, -1, -0.25, 0, 0 }, { Glock, 1, -9, 0.3, 0, 3 } } },
            { "Lullaby", "Music box with celesta under it", { { MusicBox, 0, -1, -0.3, 0, 0 }, { Celesta, -1, -5, 0.3, 4, -4 } } },
        };
        c.playerCols = 4;
        c.dials = { "attack", "release", "tremolo", "tremrate", "humanize", "velocity", "tone", "room", "drive", "width", "tune", "volume" };
        c.releaseDefault = 1500;
        c.keyswitchDefault = false;
        c.credits = "Versilian Studios VCSL + VSCO 2 CE, public domain (CC0). Music box and celesta: LGN modal synthesis";
        return c;
    }();
    return c;
}
} // namespace
