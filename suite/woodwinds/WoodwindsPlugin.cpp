// LGN Woodwinds: real recorded woodwinds, played like a keyboard. Flute, piccolo, clarinet, oboe, bassoon, recorder,
// ocarina and harmonica, plus doubled flutes and woodwind sections. Sustain, vibrato and staccato (keyswitches C1-D1).
// Sustains loop seamlessly and end with the player's own release; legato slides, scoops and falls.
//
// The samples are public domain (CC0): VS Chamber Orchestra 2 Community Edition and the Versilian Community
// Sample Library, both by Versilian Studios. They ship inside the plugin as "LGN Woodwinds Samples.bin"
// (built by tools/sample_pack.py woodwinds).
#include "../common/Suite.h"
#include "../dsp/Sampler.h"
namespace {
#include "Presets.inc"
}
#include "../common/SamplerPlugin.h"

namespace {
enum { Flute, Piccolo, Clarinet, Oboe, Bassoon, Recorder, Ocarina, Harmonica };
enum { Sustain, Vibrato, Staccato };
const SamplerConfig& samplerConfig() {
    static const SamplerConfig c = [] {
        SamplerConfig c;
        c.product = "Woodwinds"; c.subtitle = "Real recorded woodwinds"; c.accent = juce::Colour(0xff8fbf8a);
        c.stateId = "LGNWoodwinds"; c.magic = "LGNWINDS"; c.envVar = "LGN_WOODWINDS_SAMPLES"; c.code = "WW";
        c.insts = { "Flute", "Piccolo", "Clarinet", "Oboe", "Bassoon", "Recorder", "Ocarina", "Harmonica" };
        c.arts = { "Sustain", "Vibrato", "Staccato" };
        c.fallback = { { Vibrato }, { Sustain }, { Sustain } };
        c.players = {
            { "Flute", "Concert flute", { { Flute } } },
            { "Piccolo", "Piccolo, an octave above the flute", { { Piccolo } } },
            { "Clarinet", "B-flat clarinet", { { Clarinet } } },
            { "Oboe", "Oboe", { { Oboe } } },
            { "Bassoon", "Bassoon", { { Bassoon } } },
            { "Recorder", "Baroque alto recorder", { { Recorder } } },
            { "Ocarina", "Clay ocarina", { { Ocarina } } },
            { "Harmonica", "Hohner diatonic harp", { { Harmonica } } },
            { "Doubled Flutes", "Two flutes, wide", { { Flute, 0, -1, -0.45, 0, 5 }, { Flute, 0, -1, 0.45, 14, -6 } } },
            { "Flute & Clarinet", "Clarinet an octave under the flute", { { Flute, 0, -1, -0.3, 0, 2 }, { Clarinet, -1, -3, 0.3, 7, -3 } } },
            { "Woodwind Section", "Flute, oboe, clarinet -1, bassoon -2", { { Flute, 0, -2, -0.4, 0, 3 }, { Oboe, 0, -5, 0.35, 6, -3 }, { Clarinet, -1, -3, -0.1, 9, 2 }, { Bassoon, -2, -4, 0.2, 12, -2 } } },
            { "Low Reeds", "Clarinet with bassoon an octave down", { { Clarinet, 0, -1, -0.25, 0, 0 }, { Bassoon, -1, -3, 0.25, 8, -3 } } },
        };
        c.playerCols = 4;
        c.dials = { "attack", "release", "glide", "scoop", "fall", "vibrato", "humanize", "velocity", "tone", "room", "width", "volume" };
        c.releaseDefault = 700;
        c.credits = "Versilian Studios VSCO 2 CE + VCSL, public domain (CC0)";
        return c;
    }();
    return c;
}
} // namespace
