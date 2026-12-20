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
#include "StringsConfig.h"
