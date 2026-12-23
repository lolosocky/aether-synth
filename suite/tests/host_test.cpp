// Headless host test for one LGN suite plugin (compiled once per plugin).
// Plays a music-like test signal at several sample rates and block sizes, fuzzes every parameter, checks for
// NaN/inf and runaway levels, round-trips state, then renders the editor to PNG.
// Usage: <plugin>_host [snapshot dir]
#include <juce_audio_utils/juce_audio_utils.h>
#include "../common/Suite.h"
#include <iostream>
#include <chrono>
#include <map>
#include <set>
#include <deque>
#include <fstream>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace {
int failures = 0;
void check(bool ok, const juce::String& what) { if (!ok) { failures++; std::cout << "  FAIL " << what << "\n"; } }

// pink-ish noise, a chord, and drum-like bursts: enough to exercise dynamics, EQ and time effects
struct Signal {
    double sr = 48000; juce::Random rng{ 7 }; double ph[4] = {}; double b0 = 0, b1 = 0, b2 = 0; long long t = 0;
    void fill(juce::AudioBuffer<float>& buf, int n, float level = 0.25f) {
        const double f[4] = { 110, 220 * 1.189, 220 * 1.498, 880 * 1.122 };
        for (int i = 0; i < n; i++, t++) {
            const double w = rng.nextFloat() * 2 - 1;
            b0 = 0.99765 * b0 + w * 0.0990460; b1 = 0.96300 * b1 + w * 0.2965164; b2 = 0.57000 * b2 + w * 1.0526913;
            const double pink = (b0 + b1 + b2 + w * 0.1848) * 0.11;
            double tone = 0; for (int k = 0; k < 4; k++) { ph[k] += f[k] / sr; tone += std::sin(juce::MathConstants<double>::twoPi * ph[k]) * (k == 3 ? 0.08 : 0.18); }
            const double beat = std::fmod((double)t / sr, 0.5);
            const double hit = std::exp(-beat * 30) * (rng.nextFloat() * 2 - 1) * 0.9 + std::exp(-beat * 12) * std::sin(juce::MathConstants<double>::twoPi * 55 * beat) * 0.8;
            const double s = level * (pink * 0.6 + tone + hit);
            for (int c = 0; c < buf.getNumChannels(); c++) buf.setSample(c, i, (float)(s * (c ? 0.93 : 1.0) + (c ? 0.02 * pink : 0)));
        }
    }
};

bool finiteAndSane(const juce::AudioBuffer<float>& b, int n, float limit, float& peak) {
    for (int c = 0; c < b.getNumChannels(); c++) for (int i = 0; i < n; i++) {
        const float x = b.getSample(c, i);
        if (!std::isfinite(x)) return false;
        peak = juce::jmax(peak, std::abs(x));
    }
    return peak < limit;
}

// A kick on every beat at 120 BPM, written to channels from `first` on (a sidechain bus, when there is one).
struct KickTrack {
    double sr = 48000; long long t = 0;
    void fill(juce::AudioBuffer<float>& b, int first, int n) {
        for (int i = 0; i < n; i++, t++) {
            const double ph = std::fmod((double)t / sr, 0.5);
            const double v = 0.8 * std::exp(-ph * 18) * std::sin(juce::MathConstants<double>::twoPi * (45 + 120 * std::exp(-ph * 40)) * ph);
            for (int c = first; c < b.getNumChannels(); c++) b.setSample(c, i, (float)v);
        }
    }
};
// For instruments: an E major / A minor chord every half second, held for 0.4 s, plus a short melody line.
struct ChordMidi {
    double sr = 48000; long long t = 0;
    void fill(juce::MidiBuffer& m, int n) {
        static const int chords[2][6] = { { 40, 47, 52, 56, 59, 64 }, { 45, 52, 57, 60, 64, 69 } };
        const long long period = (long long)(0.5 * sr), hold = (long long)(0.4 * sr);
        for (int i = 0; i < n; i++, t++) {
            const long long ph = t % period, k = t / period;
            const int* c = chords[k % 2];
            if (ph == 0) for (int j = 0; j < 6; j++) m.addEvent(juce::MidiMessage::noteOn(1, c[j], (juce::uint8)(70 + (k * 13 + j * 7) % 50)), i);
            if (ph == hold) for (int j = 0; j < 6; j++) m.addEvent(juce::MidiMessage::noteOff(1, c[j]), i);
            if (ph == period / 2 && k % 3 == 2) m.addEvent(juce::MidiMessage::noteOn(1, 76 + (int)(k % 5), (juce::uint8)100), i);
            if (ph == period - 10 && k % 3 == 2) m.addEvent(juce::MidiMessage::noteOff(1, 76 + (int)(k % 5)), i);
        }
    }
};
// A transport that plays at 120 BPM.
struct TestHead : juce::AudioPlayHead {
    double ppq = 0; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm(120.0); i.setIsPlaying(playing); i.setPpqPosition(ppq); return i; }
};

double run(juce::AudioProcessor& p, double sr, int chans, std::function<int()> blockSize, double seconds, bool fuzz, float& peak) {
    auto lay = p.getBusesLayout();
    if (!lay.inputBuses.isEmpty()) lay.inputBuses.getReference(0) = chans == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
    lay.outputBuses.getReference(0) = chans == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
    check(p.setBusesLayout(lay), "layout " + juce::String(chans) + " ch");
    p.setRateAndBufferSizeDetails(sr, 1024); p.prepareToPlay(sr, 1024);
    Signal sig; sig.sr = sr; juce::Random rng{ 3 }; KickTrack kick; kick.sr = sr; ChordMidi notes; notes.sr = sr;
    const int bufCh = juce::jmax(p.getTotalNumInputChannels(), p.getTotalNumOutputChannels());   // includes any sidechain
    juce::AudioBuffer<float> buf(bufCh, 1024); juce::MidiBuffer midi;
    const long long N = (long long)(seconds * sr); long long done = 0; double busy = 0;
    auto& params = p.getParameters();
    while (done < N) {
        const int n = (int)std::min<long long>(blockSize(), N - done);
        if (fuzz) for (auto* prm : params) if (rng.nextFloat() < 0.15f) prm->setValueNotifyingHost(rng.nextFloat());
        sig.fill(buf, n);
        if (bufCh > chans) kick.fill(buf, chans, n);
        midi.clear(); if (p.acceptsMidi()) notes.fill(midi, n);
        juce::AudioBuffer<float> view(buf.getArrayOfWritePointers(), bufCh, n);
        const auto t0 = std::chrono::steady_clock::now();
        p.processBlock(view, midi);
        busy += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        float pk = 0;
        if (!finiteAndSane(view, n, fuzz ? 64.0f : 8.0f, pk)) { check(false, "output not finite or runaway at " + juce::String(sr) + " Hz, peak " + juce::String(pk)); p.releaseResources(); return -1; }
        peak = juce::jmax(peak, pk);
        done += n;
    }
    p.releaseResources();
    return busy / seconds;
}

void setAll(juce::AudioProcessor& p, float v) { for (auto* prm : p.getParameters()) prm->setValueNotifyingHost(v); }
void setDefaults(juce::AudioProcessor& p) { for (auto* prm : p.getParameters()) prm->setValueNotifyingHost(prm->getDefaultValue()); }

// Benchmark: every preset, 6 s each at 48 kHz / 512, with a running transport and a kick on any sidechain.
// Prints CPU per preset (best of 3 runs) and writes the exact output to `outFile` so builds can be compared.
// Demo renders (instruments): every preset plays a short phrase (strummed chords, or a melody for legato presets)
// and is written as a WAV into `dir`.
int demos(const juce::String& dir) {
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    auto* lp = dynamic_cast<lgn::Processor*>(p.get());
    if (!lp || !p->acceptsMidi()) return 1;
    const double sr = 48000, bpm = 90, beat = 60.0 / bpm; const int B = 256;
    juce::File out(juce::File::getCurrentWorkingDirectory().getChildFile(dir)); out.createDirectory();
    struct Ev { double t; int note; bool on; };
    std::vector<Ev> chords, melody;
    const std::vector<std::vector<int>> prog = { { 43, 47, 50, 55, 59, 67 }, { 40, 47, 52, 55, 59, 64 }, { 48, 52, 55, 60, 64 }, { 50, 57, 62, 66 } };
    const double pat[] = { 0, 1, 1.5, 2.5, 3, 3.5 };
    for (int bar = 0; bar < 4; bar++) for (double q : pat) for (int n : prog[(size_t)bar]) { const double t = bar * 4 * beat + q * beat; chords.push_back({ t, n, true }); chords.push_back({ t + beat * 0.45, n, false }); }
    for (int n : prog[0]) { chords.push_back({ 16 * beat, n, true }); chords.push_back({ 19 * beat, n, false }); }
    const int mel[] = { 64, 67, 69, 71, 74, 71, 69, 67, 69, 71, 72, 71, 69, 67, 64, 67 };
    for (int k = 0; k < 16; k++) { const double t = k * beat * 0.5 + (k >= 8 ? beat : 0); melody.push_back({ t, mel[k], true }); melody.push_back({ t + beat * (k == 7 || k == 15 ? 1.4 : 0.48), mel[k], false }); }
    for (auto* v : { &chords, &melody }) std::sort(v->begin(), v->end(), [](const Ev& a, const Ev& b) { return a.t < b.t || (a.t == b.t && !a.on && b.on); });
    for (int i = 1; i < lp->getNumPrograms(); i++) {
        lp->setCurrentProgram(i);
        const bool legato = lp->apvts.getParameter("mode") ? juce::roundToInt(lp->p("mode")) == 2 : (lp->apvts.getParameter("legato") != nullptr && lp->p("legato") > 0.5f);
        const auto& ev = legato ? melody : chords;
        p->setRateAndBufferSizeDetails(sr, B); TestHead head; head.playing = true; p->setPlayHead(&head); p->prepareToPlay(sr, B);
        const int N = (int)(sr * (legato ? 10 * beat : 21 * beat));
        juce::AudioBuffer<float> all(2, N), buf(2, B); juce::MidiBuffer midi; size_t e = 0;
        for (int o = 0; o < N; o += B) {
            const int m = std::min(B, N - o); midi.clear();
            while (e < ev.size() && ev[e].t * sr < o + m) { const int off = std::max(0, (int)(ev[e].t * sr) - o); midi.addEvent(ev[e].on ? juce::MidiMessage::noteOn(1, ev[e].note, (juce::uint8)96) : juce::MidiMessage::noteOff(1, ev[e].note), off); e++; }
            juce::AudioBuffer<float> view(buf.getArrayOfWritePointers(), 2, m);
            p->processBlock(view, midi); head.ppq += m * bpm / 60.0 / sr;
            for (int c = 0; c < 2; c++) all.copyFrom(c, o, view, c, 0, m);
        }
        p->releaseResources(); p->setPlayHead(nullptr);
        const auto name = lp->presets()[(size_t)i].category + " - " + lp->getProgramName(i);
        auto f = out.getChildFile(juce::String(i).paddedLeft('0', 2) + " " + name.replaceCharacters("/&", "-+") + ".wav"); f.deleteFile();
        std::unique_ptr<juce::OutputStream> os(f.createOutputStream().release());
        juce::WavAudioFormat wav;
        if (auto* w = wav.createWriterFor(os.get(), sr, 2, 24, {}, 0)) { os.release(); std::unique_ptr<juce::AudioFormatWriter> wr(w); wr->writeFromAudioSampleBuffer(all, 0, N); }
        std::cout << "  " << f.getFileName() << "\n";
    }
    return 0;
}

// A swung boom bap beat through every drum kit whose category contains `filter` (Strike), one wav per kit.
int drumDemos(const juce::String& dir, const juce::String& filter) {
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    auto* lp = dynamic_cast<lgn::Processor*>(p.get());
    if (!lp) return 1;
    const double sr = 48000, bpm = 88, beat = 60.0 / bpm, sw = 0.12; const int B = 256;
    juce::File out(juce::File::getCurrentWorkingDirectory().getChildFile(dir)); out.createDirectory();
    struct Hit { double q; int note, vel; };
    std::vector<Hit> bar = { { 0, 36, 118 }, { 1.75, 36, 96 }, { 2.5, 36, 110 }, { 1, 38, 120 }, { 3, 38, 122 }, { 3.75, 40, 60 }, { 2.25, 40, 52 }, { 3.5, 46, 84 } };
    for (int k = 0; k < 8; k++) if (k != 7) bar.push_back({ k * 0.5 + (k % 2 ? sw : 0.0), 42, k % 2 ? 70 : 96 });
    struct Ev { double t; int note, vel; };
    std::vector<Ev> ev;
    for (int b = 0; b < 4; b++) {
        for (auto h : bar) ev.push_back({ (b * 4 + h.q) * beat, h.note, h.vel });
        if (b == 1) ev.push_back({ (b * 4 + 0.75) * beat, 37, 90 });
        if (b == 3) { ev.push_back({ (b * 4 + 3.25) * beat, 45, 100 }); ev.push_back({ (b * 4 + 3.5) * beat, 41, 104 }); }
    }
    ev.push_back({ 16 * beat, 36, 118 }); ev.push_back({ 16 * beat, 49, 100 });
    std::sort(ev.begin(), ev.end(), [](const Ev& a, const Ev& b) { return a.t < b.t; });
    for (int i = 1; i < lp->getNumPrograms(); i++) {
        const auto cat = lp->presets()[(size_t)i].category;
        if (!juce::String(cat).contains(filter)) continue;
        lp->setCurrentProgram(i);
        p->setRateAndBufferSizeDetails(sr, B); TestHead head; head.playing = true; p->setPlayHead(&head); p->prepareToPlay(sr, B);
        const int N = (int)(sr * 19 * beat);
        juce::AudioBuffer<float> all(2, N), buf(2, B); juce::MidiBuffer midi; size_t e = 0;
        for (int o = 0; o < N; o += B) {
            const int m = std::min(B, N - o); midi.clear();
            while (e < ev.size() && ev[e].t * sr < o + m) { const int off = std::max(0, (int)(ev[e].t * sr) - o); midi.addEvent(juce::MidiMessage::noteOn(1, ev[e].note, (juce::uint8)ev[e].vel), off); midi.addEvent(juce::MidiMessage::noteOff(1, ev[e].note), std::min(m - 1, off + 10)); e++; }
            juce::AudioBuffer<float> view(buf.getArrayOfWritePointers(), 2, m);
            p->processBlock(view, midi); head.ppq += m * bpm / 60.0 / sr;
            for (int c = 0; c < 2; c++) all.copyFrom(c, o, view, c, 0, m);
        }
        p->releaseResources(); p->setPlayHead(nullptr);
        auto f = out.getChildFile(juce::String(cat).replaceCharacters("/&", "-+") + " - " + lp->getProgramName(i) + ".wav"); f.deleteFile();
        std::unique_ptr<juce::OutputStream> os(f.createOutputStream().release());
        juce::WavAudioFormat wav;
        if (auto* w = wav.createWriterFor(os.get(), sr, 2, 24, {}, 0)) { os.release(); std::unique_ptr<juce::AudioFormatWriter> wr(w); wr->writeFromAudioSampleBuffer(all, 0, N); }
        std::cout << "  " << f.getFileName() << " peak " << juce::Decibels::gainToDecibels(all.getMagnitude(0, N)) << " dB\n";
    }
    return 0;
}

// ---------------------------------------------------------------- click / pop detector
// A click is a sudden jump in the signal: a spike in the second difference that stands well above the same measure in
// the 1-20 ms on either side (so the steady edges of a bright waveform or noise don't count), and is big next to the
// signal itself. Every hit is tagged with the nearest event so the cause is plain.
struct ClickEvent { long long at; juce::String what; };
struct ClickHit { double t; double size; juce::String cause; };
std::vector<ClickHit> findClicks(const std::vector<float>& x, double sr, const std::vector<ClickEvent>& ev) {
    const int n = (int)x.size(), W1 = (int)(0.001 * sr), W2 = (int)(0.020 * sr), L = W2 - W1 + 1;
    std::vector<float> e((size_t)n, 0.0f), a((size_t)n, 0.0f);
    for (int i = 2; i < n; i++) e[(size_t)i] = std::abs(x[(size_t)i] - 2 * x[(size_t)i - 1] + x[(size_t)i - 2]);
    for (int i = 0; i < n; i++) a[(size_t)i] = std::abs(x[(size_t)i]);
    // sliding maxima over windows of length L, starting at each index
    auto slideMax = [&](const std::vector<float>& v, int len) {
        std::vector<float> m((size_t)n, 0.0f); std::deque<int> q;
        for (int i = n - 1; i >= 0; i--) {
            while (!q.empty() && v[(size_t)q.back()] <= v[(size_t)i]) q.pop_back();
            q.push_back(i);
            while (q.front() >= i + len) q.pop_front();
            m[(size_t)i] = v[(size_t)q.front()];
        }
        return m;
    };
    const auto me = slideMax(e, L), ma = slideMax(a, 2 * W2);
    std::vector<ClickHit> hits; long long lastAt = -1000000;
    for (int i = W2 + 2; i < n - W2; i++) {
        const float s = e[(size_t)i];
        if (s < 0.002f) continue;
        const float around = std::max(me[(size_t)(i - W2)], me[(size_t)(i + W1)]);
        const float level = ma[(size_t)(i - W2)];
        if (s > 4.0f * around && s > 0.05f * level) {
            if (i - lastAt < (long long)(0.005 * sr)) { hits.back().size = std::max(hits.back().size, (double)s); continue; }
            lastAt = i;
            juce::String cause = "?"; long long best = (long long)(0.004 * sr);
            for (auto& v : ev) { const long long d = std::llabs(v.at - i); if (d <= best) { best = d; cause = v.what; } }
            hits.push_back({ i / sr, (double)s, cause });
        }
    }
    return hits;
}

// Plays one scenario through the processor at 48 kHz / 256, collecting the output (both channels, one after the other
// for the detector) and the events. `script(blockStart, n, midi, events)` adds MIDI and makes changes.
struct ClickRun { std::vector<float> l, r; std::vector<ClickEvent> ev; };
ClickRun playScenario(juce::AudioProcessor& p, double seconds, std::function<void(long long, int, juce::MidiBuffer&, std::vector<ClickEvent>&, TestHead&)> script) {
    const double sr = 48000; const int B = 256;
    auto lay = p.getBusesLayout();
    if (!lay.inputBuses.isEmpty()) lay.inputBuses.getReference(0) = juce::AudioChannelSet::stereo();
    lay.outputBuses.getReference(0) = juce::AudioChannelSet::stereo();
    p.setBusesLayout(lay);
    TestHead head; p.setPlayHead(&head); p.setRateAndBufferSizeDetails(sr, B); p.prepareToPlay(sr, B);
    const int ch = juce::jmax(p.getTotalNumInputChannels(), p.getTotalNumOutputChannels());
    juce::AudioBuffer<float> buf(ch, B); juce::MidiBuffer midi; KickTrack kick;
    ClickRun out; const long long N = (long long)(seconds * sr);
    double ph[3] = {};
    for (long long o = 0; o < N; o += B) {
        midi.clear(); buf.clear();
        // effects hear a clean chord (no noise, so a click can't hide), swelling slowly
        if (p.getTotalNumInputChannels() > 0)
            for (int i = 0; i < B; i++) {
                const double t = (o + i) / sr; double v = 0; const double f[3] = { 110, 277.2, 415.3 };
                for (int k = 0; k < 3; k++) { ph[k] += f[k] / sr; v += std::sin(juce::MathConstants<double>::twoPi * ph[k]) * 0.16; }
                v *= 0.75 + 0.25 * std::sin(t * 2.1);
                for (int c = 0; c < juce::jmin(2, ch); c++) buf.setSample(c, i, (float)v);
            }
        if (ch > 2) kick.fill(buf, 2, B);
        script(o, B, midi, out.ev, head);
        p.processBlock(buf, midi);
        if (head.playing) head.ppq += B * 2.0 / sr;
        for (int i = 0; i < B; i++) { out.l.push_back(buf.getSample(0, i)); out.r.push_back(buf.getSample(p.getTotalNumOutputChannels() > 1 ? 1 : 0, i)); }
    }
    p.releaseResources(); p.setPlayHead(nullptr);
    return out;
}

// The note scenario for instruments: stacked chords that run out of voices, fast retriggers of one note, a legato line,
// very short notes, pitch bend and mod wheel sweeps, the sustain pedal, and All Notes Off over a held chord.
void noteScript(long long o, int B, juce::MidiBuffer& m, std::vector<ClickEvent>& ev, TestHead&) {
    const double sr = 48000;
    struct E { double t; int type, a, b; const char* what; };   // type 0 on, 1 off, 2 bend, 3 cc
    static std::vector<E> list = [] {
        std::vector<E> v;
        for (int nn : { 48, 55, 60, 64, 67 }) v.push_back({ 0.02, 0, nn, 100, "note on" });
        for (int nn : { 70, 72, 76, 79, 84, 86, 88, 91 }) v.push_back({ 0.30, 0, nn, 90, "voice steal" });
        for (int nn : { 48, 55, 60, 64, 67, 70, 72, 76, 79, 84, 86, 88, 91 }) v.push_back({ 0.62, 1, nn, 0, "note off" });
        for (int k = 0; k < 10; k++) { v.push_back({ 0.75 + k * 0.06, 0, 60, 80 + k * 4, "retrigger" }); v.push_back({ 0.79 + k * 0.06, 1, 60, 0, "note off" }); }
        const int line[5] = { 60, 62, 64, 65, 67 };
        for (int k = 0; k < 5; k++) { v.push_back({ 1.40 + k * 0.05, 0, line[k], 100, "legato" }); v.push_back({ 1.46 + k * 0.05, 1, line[k], 0, "legato off" }); }
        for (int k = 0; k < 4; k++) { v.push_back({ 1.75 + k * 0.05, 0, 72, 110, "short note" }); v.push_back({ 1.755 + k * 0.05, 1, 72, 0, "short note off" }); }
        for (int nn : { 52, 59, 64 }) v.push_back({ 2.0, 0, nn, 100, "note on" });
        for (int k = 0; k <= 40; k++) { const double t = 2.1 + k * 0.01; const double u = k <= 20 ? k / 20.0 : (40 - k) / 20.0;
            v.push_back({ t, 2, (int)(8192 + u * 8191), 0, "pitch bend" }); v.push_back({ t + 0.001, 3, 1, (int)(u * 127), "mod wheel" }); }
        v.push_back({ 2.55, 3, 64, 127, "pedal down" });
        for (int nn : { 52, 59, 64 }) v.push_back({ 2.6, 1, nn, 0, "note off (pedal)" });
        v.push_back({ 2.65, 0, 67, 90, "note on (pedal)" }); v.push_back({ 2.70, 1, 67, 0, "note off (pedal)" });
        v.push_back({ 2.90, 3, 64, 0, "pedal up" });
        for (int nn : { 48, 60, 64 }) v.push_back({ 3.0, 0, nn, 100, "note on" });
        v.push_back({ 3.2, 3, 123, 0, "all notes off" });
        for (int nn : { 48, 60, 64 }) v.push_back({ 3.3, 1, nn, 0, "note off" });
        return v;
    }();
    for (auto& e : list) {
        const long long at = (long long)(e.t * sr);
        if (at < o || at >= o + B) continue;
        const int off = (int)(at - o);
        if (e.type == 0) m.addEvent(juce::MidiMessage::noteOn(1, e.a, (juce::uint8)juce::jlimit(1, 127, e.b)), off);
        else if (e.type == 1) m.addEvent(juce::MidiMessage::noteOff(1, e.a), off);
        else if (e.type == 2) m.addEvent(juce::MidiMessage::pitchWheel(1, juce::jlimit(0, 16383, e.a)), off);
        else m.addEvent(juce::MidiMessage::controllerEvent(1, e.a, e.b), off);
        ev.push_back({ at, e.what });
    }
}

bool isDrumPlugin(const juce::String& name) { return name == "LGN Strike" || name == "LGN Snap"; }

void report(std::ostream& os, const juce::String& plugin, const juce::String& where, const ClickRun& r, int& count, bool drums) {
    for (const auto* ch : { &r.l, &r.r }) {
        for (auto& h : findClicks(*ch, 48000, r.ev)) {
            if (drums && (h.cause == "note on" || h.cause == "voice steal" || h.cause == "retrigger" || h.cause == "legato" || h.cause == "short note" || h.cause == "note on (pedal)")) continue;
            os << plugin << "\t" << where << "\t" << juce::String(h.t, 4) << "\t" << juce::String(h.size, 4) << "\t" << h.cause << "\n";
            count++;
        }
        if (r.l == r.r) break;
    }
}

void writeWav(const juce::String& path, const ClickRun& r) {
    juce::AudioBuffer<float> b(2, (int)r.l.size());
    for (int i = 0; i < b.getNumSamples(); i++) { b.setSample(0, i, r.l[(size_t)i]); b.setSample(1, i, r.r[(size_t)i]); }
    juce::File f(juce::File::getCurrentWorkingDirectory().getChildFile(path)); f.deleteFile();
    std::unique_ptr<juce::OutputStream> os(f.createOutputStream().release()); juce::WavAudioFormat wav;
    if (auto* w = wav.createWriterFor(os.get(), 48000, 2, 32, {}, 0)) { os.release(); std::unique_ptr<juce::AudioFormatWriter> wr(w); wr->writeFromAudioSampleBuffer(b, 0, b.getNumSamples()); }
}
int clickTest(const juce::String& outFile, const juce::String& only) {
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    auto* lp = dynamic_cast<lgn::Processor*>(p.get());
    const juce::String name = p->getName();
    const bool inst = p->acceptsMidi() && p->getTotalNumInputChannels() == 0, drums = isDrumPlugin(name);
    std::ofstream os(outFile.toStdString(), std::ios::app);
    int count = 0;
    const int np = lp ? lp->getNumPrograms() : 1;
    // 1. every preset plays the scenario (instruments: the note script; effects: the chord, with the transport
    // stopping and starting)
    if (only.isEmpty() || only == "presets")
        for (int i = 0; i < np; i++) {
            if (const int w = juce::SystemStats::getEnvironmentVariable("LGN_CLICK_WAV", {}).getIntValue(); w > 0 && w != i + 1) continue;
            if (lp) lp->setCurrentProgram(i);
            auto r = playScenario(*p, inst ? 3.6 : 2.6, [&](long long o, int B, juce::MidiBuffer& m, std::vector<ClickEvent>& ev, TestHead& head) {
                if (p->acceptsMidi()) noteScript(o, B, m, ev, head);
                const long long stop = (long long)(1.0 * 48000), start = (long long)(1.5 * 48000);
                if (!inst && stop >= o && stop < o + B) { head.playing = false; ev.push_back({ o, "transport stop" }); }
                if (!inst && start >= o && start < o + B) { head.playing = true; ev.push_back({ o, "transport start" }); }
            });
            report(os, name, "preset " + juce::String(i) + " " + (lp ? lp->presets()[(size_t)i].category + "/" + lp->getProgramName(i) : juce::String()), r, count, drums);
            if (juce::SystemStats::getEnvironmentVariable("LGN_CLICK_WAV", {}).getIntValue() == i + 1) writeWav("click_" + juce::String(i) + ".wav", r);
        }
    // 2. every parameter is automated on the default preset while sound plays: smooth ramps for continuous ones, steps
    // through the choices for switches. Hosts send automation once per block, so that is what this does.
    if (only.isEmpty() || only == "params") {
        if (lp) lp->setCurrentProgram(0);
        for (auto* prm : p->getParameters()) {
            auto* rp = dynamic_cast<juce::RangedAudioParameter*>(prm);
            if (!rp) continue;
            const juce::String id = rp->getParameterID();
            const bool stepped = rp->getNumSteps() <= 32 || dynamic_cast<juce::AudioParameterChoice*>(rp) || dynamic_cast<juce::AudioParameterBool*>(rp);
            const float def = rp->getValue();
            const double secs = 0.9;
            auto r = playScenario(*p, secs, [&](long long o, int B, juce::MidiBuffer& m, std::vector<ClickEvent>& ev, TestHead&) {
                const double t = o / 48000.0;
                if (inst && o == 0) for (int nn : { 48, 60, 64, 67 }) m.addEvent(juce::MidiMessage::noteOn(1, nn, (juce::uint8)100), 0);
                if (t < 0.15 || t > 0.75) return;
                const double u = (t - 0.15) / 0.6;   // 0..1 across the sweep
                float v;
                if (stepped) { const int steps = juce::jmax(1, rp->getNumSteps() - 1); v = (float)((int)(u * 6 * steps) % (steps + 1)) / (float)steps; }
                else v = (float)(u < 0.5 ? u * 2 : 2 - u * 2);
                if (v != rp->getValue()) { rp->setValueNotifyingHost(v); ev.push_back({ o, "param " + id }); }
            });
            rp->setValueNotifyingHost(def);
            if (juce::SystemStats::getEnvironmentVariable("LGN_CLICK_PARAM", {}) == id) writeWav("param_" + id + ".wav", r);
            // only blame the parameter for clicks inside its sweep (note-on at the start is covered above)
            ClickRun cut = r; cut.ev.erase(std::remove_if(cut.ev.begin(), cut.ev.end(), [](auto& e) { return !e.what.startsWith("param"); }), cut.ev.end());
            for (const auto* ch : { &r.l, &r.r }) {
                for (auto& h : findClicks(*ch, 48000, cut.ev)) {
                    if (h.t < 0.14 || h.t > 0.80) continue;
                    os << name << "\tparam " << id << "\t" << juce::String(h.t, 4) << "\t" << juce::String(h.size, 4) << "\t" << (h.cause == "?" ? "param " + id : h.cause) << "\n";
                    count++;
                }
                if (r.l == r.r) break;
            }
        }
    }
    // 3. switching presets while sound plays
    if (lp && np > 2 && (only.isEmpty() || only == "switch")) {
        auto r = playScenario(*p, 0.25 * juce::jmin(np, 24) + 0.3, [&](long long o, int B, juce::MidiBuffer& m, std::vector<ClickEvent>& ev, TestHead&) {
            const long long per = (long long)(0.25 * 48000);
            if (inst && o % per < B) { m.addEvent(juce::MidiMessage::allNotesOff(1), 0); for (int nn : { 48, 60, 64 }) m.addEvent(juce::MidiMessage::noteOn(1, nn, (juce::uint8)100), 1); }
            const int k = (int)(o / per);
            if (o % per < B && o > 0 && k < np) { lp->setCurrentProgram(k); ev.push_back({ o, "preset switch" }); }
        });
        ClickRun cut = r; cut.ev.erase(std::remove_if(cut.ev.begin(), cut.ev.end(), [](auto& e) { return e.what != "preset switch"; }), cut.ev.end());
        for (const auto* ch : { &r.l, &r.r }) {
            for (auto& h : findClicks(*ch, 48000, cut.ev)) if (h.cause == "preset switch") { os << name << "\tswitch\t" << juce::String(h.t, 4) << "\t" << juce::String(h.size, 4) << "\tpreset switch\n"; count++; }
            if (r.l == r.r) break;
        }
        lp->setCurrentProgram(0);
    }
    std::cout << name << ": " << count << " clicks\n";
    return 0;
}


// Loudness of every instrument preset (BS.1770-style K-weighting, gated), playing a phrase that suits it:
// a held note or chord for pattern presets, a melody in the bass or lead register otherwise.
int levels(const juce::String& outFile, const juce::String& wavDir = {}) {
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    auto* lp = dynamic_cast<lgn::Processor*>(p.get());
    if (!lp || !p->acceptsMidi()) return 1;
    const double sr = 48000, bpm = 120, beat = 60.0 / bpm; const int B = 256;
    juce::File f(juce::File::getCurrentWorkingDirectory().getChildFile(outFile)); f.deleteFile(); juce::FileOutputStream os(f);
    for (int i = 1; i < lp->getNumPrograms(); i++) {
        lp->setCurrentProgram(i);
        const auto cat = lp->presets()[(size_t)i].category;
        // LGN Pixel: its arp counts as a pattern, and everything but the basses plays in the lead register
        const bool pixel = p->getName() == "LGN Pixel";
        const int pat = pixel ? (juce::roundToInt(lp->p("arp")) > 0 ? 2 : 0) : lp->apvts.getParameter("patmode") ? juce::roundToInt(lp->p("patmode")) : 0;
        struct Ev { double t; int note; bool on; }; std::vector<Ev> ev;
        const bool high = pixel ? cat != "Bass" : (cat.startsWith("Lead") || cat == "Pluck" || cat == "Arp");
        if (pat == 2) for (int n : { 48, 52, 55 }) { ev.push_back({ 0, n, true }); ev.push_back({ 15.5 * beat, n, false }); }
        else if (pat > 0 || cat == "FX" || (lp->apvts.getParameter("aa") && lp->p("aa") > 300)) { ev.push_back({ 0, high ? 60 : 36, true }); ev.push_back({ 15.5 * beat, high ? 60 : 36, false }); }
        else { const int mel[] = { 0, 0, 3, 7, 5, 3, 0, -2 }; for (int r = 0; r < 2; r++) for (int k = 0; k < 8; k++) { const double t = (r * 8 + k) * beat; ev.push_back({ t, (high ? 60 : 36) + mel[k], true }); ev.push_back({ t + 0.75 * beat, (high ? 60 : 36) + mel[k], false }); } }
        std::sort(ev.begin(), ev.end(), [](const Ev& a, const Ev& b) { return a.t < b.t || (a.t == b.t && !a.on && b.on); });
        // measured before the output limiter, so the peak is the real one
        if (auto* lim = lp->apvts.getParameter("limiter"); lim && wavDir.isEmpty()) lim->setValueNotifyingHost(0.0f);
        p->setRateAndBufferSizeDetails(sr, B); TestHead head; p->setPlayHead(&head); p->prepareToPlay(sr, B);
        const int N = (int)(sr * 17 * beat);
        juce::AudioBuffer<float> buf(2, B), all(2, N); juce::MidiBuffer midi; size_t e = 0;
        lgn::Svf kw[2][2]; for (auto& c : kw) { c[0].set(lgn::Svf::highShelf, sr, 1681, 0.71, 4.0); c[1].set(lgn::Svf::highpass, sr, 38, 0.5); }
        std::vector<double> blocks; double acc = 0; int accN = 0; float peak = 0;
        for (int o = 0; o < N; o += B) {
            const int m = std::min(B, N - o); midi.clear();
            while (e < ev.size() && ev[e].t * sr < o + m) { const int off = std::max(0, (int)(ev[e].t * sr) - o); midi.addEvent(ev[e].on ? juce::MidiMessage::noteOn(1, ev[e].note, (juce::uint8)100) : juce::MidiMessage::noteOff(1, ev[e].note), off); e++; }
            juce::AudioBuffer<float> view(buf.getArrayOfWritePointers(), 2, m);
            p->processBlock(view, midi); head.ppq += m * bpm / 60.0 / sr;
            for (int c = 0; c < 2; c++) all.copyFrom(c, o, view, c, 0, m);
            for (int k = 0; k < m; k++) for (int c = 0; c < 2; c++) { const double x = view.getSample(c, k); peak = std::max(peak, (float)std::abs(x)); const double y = kw[c][1].process(kw[c][0].process(x)); acc += y * y; }
            accN += m; if (accN >= (int)(0.4 * sr)) { blocks.push_back(acc / accN); acc = 0; accN = 0; }
        }
        p->releaseResources(); p->setPlayHead(nullptr);
        if (wavDir.isNotEmpty()) {   // the render, through the limiter as a listener would hear it
            juce::File d(juce::File::getCurrentWorkingDirectory().getChildFile(wavDir)); d.createDirectory();
            for (int c = 0; c < 2; c++) for (int k = 0; k < N; k++) all.setSample(c, k, juce::jlimit(-0.944f, 0.944f, all.getSample(c, k)));
            auto wf = d.getChildFile(juce::String(i).paddedLeft('0', 3) + " " + (cat + " - " + lp->getProgramName(i)).replaceCharacters("/&", "-+") + ".wav"); wf.deleteFile();
            std::unique_ptr<juce::OutputStream> ws(wf.createOutputStream().release()); juce::WavAudioFormat wav;
            if (auto* w = wav.createWriterFor(ws.get(), sr, 2, 24, {}, 0)) { ws.release(); std::unique_ptr<juce::AudioFormatWriter> wr(w); wr->writeFromAudioSampleBuffer(all, 0, N); }
        }
        auto lufs = [](double ms) { return -0.691 + 10 * std::log10(ms + 1e-20); };
        double s1 = 0; int n1 = 0; for (double b : blocks) if (lufs(b) > -70) { s1 += b; n1++; }
        const double rel = n1 ? lufs(s1 / n1) - 10 : -70; double s2 = 0; int n2 = 0;
        for (double b : blocks) if (lufs(b) > -70 && lufs(b) > rel) { s2 += b; n2++; }
        const double L = n2 ? lufs(s2 / n2) : -100;
        os << cat << "/" << lp->getProgramName(i) << "\t" << juce::String(L, 2) << "\t" << juce::String(juce::Decibels::gainToDecibels(peak, -200.0f), 2) << "\t" << juce::String(lp->p("volume"), 1) << "\n";
    }
    return 0;
}

int bench(const juce::String& outFile) {
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    auto* lp = dynamic_cast<lgn::Processor*>(p.get());
    const double sr = 48000; const int B = 512, blocks = (int)(6 * sr / B);
    juce::File f(juce::File::getCurrentWorkingDirectory().getChildFile(outFile)); f.deleteFile();
    juce::FileOutputStream os(f);
    double total = 0, worst = 0; juce::String worstName;
    const int np = lp ? lp->getNumPrograms() : 1;
    for (int i = 0; i < np; i++) {
        double best = 1e9;
        for (int rep = 0; rep < 3; rep++) {
            if (lp) lp->setCurrentProgram(i);
            p->setRateAndBufferSizeDetails(sr, B);
            TestHead head; p->setPlayHead(&head);
            p->prepareToPlay(sr, B);
            Signal sig; KickTrack kick; ChordMidi cm; juce::AudioBuffer<float> buf(juce::jmax(2, p->getTotalNumInputChannels()), B); juce::MidiBuffer midi;
            double busy = 0;
            for (int k = 0; k < blocks; k++) {
                sig.fill(buf, B); if (buf.getNumChannels() > 2) kick.fill(buf, 2, B);
                midi.clear(); if (p->acceptsMidi()) cm.fill(midi, B);
                const auto t0 = std::chrono::steady_clock::now();
                p->processBlock(buf, midi);
                busy += std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
                head.ppq += B * 2.0 / sr;
                if (rep == 0) for (int n = 0; n < B; n++) for (int c = 0; c < 2; c++) os.writeFloat(buf.getSample(c, n));
            }
            p->releaseResources(); p->setPlayHead(nullptr);
            best = std::min(best, busy / (blocks * B / sr));
        }
        total += best;
        const juce::String nm = lp ? (lp->presets()[(size_t)i].category + " / " + lp->getProgramName(i)) : juce::String("default");
        if (best > worst) { worst = best; worstName = nm; }
        std::cout << "    " << nm.paddedRight(' ', 40) << juce::String(best * 100, 2).paddedLeft(' ', 6) << " %\n";
    }
    std::cout << "  " << p->getName() << ": average " << juce::String(total / np * 100, 2) << " %, worst " << juce::String(worst * 100, 2) << " % (" << worstName << ")\n";
    return 0;
}
}

// Runs the plugin with its editor open for a while, pumping the message loop (for background work such as
// LGN Chop's stem separation), then saves a snapshot.
int snapshotAfter(double seconds, const juce::String& dir) {
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    p->prepareToPlay(48000, 512);
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    juce::AudioBuffer<float> buf(juce::jmax(2, p->getTotalNumInputChannels(), p->getTotalNumOutputChannels()), 512); buf.clear(); juce::MidiBuffer midi;
    Signal sig; sig.sr = 48000;
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    while (juce::Time::getMillisecondCounterHiRes() - t0 < seconds * 1000) {
        sig.fill(buf, 512);   // the test music, so meters and displays show something real
        p->processBlock(buf, midi);
        juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
    }
    juce::File d(juce::File::getCurrentWorkingDirectory().getChildFile(dir)); d.createDirectory();
    const auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 2.0f);
    const auto f = d.getChildFile(p->getName().replace(" ", "-").toLowerCase() + "-after.png"); f.deleteFile();
    { juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os); }
    std::cout << "snapshot -> " << f.getFullPathName() << "\n";
    ed.reset(); p->releaseResources();
    return 0;
}

// LGN Chop driven like an Akai MPK mini (pads on notes 36-51, knobs on CC 70-77, Prog Change banks, pedal, joystick).
// Needs LGN_CHOP_TEST_SAMPLE so all 64 pads hold different chops.
int mpkTest() {
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    p->prepareToPlay(48000, 512);
    auto* tree = dynamic_cast<lgn::Processor*>(p.get());
    if (!tree || !tree->apvts.getParameter("padbank")) { std::cout << "  no MPK parameters\n"; return 1; }
    auto pump = [&](double ms) { const auto t0 = juce::Time::getMillisecondCounterHiRes(); while (juce::Time::getMillisecondCounterHiRes() - t0 < ms) juce::MessageManager::getInstance()->runDispatchLoopUntil(10); };
    auto param = [&](const char* id) { return tree->apvts.getParameter(id); };
    auto setP = [&](const char* id, float v) { auto* q = param(id); q->setValueNotifyingHost(q->convertTo0to1(v)); };
    auto getP = [&](const char* id) { auto* q = param(id); return q->convertFrom0to1(q->getValue()); };
    auto silence = [&] { juce::MidiBuffer m; m.addEvent(juce::MidiMessage::allSoundOff(1), 0); juce::AudioBuffer<float> b(2, 512); p->processBlock(b, m); };
    // render `blocks` blocks with these messages at the start; returns the left channel
    auto play = [&](std::vector<juce::MidiMessage> msgs, int blocks = 12) {
        std::vector<float> out; juce::AudioBuffer<float> b(2, 512);
        for (int k = 0; k < blocks; k++) { juce::MidiBuffer m; if (k == 0) for (auto& x : msgs) m.addEvent(x, 0); p->processBlock(b, m); out.insert(out.end(), b.getReadPointer(0), b.getReadPointer(0) + 512); }
        return out;
    };
    auto rms = [](const std::vector<float>& v, size_t a = 0, size_t n = 0) { if (!n) n = v.size() - a; double e = 0; for (size_t i = a; i < a + n && i < v.size(); i++) e += v[i] * v[i]; return std::sqrt(e / std::max<size_t>(1, n)); };
    auto diff = [](const std::vector<float>& a, const std::vector<float>& b) { double d = 0; for (size_t i = 0; i < std::min(a.size(), b.size()); i++) d += std::abs(a[i] - b[i]); return d / a.size(); };
    auto on = [](int n, float v = 0.8f) { return juce::MidiMessage::noteOn(10, n, v); };
    pump(2500);   // let the renderer build all 64 pads
    const auto a1 = play({ on(36) }); silence();
    check(rms(a1) > 1e-3, "MPK pad 1 plays A01");
    // bank B from the plugin's bank parameter
    setP("padbank", 1); const auto b1 = play({ on(36) }); silence();
    const auto n52 = play({ juce::MidiMessage::noteOn(1, 52, 0.8f) }); silence();
    check(diff(a1, b1) > 1e-4, "bank B: MPK pad 1 plays a different chop");
    check(diff(b1, n52) < 1e-6, "bank B: MPK pad 1 is pad B01 (same as its own note 52)");
    // Prog Change pad 3 -> bank C
    play({ juce::MidiMessage::programChange(10, 2) }, 1); pump(150);
    check(juce::roundToInt(getP("padbank")) == 2, "Prog Change 3 picks bank C");
    setP("padbank", 0);
    // knobs edit the pad last hit: hit MPK pad 2 (A02), turn K3 (Tune, CC 72) 8 clicks
    play({ on(37) }, 1); silence(); pump(150);
    play({ juce::MidiMessage::controllerEvent(1, 72, 60) }, 1);
    play({ juce::MidiMessage::controllerEvent(1, 72, 68) }, 1); pump(150);
    check(std::abs(getP("p2tune") - 2.0f) < 0.01f, "K3 turns A02's Tune up 2 semitones (got " + juce::String(getP("p2tune")) + ")");
    check(std::abs(getP("p1tune")) < 0.01f, "K3 leaves A01 alone");
    // K4 Level on the same pad, down 6 clicks = -3 dB
    play({ juce::MidiMessage::controllerEvent(1, 73, 40) }, 1);
    play({ juce::MidiMessage::controllerEvent(1, 73, 34) }, 1); pump(150);
    check(std::abs(getP("p2level") + 3.0f) < 0.05f, "K4 turns A02's Level down 3 dB (got " + juce::String(getP("p2level")) + ")");
    // a knob already at its end keeps going
    play({ juce::MidiMessage::controllerEvent(1, 72, 127) }, 1); play({ juce::MidiMessage::controllerEvent(1, 72, 127) }, 1); pump(150);
    check(getP("p2tune") > 2.01f, "K3 pinned at 127 still turns");
    setP("p2tune", 0); setP("p2level", 0);
    // 16 Levels: pads play one pad at 16 pitches
    setP("keyspad", 1); setP("padbank", 4); pump(100);
    const auto lv1 = play({ on(36) }); silence();
    const auto lv13 = play({ on(48) }); silence();
    check(diff(lv1, a1) < 1e-6, "16 Levels: pad 1 is A01 at its own pitch");
    check(rms(lv13) > 1e-3 && diff(lv13, a1) > 1e-4, "16 Levels: pad 13 plays A01 an octave up");
    setP("padbank", 0);
    // sustain pedal holds a Note On pad after its note ends
    setP("p1mode", 2); setP("p1sustain", 100); pump(100);   // Loop, so the short test chop keeps going while held
    const auto held = play({ on(36), juce::MidiMessage::controllerEvent(10, 64, 127), juce::MidiMessage::noteOff(10, 36) }, 20);
    check(rms(held, 512 * 16, 512 * 4) > 1e-3, "pedal down: the pad keeps sounding after note off");
    const auto lifted = play({ juce::MidiMessage::controllerEvent(10, 64, 0) }, 30);
    check(rms(lifted, 512 * 26, 512 * 4) < 1e-4, "pedal up: it releases");
    silence(); setP("p1mode", 0);
    // joystick bend changes the pitch
    const auto bent = play({ juce::MidiMessage::pitchWheel(1, 16383), on(36) }); play({ juce::MidiMessage::pitchWheel(1, 8192) }, 1); silence();
    check(diff(bent, a1) > 1e-4, "joystick bends the pad");
    // MPK off: notes go by each pad's Note again
    setP("mpk", 0); setP("padbank", 1); pump(50);
    const auto off = play({ on(36) }); silence();
    check(diff(off, a1) < 1e-6, "MPK off: note 36 plays A01 whatever the bank");
    setP("mpk", 1); setP("padbank", 0);
    // the MPK setup survives saving
    juce::MemoryBlock st; p->getStateInformation(st);
    { const std::string raw((const char*)st.getData(), st.getSize()); check(raw.find("mpkNotes") != std::string::npos && raw.find("mpkKnobs") != std::string::npos, "state saves the MPK setup"); }
    std::cout << (failures ? "MPK: FAIL" : "MPK: PASS") << "\n";
    return failures ? 1 : 0;
}

// LGN Strike's Split: play a 2-bar loop twice under a moving transport, open the Split tab, click "Drag all sounds"
// (a click saves the files), then check one WAV + one MIDI file per drum with the right notes.
struct SplitHead : juce::AudioPlayHead {
    double ppq = 0, bpm = 90; bool playing = false;
    juce::Optional<PositionInfo> getPosition() const override {
        PositionInfo p; p.setIsPlaying(playing); p.setPpqPosition(ppq); p.setBpm(bpm); p.setTimeSignature(TimeSignature{ 4, 4 }); return p; }
};
int splitTest(const juce::String& dir) {
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    if (!p->getName().contains("Strike")) { std::cout << "  not Strike\n"; return 1; }
    const double sr = 48000; const int bs = 512; p->setRateAndBufferSizeDetails(sr, bs); p->prepareToPlay(sr, bs);
    SplitHead head; p->setPlayHead(&head);
    auto pump = [&](double ms) { const auto t0 = juce::Time::getMillisecondCounterHiRes(); while (juce::Time::getMillisecondCounterHiRes() - t0 < ms) juce::MessageManager::getInstance()->runDispatchLoopUntil(10); };
    // kick 36, snare 38, closed hat 42 (eighths), a boom bap 2-bar loop
    std::vector<std::pair<double, int>> loop = { { 0, 36 }, { 2.5, 36 }, { 4, 36 }, { 6.75, 36 }, { 1, 38 }, { 3, 38 }, { 5, 38 }, { 7, 38 } };
    for (int k = 0; k < 16; k++) loop.push_back({ k * 0.5, 42 });
    const double blk = bs / sr * head.bpm / 60;
    juce::AudioBuffer<float> buf(2, bs);
    head.playing = true;
    for (int pass = 0; pass < 3; pass++)
        for (double b = 0; b < 8 - 1e-9; b += blk) {
            head.ppq = b; juce::MidiBuffer m;
            for (auto& [t, n] : loop) if (t >= b && t < b + blk) m.addEvent(juce::MidiMessage::noteOn(10, n, pass == 1 && n == 38 ? 0.6f : 0.9f), juce::jlimit(0, bs - 1, (int)((t - b) / blk * bs)));
            p->processBlock(buf, m);
            if (pass == 2 && b > 2) break;   // the third pass is cut short by Stop
        }
    head.playing = false; { juce::MidiBuffer m; p->processBlock(buf, m); }
    std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
    pump(200);
    std::function<juce::Component*(juce::Component*)> findSplit = [&](juce::Component* c) -> juce::Component* {
        if (auto* b = dynamic_cast<juce::TextButton*>(c)) if (b->getButtonText() == "Split") return b;
        for (auto* ch : c->getChildren()) if (auto* r = findSplit(ch)) return r; return nullptr; };
    auto* tab = dynamic_cast<juce::TextButton*>(findSplit(ed.get()));
    check(tab != nullptr, "Split tab is there");
    if (!tab) return 1;
    tab->triggerClick(); pump(300);
    juce::File d(juce::File::getCurrentWorkingDirectory().getChildFile(dir)); d.createDirectory();
    { const auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 2.0f); const auto f = d.getChildFile("lgn-strike-split.png"); f.deleteFile();
      juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os); std::cout << "snapshot -> " << f.getFullPathName() << "\n"; }
    // click "Drag all sounds"
    std::function<juce::Component*(juce::Component*)> findAll = [&](juce::Component* c) -> juce::Component* {
        if (auto* t = dynamic_cast<juce::SettableTooltipClient*>(c)) if (t->getTooltip().contains("one channel per drum")) return c;
        for (auto* ch : c->getChildren()) if (auto* r = findAll(ch)) return r; return nullptr; };
    auto* all = findAll(ed.get()); check(all != nullptr, "Drag all sounds chip is there");
    if (!all) return 1;
    const auto saveRoot = juce::File::getSpecialLocation(juce::File::userMusicDirectory).getChildFile("LGN Strike Split");
    saveRoot.deleteRecursively();
    auto src = juce::Desktop::getInstance().getMainMouseSource();
    const auto now = juce::Time::getCurrentTime(); const juce::Point<float> at(10, 10);
    juce::MouseEvent e(src, at, {}, 0, 0, 0, 0, 0, all, all, now, at, now, 1, false);
    all->mouseUp(e); pump(100);
    auto saved = saveRoot.findChildFiles(juce::File::findDirectories, false);
    check(saved.size() == 1, "a click saved a folder");
    if (saved.isEmpty()) return 1;
    const auto wavs = saved[0].findChildFiles(juce::File::findFiles, false, "*.wav"), mids = saved[0].findChildFiles(juce::File::findFiles, false, "*.mid");
    check(wavs.size() == 3 && mids.size() == 3, "one WAV and one MIDI file per drum (" + juce::String(wavs.size()) + " + " + juce::String(mids.size()) + ")");
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    for (auto& w : wavs) {
        std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(w));
        float lo = 0, hi = 0, l2 = 0, h2 = 0; if (r) r->readMaxLevels(0, r->lengthInSamples, lo, hi, l2, h2);
        const double secs = r ? r->lengthInSamples / r->sampleRate : 0, pk = std::max(std::abs(lo), hi);
        std::cout << "    " << w.getFileName() << "  " << juce::String(secs, 3) << " s  peak " << juce::String(juce::Decibels::gainToDecibels(pk), 1) << " dB\n";
        check(r && r->bitsPerSample == 24 && secs > 0.03 && secs < 9 && pk > 0.05 && pk < 1.0, w.getFileName() + " is a real one-shot");
    }
    for (auto& f : mids) {
        juce::FileInputStream in2(f); juce::MidiFile raw; raw.readFrom(in2);
        std::vector<double> beats; std::vector<int> vels; std::set<int> pitches;
        for (int t = 0; t < raw.getNumTracks(); t++) for (auto* ev : *raw.getTrack(t)) if (ev->message.isNoteOn()) { beats.push_back(ev->message.getTimeStamp() / raw.getTimeFormat()); vels.push_back(ev->message.getVelocity()); pitches.insert(ev->message.getNoteNumber()); }
        juce::String line; for (auto b : beats) line << juce::String(b, 2) << " ";
        std::cout << "    " << f.getFileName() << "  " << line << "\n";
        const int note = f.getFileName().startsWith("1 ") ? 36 : f.getFileName().startsWith("2 ") ? 38 : 42;
        std::vector<double> want; std::vector<int> wantVel; for (auto& [t, n] : loop) if (n == note) { want.push_back(t); wantVel.push_back(n == 38 ? 76 : 114); }
        std::sort(want.begin(), want.end());
        bool ok = beats.size() == want.size() && pitches == std::set<int>{ 60 };
        for (size_t i = 0; ok && i < want.size(); i++) ok = std::abs(beats[i] - want[i]) < 0.02 && std::abs(vels[i] - wantVel[i]) <= 1;
        check(ok, f.getFileName() + " holds that drum's hits from the last full pass, on C5");
    }
    saveRoot.deleteRecursively();
    ed.reset(); p->setPlayHead(nullptr); p->releaseResources();
    std::cout << (failures ? "Split: FAIL" : "Split: PASS") << "\n";
    return failures ? 1 : 0;
}

// Writes the plugin's parameters (id, name, kind, range, default, choices, unit) and every factory preset as
// plain values to a JSON file. The MPC port (suite/mpc) is generated from this, so ids, ranges and presets match.
int mpcDump(const char* path) {
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    auto* lp = dynamic_cast<lgn::Processor*>(p.get());
    juce::Array<juce::var> params;
    std::vector<juce::RangedAudioParameter*> ranged;
    for (auto* prm : p->getParameters()) {
        auto* r = dynamic_cast<juce::RangedAudioParameter*>(prm);
        auto* wid = dynamic_cast<juce::AudioProcessorParameterWithID*>(prm);
        if (r == nullptr || wid == nullptr) continue;
        ranged.push_back(r);
        auto* o = new juce::DynamicObject();
        o->setProperty("id", wid->paramID);
        o->setProperty("name", prm->getName(100));
        o->setProperty("unit", prm->getLabel());
        const auto& rg = r->getNormalisableRange();
        o->setProperty("min", rg.start); o->setProperty("max", rg.end); o->setProperty("interval", rg.interval);
        o->setProperty("def", r->convertFrom0to1(r->getDefaultValue()));
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*>(prm)) {
            o->setProperty("kind", "choice");
            juce::Array<juce::var> ch; for (auto& s : c->choices) ch.add(s); o->setProperty("choices", ch);
        } else if (dynamic_cast<juce::AudioParameterBool*>(prm)) {
            o->setProperty("kind", "bool");
        } else if (dynamic_cast<juce::AudioParameterInt*>(prm)) {
            o->setProperty("kind", "int");
        } else {
            o->setProperty("kind", "float");
            // how the range is mapped: linear, log (lo * (hi/lo)^t) or a JUCE skew
            const double lo = rg.start, hi = rg.end, mid = rg.convertFrom0to1(0.5f);
            if (lo > 0 && std::abs(mid - std::sqrt(lo * hi)) < 1e-3 * hi && std::abs(rg.skew - 1.0f) < 1e-6) o->setProperty("map", "log");
            else o->setProperty("skew", rg.skew);
            // value text at a few points, so the port can check its formatting
            juce::Array<juce::var> txt;
            for (float t : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f }) txt.add(prm->getText(t, 40));
            o->setProperty("text", txt);
            o->setProperty("textCustom", prm->getText(0.37f, 40) != juce::String());
        }
        params.add(juce::var(o));
    }
    juce::Array<juce::var> presets;
    if (lp != nullptr) {
        for (int i = 0; i < lp->getNumPrograms(); i++) {
            lp->setCurrentProgram(i);
            auto* o = new juce::DynamicObject();
            o->setProperty("category", lp->presets()[(size_t)i].category);
            o->setProperty("name", lp->getProgramName(i));
            juce::Array<juce::var> v; for (auto* r : ranged) v.add(r->convertFrom0to1(r->getValue()));
            o->setProperty("values", v);
            presets.add(juce::var(o));
        }
    }
    auto* root = new juce::DynamicObject();
    root->setProperty("name", p->getName());
    root->setProperty("params", params);
    root->setProperty("presets", presets);
    juce::File(juce::File::getCurrentWorkingDirectory().getChildFile(path)).replaceWithText(juce::JSON::toString(juce::var(root)));
    std::cout << p->getName() << ": " << params.size() << " parameters, " << presets.size() << " presets -> " << path << "\n";
    return 0;
}

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI init;
    if (argc > 2 && juce::String(argv[1]) == "--mpcdump") return mpcDump(argv[2]);
    if (argc > 2 && juce::String(argv[1]) == "--bench") return bench(argv[2]);
    if (argc > 2 && juce::String(argv[1]) == "--demos") return demos(argv[2]);
    if (argc > 2 && juce::String(argv[1]) == "--clicks") return clickTest(argv[2], argc > 3 ? juce::String(argv[3]) : juce::String());
    if (argc > 3 && juce::String(argv[1]) == "--drums") return drumDemos(argv[2], argv[3]);
    if (argc > 3 && juce::String(argv[1]) == "--after") return snapshotAfter(juce::String(argv[2]).getDoubleValue(), argv[3]);
    if (argc > 1 && juce::String(argv[1]) == "--mpk") return mpkTest();
    if (argc > 2 && juce::String(argv[1]) == "--split") return splitTest(argv[2]);
    if (argc > 2 && juce::String(argv[1]) == "--levels") return levels(argv[2], argc > 3 ? juce::String(argv[3]) : juce::String());
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    const juce::String name = p->getName();
    std::cout << name << ": " << p->getParameters().size() << " parameters\n";

    // normal playback at several rates and block sizes
    float peak = 0; double cpu = 0;
    for (double sr : { 44100.0, 48000.0, 96000.0 }) {
        cpu = juce::jmax(cpu, run(*p, sr, 2, [] { return 256; }, 3.0, false, peak));
        juce::Random r(sr); run(*p, sr, 2, [&r] { return 1 + r.nextInt(900); }, 2.0, false, peak);
    }
    run(*p, 48000, 1, [] { return 128; }, 1.5, false, peak);
    // what some hosts do: 192 kHz, and blocks of a single sample or two (render and freeze passes, some ASIO drivers)
    run(*p, 192000, 2, [] { return 512; }, 1.0, false, peak);
    { juce::Random r(5); run(*p, 44100, 2, [&r] { return 1 + r.nextInt(3); }, 0.4, false, peak); }
    std::cout << "  defaults: peak " << juce::Decibels::gainToDecibels(peak) << " dBFS, cpu " << cpu * 100 << "% of one core, latency " << p->getLatencySamples() << " samples\n";

    // parameter fuzz and extremes
    float fp = 0;
    run(*p, 48000, 2, [] { return 128; }, 6.0, true, fp);
    setAll(*p, 0.0f); run(*p, 48000, 2, [] { return 333; }, 1.5, false, fp = 0);
    setAll(*p, 1.0f); { float x = 0; juce::AudioProcessor::BusesLayout lay; (void)lay; run(*p, 48000, 2, [] { return 64; }, 1.5, true, x); }
    setDefaults(*p);
    std::cout << "  fuzz/extremes: ok\n";

    // state round trip
    {
        juce::Random r(11);
        for (auto* prm : p->getParameters()) prm->setValueNotifyingHost(r.nextFloat());
        juce::MemoryBlock mb; p->getStateInformation(mb);
        std::unique_ptr<juce::AudioProcessor> q(createPluginFilter());
        q->setStateInformation(mb.getData(), (int)mb.getSize());
        int diff = 0;
        for (int i = 0; i < p->getParameters().size(); i++)
            if (p->getParameters()[i]->getCurrentValueAsText() != q->getParameters()[i]->getCurrentValueAsText()) {
                diff++;
                std::cout << "    " << p->getParameters()[i]->getName(40) << ": " << p->getParameters()[i]->getCurrentValueAsText() << " vs " << q->getParameters()[i]->getCurrentValueAsText() << "\n";
            }
        check(diff == 0, juce::String(diff) + " parameters differ after state restore");
        setDefaults(*p);
    }

    // factory presets: each loads, plays clean, keeps a sane level, and survives a state round trip
    if (auto* lp = dynamic_cast<lgn::Processor*>(p.get())) {
        const int np = lp->getNumPrograms();
        check(np > 1, "has factory presets");
        for (int i = 0; i < np; i++) {
            for (auto& [pid, pv] : lp->presets()[(size_t)i].values) check(lp->apvts.getParameter(pid) != nullptr, "preset " + lp->getProgramName(i) + " uses a real parameter: " + pid);
            lp->setCurrentProgram(i);
            check(lp->getCurrentProgram() == i && !lp->presetModified(), "preset " + juce::String(i) + " loads clean");
            float pk = 0;
            run(*lp, 48000, 2, [] { return 512; }, 2.0, false, pk);
            // loudness change: RMS out vs in over 3 s of the test signal (after a 1 s settle)
            double si = 0, so = 0;
            {
                lp->prepareToPlay(48000, 512); Signal sg; KickTrack kt; ChordMidi cm; TestHead head; lp->setPlayHead(&head);
                juce::AudioBuffer<float> b(juce::jmax(2, lp->getTotalNumInputChannels()), 512); juce::MidiBuffer m;
                for (int k = 0; k < 375; k++) {
                    sg.fill(b, 512); if (b.getNumChannels() > 2) kt.fill(b, 2, 512); head.ppq += 512 * 2.0 / 48000;
                    m.clear(); if (lp->acceptsMidi()) cm.fill(m, 512);
                    const double ei = b.getRMSLevel(0, 0, 512); lp->processBlock(b, m); const double eo = b.getRMSLevel(0, 0, 512);
                    if (k >= 94) { si += ei * ei; so += eo * eo; }
                }
                lp->releaseResources(); lp->setPlayHead(nullptr);
            }
            const double db = juce::Decibels::gainToDecibels(pk, -200.0f), gain = 10 * std::log10((so + 1e-20) / (si + 1e-20));
            std::cout << "    " << juce::String(i).paddedLeft(' ', 2) << "  " << (lp->presets()[(size_t)i].category + " / " + lp->getProgramName(i)).paddedRight(' ', 38) << " peak " << juce::String(db, 1) << " dBFS  loudness " << (gain >= 0 ? "+" : "") << juce::String(gain, 1) << " dB\n";
            check(db < 12.0 && db > -40.0, "preset level sane: " + lp->getProgramName(i));
            juce::MemoryBlock mb; lp->getStateInformation(mb);
            std::unique_ptr<juce::AudioProcessor> q(createPluginFilter()); q->setStateInformation(mb.getData(), (int)mb.getSize());
            check(q->getCurrentProgram() == i, "preset index restored");
        }
        lp->setCurrentProgram(0);
    }

    // editor: render while audio plays (with a running transport) so meters and displays show something real
    {
        const juce::File dir(juce::File::getCurrentWorkingDirectory().getChildFile(argc > 1 ? argv[1] : "snapshots"));
        dir.createDirectory();
        auto lay = p->getBusesLayout();
        if (!lay.inputBuses.isEmpty()) lay.inputBuses.getReference(0) = juce::AudioChannelSet::stereo();
        lay.outputBuses.getReference(0) = juce::AudioChannelSet::stereo();
        p->setBusesLayout(lay);
        using Settings = std::vector<std::pair<const char*, float>>;
        // a few settings per plugin so the snapshot shows the plugin doing something; some plugins get two shots
        static const std::map<juce::String, std::vector<std::pair<juce::String, Settings>>> demo = {
            { "LGN EQ", { { "", { { "lc_on", 1 }, { "lc_freq", 35 }, { "ls_gain", 3 }, { "ls_freq", 90 }, { "b1_gain", -4.5f }, { "b1_freq", 320 }, { "b1_q", 1.6f },
                          { "b2_gain", 2.5f }, { "b2_freq", 2400 }, { "b3_gain", -3 }, { "b3_freq", 5200 }, { "b3_q", 4 }, { "hs_gain", 4 }, { "hs_freq", 11000 } } } } },
            { "LGN Compressor", { { "", { { "thresh", -26 }, { "ratio", 4 }, { "attack", 8 }, { "release", 90 }, { "style", 1 } } } } },
            { "LGN De-Esser", { { "", { { "thresh", -40 }, { "freq", 5500 } } } } },
            { "LGN Saturator", { { "", { { "mode", 1 }, { "drive", 15 }, { "tone", 0.2f } } } } },
            { "LGN Reverb", { { "", { { "decay", 3.2f }, { "predelay", 35 }, { "mix", 30 } } } } },
            { "LGN Delay", { { "", { { "feedback", 55 }, { "mix", 30 } } } } },
            { "LGN Limiter", { { "", { { "input", 9 }, { "ceiling", -0.5f } } } } },
            { "LGN Gravity", { { "", { { "key", 9 }, { "scale", 1 }, { "pull", 85 } } } } },
            { "LGN Fret", { { "", { { "pickup", 1 }, { "pupos", 40 }, { "amp", 1 }, { "cab", 1 }, { "body", 0 }, { "chorus", 25 }, { "vmix", 22 } } } } },
            { "LGN Distance", { { "", { { "distance", 0.62f }, { "angle", 35 }, { "space", 3 } } } } },
            { "LGN Era", { { "", { { "era", 4 }, { "age", 100 } } } } },
            { "LGN Swing", { { "", { { "swing", 64 }, { "s5", 10 }, { "s13", 10 } } } } },
            { "LGN Mood", { { "", { { "key", 0 }, { "flip", 0 } } } } },
            { "LGN Strike", { { "", { } } } },
            { "LGN Haze", { { "", { { "o1voices", 3 }, { "o1detune", 25 }, { "sublevel", 40 }, { "res", 40 } } },
                            { "-pattern", { { "patmode", 3 }, { "s3pitch", 12 }, { "s3acc", 1 }, { "s5on", 0 }, { "s7pitch", 7 }, { "s7slide", 1 }, { "s10pitch", -5 }, { "s12acc", 1 }, { "s14pitch", 10 } } } } },
            { "LGN Flipside", { { "", { { "time", 30 }, { "vol", 0 } } } } },
            { "LGN Duck", { { "-tempo", { { "mode", 0 }, { "rate", 2 }, { "amount", 80 }, { "release", 55 } } },
                            { "-kick", { { "mode", 1 }, { "amount", 85 }, { "release", 30 } } } } } };
        std::vector<std::pair<juce::String, Settings>> shots{ { "", {} } };
        if (auto it = demo.find(name); it != demo.end()) shots = it->second;
        for (auto& [suffix, settings] : shots) {
            setDefaults(*p);
            for (auto& [id, v] : settings)
                for (auto* prm : p->getParameters())
                    if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(prm); r && r->getParameterID() == id) r->setValueNotifyingHost(r->convertTo0to1(v));
            TestHead head; p->setPlayHead(&head);
            p->prepareToPlay(48000, 512);
            std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
            check(ed != nullptr, "editor");
            Signal sig; KickTrack kick; ChordMidi cm; juce::AudioBuffer<float> buf(juce::jmax(2, p->getTotalNumInputChannels()), 512); juce::MidiBuffer midi;
            for (int k = 0; k < 280; k++) {
                sig.fill(buf, 512, 0.35f); if (buf.getNumChannels() > 2) kick.fill(buf, 2, 512);
                midi.clear(); if (p->acceptsMidi()) cm.fill(midi, 512);
                p->processBlock(buf, midi); head.ppq += 512 * 2.0 / 48000;
                if (k % 3 == 0) { juce::Thread::sleep(3); juce::Timer::callPendingTimersSynchronously(); }
            }
            if (name == "LGN Gagaku") {   // hold the kotsu chord so the shot shows lit pipes
                midi.clear(); midi.addEvent(juce::MidiMessage::allNotesOff(1), 0); midi.addEvent(juce::MidiMessage::noteOn(1, 36, (juce::uint8)100), 1);
                for (int k = 0; k < 20; k++) { p->processBlock(buf, midi); midi.clear(); }
                // and each flute: switch instrument, hold a note, check it sounds, snapshot the flute stage
                auto findParam = [](juce::AudioProcessor& proc, const juce::String& nm) -> juce::AudioProcessorParameter* {
                    for (auto* q : proc.getParameters()) if (q->getName(64) == nm) return q;
                    return nullptr;
                };
                for (int inst : { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }) {
                    if (auto* prm = dynamic_cast<juce::RangedAudioParameter*>(findParam(*p, "Instrument"))) prm->setValueNotifyingHost(prm->convertTo0to1((float)inst));
                    midi.clear(); p->processBlock(buf, midi);
                    midi.addEvent(juce::MidiMessage::noteOn(1, inst == 1 ? 86 : inst == 2 ? 90 : inst == 3 ? 71 : inst == 4 ? 69 : inst == 5 ? 62 : inst == 6 ? 71 : inst == 7 ? 52 : inst == 8 ? 60 : 36, (juce::uint8)100), 0);
                    float pk = 0;
                    for (int k = 0; k < 60; k++) { p->processBlock(buf, midi); midi.clear(); if (k > 20) pk = juce::jmax(pk, buf.getMagnitude(0, buf.getNumSamples())); }
                    for (int w = 0; w < 3; w++) { juce::Thread::sleep(40); juce::Timer::callPendingTimersSynchronously(); }
                    if (!(pk > 0.02f && pk < 1.0f)) { std::cout << "  FAIL flute " << inst << " level " << pk << "\n"; failures++; }
                    else std::cout << "  flute " << inst << " sounds, peak " << juce::Decibels::gainToDecibels(pk) << " dBFS\n";
                    const auto shot = ed->createComponentSnapshot(ed->getLocalBounds(), true, 2.0f);
                    const auto ff = dir.getChildFile(juce::String("lgn-gagaku-") + (inst == 1 ? "ryuteki" : inst == 2 ? "komabue" : inst == 3 ? "hichiriki" : inst == 4 ? "shakuhachi" : inst == 5 ? "koto" : inst == 6 ? "gakuso" : inst == 7 ? "biwa" : inst == 8 ? "shamisen" : inst == 9 ? "drums" : inst == 10 ? "taiko" : "temple") + ".png"); ff.deleteFile();
                    { juce::FileOutputStream os(ff); juce::PNGImageFormat().writeImageToStream(shot, os); }
                    midi.addEvent(juce::MidiMessage::allNotesOff(1), 0); p->processBlock(buf, midi); midi.clear();
                }
                if (auto* prm = dynamic_cast<juce::RangedAudioParameter*>(findParam(*p, "Instrument"))) prm->setValueNotifyingHost(0);
                midi.addEvent(juce::MidiMessage::noteOn(1, 36, (juce::uint8)100), 1);
                for (int k = 0; k < 20; k++) { p->processBlock(buf, midi); midi.clear(); }
            }
            juce::Thread::sleep(40); juce::Timer::callPendingTimersSynchronously();
            const auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 2.0f);
            const auto f = dir.getChildFile(name.replace(" ", "-").toLowerCase() + suffix + ".png"); f.deleteFile();
            { juce::FileOutputStream os(f); juce::PNGImageFormat().writeImageToStream(img, os); }
            std::cout << "  editor " << ed->getWidth() << "x" << ed->getHeight() << " -> " << f.getFullPathName() << "\n";
            ed->setSize(ed->getWidth() * 3 / 2, ed->getHeight() * 3 / 2);
            juce::Timer::callPendingTimersSynchronously();
            ed.reset();
            p->releaseResources(); p->setPlayHead(nullptr);
        }
    }
    std::cout << (failures ? "FAILED " : "PASS ") << name << " (" << failures << " failures)\n";
    return failures ? 1 : 0;
}
