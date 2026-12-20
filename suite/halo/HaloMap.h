// Parameter values -> HaloParams. Shared by the desktop plugin and the MPC port (suite/mpc), so both play the same
// sound from the same settings.
#pragma once
#include "../dsp/Halo.h"

template <typename Proc> inline lgn::HaloParams haloParamsFrom(const Proc& proc, double bpm) {
    using namespace lgn;
    auto p = [&](const char* id) { return proc.p(id); };
        HaloParams h;
        h.wave1 = p("wave1"); h.wave2 = p("wave2"); h.pw = p("pw") / 100.0;
        h.oct2 = juce::roundToInt(p("oct2")) - 2; h.semi2 = p("semi2"); h.detune2 = p("detune2"); h.mix2 = p("mix2") / 100.0;
        h.sub = p("sub") / 100.0; h.noise = p("noise") / 100.0;
        h.unison = juce::roundToInt(p("unison")) + 1; h.spread = p("spread") / 100.0; h.drift = p("drift") / 100.0;
        h.fType = juce::roundToInt(p("ftype")); h.cutoff = p("cutoff"); h.res = p("res") / 100.0; h.envAmt = p("envamt") / 100.0;
        h.keyTrack = p("keytrack") / 100.0; h.velFilter = p("velfilter") / 100.0; h.fDrive = p("fdrive") / 100.0;
        h.fEnv = { p("fa") * 0.001, p("fd") * 0.001, p("fs") / 100.0, p("fr") * 0.001 };
        h.aEnv = { p("aa") * 0.001, p("ad") * 0.001, p("as") / 100.0, p("ar") * 0.001 };
        h.velAmp = p("velamp") / 100.0;
        h.lfoShape = juce::roundToInt(p("lfoshape")); h.lfoHz = p("lforate"); h.lfoDelay = p("lfodelay") * 0.001;
        h.vib = p("vib") / 100.0; h.lfoFilter = p("lfofilter") / 100.0; h.lfoPwm = p("lfopwm") / 100.0; h.lfoAmp = p("lfoamp") / 100.0;
        h.mode = juce::roundToInt(p("mode")); h.glideMs = p("glide"); h.voices = juce::roundToInt(p("voices"));
        h.chorus = juce::roundToInt(p("chorus")); h.drive = p("drive") / 100.0; h.delayMix = p("delaymix") / 100.0 * 0.6; h.delayFb = p("delayfb") / 100.0 * 0.9;
        static const double beats[] = { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0 };
        h.delayMs = 60000.0 / juce::jlimit(40.0, 300.0, bpm) * beats[juce::jlimit(0, 5, juce::roundToInt(p("delaydiv")))];
        h.verbMix = p("verbmix") / 100.0 * 0.5; h.verbSize = p("verbsize") / 100.0; h.width = p("width") / 100.0; h.volumeDb = p("volume");
        return h;
}
