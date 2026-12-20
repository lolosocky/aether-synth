// LGN Halo for the MPC: the suite's warm analog-style polysynth on standalone MPC hardware.
// Engine: suite/dsp/Halo.h (two oscillators with unison, sub and noise, ladder / state-variable filter, two
// envelopes, LFO, chorus I / II, drive, tempo-synced delay, reverb, width). Mapping: suite/halo/HaloMap.h.
#include "../../common/lgn_mpc.h"
#include "../../../halo/HaloMap.h"

namespace {
#include "Params.inc"
}

class LgnHalo : public lgnmpc::Base {
public:
    static ::mpc::PluginInfo info() {
        ::mpc::PluginInfo i;
        i.name = "LGN Halo"; i.vendor = "LGN"; i.uniqueId = MPC_FOURCC('L', 'g', 'H', 'l');
        i.version = 1000; i.isInstrument = true; i.numInputs = 0; i.numOutputs = 2;
        i.tailSamples = 44100 * 8;
        return i;
    }
    LgnHalo() : Base(info(), kParamDefs, kNumParamDefs) {}
    void prepare(double sr, int) override { dsp.set(haloParamsFrom(*this, bpm)); dsp.prepare(sr); }
    void reset() override { Base::reset(); dsp.allOff(); }
    void process(::mpc::ProcessContext& ctx) override {
        const auto& t = ctx.transport;
        const double now = t.tempoValid ? juce::jlimit(20.0, 400.0, t.bpm) : 120.0;
        if (changed() || now != bpm) { bpm = now; dsp.set(haloParamsFrom(*this, bpm)); }
        lgnmpc::renderWithMidi(ctx, [&](const ::mpc::MidiEvent& e) {
            if (e.isNoteOn()) dsp.noteOn(e.note(), e.velocity() / 127.0f);
            else if (e.isNoteOff()) dsp.noteOff(e.note());
            else if (e.isPitchBend()) dsp.setBend(e.pitchBend() / 8192.0 * 2.0);
            else if (e.isController()) {
                const int cc = e.controller(); const double v = e.controllerValue() / 127.0;
                if (cc == 1) dsp.setWheel(v);
                else if (cc == 64) dsp.setPedal(v >= 0.5);
                else if (cc == 120 || cc == 123) dsp.allOff();
            }
        }, [&](float* L, float* R, int n) { dsp.process(L, R, n, bpm); });
        cleanOutput(ctx);
    }
private:
    lgn::HaloDsp dsp; double bpm = 120;
};

MPC_PLUGIN_ENTRY(LgnHalo)
