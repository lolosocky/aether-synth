#!/usr/bin/env python3
"""Zips the built MPC instruments into one file for an SD card or USB drive:

    LGN-MPC-Instruments.zip
      VST2 Plugins/
        LGN - VST - LGN Haze/ ...      one folder per instrument (from suite/mpc/<Key>/build/)
      INSTALL.txt

Sample credits (all public domain / CC0) go into each sampled instrument's Content/ folder.
Usage: package.py [out.zip] [Key ...]   (keys: only those instruments, to keep a part under a size limit)
"""
import os, shutil, sys, zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from specs import SPECS  # noqa: E402

INSTALL = """LGN instruments for standalone MPCs
====================================

What you need
  An MPC running MPC OS 3.10.1 or later (Preferences > Info shows the version; update it if it is older).
  These are instruments: they run on the MPC Key 37 / Key 61 / One / One+ / Live / Live II / Live III / X / XL /
  Force, but not on the MPC Sample.

1. Copy
  Unzip this file. Copy the folder "VST2 Plugins" (with every "LGN - VST - ..." folder inside it) to the top
  level of an SD card or USB drive. If the drive already has a "VST2 Plugins" folder, copy the LGN folders
  into it instead. You can also copy them to the MPC's internal drive in computer mode.

2. Turn plugins on (once)
  On the MPC: Preferences > Enhancements (Beta): turn on "Enable Enhancements" and "External Plugin Support".
  Read the warning and accept. Restart the MPC if the plugins do not appear.

3. Play
  Make a plugin track (or plugin program), open the plugin browser and pick LGN Haze, LGN Keys, ... from the
  External plugins. The touch screen shows the instrument's pages on the function keys under the screen: press
  a key again to step through its other pages. The Q-Link knobs follow the column you touch. Presets are in the
  plugin's preset browser, in folders.

Notes
  * The sampled instruments (Keys, Strings, Woodwinds, Mallets, Bass, Brass, Found) read their recordings from
    the card the first time you pick a player; it takes a moment, and notes are silent until it is loaded.
  * Strike: pads listen to notes 36 kick, 38 snare, 39 clap, 42 closed hat, 46 open hat, 45 cowbell, 37 rim,
    49 cymbal (change them on the NOTES page).
  * Found: Kit mode puts sound 1 on MIDI note 24 and one sound per key upward.
  * Brass, Strings, Woodwinds, Bass: keyswitches from note 24 change the articulation (turn off on MORE).
  * Gagaku: notes 36-46 play the sho's eleven aitake chords.
  * To update: copy the new folders over the old ones, then remove and re-add the plugin on the track.
  * To remove: delete the folder from "VST2 Plugins".

Every recording is public domain (CC0) or synthesized: free to use in music you sell, no credit needed.
The credits are in each instrument's Content folder.
"""

CREDITS = {
    'Keys': '../keys/samples/README.txt', 'Strings': '../strings/samples/README.txt',
    'Woodwinds': '../woodwinds/samples/README.txt', 'Mallets': '../mallets/samples/README.txt',
    'Bass': '../bass/samples/README.txt', 'Brass': '../brass/samples/README.txt',
    'Found': '../found/samples/LGN Found Credits.txt',
}


def main():
    out = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, 'LGN-MPC-Instruments.zip'))
    with zipfile.ZipFile(out, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        z.writestr('INSTALL.txt', INSTALL)
        only = sys.argv[2:]
        for key, spec in SPECS.items():
            if only and key not in only:
                continue
            folder = f"LGN - VST - {spec['name']}"
            src = os.path.join(HERE, key, 'build', folder)
            if not os.path.isdir(src):
                sys.exit(f'not built: {src}')
            for root, _, files in os.walk(src):
                for f in files:
                    p = os.path.join(root, f)
                    rel = os.path.relpath(p, os.path.join(HERE, key, 'build'))
                    # recordings are already 16-bit PCM: store them, deflate the rest
                    z.write(p, os.path.join('VST2 Plugins', rel),
                            compress_type=zipfile.ZIP_STORED if f.endswith('.lgnpk') else zipfile.ZIP_DEFLATED)
            if key in CREDITS:
                c = os.path.normpath(os.path.join(HERE, CREDITS[key]))
                if os.path.exists(c):
                    z.write(c, os.path.join('VST2 Plugins', folder, 'Content', 'Credits.txt'))
            print(f'  + {folder}')
    print(f'{out}: {os.path.getsize(out) / 1e6:.0f} MB')


if __name__ == '__main__':
    main()
