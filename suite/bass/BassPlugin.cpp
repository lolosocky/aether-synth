// LGN Bass: real recorded bass, played like a keyboard. A Squier Jazz Bass played with fingers (four dynamic layers,
// round robins, staccato), a picked Yamaha bass, an upright bass plucked and bowed. Every key sounds: Fold moves
// keys below or above the bass's range by octaves into it. Legato slides from note to note like a fretless glide.
// Keyswitches C0-C#0 (well below the bass range): sustain, staccato.
//
// The samples are public domain (CC0): Growlybass (Karoryfer Lecolds), Picked Bass YR (FreePats) and VS Chamber
// Orchestra 2 Community Edition (Versilian Studios). They ship inside the plugin as "LGN Bass Samples.bin"
// (built by tools/sample_pack.py bass).
#include "../common/Suite.h"
#include "../dsp/Sampler.h"
namespace {
#include "Presets.inc"
}
#include "../common/SamplerPlugin.h"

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
