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
#include "BassConfig.h"
