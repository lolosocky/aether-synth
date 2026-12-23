// Parameter values -> GuitarParams. Shared by the desktop plugin and the MPC port (suite/mpc), so both play the same
// sound from the same settings.
#pragma once
#include "../dsp/Guitar.h"
constexpr double kFretDivBeats[8] = { 0.25, 1.0 / 3, 0.5, 0.75, 2.0 / 3, 1.0, 1.5, 2.0 };
template <typename Proc> inline lgn::GuitarParams fretParamsFrom(const Proc& proc, double bpmNow) {
    using namespace lgn;
    auto p = [&](const char* id) { return proc.p(id); };
        GuitarParams g;
        g.source = juce::roundToInt(p("source"));
        g.mode = juce::roundToInt(p("mode")); g.strumMs = p("strum"); g.strumDir = juce::roundToInt(p("strumdir")); g.humanize = p("humanize") / 100.0;
        g.glideMs = p("glide"); g.bendSemis = p("bend"); g.vibCents = p("vib"); g.vibHz = p("vibrate"); g.tuning = juce::roundToInt(p("tuning"));
        g.pick = juce::roundToInt(p("pick")); g.pickHard = p("hard") / 100.0; g.pickPos = p("pickpos") / 100.0; g.pickNoise = p("noise") / 100.0;
        g.bright = p("bright") / 100.0; g.decayS = p("decay"); g.stiffness = p("stiff") / 100.0; g.mute = p("mute") / 100.0; g.releaseS = p("release");
        g.course = juce::roundToInt(p("course")); g.detuneCents = p("detune"); g.velSense = p("vel") / 100.0;
        g.body = juce::roundToInt(p("body")); g.bodyAmt = p("bodyamt") / 100.0; g.bodySize = p("bodysize") / 100.0;
        g.pickup = juce::roundToInt(p("pickup")); g.pickupPos = p("pupos") / 100.0;
        g.amp = juce::roundToInt(p("amp")); g.driveDb = p("drive"); g.bassDb = p("bass"); g.midDb = p("mid"); g.trebleDb = p("treble");
        g.cab = juce::roundToInt(p("cab")); g.ampVolDb = p("ampvol");
        g.chorus = p("chorus") / 100.0; g.chorusHz = p("chrate"); g.delayMix = p("dmix") / 100.0;
        g.delayMs = juce::jlimit(20.0, 2000.0, kFretDivBeats[juce::jlimit(0, 7, juce::roundToInt(p("ddiv")))] * 60000.0 / bpmNow);
        g.delayFb = p("dfb") / 100.0; g.verbMix = p("vmix") / 100.0; g.verbSize = p("vsize") / 100.0; g.age = p("age") / 100.0;
        g.width = p("width") / 100.0; g.volumeDb = p("volume");
        return g;
}
