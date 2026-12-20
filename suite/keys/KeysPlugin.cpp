// LGN Keys: pianos, electric pianos and organs. Real recorded grand, upright and old upright pianos and a pipe
// organ; a modelled tine electric piano (Rhodes), reed electric piano (Wurlitzer) and tonewheel organ with a rotary
// speaker (dsp/ElectricKeys.h), since no free recordings of those allow commercial use.
//   Bark          how far the electric pianos' pickups sit off centre: clean and round to barking (organ: drive feel)
//   Bell / Click  the tine's ding, the reed's attack, the organ's key click
//   Trem / Leslie the suitcase tremolo, the Wurlitzer's vibrato, or how much organ goes through the rotary speaker
//   Speed         tremolo rate; for the organ the slow rotor speed. The mod wheel switches the rotor fast.
//
// The recordings are public domain (CC0): the Versilian Community Sample Library and VS Chamber Orchestra 2
// Community Edition, both by Versilian Studios. They ship inside the plugin as "LGN Keys Samples.bin"
// (built by tools/sample_pack.py keys).
#include "../common/Suite.h"
#include "../dsp/Sampler.h"
#include "../dsp/ElectricKeys.h"
namespace {
#include "Presets.inc"
}
#include "../common/SamplerPlugin.h"
#include "KeysConfig.h"
