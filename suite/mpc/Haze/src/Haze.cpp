// LGN Haze for the MPC: the suite's 808 and bass synth on standalone MPC hardware.
//
// Signal flow (all in suite/dsp/Haze.h, the same engine as the desktop plugin):
//   two morphing oscillators (unison, sync, FM) + sub + noise -> one of ten filters -> bass-keeping dirt
//   -> amp envelope (with the 808 pitch envelope and glide) -> EQ, sub booster, compressor, chorus, delay,
//   reverb, width, clipper, limiter -> volume.
// The parameters, their ranges and the factory presets are generated from the desktop plugin (suite/mpc/gen.py),
// and the parameter -> engine mapping is the desktop plugin's own (suite/haze/HazeMap.h).
#include "../../common/lgn_mpc.h"
#include "../../../haze/HazeMap.h"

namespace {
#include "Params.inc"
}

class LgnHaze : public lgnmpc::Base {
public:
    static ::mpc::PluginInfo info() {
        ::mpc::PluginInfo i;
        i.name = "LGN Haze"; i.vendor = "LGN"; i.uniqueId = MPC_FOURCC('L', 'g', 'H', 'z');
        i.version = 1000; i.isInstrument = true; i.numInputs = 0; i.numOutputs = 2;
        i.tailSamples = 44100 * 6;
        return i;
    }
    LgnHaze() : Base(info(), kParamDefs, kNumParamDefs) {}

    void prepare(double sr, int) override { dsp.set(hazeParamsFrom(*this)); dsp.prepare(sr); }
    void reset() override { Base::reset(); dsp.allNotesOff(); }

    // the morph position as names, like the desktop plugin: "Saw", "Saw>Pulse 40%"
    bool customText(int index, float v, std::string& out) override {
        const std::string& id = param(index).id;
        if (id != "o1wave" && id != "o2wave") return false;
        static const char* w[4] = { "Sine", "Tri", "Saw", "Pulse" };
        const int i = juce::jlimit(0, 3, (int)std::floor(v + 0.02f));
        const float f = v - (float)i;
        if (i == 3 || f < 0.02f) { out = w[i]; return true; }
        out = std::string(w[i]) + ">" + w[i + 1] + " " + std::to_string((int)std::lround(f * 100)) + "%";
        return true;
    }

    void process(::mpc::ProcessContext& ctx) override {
        const int n = ctx.numFrames;
        if (changed()) dsp.set(hazeParamsFrom(*this));
        const auto& t = ctx.transport;
        dsp.setTransport(t.ppqValid ? t.ppqPos : 0.0, t.tempoValid ? t.bpm : 120.0, t.playing && t.ppqValid);
        for (int k = 0; k < ctx.numMidiEvents; k++) {
            const auto& e = ctx.midi[k];
            const int off = juce::jlimit(0, n - 1, e.sampleOffset);
            if (e.isNoteOn()) dsp.noteOn(e.note(), e.velocity() / 127.0f, off);
            else if (e.isNoteOff()) dsp.noteOff(e.note(), off);
            else if (e.isPitchBend()) dsp.pitchBend(e.pitchBend() / 8192.0);
            else if (e.isAllNotesOff()) dsp.allNotesOff();
            else if (e.isController() && e.controller() == 1) dsp.modWheel(e.controllerValue() / 127.0);
            else if (e.isAftertouch()) dsp.aftertouch(e.data[1] / 127.0);
            else if (e.status() == 0xA0) dsp.aftertouch(e.data[2] / 127.0);
        }
        dsp.process(ctx.outputs[0], ctx.outputs[1], n);
        cleanOutput(ctx);
    }

private:
    lgn::HazeDsp dsp;
};

MPC_PLUGIN_ENTRY(LgnHaze)
