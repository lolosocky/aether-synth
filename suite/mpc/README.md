# LGN instruments for standalone MPCs

Ports of the LGN suite's instruments to Akai's standalone MPCs (MPC OS 3.10.1+), built with inMusic's
[MPC Plugin Builder SDK](https://github.com/inmusic-software/mpc-plugin-builder-sdk) (MIT, not vendored).

Haze, Strike, Keys, Strings, Woodwinds, Mallets, Bass, Brass, Found, Halo, Fret, Pixel and Gagaku. The effects
stay desktop-only (the MPC has its own), as do Progression, Bassline and Melody (MPC plugins cannot send MIDI)
and Chop (the MPC is the sampler).

## How the ports stay faithful

* The sound engines are the suite's own `dsp/*.h`, unchanged (plain C++, no JUCE).
* The parameter -> engine mapping is shared with the desktop plugin: `haze/HazeMap.h`, `strike/StrikeMap.h`,
  `halo/HaloMap.h`, `fret/FretMap.h`, `pixel/PixelMap.h`, `brass/BrassPlayers.h`, `found/FoundVoice.h` and each
  sampler's `<Name>Config.h`.
* Parameters (ids, names, ranges, defaults, choices) and every factory preset are dumped from the desktop plugin
  (`LGN_<Name>_host --mpcdump dumps/<Name>.json`) and generated from that (`gen.py`), so presets match.
* `common/lgn_mpc.h` is the bridge (`p("id")`, suite-style value text); `common/SamplerMpc.h` is the sampled
  instruments' shell; `common/PackMpc.h` loads `Content/<Name>.lgnpk` (the desktop pack decoded to 16-bit PCM by
  `make_pack.py`) per instrument on a worker thread.

## Build

    git clone https://github.com/inmusic-software/mpc-plugin-builder-sdk ~/mpcsdk
    cmake --build <desktop build> --target LGN_<Name>_host     # only when parameters or presets change
    LGN_<Name>_host --mpcdump suite/mpc/dumps/<Name>.json
    python3 suite/mpc/build.py [Name ...]       # gen.py, skins grouped on the six function keys, arm32 + arm64, presets
    python3 suite/mpc/check_presets.py Name     # every preset's level in the SDK's host simulator
    python3 suite/mpc/package.py                # LGN-MPC-Instruments.zip with INSTALL.txt

Pages and short screen names live in `specs.py`.
