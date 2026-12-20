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
#include "WoodwindsConfig.h"
