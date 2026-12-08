// LGN Chop processor: 64 pads (4 banks of 16) playing chops of one sample, with Demucs stem separation,
// reverse, warp / time stretch and pitch. Pad settings are host parameters (automatable); the sample, its
// chops and stems live in the plugin state and a per-sample cache folder.
#pragma once
#include "../common/Suite.h"
#include "../dsp/Chop.h"
#include "Stems.h"
#include <deque>
#include <mutex>
#include <thread>

namespace lgn::chopui {
using namespace lgn::chop;

inline juce::String pid(int pad, const char* key) { return "p" + juce::String(pad + 1) + key; }
inline juce::String padName(int pad) { return juce::String(bankName(pad / kPadsPerBank)) + juce::String(pad % kPadsPerBank + 1).paddedLeft('0', 2); }

// per-pad parameter keys, in the order the raw pointers are cached
enum Key { kStart, kEnd, kTune, kFine, kTime, kStretch, kAlgo, kReverse, kMode, kAttack, kDecay, kSustain, kRelease, kLevel, kPan, kVel, kMute,
           kPoly, kDrums, kBass, kOther, kVocals, kNote, kKeyCount };
// Akai MPK mini: 8 pads x banks A/B (notes 36-51 by default) play one Chop bank; knobs K1-K8 (CC 70-77)
// edit the pad you last hit.
constexpr int kMpkPads = 16, kMpkKnobs = 8, kLevelsBank = 4;
inline const int* mpkKnobKeys() { static const int k[kMpkKnobs] = { kStart, kEnd, kTune, kLevel, kAttack, kDecay, kRelease, kPan }; return k; }
inline const char* mpkKnobName(int i) { static const char* n[kMpkKnobs] = { "Start", "End", "Tune", "Level", "Attack", "Decay", "Release", "Pan" }; return n[i]; }
inline const char* keyId(int k) {
    static const char* ids[kKeyCount] = { "start", "end", "tune", "fine", "time", "stretch", "algo", "reverse", "mode", "attack", "decay", "sustain", "release",
                                          "level", "pan", "vel", "mute", "poly", "drums", "bass", "other", "vocals", "note" };
    return ids[k];
}

// Chop folder for caches: the sample (FLAC) and its stems, keyed by a hash of the audio.
inline juce::File dataDir() {
#if JUCE_MAC
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Application Support/LGN/Chop");
#else
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("LGN/Chop");
#endif
}
// where the stem models may be installed
inline juce::Array<juce::File> modelDirs() {
    juce::Array<juce::File> d;
    const auto self = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    d.add(self.getParentDirectory().getParentDirectory().getChildFile("Resources"));   // inside the plugin bundle
    // the copy shipped inside the installed VST3 (the AU finds it there too)
#if JUCE_MAC
    d.add(juce::File("/Library/Audio/Plug-Ins/VST3/LGN Chop.vst3/Contents/Resources"));
    d.add(juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Library/Audio/Plug-Ins/VST3/LGN Chop.vst3/Contents/Resources"));
#elif JUCE_WINDOWS
    d.add(juce::File::getSpecialLocation(juce::File::globalApplicationsDirectory).getChildFile("Common Files/VST3/LGN Chop.vst3/Contents/Resources"));
#endif
#if JUCE_MAC
    d.add(juce::File("/Library/Application Support/LGN/Models"));
    d.add(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Application Support/LGN/Models"));
#else
    d.add(juce::File::getSpecialLocation(juce::File::commonApplicationDataDirectory).getChildFile("LGN/Models"));
    d.add(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("LGN/Models"));
#endif
    return d;
}
inline juce::File findModel(const juce::String& name) {
    for (auto& dir : modelDirs()) if (auto f = dir.getChildFile(name); f.existsAsFile()) return f;
    return {};
}
inline const char* kStdModel = "ggml-model-htdemucs-4s-f16.bin";
inline juce::StringArray bestModels() {
    return { "ggml-model-htdemucs_ft_drums-4s-f16.bin", "ggml-model-htdemucs_ft_bass-4s-f16.bin", "ggml-model-htdemucs_ft_other-4s-f16.bin", "ggml-model-htdemucs_ft_vocals-4s-f16.bin" };
}

// min/max overview of the mix and each stem, for drawing
struct Peaks {
    static constexpr int kBucket = 128;
    std::vector<float> mn[1 + kStems], mx[1 + kStems];
    float peak[1 + kStems] = {};   // per lane, for normalised drawing
    int lanes = 1;
    static std::shared_ptr<const Peaks> of(const SampleSet& s) {
        auto p = std::make_shared<Peaks>();
        p->lanes = s.hasStems ? 1 + kStems : 1;
        const int nb = (s.len + kBucket - 1) / kBucket;
        for (int l = 0; l < p->lanes; l++) {
            p->mn[l].assign((size_t)nb, 0.0f); p->mx[l].assign((size_t)nb, 0.0f);
            const float* a = l == 0 ? s.ch[0].data() : s.stem[l - 1][0].data();
            const float* b = l == 0 ? s.ch[1].data() : s.stem[l - 1][1].data();
            for (int k = 0; k < nb; k++) {
                float lo = 0, hi = 0;
                for (int i = k * kBucket; i < std::min(s.len, (k + 1) * kBucket); i++) { const float v = 0.5f * (a[i] + b[i]); lo = std::min(lo, v); hi = std::max(hi, v); }
                p->mn[l][(size_t)k] = lo; p->mx[l][(size_t)k] = hi;
                p->peak[l] = std::max(p->peak[l], std::max(-lo, hi));
            }
            p->peak[l] = std::max(p->peak[l], 1e-4f);
        }
        return p;
    }
};

struct SampleInfo { juce::String path, name, key; double bpm = 0; };

class ChopProcessor : public Processor, private juce::AsyncUpdater {
public:
    ChopProcessor() : Processor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true), "LGNChop", layout(newSecs())),
                      secs(pendingSecs()), render(*this) {
        setPresets(factoryPresets(), presetKeep());
        for (int p = 0; p < kPads; p++) for (int k = 0; k < kKeyCount; k++) raw[(size_t)p][(size_t)k] = apvts.getRawParameterValue(pid(p, keyId(k)));
        rawVolume = apvts.getRawParameterValue("volume"); rawKeys = apvts.getRawParameterValue("keys"); rawKeysPad = apvts.getRawParameterValue("keyspad");
        rawMpk = apvts.getRawParameterValue("mpk"); rawPadBank = apvts.getRawParameterValue("padbank");
        for (int i = 0; i < kMpkPads; i++) mpkNote[(size_t)i] = 36 + i;
        for (int i = 0; i < kMpkKnobs; i++) mpkCC[(size_t)i] = 70 + i;
        mpkTimer.fn = [this] { mpkTick(); }; mpkTimer.startTimerHz(30);
        formats.registerBasicFormats();
        render.startThread(juce::Thread::Priority::low);
        // headless tests: LGN_CHOP_TEST_SAMPLE=<audio file> loads it now and chops it onto all 64 pads
        if (auto* t = std::getenv("LGN_CHOP_TEST_SAMPLE")) {
            if (auto set = decode(juce::File(juce::String(t)))) {
                SampleInfo in; in.name = juce::File(t).getFileName(); in.path = t; in.key = hashKey(*set); in.bpm = detectBpm(set->ch[0].data(), set->len, set->sr);
                install(std::move(set), in, true);
                chopEqual(kPads); assignChops(0);
                if (std::getenv("LGN_CHOP_TEST_STEMS")) { for (int k = 0; k < kStems; k++) setParam(0, kDrums + k, k == 3 ? 100.0f : 0.0f); separateStems(); }
            }
        }
    }
    ~ChopProcessor() override {
        mpkTimer.stopTimer();
        alive->store(nullptr);
        cancelStems();
        if (stemThread.joinable()) stemThread.join();
        pool.removeAllJobs(true, 8000);
        render.stopThread(4000);
        engine.allOff();
        for (auto& b : engine.buffers) delete b.exchange(nullptr);
        delete engine.previewBuffer.exchange(nullptr);
        std::lock_guard<std::mutex> g(retireLock);
        for (auto& r : retired) delete r.buf;
    }

    // ------------------------------------------------------------ parameters
    // the sample length the Start / End parameters show their times against (shared with their text functions)
    static std::shared_ptr<std::atomic<double>>& pendingSecs() { static thread_local std::shared_ptr<std::atomic<double>> s; return s; }
    static std::shared_ptr<std::atomic<double>> newSecs() { pendingSecs() = std::make_shared<std::atomic<double>>(0.0); return pendingSecs(); }
    static param::Layout layout(std::shared_ptr<std::atomic<double>> secs) {
        using namespace param;
        Layout l;
        static std::deque<std::string> keep;
        auto K = [&](int pad, const char* key) { keep.push_back(pid(pad, key).toStdString()); return keep.back().c_str(); };
        auto N = [&](int pad, const char* name) { keep.push_back((padName(pad) + " " + name).toStdString()); return keep.back().c_str(); };
        auto timeText = [secs](float v, int) { const double t = v * secs->load(); return secs->load() > 0 ? juce::String(t, t < 10 ? 3 : 2) + " s" : juce::String(juce::roundToInt(v * 100)) + "%"; };
        for (int i = 0; i < kPads; i++) {
            l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ K(i, "start"), 1 }, N(i, "Start"), juce::NormalisableRange<float>(0, 1), 0.0f,
                                                              juce::AudioParameterFloatAttributes().withStringFromValueFunction(timeText)));
            l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ K(i, "end"), 1 }, N(i, "End"), juce::NormalisableRange<float>(0, 1), 1.0f,
                                                              juce::AudioParameterFloatAttributes().withStringFromValueFunction(timeText)));
            add(l, K(i, "tune"), N(i, "Tune"), { -36, 36, 1 }, 0, "st", 0);
            add(l, K(i, "fine"), N(i, "Fine"), { -100, 100, 1 }, 0, "ct", 0);
            addChoice(l, K(i, "time"), N(i, "Time"), { "Repitch", "Warp", "Stretch" }, 0);
            add(l, K(i, "stretch"), N(i, "Stretch"), skewRange(25, 400, 100), 100, "%", 0);
            addChoice(l, K(i, "algo"), N(i, "Stretch Algorithm"), { "Tonal", "Beats" }, 0);
            addBool(l, K(i, "reverse"), N(i, "Reverse"), false);
            addChoice(l, K(i, "mode"), N(i, "Play Mode"), { "One Shot", "Note On", "Loop" }, 0);
            addMs(l, K(i, "attack"), N(i, "Attack"), 0, 2000, 0, 60);
            addMs(l, K(i, "decay"), N(i, "Decay"), 10, 10000, 600, 600);
            addPct(l, K(i, "sustain"), N(i, "Sustain"), 100);
            addMs(l, K(i, "release"), N(i, "Release"), 5, 5000, 40, 250);
            addDb(l, K(i, "level"), N(i, "Level"), -48, 12, 0);
            add(l, K(i, "pan"), N(i, "Pan"), { -100, 100, 1 }, 0, "", 0);
            addPct(l, K(i, "vel"), N(i, "Velocity"), 80);
            addChoice(l, K(i, "mute"), N(i, "Mute Group"), { "Off", "1", "2", "3", "4", "5", "6", "7", "8" }, 0);
            addChoice(l, K(i, "poly"), N(i, "Polyphony"), { "Poly", "Mono" }, 0);
            for (int s = 0; s < kStems; s++) { static const char* ids[kStems] = { "drums", "bass", "other", "vocals" }; addPct(l, K(i, ids[s]), N(i, stemName(s)), 100); }
            add(l, K(i, "note"), N(i, "Note"), { 0, 127, 1 }, (float)juce::jmin(127, 36 + i), "", 0);
        }
        addDb(l, "volume", "Volume", -48, 12, 0);
        addChoice(l, "keys", "Keys Mode", { "Pads", "Keys" }, 0);
        add(l, "keyspad", "Keys Pad", { 1, (float)kPads, 1 }, 1, "", 0);
        addBool(l, "mpk", "MPK mini", true);
        addChoice(l, "padbank", "MPK Pad Bank", { "A", "B", "C", "D", "16 Levels" }, 0);
        return l;
    }
    float pv(int pad, int key) const { return raw[(size_t)pad][(size_t)key]->load(std::memory_order_relaxed); }
    void setParam(int pad, int key, float value) { if (auto* q = apvts.getParameter(pid(pad, keyId(key)))) { q->beginChangeGesture(); q->setValueNotifyingHost(q->convertTo0to1(value)); q->endChangeGesture(); } }

    // ------------------------------------------------------------ audio
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        const auto out = b.getMainOutputChannelSet();
        return b.inputBuses.isEmpty() && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
    }
    bool acceptsMidi() const override { return true; }
    void prepareToPlay(double sr, int) override { engine.prepare(sr); }
    void releaseResources() override { engine.allOff(); }
    void reset() override { engine.allOff(); }
    double getTailLengthSeconds() const override { return 2.0; }

    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override {
        audioGen.fetch_add(1, std::memory_order_acq_rel);   // odd while inside a block
        juce::ScopedNoDenormals nd;
        const int n = buf.getNumSamples();
        buf.clear();
        if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto bpm = pos->getBpm()) if (*bpm > 20 && *bpm < 999) hostBpm.store(*bpm, std::memory_order_relaxed);
        syncPads();
        // pads clicked in the editor
        const uint64_t down = padDown.exchange(0), up = padUp.exchange(0);
        for (int p = 0; p < kPads; p++) { if (down & (1ull << p)) engine.trigger(p, 0.85f); if (up & (1ull << p)) engine.releasePad(p); }
        if (previewStart.exchange(false)) engine.preview(0.85f);
        if (previewStop.exchange(false)) engine.stopPreview();
        float* L = buf.getWritePointer(0);
        float* R = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : (scratch.resize((size_t)n), std::fill(scratch.begin(), scratch.end(), 0.0f), scratch.data());
        int at = 0;
        for (const auto m : midi) {
            const int pos = juce::jlimit(0, n, m.samplePosition);
            if (pos > at) { engine.process(L + at, R + at, pos - at); at = pos; }
            handleMidi(m.getMessage());
        }
        if (at < n) engine.process(L + at, R + at, n - at);
        if (buf.getNumChannels() == 1) for (int i = 0; i < n; i++) L[i] = 0.5f * (L[i] + R[i]);
        meterOutput(buf, n);
        audioGen.fetch_add(1, std::memory_order_acq_rel);
    }
    juce::AudioProcessorEditor* createEditor() override;

    // ------------------------------------------------------------ MPK mini
    std::array<std::atomic<int>, kMpkPads> mpkNote{};     // the note each MPK pad sends (bank A 1-8, bank B 1-8)
    std::array<std::atomic<int>, kMpkKnobs> mpkCC{};      // the CC each knob sends
    std::atomic<int> learnPad{ -1 };                       // learning pads: the MPK pad to hit next
    std::atomic<int> learnKnob{ -1 };                      // learning a knob: which one
    std::atomic<double> mpkSeen{ 0 };                      // last time MIDI came in (ms), for the activity light
    std::atomic<int> lastKnob{ -1 };                       // last knob turned, for the editor
    int mpkIndex(int note) const { for (int i = 0; i < kMpkPads; i++) if (mpkNote[(size_t)i].load(std::memory_order_relaxed) == note) return i; return -1; }
    int padBank() const { return juce::jlimit(0, kLevelsBank, juce::roundToInt(rawPadBank->load())); }
    void setPadBank(int b) { if (auto* q = apvts.getParameter("padbank")) { q->beginChangeGesture(); q->setValueNotifyingHost(q->convertTo0to1((float)juce::jlimit(0, kLevelsBank, b))); q->endChangeGesture(); } }
    void startPadLearn() { learnKnob = -1; lastNoteIn = -1; learnPad = 0; }
    void stopPadLearn() { learnPad = -1; }
    void startKnobLearn(int k) { learnPad = -1; lastCCIn = -1; learnKnob = k; }
    void resetMpk() { for (int i = 0; i < kMpkPads; i++) mpkNote[(size_t)i] = 36 + i; for (int i = 0; i < kMpkKnobs; i++) mpkCC[(size_t)i] = 70 + i; learnPad = -1; learnKnob = -1; }

    // ------------------------------------------------------------ sample
    std::shared_ptr<const SampleSet> sample() const { std::lock_guard<std::mutex> g(sampleLock); return current; }
    std::shared_ptr<const Peaks> peaks() const { std::lock_guard<std::mutex> g(sampleLock); return currentPeaks; }
    const SampleInfo& info() const { return sinfo; }
    std::atomic<int> version{ 0 };        // bumps when the sample, its stems or the chops change
    juce::String status;                  // last load / stem message for the editor
    bool loading = false;

    void loadFile(const juce::File& f) {
        loading = true; status = "Loading " + f.getFileName() + " ..."; version++;
        auto token = alive;
        pool.addJob([this, token, f] {
            auto set = decode(f);
            SampleInfo in; in.name = f.getFileName(); in.path = f.getFullPathName();
            if (set) { in.key = hashKey(*set); in.bpm = detectBpm(set->ch[0].data(), set->len, set->sr); writeSourceCache(*set, in); }
            std::shared_ptr<SampleSet> s(std::move(set));
            juce::MessageManager::callAsync([token, s, in] { if (auto* self = token->load()) self->loaded(s, in, true); });
        });
    }
    double bpm() const { return sinfo.bpm; }
    void setBpm(double b) { sinfo.bpm = juce::jlimit(0.0, 400.0, b); sinfoBpm = sinfo.bpm; version++; render.wake.signal(); }
    void redetectBpm() { if (auto s = sample()) setBpm(detectBpm(s->ch[0].data(), s->len, s->sr)); }

    // ------------------------------------------------------------ chops (message thread)
    std::vector<int> chops;                // marker positions, sorted, excluding 0 and the end
    int chopMode = 0, gridDiv = 2, equalCount = 16; double sensitivity = 0.5;
    int selected = 0;
    void setChops(std::vector<int> c) {
        const int len = current ? current->len : 0;
        std::sort(c.begin(), c.end()); c.erase(std::unique(c.begin(), c.end()), c.end());
        std::vector<int> out; for (int v : c) if (v > 0 && v < len && (out.empty() || v - out.back() > 64)) out.push_back(v);
        chops = std::move(out); version++;
    }
    // slices between markers: [0, c1), [c1, c2) ... [cn, len)
    std::vector<std::pair<int, int>> slices() const {
        std::vector<std::pair<int, int>> s; if (!current) return s;
        int a = 0; for (int c : chops) { s.push_back({ a, c }); a = c; } s.push_back({ a, current->len });
        return s;
    }
    void chopTransients() {
        auto s = sample(); if (!s) return;
        const auto mono = monoForChopping(*s);
        auto token = alive; const double sens = sensitivity;
        status = "Finding transients ..."; version++;
        pool.addJob([token, s, mono, sens] {
            auto t = transients(mono.data(), (int)mono.size(), s->sr, sens);
            juce::MessageManager::callAsync([token, t] { if (auto* self = token->load()) { self->setChops(t); self->status = juce::String((int)t.size() + 1) + " chops"; self->version++; } });
        });
    }
    void chopGrid() {
        auto s = sample(); if (!s || sinfo.bpm <= 0) { status = "Set the sample BPM to chop on the beat grid"; version++; return; }
        static const double beats[] = { 0.25, 0.5, 1, 2, 4, 8 };   // 1/16 .. 2 bars
        const double step = 60.0 / sinfo.bpm * beats[juce::jlimit(0, 5, gridDiv)] * s->sr;
        std::vector<int> c; for (double x = step; x < s->len - 1; x += step) c.push_back((int)std::lround(x));
        setChops(c); status = juce::String((int)chops.size() + 1) + " chops"; version++;
    }
    void chopEqual(int count) {
        auto s = sample(); if (!s) return;
        std::vector<int> c; for (int k = 1; k < count; k++) c.push_back((int)((int64_t)s->len * k / count));
        setChops(c); status = juce::String((int)chops.size() + 1) + " chops"; version++;
    }
    void addChop(int at) { auto c = chops; c.push_back(snapToZero(at)); setChops(c); }
    void moveChop(int index, int at) { if (!juce::isPositiveAndBelow(index, (int)chops.size())) return; auto c = chops; c[(size_t)index] = at; setChops(c); }
    void removeChop(int index) { if (!juce::isPositiveAndBelow(index, (int)chops.size())) return; auto c = chops; c.erase(c.begin() + index); setChops(c); }
    int snapToZero(int at) const {
        if (!current) return at; const auto& x = current->ch[0]; const int r = (int)(0.002 * current->sr);
        for (int d = 0; d < r; d++) for (int s : { at - d, at + d }) if (s > 0 && s < current->len && ((x[(size_t)s - 1] <= 0 && x[(size_t)s] > 0) || (x[(size_t)s - 1] >= 0 && x[(size_t)s] < 0))) return s;
        return at;
    }
    // slice k of the chops onto pad (first + k)
    void assignChops(int first) {
        const auto sl = slices(); if (!current) return;
        for (int k = 0; k < (int)sl.size() && first + k < kPads; k++) assignRegion(first + k, sl[(size_t)k].first, sl[(size_t)k].second);
        status = juce::String(juce::jmin((int)sl.size(), kPads - first)) + " chops on pads " + padName(first) + " - " + padName(juce::jmin(kPads - 1, first + (int)sl.size() - 1)); version++;
    }
    void assignRegion(int pad, int a, int b) {
        if (!current) return;
        setParam(pad, kStart, (float)a / current->len); setParam(pad, kEnd, (float)b / current->len);
    }
    std::pair<int, int> padRegion(int pad) const {
        const int len = current ? current->len : 0;
        int a = (int)std::lround(pv(pad, kStart) * len), b = (int)std::lround(pv(pad, kEnd) * len);
        if (a > b) std::swap(a, b);
        return { juce::jlimit(0, len, a), juce::jlimit(0, len, b) };
    }

    // ------------------------------------------------------------ audition
    std::atomic<uint64_t> padDown{ 0 }, padUp{ 0 };
    std::atomic<bool> previewStart{ false }, previewStop{ false };
    void auditionRegion(int a, int b) {
        auto s = sample(); if (!s || b - a < 2) return;
        RenderSpec r; r.start = a; r.end = b; for (int k = 0; k < kStems; k++) r.stems[k] = pv(selected, kDrums + k) / 100.0f;
        auto pb = renderPad(s, r);
        retire(engine.previewBuffer.exchange(pb.release()));
        previewStart = true;
    }
    PadBuffer* padBuffer(int pad) const { return engine.buffers[(size_t)pad].load(std::memory_order_acquire); }
    float light(int pad) { return engine.flash[(size_t)pad].exchange(0.0f); }
    // voice positions for display: (pad or preview index, position in samples of the source) pairs
    std::vector<std::pair<int, double>> playheads() const {
        std::vector<std::pair<int, double>> out;
        for (int v = 0; v < kVoices; v++) { const double f = engine.playheads[(size_t)v].load(std::memory_order_relaxed); if (f >= 0) out.push_back({ engine.playheadPad[(size_t)v].load(), f }); }
        return out;
    }
    double hostTempo() const { return hostBpm.load(); }

    // ------------------------------------------------------------ stems
    enum class StemState { idle, loadingModel, separating, done, failed };
    std::atomic<int> stemState{ (int)StemState::idle };
    std::atomic<float> stemProgress{ 0 };
    juce::String stemMessage;
    bool bestQuality = false;
    static bool bestAvailable() { for (auto& m : bestModels()) if (!findModel(m).existsAsFile()) return false; return true; }
    static bool modelAvailable() { return findModel(kStdModel).existsAsFile(); }
    static int stemThreads() {
        const int hw = (int)std::max(1u, std::thread::hardware_concurrency());
        const int ramGB = juce::SystemStats::getMemorySizeInMegabytes() / 1024;
        return juce::jlimit(1, 8, juce::jmin(hw - 1, ramGB / 4));   // each worker needs about 1 GB
    }
    bool stemsRunning() const { const auto s = (StemState)stemState.load(); return s == StemState::loadingModel || s == StemState::separating; }
    void separateStems() {
        auto s = sample(); if (!s || stemsRunning()) return;
        if (!stems::cpuSupported()) { fail("This CPU lacks AVX2, which stem separation needs."); return; }
        juce::StringArray files; if (bestQuality && bestAvailable()) files = bestModels(); else files.add(kStdModel);
        std::vector<std::string> paths;
        for (auto& f : files) { const auto m = findModel(f); if (!m.existsAsFile()) { fail("Stem model not installed: " + f + ". See INSTALL."); return; } paths.push_back(m.getFullPathName().toStdString()); }
        if (stemThread.joinable()) stemThread.join();
        cancel = false; stemProgress = 0; stemState = (int)StemState::loadingModel; stemMessage = "Loading model ..."; version++;
        auto token = alive; const int threads = stemThreads(); const SampleInfo in = sinfo;
        stemThread = std::thread([this, token, s, paths, threads, in] {
            std::vector<std::shared_ptr<stems::Model>> models; std::string err;
            for (auto& p : paths) { auto m = stems::load(p, err); if (!m) break; models.push_back(m); if (cancel) break; }
            if (models.size() != paths.size() || cancel) { finishStems(token, nullptr, cancel ? "" : juce::String(err)); return; }
            stemState = (int)StemState::separating;
            // the model runs at 44.1 kHz
            std::vector<float> L = resample(s->ch[0].data(), s->len, s->sr, stems::kRate), R = resample(s->ch[1].data(), s->len, s->sr, stems::kRate);
            stems::Result res;
            const bool ok = stems::separate(models, L.data(), R.data(), (int)L.size(), res, threads, cancel, [this](float p) { stemProgress = p; });
            models.clear(); L.clear(); R.clear();
            if (!ok) { finishStems(token, nullptr, cancel ? "" : juce::String("Separation failed (out of memory?)")); return; }
            auto out = std::make_shared<SampleSet>(*s);
            out->hasStems = true;
            for (int k = 0; k < kStems; k++) for (int c = 0; c < 2; c++) {
                auto v = resample(res.ch[k][c].data(), (int)res.ch[k][c].size(), stems::kRate, s->sr);
                v.resize((size_t)s->len, 0.0f); out->stem[k][c] = std::move(v);
                res.ch[k][c].clear(); res.ch[k][c].shrink_to_fit();
            }
            writeStemCache(*out, in);
            finishStems(token, out, {});
        });
    }
    void cancelStems() { cancel = true; }

    // ------------------------------------------------------------ state
    void getStateInformation(juce::MemoryBlock& dest) override {
        // like Processor::getStateInformation, plus the sample, its chops and the editor's chop settings
        auto st = apvts.copyState();
        st.setProperty("preset", currentPreset(), nullptr); st.setProperty("presetModified", presetModified(), nullptr);
        st.removeChild(st.getChildWithName("chopdata"), nullptr);
        juce::ValueTree c("chopdata");
        c.setProperty("path", sinfo.path, nullptr); c.setProperty("name", sinfo.name, nullptr); c.setProperty("key", sinfo.key, nullptr);
        c.setProperty("bpm", sinfo.bpm, nullptr); c.setProperty("stems", current && current->hasStems, nullptr);
        juce::StringArray cs; for (int v : chops) cs.add(juce::String(v)); c.setProperty("chops", cs.joinIntoString(" "), nullptr);
        c.setProperty("chopMode", chopMode, nullptr); c.setProperty("gridDiv", gridDiv, nullptr); c.setProperty("equal", equalCount, nullptr); c.setProperty("sens", sensitivity, nullptr);
        c.setProperty("selected", selected, nullptr); c.setProperty("best", bestQuality, nullptr);
        juce::StringArray mn, mc; for (auto& n : mpkNote) mn.add(juce::String(n.load())); for (auto& k : mpkCC) mc.add(juce::String(k.load()));
        c.setProperty("mpkNotes", mn.joinIntoString(" "), nullptr); c.setProperty("mpkKnobs", mc.joinIntoString(" "), nullptr);
        st.appendChild(c, nullptr);
        if (auto xml = st.createXml()) copyXmlToBinary(*xml, dest);
    }
    void setStateInformation(const void* data, int size) override {
        Processor::setStateInformation(data, size);
        auto c = apvts.state.getChildWithName("chopdata");
        if (!c.isValid()) return;
        chopMode = c.getProperty("chopMode", 0); gridDiv = c.getProperty("gridDiv", 2); equalCount = c.getProperty("equal", 16); sensitivity = c.getProperty("sens", 0.5);
        selected = juce::jlimit(0, kPads - 1, (int)c.getProperty("selected", 0)); bestQuality = c.getProperty("best", false);
        {   const auto mn = juce::StringArray::fromTokens(c.getProperty("mpkNotes").toString(), " ", ""), mc = juce::StringArray::fromTokens(c.getProperty("mpkKnobs").toString(), " ", "");
            if (mn.size() == kMpkPads) for (int i = 0; i < kMpkPads; i++) mpkNote[(size_t)i] = juce::jlimit(0, 127, mn[i].getIntValue());
            if (mc.size() == kMpkKnobs) for (int i = 0; i < kMpkKnobs; i++) mpkCC[(size_t)i] = juce::jlimit(0, 127, mc[i].getIntValue()); }
        SampleInfo in; in.path = c.getProperty("path").toString(); in.name = c.getProperty("name").toString(); in.key = c.getProperty("key").toString(); in.bpm = c.getProperty("bpm", 0.0);
        std::vector<int> cs; for (auto& t : juce::StringArray::fromTokens(c.getProperty("chops").toString(), " ", "")) if (t.isNotEmpty()) cs.push_back(t.getIntValue());
        if (in.key.isEmpty() && in.path.isEmpty()) return;
        if (in.key == sinfo.key && current) { sinfo.bpm = in.bpm; chops = cs; version++; return; }
        restore(in, cs);
    }

private:
    friend class RenderThread;
    std::shared_ptr<std::atomic<double>> secs;
    std::array<std::array<std::atomic<float>*, kKeyCount>, kPads> raw{};
    std::atomic<float>* rawVolume = nullptr; std::atomic<float>* rawKeys = nullptr; std::atomic<float>* rawKeysPad = nullptr;
    std::atomic<float>* rawMpk = nullptr; std::atomic<float>* rawPadBank = nullptr;
    // MIDI from the audio thread to the message thread
    std::atomic<int> lastNoteIn{ -1 }, lastCCIn{ -1 }, hitPad{ -1 }, pendingBank{ -1 };
    std::array<std::atomic<int>, kMpkKnobs> knobDelta{};
    std::array<int, kMpkKnobs> knobLast{ -1, -1, -1, -1, -1, -1, -1, -1 };   // audio thread
    struct Tick : juce::Timer { std::function<void()> fn; void timerCallback() override { if (fn) fn(); } } mpkTimer;
    // knob shadows: fine positions (normalised) so small turns add up on stepped parameters
    int shadowPad = -1; std::array<float, kMpkKnobs> shadow{}, shadowSet{};

    void handleMidi(const juce::MidiMessage& msg) {
        const bool mpk = rawMpk->load(std::memory_order_relaxed) > 0.5f;
        if (msg.isNoteOn()) {
            const int note = msg.getNoteNumber();
            mpkSeen.store(juce::Time::getMillisecondCounterHiRes(), std::memory_order_relaxed);
            lastNoteIn.store(note, std::memory_order_relaxed);
            if (learnPad.load(std::memory_order_relaxed) >= 0) return;   // learning: just listen
            const int idx = mpk ? mpkIndex(note) : -1;
            if (idx >= 0) {
                const int bank = padBank();
                if (bank == kLevelsBank) engine.play(engine.keysPad, msg.getFloatVelocity(), idx, note);   // 16 Levels: one pad, 16 pitches
                else { const int pad = bank * kPadsPerBank + idx; engine.play(pad, msg.getFloatVelocity(), 0, note); hitPad.store(pad, std::memory_order_relaxed); }
            } else {
                const int pad = engine.noteOn(note, msg.getFloatVelocity());
                if (pad >= 0) hitPad.store(pad, std::memory_order_relaxed);
            }
        } else if (msg.isNoteOff()) engine.noteOff(msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) engine.allOff();
        else if (msg.isPitchWheel()) engine.bendSemis = (msg.getPitchWheelValue() - 8192) / 8192.0 * 2.0;
        else if (msg.isSustainPedalOn()) engine.setPedal(true);
        else if (msg.isSustainPedalOff()) engine.setPedal(false);
        else if (msg.isProgramChange() && mpk) { const int pc = msg.getProgramChangeNumber() % 8; if (pc <= kLevelsBank) pendingBank.store(pc, std::memory_order_relaxed); }
        else if (msg.isController() && mpk) {
            const int cc = msg.getControllerNumber(), v = msg.getControllerValue();
            mpkSeen.store(juce::Time::getMillisecondCounterHiRes(), std::memory_order_relaxed);
            if (cc != 1 && cc != 64 && cc < 120) lastCCIn.store(cc, std::memory_order_relaxed);
            if (learnKnob.load(std::memory_order_relaxed) >= 0) return;
            for (int k = 0; k < kMpkKnobs; k++) if (mpkCC[(size_t)k].load(std::memory_order_relaxed) == cc) {
                // the knobs are endless: move the parameter by how far the knob turned, so switching pads never jumps a value
                int d = knobLast[(size_t)k] < 0 ? 0 : v - knobLast[(size_t)k];
                if (knobLast[(size_t)k] < 0 || (d == 0 && (v == 0 || v == 127))) d = v == 0 ? -1 : v == 127 ? 1 : 0;   // pinned at an end: keep going
                knobLast[(size_t)k] = v;
                if (d != 0) knobDelta[(size_t)k].fetch_add(d, std::memory_order_relaxed);
            }
        }
    }
    // message thread, 30 times a second: learning, bank changes, the selected pad following the MPK, knob moves
    void mpkTick() {
        if (const int step = learnPad.load(); step >= 0) {
            const int n = lastNoteIn.exchange(-1);
            if (n >= 0 && (step == 0 || n != mpkNote[(size_t)(step - 1)].load())) {
                mpkNote[(size_t)step] = n;
                learnPad = step + 1 >= kMpkPads ? -1 : step + 1;
                version++;
            }
        }
        if (const int k = learnKnob.load(); k >= 0) {
            const int cc = lastCCIn.exchange(-1);
            if (cc >= 0) { for (int j = 0; j < kMpkKnobs; j++) if (j != k && mpkCC[(size_t)j] == cc) mpkCC[(size_t)j] = mpkCC[(size_t)k].load();   // swap a clash
                           mpkCC[(size_t)k] = cc; learnKnob = -1; knobLast[(size_t)k] = -1; version++; }
        }
        if (const int b = pendingBank.exchange(-1); b >= 0) {
            if (b == kLevelsBank) setKeysPad(selected);
            setPadBank(b);
            if (b < kLevelsBank) selected = b * kPadsPerBank + selected % kPadsPerBank;
        }
        if (const int pad = hitPad.exchange(-1); pad >= 0 && pad != selected) { selected = pad; wakeRenderer(); }
        for (int k = 0; k < kMpkKnobs; k++) if (const int d = knobDelta[(size_t)k].exchange(0); d != 0) turnKnob(k, d);
    }
    void setKeysPad(int pad) { if (auto* q = apvts.getParameter("keyspad")) q->setValueNotifyingHost(q->convertTo0to1((float)(pad + 1))); }
    void turnKnob(int k, int ticks) {
        const int pad = padBank() == kLevelsBank ? juce::jlimit(0, kPads - 1, juce::roundToInt(rawKeysPad->load()) - 1) : selected;
        const int key = mpkKnobKeys()[k];
        auto* q = apvts.getParameter(pid(pad, keyId(key)));
        if (!q) return;
        lastKnob = k;
        const float now = q->getValue();
        if (shadowPad != pad) { shadowPad = pad; for (int j = 0; j < kMpkKnobs; j++) shadowSet[(size_t)j] = -1; }
        float& sh = shadow[(size_t)k];
        if (std::abs(shadowSet[(size_t)k] - now) > 0.004f) sh = now;   // moved elsewhere since: start from where it is
        float step = 1.0f / 150.0f;                                     // envelopes: a full turn sweeps the range
        if (key == kTune) step = 0.25f / 72.0f;                         // a semitone per 4 clicks
        else if (key == kLevel) step = 0.5f / 60.0f;                    // half a dB per click
        else if (key == kPan) step = 2.0f / 200.0f;
        else if (key == kStart || key == kEnd) {                        // 2 ms per click
            const auto s = sample(); if (!s || s->len < 2) return;
            step = (float)(0.002 * s->sr / s->len);
        }
        sh = juce::jlimit(0.0f, 1.0f, sh + step * (float)ticks);
        if (key == kStart) sh = std::min(sh, pv(pad, kEnd) - 0.0005f);
        if (key == kEnd) sh = std::max(sh, pv(pad, kStart) + 0.0005f);
        q->beginChangeGesture(); q->setValueNotifyingHost(sh); q->endChangeGesture();
        shadowSet[(size_t)k] = q->getValue();
        if (key == kStart || key == kEnd) version++;
    }
    ChopEngine engine;
    std::vector<float> scratch;
    std::atomic<double> hostBpm{ 120 };
    std::atomic<uint64_t> audioGen{ 0 };
    juce::AudioFormatManager formats;
    juce::ThreadPool pool{ juce::ThreadPoolOptions{}.withNumberOfThreads(1).withThreadName("LGN Chop io") };
    std::shared_ptr<std::atomic<ChopProcessor*>> alive = std::make_shared<std::atomic<ChopProcessor*>>(this);
    mutable std::mutex sampleLock;
    std::shared_ptr<const SampleSet> current;
    std::shared_ptr<const Peaks> currentPeaks;
    SampleInfo sinfo;
    std::thread stemThread; std::atomic<bool> cancel{ false };

    // the audio thread's copy of how each pad plays
    void syncPads() {
        for (int p = 0; p < kPads; p++) {
            auto& pp = engine.pads[(size_t)p];
            pp.tune = pv(p, kTune) + pv(p, kFine) / 100.0;
            pp.mode = (PlayMode)juce::roundToInt(pv(p, kMode));
            pp.attackMs = pv(p, kAttack); pp.decayMs = pv(p, kDecay); pp.sustain = pv(p, kSustain) / 100.0; pp.releaseMs = pv(p, kRelease);
            pp.level = dbToGain(pv(p, kLevel)); pp.pan = pv(p, kPan) / 100.0; pp.velSens = pv(p, kVel) / 100.0;
            pp.mute = juce::roundToInt(pv(p, kMute)); pp.mono = pv(p, kPoly) > 0.5f; pp.note = juce::roundToInt(pv(p, kNote));
        }
        engine.volume = dbToGain(rawVolume->load());
        engine.keys = rawKeys->load() > 0.5f; engine.keysPad = juce::jlimit(0, kPads - 1, juce::roundToInt(rawKeysPad->load()) - 1);
    }

    // ---------------------------------------------------------- pad rendering (background)
public:
    RenderSpec specFor(int pad, const SampleSet& s) const {
        RenderSpec r;
        int a = (int)std::lround(pv(pad, kStart) * s.len), b = (int)std::lround(pv(pad, kEnd) * s.len);
        if (a > b) std::swap(a, b);
        r.start = juce::jlimit(0, s.len - 1, a); r.end = juce::jlimit(r.start + 1, s.len, b);
        for (int k = 0; k < kStems; k++) r.stems[k] = pv(pad, kDrums + k) / 100.0f;
        r.reverse = pv(pad, kReverse) > 0.5f;
        r.time = (TimeMode)juce::roundToInt(pv(pad, kTime)); r.algo = (Algo)juce::roundToInt(pv(pad, kAlgo));
        r.stretch = pv(pad, kStretch) / 100.0; r.semis = pv(pad, kTune) + pv(pad, kFine) / 100.0;
        r.sampleBpm = sinfoBpm.load(); r.hostBpm = hostBpm.load();
        return r;
    }
    std::atomic<double> sinfoBpm{ 0 };
private:
    struct Retired { PadBuffer* buf; uint64_t gen; };
    std::mutex retireLock; std::vector<Retired> retired;
    void retire(PadBuffer* b) {
        if (!b) return;
        std::lock_guard<std::mutex> g(retireLock); retired.push_back({ b, audioGen.load(std::memory_order_acquire) });
    }
    void collect() {
        std::lock_guard<std::mutex> g(retireLock);
        const uint64_t now = audioGen.load(std::memory_order_acquire);
        for (size_t i = 0; i < retired.size();) {
            auto& r = retired[i];
            const bool blockDone = (r.gen % 2 == 0) || now > r.gen;   // retired outside a block, or that block has ended
            if (blockDone && r.buf->users.load(std::memory_order_acquire) == 0) { delete r.buf; r = retired.back(); retired.pop_back(); }
            else i++;
        }
    }
    class RenderThread : public juce::Thread {
    public:
        explicit RenderThread(ChopProcessor& o) : juce::Thread("LGN Chop render"), owner(o) {}
        juce::WaitableEvent wake;
        void run() override {
            std::array<RenderSpec, kPads> last{}; std::array<bool, kPads> valid{};
            std::shared_ptr<const SampleSet> lastSample;
            while (!threadShouldExit()) {
                wake.wait(30);
                auto s = owner.sample();
                if (s != lastSample) {
                    lastSample = s; valid.fill(false);
                    if (!s) { for (auto& b : owner.engine.buffers) owner.retire(b.exchange(nullptr)); owner.collect(); continue; }
                }
                if (!s) { owner.collect(); continue; }
                for (int k = 0; k < kPads && !threadShouldExit(); k++) {
                    const int pad = (owner.selected + k) % kPads;   // the pad being edited first
                    const auto spec = owner.specFor(pad, *s);
                    if (valid[(size_t)pad] && spec.same(last[(size_t)pad], s->hasStems)) continue;
                    auto pb = renderPad(s, spec);
                    owner.retire(owner.engine.buffers[(size_t)pad].exchange(pb.release(), std::memory_order_acq_rel));
                    last[(size_t)pad] = spec; valid[(size_t)pad] = true;
                    owner.renderVersion++;
                }
                owner.collect();
            }
        }
    private:
        ChopProcessor& owner;
    } render;
public:
    std::atomic<int> renderVersion{ 0 };   // bumps when a pad's audio changes (for thumbnails)
private:
    void handleAsyncUpdate() override {}

    // ---------------------------------------------------------- loading and the cache
    std::unique_ptr<SampleSet> decode(const juce::File& f) {
        std::unique_ptr<juce::AudioFormatReader> r(formats.createReaderFor(f));
        if (!r || r->lengthInSamples <= 0 || r->sampleRate <= 0) return nullptr;
        const int maxLen = (int)std::min<juce::int64>(r->lengthInSamples, (juce::int64)(r->sampleRate * 60 * 12));   // 12 minutes
        auto s = std::make_unique<SampleSet>(); s->sr = r->sampleRate; s->len = maxLen;
        juce::AudioBuffer<float> b((int)juce::jmax(1u, juce::jmin(2u, r->numChannels)), maxLen);
        r->read(&b, 0, maxLen, 0, true, true);
        for (int c = 0; c < 2; c++) s->ch[c].assign(b.getReadPointer(juce::jmin(c, b.getNumChannels() - 1)), b.getReadPointer(juce::jmin(c, b.getNumChannels() - 1)) + maxLen);
        return s;
    }
    static juce::String hashKey(const SampleSet& s) {
        uint64_t h = 1469598103934665603ull;
        auto mix = [&h](const void* d, size_t n) { auto* p = (const unsigned char*)d; for (size_t i = 0; i < n; i++) { h ^= p[i]; h *= 1099511628211ull; } };
        mix(&s.len, sizeof s.len); const int sr = (int)s.sr; mix(&sr, sizeof sr);
        for (int c = 0; c < 2; c++) mix(s.ch[c].data(), s.ch[c].size() * sizeof(float));
        return juce::String::toHexString((juce::int64)h).paddedLeft('0', 16);
    }
    static juce::File cacheDir(const juce::String& key) { return dataDir().getChildFile("Samples").getChildFile(key); }
    static bool writeFlac(const juce::File& f, double sr, const std::vector<const float*>& chans, int len) {
        f.getParentDirectory().createDirectory();
        auto tmp = f.getSiblingFile(f.getFileName() + ".part"); tmp.deleteFile();
        juce::FlacAudioFormat flac;
        auto fos = std::make_unique<juce::FileOutputStream>(tmp);
        if (!fos->openedOk()) return false;
        std::unique_ptr<juce::OutputStream> os = std::move(fos);
        auto w = flac.createWriterFor(os, juce::AudioFormatWriterOptions{}.withSampleRate(sr).withNumChannels((int)chans.size()).withBitsPerSample(24));
        if (!w) return false;
        const bool ok = w->writeFromFloatArrays(chans.data(), (int)chans.size(), len);
        w.reset();
        return ok && tmp.moveFileTo(f);
    }
    void writeSourceCache(const SampleSet& s, const SampleInfo& in) {
        const auto f = cacheDir(in.key).getChildFile("source.flac");
        if (!f.existsAsFile()) writeFlac(f, s.sr, { s.ch[0].data(), s.ch[1].data() }, s.len);
        cacheDir(in.key).getChildFile("info.txt").replaceWithText(in.name + "\n" + in.path + "\n");
    }
    void writeStemCache(const SampleSet& s, const SampleInfo& in) {
        std::vector<const float*> c; for (int k = 0; k < kStems; k++) for (int ch = 0; ch < 2; ch++) c.push_back(s.stem[k][ch].data());
        writeFlac(cacheDir(in.key).getChildFile("stems.flac"), s.sr, c, s.len);
    }
    std::unique_ptr<SampleSet> readCache(const juce::String& key, bool& hadStems) {
        hadStems = false;
        auto dir = cacheDir(key);
        auto s = decode(dir.getChildFile("source.flac"));
        if (!s) return nullptr;
        std::unique_ptr<juce::AudioFormatReader> r(formats.createReaderFor(dir.getChildFile("stems.flac")));
        if (r && r->numChannels == 2 * kStems && (int)r->lengthInSamples == s->len) {
            juce::AudioBuffer<float> b(2 * kStems, s->len); r->read(&b, 0, s->len, 0, true, true);
            for (int k = 0; k < kStems; k++) for (int c = 0; c < 2; c++) s->stem[k][c].assign(b.getReadPointer(2 * k + c), b.getReadPointer(2 * k + c) + s->len);
            s->hasStems = hadStems = true;
        }
        return s;
    }
    void restore(SampleInfo in, std::vector<int> cs) {
        loading = true; status = "Loading " + in.name + " ..."; version++;
        auto token = alive;
        pool.addJob([this, token, in, cs]() mutable {
            bool stemsToo = false;
            std::unique_ptr<SampleSet> set = in.key.isNotEmpty() ? readCache(in.key, stemsToo) : nullptr;
            if (!set && in.path.isNotEmpty()) {   // the cache was cleared: back to the original file
                set = decode(juce::File(in.path));
                if (set) { in.key = hashKey(*set); writeSourceCache(*set, in); }
            }
            std::shared_ptr<SampleSet> s(std::move(set));
            juce::MessageManager::callAsync([token, s, in, cs] {
                auto* self = token->load(); if (!self) return;
                if (!s) { self->loading = false; self->sinfo = in; self->status = "Sample not found: " + in.path; self->version++; return; }
                self->install(s, in, false); self->chops = cs; self->version++;
            });
        });
    }
    void loaded(std::shared_ptr<SampleSet> s, const SampleInfo& in, bool fresh) {
        loading = false;
        if (!s) { status = "Could not read " + in.name; version++; return; }
        install(s, in, fresh);
    }
    void install(std::shared_ptr<const SampleSet> s, const SampleInfo& in, bool fresh) {
        auto pk = Peaks::of(*s);
        { std::lock_guard<std::mutex> g(sampleLock); current = s; currentPeaks = pk; }
        sinfo = in; sinfoBpm = in.bpm; secs->store(s->len / s->sr);
        loading = false;
        if (fresh) {   // a new sample: every pad plays all of it until it is chopped
            chops.clear();
            for (int p = 0; p < kPads; p++) { setParam(p, kStart, 0); setParam(p, kEnd, 1); }
            stemState = (int)StemState::idle;
        }
        status = in.name + (s->hasStems ? "  (stems ready)" : "");
        version++; render.wake.signal();
    }
    void fail(const juce::String& msg) { stemState = (int)StemState::failed; stemMessage = msg; version++; }
    void finishStems(std::shared_ptr<std::atomic<ChopProcessor*>> token, std::shared_ptr<SampleSet> out, juce::String err) {
        juce::MessageManager::callAsync([token, out, err] {
            auto* self = token->load(); if (!self) return;
            if (out) {
                // the sample may have changed while separating
                if (self->current && self->current->len == out->len && self->current->sr == out->sr) {
                    auto pk = Peaks::of(*out);
                    { std::lock_guard<std::mutex> g(self->sampleLock); self->current = out; self->currentPeaks = pk; }
                    self->stemState = (int)StemState::done; self->stemMessage = "Stems ready"; self->status = self->sinfo.name + "  (stems ready)";
                    self->render.wake.signal();
                } else self->stemState = (int)StemState::idle;
            } else if (err.isNotEmpty()) { self->stemState = (int)StemState::failed; self->stemMessage = err; }
            else { self->stemState = (int)StemState::idle; self->stemMessage = "Cancelled"; }
            self->version++;
        });
    }
public:
    // mono source for transient detection: the selected pad's stem mix once stems exist
    std::vector<float> monoForChopping(const SampleSet& s) const {
        std::vector<float> m((size_t)s.len, 0.0f);
        bool full = !s.hasStems; if (s.hasStems) { full = true; for (int k = 0; k < kStems; k++) if (pv(selected, kDrums + k) < 99.9f) full = false; }
        if (full) { for (int i = 0; i < s.len; i++) m[(size_t)i] = 0.5f * (s.ch[0][(size_t)i] + s.ch[1][(size_t)i]); return m; }
        for (int k = 0; k < kStems; k++) { const float g = pv(selected, kDrums + k) / 100.0f; if (g <= 0) continue;
            for (int i = 0; i < s.len; i++) m[(size_t)i] += 0.5f * g * (s.stem[k][0][(size_t)i] + s.stem[k][1][(size_t)i]); }
        return m;
    }
    void wakeRenderer() { render.wake.signal(); }
    // a pad's audio as it plays (tune applied), for dragging out as a file
    juce::File exportPad(int pad) {
        auto* b = padBuffer(pad); if (!b || b->len < 2) return {};
        const double t = b->pitchBaked ? 0.0 : pv(pad, kTune) + pv(pad, kFine) / 100.0;
        std::vector<float> L(b->L, b->L + b->len), R(b->R, b->R + b->len);
        if (std::abs(t) > 1e-3) { const double r = std::pow(2.0, t / 12.0); L = resample(L.data(), (int)L.size(), b->sr * r, b->sr); R = resample(R.data(), (int)R.size(), b->sr * r, b->sr); }
        const auto base = juce::File(sinfo.name).getFileNameWithoutExtension();
        auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("LGN Chop").getChildFile((base.isEmpty() ? juce::String("Chop") : base) + " " + padName(pad) + ".wav");
        f.getParentDirectory().createDirectory(); f.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> os = std::make_unique<juce::FileOutputStream>(f);
        auto w = wav.createWriterFor(os, juce::AudioFormatWriterOptions{}.withSampleRate(b->sr).withNumChannels(2).withBitsPerSample(24));
        if (!w) return {};
        const float* ch[2] = { L.data(), R.data() };
        w->writeFromFloatArrays(ch, 2, (int)L.size());
        return f;
    }
};

} // namespace lgn::chopui
