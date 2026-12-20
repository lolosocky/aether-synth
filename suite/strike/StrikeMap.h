// Parameter values -> Strike's pad and global settings. Shared by the desktop plugin (StrikePlugin.cpp) and the
// MPC port (suite/mpc/Strike), so both play the same kit from the same settings.
#pragma once
#include "../dsp/Strike.h"

template <typename Proc> inline lgn::PadParams strikePadFrom(const Proc& proc, int i) {
    using namespace lgn;
    auto pv = [&](int pad, const char* key) { return proc.p(("p" + std::to_string(pad + 1) + key).c_str()); };
    PadParams pp;
    padSet(pp, "model", pv(i, "model"));
    for (auto& pk : padKeys()) padSet(pp, pk.key, pv(i, pk.key));
    pp.choke = (int)std::lround(pv(i, "choke")); pp.note = (int)std::lround(pv(i, "note"));
    return pp;
}

template <typename Proc> inline lgn::StrikeGlobal strikeGlobalFrom(const Proc& proc) {
    using namespace lgn;
    auto p = [&](const char* id) { return proc.p(id); };
    StrikeGlobal g; g.character = (int)std::lround(p("character")); g.amount = p("amount") / 100.0; g.glue = p("glue") / 100.0; g.clip = p("clip") / 100.0;
    g.verbMix = p("vmix") / 100.0; g.verbSize = p("vsize") / 100.0; g.humanize = p("humanize") / 100.0; g.width = p("width") / 100.0; g.volumeDb = p("volume");
    g.melodicPad = (int)std::lround(p("melodic")) - 1;
    g.padMap = (int)std::lround(p("padmap"));
    return g;
}
