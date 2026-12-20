// LGN Bass for the MPC: the suite's sampled instrument on standalone MPC hardware. The instruments, articulations
// and players are the desktop plugin's own (suite/bass/BassConfig.h); the shell is mpc/common/SamplerMpc.h;
// the samples are Content/LGN Bass.lgnpk (the desktop pack, decoded by mpc/make_pack.py).
#include "../../common/SamplerMpc.h"

#include "../../../bass/BassConfig.h"

namespace {
#include "Params.inc"
}

class LgnBass : public SamplerMpc {
public:
    static ::mpc::PluginInfo info() {
        ::mpc::PluginInfo i;
        i.name = "LGN Bass"; i.vendor = "LGN"; i.uniqueId = MPC_FOURCC('L', 'g', 'B', 'a');
        i.version = 1000; i.isInstrument = true; i.numInputs = 0; i.numOutputs = 2;
        i.tailSamples = 44100 * 4;
        return i;
    }
    LgnBass() : SamplerMpc(info(), kParamDefs, kNumParamDefs) {}
};

MPC_PLUGIN_ENTRY(LgnBass)
