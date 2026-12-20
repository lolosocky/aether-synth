// LGN Gagaku for the MPC: Japanese court and folk instruments on standalone MPC hardware.
//
// Instruments (all modelled; suite/dsp/Gagaku*.h, the same engines as the desktop plugin): the shō (keys play
// single pipes, notes 36-46 play the eleven aitake chords, the mod wheel is breath pressure), the ryūteki,
// komabue, hichiriki and shakuhachi flutes and reeds, the koto, gakusō, biwa and shamisen (the pitch wheel presses
// behind the bridge), and three drum sets (court drums, taiko, temple), where each key is a stroke or a roll.
// Then the hall: distance (the far end loses its top), a reverb fed above 150 Hz, and the level.
// The desktop plugin can also play shō recordings from a folder on the computer; on the MPC the modelled reed
// plays every pipe. The reverb is the Freeverb design the desktop plugin uses (JUCE's dsp::Reverb), rewritten
// here without JUCE.
#include "../../common/lgn_mpc.h"
#include "../../../dsp/GagakuFlute.h"
#include "../../../dsp/GagakuPluck.h"
#include "../../../dsp/GagakuDrum.h"

namespace {
#include "Params.inc"

constexpr int kChordNote = 36;

// Freeverb (Jezar at Dreampoint, public domain), with the parameter mapping of JUCE's dsp::Reverb.
class Freeverb {
public:
    struct Params { float roomSize = 0.5f, damping = 0.5f, wetLevel = 0.33f, dryLevel = 0.4f, width = 1.0f; };
    void prepare(double sr) {
        static const int comb[] = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 }, ap[] = { 556, 441, 341, 225 };
        const double k = sr / 44100.0;
        for (int c = 0; c < 2; c++) {
            for (int i = 0; i < 8; i++) combs[c][i].init((int)((comb[i] + 23 * c) * k));
            for (int i = 0; i < 4; i++) aps[c][i].init((int)((ap[i] + 23 * c) * k));
        }
    }
    void set(const Params& p) {
        const float wet = p.wetLevel * 3.0f;
        dry = p.dryLevel * 2.0f; wet1 = 0.5f * wet * (1.0f + p.width); wet2 = 0.5f * wet * (1.0f - p.width);
        damp = p.damping * 0.4f; feedback = p.roomSize * 0.28f + 0.7f;
    }
    void process(float* L, float* R, int n) {
        for (int i = 0; i < n; i++) {
            const float in = (L[i] + R[i]) * 0.015f;
            float oL = 0, oR = 0;
            for (int j = 0; j < 8; j++) { oL += combs[0][j].process(in, damp, feedback); oR += combs[1][j].process(in, damp, feedback); }
            for (int j = 0; j < 4; j++) { oL = aps[0][j].process(oL); oR = aps[1][j].process(oR); }
            const float l = L[i], r = R[i];
            L[i] = oL * wet1 + oR * wet2 + l * dry; R[i] = oR * wet1 + oL * wet2 + r * dry;
        }
    }
private:
    struct Comb {
        std::vector<float> buf; int idx = 0; float last = 0;
        void init(int n) { buf.assign((size_t)std::max(1, n), 0.0f); idx = 0; last = 0; }
        float process(float x, float d, float fb) {
            const float out = buf[(size_t)idx];
            last = out * (1.0f - d) + last * d;
            buf[(size_t)idx] = x + last * fb;
            if (++idx >= (int)buf.size()) idx = 0;
            return out;
        }
    };
    struct AllPass {
        std::vector<float> buf; int idx = 0;
        void init(int n) { buf.assign((size_t)std::max(1, n), 0.0f); idx = 0; }
        float process(float x) {
            const float b = buf[(size_t)idx];
            buf[(size_t)idx] = x + b * 0.5f;
            if (++idx >= (int)buf.size()) idx = 0;
            return b - x;
        }
    };
    Comb combs[2][8]; AllPass aps[2][4];
    float dry = 0, wet1 = 0, wet2 = 0, damp = 0, feedback = 0;
};
} // namespace

class LgnGagaku : public lgnmpc::Base {
public:
    static ::mpc::PluginInfo info() {
        ::mpc::PluginInfo i;
        i.name = "LGN Gagaku"; i.vendor = "LGN"; i.uniqueId = MPC_FOURCC('L', 'g', 'G', 'k');
        i.version = 1000; i.isInstrument = true; i.numInputs = 0; i.numOutputs = 2;
        i.tailSamples = 44100 * 4;
        return i;
    }
    LgnGagaku() : Base(info(), kParamDefs, kNumParamDefs) {}

    void prepare(double sr, int maxBlock) override {
        rate = sr;
        sho.prepare(sr);
        ryu.prepare(sr, gk::ryuteki()); kom.prepare(sr, gk::komabue()); hich.prepare(sr, gk::hichiriki()); shaku.prepare(sr, gk::shakuhachi());
        koto.prepare(sr, gk::koto()); gaku.prepare(sr, gk::gakuso()); biwa.prepare(sr, gk::biwa()); sham.prepare(sr, gk::shamisen());
        court.prepare(sr, gk::courtKit()); taiko.prepare(sr, gk::taikoKit()); temple.prepare(sr, gk::templeKit());
        verb.prepare(sr);
        wetL.assign((size_t)std::max(1024, maxBlock * 2), 0.0f); wetR = wetL;
        hp[0] = hp[1] = 0; lpL = lpR = 0;
        keyPipe.fill(-1); pipeKeys.fill(0);
    }
    void reset() override { Base::reset(); allOff(); }

    void process(::mpc::ProcessContext& ctx) override {
        const int n = ctx.numFrames;
        sho.set.air = p("air") / 100.0f;
        sho.set.buzz = p("buzz") / 100.0f;
        sho.set.attack = p("speak") / 1000.0f;
        sho.set.roll = p("roll") / 100.0f;
        sho.set.pythagorean = p("pure") > 0.5f;
        sho.set.tune = p("tune");
        sho.flipBreath = p("turn") > 0.5f;
        const int inst = juce::jlimit(0, 11, (int)p("inst"));
        for (auto* d : { &court, &taiko, &temple }) { d->set.bright = p("dtone"); d->set.rollSpeed = p("rollspd") / 100.0f; }
        for (auto* k : { &koto, &gaku, &biwa, &sham }) { k->set.tune = p("tune"); k->set.ring = p("ring") / 100.0f; k->set.bright = p("ptone"); k->set.click = p("click") / 100.0f; }
        if (inst != instNow) { allOff(); koto.set.bend = gaku.set.bend = biwa.set.bend = sham.set.bend = 0; instNow = inst; }
        hich.set.scoop = p("embai");
        for (auto* f : { &ryu, &kom, &hich, &shaku }) {
            f->set.tune = p("tune");
            f->set.air = p("air") / 100.0f * (0.5f / 0.3f);
            f->set.attack = p("fswell") / 1000.0f;
            f->set.glide = p("glide") / 1000.0f;
            f->set.wander = p("wander") / 100.0f;
            f->set.vibrato = p("vib") / 100.0f;
        }
        lgnmpc::renderWithMidi(ctx, [&](const ::mpc::MidiEvent& e) { handle(e); },
                               [&](float* L, float* R, int len) { renderAll(L, R, len); });
        post(ctx.outputs[0], ctx.outputs[1], n);
        cleanOutput(ctx);
    }

private:
    gk::Sho sho;
    gk::Flute ryu, kom, hich, shaku;
    gk::Pluck koto, gaku, biwa, sham;
    gk::Drums court, taiko, temple;
    gk::Drums* drums() { return instNow == 9 ? &court : instNow == 10 ? &taiko : instNow == 11 ? &temple : nullptr; }
    gk::Pluck* plucker() { return instNow == 5 ? &koto : instNow == 6 ? &gaku : instNow == 7 ? &biwa : instNow == 8 ? &sham : nullptr; }
    gk::Flute* flute() { return instNow == 1 ? &ryu : instNow == 2 ? &kom : instNow == 3 ? &hich : instNow == 4 ? &shaku : nullptr; }

    void allOff() {
        sho.allOff(); ryu.allOff(); kom.allOff(); hich.allOff(); shaku.allOff(); koto.allOff(); gaku.allOff(); biwa.allOff(); sham.allOff();
        court.allOff(); taiko.allOff(); temple.allOff(); keyPipe.fill(-1); pipeKeys.fill(0);
    }
    void handle(const ::mpc::MidiEvent& m) {
        const float vel = m.velocity() / 127.0f;
        if (auto* dr = drums()) {
            if (m.isNoteOn()) dr->noteOn(m.note(), vel);
            else if (m.isNoteOff()) dr->noteOff(m.note());
            else if (m.isAllNotesOff()) dr->allOff();
            return;
        }
        if (auto* pk = plucker()) {
            if (m.isNoteOn()) pk->noteOn(m.note(), vel);
            else if (m.isNoteOff()) pk->noteOff(m.note());
            else if (m.isPitchBend()) pk->set.bend = m.pitchBend() / 8192.0f * 2.0f;
            else if (m.isAllNotesOff()) pk->allOff();
            return;
        }
        if (auto* f = flute()) {
            if (m.isNoteOn()) f->noteOn(m.note(), vel);
            else if (m.isNoteOff()) f->noteOff(m.note());
            else if (m.isController() && m.controller() == 1) { const float v = std::max(0.05f, m.controllerValue() / 127.0f); ryu.set.pressure = kom.set.pressure = hich.set.pressure = shaku.set.pressure = v; sho.set.pressure = v; }
            else if (m.isAllNotesOff()) f->allOff();
            return;
        }
        if (m.isNoteOn()) {
            const int k = m.note();
            if (k >= kChordNote && k < kChordNote + gk::kChords) { sho.chordOn(k - kChordNote, vel); return; }
            const int pipe = gk::nearestPipe(k);
            if (keyPipe[(size_t)k] >= 0) return;
            keyPipe[(size_t)k] = pipe;
            if (pipeKeys[(size_t)pipe]++ == 0) sho.pipeOn(pipe, vel);
        } else if (m.isNoteOff()) {
            const int k = m.note();
            if (k >= kChordNote && k < kChordNote + gk::kChords) { sho.chordOff(k - kChordNote); return; }
            const int pipe = keyPipe[(size_t)k];
            if (pipe < 0) return;
            keyPipe[(size_t)k] = -1;
            if (--pipeKeys[(size_t)pipe] <= 0) { pipeKeys[(size_t)pipe] = 0; sho.pipeOff(pipe); }
        } else if (m.isController() && m.controller() == 1) {
            sho.set.pressure = std::max(0.05f, m.controllerValue() / 127.0f);
        } else if (m.isAllNotesOff()) {
            sho.allOff(); keyPipe.fill(-1); pipeKeys.fill(0);
        }
    }
    void renderAll(float* L, float* R, int len) {
        sho.render(L, R, len); ryu.render(L, R, len); kom.render(L, R, len); hich.render(L, R, len); shaku.render(L, R, len);
        koto.render(L, R, len); gaku.render(L, R, len); biwa.render(L, R, len); sham.render(L, R, len);
        court.render(L, R, len); taiko.render(L, R, len); temple.render(L, R, len);
    }
    void post(float* L, float* R, int n) {
        const float hall = p("hall") / 100.0f, dist = p("distance") / 100.0f;
        const float fc = 18000.0f * std::pow(0.22f, dist);
        const float a = 1.0f - std::exp(-2.0f * 3.14159265f * fc / (float)rate);
        for (int i = 0; i < n; i++) { lpL += a * (L[i] - lpL); L[i] = lpL; lpR += a * (R[i] - lpR); R[i] = lpR; }
        Freeverb::Params vp;
        vp.roomSize = 0.86f; vp.damping = 0.38f + 0.3f * dist; vp.width = 1.0f;
        vp.wetLevel = juce::jlimit(0.0f, 1.0f, hall * (0.5f + 0.6f * dist));
        const float dry = juce::jlimit(0.0f, 1.0f, 1.0f - 0.35f * hall - 0.4f * dist);
        vp.dryLevel = 0.0f;
        verb.set(vp);
        if ((int)wetL.size() < n) return;   // never: prepare sizes it for the largest block
        const float h = std::exp(-2.0f * 3.14159265f * 150.0f / (float)rate);
        for (int i = 0; i < n; i++) {   // the hall is fed above ~150 Hz
            hp[0] = h * hp[0] + (1 - h) * L[i]; wetL[(size_t)i] = L[i] - hp[0];
            hp[1] = h * hp[1] + (1 - h) * R[i]; wetR[(size_t)i] = R[i] - hp[1];
        }
        verb.process(wetL.data(), wetR.data(), n);
        const float g = std::pow(10.0f, p("level") / 20.0f);
        for (int i = 0; i < n; i++) { L[i] = (L[i] * dry + wetL[(size_t)i]) * g; R[i] = (R[i] * dry + wetR[(size_t)i]) * g; }
    }

    double rate = 44100;
    int instNow = 0;
    Freeverb verb;
    std::vector<float> wetL, wetR; float hp[2] = { 0, 0 };
    float lpL = 0, lpR = 0;
    std::array<int, 128> keyPipe{}; std::array<int, gk::kPipes> pipeKeys{};
};

MPC_PLUGIN_ENTRY(LgnGagaku)
