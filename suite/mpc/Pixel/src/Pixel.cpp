// LGN Pixel for the MPC: the suite's 8-bit lead synthesizer on standalone MPC hardware.
// Engine: suite/dsp/Pixel.h (two console channels, duty motion, chip arpeggio, sweep, vibrato, Chord Lock, the
// Cascade arpeggiator, console crush and filter, twin, chip echo, reverb). Mapping: suite/pixel/PixelMap.h.
#include "../../common/lgn_mpc.h"
#include "../../../pixel/PixelMap.h"

namespace {
#include "Params.inc"
}

class LgnPixel : public lgnmpc::Base {
public:
    static ::mpc::PluginInfo info() {
        ::mpc::PluginInfo i;
        i.name = "LGN Pixel"; i.vendor = "LGN"; i.uniqueId = MPC_FOURCC('L', 'g', 'P', 'x');
        i.version = 1000; i.isInstrument = true; i.numInputs = 0; i.numOutputs = 2;
        i.tailSamples = 44100 * 6;
        return i;
    }
    LgnPixel() : Base(info(), kParamDefs, kNumParamDefs) {}
    void prepare(double sr, int) override { dsp.set(pixelParamsFrom(*this)); dsp.prepare(sr); }
    void reset() override { Base::reset(); dsp.allNotesOff(); }
    void process(::mpc::ProcessContext& ctx) override {
        if (changed()) dsp.set(pixelParamsFrom(*this));
        const auto& t = ctx.transport;
        dsp.setTransport(t.ppqValid ? t.ppqPos : 0.0, t.tempoValid ? t.bpm : 120.0, t.playing && t.ppqValid);
        lgnmpc::renderWithMidi(ctx, [&](const ::mpc::MidiEvent& e) {
            if (e.isNoteOn()) dsp.noteOn(e.note(), e.velocity() / 127.0f);
            else if (e.isNoteOff()) dsp.noteOff(e.note());
            else if (e.isPitchBend()) dsp.pitchBend(e.pitchBend() / 8192.0);
            else if (e.isController() && e.controller() == 1) dsp.modWheel(e.controllerValue() / 127.0);
            else if (e.isAllNotesOff()) dsp.allNotesOff();
        }, [&](float* L, float* R, int n) { dsp.process(L, R, n); });
        cleanOutput(ctx);
    }
private:
    lgn::PixelDsp dsp;
};

MPC_PLUGIN_ENTRY(LgnPixel)
