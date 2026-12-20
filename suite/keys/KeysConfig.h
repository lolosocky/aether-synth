// LGN Keys: instruments, articulations and players (the SamplerConfig). Shared by the desktop plugin
// (KeysPlugin.cpp, with common/SamplerPlugin.h) and the MPC port (suite/mpc/Keys, with mpc/common/SamplerMpc.h).
#pragma once
namespace {
enum { Grand, Upright, OldUpright, PipeOrgan, Rhodes, Wurli, Gospel, Jazz, Full, Soft };
constexpr int kFirstModel = Rhodes;

class KeysLayer : public SynthLayer {
public:
    void prepare(double sr, int) override { ek.prepare(sr); }
    void set(const std::function<float(const char*)>& p) override {
        wheelIsDynamics = p("modwheel") > 0.5f;
        ek.setControls(p("char1") / 100.0, p("char2") / 100.0, p("tremolo") / 100.0, p("tremrate"), !wheelIsDynamics && wheel > 0.5);
    }
    void noteOn(int model, int key, int note, double vel, double gainDb, double pan, double cents) override { ek.noteOn(model, key, note, vel, gainDb, pan, cents); }
    void noteOff(int key) override { ek.noteOff(key); }
    void pedal(bool down) override { ek.setPedal(down); }
    void bend(double semis) override { ek.setBend(semis); }
    void controller(int cc, double v) override { if (cc == 1) wheel = v; }
    void allOff() override { ek.allOff(); }
    void process(float* L, float* R, int n) override { ek.process(L, R, n); }
    void sounding(std::array<float, 128>& keys) const override { ek.sounding(keys); }
    int activeVoices() const override { return ek.activeVoices(); }
private:
    ElectricKeys ek; double wheel = 0; bool wheelIsDynamics = false;
};

const SamplerConfig& samplerConfig() {
    static const SamplerConfig c = [] {
        SamplerConfig c;
        c.product = "Keys"; c.subtitle = "Pianos, electric pianos and organs"; c.accent = juce::Colour(0xffe0a36b);
        c.stateId = "LGNKeys"; c.magic = "LGNKEYS_"; c.envVar = "LGN_KEYS_SAMPLES"; c.code = "KY";
        c.insts = { "Grand Piano", "Upright Piano", "Old Upright", "Pipe Organ", "Rhodes", "Wurlitzer", "Gospel Organ", "Jazz Organ", "Full Organ", "Soft Organ" };
        c.arts = { "Note" };
        c.fallback = { {} };
        c.firstSynthInst = kFirstModel;
        c.synth = [] { return std::unique_ptr<SynthLayer>(new KeysLayer()); };
        c.players = {
            { "Grand Piano", "Steinway B, close", { { Grand } } },
            { "Upright Piano", "Yamaha upright", { { Upright } } },
            { "Old Upright", "A worn upright, honky", { { OldUpright } } },
            { "Rhodes", "Tine electric piano", { { Rhodes } } },
            { "Wurlitzer", "Reed electric piano", { { Wurli } } },
            { "Gospel Organ", "Drawbars 8888, rotary", { { Gospel } } },
            { "Jazz Organ", "Drawbars 888, percussion", { { Jazz } } },
            { "Full Organ", "All nine drawbars out", { { Full } } },
            { "Soft Organ", "Drawbars 0083, ballad", { { Soft } } },
            { "Pipe Organ", "Church pipe organ", { { PipeOrgan } } },
            { "Piano & Rhodes", "Grand with Rhodes underneath", { { Grand, 0, -2, -0.2 }, { Rhodes, 0, -3, 0.2 } } },
            { "Rhodes Octaves", "Rhodes doubled an octave up", { { Rhodes, 0, -1 }, { Rhodes, 1, -9, 0, 0, 4 } } },
        };
        c.playerCols = 4;
        c.dials = { "release", "char1", "char2", "tremolo", "tremrate", "velocity", "tone", "drive", "room", "width", "tune", "volume" };
        c.labels = { { "char1", "Bark" }, { "char2", "Bell / Click" }, { "tremolo", "Trem / Leslie" }, { "tremrate", "Speed" }, { "release", "Damper" } };
        c.modwheelLabel = "Mod wheel = dynamics (off: Leslie fast)";
        c.releaseDefault = 350;
        c.keyswitchDefault = false;
        c.credits = "Pianos and pipe organ: Versilian Studios VCSL + VSCO 2 CE, public domain (CC0). Rhodes, Wurlitzer, organs: LGN models";
        return c;
    }();
    return c;
}
} // namespace
