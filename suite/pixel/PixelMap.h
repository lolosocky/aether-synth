// Parameter values -> PixelParams. Shared by the desktop plugin and the MPC port (suite/mpc), so both play the same
// sound from the same settings.
#pragma once
#include "../dsp/Pixel.h"

template <typename Proc> inline lgn::PixelParams pixelParamsFrom(const Proc& proc) {
    using namespace lgn;
    auto p = [&](const char* id) { return proc.p(id); };
    auto ri = [&](const char* id) { return juce::roundToInt(proc.p(id)); };
        PixelParams q;
        auto chan = [&](PxChan& c, const char* pre) {
            const juce::String s(pre);
            c.wave = juce::roundToInt(p((s + "wave").toRawUTF8())); c.octave = juce::roundToInt(p((s + "oct").toRawUTF8())) - 2;
            c.semi = juce::roundToInt(p((s + "semi").toRawUTF8())); c.fine = p((s + "fine").toRawUTF8()); c.level = p((s + "level").toRawUTF8()) / 100.0;
            c.duty = juce::roundToInt(p((s + "duty").toRawUTF8()));
        };
        chan(q.a, "a"); chan(q.b, "b");
        q.split = p("split") / 100.0;
        q.att = p("aa") / 1000.0; q.dec = p("ad") / 1000.0; q.sus = p("as") / 100.0; q.rel = p("ar") / 1000.0; q.steps = p("steps") > 0.5f; q.vel = p("velamp") / 100.0;
        q.tick = ri("tick"); q.frameSteps = p("framesteps") > 0.5f; q.chipArp = ri("chiparp"); q.chipArpSpeed = ri("chipspeed"); q.chipArpDir = ri("chipdir"); q.dutySpeed = ri("dutyspeed");
        q.sweep = p("sweep"); q.sweepTime = p("sweeptime") / 1000.0; q.vibDepth = p("vibdepth") / 100.0; q.vibRate = p("vibrate"); q.vibDelay = p("vibdelay") / 1000.0;
        q.mode = ri("mode"); q.glide = p("glide") / 1000.0; q.bendRange = p("bend");
        q.chord = ri("chord"); q.key = ri("key"); q.scale = ri("scale"); q.voicing = ri("voicing");
        q.arp = ri("arp"); q.arpDiv = ri("arpdiv"); q.arpOct = ri("arpoct") + 1; q.arpGate = p("arpgate") / 100.0; q.arpSwing = p("arpswing") / 100.0;
        q.console = ri("console"); q.bits = p("bits"); q.rateHz = p("rate"); q.fType = ri("ftype"); q.cutoff = p("cutoff"); q.res = p("res") / 100.0; q.drive = p("drive") / 100.0;
        q.twin = p("twin") / 100.0; q.twinDetune = p("twindetune") / 100.0; q.echoMix = p("echo") / 100.0; q.echoFb = p("echofb") / 100.0; q.echoDiv = ri("echodiv");
        q.echoCrush = p("echocrush") > 0.5f; q.pingPong = p("pingpong") > 0.5f; q.verbMix = p("verb") / 100.0; q.verbSize = p("verbsize") / 100.0;
        q.width = p("width") / 100.0; q.limiter = p("limiter") > 0.5f; q.volumeDb = p("volume");
        return q;
}
