// LGN Strings: real recorded strings, played like a keyboard. Violin, viola and cello sections, double bass, solo
// violin and concert harp, plus ready ensembles that stack the sections in octaves on every key.
// Four articulations (sustain, tremolo, spiccato, pizzicato), switchable from the panel or keyswitches C1-D#1.
// Every key sounds: Fold moves keys outside a section's range by octaves into it, so nothing falls off the end.
//
// The samples are public domain (CC0): VS Chamber Orchestra 2 Community Edition and the Versilian Community
// Sample Library, both by Versilian Studios. They ship inside the plugin as "LGN Strings Samples.bin"
// (built by tools/sample_pack.py strings).
#include "../common/Suite.h"
#include "../dsp/Sampler.h"
namespace {
#include "Presets.inc"
}
#include "../common/SamplerPlugin.h"

namespace {
enum { Violins, Violas, Cellos, Basses, SoloViolin, Harp };
enum { Sustain, Tremolo, Spiccato, Pizzicato };
const SamplerConfig& samplerConfig() {
    static const SamplerConfig c = [] {
        SamplerConfig c;
        c.product = "Strings"; c.subtitle = "Real recorded strings"; c.accent = juce::Colour(0xffc9875a);
        c.stateId = "LGNStrings"; c.magic = "LGNSTRNG"; c.envVar = "LGN_STRINGS_SAMPLES"; c.code = "ST";
        c.insts = { "Violins", "Violas", "Cellos", "Basses", "Solo Violin", "Harp" };
        c.arts = { "Sustain", "Tremolo", "Spiccato", "Pizzicato" };
        c.fallback = { { Tremolo }, { Sustain }, { Pizzicato, Sustain }, { Spiccato } };
        c.players = {
            { "Violins", "Violin section", { { Violins } } },
            { "Violas", "Viola section", { { Violas } } },
            { "Cellos", "Cello section", { { Cellos } } },
            { "Double Bass", "Solo double bass", { { Basses } } },
            { "Solo Violin", "One violinist, close", { { SoloViolin } } },
            { "Harp", "Concert harp", { { Harp, 0, 0, 0, 0, 0, Pizzicato } } },
            { "Full Strings", "Violins, violas, cellos -1, bass -2", { { Violins, 0, -2, -0.45, 0, 3 }, { Violas, 0, -4, 0.2, 7, -4 }, { Cellos, -1, -3, 0.4, 4, 2 }, { Basses, -2, -5, 0.1, 10, -2 } } },
            { "Soul Strings", "Violins with cellos an octave down", { { Violins, 0, -1, -0.3, 0, 2 }, { Cellos, -1, -3, 0.3, 6, -3 } } },
            { "Octave Violins", "Violins doubled an octave up", { { Violins, 0, -1, -0.35, 0, 2 }, { Violins, 1, -4, 0.35, 8, -3 } } },
            { "Low Strings", "Cellos with the bass an octave down", { { Cellos, 0, -1, -0.2, 0, 0 }, { Basses, -1, -3, 0.2, 8, -3 } } },
            { "Strings & Harp", "Violins and cellos with harp", { { Violins, 0, -3, -0.35, 0, 2 }, { Cellos, -1, -5, 0.35, 6, -3 }, { Harp, 0, -2, 0.1, 0, 0, Pizzicato } } },
            { "Chamber", "Solo violin, violas, cellos", { { SoloViolin, 0, -1, -0.3, 0, 0 }, { Violas, -1, -4, 0.3, 5, -3 }, { Cellos, -1, -6, 0.0, 9, 2 } } },
        };
        c.playerCols = 4;
        c.dials = { "attack", "release", "glide", "vibrato", "humanize", "velocity", "tone", "room", "drive", "width", "tune", "volume" };
        c.releaseDefault = 900;
        c.credits = "Versilian Studios VSCO 2 CE + VCSL, public domain (CC0)";
        return c;
    }();
    return c;
}
} // namespace
