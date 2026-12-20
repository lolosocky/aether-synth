// Parameter values -> HazeParams. Shared by the desktop plugin (HazePlugin.cpp) and the MPC port
// (suite/mpc/Haze), so both play the same sound from the same settings.
#pragma once
#include "../dsp/Haze.h"

template <typename Proc> inline lgn::HazeParams hazeParamsFrom(const Proc& proc) {
    using namespace lgn;
    auto p = [&](const char* id) { return proc.p(id); };
    auto pp = [&](const juce::String& id) { return proc.p(id.toRawUTF8()); };
    auto ri = [&](const char* id) { return juce::roundToInt(proc.p(id)); };
    (void)ri;
        HazeParams h;
        for (int o = 0; o < 2; o++) {
            auto& O = o == 0 ? h.osc1 : h.osc2; const juce::String pre = "o" + juce::String(o + 1);
            O.wave = pp(pre + "wave"); O.octave = juce::roundToInt(pp(pre + "oct")) - 2; O.semi = pp(pre + "semi"); O.fine = pp(pre + "fine");
            O.level = pp(pre + "level") / 100.0; O.pw = pp(pre + "pw") / 100.0; O.voices = juce::roundToInt(pp(pre + "voices"));
            O.detune = pp(pre + "detune") / 100.0; O.spread = pp(pre + "spread") / 100.0;
        }
        h.sync = p("sync") > 0.5f; h.fm = p("fm") / 100.0; h.phaseReset = p("phase") > 0.5f; h.drift = p("drift") / 100.0;
        h.subWave = ri("subwave"); h.subOct = ri("suboct"); h.subLevel = p("sublevel") / 100.0; h.subPostFilter = p("subpost") > 0.5f;
        h.noiseType = ri("noisetype"); h.noiseLevel = p("noise") / 100.0;
        h.fType = ri("ftype"); h.cutoff = p("cutoff"); h.res = p("res") / 100.0; h.fDrive = p("fdrive"); h.keyTrack = p("keytrack") / 100.0;
        h.envAmt = p("fenv"); h.fVel = p("fvel") / 100.0; h.lowKeep = p("lowkeep") / 100.0;
        h.dirtType = ri("dirttype"); h.dirt = p("dirt") / 100.0; h.dirtTone = p("dirttone") / 100.0; h.dirtMix = p("dirtmix") / 100.0; h.bassKeep = p("basskeep") / 100.0;
        auto env = [&](const char* pre) { const juce::String s(pre); return HzEnv{ pp(s + "a") / 1000.0, pp(s + "d") / 1000.0, pp(s + "s") / 100.0, pp(s + "r") / 1000.0 }; };
        h.ampEnv = env("a"); h.fEnv = env("f"); h.mEnv = env("m"); h.velAmp = p("velamp") / 100.0;
        h.pEnvAmt = p("penv"); h.pEnvTime = p("penvtime") / 1000.0; h.glide = p("glide") / 1000.0; h.glideMode = ri("glidemode"); h.glideShape = ri("glideshape");
        h.trigger = ri("trigger"); h.priority = ri("priority"); h.bend = p("bend");
        for (int k = 0; k < 2; k++) {
            auto& L = k == 0 ? h.lfo1 : h.lfo2; const juce::String pre = "l" + juce::String(k + 1);
            L.shape = juce::roundToInt(pp(pre + "shape")); L.sync = pp(pre + "sync") > 0.5f; L.hz = pp(pre + "rate"); L.div = juce::roundToInt(pp(pre + "div")); L.retrig = pp(pre + "retrig") > 0.5f;
        }
        for (int i = 0; i < 8; i++) { const juce::String pre = "m" + juce::String(i + 1); h.slots[(size_t)i] = { juce::roundToInt(pp(pre + "src")), juce::roundToInt(pp(pre + "dst")), pp(pre + "amt") / 100.0 }; }
        h.patMode = ri("patmode"); h.patDiv = ri("patdiv"); h.arpDir = ri("arpdir"); h.arpOct = ri("arpoct") + 1; h.seqLen = ri("seqlen");
        h.gate = p("gate") / 100.0; h.swing = p("swing") / 100.0; h.accent = p("accent") / 100.0;
        for (int i = 0; i < 16; i++) { const juce::String pre = "s" + juce::String(i + 1); h.steps[(size_t)i] = { pp(pre + "on") > 0.5f, juce::roundToInt(pp(pre + "pitch")), pp(pre + "acc") > 0.5f, pp(pre + "slide") > 0.5f }; }
        h.eqLow = p("eqlow"); h.eqLowHz = p("eqlowf"); h.eqMid = p("eqmid"); h.eqMidHz = p("eqmidf"); h.eqHigh = p("eqhigh"); h.eqHighHz = p("eqhighf");
        h.subBoost = p("subboost") / 100.0; h.harmonics = p("harm") / 100.0; h.boostHz = p("boostf"); h.comp = p("comp") / 100.0;
        h.chorus = p("chorus") / 100.0; h.chorusRate = p("chrate"); h.chorusDepth = p("chdepth") / 100.0;
        h.delayMix = p("dmix") / 100.0; h.delayFb = p("dfb") / 100.0; h.delayDiv = ri("ddiv"); h.pingPong = p("pingpong") > 0.5f;
        h.verbMix = p("vmix") / 100.0; h.verbSize = p("vsize") / 100.0; h.width = p("width") / 100.0; h.monoBelow = p("monobelow");
        h.limiter = p("limiter") > 0.5f; h.volumeDb = p("volume"); h.clip = p("clip") / 100.0;
        return h;
}
