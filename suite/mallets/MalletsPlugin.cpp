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
#include "MalletsConfig.h"
