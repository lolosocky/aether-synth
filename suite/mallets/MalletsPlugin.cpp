// LGN Mallets: mallets and bells, played like a keyboard. Real recorded vibraphone (hard and soft mallets), marimba,
// glockenspiel, xylophone, tubular bells, kalimba and hand chimes, plus a music box and a celesta built from modal
// synthesis (no free recordings of either allow commercial use). The vibraphone motor is the Tremolo knob; Release
// is the damper: short for dead notes, long to let them ring under the pedal.
//
// The recordings are public domain (CC0): the Versilian Community Sample Library and VS Chamber Orchestra 2
// Community Edition, both by Versilian Studios. They ship inside the plugin as "LGN Mallets Samples.bin"
// (built by tools/sample_pack.py mallets).
#include "../common/Suite.h"
#include "../dsp/Sampler.h"
namespace {
#include "Presets.inc"
}
#include "../common/SamplerPlugin.h"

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
