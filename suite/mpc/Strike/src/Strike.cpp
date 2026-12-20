// LGN Strike for the MPC: the suite's synthesized drum machine on standalone MPC hardware.
//
// Eight pads, each one of 25 drum models (808 / 909 / modern / acoustic kicks and snares, claps, hats, toms,
// percussion, FX) with tune, decay, pitch sweep, tone, snap, colour, drive, click, dust, level, pan, velocity and
// reverb send, then the machine character (Clean, Analog, MPC60, SP-1200, LinnDrum, Cassette, Vinyl, Modern),
// glue compression, clipper, room, width and volume. The engine is suite/dsp/Strike.h, the same as the desktop
// plugin; the parameter mapping is the desktop plugin's own (suite/strike/StrikeMap.h).
//
// Pads listen to MIDI notes (NOTES page): by default 36 kick, 38 snare, 39 clap, 42 closed hat, 46 open hat,
// 45 cowbell, 37 rim, 49 cymbal (the General MIDI drum notes, so the keyboard plays them as a drum kit).
// Melodic Pad plays the chosen pad chromatically from notes 48 to 84.
#include "../../common/lgn_mpc.h"
#include "../../../strike/StrikeMap.h"

namespace {
#include "Params.inc"
}

class LgnStrike : public lgnmpc::Base {
public:
    static ::mpc::PluginInfo info() {
        ::mpc::PluginInfo i;
        i.name = "LGN Strike"; i.vendor = "LGN"; i.uniqueId = MPC_FOURCC('L', 'g', 'S', 'k');
        i.version = 1000; i.isInstrument = true; i.numInputs = 0; i.numOutputs = 2;
        i.tailSamples = 44100 * 4;
        return i;
    }
    LgnStrike() : Base(info(), kParamDefs, kNumParamDefs) {}

    void sync() {
        for (int i = 0; i < lgn::StrikeDsp::kPads; i++) dsp.setPad(i, strikePadFrom(*this, i));
        dsp.setGlobal(strikeGlobalFrom(*this));
    }
    void prepare(double sr, int) override { dsp.prepare(sr); sync(); }
    void reset() override { Base::reset(); dsp.allOff(); }

    void process(::mpc::ProcessContext& ctx) override {
        const int n = ctx.numFrames;
        if (changed()) sync();
        for (int k = 0; k < ctx.numMidiEvents; k++) {
            const auto& e = ctx.midi[k];
            if (e.isNoteOn()) dsp.noteOn(e.note(), e.velocity() / 127.0f, juce::jlimit(0, n - 1, e.sampleOffset));
            else if (e.isAllNotesOff()) dsp.allOff();
        }
        dsp.process(ctx.outputs[0], ctx.outputs[1], n);
        cleanOutput(ctx);
    }

private:
    lgn::StrikeDsp dsp;
};

MPC_PLUGIN_ENTRY(LgnStrike)
