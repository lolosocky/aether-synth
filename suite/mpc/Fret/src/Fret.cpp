// LGN Fret for the MPC: the suite's physically modelled guitar on standalone MPC hardware, played like a keyboard
// (every key sounds; notes outside the guitar move by octaves into its range).
// Engine: suite/dsp/Guitar.h (strings, pluck, body, pickups, amp, cabinet, chorus, delay, room). Mapping:
// suite/fret/FretMap.h.
#include "../../common/lgn_mpc.h"
#include "../../../fret/FretMap.h"

namespace {
#include "Params.inc"
}

class LgnFret : public lgnmpc::Base {
public:
    static ::mpc::PluginInfo info() {
        ::mpc::PluginInfo i;
        i.name = "LGN Fret"; i.vendor = "LGN"; i.uniqueId = MPC_FOURCC('F', 'r', 'e', 't');
        i.version = 1000; i.isInstrument = true; i.numInputs = 0; i.numOutputs = 2;
        i.tailSamples = 44100 * 4;
        return i;
    }
    LgnFret() : Base(info(), kParamDefs, kNumParamDefs) {}
    void prepare(double sr, int) override { dsp.set(fretParamsFrom(*this, bpm)); dsp.prepare(sr); }
    void reset() override { Base::reset(); dsp.allNotesOff(); }
    void process(::mpc::ProcessContext& ctx) override {
        const int n = ctx.numFrames;
        const auto& t = ctx.transport;
        const double now = t.tempoValid ? juce::jlimit(20.0, 400.0, t.bpm) : 120.0;
        if (changed() || now != bpm) { bpm = now; dsp.set(fretParamsFrom(*this, bpm)); }
        for (int k = 0; k < ctx.numMidiEvents; k++) {
            const auto& e = ctx.midi[k];
            const int off = juce::jlimit(0, n - 1, e.sampleOffset);
            if (e.isNoteOn()) dsp.noteOn(e.note(), e.velocity() / 127.0f, off);
            else if (e.isNoteOff()) dsp.noteOff(e.note(), off);
            else if (e.isPitchBend()) dsp.pitchBend(e.pitchBend() / 8192.0);
            else if (e.isAllNotesOff()) dsp.allNotesOff();
            else if (e.isController() && e.controller() == 1) dsp.modWheel(e.controllerValue() / 127.0);
            else if (e.isController() && e.controller() == 64) dsp.sustainPedal(e.controllerValue() >= 64);
        }
        dsp.process(ctx.outputs[0], ctx.outputs[1], n);
        cleanOutput(ctx);
    }
private:
    lgn::GuitarDsp dsp; double bpm = 120;
};

MPC_PLUGIN_ENTRY(LgnFret)
