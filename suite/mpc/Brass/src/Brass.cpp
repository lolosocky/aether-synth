// LGN Brass for the MPC: real recorded brass on standalone MPC hardware. Trumpet, trombone, French horn, tuba and
// tenor sax, plus sections that stack the players in octaves on every key. Seven articulations (sustain, vibrato,
// staccato, straight mute, harmon mute, fall, growl), from the screen or keyswitches C1-F#1 (notes 24-30).
// Engine: suite/dsp/Brass.h; players: suite/brass/BrassPlayers.h (both shared with the desktop plugin).
// Samples: Content/LGN Brass.lgnpk (the desktop pack decoded by mpc/make_pack.py), loaded per instrument.
#include "../../common/lgn_mpc.h"
#include "../../common/PackMpc.h"
#include "../../../brass/BrassPlayers.h"

namespace {
#include "Params.inc"
using namespace lgn;
constexpr int kKeyswitchLow = 24;

using BrassPack = lgnmpc::PackLoader<BrassZone, BrassLibrary>;
BrassPack& brassPack() {
    static BrassPack pack;
    static bool configured = [] {
        BrassPack::Setup s;
        s.file = "LGN Brass.lgnpk"; s.numInsts = brass::numInsts;
        s.instOf = [](const std::string& n) { return brass::instIndex(n); };
        s.artOf = [](const std::string& n) { return brass::artIndex(n); };
        pack.configure(std::move(s));
        return true;
    }();
    (void)configured;
    return pack;
}
} // namespace

class LgnBrass : public lgnmpc::Base {
public:
    static ::mpc::PluginInfo info() {
        ::mpc::PluginInfo i;
        i.name = "LGN Brass"; i.vendor = "LGN"; i.uniqueId = MPC_FOURCC('L', 'g', 'B', 'r');
        i.version = 1000; i.isInstrument = true; i.numInputs = 0; i.numOutputs = 2;
        i.tailSamples = 44100 * 3;
        return i;
    }
    LgnBrass() : Base(info(), kParamDefs, kNumParamDefs) { brassPack().retain(); brassPack().want(neededMask()); }
    ~LgnBrass() override { engine.setLibrary(nullptr); lib.reset(); brassPack().release(); }

    void prepare(double sr, int) override {
        sampleRate = sr; engine.prepare(sr);
        for (auto& f : tone) f.reset();
        exprS.setTime(sr, 0.02); exprS.reset(1);
        settings.members.reserve(8);
        rebuild();
    }
    void reset() override { Base::reset(); engine.reset(); }

    int articulation() const {
        const int panel = (int)std::lround(p("art"));
        return ksArt >= 0 && panel == ksPanel ? ksArt : panel;
    }
    int playerIndex() const { return juce::jlimit(0, (int)players().size() - 1, (int)std::lround(p("player"))); }
    uint64_t neededMask() const { uint64_t m = 0; for (auto& x : players()[(size_t)playerIndex()].members) m |= 1ull << x.inst; return m; }
    double sectionGain() const { return 1.0 / std::sqrt((double)players()[(size_t)playerIndex()].members.size()); }

    void rebuild() {
        BrassSettings& s = settings;
        s.art = articulation();
        const int oct = (int)std::lround(p("octave")) - 2;
        s.members = players()[(size_t)playerIndex()].members;
        for (auto& m : s.members) m.octave += oct;
        s.attackMs = p("attack"); s.releaseMs = p("release");
        s.legato = p("legato") > 0.5f; s.glideMs = p("glide");
        s.scoop = p("scoop") / 100.0; s.fall = p("fall") / 100.0; s.vibrato = p("vibrato") / 100.0;
        s.humanize = p("humanize") / 100.0; s.velSens = p("velocity") / 100.0; s.tuneCents = p("tune");
        engine.set(s);
        need = neededMask();
        brassPack().want(need);
    }

    void process(::mpc::ProcessContext& ctx) override {
        const int n = ctx.numFrames;
        float* L = ctx.outputs[0]; float* R = ctx.outputs[1];
        if (changed()) rebuild();
        if (lib == nullptr || haveMask != need) {
            auto& pack = brassPack();
            const bool r = pack.ready(need);
            if (auto l = pack.tryLibrary()) {
                if (l.get() != lastSnap) { lib = l; lastSnap = l.get(); engine.setLibrary(lib); }
                haveMask = r ? need : 0;
            }
        }
        const bool ks = p("keyswitch") > 0.5f, wheel = p("modwheel") > 0.5f;
        int pos = 0;
        auto render = [&](int upto) { if (upto > pos) { engine.process(L + pos, R + pos, upto - pos); pos = upto; } };
        for (int k = 0; k < ctx.numMidiEvents; k++) {
            const auto& e = ctx.midi[k];
            render(juce::jlimit(0, n, e.sampleOffset));
            if (e.isNoteOn()) {
                const int note = e.note();
                if (ks && note >= kKeyswitchLow && note < kKeyswitchLow + brass::numArts) {
                    ksArt = note - kKeyswitchLow; ksPanel = (int)std::lround(p("art"));
                    settings.art = articulation(); engine.set(settings);
                    continue;
                }
                engine.noteOn(note, e.velocity() / 127.0f);
            } else if (e.isNoteOff()) {
                const int note = e.note();
                if (ks && note >= kKeyswitchLow && note < kKeyswitchLow + brass::numArts) continue;
                engine.noteOff(note);
            } else if (e.isPitchBend()) engine.setBend(e.pitchBend() / 8192.0 * 2.0);
            else if (e.isController()) {
                const int cc = e.controller(); const double v = e.controllerValue() / 127.0;
                if (cc == 1 && wheel) wheelValue = v;
                else if (cc == 11) cc11 = v;
                else if (cc == 64) engine.setPedal(v >= 0.5);
                else if (cc == 120 || cc == 123) engine.allOff();
            }
        }
        const double ex = (wheel ? wheelValue : 1.0) * cc11;
        engine.setExpression(exprS.next(ex));
        render(n);
        const double t = p("tone") / 100.0;
        const double shelf = (t - 0.5) * 18.0 - (1.0 - ex) * 6.0;
        if (std::abs(shelf - lastShelf) > 0.01) { for (auto& f : tone) f.set(Svf::highShelf, sampleRate, 2200, 0.6, shelf); lastShelf = shelf; }
        const double w = p("width") / 100.0, vol = dbToGain(p("volume")) * sectionGain();
        for (int i = 0; i < n; i++) {
            double l = tone[0].process(L[i]), r = tone[1].process(R[i]);
            const double mid = 0.5 * (l + r), side = 0.5 * (l - r) * w;
            l = (mid + side) * vol; r = (mid - side) * vol;
            auto soft = [](double x) { const double a = std::abs(x); return a < 0.7 ? x : std::copysign(0.7 + 0.29 * std::tanh((a - 0.7) / 0.29), x); };
            L[i] = (float)soft(l); R[i] = (float)soft(r);
        }
        cleanOutput(ctx);
    }

private:
    BrassEngine engine;
    BrassSettings settings;
    std::shared_ptr<const BrassLibrary> lib;
    const void* lastSnap = nullptr; uint64_t haveMask = 0, need = 0;
    int ksArt = -1, ksPanel = -1;
    double sampleRate = 44100, wheelValue = 1, cc11 = 1, lastShelf = 1e9;
    std::array<Svf, 2> tone{};
    Smooth exprS;
};

MPC_PLUGIN_ENTRY(LgnBrass)
