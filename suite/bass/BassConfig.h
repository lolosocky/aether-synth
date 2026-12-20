// LGN Bass: instruments, articulations and players (the SamplerConfig). Shared by the desktop plugin
// (BassPlugin.cpp, with common/SamplerPlugin.h) and the MPC port (suite/mpc/Bass, with mpc/common/SamplerMpc.h).
#pragma once
namespace {
enum { Finger, Pick, Upright, Bowed };
enum { Sustain, Staccato };
const SamplerConfig& samplerConfig() {
    static const SamplerConfig c = [] {
        SamplerConfig c;
        c.product = "Bass"; c.subtitle = "Real recorded bass"; c.accent = juce::Colour(0xffd9b45a);
        c.stateId = "LGNBass"; c.magic = "LGNBASS_"; c.envVar = "LGN_BASS_SAMPLES"; c.code = "BS";
        c.insts = { "Finger Bass", "Pick Bass", "Upright Bass", "Bowed Bass" };
        c.arts = { "Sustain", "Staccato" };
        c.fallback = { { Staccato }, { Sustain } };
        c.players = {
            { "Finger Bass", "Squier Jazz Bass, fingers", { { Finger } } },
            { "Pick Bass", "Yamaha bass, picked", { { Pick } } },
            { "Upright Bass", "Double bass, plucked", { { Upright } } },
            { "Bowed Bass", "Double bass, bowed", { { Bowed } } },
            { "Finger + Upright", "Electric and upright together", { { Finger, 0, -1, -0.1, 0, 0 }, { Upright, 0, -4, 0.1, 3, -3 } } },
            { "Octave Bass", "Finger bass doubled an octave up", { { Finger, 0, -1, 0, 0, 0 }, { Finger, 1, -8, 0, 4, 3 } } },
        };
        c.playerCols = 3;
        c.dials = { "attack", "release", "glide", "velocity", "humanize", "drive", "tone", "room", "width", "volume" };
        c.releaseDefault = 250;
        c.keyswitchLow = 12;
        c.credits = "Growlybass (Karoryfer), Picked Bass YR (FreePats), VSCO 2 CE (Versilian Studios), all public domain (CC0)";
        return c;
    }();
    return c;
}
} // namespace
