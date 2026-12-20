// lgn_mpc.h - the bridge between the LGN suite's instruments and the MPC Plugin SDK (standalone MPC hardware).
//
// The suite's DSP (suite/dsp/*.h) is plain C++ and is used unchanged. What changes per plugin is the wrapper:
// on the desktop it is a JUCE AudioProcessor, here it is an mpc::Plugin. To keep the port faithful, every
// plugin's parameters (ids, names, ranges, defaults, choices) are generated from the desktop plugin itself
// (tests/host_test.cpp --mpcdump -> mpc/gen.py -> <Plugin>/src/Params.inc), so presets and value text match.
//
// lgnmpc::Base gives each port:
//   p("id")      plain value of a parameter by its desktop id (the same call the desktop wrappers use)
//   changed()    true once after any parameter moved (rebuild the DSP's parameter struct only then)
//   suite-style value text (Hz / kHz, ms / s, dB with sign, %), matching the desktop plugins
// plus a tiny `juce` compatibility namespace so the desktop parameter-mapping code can be reused as written.
#pragma once
#include "mpc_plugin.h"
#include <atomic>
#include <cmath>
#include <cstdio>
#include <string>
#include <unordered_map>
#include <vector>

// ---------------------------------------------------------------- the little bit of JUCE the glue code uses
namespace juce {
struct String : std::string {
    String() = default;
    String(const char* s) : std::string(s ? s : "") {}
    String(const std::string& s) : std::string(s) {}
    explicit String(int v) : std::string(std::to_string(v)) {}
    explicit String(size_t v) : std::string(std::to_string(v)) {}
    const char* toRawUTF8() const { return c_str(); }
    bool isEmpty() const { return empty(); }
};
inline String operator+(const String& a, const char* b) { return String(static_cast<const std::string&>(a) + b); }
inline String operator+(const String& a, const String& b) { return String(static_cast<const std::string&>(a) + static_cast<const std::string&>(b)); }
inline String operator+(const char* a, const String& b) { return String(a + static_cast<const std::string&>(b)); }
using int16 = int16_t;
using int64 = int64_t;
template <typename T> struct MathConstants { static constexpr T pi = (T)3.141592653589793238; static constexpr T twoPi = (T)6.283185307179586476; };
template <typename... T> inline void ignoreUnused(const T&...) {}
struct Colour { uint32_t argb = 0; Colour() = default; Colour(uint32_t c) : argb(c) {} };
inline int roundToInt(double v) { return (int)std::lround(v); }
template <typename T> inline T jlimit(T lo, T hi, T v) { return v < lo ? lo : (hi < v ? hi : v); }
template <typename T> inline T jmax(T a, T b) { return a < b ? b : a; }
template <typename T> inline T jmin(T a, T b) { return b < a ? b : a; }
template <typename T> inline T jmax(T a, T b, T c) { return jmax(a, jmax(b, c)); }
template <typename T> inline bool isPositiveAndBelow(T v, T n) { return v >= T(0) && v < n; }
}

namespace lgnmpc {

// One parameter, as dumped from the desktop plugin.
struct Def {
    const char* id;
    const char* name;
    char kind;               // 'f' float, 'i' int (float with a step of 1), 'b' bool, 'c' choice
    float min, max, def;
    float skew;              // JUCE skew: plain = min + (max - min) * t^(1/skew)
    bool log;                // plain = min * (max / min)^t
    const char* unit;        // "Hz", "ms", "s", "dB", "%", "st", ...
    int decimals;
    std::vector<std::string> choices;
};

class Base : public ::mpc::Plugin {
public:
    Base(const ::mpc::PluginInfo& info, const Def* defs, int count) : ::mpc::Plugin(info) {
        for (int k = 0; k < count; k++) {
            const Def& d = defs[k];
            ::mpc::Param prm;
            switch (d.kind) {
                case 'b': prm = ::mpc::boolParam(d.id, d.name, d.def >= 0.5f); break;
                case 'c': prm = ::mpc::choiceParam(d.id, d.name, d.choices, (int)std::lround(d.def)); break;
                case 'i': prm = ::mpc::intParam(d.id, d.name, (int)std::lround(d.min), (int)std::lround(d.max), (int)std::lround(d.def), d.unit); break;
                default:
                    prm = ::mpc::floatParam(d.id, d.name, d.min, d.max, d.def, d.unit, d.decimals, d.skew);
                    prm.logarithmic = d.log;
            }
            // the value text carries the unit ("1.20 kHz"), so the screen gets no separate unit label
            units_.push_back(d.unit ? d.unit : "");
            prm.unit.clear();
            index_[d.id] = addParam(prm);
        }
    }

    // Plain value of a parameter by its desktop id (0 for an unknown id, which the build's tests would catch).
    float p(const char* id) const {
        auto it = index_.find(id);
        return it == index_.end() ? 0.0f : get(it->second);
    }
    float p(const std::string& id) const { return p(id.c_str()); }
    int indexOf(const char* id) const { auto it = index_.find(id); return it == index_.end() ? -1 : it->second; }

    // True once after any parameter changed (from the screen, a Q-Link, automation, a preset or a project load).
    bool changed() { return dirty_.exchange(false, std::memory_order_acq_rel); }
    void markChanged() { dirty_.store(true, std::memory_order_release); }
    void parameterChanged(int, float) override { markChanged(); }

    // Value text in the suite's style.
    bool formatValue(int index, float v, std::string& out) override {
        const ::mpc::Param& prm = param(index);
        if (prm.kind != ::mpc::Param::Kind::Float && prm.kind != ::mpc::Param::Kind::Int) return false;
        if (customText(index, v, out)) return true;
        const std::string& u = units_[(size_t)index];
        char b[48];
        if (u == "Hz") {
            if (v >= 1000) std::snprintf(b, sizeof b, v >= 10000 ? "%.1f kHz" : "%.2f kHz", v / 1000.0f);
            else if (v < 10) std::snprintf(b, sizeof b, "%.2f Hz", v);
            else std::snprintf(b, sizeof b, "%d Hz", (int)std::lround(v));
        } else if (u == "ms") {
            if (v >= 1000) std::snprintf(b, sizeof b, "%.2f s", v / 1000.0f);
            else std::snprintf(b, sizeof b, v < 10 ? "%.1f ms" : "%.0f ms", v);
        } else if (u == "s") {
            std::snprintf(b, sizeof b, v < 10 ? "%.2f s" : "%.1f s", v);
        } else if (u == "dB") {
            const float x = std::fabs(v) < 0.05f ? 0.0f : v;
            std::snprintf(b, sizeof b, "%s%.*f dB", v > 0.04f ? "+" : "", prm.decimals, x);
        } else if (u == "%") {
            std::snprintf(b, sizeof b, "%d%%", (int)std::lround(v));
        } else if (u == ":1") {
            std::snprintf(b, sizeof b, v < 10 ? "%.1f:1" : "%.0f:1", v);
        } else if (prm.kind == ::mpc::Param::Kind::Int) {
            std::snprintf(b, sizeof b, u.empty() ? "%d" : "%d %s", (int)std::lround(v), u.c_str());
        } else {
            std::snprintf(b, sizeof b, u.empty() ? "%.*f" : "%.*f %s", prm.decimals, v, u.c_str());
        }
        out = b;
        // "-0 st", "-0.0 dB" read as zero
        if (out.size() > 1 && out[0] == '-') {
            bool zero = true;
            for (size_t i = 1; i < out.size() && out[i] != ' ' && out[i] != '%'; i++) if (out[i] != '0' && out[i] != '.') { zero = false; break; }
            if (zero) out.erase(0, 1);
        }
        return true;
    }
    // A port can give some parameters their own text (the morph position of a wave as names, say).
    virtual bool customText(int, float, std::string&) { return false; }

    void reset() override { markChanged(); }

    // Tiny tails (reverb and filter decays far below hearing) read as zero.
    static void cleanOutput(::mpc::ProcessContext& ctx) {
        for (int c = 0; c < ctx.numOutputs; c++) {
            float* o = ctx.outputs[c];
            for (int i = 0; i < ctx.numFrames; i++) if (std::fabs(o[i]) < 1e-20f) o[i] = 0.0f;
        }
    }

private:
    std::unordered_map<std::string, int> index_;
    std::vector<std::string> units_;
    std::atomic<bool> dirty_{ true };
};

// MIDI helpers shared by the ports.
inline float velocity01(const ::mpc::MidiEvent& e) { return (float)e.velocity() / 127.0f; }

// Renders a stereo instrument in chunks between MIDI events, so every note starts on its own sample.
// `onEvent(e)` handles one event; `render(L, R, n)` renders n frames.
template <typename OnEvent, typename Render>
inline void renderWithMidi(::mpc::ProcessContext& ctx, OnEvent onEvent, Render render) {
    float* L = ctx.outputs[0];
    float* R = ctx.numOutputs > 1 ? ctx.outputs[1] : ctx.outputs[0];
    int pos = 0, ev = 0;
    const int n = ctx.numFrames;
    while (pos < n) {
        while (ev < ctx.numMidiEvents && ctx.midi[ev].sampleOffset <= pos) onEvent(ctx.midi[ev++]);
        int end = ev < ctx.numMidiEvents ? ctx.midi[ev].sampleOffset : n;
        if (end > n) end = n;
        if (end <= pos) end = pos + 1;
        render(L + pos, R + pos, end - pos);
        pos = end;
    }
    while (ev < ctx.numMidiEvents) onEvent(ctx.midi[ev++]);
}

} // namespace lgnmpc
