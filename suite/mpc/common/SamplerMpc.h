// SamplerMpc.h - the shell of LGN's sampled instruments (Strings, Woodwinds, Mallets, Bass, Keys) on the MPC.
//
// The desktop shell is common/SamplerPlugin.h (JUCE). This is the same processor without JUCE: the same
// SamplerConfig (each plugin's <Name>Config.h is shared), the same sampler engine (dsp/Sampler.h), the same
// parameters, MIDI handling (keyswitches, sustain pedal, mod wheel / CC11 dynamics) and output chain (drive,
// tone shelf, room, width, volume, soft ceiling).
//
// Samples: Content/<Name>.lgnpk (mpc/make_pack.py: the desktop pack decoded to 16-bit PCM). An instrument is read
// from the card the first time a player needs it, on a worker thread, and shared by every instance of the plugin;
// until it is in memory its notes are silent.
#pragma once
#include "lgn_mpc.h"
#include "PackMpc.h"
#include "../../dsp/Sampler.h"
#include "../../dsp/Reverb.h"
#include <array>
#include <condition_variable>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <thread>

namespace {
using namespace lgn;

struct SynthLayer {
    virtual ~SynthLayer() = default;
    virtual void prepare(double sr, int maxBlock) = 0;
    virtual void set(const std::function<float(const char*)>& p) = 0;
    virtual void noteOn(int inst, int key, int note, double vel, double gainDb, double pan, double detuneCents) = 0;
    virtual void noteOff(int key) = 0;
    virtual void pedal(bool down) = 0;
    virtual void bend(double semis) = 0;
    virtual void controller(int cc, double v) = 0;
    virtual void allOff() = 0;
    virtual void process(float* L, float* R, int n) = 0;
    virtual void sounding(std::array<float, 128>& keys) const = 0;
    virtual int activeVoices() const = 0;
};

struct SamplerPlayer { const char* name; const char* line; std::vector<SamplerMember> members; };
struct SamplerConfig {
    const char* product = "Sampler";
    const char* subtitle = "";
    juce::Colour accent{ 0xffd0a060 };
    const char* stateId = "LGNSampler";
    const char* magic = "LGNSMPLR";
    const char* envVar = "LGN_SAMPLER_SAMPLES";
    std::vector<const char*> insts, arts;
    std::vector<std::vector<int>> fallback;
    std::vector<SamplerPlayer> players; int playerCols = 4;
    std::vector<const char*> dials;
    int keyswitchLow = 24;
    bool keyswitchDefault = true, legatoDefault = false, foldDefault = true;
    double releaseDefault = 600;
    const char* credits = "";
    const char* code = "SM";
    std::function<void(SamplerSettings&, std::function<float(const char*)>)> tweak;
    std::function<std::unique_ptr<SynthLayer>()> synth; int firstSynthInst = 1 << 20;
    std::map<juce::String, juce::String> labels;
    juce::String modwheelLabel = "Mod wheel = dynamics";
};
const SamplerConfig& samplerConfig();

// ------------------------------------------------------------------ the sample pack, shared by every instance
using SamplerPack = lgnmpc::PackLoader<SamplerZone, SamplerLibrary>;
inline SamplerPack& samplerPack() {
    static SamplerPack pack;
    static bool configured = [] {
        SamplerPack* p = &pack;
        SamplerPack::Setup s;
        const auto& cfg = samplerConfig();
        s.file = std::string("LGN ") + cfg.product + ".lgnpk";
        s.numInsts = (int)cfg.insts.size();
        s.instOf = [](const std::string& n) { const auto& v = samplerConfig().insts; for (int i = 0; i < (int)v.size(); i++) if (n == v[(size_t)i]) return i; return -1; };
        s.artOf = [](const std::string& n) { const auto& v = samplerConfig().arts; for (int i = 0; i < (int)v.size(); i++) if (n == v[(size_t)i]) return i; return -1; };
        s.init = [](SamplerLibrary& l) { const auto& c = samplerConfig(); l.numInsts = (int)c.insts.size(); l.numArts = (int)c.arts.size(); l.fallback = c.fallback; };
        p->configure(std::move(s));
        return true;
    }();
    (void)configured;
    return pack;
}

// ------------------------------------------------------------------ processor
class SamplerMpc : public lgnmpc::Base {
public:
    SamplerMpc(const ::mpc::PluginInfo& info, const lgnmpc::Def* defs, int count) : Base(info, defs, count) {
        samplerPack().retain();
        samplerPack().want(neededMask());
    }
    void prepare(double sr, int maxBlock) override {
        sampleRate = sr; engine.prepare(sr);
        for (auto& f : tone) f.reset();
        exprS.setTime(sr, 0.02); exprS.reset(1);
        verb.prepare(sr);
        if (samplerConfig().synth && !synthL) synthL = samplerConfig().synth();
        if (synthL) synthL->prepare(sr, std::max(maxBlock, 4096));
        settings.members.reserve(16);
        rebuild();
    }
    ~SamplerMpc() override { engine.setLibrary(nullptr); lib.reset(); samplerPack().release(); }
    void reset() override { Base::reset(); engine.reset(); verb.reset(); if (synthL) synthL->allOff(); }

    int numArts() const { return (int)samplerConfig().arts.size(); }
    int articulation() const {
        const int panel = (int)std::lround(p("art"));
        return ksArt >= 0 && panel == ksPanel ? ksArt : panel;
    }
    int playerIndex() const { return std::min(std::max(0, (int)std::lround(p("player"))), (int)samplerConfig().players.size() - 1); }
    bool isKeyswitch(int note) const { const int lo = samplerConfig().keyswitchLow; return numArts() > 1 && note >= lo && note < lo + numArts(); }
    uint64_t neededMask() const { uint64_t m = 0; for (auto& x : samplerConfig().players[(size_t)playerIndex()].members) if (x.inst < samplerConfig().firstSynthInst) m |= 1ull << x.inst; return m; }
    double sectionGain() const { return 1.0 / std::sqrt((double)samplerConfig().players[(size_t)playerIndex()].members.size()); }

    // the engine settings from the parameters (only when something changed: this copies the player's members)
    void rebuild() {
        SamplerSettings& s = settings;
        s.art = articulation();
        const int oct = (int)std::lround(p("octave")) - 2;
        s.members = samplerConfig().players[(size_t)playerIndex()].members;
        for (auto& m : s.members) m.octave += oct;
        s.attackMs = p("attack"); s.releaseMs = p("release");
        s.legato = p("legato") > 0.5f; s.glideMs = p("glide");
        s.scoop = p("scoop") / 100.0; s.fall = p("fall") / 100.0; s.vibrato = p("vibrato") / 100.0;
        s.tremolo = p("tremolo") / 100.0; s.tremRate = p("tremrate");
        s.humanize = p("humanize") / 100.0; s.velSens = p("velocity") / 100.0; s.tuneCents = p("tune");
        s.fold = p("fold") > 0.5f;
        if (samplerConfig().tweak) samplerConfig().tweak(s, [this](const char* id) { return p(id); });
        engine.set(s);
        if (synthL) synthL->set([this](const char* id) { return p(id); });
        need = neededMask();
        samplerPack().want(need);
    }

    void process(::mpc::ProcessContext& ctx) override {
        const int n = ctx.numFrames;
        float* L = ctx.outputs[0]; float* R = ctx.outputs[1];
        if (changed()) rebuild();
        if (lib == nullptr || haveMask != need) {
            auto& pack = samplerPack();
            const bool r = pack.ready(need);
            if (auto l = pack.tryLibrary()) {
                if (l.get() != lastSnap) { lib = l; lastSnap = l.get(); engine.setLibrary(lib); }
                haveMask = r ? need : 0;
            }
        }
        const bool ks = p("keyswitch") > 0.5f, wheel = p("modwheel") > 0.5f;
        const int firstSynth = samplerConfig().firstSynthInst;
        int pos = 0;
        auto render = [&](int upto) {
            if (upto > pos) { engine.process(L + pos, R + pos, upto - pos); if (synthL) synthL->process(L + pos, R + pos, upto - pos); pos = upto; }
        };
        for (int k = 0; k < ctx.numMidiEvents; k++) {
            const auto& e = ctx.midi[k];
            render(std::min(std::max(0, e.sampleOffset), n));
            if (e.isNoteOn()) {
                const int note = e.note();
                if (ks && isKeyswitch(note)) {
                    ksArt = note - samplerConfig().keyswitchLow; ksPanel = (int)std::lround(p("art"));
                    settings.art = articulation(); engine.set(settings);
                    continue;
                }
                const float vel = e.velocity() / 127.0f;
                engine.noteOn(note, vel);
                if (synthL) for (const auto& m : settings.members) if (m.inst >= firstSynth) {
                    const int nn = note + 12 * m.octave;
                    if (nn >= 0 && nn < 128) synthL->noteOn(m.inst - firstSynth, note, nn, vel, m.gainDb, m.pan, m.detuneCents + settings.tuneCents);
                }
            } else if (e.isNoteOff()) {
                const int note = e.note();
                if (ks && isKeyswitch(note)) continue;
                engine.noteOff(note);
                if (synthL) synthL->noteOff(note);
            } else if (e.isPitchBend()) {
                engine.setBend(e.pitchBend() / 8192.0 * 2.0); if (synthL) synthL->bend(e.pitchBend() / 8192.0 * 2.0);
            } else if (e.isController()) {
                const int cc = e.controller(); const double v = e.controllerValue() / 127.0;
                if (synthL) synthL->controller(cc, v);
                if (cc == 1 && wheel) wheelValue = v;
                else if (cc == 11) cc11 = v;
                else if (cc == 64) { engine.setPedal(v >= 0.5); if (synthL) synthL->pedal(v >= 0.5); }
                else if (cc == 120 || cc == 123) { engine.allOff(); if (synthL) synthL->allOff(); }
                if (cc == 1 && synthL) synthL->set([this](const char* id) { return p(id); });   // the Leslie speed follows the wheel
            }
        }
        const double ex = (wheel ? wheelValue : 1.0) * cc11;
        engine.setExpression(exprS.next(ex));
        render(n);
        // drive (warm saturation, level-matched), tone tilt, room, width, volume, soft ceiling
        const double drive = p("drive") / 100.0;
        const double kd = 1.0 + 7.0 * drive * drive, comp = 1.0 / std::tanh(std::min(kd * 0.35, 3.0)) * 0.35;
        const double t = p("tone") / 100.0;
        const double shelf = (t - 0.5) * 18.0 - (1.0 - ex) * 6.0;
        if (std::abs(shelf - lastShelf) > 0.01) { for (auto& f : tone) f.set(Svf::highShelf, sampleRate, 2200, 0.6, shelf); lastShelf = shelf; }
        for (int i = 0; i < n; i++) {
            double l = L[i], r = R[i];
            if (drive > 0.005) { l = std::tanh(l * kd) * comp; r = std::tanh(r * kd) * comp; }
            L[i] = (float)tone[0].process(l); R[i] = (float)tone[1].process(r);
        }
        const double room = p("room") / 100.0;
        if (room > 0.005 || verbOn) {
            VerbParams vp; vp.character = room < 0.5 ? VerbDsp::room : VerbDsp::hall; vp.sizePct = 35 + 50 * room; vp.decayS = 0.7 + 2.6 * room;
            vp.preMs = 12; vp.dampHz = 6500; vp.lowCutHz = 180; vp.mix = 0.45 * room; vp.modPct = 25;
            verb.set(vp);
            float* ch[2] = { L, R };
            verb.process(ch, 2, n);
            verbOn = room > 0.005 || engine.activeVoices() > 0 || (synthL && synthL->activeVoices() > 0);
        }
        const double w = p("width") / 100.0, vol = dbToGain(p("volume")) * sectionGain();
        for (int i = 0; i < n; i++) {
            double l = L[i], r = R[i];
            const double mid = 0.5 * (l + r), side = 0.5 * (l - r) * w;
            l = (mid + side) * vol; r = (mid - side) * vol;
            auto soft = [](double x) { const double a = std::abs(x); return a < 0.7 ? x : std::copysign(0.7 + 0.29 * std::tanh((a - 0.7) / 0.29), x); };
            L[i] = (float)soft(l); R[i] = (float)soft(r);
        }
        cleanOutput(ctx);
    }

private:
    SamplerEngine engine;
    SamplerSettings settings;
    std::shared_ptr<const SamplerLibrary> lib;
    const void* lastSnap = nullptr; uint64_t haveMask = 0, need = 0;
    int ksArt = -1, ksPanel = -1;
    double sampleRate = 44100, wheelValue = 1, cc11 = 1, lastShelf = 1e9;
    std::array<Svf, 2> tone{};
    Smooth exprS;
    VerbDsp verb; bool verbOn = false;
    std::unique_ptr<SynthLayer> synthL;
};
} // namespace
