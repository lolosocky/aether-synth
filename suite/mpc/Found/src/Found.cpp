// LGN Found for the MPC: 100 real-world recordings (doors, coins, rain, whales, sirens, machines, kitchens) on
// standalone MPC hardware. Every recording is public domain or CC0. Kit mode puts one sound on every key (sound 1
// on note 24); Melodic mode plays the chosen sound across the keyboard (note 60 plays it at its own pitch).
// Voices: suite/found/FoundVoice.h (shared with the desktop plugin). Samples: Content/LGN Found.lgnpk, read once
// on a worker thread and shared by every instance; until then the plugin is silent.
#include "../../common/lgn_mpc.h"
#include "../../../found/FoundVoice.h"
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <thread>

namespace {
#include "Params.inc"
using namespace lgn;
constexpr int kFirstKey = 24, kRootKey = 60;

class FoundLib {
public:
    static FoundLib& get() { static FoundLib l; return l; }
    void retain() { std::lock_guard<std::mutex> g(m); if (users++ == 0) { ready = false; quit = false; worker = std::thread([this] { load(); }); } }
    void release() {
        std::lock_guard<std::mutex> g(m);
        if (users > 0 && --users == 0) { quit = true; if (worker.joinable()) worker.join(); ready = false; sounds.clear(); sounds.shrink_to_fit(); }
    }
    ~FoundLib() { quit = true; if (worker.joinable()) worker.join(); }
    bool isReady() const { return ready.load(std::memory_order_acquire); }
    int count() const { return isReady() ? (int)sounds.size() : 0; }
    const Sound* sound(int i) const { return isReady() && i >= 0 && i < (int)sounds.size() ? &sounds[(size_t)i] : nullptr; }
private:
    template <typename T> static bool rd(FILE* f, T& v) { return std::fread(&v, sizeof(T), 1, f) == 1; }
    void load() {
        const std::string path = ::mpc::contentPath("LGN Found.lgnpk");
        FILE* f = std::fopen(path.c_str(), "rb");
        if (!f) { ::mpc::log("LGN Found: samples not found at %s", path.c_str()); return; }
        char magic[8]; uint32_t version = 0, nn = 0, nz = 0;
        std::vector<Sound> out;
        if (std::fread(magic, 1, 8, f) == 8 && std::memcmp(magic, "LGNMPCPK", 8) == 0 && rd(f, version) && rd(f, nn) && rd(f, nz)) {
            std::vector<std::string> names;
            bool ok = true;
            for (uint32_t i = 0; i < nn && ok; i++) { uint16_t len = 0; ok = rd(f, len); std::string s(len, '\0'); if (ok && len) ok = std::fread(&s[0], 1, len, f) == len; names.push_back(s); }
            struct Z { uint16_t inst; uint8_t kind, ch; float sr; int32_t ls, le; uint32_t frames; uint64_t off; };
            std::vector<Z> zs;
            for (uint32_t i = 0; i < nz && ok; i++) {
                uint16_t inst, art; int16_t note; uint8_t layer, layers, rr, kind, ch, pad; float root, sr; int32_t ls, le, body; uint32_t frames, res; uint64_t off;
                ok = rd(f, inst) && rd(f, art) && rd(f, note) && rd(f, layer) && rd(f, layers) && rd(f, rr) && rd(f, kind) && rd(f, ch) && rd(f, pad)
                     && rd(f, root) && rd(f, sr) && rd(f, ls) && rd(f, le) && rd(f, body) && rd(f, frames) && rd(f, off) && rd(f, res);
                if (ok) zs.push_back({ inst, kind, ch, sr, ls, le, frames, off });
            }
            std::vector<int16_t> buf;
            for (auto& z : zs) {
                if (quit) break;
                Sound s;
                s.name = z.inst < names.size() ? names[z.inst] : std::string();
                s.loop = z.kind == 0; s.loopStart = z.ls; s.loopEnd = z.le; s.sr = z.sr;
                const int len = (int)z.frames; const int ch = z.ch == 1 ? 1 : 2;
                buf.resize((size_t)len * (size_t)ch);
                if (std::fseek(f, (long)z.off, SEEK_SET) == 0 && std::fread(buf.data(), sizeof(int16_t), buf.size(), f) == buf.size()) {
                    s.len = len; s.L.resize((size_t)len); s.R.resize((size_t)len);
                    for (int i = 0; i < len; i++) { s.L[(size_t)i] = buf[(size_t)(i * ch)]; s.R[(size_t)i] = buf[(size_t)(i * ch + ch - 1)]; }
                    if (!s.loop || s.loopEnd <= s.loopStart + 64 || s.loopEnd > len) { s.loopStart = 0; s.loopEnd = len; }
                }
                out.push_back(std::move(s));
            }
        }
        std::fclose(f);
        if (quit) return;
        sounds = std::move(out);
        ready.store(!sounds.empty(), std::memory_order_release);
    }
    std::mutex m; int users = 0; std::thread worker;
    std::atomic<bool> ready{ false }, quit{ false };
    std::vector<Sound> sounds;
};
} // namespace

class LgnFound : public lgnmpc::Base {
public:
    static ::mpc::PluginInfo info() {
        ::mpc::PluginInfo i;
        i.name = "LGN Found"; i.vendor = "LGN"; i.uniqueId = MPC_FOURCC('L', 'g', 'F', 'd');
        i.version = 1000; i.isInstrument = true; i.numInputs = 0; i.numOutputs = 2;
        i.tailSamples = 44100 * 5;
        return i;
    }
    LgnFound() : Base(info(), kParamDefs, kNumParamDefs) {
        FoundLib::get().retain();
        if (std::getenv("LGN_SAMPLER_SYNC")) while (!FoundLib::get().isReady()) std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    ~LgnFound() override { for (auto& v : voices) v.kill(); FoundLib::get().release(); }
    void prepare(double sr, int) override { rate = sr; for (auto& v : voices) v.kill(); }
    void reset() override { Base::reset(); for (auto& v : voices) v.kill(); }

    void process(::mpc::ProcessContext& ctx) override {
        const int n = ctx.numFrames;
        auto& lib = FoundLib::get();
        if (changed()) {
            ps.start = p("start") / 100.0f; ps.length = p("length") / 100.0f;
            ps.attack = p("attack") / 1000.0f; ps.release = p("release") / 1000.0f;
            ps.reverse = p("reverse") > 0.5f; ps.gate = p("gate") > 0.5f;
            ps.tone = p("tone") / 100.0f; ps.crush = p("crush") / 100.0f;
        }
        lgnmpc::renderWithMidi(ctx, [&](const ::mpc::MidiEvent& e) {
            if (e.isNoteOn() && lib.isReady()) {
                const int k = e.note();
                const float vs = p("velsens") / 100.0f, vel = 1.0f - vs + vs * (e.velocity() / 127.0f);
                if (p("mode") < 0.5f) { const int s = k - kFirstKey; if (s >= 0 && s < lib.count()) trigger(s, vel, 0.0, k); }
                else { const int s = juce::jlimit(0, lib.count() - 1, (int)p("sound") - 1); trigger(s, vel, (double)(k - kRootKey), k); }
            } else if (e.isNoteOff()) {
                for (auto& v : voices) if (v.active && v.key == e.note() && v.held) v.release(ps);
            } else if (e.isAllNotesOff()) {
                for (auto& v : voices) if (v.active) v.quick();
            }
        }, [&](float* L, float* R, int len) { for (auto& v : voices) if (v.active) v.render(L, R, len, ps, rate); });
        const float g = std::pow(10.0f, p("volume") / 20.0f);
        for (int c = 0; c < 2; c++) for (int i = 0; i < n; i++) ctx.outputs[c][i] *= g;
        cleanOutput(ctx);
    }
private:
    void trigger(int s, float vel, double keySemis, int voiceKey) {
        const auto* snd = FoundLib::get().sound(s);
        if (!snd || snd->len < 32) return;
        for (auto& v : voices) if (v.active && v.key == voiceKey) v.quick();
        Voice* best = nullptr;
        for (auto& v : voices) if (!v.active) { best = &v; break; }
        if (!best) { best = &voices[0]; for (auto& v : voices) if (v.age < best->age) best = &v; }
        best->start(*snd, s, voiceKey, vel, keySemis + p("pitch") + p("fine") / 100.0, ps, rate, ++stamp);
    }
    double rate = 44100;
    std::array<Voice, 24> voices;
    PlaySettings ps;
    uint32_t stamp = 0;
};

MPC_PLUGIN_ENTRY(LgnFound)
