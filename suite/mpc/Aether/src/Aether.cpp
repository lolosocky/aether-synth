// LGN Aether for the MPC: the layered synthesis engine and its whole factory library on standalone MPC hardware.
//
// Engine: src/AetherEngine.h (four layers: analog, wavetable, pluck, modal, formant, noise, granular, sample), the
// post chain src/AetherPost.h, Song Sections src/AetherSections.h and Crate Mode src/AetherCrate.h, all shared with
// the desktop plugin; the convolution reverb is MpcConvolver.h (the desktop's SplitConvolver without JUCE).
//
// The library: Content/LGN Aether Presets.bin (mpc/aether_data.py) holds every patch; Category + Preset pick one.
// Loading a patch (building its wavetables and sources) happens on a worker thread; the audio thread swaps it in.
// Turning Category or Preset on the screen loads the patch with its own macros, orb, reverb and delay, as the
// desktop does; an MPC preset or a saved project brings its own values with it.
//
// What the performance controls do is the desktop's: Macro 1-4, Orb X / Y, Cutoff, Resonance, Attack, Release
// (offsets), Reverb, Delay, Layer A-D levels, Song Sections (section, follow the song, morph), Volume.
#include "../../common/lgn_mpc.h"
#include "../../../../src/AetherPatch.h"
#include "../../../../src/AetherPost.h"
#include "../../../../src/AetherSections.h"
#include "../../../../src/AetherCrate.h"
#include "MpcConvolver.h"
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <thread>

namespace {
#include "Params.inc"
using aether::json;

// The library index, read once and shared; patches are read from the file one at a time.
class AetherLibrary {
public:
    static AetherLibrary& get() { static AetherLibrary l; return l; }
    struct Entry { int cat = 0, index = 0; std::string name; uint32_t off = 0, len = 0; };
    bool ok() { load(); return !entries.empty(); }
    const Entry* find(int cat, int index) {
        load();
        if (cat < 0 || cat >= (int)byCat.size() || byCat[(size_t)cat].empty()) return nullptr;
        const auto& v = byCat[(size_t)cat];
        return &entries[(size_t)v[(size_t)std::max(1, std::min((int)v.size(), index)) - 1]];
    }
    int count(int cat) { load(); return cat >= 0 && cat < (int)byCat.size() ? (int)byCat[(size_t)cat].size() : 0; }
    std::string catName(int cat) { load(); return cat >= 0 && cat < (int)cats.size() ? cats[(size_t)cat] : std::string(); }
    json patch(const Entry& e) {
        std::lock_guard<std::mutex> g(m);
        FILE* f = std::fopen(path.c_str(), "rb");
        if (!f) return json::object();
        std::string s(e.len, '\0');
        const bool good = std::fseek(f, (long)e.off, SEEK_SET) == 0 && std::fread(&s[0], 1, e.len, f) == e.len;
        std::fclose(f);
        return good ? json::parse(s, nullptr, false) : json::object();
    }
private:
    void load() {
        std::lock_guard<std::mutex> g(m);
        if (loaded) return;
        loaded = true;
        path = ::mpc::contentPath("LGN Aether Presets.bin");
        FILE* f = std::fopen(path.c_str(), "rb");
        if (!f) { ::mpc::log("LGN Aether: library not found at %s", path.c_str()); return; }
        auto u16 = [f](uint16_t& v) { return std::fread(&v, 2, 1, f) == 1; };
        auto u32 = [f](uint32_t& v) { return std::fread(&v, 4, 1, f) == 1; };
        char magic[8]; uint32_t ver = 0, nc = 0, np = 0;
        if (std::fread(magic, 1, 8, f) == 8 && std::memcmp(magic, "LGNAETHR", 8) == 0 && u32(ver) && u32(nc) && u32(np)) {
            bool good = true;
            for (uint32_t i = 0; i < nc && good; i++) { uint16_t n = 0; good = u16(n); std::string s(n, '\0'); if (good && n) good = std::fread(&s[0], 1, n, f) == n; cats.push_back(s); }
            byCat.resize(cats.size());
            for (uint32_t i = 0; i < np && good; i++) {
                uint16_t c = 0, idx = 0, n = 0; Entry e;
                good = u16(c) && u16(idx) && u16(n);
                e.name.assign(n, '\0'); if (good && n) good = std::fread(&e.name[0], 1, n, f) == n;
                good = good && u32(e.off) && u32(e.len);
                if (!good || c >= cats.size()) break;
                e.cat = c; e.index = idx;
                byCat[c].push_back((int)entries.size());
                entries.push_back(std::move(e));
            }
        }
        std::fclose(f);
    }
    std::mutex m; bool loaded = false; std::string path;
    std::vector<std::string> cats; std::vector<Entry> entries; std::vector<std::vector<int>> byCat;
};

constexpr const char* kArrangement = "I8 V16 H8 V16 H8 V16 H8 O8";
} // namespace

class LgnAether : public lgnmpc::Base {
public:
    static ::mpc::PluginInfo info() {
        ::mpc::PluginInfo i;
        i.name = "LGN Aether"; i.vendor = "LGN"; i.uniqueId = MPC_FOURCC('A', 'e', 't', 'h');
        i.version = 1000; i.isInstrument = true; i.numInputs = 0; i.numOutputs = 2;
        i.tailSamples = 44100 * 8;
        return i;
    }
    LgnAether() : Base(info(), kParamDefs, kNumParamDefs) {
        iCat = indexOf("cat"); iPreset = indexOf("preset");
        const auto arr = aether::Arrangement::parse(kArrangement);
        arrN = std::min(64, (int)arr.parts.size());
        for (int i = 0; i < arrN; i++) { arrSec[i] = arr.parts[(size_t)i].first; arrBars[i] = arr.parts[(size_t)i].second; arrTotal += arrBars[i]; }
        aether::Assets::get().fill(base);
        worker = std::thread([this] { run(); });
        requestLoad(false);
        if (std::getenv("LGN_SAMPLER_SYNC")) { std::unique_lock<std::mutex> l(m); cv.wait_for(l, std::chrono::seconds(20), [this] { return !wantLoad && haveFirst; }); }
    }
    ~LgnAether() override {
        { std::lock_guard<std::mutex> l(m); quit = true; cv.notify_all(); }
        if (worker.joinable()) worker.join();
        if (crateWorker.joinable()) crateWorker.join();
    }

    // Category / Preset: the preset's name and the category's name on the screen
    bool customText(int index, float v, std::string& out) override {
        if (index == iPreset) {
            const auto* e = AetherLibrary::get().find((int)std::lround(p("cat")), (int)std::lround(v));
            if (!e) return false;
            out = std::to_string(e->index) + " " + e->name;
            return true;
        }
        if (param(index).id == "section") {
            const int i = (int)std::lround(v);
            if (std::fabs(v - (float)i) < 0.02f) { out = aether::sectionName(i); return true; }
            char b[16]; std::snprintf(b, sizeof b, "%.2f", v); out = b; return true;
        }
        return false;
    }
    void parameterChanged(int index, float v) override {
        Base::parameterChanged(index, v);
        if (index == iCat || index == iPreset) requestLoad(!restoring.load());
    }
    // projects and MPC presets carry their own control values: loading them must not reset the controls
    void saveExtraState(std::vector<uint8_t>& out) override { const char t[] = "AETH1"; out.assign(t, t + 5); }
    void loadExtraState(const uint8_t*, size_t) override { restoring = true; requestLoad(false); }

    void prepare(double sampleRate, int maxBlock) override {
        sr = sampleRate; maxB = std::max(64, maxBlock);
        engine.setSampleRate(sampleRate); engine.panic();
        post.prepare(sampleRate);
        setLatency(post.latency() + 128);   // the limiter's look-ahead; the reverb's head block runs 128 samples late too
        bufL.assign((size_t)maxB, 0.0f); bufR.assign((size_t)maxB, 0.0f); sendL.assign((size_t)maxB, 0.0f); sendR.assign((size_t)maxB, 0.0f);
        conv.prepare(sampleRate, maxB); revWasOn = false;
        cratePlayer.stopAll();
        { std::lock_guard<std::mutex> g(irLock); irKey.clear(); }
        updateIR(base.p);
    }
    void reset() override { Base::reset(); engine.panic(); cratePlayer.stopAll(); }

    void process(::mpc::ProcessContext& ctx) override {
        const int n = ctx.numFrames;
        if (n > maxB) return;
        if (syncMode) {   // tests: finish a pending load before playing (never on the MPC)
            std::unique_lock<std::mutex> l(m);
            cv.wait_for(l, std::chrono::seconds(20), [this] { return !wantLoad && !loading; });
        }
        {   // a new patch from the worker
            std::unique_lock<std::mutex> l(swap, std::try_to_lock);
            if (l.owns_lock() && hasPending) {
                base = pending; secBase = secPending; hasPending = false; engine.setBundle(base, true);
                if (crateAudio.on && !crateCfgPending.on) cratePlayer.stopAll();
                crateAudio = crateCfgPending;
            }
            if (l.owns_lock() && crateIncoming) {
                cratePlayer.stopAll();
                if (crateBuf) crateRetired.push_back(std::move(crateBuf));
                crateBuf = std::move(crateIncoming);
            }
        }
        // live patch = loaded patch + the performance controls (as the desktop plugin)
        aether::Patch live = base.p;
        static const char* mac[4] = { "mac1", "mac2", "mac3", "mac4" }; static const char* lvl[4] = { "lvla", "lvlb", "lvlc", "lvld" };
        for (int i = 0; i < 4; i++) { live.mac[i] = p(mac[i]) / 100.0; live.L[i].lvl *= p(lvl[i]) / 100.0; }
        live.orb.x = p("orbx") / 100.0; live.orb.y = p("orby") / 100.0;
        const double cut = p("cutoff") / 100.0 * 0.5, res = p("reso") / 100.0 * 0.5, atk = std::pow(2.0, p("attack") / 100.0 * 4.0), rel = std::pow(2.0, p("release") / 100.0 * 4.0);
        for (auto& L : live.L) { L.f1c = aether::clampd(L.f1c + cut, 0, 1); L.f1r = aether::clampd(L.f1r + res, 0, 1); L.aa *= atk; L.ar *= rel; }
        const double rev = p("reverb") / 100.0, dly = p("delay") / 100.0;
        live.fx.rev.on = rev > 0.0005; live.fx.rev.mix = rev; live.fx.dly.on = dly > 0.0005; live.fx.dly.mix = dly;

        const auto& t = ctx.transport;
        if (t.tempoValid) engine.bpm = aether::clampd(t.bpm, 20, 300);
        const bool playing = t.playing;
        double barPos = -1;
        if (t.ppqValid) { const double bpb = std::max(1.0, t.timeSigNumerator * 4.0 / std::max(1, t.timeSigDenominator)); barPos = t.ppqPos / bpb; }
        hostBpm.store(engine.bpm);

        double secGain = 0, pocket = 0;
        if (p("secon") > 0.5f) {
            double target = p("section");
            if (p("follow") > 0.5f && playing && barPos >= 0 && arrN > 0) {
                int s = arrSec[arrN - 1];
                if (barPos < arrTotal) { double acc = 0; for (int i = 0; i < arrN; i++) { acc += arrBars[i]; if (barPos < acc) { s = arrSec[i]; break; } } }
                else if (arrSec[arrN - 1] != 3 && arrN >= 2) {
                    const int x = arrN - 2, y = arrN - 1; const double cyc = arrBars[x] + arrBars[y];
                    s = std::fmod(barPos - arrTotal, cyc) < arrBars[x] ? arrSec[x] : arrSec[y];
                }
                target = s;
            }
            static const double morphBeats[5] = { 0, 1, 2, 4, 8 };
            const double mb = morphBeats[std::max(0, std::min(4, (int)std::lround(p("morph"))))], secs = mb * 60.0 / engine.bpm;
            const double step = secs <= 0.001 ? 10.0 : (n / sr) / secs * 3.0;
            if (secPos < target) secPos = std::min(target, secPos + step); else secPos = std::max(target, secPos - step);
            const auto st = secBase.at(secPos);
            aether::applySection(live, st);
            secGain = st.gain; pocket = st.pocket;
        } else secPos = p("section");
        engine.patch = live;

        float* L = bufL.data(); float* R = bufR.data();
        int done = 0;
        auto render = [&](int upTo) { if (upTo > done) { engine.process(L + done, R + done, upTo - done); done = upTo; } };
        for (int k = 0; k < ctx.numMidiEvents; k++) {
            const auto& e = ctx.midi[k];
            render(std::max(0, std::min(n, e.sampleOffset)));
            const bool noteEv = e.isNoteOn() || e.isNoteOff();
            const bool crateNote = crateAudio.on && crateBuf && noteEv && e.note() >= crateAudio.base && e.note() < crateAudio.base + crateBuf->chops;
            if (crateNote) {
                if (e.isNoteOn()) cratePlayer.trigger(*crateBuf, e.note() - crateAudio.base, e.note(), e.velocity() / 127.0, std::pow(2.0, crateAudio.pitch / 12.0), crateAudio.choke);
                else cratePlayer.noteOff(e.note());
            }
            else if (e.isNoteOn()) engine.noteIn(e.note(), std::max(0.02, std::min(1.0, e.velocity() / 127.0)));
            else if (e.isNoteOff()) engine.noteOut(e.note());
            else if (e.isPitchBend()) engine.pbT = e.pitchBend() / 8192.0;
            else if (e.status() == 0xD0) engine.atT = e.data[1] / 127.0;
            else if (e.status() == 0xA0) engine.atT = e.data[2] / 127.0;
            else if (e.isController()) {
                const int cc = e.controller(); const double v = e.controllerValue() / 127.0;
                if (cc == 1) engine.mwT = v; else if (cc == 64) engine.setSus(v >= 0.5); else if (cc == 120 || cc == 123) engine.panic();
            }
        }
        render(n);
        if (crateBuf && crateAudio.on) cratePlayer.render(*crateBuf, L, R, n, sr, crateAudio.oneShot);

        float* sl = sendL.data(); float* sr2 = sendR.data();
        post.stage1(live, engine.fxm, engine.bpm, L, R, sl, sr2, n, pocket);
        if (live.fx.rev.on) {
            if (!revWasOn) { conv.reset(); revWasOn = true; }
            conv.process(sl, sr2, n);
        } else { std::fill(sl, sl + n, 0.0f); std::fill(sr2, sr2 + n, 0.0f); revWasOn = false; }
        post.stage2(live, engine.fxm, p("volume") / 100.0 * std::pow(10.0, secGain / 20), L, R, sl, sr2, n);
        std::copy(L, L + n, ctx.outputs[0]); std::copy(R, R + n, ctx.outputs[1]);
        cleanOutput(ctx);
    }

private:
    struct CrateCfg { bool on = false, choke = true, oneShot = true; int base = 48, chops = 16; double pitch = 0; };
    static CrateCfg crateCfg(const json& patch) {
        CrateCfg c; const json& o = aether::jobj(patch, "crate");
        c.on = aether::jflag(o, "on", 0); c.choke = aether::jflag(o, "choke", 1); c.oneShot = aether::jflag(o, "oneshot", 1);
        c.base = std::max(0, std::min(112, aether::jint(o, "base", 48))); c.chops = aether::jint(o, "chops", 16) == 8 ? 8 : 16; c.pitch = aether::jnum(o, "pitch", 0);
        return c;
    }

    void requestLoad(bool resetControls) {
        std::lock_guard<std::mutex> l(m);
        wantLoad = true; wantReset = resetControls; due = std::chrono::steady_clock::now() + std::chrono::milliseconds(60);
        cv.notify_all();
    }

    // worker: loads the chosen patch, builds what it needs, then (for a patch picked on the screen) sets the controls
    void run() {
        for (;;) {
            bool reset = false;
            {
                std::unique_lock<std::mutex> l(m);
                cv.wait(l, [this] { return quit || wantLoad; });
                if (quit) return;
                cv.wait_until(l, due, [this] { return quit.load(); });   // debounce knob turns
                if (quit) return;
                if (std::chrono::steady_clock::now() < due) continue;
                wantLoad = false; reset = wantReset && !restoring.load(); restoring = false; loading = true;
            }
            auto& lib = AetherLibrary::get();
            const auto* e = lib.find((int)std::lround(p("cat")), (int)std::lround(p("preset")));
            json patch = e ? lib.patch(*e) : json::object();
            if (!patch.is_object()) patch = json::object();
            if (!patch.contains("sec")) patch["sec"] = aether::defaultSections(aether::jstr(patch, "cat", ""), aether::jstr(patch, "name", ""));
            aether::Assets::Bundle b; b.p = aether::patchFromJson(patch);
            aether::Assets::get().fill(b);
            aether::Sections secs; secs.load(patch["sec"]);
            const CrateCfg cc = crateCfg(patch);
            updateIR(b.p);
            {
                std::lock_guard<std::mutex> l(swap);
                pending = b; secPending = secs; crateCfgPending = cc; hasPending = true;
                crateRetired.clear();
            }
            if (reset) {   // the desktop's load: macros, orb, levels, shape, reverb and delay from the patch
                auto put = [this](const char* id, double v) { const int i = indexOf(id); if (i >= 0 && std::fabs(get(i) - (float)v) > 1e-4f) { set(i, (float)v); notifyHostParameterChanged(i); } };
                static const char* mac[4] = { "mac1", "mac2", "mac3", "mac4" }; static const char* lvl[4] = { "lvla", "lvlb", "lvlc", "lvld" };
                for (int i = 0; i < 4; i++) { put(mac[i], 100.0 * aether::clampd(b.p.mac[i], 0, 1)); put(lvl[i], 100.0); }
                put("orbx", 100.0 * b.p.orb.x); put("orby", 100.0 * b.p.orb.y);
                put("cutoff", 0); put("reso", 0); put("attack", 0); put("release", 0);
                put("reverb", b.p.fx.rev.on ? 100.0 * b.p.fx.rev.mix : 0.0); put("delay", b.p.fx.dly.on ? 100.0 * b.p.fx.dly.mix : 0.0);
            }
            if (cc.on) pressCrate(b, patch);
            { std::lock_guard<std::mutex> l(m); haveFirst = true; loading = false; cv.notify_all(); }
        }
    }

    // Crate Mode: the patch played through a chord progression, chopped onto the keys from its base note
    void pressCrate(const aether::Assets::Bundle& b, const json& patch) {
        if (crateWorker.joinable()) crateWorker.join();
        const json& o = aether::jobj(patch, "crate");
        aether::CrateSettings cs; cs.prog = aether::jint(o, "prog", 0); cs.key = aether::jint(o, "key", 0); cs.rhythm = aether::jint(o, "rhythm", 0);
        cs.chops = aether::jint(o, "chops", 16) == 8 ? 8 : 16; cs.age = aether::jnum(o, "age", 0.5); cs.bpm = hostBpm.load(); cs.seed = 1;
        const int job = ++crateJob;
        crateWorker = std::thread([this, b, cs, job] {
            auto buf = aether::renderCrate(b.p, b.wt, b.src, cs, 48000);
            if (job != crateJob.load()) return;
            std::lock_guard<std::mutex> l(swap);
            crateIncoming = buf;
        });
    }

    void updateIR(const aether::Patch& pt) {
        std::lock_guard<std::mutex> g(irLock);
        const auto& r = pt.fx.rev;
        char key[96]; std::snprintf(key, sizeof key, "%d|%.2f|%.2f|%.2f|%.0f", r.type, r.size, r.decay, r.damp, sr);
        if (irKey == key) return;
        irKey = key;
        std::vector<float> L, R; aether::makeIR(r.type, r.decay, r.size, r.damp, sr, L, R);
        conv.setImpulse(L, R);
        conv.collectGarbage();
    }

    aether::Engine engine;
    aether::PostFX post;
    lgnmpc::MpcConvolver conv; bool revWasOn = false;
    aether::Assets::Bundle base, pending; bool hasPending = false;
    aether::Sections secBase, secPending; double secPos = 2;
    CrateCfg crateAudio, crateCfgPending;
    std::shared_ptr<const aether::CrateBuffer> crateBuf, crateIncoming; std::vector<std::shared_ptr<const aether::CrateBuffer>> crateRetired;
    aether::CratePlayer cratePlayer; std::thread crateWorker; std::atomic<int> crateJob{ 0 };
    std::mutex swap;
    int arrN = 0, arrTotal = 0, arrSec[64] = {}, arrBars[64] = {};
    std::vector<float> bufL, bufR, sendL, sendR;
    double sr = 44100; int maxB = 512;
    std::string irKey; std::mutex irLock;
    std::atomic<double> hostBpm{ 90 };
    int iCat = -1, iPreset = -1;
    std::thread worker; std::mutex m; std::condition_variable cv;
    bool wantLoad = false, wantReset = false, haveFirst = false, loading = false;
    const bool syncMode = std::getenv("LGN_SAMPLER_SYNC") != nullptr; std::chrono::steady_clock::time_point due{};
    std::atomic<bool> quit{ false }, restoring{ false };
};

MPC_PLUGIN_ENTRY(LgnAether)
