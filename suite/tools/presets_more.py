"""More factory presets: every plugin gets at least 10 categories of 8 presets.

presets.py calls extend(globals()) after defining its lists, so these use the same helpers and append to the
same lists. Categories that already exist are topped up to 8; new categories follow.
"""

def extend(g):
    eq, comp, ds, sat, rv, dl, lm, cl = g["eq"], g["comp"], g["ds"], g["sat"], g["rv"], g["dl"], g["lm"], g["cl"]
    dk, gv, md, sw, er, ds_, wd, mo, sn, fz = g["dk"], g["gv"], g["md"], g["sw"], g["er"], g["ds_"], g["wd"], g["mo"], g["sn"], g["fz"]
    mb, band = g["mb"], g["band"]

    def add(lst, cat, items):
        for name, v in items: lst.append((cat, name, v))

    # ------------------------------------------------------------------------------------------------ EQ
    E = g["EQ"]
    add(E, "Vocals", [
        ("Female Vocal Sheen",  eq(lc=(120, 1), b1=(300, -2, 1.2), b2=(5000, 1.5, 1.0), hs=(12000, 3, 0.707))),
        ("Deep Male Vocal",     eq(lc=(70, 1), b1=(180, 1.5, 1.0), b2=(450, -3, 1.6), b3=(3500, 2, 1.0))),
        ("Ad-Lib Thin Out",     eq(lc=(250, 2), b1=(800, 2, 1.0), hc=(9000, 1))),
    ])
    add(E, "Drums", [
        ("Boom Bap Kick Thud",  eq(lc=(35, 2), b1=(80, 3.5, 1.0), b2=(400, -3, 1.4), hc=(8000, 0))),
        ("Dusty Snare Body",    eq(lc=(100, 1), b1=(220, 3, 1.2), b2=(1200, -2, 1.5), hc=(9000, 0))),
        ("Clap Air",            eq(lc=(200, 1), b1=(1500, 2, 1.0), hs=(9000, 3, 0.707))),
    ])
    add(E, "Instruments", [
        ("Horn Section",        eq(lc=(120, 1), b1=(400, -2, 1.0), b2=(2000, 2, 1.0), hc=(12000, 0))),
        ("Strings Silk",        eq(lc=(90, 1), b1=(300, -1.5, 0.9), b2=(2500, -1.5, 1.2), hs=(10000, 2, 0.707))),
        ("Flute & Woodwind Air", eq(lc=(150, 1), b1=(700, -1.5, 1.0), hs=(9000, 2.5, 0.707))),
    ])
    add(E, "Mix & Master", [
        ("Boom Bap Master Tilt", eq(lc=(25, 2), ls=(90, 1.5, 0.7), b1=(350, -1, 0.8), hs=(11000, 0.8, 0.7))),
        ("Lo-Fi Master Dark",   eq(lc=(30, 2), ls=(100, 1, 0.7), hs=(8000, -2.5, 0.7))),
        ("Trap Master Air",     eq(lc=(22, 2), ls=(50, 1.2, 0.7), b1=(400, -1, 0.8), hs=(13000, 2, 0.7))),
        ("Mix Bus Smile",       eq(ls=(80, 1.5, 0.7), b2=(1000, -1, 0.6), hs=(10000, 1.5, 0.7))),
        ("Gentle Brighten",     eq(hs=(9000, 1.5, 0.6))),
    ])
    add(E, "Creative", [
        ("Megaphone",           eq(lc=(600, 2), hc=(4000, 2), b2=(1800, 6, 1.2))),
        ("Through The Wall",    eq(hc=(400, 2), ls=(90, 3, 0.7))),
        ("Old Record",          eq(lc=(180, 1), hc=(6000, 1), b1=(1200, 2, 0.7))),
        ("Walkie Talkie",       eq(lc=(500, 2), hc=(3000, 2), b2=(1400, 5, 1.0), out=-2)),
        ("Mid Honk",            eq(b2=(900, 6, 1.4), out=-3)),
        ("Bass Only",           eq(hc=(180, 2))),
    ])
    add(E, "Samples & Loops", [
        ("Sample Bass Cut",     eq(lc=(150, 2))),
        ("Sample Mid Scoop",    eq(lc=(60, 1), b2=(700, -3, 0.9))),
        ("Soul Sample Warm",    eq(lc=(50, 1), ls=(150, 2, 0.7), hs=(9000, -2, 0.7))),
        ("Vinyl Rip Cleanup",   eq(lc=(35, 2), b1=(60, -2, 2), hc=(14000, 1))),
        ("Loop Behind Vocal",   eq(lc=(120, 1), b2=(3000, -3, 0.8), hs=(10000, -1, 0.7))),
        ("Chop Presence",       eq(lc=(80, 1), b2=(2500, 2.5, 1.0))),
        ("Filtered Intro",      eq(lc=(200, 2), hc=(3500, 1))),
        ("Jazz Loop Brighten",  eq(lc=(60, 1), b1=(250, -1.5, 1.0), hs=(8000, 2.5, 0.7))),
    ])
    add(E, "Bass & 808", [
        ("808 Sub Focus",       eq(lc=(30, 2), b1=(50, 2.5, 1.2), hc=(600, 1))),
        ("808 Audible On Phones", eq(lc=(28, 2), b2=(800, 3, 1.0), b3=(1600, 2, 1.0))),
        ("Bass Guitar Growl",   eq(lc=(40, 1), b1=(100, 2, 1.0), b2=(700, 2.5, 1.2), hc=(6000, 0))),
        ("Sub Bass Clean",      eq(lc=(25, 2), b1=(300, -4, 1.0), hc=(250, 1))),
        ("Bass Mud Cut",        eq(lc=(35, 1), b1=(220, -3, 1.4))),
        ("Synth Bass Snap",     eq(lc=(35, 2), b2=(1200, 3, 1.4), hc=(8000, 0))),
        ("Upright Bass Air",    eq(lc=(45, 1), b1=(180, -1.5, 1.0), b2=(1500, 2, 1.0), hs=(6000, 1.5, 0.7))),
        ("Kick & 808 Space",    eq(lc=(30, 2), b1=(60, -3, 1.6), b2=(110, 2, 1.0))),
    ])
    add(E, "Keys", [
        ("Rhodes Warmth",       eq(lc=(60, 1), b1=(200, 1.5, 1.0), b2=(2500, -1.5, 1.0), hs=(9000, -1, 0.7))),
        ("Rhodes Bell",         eq(lc=(80, 1), b1=(350, -2, 1.0), b2=(3000, 2.5, 1.2))),
        ("Piano In The Mix",    eq(lc=(100, 1), b1=(250, -2.5, 1.0), b2=(4000, 1.5, 1.0))),
        ("Organ Tame",          eq(lc=(70, 1), b1=(500, -2, 0.9), hs=(8000, -2, 0.7))),
        ("Synth Pad Clean",     eq(lc=(180, 1), b1=(400, -2, 0.8), hc=(11000, 0))),
        ("Bright Pop Piano",    eq(lc=(60, 1), b1=(300, -1.5, 1.0), hs=(7000, 3, 0.7))),
        ("Lo-Fi Keys",          eq(lc=(150, 1), hc=(5500, 1), b1=(800, 1.5, 0.8))),
        ("Bell Sparkle",        eq(lc=(250, 1), hs=(10000, 3, 0.7))),
    ])
    add(E, "Guitars", [
        ("Clean Electric Shine", eq(lc=(90, 1), b1=(250, -2, 1.0), b2=(3000, 2, 1.0))),
        ("Crunch Guitar Body",  eq(lc=(80, 1), b1=(180, 1.5, 1.0), b2=(1200, 1.5, 1.0), hc=(10000, 0))),
        ("Nylon Warmth",        eq(lc=(70, 1), b1=(200, 1, 1.0), b2=(3500, -1.5, 1.2))),
        ("Guitar Loop Thin",    eq(lc=(220, 1), b2=(2500, 2, 1.0))),
        ("Fizz Tamer",          eq(b3=(5500, -3, 2.0), hc=(9000, 1))),
        ("Jazz Guitar Round",   eq(lc=(70, 1), b2=(2000, -2, 1.0), hc=(7000, 1))),
        ("Strum Sparkle",       eq(lc=(100, 1), hs=(9000, 2.5, 0.707))),
        ("Lead Guitar Cut",     eq(lc=(120, 1), b2=(1800, 3, 1.4), hc=(11000, 0))),
    ])
    add(E, "Cleanup & Fixes", [
        ("Rumble Remover",      eq(lc=(40, 2))),
        ("Hum Notch 60",        eq(b1=(60, -12, 8), b2=(120, -8, 8), b3=(180, -6, 8))),
        ("Hum Notch 50",        eq(b1=(50, -12, 8), b2=(100, -8, 8), b3=(150, -6, 8))),
        ("Boxiness Fix",        eq(b1=(450, -3, 1.6))),
        ("Nasal Fix",           eq(b2=(1100, -3, 1.8))),
        ("Harshness Fix",       eq(b3=(3200, -3, 1.8))),
        ("Hiss Softener",       eq(hc=(12000, 0), hs=(8000, -1.5, 0.7))),
        ("Plosive Pop Fix",     eq(lc=(120, 2))),
    ])
    add(E, "Boom Bap", [
        ("Knock Kick",          eq(lc=(35, 2), b1=(70, 3, 1.2), b2=(300, -2, 1.2), b3=(2500, 2.5, 1.4))),
        ("Crack Snare",         eq(lc=(90, 1), b1=(190, 2, 1.4), b3=(4000, 3, 1.2), hc=(12000, 0))),
        ("Dusty Hats",          eq(lc=(400, 1), hc=(9000, 1))),
        ("Chop Sit Back",       eq(lc=(130, 1), b2=(2500, -2, 0.9), hc=(10000, 0))),
        ("Rap Vocal On Top",    eq(lc=(100, 1), b1=(280, -2, 1.2), b2=(3500, 2.5, 1.0), hs=(11000, 2, 0.707))),
        ("Bassline Under",      eq(lc=(35, 1), b1=(90, 2, 1.0), hc=(2500, 1))),
        ("Horn Stab Bite",      eq(lc=(150, 1), b2=(1800, 3, 1.2))),
        ("Beat Bus Warm",       eq(lc=(28, 2), ls=(100, 1.5, 0.7), hs=(10000, -1, 0.7))),
    ])

    # ------------------------------------------------------------------------------------------------ Compressor
    # makeup values are measured afterwards (tools/calibrate.py) so every preset is near unity
    C = g["COMP"]
    add(C, "Vocals", [
        ("Female Vocal Smooth",  comp(-22, 3, 8, 80, knee=8, makeup=3)),
        ("Ad-Lib Squash",        comp(-30, 8, 1, 40, knee=2, style=2, makeup=10)),
        ("Hook Vocal Even",      comp(-24, 4, 4, 70, knee=6, style=1, makeup=4)),
        ("Spoken Word",          comp(-26, 3.5, 10, 120, knee=8, makeup=4)),
    ])
    add(C, "Drums", [
        ("Hat Control",          comp(-20, 3, 2, 40, knee=4, hpf=200, makeup=2)),
        ("Room Mic Crush",       comp(-38, 12, 0.5, 120, knee=0, style=2, mix=50, makeup=14)),
        ("Boom Bap Breaks",      comp(-22, 4, 10, 90, knee=4, style=2, makeup=3)),
        ("Clap Thicken",         comp(-26, 5, 5, 60, knee=3, makeup=4)),
    ])
    add(C, "Bass", [
        ("Bass Guitar Even",     comp(-24, 4, 10, 120, knee=6, makeup=3.5)),
        ("Synth Bass Pump",      comp(-24, 6, 2, 60, knee=2, style=2, makeup=5)),
        ("Upright Bass Natural", comp(-20, 2.5, 20, 150, knee=10, makeup=2)),
        ("808 Glue",             comp(-20, 3, 40, 250, knee=8, style=1, makeup=2.5)),
        ("Sub Tamer",            comp(-18, 6, 5, 120, knee=4, makeup=2)),
        ("Bass Parallel Thick",  comp(-36, 10, 2, 80, knee=2, mix=40, style=2, makeup=12)),
    ])
    add(C, "Instruments", [
        ("Piano Even",           comp(-22, 2.5, 20, 150, knee=10, makeup=2)),
        ("Rhodes Sustain",       comp(-26, 3, 15, 200, knee=8, style=1, makeup=3.5)),
        ("Guitar Strum Even",    comp(-22, 3, 8, 100, knee=6, makeup=3)),
        ("Horn Control",         comp(-20, 3, 5, 80, knee=6, makeup=2.5)),
        ("Strings Natural",      comp(-18, 2, 30, 250, knee=12, style=1, makeup=1.5)),
        ("Pluck Snap",           comp(-24, 4, 20, 60, knee=4, style=2, makeup=3)),
    ])
    add(C, "Mix Bus", [
        ("Boom Bap Bus",         comp(-14, 2.5, 30, 200, knee=6, hpf=80, style=1, makeup=1)),
        ("Lo-Fi Squash Bus",     comp(-22, 4, 10, 300, knee=6, style=1, mix=60, makeup=3)),
        ("Trap Bus Punch",       comp(-14, 3, 20, 100, knee=4, hpf=100, style=2, makeup=1)),
        ("Slow Glue",            comp(-12, 2, 30, 600, knee=10, hpf=60, style=1)),
        ("Fast Glue",            comp(-12, 2, 10, 100, knee=8, hpf=60, style=1)),
    ])
    add(C, "Utility", [
        ("Gentle Leveler",       comp(-18, 1.5, 30, 300, knee=12, makeup=1)),
        ("Hard Limit-ish",       comp(-10, 20, 0.2, 80, knee=0)),
        ("Sidechain Ready",      comp(-30, 6, 1, 150, knee=2, hpf=20)),
        ("De-Pump Slow",         comp(-20, 2, 50, 800, knee=12, makeup=1.5)),
        ("Transient Keep",       comp(-24, 3, 40, 100, knee=6, makeup=2.5)),
        ("Parallel Blend 50",    comp(-34, 8, 3, 80, knee=2, mix=50, makeup=12)),
        ("Low-Cut Detector",     comp(-20, 3, 10, 120, knee=6, hpf=150, makeup=2)),
    ])
    add(C, "Boom Bap", [
        ("Knock The Kick",       comp(-20, 5, 30, 70, knee=3, style=2, makeup=3)),
        ("Snare Smack",          comp(-24, 6, 10, 60, knee=2, style=2, makeup=4)),
        ("Break Bus Grit",       comp(-26, 6, 3, 80, knee=2, style=2, mix=60, makeup=7)),
        ("Sample Pump",          comp(-26, 5, 5, 180, knee=4, style=1, makeup=5)),
        ("Dusty Glue",           comp(-18, 3, 30, 250, knee=8, style=1, makeup=2)),
        ("SP Squash",            comp(-34, 10, 1, 90, knee=0, style=2, mix=45, makeup=11)),
        ("Rap Vocal Boom Bap",   comp(-26, 5, 3, 60, knee=3, style=2, makeup=7)),
        ("Bassline Sit",         comp(-22, 4, 15, 140, knee=6, makeup=3)),
    ])
    add(C, "Trap & Modern", [
        ("808 Smash",            comp(-26, 8, 20, 150, knee=2, style=2, makeup=6)),
        ("Trap Vocal Loud",      comp(-30, 6, 1, 40, knee=2, style=2, makeup=11)),
        ("Hi-Hat Tight",         comp(-22, 4, 0.5, 30, knee=2, hpf=300, makeup=2.5)),
        ("Melodic Rap Smooth",   comp(-26, 4, 6, 90, knee=6, style=1, makeup=5)),
        ("Drill Snare",          comp(-22, 6, 4, 50, knee=2, style=2, makeup=4)),
        ("Rage Bus",             comp(-20, 5, 5, 80, knee=2, style=2, makeup=4)),
        ("Pluggnb Glue",         comp(-16, 2.5, 20, 200, knee=8, style=1, makeup=1.5)),
        ("Clap Punch",           comp(-24, 6, 8, 50, knee=2, style=2, makeup=4)),
    ])
    add(C, "Character", [
        ("Opto Smooth",          comp(-22, 3, 25, 400, knee=12, style=1, makeup=3)),
        ("FET Bite",             comp(-26, 8, 0.4, 60, knee=1, style=2, makeup=7)),
        ("VCA Clean",            comp(-20, 4, 5, 100, knee=4, makeup=3)),
        ("Vari-Mu Warm",         comp(-18, 2, 20, 350, knee=12, style=1, makeup=2)),
        ("All Buttons Mode",     comp(-36, 20, 0.2, 60, knee=0, style=2, mix=55, makeup=16)),
        ("Breathing Pump",       comp(-28, 6, 1, 300, knee=2, style=2, makeup=6)),
        ("Soft Knee Silk",       comp(-24, 2.5, 15, 200, knee=18, style=1, makeup=3)),
        ("Pinned Needle",        comp(-40, 10, 1, 100, knee=2, style=2, mix=30, makeup=12)),
    ])
    add(C, "Samples & Loops", [
        ("Soul Loop Even",       comp(-22, 2.5, 20, 200, knee=8, style=1, makeup=2.5)),
        ("Chop Punch",           comp(-24, 4, 15, 80, knee=4, style=2, makeup=3.5)),
        ("Loop Glue",            comp(-18, 2, 30, 250, knee=8, style=1, makeup=1.5)),
        ("Vinyl Loop Lift",      comp(-30, 4, 10, 200, knee=6, makeup=6)),
        ("Drum Loop Smack",      comp(-26, 6, 5, 70, knee=2, style=2, makeup=5)),
        ("Loop Parallel Grit",   comp(-36, 12, 1, 80, knee=0, style=2, mix=35, makeup=13)),
        ("Quiet Loop Bring Up",  comp(-34, 3, 15, 200, knee=8, makeup=8)),
        ("Jazz Loop Gentle",     comp(-20, 1.8, 25, 250, knee=12, style=1, makeup=1.5)),
    ])

    # measured makeup corrections (host_test loudness change on the mix-level test signal)
    MK = {"Room Mic Crush": 1.6, "Clap Thicken": 1.7, "Rhodes Sustain": 2.2, "Sidechain Ready": 11.5, "Knock The Kick": -1.6, "Sample Pump": 2.4,
          "Melodic Rap Smooth": 1.3, "Breathing Pump": 2.8, "Vinyl Loop Lift": 2.5, "Quiet Loop Bring Up": 1.5}
    for c, n, v in C[16:]:
        if n in MK: v["makeup"] = round(v["makeup"] + MK[n], 1)

    # ------------------------------------------------------------------------------------------------ De-esser
    D = g["DEESS"]
    add(D, "Vocals", [("Rap Ad-Libs", ds(6500, -34, 10, 40)), ("Whisper Vocal", ds(7500, -38, 8, 60))])
    add(D, "Instruments", [
        ("Cymbal Wash Tame", ds(7000, -30, 6, 60, mode=1)), ("Shaker Soften", ds(8500, -32, 6, 40, mode=1)),
        ("Bright Piano", ds(4500, -28, 4, 80, mode=1)), ("Strings Rosin", ds(5500, -30, 4, 70)),
        ("Flute Breath", ds(6000, -32, 6, 60)),
    ])
    add(D, "Mix Bus", [
        ("Master Gentle", ds(7000, -22, 2, 100, mode=1)), ("Beat Bus Tame", ds(8000, -26, 3, 80, mode=1)),
        ("Lo-Fi Bus Soft", ds(6000, -26, 4, 100, mode=1)), ("Vocal Bus", ds(6500, -28, 4, 60)),
        ("Bright Mix Fix", ds(9000, -26, 4, 90, mode=1)), ("Hi-Hat Heavy Mix", ds(9500, -28, 5, 60, mode=1)),
        ("Subtle Polish", ds(7500, -20, 2, 120, mode=1)),
    ])
    for cat, base in (("Male Vocals", 5000), ("Female Vocals", 7000), ("Rap", 6000)):
        add(D, cat, [
            ("Light", ds(base, -24, 3, 70)), ("Medium", ds(base, -30, 6, 50)), ("Heavy", ds(base, -36, 10, 40)),
            ("Fast Rapper" if cat == "Rap" else "Fast Phrases", ds(base, -30, 6, 25)),
            ("Wide Band", ds(base, -30, 5, 50, mode=1)), ("Bright Mic", ds(base + 1000, -32, 7, 45)),
            ("Dark Mic", ds(base - 1000, -30, 5, 55)), ("Gentle Smooth", ds(base, -28, 4, 120)),
        ])
    add(D, "Sibilance Ranges", [
        (f"Focus {f / 1000:g}k", ds(f, -30, 6, 50)) for f in (3500, 4500, 5500, 6500, 7500, 8500, 9500, 11000)])
    add(D, "Drums & Cymbals", [
        ("Hat Harshness", ds(8000, -30, 6, 30, mode=1)), ("Ride Ping", ds(6500, -30, 5, 50, mode=1)),
        ("Crash Tame", ds(7500, -32, 8, 80, mode=1)), ("Overhead Smooth", ds(9000, -26, 4, 60, mode=1)),
        ("Snare Wires", ds(5500, -30, 5, 40)), ("Clap Sizzle", ds(7000, -30, 5, 40)),
        ("Lo-Fi Hat Soften", ds(6000, -34, 8, 50, mode=1)), ("Trap Hat Roll", ds(10000, -30, 6, 20, mode=1)),
    ])
    add(D, "Samples", [
        ("Vocal Chop Ess", ds(6500, -32, 8, 40)), ("Soul Sample Hiss", ds(8000, -30, 6, 80, mode=1)),
        ("Bright Loop", ds(7500, -28, 5, 60, mode=1)), ("Vinyl Crackle Tame", ds(9000, -32, 6, 40, mode=1)),
        ("Old Record Harsh", ds(4500, -30, 5, 60, mode=1)), ("Choir Sample", ds(6500, -30, 6, 60)),
        ("Horn Sample Edge", ds(3500, -30, 4, 60)), ("Speech Sample", ds(5500, -32, 7, 40)),
    ])

    # ------------------------------------------------------------------------------------------------ Saturator
    S = g["SAT"]
    add(S, "Vocals", [
        ("Rap Grit", sat(2, 12, 0.2, mix=40)), ("Tape Vocal", sat(0, 7, 0.05)), ("Fuzz Ad-Lib", sat(3, 18, 0.2, mix=45)),
        ("Lo-Fi Vocal", sat(0, 12, -0.4)), ("Vocal Parallel Heat", sat(1, 16, 0.1, mix=30)), ("Radio Vocal", sat(2, 14, 0.4)),
    ])
    add(S, "Drums", [
        ("Break Warmth", sat(0, 8, -0.1)), ("Hat Sizzle", sat(2, 8, 0.5, mix=40)), ("Boom Bap Bus", sat(1, 10, -0.05)),
        ("Clap Crunch", sat(2, 14, 0.2, mix=60)), ("Room Fuzz", sat(3, 16, -0.1, mix=30)),
    ])
    add(S, "Bass", [
        ("808 Warm Tube", sat(1, 10, 0.0)), ("808 Phone Speaker", sat(2, 20, 0.45, mix=60)), ("Bass Tape Round", sat(0, 8, -0.2)),
        ("Sub Harmonics", sat(1, 18, 0.1, mix=50)), ("Rage 808", sat(3, 26, 0.2)),
    ])
    add(S, "Instruments", [
        ("Rhodes Bark", sat(1, 12, 0.15)), ("Guitar Amp Push", sat(2, 14, 0.1)), ("Organ Drive", sat(1, 16, 0.0)),
        ("Synth Pad Warm", sat(0, 6, -0.15)), ("Horn Heat", sat(1, 9, 0.1)), ("Piano Felt", sat(0, 6, -0.35)),
    ])
    add(S, "Mix Bus", [
        ("Lo-Fi Bus", sat(0, 9, -0.35)), ("Console Sum", sat(1, 3, 0.0)), ("Transistor Bus", sat(2, 4, 0.05)),
        ("Hot Tape Bus", sat(0, 9, 0.0)), ("Gentle Tube Bus", sat(1, 4, 0.0)),
    ])
    add(S, "Creative", [
        ("Blown Speaker", sat(3, 30, 0.4)), ("Bitten Radio", sat(2, 22, 0.6)), ("Dark Fuzz", sat(3, 22, -0.6)),
        ("Broken Tape", sat(0, 24, -0.5)), ("Half Wet Fuzz", sat(3, 20, 0.0, mix=50)), ("Toy Amp", sat(2, 18, 0.7, mix=70)),
        ("Wall Of Grit", sat(3, 28, 0.1, mix=60)),
    ])
    for cat, mode in (("Tape", 0), ("Tube", 1), ("Transistor", 2), ("Fuzz", 3)):
        add(S, cat, [
            ("Kiss", sat(mode, 2, 0.0)), ("Warm", sat(mode, 6, -0.1)), ("Push", sat(mode, 10, 0.0)), ("Hot", sat(mode, 16, 0.1)),
            ("Driven", sat(mode, 22, 0.1)), ("Dark", sat(mode, 12, -0.5)), ("Bright", sat(mode, 12, 0.5)), ("Parallel", sat(mode, 20, 0.0, mix=35)),
        ])

    # ------------------------------------------------------------------------------------------------ Reverb
    V = g["VERB"]
    add(V, "Vocals", [
        ("Rap Vocal Plate", rv(1, 40, 1.2, 30, 7000, 300, 12, mod=15)), ("Hook Hall", rv(2, 60, 2.2, 50, 6500, 250, 18)),
        ("R&B Vocal Space", rv(3, 70, 3.5, 70, 6000, 250, 18, mod=40)), ("Ad-Lib Wash", rv(2, 80, 4, 20, 5000, 300, 30)),
        ("Dry Vocal Air", rv(0, 15, 0.3, 5, 10000, 300, 8, mod=10)),
    ])
    add(V, "Drums", [
        ("Boom Bap Room", rv(0, 40, 0.7, 5, 7000, 150, 15, mod=10)), ("Clap Hall", rv(2, 60, 1.8, 10, 7000, 300, 20)),
        ("Gated Snare 80s", rv(1, 70, 0.5, 0, 9000, 200, 30, mod=5)), ("Hat Shimmer", rv(1, 35, 1.0, 20, 11000, 600, 12)),
        ("Kick Room Short", rv(0, 25, 0.3, 0, 5000, 60, 10, mod=5)),
    ])
    add(V, "Spaces", [
        ("Church", rv(2, 95, 5, 40, 6000, 120, 30)), ("Cathedral", rv(2, 100, 8, 60, 5000, 100, 35)),
        ("Tiled Bathroom", rv(0, 25, 1.2, 0, 11000, 150, 25, mod=10)), ("Parking Garage", rv(0, 70, 2.5, 15, 6000, 150, 25)),
        ("Cave", rv(3, 90, 6, 80, 4000, 150, 30, mod=50)),
    ])
    add(V, "Sends (100% wet)", [
        ("Send Short Plate", rv(1, 35, 1.0, 15, 8000, 300, 100, mod=15)), ("Send Long Hall", rv(2, 85, 4, 50, 6000, 250, 100)),
        ("Send Space", rv(3, 90, 6, 60, 5000, 300, 100, mod=50)), ("Send Drum Room", rv(0, 40, 0.6, 5, 8000, 150, 100, mod=10)),
        ("Send Vocal Plate", rv(1, 50, 1.8, 40, 7500, 250, 100, mod=20)),
    ])
    add(V, "Boom Bap & Soul", [
        ("Dusty Chamber", rv(0, 55, 1.4, 20, 5000, 200, 20, mod=20)), ("Soul Plate", rv(1, 55, 2.0, 30, 6000, 200, 18)),
        ("Basement Room", rv(0, 35, 0.8, 8, 4500, 150, 18, mod=10)), ("Horn Hall", rv(2, 65, 2.0, 30, 6000, 200, 20)),
        ("Old Spring-ish", rv(1, 30, 1.6, 10, 4000, 400, 22, mod=60)), ("Jazz Club", rv(0, 50, 1.1, 15, 6000, 180, 16)),
        ("Rhodes Glow", rv(1, 60, 2.5, 30, 5500, 200, 25, mod=40)), ("Sample Glue", rv(0, 30, 0.6, 5, 6000, 200, 10, mod=10)),
    ])
    add(V, "Trap & Melodic", [
        ("Melodic Rap Hall", rv(2, 75, 3, 60, 6000, 250, 20, mod=40)), ("Bell Space", rv(3, 90, 7, 40, 6000, 300, 30, mod=50)),
        ("Pluck Tail", rv(1, 60, 2.5, 20, 7000, 300, 22)), ("808 Pad Wash", rv(3, 100, 10, 80, 4500, 400, 25, mod=60)),
        ("Trap Clap Space", rv(2, 55, 1.5, 10, 8000, 300, 18)), ("Rage Lead Room", rv(0, 45, 1.0, 10, 8000, 300, 15)),
        ("Pluggnb Shimmer", rv(3, 80, 5, 40, 7000, 300, 30, mod=50)), ("Dark Trap Hall", rv(2, 80, 3.5, 40, 4000, 200, 22)),
    ])
    add(V, "Instruments", [
        ("Piano Hall", rv(2, 70, 2.4, 20, 6500, 120, 22)), ("Strings Hall", rv(2, 85, 3.2, 30, 6000, 100, 25)),
        ("Guitar Room", rv(0, 35, 0.9, 10, 7000, 150, 18)), ("Rhodes Plate", rv(1, 50, 1.8, 20, 6000, 200, 20, mod=30)),
        ("Pad Space", rv(3, 95, 8, 50, 5000, 250, 35, mod=60)), ("Flute Chamber", rv(0, 55, 1.6, 20, 7000, 200, 20)),
        ("Organ Church", rv(2, 95, 4.5, 30, 5500, 100, 25)), ("Mallet Shine", rv(1, 55, 2.2, 20, 9000, 300, 22)),
    ])
    add(V, "Ambient", [
        ("Frozen Air", rv(3, 100, 20, 100, 4000, 300, 50, mod=80)), ("Distant Dream", rv(3, 95, 12, 120, 3500, 400, 45, mod=70)),
        ("Shimmer Cloud", rv(3, 100, 15, 60, 8000, 500, 40, mod=80)), ("Dark Void", rv(3, 100, 16, 80, 2000, 200, 45, mod=60)),
        ("Slow Bloom", rv(2, 100, 9, 150, 5000, 250, 40, mod=50)), ("Underwater", rv(3, 80, 6, 40, 1500, 150, 40, mod=70)),
        ("Wide Mist", rv(3, 90, 8, 60, 6000, 300, 35, width=100, mod=60)), ("Sky Pad", rv(3, 100, 14, 90, 6000, 400, 50, mod=60)),
    ])
    add(V, "Utility", [
        ("Tiny Room Glue", rv(0, 10, 0.2, 0, 8000, 200, 8, mod=5)), ("Mono Room", rv(0, 30, 0.6, 5, 7000, 200, 15, width=0, mod=10)),
        ("Narrow Plate", rv(1, 45, 1.5, 20, 7000, 250, 15, width=40)), ("Dark Short", rv(0, 30, 0.5, 5, 3000, 150, 15)),
        ("Bright Short", rv(0, 30, 0.5, 5, 12000, 300, 12)), ("Predelay Slap", rv(0, 25, 0.4, 120, 7000, 300, 18)),
        ("Big Predelay Hall", rv(2, 70, 2.5, 200, 6000, 250, 20)), ("No Low End Hall", rv(2, 70, 2.5, 40, 6500, 600, 20)),
    ])

    # ------------------------------------------------------------------------------------------------ Delay
    L = g["DELAY"]
    add(L, "Vocals", [
        ("Hook Dotted Echo", dl("1/8D", fb=30, mix=18, lc=300, hc=5500, duck=50)),
        ("Rap Vocal Tail", dl("1/4", fb=20, mix=12, lc=350, hc=5000, duck=60)),
        ("Melodic Rap Wide", dl("1/8", fb=35, mix=20, lc=300, hc=6000, duck=40, spread=20)),
        ("End Of Line Throw", dl("1/2", fb=45, mix=30, lc=400, hc=4500, duck=30)),
    ])
    add(L, "Rhythmic", [
        ("1/4 Ping-Pong", dl("1/4", fb=35, mix=20)), ("1/16 Triplet Roll", dl("1/16T", fb=40, mix=20, hc=7000)),
        ("Dotted Quarter", dl("1/4D", fb=35, mix=20)), ("Half Note Space", dl("1/2", fb=40, mix=20, hc=6000)),
        ("Stereo Eighths", dl("1/8", fb=30, mix=20, mode=0, spread=30)),
    ])
    add(L, "Character", [
        ("Space Echo", dl(ms=280, fb=55, mix=25, lc=200, hc=3500, warmth=70, wow=40, mode=2)),
        ("Lo-Fi Warble", dl("1/8D", fb=45, mix=25, hc=3000, warmth=60, wow=60)),
        ("Dark Tape", dl("1/4", fb=50, mix=22, lc=200, hc=2500, warmth=80, wow=25)),
    ])
    add(L, "Sends (100% wet)", [
        ("Send 1/8", dl("1/8", fb=30, mix=100, lc=250, hc=6000)), ("Send 1/2", dl("1/2", fb=40, mix=100, lc=250, hc=5500)),
        ("Send Tape", dl(ms=350, fb=45, mix=100, lc=200, hc=4000, warmth=60, wow=30)),
        ("Send Dub", dl("1/4D", fb=65, mix=100, lc=300, hc=3000, warmth=50, wow=20)),
        ("Send Slapback", dl(ms=110, fb=10, mix=100, lc=300, hc=5000, mode=2)),
        ("Send Triplet", dl("1/8T", fb=35, mix=100, lc=250, hc=6000)),
    ])
    add(L, "Boom Bap & Soul", [
        ("Horn Stab Echo", dl("1/8D", fb=30, mix=18, lc=300, hc=4500, warmth=40)),
        ("Snare Throw", dl("1/4", fb=25, mix=20, lc=400, hc=4000, warmth=40, mode=2)),
        ("Dusty Rhodes Echo", dl("1/8", fb=35, mix=18, hc=3500, warmth=55, wow=20)),
        ("Soul Vocal Chop Echo", dl("1/4D", fb=35, mix=20, lc=300, hc=4500, warmth=45, wow=15)),
        ("Scratch Echo", dl("1/16", fb=30, mix=18, lc=400, hc=5000)),
        ("Basement Slap", dl(ms=90, fb=15, mix=18, lc=250, hc=4000, warmth=50, mode=2)),
        ("Jazz Guitar Echo", dl("1/4", fb=30, mix=18, hc=5000, warmth=45, wow=10)),
        ("SP Echo Loop", dl("1/8", fb=55, mix=22, lc=300, hc=3000, warmth=70, wow=25)),
    ])
    add(L, "Trap & Melodic", [
        ("Bell Dotted", dl("1/8D", fb=40, mix=22, hc=8000, spread=20)), ("Pluck Triplets", dl("1/8T", fb=40, mix=22, hc=7000)),
        ("Melody Wide", dl("1/4", fb=45, mix=22, mode=0, spread=40)), ("Trap Vocal Slap", dl(ms=95, fb=10, mix=14, lc=300, hc=6000, mode=2)),
        ("Rage Lead Echo", dl("1/16", fb=35, mix=18, hc=9000)), ("Pluggnb Wash", dl("1/4D", fb=55, mix=28, hc=6000, wow=20, duck=20)),
        ("Drill Hat Echo", dl("1/16T", fb=25, mix=15, lc=500, hc=9000)), ("808 Pre-Echo", dl("1/16", fb=15, mix=12, lc=80, hc=2000, mode=2)),
    ])
    add(L, "Instruments", [
        ("Guitar Dotted", dl("1/8D", fb=40, mix=25, warmth=30)), ("Piano Space", dl("1/4", fb=35, mix=18, hc=6000)),
        ("Synth Lead Echo", dl("1/8", fb=40, mix=22)), ("Pad Long Echo", dl("1/2", fb=55, mix=25, hc=5000, wow=20)),
        ("Flute Echo", dl("1/4D", fb=35, mix=20, hc=6500)), ("Keys Ping-Pong", dl("1/8", fb=35, mix=20)),
        ("Horn Doubler", dl(ms=25, fb=0, mix=25, mode=0, spread=10, wow=15)), ("Strings Ambience", dl("1/4", fb=40, mix=15, hc=5000, warmth=30)),
    ])
    add(L, "Creative", [
        ("Runaway Feedback", dl("1/8", fb=90, mix=30, hc=4000, warmth=70, wow=30)),
        ("Pitch Wobble Echo", dl("1/4", fb=45, mix=30, warmth=40, wow=90)),
        ("Telephone Echo", dl("1/8D", fb=45, mix=30, lc=800, hc=2500)),
        ("Ghost Repeats", dl("1/16", fb=70, mix=20, lc=600, hc=3000, warmth=50)),
        ("Bar Long Echo", dl("1/1", fb=55, mix=25, hc=5000)),
        ("Chorus Echo", dl(ms=30, fb=30, mix=35, mode=0, spread=25, wow=60)),
        ("Ducked Wash", dl("1/4", fb=70, mix=40, duck=80, hc=5000)),
        ("Comb Metal", dl(ms=8, fb=80, mix=35, mode=2)),
    ])
    add(L, "Utility", [
        ("Slap 80ms", dl(ms=80, fb=0, mix=20, mode=2)), ("Slap 120ms", dl(ms=120, fb=0, mix=20, mode=2)),
        ("Haas Wide 15ms", dl(ms=15, fb=0, mix=35, mode=0, spread=15, wow=0, warmth=0)),
        ("Clean 1/4", dl("1/4", fb=30, mix=20, warmth=0, wow=0)), ("Clean 1/8", dl("1/8", fb=30, mix=20, warmth=0, wow=0)),
        ("Mono 1/4", dl("1/4", fb=30, mix=20, mode=2)), ("Ducked 1/4", dl("1/4", fb=35, mix=22, duck=70)),
        ("Short Room Echo", dl(ms=45, fb=20, mix=15, mode=0, spread=10)),
    ])

    # ------------------------------------------------------------------------------------------------ Limiter
    LI = g["LIMIT"]
    add(LI, "Mastering", [("Gentle Master", lm(2, -1.0, 120)), ("Boom Bap Master", lm(6, -0.8, 80)), ("Lo-Fi Master", lm(3, -1.0, 150))])
    add(LI, "Mixing", [("Bus Safety", lm(0, -1.0, 80))])
    groups = {
        "Streaming": [("Spotify", lm(5, -1.0, 80)), ("Apple Music", lm(4, -1.0, 90)), ("YouTube", lm(5, -1.0, 80)), ("SoundCloud", lm(8, -0.8, 60)),
                      ("Tidal", lm(3, -1.0, 100)), ("Amazon", lm(5, -2.0, 80)), ("Podcast", lm(6, -1.0, 100)), ("Club USB", lm(7, -0.3, 60))],
        "Genres": [("Trap", lm(10, -0.5, 40)), ("Drill", lm(10, -0.5, 35)), ("Rage", lm(12, -0.3, 30)), ("R&B", lm(5, -1.0, 100)),
                   ("Jazz Rap", lm(3, -1.0, 120)), ("Lo-Fi", lm(3, -1.0, 140)), ("Pop", lm(8, -0.8, 60)), ("Gospel", lm(5, -1.0, 100))],
        "Drums": [("Kick Peak", lm(4, -1.0, 20, tp=0)), ("Snare Peak", lm(5, -1.0, 25, tp=0)), ("Drum Loop Loud", lm(8, -1.0, 30, tp=0)),
                  ("Break Smash", lm(14, -1.0, 15, tp=0, auto=0)), ("Clap Shave", lm(4, -2.0, 20, tp=0)), ("Hat Tamer", lm(3, -4.0, 15, tp=0)),
                  ("Percussion", lm(4, -2.0, 25, tp=0)), ("Drum Bus Glue", lm(4, -1.0, 60))],
        "Bass & 808": [("808 Even", lm(5, -1.0, 40, tp=0)), ("808 Loud", lm(9, -1.0, 30, tp=0)), ("Sub Control", lm(4, -2.0, 80, tp=0)),
                       ("Bass Guitar", lm(4, -1.5, 60)), ("Synth Bass", lm(6, -1.0, 40, tp=0)), ("Bassline Peak", lm(3, -1.0, 60)),
                       ("808 Distort Safe", lm(10, -1.0, 25, tp=0, auto=0)), ("Upright Bass", lm(3, -2.0, 90))],
        "Vocals": [("Rap Vocal Loud", lm(6, -2.0, 40)), ("Ad-Libs", lm(8, -3.0, 30)), ("Hook", lm(5, -2.0, 50)), ("Singing", lm(3, -2.0, 80)),
                   ("Spoken Word", lm(5, -2.0, 70)), ("Vocal Bus", lm(3, -1.5, 60)), ("Backing Vocals", lm(4, -4.0, 60)), ("Whisper Lift", lm(10, -6.0, 60))],
        "Instruments": [("Piano Peaks", lm(3, -2.0, 80)), ("Guitar Strum", lm(4, -2.0, 60)), ("Horns", lm(4, -2.0, 50)), ("Strings", lm(2, -2.0, 120)),
                        ("Synth Lead", lm(5, -2.0, 50)), ("Pads", lm(3, -3.0, 150)), ("Samples", lm(4, -1.5, 70)), ("Keys Bus", lm(3, -1.5, 80))],
        "Loudness Steps": [(f"+{i} dB Push", lm(i, -1.0, 80)) for i in (1, 2, 3, 4, 6, 8, 10, 12)],
        "Character": [("Punchy Slow Release", lm(6, -1.0, 300)), ("Fast & Aggressive", lm(10, -0.5, 10, auto=0)), ("Smooth Auto", lm(6, -1.0, 80)),
                      ("Pumping", lm(14, -1.0, 150, auto=0)), ("Transparent High Ceiling", lm(2, -0.1, 100)), ("Old School (No True Peak)", lm(7, -0.3, 60, tp=0)),
                      ("Headroom -6", lm(0, -6.0, 80)), ("Headroom -3", lm(0, -3.0, 80))],
    }
    for cat, items in groups.items(): add(LI, cat, items)

    # ------------------------------------------------------------------------------------------------ Clipper
    K = g["CLIP"]
    add(K, "808", [("808 Soft Round", cl(5, 2, ceil=-1.0, os=3)), ("Trap 808 Hard", cl(10, 0, 10, -1.0, os=3)), ("808 Tape", cl(8, 4, ceil=-1.0, os=2)),
                   ("Drill 808 Slide", cl(9, 1, ceil=-1.0, os=3, split=1))])
    add(K, "Mix", [("Bass Guitar Grit", cl(8, 3, ceil=-1.0, auto=1)), ("Keys Warmth", cl(4, 4, ceil=-2.0, auto=1)), ("Bus Clip Glue", cl(3, 1, ceil=-1.0))])
    add(K, "Creative", [("Fuzz Box", cl(20, 0, 0, -3.0, auto=1)), ("Broken Speaker", cl(22, 3, ceil=-3.0, os=0, auto=1)),
                        ("Gated Crunch", cl(16, 0, 0, -6.0, auto=1)), ("Half Wet Smash", cl(18, 0, 0, -1.0, mix=50)), ("Tape Melt", cl(16, 4, ceil=-1.0, auto=1))])
    add(K, "Vocals", [("Rap Vocal Edge", cl(4, 2, ceil=-3.0, auto=1)), ("Ad-Lib Distort", cl(14, 3, ceil=-3.0, auto=1)), ("Rage Vocal", cl(18, 0, 10, -3.0, auto=1)),
                      ("Vocal Peak Tame", cl(2, 1, ceil=-2.0)), ("Telephone Clip", cl(12, 0, 0, -6.0, os=0, auto=1)), ("Warm Vocal", cl(5, 4, ceil=-2.0, auto=1)),
                      ("Hook Loud", cl(5, 1, ceil=-1.5, os=3)), ("Parallel Vocal Crunch", cl(16, 3, ceil=-3.0, mix=30))])
    add(K, "Boom Bap", [("SP Kick Knock", cl(7, 0, 10, -1.0, os=1)), ("Snare Splat", cl(9, 3, ceil=-1.0)), ("Break Crush", cl(12, 3, ceil=-1.0, os=1, mix=70)),
                        ("Dusty Bus", cl(5, 4, ceil=-1.0)), ("Loop Grit", cl(8, 3, ceil=-1.0, auto=1)), ("Boom Bap Master", cl(5, 3, ceil=-0.5, os=3)),
                        ("Chop Crunch", cl(10, 0, 20, -1.0, os=0, auto=1)), ("MPC Hot", cl(6, 1, ceil=-1.0, os=1))])
    add(K, "Trap & Rage", [("Trap Bus", cl(6, 0, 20, -0.5, os=3)), ("Rage Master", cl(9, 0, 10, -0.3, os=3)), ("Clap Splat", cl(8, 0, 10, -1.0, os=3)),
                           ("Hat Bite", cl(4, 0, 20, -2.0, os=2)), ("808 + Kick Bus", cl(7, 1, ceil=-1.0, os=3, split=2)), ("Drill Drums", cl(8, 0, 15, -0.8, os=3)),
                           ("Rage Synth Fuzz", cl(20, 0, 0, -3.0, auto=1, os=2)), ("Pluggnb Soft", cl(3, 2, ceil=-1.0, os=3))])
    add(K, "Gain Staging", [(f"+{i} dB Into Clip", cl(i, 1, ceil=-1.0, os=3)) for i in (1, 2, 3, 4, 6, 8, 10, 12)])
    add(K, "Shapes", [("Hard Edge", cl(6, 0, 0, -1.0)), ("Hard Knee 30", cl(6, 0, 30, -1.0)), ("Smooth", cl(6, 1, ceil=-1.0)),
                      ("Soft", cl(6, 2, ceil=-1.0)), ("Analog", cl(6, 3, ceil=-1.0)), ("Tape", cl(6, 4, ceil=-1.0)),
                      ("Analog Split 120", cl(6, 3, ceil=-1.0, split=3)), ("Tape Split 250", cl(6, 4, ceil=-1.0, split=5))])

    # ------------------------------------------------------------------------------------------------ Duck
    U = g["DUCK"]
    add(U, "Tempo", [("1/16 Groove Light", dk(0, 40, 25, rate=4))])
    add(U, "Kick", [("Kick Light Touch", dk(1, 40, 25)), ("Kick Hard Pump", dk(1, 100, 55)), ("808 Clear Kick", dk(1, 70, 20))])
    groups = {
        "Boom Bap": [("Sample Under Kick", dk(1, 45, 35)), ("Loop Breathe", dk(1, 55, 50)), ("Bassline Room", dk(1, 65, 30)), ("Soul Pump", dk(0, 45, 55)),
                     ("Horn Duck", dk(1, 35, 30)), ("Dusty Bus Bounce", dk(1, 25, 40)), ("Snare Breath", dk(0, 30, 40, rate=1)), ("Head Nod", dk(0, 35, 60))],
        "Trap": [("808 Kick Clear", dk(1, 90, 15)), ("Melody Bounce", dk(1, 40, 30)), ("Pad Breath", dk(1, 60, 45)), ("Bell Pump", dk(0, 40, 30, rate=3)),
                 ("Hat Pulse", dk(0, 35, 20, rate=4)), ("Vocal Space", dk(1, 25, 30)), ("Synth Bounce", dk(0, 55, 35, rate=3)), ("Trap Bus Bounce", dk(1, 30, 30))],
        "House & Dance": [("Classic French Pump", dk(0, 90, 55)), ("Disco Filter Pump", dk(0, 70, 50)), ("Deep House Breath", dk(0, 50, 50)),
                          ("Bass Under Kick", dk(1, 90, 25)), ("Chord Stab Pump", dk(0, 80, 40)), ("Garage Shuffle", dk(0, 55, 30, rate=3)),
                          ("Big Room Pump", dk(0, 100, 50)), ("Club Bus", dk(1, 35, 35))],
        "Lo-Fi": [("Lo-Fi Breathe", dk(0, 35, 60)), ("Tape Pump", dk(0, 45, 70)), ("Rhodes Sway", dk(0, 30, 65, rate=1)), ("Jazz Loop Nudge", dk(1, 30, 40)),
                  ("Slow Wave", dk(0, 40, 85, rate=0)), ("Vinyl Pump", dk(0, 25, 55)), ("Gentle Kick Duck", dk(1, 30, 35)), ("Sleepy Swell", dk(0, 55, 80, rate=1))],
        "Instruments": [("Pad Under Vocal", dk(1, 40, 60)), ("Guitar Groove", dk(0, 35, 35, rate=3)), ("Piano Pulse", dk(0, 30, 40)), ("Strings Swell", dk(0, 60, 80, rate=1)),
                        ("Arp Pump", dk(0, 60, 30, rate=4)), ("Organ Swell", dk(0, 50, 70, rate=1)), ("Lead Bounce", dk(0, 35, 30, rate=3)), ("Choir Breath", dk(0, 45, 75))],
        "Reverb & FX": [("Reverb Pump", dk(0, 80, 50)), ("Delay Clear", dk(1, 70, 40)), ("Riser Pump", dk(0, 70, 35, rate=3)), ("Noise Swell", dk(0, 90, 85, rate=0)),
                        ("Wash Gate", dk(0, 100, 25, rate=4)), ("Ambience Kick Duck", dk(1, 80, 45)), ("Long Tail Breath", dk(0, 75, 80, rate=1)), ("Texture Rhythm", dk(0, 65, 30, rate=4))],
        "Rhythmic Gates": [("Quarter Gate", dk(0, 100, 15)), ("Eighth Gate", dk(0, 100, 15, rate=3)), ("Sixteenth Gate", dk(0, 100, 10, rate=4)),
                           ("Half Gate", dk(0, 100, 20, rate=1)), ("Bar Gate", dk(0, 100, 30, rate=0)), ("Soft Eighths", dk(0, 70, 25, rate=3)),
                           ("Soft Sixteenths", dk(0, 60, 20, rate=4)), ("Chop Gate", dk(0, 90, 10, rate=3))],
    }
    for cat, items in groups.items(): add(U, cat, items)

    # ------------------------------------------------------------------------------------------------ Gravity
    G = g["GRAVITY"]
    add(G, "Subtle", [("Barely There", gv(20, 200, 5, 150)), ("Soft Pull", gv(45, 120, 15, 150)), ("Warm Blend", gv(70, 100, 30, 150, mix=40)),
                      ("Tone Halo", gv(60, 150, 60, 200, mix=30)), ("Light Correct", gv(50, 60, 10, 120))])
    add(G, "Lock", [("Hard Lock", gv(100, 5, 20, 100)), ("Bass Lock", gv(100, 20, 20, 40)), ("Vocal Lock", gv(100, 15, 10, 150)), ("Sample Lock", gv(90, 30, 30, 150)),
                    ("Pad Lock", gv(100, 40, 40, 150))])
    add(G, "Creative", [("Robot Snap", gv(100, 0, 0, 100)), ("Dream Pull", gv(80, 600, 50, 150, mix=70)), ("Drone Field", gv(100, 300, 100, 80, mix=50)),
                        ("Ghost Harmonics", gv(100, 200, 80, 300, mix=35)), ("Melt", gv(100, 1500, 40, 150))])
    groups = {
        "Vocals": [("Rap Tune Light", gv(40, 80, 10, 150)), ("Hook Tune", gv(75, 40, 10, 150)), ("Melodic Rap Snap", gv(100, 10, 10, 150)), ("R&B Natural", gv(55, 100, 10, 150)),
                   ("Ad-Lib Tune", gv(80, 30, 15, 150)), ("Vocal Chop Key", gv(90, 30, 20, 150)), ("Choir Blend", gv(60, 150, 40, 150, mix=60)), ("Humming Glow", gv(70, 200, 50, 200, mix=50))],
        "Bass & 808": [("808 Gentle", gv(50, 60, 10, 40)), ("808 Snap", gv(100, 10, 10, 40)), ("Sub Tune", gv(90, 30, 5, 40)), ("Bass Guitar Tune", gv(70, 50, 15, 40)),
                       ("Bassline Key", gv(85, 40, 20, 40)), ("Sliding 808 Keep", gv(60, 150, 10, 40)), ("Synth Bass Lock", gv(100, 20, 20, 40)), ("Sub Harmonics", gv(80, 60, 60, 40, mix=50))],
        "Samples": [("Soul Sample Key", gv(80, 60, 30, 150)), ("Old Record Tune", gv(70, 80, 30, 150)), ("Loop Into Key", gv(90, 40, 30, 150)), ("Chop Tuner", gv(100, 20, 25, 150)),
                    ("Vinyl Drift Fix", gv(60, 300, 20, 150)), ("Horn Sample Key", gv(85, 40, 30, 200)), ("Choir Sample", gv(75, 120, 40, 150)), ("Field Recording Key", gv(100, 100, 80, 200, mix=50))],
        "Drums & Perc": [("Tom Tuner", gv(80, 30, 30, 80)), ("Kick Pitch", gv(70, 20, 20, 40)), ("Snare Ring Key", gv(70, 30, 50, 200, mix=60)), ("Perc In Key", gv(80, 30, 50, 200)),
                         ("Hat Tone", gv(60, 20, 70, 1000, mix=40)), ("Bell Tune", gv(100, 20, 30, 300)), ("Clap Tone", gv(60, 30, 60, 400, mix=40)), ("Rim Pitch", gv(80, 20, 40, 300))],
        "Instruments": [("Guitar Tune", gv(60, 60, 15, 80)), ("Strings Intonation", gv(50, 120, 15, 150)), ("Horn Tune", gv(60, 80, 15, 150)), ("Flute Tune", gv(60, 80, 10, 200)),
                        ("Synth Lead Snap", gv(100, 15, 10, 150)), ("Pad Key Glow", gv(80, 200, 50, 150, mix=60)), ("Keys Detune Fix", gv(50, 100, 15, 80)), ("Whistle Tune", gv(80, 40, 10, 300))],
        "Motion": [("Slow Settle", gv(100, 800, 20, 150)), ("Medium Settle", gv(100, 300, 20, 150)), ("Fast Settle", gv(100, 60, 20, 150)), ("Instant", gv(100, 0, 20, 150)),
                   ("Glide In", gv(80, 500, 10, 150)), ("Wobble Keep", gv(40, 1000, 10, 150)), ("Drift", gv(60, 2000, 20, 150)), ("Swing Into Key", gv(90, 200, 30, 150))],
        "Texture": [("Tone From Noise", gv(100, 20, 100, 100)), ("Harmonic Air", gv(80, 50, 90, 500, mix=40)), ("Metallic Key", gv(100, 10, 80, 200, mix=60)),
                    ("Organ Body", gv(100, 60, 70, 80, mix=50)), ("Glass", gv(100, 30, 90, 600, mix=50)), ("Breath To Tone", gv(90, 80, 100, 200, mix=60)),
                    ("Crackle To Key", gv(100, 20, 100, 400, mix=40)), ("Low Hum", gv(100, 60, 100, 40, mix=40))],
    }
    for cat, items in groups.items(): add(G, cat, items)

    # ------------------------------------------------------------------------------------------------ Mood
    M = g["MOOD"]
    add(M, "Major to Minor", [("Phrygian-ish Dark", md(1, glide=10)), ("Half Sad", md(0, mood=50)), ("Dorian Light", md(2, mood=60))])
    add(M, "Minor to Major", [("Half Happy", md(4, mood=50)), ("Picardy Moment", md(6, glide=120)), ("Major Slow Fade", md(4, glide=300)),
                              ("Dorian Glow", md(5, mood=70)), ("Soul Lift", md(4, mood=80, glide=60))])
    add(M, "Motion", [("Fast Flip", md(0, glide=0)), ("Slow Happy", md(4, glide=400)), ("Medium Morph", md(0, glide=120)), ("Halfway Drift", md(0, mood=50, glide=250)),
                      ("Breathing Mood", md(2, glide=200)), ("Third Glide", md(3, glide=200))])
    groups = {
        "Samples": [("Soul Sample Sad", md(0, floor=80)), ("Soul Sample Happy", md(4, floor=80)), ("Jazz Loop Dorian", md(2, floor=80)), ("Dark Loop", md(1, floor=80)),
                    ("Loop Third Flip", md(3, floor=80)), ("Loop Blend 50", md(0, mix=50, floor=80)), ("Loop Bright Third", md(6, floor=80)), ("Vinyl Sample Minor", md(0, glide=60, floor=100))],
        "Keys & Chords": [("Rhodes Minor", md(0, floor=60)), ("Piano Harmonic Minor", md(1, floor=60)), ("Organ Dorian", md(2, floor=60)), ("Chords Major", md(4, floor=60)),
                          ("Pad Sad", md(0, glide=150, floor=60)), ("Pad Happy", md(4, glide=150, floor=60)), ("Keys Third Only", md(3, floor=60)), ("Keys Minor Dorian", md(5, floor=60))],
        "Vocals": [("Choir Sad", md(0, glide=60)), ("Hum Flip", md(3, glide=60)), ("Vocal Chop Minor", md(0, glide=20)), ("Vocal Chop Major", md(4, glide=20)),
                   ("Harmony Dark", md(1, glide=40)), ("Gospel Lift", md(4, glide=80)), ("Soft Blend", md(0, mix=60, glide=60)), ("R&B Dorian", md(2, glide=40))],
        "Guitar & Strings": [("Guitar Minor", md(0, floor=70)), ("Guitar Major", md(4, floor=70)), ("Strings Harmonic", md(1, glide=80, floor=100)),
                             ("Strings Happy", md(4, glide=80, floor=100)), ("Nylon Dorian", md(2, floor=70)), ("Strum Third", md(3, floor=70)),
                             ("Cello Dark", md(1, floor=50)), ("Violin Bright", md(6, floor=150))],
        "Bass Safe": [("Bass Safe Sad", md(0, floor=200)), ("Bass Safe Happy", md(4, floor=200)), ("Bass Safe Dorian", md(2, floor=200)), ("Bass Safe Harmonic", md(1, floor=200)),
                      ("Bass Safe Third", md(3, floor=200)), ("Very Bass Safe", md(0, floor=400)), ("Full Range Sad", md(0, floor=20)), ("Full Range Happy", md(4, floor=20))],
        "Blend": [("Ghost Minor 25", md(0, mix=25)), ("Ghost Minor 50", md(0, mix=50)), ("Ghost Major 25", md(4, mix=25)), ("Ghost Major 50", md(4, mix=50)),
                  ("Mood 25", md(0, mood=25)), ("Mood 75", md(0, mood=75)), ("Bittersweet", md(0, mood=60, mix=70)), ("Ambiguous", md(3, mood=50, mix=60))],
        "Genres": [("Boom Bap Flip", md(0, glide=20, floor=80)), ("Lo-Fi Sad", md(0, glide=80, floor=60)), ("Trap Dark", md(1, glide=10, floor=150)),
                   ("Gospel Major", md(4, glide=40)), ("Neo-Soul Dorian", md(2, glide=40)), ("Drill Harmonic", md(1, glide=5, floor=150)),
                   ("Jazz Rap Dorian", md(5, glide=40)), ("Cinematic Minor", md(1, glide=200))],
    }
    for cat, items in groups.items(): add(M, cat, items)

    # ------------------------------------------------------------------------------------------------ Swing
    W = g["SWING"]
    add(W, "Classic", [("MPC 66%", sw(66))])
    groups = {
        "Boom Bap": [("Premier Bounce", sw(58, s5=4, s13=4)), ("Pete Rock Swing", sw(61, humanize=2)), ("Lazy Kick", sw(56, s1=4, s9=4)),
                     ("Dragged Snare 10", sw(56, s5=10, s13=10)), ("SP Swing", sw(62, grid=1)), ("Loose Break", sw(57, humanize=6)),
                     ("Head Nod 60", sw(60, s5=3, s13=3)), ("East Coast Pocket", sw(59, humanize=3, s5=6, s13=6))],
        "Dilla & Neo-Soul": [("Dilla Light", sw(55, humanize=4, s5=6, s13=6, s3=-3, s11=-3)), ("Dilla Heavy", sw(58, humanize=8, s2=6, s3=-6, s5=14, s6=8, s11=-6, s13=14, s14=10)),
                             ("Wonky Hats", sw(54, s2=8, s4=-6, s6=10, s8=-4, s10=8, s12=-6, s14=10, s16=-4)), ("Late Everything", sw(55, s1=3, s5=12, s9=3, s13=12)),
                             ("Rushed Kick", sw(56, s1=-4, s9=-4, s5=8, s13=8)), ("Soulquarian", sw(60, humanize=5, s5=10, s13=10)),
                             ("Drunk Hands", sw(57, humanize=12)), ("Stumble", sw(54, s3=-8, s7=6, s11=-8, s15=6))],
        "Trap & Drill": [("Trap Straight Tight", sw(50, humanize=1)), ("Trap 52", sw(52)), ("Drill Slide", sw(54, s4=-4, s8=-4, s12=-4, s16=-4)),
                         ("Rushed 16ths", sw(50, s2=-5, s4=-5, s6=-5, s8=-5, s10=-5, s12=-5, s14=-5, s16=-5)), ("Bouncy Trap", sw(55, s14=-6)),
                         ("UK Drill Swing", sw(57)), ("Plugg Swing", sw(56, humanize=2)), ("Rage Straight", sw(50))],
        "Lo-Fi": [("Lo-Fi Drift", sw(57, humanize=8)), ("Sleepy", sw(60, humanize=6, s5=8, s13=8)), ("Tape Swing", sw(58, humanize=4)),
                  ("Lo-Fi Lazy Snare", sw(56, s5=12, s13=12, humanize=3)), ("Jazzhop", sw(64, humanize=4)), ("Rainy Day", sw(59, humanize=7)),
                  ("Bedroom Loose", sw(55, humanize=10)), ("Study Beat", sw(58, s5=5, s13=5, humanize=3))],
        "Jazz & Funk": [("Jazz Ride Swing", sw(66.7, grid=0)), ("Funk 16ths", sw(57)), ("Shuffle Funk", sw(62)), ("Bebop Fast", sw(60, grid=0)),
                        ("Half-Time Shuffle 16", sw(65)), ("Purdie Shuffle", sw(66.7, s5=4, s13=4)), ("New Orleans", sw(63, humanize=4)), ("Go-Go", sw(58, humanize=2))],
        "House & Garage": [("House 54", sw(54)), ("House 56", sw(56)), ("UK Garage", sw(64)), ("2-Step", sw(66, s5=-3, s13=-3)), ("Deep House Swing", sw(58)),
                           ("Disco Straight", sw(50, humanize=2)), ("Broken Beat", sw(60, s3=-6, s7=4, s11=-6, s15=4)), ("Amapiano Log", sw(56, s4=6, s12=6))],
        "Eighth Note Grid": [(f"1/8 Swing {v}%", sw(v, grid=0)) for v in (52, 54, 56, 58, 60, 62, 70, 75)],
        "Humanize": [("Tight Human", sw(50, humanize=2)), ("Session Player", sw(52, humanize=4)), ("Loose Player", sw(52, humanize=8)), ("Very Loose", sw(50, humanize=14)),
                     ("Drunk", sw(52, humanize=20)), ("Swing + Human", sw(58, humanize=5)), ("Fade Gaps", sw(58, tail=1)), ("Human Fade Gaps", sw(56, humanize=6, tail=1))],
    }
    for cat, items in groups.items(): add(W, cat, items)
    hip = [x for x in W if x[0] == "Hip-Hop"]
    if len(hip) < 8: add(W, "Hip-Hop", [("Kanye Soul Swing", sw(59, s5=4, s13=4))][:8 - len(hip)])

    # ------------------------------------------------------------------------------------------------ Era
    R = g["ERA"]
    add(R, "Vinyl & Shellac", [("Worn Vinyl", er(2, 100, noise=140)), ("Jazz Record", er(2, 70, wobble=60)), ("Gospel 45", er(2, 90, tone=-0.1)),
                               ("Old 78 Blues", er(0, 85)), ("Crate Find", er(2, 95, grit=120))])
    add(R, "Samplers", [("SP-1200 Light", er(4, 60, grit=70)), ("MPC60 Heavy", er(5, 100, grit=140))])
    add(R, "Tape", [("Cassette Warm", er(3, 50, noise=40)), ("VHS Dream", er(7, 70, wobble=140)), ("Boombox Loud", er(8, 100, grit=130)), ("Walkman", er(3, 70, wobble=130, noise=60))])
    add(R, "Devices & Broadcast", [("AM Radio Light", er(1, 60)), ("MP3 Light", er(9, 50)), ("Phone Call", er(10, 80, noise=50)), ("Old Voicemail", er(11, 100, noise=140))])
    add(R, "Mix Bus", [("Vinyl Bus Glue", er(2, 30, noise=15, wobble=30)), ("Tape Bus", er(3, 30, noise=15, wobble=40)), ("SP Bus Grit", er(4, 50, mix=40)),
                       ("MPC Bus", er(5, 40, mix=60)), ("Subtle Age", er(2, 20, noise=10, wobble=20)), ("Cassette Bus", er(3, 35, noise=20)), ("Lo-Fi Master", er(3, 45, mix=60))])
    groups = {
        "Boom Bap": [("Dusty Drums", er(4, 85, noise=60)), ("Soul Chop", er(2, 80, tone=-0.1)), ("Crate Loop", er(6, 85)), ("Basement Tape", er(3, 80, wobble=80)),
                     ("Horn Sample", er(2, 75, grit=110)), ("Break Grit", er(4, 100, grit=140, mix=70)), ("Old Rhodes", er(5, 70, tone=-0.15)), ("Mixtape 95", er(3, 90))],
        "Lo-Fi": [("Lo-Fi Keys", er(3, 70, wobble=120)), ("Sleepy Tape", er(3, 85, wobble=150, noise=80)), ("Rainy Vinyl", er(2, 70, noise=130)), ("Study Beat", er(3, 60, wobble=90)),
                  ("Bedroom Cassette", er(3, 75)), ("VHS Lofi", er(7, 75)), ("Lofi Guitar", er(3, 65, tone=-0.2)), ("Muffled Memories", er(7, 90, tone=-0.3))],
        "Drums": [("SP Kick", er(4, 90, noise=0)), ("MPC Snare", er(5, 90, noise=0)), ("S950 Hats", er(6, 80, noise=0)), ("Vinyl Break", er(2, 90)),
                  ("Tape Drums", er(3, 70, noise=30)), ("Boombox Drums", er(8, 80, noise=20)), ("Radio Drums", er(1, 70, noise=40)), ("Drum Bus Age", er(4, 50, mix=50, noise=0))],
        "Vocals": [("Old Radio Vocal", er(1, 85)), ("Voicemail Intro", er(11, 100)), ("Phone Hook", er(10, 85)), ("Vinyl Vocal Sample", er(2, 80)),
                   ("Tape Vocal", er(3, 60)), ("VHS Vocal", er(7, 70)), ("Megaphone-ish", er(10, 100, grit=140)), ("MP3 Vocal", er(9, 70))],
        "Instruments": [("Vinyl Piano", er(2, 75)), ("Tape Strings", er(3, 70, wobble=110)), ("SP Horns", er(4, 80)), ("Radio Guitar", er(1, 70)),
                        ("Cassette Synth", er(3, 75, wobble=130)), ("Old Organ", er(0, 70)), ("MPC Bass", er(5, 70, noise=0)), ("S950 Pad", er(6, 80))],
        "Intros & Transitions": [("Intro Radio", er(1, 100, mix=100)), ("Intro Phone", er(10, 100)), ("Intro Vinyl", er(0, 100)), ("Intro Tape", er(3, 100, wobble=180)),
                                 ("Breakdown VHS", er(7, 100)), ("Outro Shellac", er(0, 100, noise=150)), ("Skit Voicemail", er(11, 100)), ("Flashback", er(7, 100, wobble=160, tone=-0.3))],
    }
    for cat, items in groups.items(): add(R, cat, items)

    # ------------------------------------------------------------------------------------------------ Distance
    T = g["DISTANCE"]
    add(T, "Close", [("Mouth To Mic", ds_(0.15, 0)), ("Left Shoulder", ds_(0.5, 0, angle=-70)), ("Right Shoulder", ds_(0.5, 0, angle=70))])
    add(T, "Room", [("Back Corner Left", ds_(7, 1, angle=-60)), ("Back Corner Right", ds_(7, 1, angle=60)), ("Next Room", ds_(10, 1, keep=40)),
                    ("Kitchen Party", ds_(5, 1, angle=25)), ("Rehearsal Room", ds_(5, 2, keep=55))])
    add(T, "Venue", [("Club Booth", ds_(6, 2)), ("Front Row", ds_(5, 3)), ("Balcony", ds_(30, 3, angle=-20, keep=65)), ("Arena Back", ds_(150, 5, keep=80))])
    add(T, "Outside", [("Rooftop", ds_(20, 6, keep=55)), ("Block Party", ds_(30, 4, angle=-30)), ("Car Passing Left", ds_(12, 4, angle=-70, doppler=100)),
                       ("Distant Siren", ds_(140, 4, angle=40, keep=80))])
    groups = {
        "Vocals": [("Ad-Lib Far Left", ds_(6, 1, angle=-70)), ("Ad-Lib Far Right", ds_(6, 1, angle=70)), ("Hook Upfront", ds_(0.3, 0)), ("Backing Choir", ds_(10, 3, keep=60)),
                   ("Crowd Shout", ds_(20, 2, keep=60)), ("Whisper Far Left", ds_(1.0, 1, angle=-90)), ("Intro Voice Far", ds_(30, 3)), ("Phone Across Room", ds_(5, 1, angle=30, air=60))],
        "Instruments": [("Piano In The Corner", ds_(6, 1, angle=-40)), ("Horns Back Stage", ds_(12, 3, keep=60)), ("Guitar Amp Across", ds_(4, 1, angle=45)),
                        ("Strings Far Hall", ds_(20, 3, keep=70)), ("Bass From Next Door", ds_(12, 1, keep=40, air=50)), ("Organ In Church", ds_(25, 3, keep=65)),
                        ("Flute In Field", ds_(40, 6)), ("Drums Down Hall", ds_(15, 2, keep=55))],
        "Samples": [("Loop In The Distance", ds_(15, 2)), ("Sample Next Room", ds_(8, 1, keep=40)), ("Record Across Room", ds_(5, 1, angle=-30)),
                    ("Old Radio Far", ds_(10, 1, air=60)), ("Street Speaker", ds_(30, 4)), ("Field Sample", ds_(80, 6)), ("Party Upstairs", ds_(10, 1, keep=35, air=40)),
                    ("Car Stereo Outside", ds_(20, 4, angle=20, keep=45))],
        "Movement": [("Walk By Left", ds_(6, 4, angle=-60, doppler=80)), ("Walk By Right", ds_(6, 4, angle=60, doppler=80)), ("Fly Over", ds_(50, 6, doppler=100)),
                     ("Train Pass", ds_(40, 6, angle=-40, doppler=100)), ("Drive Away", ds_(60, 4, doppler=100)), ("Approaching", ds_(25, 4, doppler=90)),
                     ("Circle Left", ds_(4, 1, angle=-90, doppler=60)), ("Circle Right", ds_(4, 1, angle=90, doppler=60))],
        "Panning": [(f"{name}", ds_(3, 1, angle=a)) for name, a in (("Hard Left", -90), ("Left", -60), ("Slight Left", -25), ("Centre", 0),
                                                                     ("Slight Right", 25), ("Right", 60), ("Hard Right", 90), ("Wide Left 75", -75))],
        "Depth Layers": [(f"Layer {i + 1} ({m} m)", ds_(m, 1 if m < 10 else 3)) for i, m in enumerate((0.3, 1, 2, 4, 8, 15, 30, 60))],
    }
    for cat, items in groups.items(): add(T, cat, items)

    # ------------------------------------------------------------------------------------------------ Width
    X = g["WIDTH"]
    add(X, "Mix", [("Mono Bass 80", wd(mb=1, hz=80)), ("Mono Bass 200", wd(mb=1, hz=200)), ("Master Safe Wide", wd(115, 1, 100)), ("Bus Tighten", wd(90, 1, 150))])
    add(X, "Wide", [("Chorus Wide", wd(160, 1, 250)), ("Vocal Double Wide", wd(140, 1, 200)), ("Guitar Wide", wd(150, 1, 180)), ("Max Wide", wd(200, 1, 300))])
    add(X, "Narrow", [("Narrow 25", wd(25)), ("Narrow 75", wd(75)), ("Mono Low 300", wd(80, 1, 300)), ("Sample Centre", wd(60, 1, 200)), ("Vocal Centre", wd(40))])
    add(X, "Check", [("Mid Only", wd(0)), ("Wide Check", wd(200)), ("Bass Mono Check", wd(mb=1, hz=300)), ("Swap Check", wd(swap=1))])
    add(X, "Fix", [("Flip Left Phase", wd(fl=1)), ("Flip Both", wd(fl=1, fr=1)), ("Balance Left 10", wd(bal=-10)), ("Balance Right 10", wd(bal=10)),
                   ("Too Wide Fix", wd(80, 1, 150)), ("Phasey Sample Fix", wd(70, 1, 250))])
    groups = {
        "Drums": [("Hats Wide", wd(140, 1, 400)), ("Overheads Wide", wd(130, 1, 300)), ("Kick Mono", wd(0)), ("Snare Centre", wd(50)), ("Percussion Spread", wd(160, 1, 400)),
                  ("Break Narrow", wd(70, 1, 200)), ("Room Wide", wd(170, 1, 300)), ("Drum Bus Safe", wd(100, 1, 120))],
        "Bass & 808": [("808 Mono", wd(0)), ("808 Mono Below 200", wd(100, 1, 200)), ("Bass Mono Below 120", wd(100, 1, 120)), ("Bass Slight Width", wd(110, 1, 250)),
                       ("Reese Wide Top", wd(150, 1, 250)), ("Sub Centre", wd(100, 1, 100)), ("Bass Guitar Mono", wd(30)), ("Synth Bass Spread", wd(130, 1, 200))],
        "Vocals": [("Lead Vocal Mono", wd(0)), ("Backing Wide", wd(160, 1, 250)), ("Ad-Libs Wide", wd(150, 1, 250)), ("Choir Wide", wd(170, 1, 250)),
                   ("Double Tight", wd(110)), ("Hook Wide", wd(130, 1, 200)), ("Vocal Chop Narrow", wd(60)), ("Harmony Spread", wd(140, 1, 200))],
        "Keys & Pads": [("Rhodes Wide", wd(140, 1, 200)), ("Piano Natural", wd(100, 1, 120)), ("Pad Huge", wd(190, 1, 300)), ("Organ Wide", wd(130, 1, 200)),
                        ("Pluck Wide", wd(150, 1, 250)), ("Bell Wide", wd(160, 1, 300)), ("Strings Wide", wd(140, 1, 200)), ("Keys Narrow", wd(70))],
        "Boom Bap & Lo-Fi": [("Mono Sample", wd(0)), ("Dusty Narrow", wd(60, 1, 200)), ("SP Mono-ish", wd(30, 1, 150)), ("Loop Wide", wd(130, 1, 200)),
                             ("Lo-Fi Bus", wd(85, 1, 150)), ("Vinyl Centre", wd(50)), ("Beat Bus Safe", wd(100, 1, 150)), ("Old Record Mono", wd(mode=1))],
    }
    for cat, items in groups.items(): add(X, cat, items)

    # ------------------------------------------------------------------------------------------------ Mod
    O = g["MOD"]
    add(O, "Chorus", [("Vocal Chorus", mo(0, 0.5, 30, voices=1, delay=9, mix=25))])
    add(O, "Flanger", [("Snare Flange", mo(1, 0, 50, 40, sync=1, div=2, mix=35)), ("Guitar Flange", mo(1, 0.25, 60, 50, mix=45)),
                       ("Negative Flange", mo(1, 0.15, 70, -60, mix=50)), ("Pad Flange", mo(1, 0.08, 80, 40, mix=40))])
    add(O, "Phaser", [("Funk Guitar Phase", mo(2, 0.6, 60, 30, stages=1, mix=50)), ("Slow Swirl", mo(2, 0.08, 80, 40, stages=3, mix=50)),
                      ("Rhodes Phase", mo(2, 0.3, 50, 20, stages=1, tone=10000, mix=45)), ("Fast Phase", mo(2, 2.5, 50, 30, stages=2, mix=45))])
    add(O, "Vibrato", [("Leslie-ish", mo(3, 6, 15, spread=60)), ("Cassette Flutter", mo(3, 8, 6, spread=0, tone=8000)), ("Warped Record", mo(3, 0.5, 40, spread=0, tone=6000)),
                       ("Synced Wobble", mo(3, 0, 25, sync=1, div=2, spread=0))])
    groups = {
        "Lo-Fi": [("Lo-Fi Keys Warble", mo(3, 0.9, 20, spread=0, tone=6000)), ("Tape Chorus", mo(0, 1.2, 25, voices=0, delay=6, tone=6000, mix=40)),
                  ("Bedroom Wobble", mo(3, 1.5, 15, spread=20, tone=7000)), ("Dusty Phase", mo(2, 0.2, 50, 20, stages=1, tone=6000, mix=40)),
                  ("Wow & Flutter", mo(3, 4.5, 8, spread=0, tone=7500)), ("Sleepy Chorus", mo(0, 0.3, 50, voices=2, delay=12, tone=5500, mix=45)),
                  ("Lo-Fi Guitar", mo(0, 1.0, 35, voices=1, delay=8, tone=6000, mix=40)), ("Seasick Tape", mo(3, 0.4, 35, spread=10, tone=6500))],
        "Keys": [("Rhodes Chorus", mo(0, 0.7, 35, voices=1, delay=10, mix=35)), ("Rhodes Tremolo-ish", mo(3, 5, 10, spread=180)),
                 ("Organ Rotary", mo(3, 6.5, 18, spread=90)), ("Clav Phase", mo(2, 0.8, 55, 30, stages=1, mix=50)), ("Wurli Shimmer", mo(0, 0.9, 30, voices=1, delay=8, mix=30)),
                 ("Piano Detune", mo(0, 0.3, 20, voices=1, delay=6, mix=25)), ("Synth Pad Ensemble", mo(0, 0.2, 75, voices=3, delay=20, mix=55)),
                 ("Juno Keys", mo(0, 0.5, 45, spread=180, voices=1, delay=8, mix=50))],
        "Guitar": [("Clean Chorus", mo(0, 0.8, 35, voices=1, delay=9, mix=40)), ("Neo-Soul Chorus", mo(0, 0.6, 45, voices=2, delay=11, mix=45)),
                   ("80s Chorus", mo(0, 0.9, 55, voices=2, delay=8, spread=180, mix=50)), ("Jet Guitar", mo(1, 0.1, 85, 70, mix=50)),
                   ("Phase 90-ish", mo(2, 0.5, 70, 25, stages=1, mix=50)), ("Uni-Vibe-ish", mo(2, 1.5, 60, 20, stages=1, mix=50)),
                   ("Guitar Vibrato", mo(3, 6, 12, spread=0)), ("Surf Wobble", mo(3, 5, 25, spread=90))],
        "Vocals": [("Vocal Width Chorus", mo(0, 0.4, 25, voices=1, delay=10, spread=180, mix=25)), ("Robot Flange", mo(1, 0, 60, 70, sync=1, div=3, mix=40)),
                   ("Ad-Lib Phase", mo(2, 0.5, 60, 30, stages=2, mix=40)), ("Vocal Warble", mo(3, 4, 10, spread=0)), ("Doubler Chorus", mo(0, 0.3, 20, voices=1, delay=14, mix=35)),
                   ("Dreamy Vocal", mo(0, 0.25, 60, voices=3, delay=16, tone=8000, mix=40)), ("Underwater Vocal", mo(3, 0.6, 45, spread=40, tone=3000)),
                   ("Hook Flange", mo(1, 0.2, 40, 30, mix=30))],
        "Synced": [(f"Sync Flange {n}", mo(1, 0, 60, 40, sync=1, div=d, mix=40)) for n, d in (("1/2", 1), ("1/4", 2), ("1/8", 3))] +
                  [(f"Sync Phase {n}", mo(2, 0, 70, 40, stages=2, sync=1, div=d, mix=50)) for n, d in (("1/2", 1), ("1/8", 3))] +
                  [(f"Sync Chorus {n}", mo(0, 0, 50, voices=1, sync=1, div=d, mix=40)) for n, d in (("1/4", 2), ("1/8", 3))] +
                  [("Sync Vibrato 1/4", mo(3, 0, 25, sync=1, div=2, spread=0))],
        "Creative": [("Metal Ring", mo(1, 0.05, 30, 95, mix=50)), ("Wild Phase", mo(2, 4, 90, 80, stages=5, mix=60)), ("Ghost Chorus", mo(0, 0.1, 100, voices=3, delay=25, tone=4000, mix=60)),
                     ("Drunk Vibrato", mo(3, 0.2, 80, spread=60)), ("Robot Voice", mo(1, 8, 20, 80, mix=50)), ("Spin Cycle", mo(2, 7, 70, 50, stages=4, mix=55)),
                     ("Alien Chorus", mo(0, 3, 70, voices=3, delay=5, mix=50)), ("Tape Stop-ish Warble", mo(3, 0.15, 90, spread=0, tone=5000))],
    }
    for cat, items in groups.items(): add(O, cat, items)

    # ------------------------------------------------------------------------------------------------ Snap (transients)
    N = g["SNAP"]
    add(N, "Bass", [("Bass Guitar Pluck", sn(30, -10, speed=8, focus=80)), ("Synth Bass Snap", sn(40, -15, speed=6, focus=100)),
                    ("Sub Tighten", sn(0, -35, length=300, focus=20)), ("808 Knock", sn(50, 10, speed=10, focus=60)), ("Bass Smooth", sn(-30, 10, focus=60))])
    add(N, "Samples", [("Chop Snap", sn(40, -10, speed=10, focus=150)), ("Loop Soften", sn(-25, 10)), ("Vinyl Punch", sn(35, -5, focus=100, mix=70)),
                       ("Break Tighten", sn(25, -35, length=200, focus=80)), ("Soul Loop Air", sn(-10, 25, length=400))])
    add(N, "Instruments", [("Guitar Strum Attack", sn(30, -10, speed=8, focus=300)), ("Piano Hammer", sn(25, -5, speed=8, focus=250)),
                           ("Pad Smear", sn(-40, 30, length=600)), ("Horn Bite", sn(30, 0, speed=10, focus=300)), ("Strings Soften", sn(-30, 15, length=400)),
                           ("Rhodes Bark", sn(35, -5, speed=8, focus=200))])
    add(N, "Utility", [("Listen To Sustain", sn(0, 60, delta=1)), ("Gentle Attack", sn(15, 0)), ("Gentle Sustain", sn(0, 15)), ("Less Attack", sn(-20, 0)),
                       ("Less Sustain", sn(0, -20)), ("Mix 50 Punch", sn(50, 0, mix=50)), ("No Guard Punch", sn(50, 0, guard=0))])
    groups = {
        "Boom Bap": [("Knock Kick", sn(55, 0, speed=18, focus=50)), ("Crack Snare", sn(60, -10, speed=10, focus=180)), ("SP Snap", sn(45, -15, speed=12, focus=100)),
                     ("Break Punch", sn(40, -10, focus=80, mix=80)), ("Dusty Soften", sn(-25, 10, focus=200)), ("Snare Room", sn(10, 35, length=350, focus=150)),
                     ("Chop Knock", sn(45, 0, speed=12, focus=120)), ("Head Nod Bus", sn(30, -5, focus=80, mix=60))],
        "Trap": [("808 Kick Click", sn(45, -20, speed=6, focus=80)), ("Trap Snare", sn(50, -25, speed=8, focus=200)), ("Clap Sharp", sn(55, -30, speed=6, focus=300)),
                 ("Hat Roll Clean", sn(30, -40, speed=4, length=100, focus=600)), ("Perc Pop", sn(45, -20, speed=6, focus=300)), ("Drill Snare", sn(45, -15, speed=8, focus=250)),
                 ("Tight Bus", sn(25, -25, focus=80, mix=70)), ("Rage Punch", sn(60, -10, speed=10, focus=100))],
        "Lo-Fi": [("Lo-Fi Soft Drums", sn(-30, 10, focus=100)), ("Pillowy Kick", sn(-25, 15, focus=40)), ("Hazy Snare", sn(-20, 30, length=400, focus=150)),
                  ("Lo-Fi Hats", sn(-40, -10, speed=6, focus=500)), ("Lo-Fi Bus Smooth", sn(-15, 10, mix=70)), ("Rhodes Blur", sn(-20, 20, length=500)),
                  ("Soft Break", sn(-15, 0, focus=80)), ("Dreamy Tail", sn(-10, 40, length=700))],
        "Mix Bus": [("Bus Punch", sn(20, 0, focus=80, mix=60)), ("Bus Tighten", sn(0, -15, length=250, focus=80, mix=70)), ("Bus Soften", sn(-15, 0, mix=60)),
                    ("Master Snap", sn(10, 0, focus=60, mix=50)), ("Master Room", sn(0, 10, length=400, mix=50)), ("Bus Clarity", sn(15, -10, focus=150, mix=60)),
                    ("Bus Smooth", sn(-10, 5, mix=60)), ("Bus Air", sn(10, 0, focus=500, mix=50))],
        "Vocals": [("Vocal Consonants", sn(25, 0, speed=6, focus=500)), ("Vocal Dry Out", sn(0, -40, length=250, focus=200)), ("Vocal Soften", sn(-20, 0, focus=400)),
                   ("Rap Punch", sn(30, -10, speed=6, focus=300)), ("Ad-Lib Tight", sn(20, -30, length=200, focus=300)), ("Vocal Room Up", sn(0, 30, length=400, focus=200)),
                   ("Breath Down", sn(-10, -15, focus=400)), ("Hook Presence", sn(20, 5, speed=8, focus=400))],
        "Percussion": [("Conga Slap", sn(45, -10, speed=6, focus=250)), ("Shaker Tick", sn(35, -30, speed=4, focus=700)), ("Tambourine Jingle", sn(10, 20, length=300, focus=700)),
                       ("Bongo Pop", sn(45, -15, speed=6, focus=300)), ("Cowbell Short", sn(20, -40, length=150, focus=400)), ("Rim Click", sn(50, -30, speed=4, focus=400)),
                       ("Tom Boom", sn(30, 30, length=400, focus=60)), ("Perc Soften", sn(-30, 0, focus=300))],
    }
    for cat, items in groups.items(): add(N, cat, items)

    # ------------------------------------------------------------------------------------------------ Multiband
    B = g["MULTIBAND"]
    add(B, "Master", [("Streaming Master", mb(120, 3000, [band(-18, 2.5, 30, 180, 1.5), band(-20, 2, 15, 120, 1), band(-22, 2, 5, 80, 1)]))])
    add(B, "Utility", [("Bypass Low", mb(150, 2500, [band(0, 1, 30, 200, byp=1), band(-20, 2, 15, 120), band(-22, 2, 5, 80)])),
                       ("Bypass High", mb(150, 2500, [band(-20, 2, 30, 200), band(-20, 2, 15, 120), band(0, 1, 5, 80, byp=1)])),
                       ("Flat Split", mb(150, 2500, [band(0, 1, 30, 200), band(0, 1, 10, 100), band(0, 1, 5, 80)])),
                       ("Solo Low (80 Hz)", mb(80, 2500, [band(0, 1, 30, 200, solo=1), band(0, 1, 10, 100), band(0, 1, 5, 80)])),
                       ("Solo Air (6k)", mb(150, 6000, [band(0, 1, 30, 200), band(0, 1, 10, 100), band(0, 1, 5, 80, solo=1)]))])
    groups = {
        "Drums": [("Kick Low Control", mb(100, 3000, [band(-20, 4, 30, 120, 2), band(0, 1, 10, 100), band(0, 1, 5, 80)])),
                  ("Snare Body & Snap", mb(250, 4000, [band(0, 1, 30, 200), band(-22, 3, 15, 80, 1.5), band(-24, 2, 2, 60, 1)])),
                  ("Hat Harshness", mb(200, 7000, [band(0, 1, 30, 200), band(0, 1, 10, 100), band(-26, 4, 1, 40)])),
                  ("Break Smooth", mb(150, 4000, [band(-20, 2.5, 20, 150, 1), band(-22, 2.5, 10, 100, 1), band(-24, 3, 3, 60, 0)])),
                  ("Room Tame", mb(250, 3000, [band(-18, 2, 30, 200, 0), band(-24, 3, 20, 200, 0), band(-24, 2, 10, 150, 0)])),
                  ("Drum Loop Lift", mb(120, 3500, [band(-24, 3, 20, 150, 2), band(-26, 3, 10, 100, 2), band(-28, 3, 3, 60, 2)])),
                  ("Trap Drums Tight", mb(120, 5000, [band(-18, 4, 30, 100, 1.5), band(-22, 3, 8, 70, 1), band(-24, 3, 1, 40, 0.5)])),
                  ("Boom Bap Drums", mb(130, 3000, [band(-18, 3, 30, 150, 1.5), band(-20, 3, 15, 100, 1.5), band(-22, 2, 5, 70, 0)]))],
        "Bass & 808": [("808 Even", mb(80, 800, [band(-22, 4, 30, 200, 2), band(-22, 3, 10, 100, 1), band(0, 1, 5, 80)])),
                       ("808 Top Control", mb(100, 1200, [band(0, 1, 30, 200), band(-24, 4, 8, 80, 1), band(-26, 3, 3, 60)])),
                       ("Bass Guitar Even", mb(120, 1500, [band(-22, 3, 25, 180, 1.5), band(-22, 2.5, 10, 120, 1), band(0, 1, 5, 80)])),
                       ("Sub Lock", mb(60, 600, [band(-20, 6, 20, 200, 2), band(0, 1, 10, 100), band(0, 1, 5, 80)])),
                       ("Synth Bass Squash", mb(100, 1500, [band(-24, 4, 10, 120, 2), band(-26, 4, 5, 80, 2), band(-26, 3, 2, 60, 1)])),
                       ("Bass Mud Control", mb(90, 600, [band(0, 1, 30, 200), band(-24, 4, 10, 120, 0), band(0, 1, 5, 80)])),
                       ("Reese Control", mb(120, 2000, [band(-20, 3, 20, 150, 1), band(-24, 3, 8, 80, 1), band(-26, 3, 3, 60, 0)])),
                       ("Bass Bus", mb(100, 1200, [band(-20, 3, 30, 200, 1.5), band(-22, 2.5, 10, 120, 1), band(-24, 2, 5, 80, 0)]))],
        "Vocals": [("Vocal Smooth", mb(250, 4000, [band(-22, 2.5, 20, 150, 0), band(-22, 2.5, 10, 120, 1), band(-26, 3, 2, 60, 0)])),
                   ("Rap Vocal Control", mb(200, 3500, [band(-20, 3, 15, 120, 0), band(-24, 3, 5, 80, 2), band(-28, 4, 1, 50, 0)])),
                   ("Vocal Mud Clamp", mb(180, 600, [band(0, 1, 30, 200), band(-24, 4, 10, 100, 0), band(0, 1, 5, 80)])),
                   ("Vocal Harsh Tame", mb(300, 3000, [band(0, 1, 30, 200), band(0, 1, 10, 100), band(-26, 4, 1, 50, 0)])),
                   ("Vocal Even Lift", mb(250, 4000, [band(-26, 2.5, 20, 150, 2), band(-26, 2.5, 10, 100, 2), band(-28, 2.5, 3, 60, 2)])),
                   ("Proximity Fix", mb(200, 3000, [band(-26, 4, 20, 150, 0), band(0, 1, 10, 100), band(0, 1, 5, 80)])),
                   ("Vocal Bus", mb(200, 4000, [band(-18, 2, 30, 200, 0.5), band(-20, 2, 15, 120, 0.5), band(-22, 2, 5, 80, 0.5)])),
                   ("Sibilance Band", mb(250, 5500, [band(0, 1, 30, 200), band(0, 1, 10, 100), band(-30, 5, 0.5, 40, 0)]))],
        "Samples & Loops": [("Soul Loop Even", mb(200, 3000, [band(-20, 2, 30, 200, 1), band(-22, 2, 15, 150, 1), band(-24, 2, 5, 80, 0)])),
                            ("Vinyl Loop Tame", mb(200, 4000, [band(-22, 3, 30, 200, 0), band(0, 1, 10, 100), band(-26, 3, 2, 60, 0)])),
                            ("Loop Low Control", mb(150, 2500, [band(-22, 4, 20, 150, 1), band(0, 1, 10, 100), band(0, 1, 5, 80)])),
                            ("Loop Bright Lift", mb(200, 4000, [band(0, 1, 30, 200), band(0, 1, 10, 100), band(-30, 3, 3, 60, 3)])),
                            ("Chop Glue", mb(200, 3000, [band(-20, 2.5, 20, 150, 1), band(-22, 2.5, 10, 100, 1), band(-24, 2.5, 3, 60, 1)])),
                            ("Jazz Sample Gentle", mb(180, 2500, [band(-18, 1.8, 30, 250, 0.5), band(-20, 1.8, 20, 200, 0.5), band(-22, 1.8, 10, 150, 0.5)])),
                            ("Horn Sample Control", mb(250, 2500, [band(0, 1, 30, 200), band(-22, 3, 10, 100, 1), band(-24, 3, 3, 60, 0)])),
                            ("Sample Sit Back", mb(200, 3000, [band(-22, 2, 30, 200, -1), band(-24, 2.5, 10, 120, -1), band(-24, 2.5, 3, 60, -1)]))],
        "Lo-Fi & Character": [("Lo-Fi Squash", mb(200, 2000, [band(-26, 4, 20, 250, 2), band(-26, 4, 10, 200, 2), band(-30, 4, 5, 150, -2)])),
                              ("Upward Lift", mb(150, 2500, [band(-34, 3, 10, 120, 5), band(-34, 3, 5, 100, 5), band(-34, 3, 2, 80, 5)], mix=40)),
                              ("Dark & Thick", mb(200, 2000, [band(-20, 3, 30, 200, 2), band(-22, 2, 15, 150, 1), band(-30, 4, 2, 60, -3)])),
                              ("Pumping Bus", mb(120, 2500, [band(-24, 5, 5, 250, 3), band(-24, 4, 5, 200, 2), band(-24, 4, 2, 150, 1)])),
                              ("Crushed Mids", mb(250, 2500, [band(0, 1, 30, 200), band(-32, 8, 2, 80, 6), band(0, 1, 5, 80)], mix=60)),
                              ("Air Squash", mb(200, 5000, [band(0, 1, 30, 200), band(0, 1, 10, 100), band(-34, 6, 1, 50, 6)], mix=50)),
                              ("Full OTT", mb(120, 2500, [band(-36, 8, 3, 60, 8), band(-36, 8, 2, 50, 8), band(-36, 8, 1, 40, 8)], mix=60)),
                              ("Light OTT", mb(120, 2500, [band(-30, 5, 5, 60, 4), band(-30, 5, 3, 50, 4), band(-30, 5, 1, 40, 4)], mix=25))],
        "Instruments": [("Piano Even", mb(200, 3000, [band(-20, 2, 30, 200, 1), band(-22, 2, 15, 150, 1), band(-24, 2, 5, 80, 0)])),
                        ("Guitar Strum Control", mb(200, 3500, [band(-22, 2.5, 20, 150, 1), band(-22, 2.5, 10, 100, 1), band(-26, 3, 2, 60, 0)])),
                        ("Pad Smooth", mb(200, 3000, [band(-22, 2, 40, 300, 1), band(-22, 2, 30, 250, 1), band(-24, 2, 20, 200, 0)])),
                        ("Horn Bite Control", mb(300, 2500, [band(0, 1, 30, 200), band(-22, 3, 10, 80, 1), band(-26, 3, 2, 60, 0)])),
                        ("Strings Even", mb(200, 3000, [band(-20, 2, 40, 250, 1), band(-22, 2, 20, 200, 1), band(-24, 2.5, 5, 100, 0)])),
                        ("Rhodes Tame", mb(180, 2000, [band(-22, 2.5, 30, 200, 1), band(-22, 2, 15, 150, 1), band(-26, 3, 5, 80, 0)])),
                        ("Synth Lead Control", mb(250, 4000, [band(0, 1, 30, 200), band(-22, 3, 8, 80, 1), band(-26, 3, 2, 50, 0)])),
                        ("Organ Smooth", mb(200, 2500, [band(-20, 2.5, 30, 200, 1), band(-22, 2.5, 15, 150, 1), band(-24, 2.5, 5, 80, 0)]))],
    }
    for cat, items in groups.items(): add(B, cat, items)
    bus = [x for x in B if x[0] == "Bus"]
    if len(bus) < 8:
        add(B, "Bus", [("Keys Bus", mb(200, 3000, [band(-20, 2, 30, 200, 1), band(-22, 2, 15, 120, 1), band(-24, 2, 5, 80, 0)])),
                       ("Vocal Bus Light", mb(200, 4000, [band(-18, 1.8, 30, 200, 0.5), band(-20, 1.8, 15, 120, 0.5), band(-22, 2, 5, 80, 0)]))][:8 - len(bus)])

    # ------------------------------------------------------------------------------------------------ Freeze
    F = g["FREEZE"]
    add(F, "MIDI", [("Key Drone Down", fz(fade=800, smear=20, shift=-12, width=50, midi=1)), ("Key Fifth", fz(fade=300, smear=10, shift=7, width=40, mix=70, midi=1)),
                    ("Key Stutter", fz(fade=20, size=0, midi=1)), ("Key Dark Hold", fz(fade=500, smear=15, tilt=-3, width=40, midi=1)), ("Key Wide Hold", fz(fade=400, smear=20, width=90, midi=1))])
    add(F, "Blur", [("Blur Light Wide", fz(blur=30, width=80, mix=40)), ("Blur Dark", fz(blur=50, tilt=-3, mix=50))])
    add(F, "Texture", [("Metallic Grain", fz(blur=20, smear=70, shift=5, mix=50)), ("Static Cloud", fz(blur=50, smear=90, tilt=2, width=80, mix=55))])
    groups = {
        "Vocals": [("Vocal Pad", fz(1, 600, smear=20, width=60, size=2)), ("Vocal Ghost Blur", fz(blur=50, smear=30, width=50, mix=35)), ("Choir From One", fz(1, 1000, smear=35, width=80, size=3)),
                   ("Vocal Octave Up Hold", fz(1, 300, smear=10, shift=12, width=40, mix=60)), ("Vocal Low Drone", fz(1, 800, smear=25, shift=-12, tilt=-2, width=50)),
                   ("Ad-Lib Smear", fz(blur=60, smear=40, width=60, mix=45, size=1)), ("Breath Cloud", fz(blur=45, smear=70, tilt=2, width=70, mix=50)), ("Hook Freeze Tail", fz(1, 1500, smear=20, width=50, mix=50))],
        "Keys & Guitar": [("Rhodes Sustain Forever", fz(1, 700, smear=15, width=50)), ("Piano Pad", fz(1, 900, smear=25, width=60, size=3)), ("Guitar Drone", fz(1, 600, smear=20, width=50)),
                          ("Organ Hold", fz(1, 400, smear=10, width=40)), ("Chord Cloud", fz(blur=55, smear=30, width=60, mix=55)), ("Strum Blur", fz(blur=45, smear=20, width=50, mix=45)),
                          ("Keys Shimmer", fz(1, 500, smear=10, shift=12, tilt=2, width=50, mix=50)), ("Bell Freeze", fz(1, 300, smear=5, width=60, mix=60))],
        "Drums": [("Snare Tail Freeze", fz(1, 200, smear=10, width=50, mix=40, size=1)), ("Cymbal Wash", fz(blur=50, smear=40, width=70, mix=40)), ("Kick Drone", fz(1, 300, shift=-12, tilt=-3, size=3, mix=50)),
                  ("Break Blur", fz(blur=35, smear=20, width=40, mix=35)), ("Glitch Stutter", fz(1, 10, size=0, mix=70)), ("Room Freeze", fz(1, 500, smear=30, width=60, mix=35)),
                  ("Hat Shimmer", fz(blur=40, smear=30, shift=12, width=70, mix=30)), ("Drum Ghost", fz(blur=60, smear=50, width=50, mix=30))],
        "Samples": [("Soul Sample Pad", fz(1, 800, smear=20, width=60, size=3)), ("Loop Drone", fz(1, 1200, smear=30, tilt=-1, width=60, size=3)), ("Chop Hold", fz(1, 150, smear=5, size=1)),
                    ("Vinyl Haze", fz(blur=45, smear=30, tilt=-2, width=40, mix=40)), ("Sample Shimmer", fz(1, 600, smear=10, shift=12, width=50, mix=50)),
                    ("Sample Sub Layer", fz(1, 600, shift=-12, tilt=-3, size=3, mix=40)), ("Loop Dream Blur", fz(blur=65, smear=35, width=60, mix=55)), ("Intro Freeze", fz(1, 2000, smear=25, width=60))],
        "Transitions": [("Freeze Into Drop", fz(1, 50, smear=10, size=1)), ("Long Fade Hold", fz(1, 2000, smear=20, width=50)), ("Rise Shimmer", fz(1, 1000, smear=20, shift=12, tilt=3, width=70)),
                        ("Sink Drone", fz(1, 1000, smear=20, shift=-12, tilt=-4, width=50, size=3)), ("Breakdown Blur", fz(blur=80, smear=50, width=70, mix=80)),
                        ("Stop & Hold", fz(1, 30, size=2)), ("Tape Freeze", fz(1, 300, smear=10, tilt=-2, width=20)), ("Wide Hold Out", fz(1, 1500, smear=30, width=100))],
        "Pitch": [(f"Shift {s:+d}", fz(1, 400, smear=10, shift=s, width=40, mix=70)) for s in (-24, -12, -7, -5, 5, 7, 12, 19)],
    }
    for cat, items in groups.items(): add(F, cat, items)

    # ------------------------------------------------------------------------------------------------ top-ups
    add(K, "Master", [("Soft Master Catch", cl(2, 2, ceil=-0.5, os=4))])
    add(D, "Podcast & Speech", [("Podcast Host", ds(5500, -30, 6, 60)), ("Interview", ds(6000, -28, 5, 70)), ("Voiceover", ds(6500, -32, 7, 50)),
                                ("Audiobook Gentle", ds(6000, -24, 3, 100)), ("Phone Recording", ds(4000, -30, 5, 60)), ("Lav Mic", ds(7500, -32, 8, 40)),
                                ("Skit Voice", ds(5500, -28, 5, 60)), ("Intro Speech", ds(6500, -30, 6, 50))])
    add(L, "Character", [("Cassette Echo", dl("1/8D", fb=40, mix=22, lc=200, hc=3500, warmth=55, wow=50))])
    add(L, "Dub & Reggae", [("Skank Echo", dl("1/8D", fb=55, mix=30, lc=300, hc=3000, warmth=50)), ("Dub Siren Feed", dl("1/4", fb=80, mix=35, lc=400, hc=2500, warmth=60, wow=20)),
                            ("Rim Dub", dl("1/8", fb=60, mix=30, lc=500, hc=3500, warmth=50)), ("Steppers Echo", dl("1/4D", fb=65, mix=30, lc=300, hc=3000, warmth=55)),
                            ("Melodica Echo", dl("1/4", fb=50, mix=28, lc=300, hc=4000, warmth=45, wow=15)), ("King Tubby Spring", dl(ms=420, fb=70, mix=30, lc=250, hc=3000, warmth=65, wow=20, mode=2)),
                            ("Dub Snare Throw", dl("1/2", fb=70, mix=40, lc=400, hc=3000, warmth=60)), ("Roots Vocal Echo", dl("1/4D", fb=45, mix=25, lc=350, hc=4000, warmth=45, duck=30))])
    add(U, "Vocals & Podcast", [("Music Under Voice", dk(1, 50, 60)), ("Beat Under Rap", dk(1, 25, 35)), ("Gentle Breathing", dk(0, 20, 50)), ("Hook Bounce", dk(0, 30, 35, rate=3)),
                                ("Intro Pump", dk(0, 60, 60)), ("Skit Bed Duck", dk(1, 60, 70)), ("Radio Bed", dk(1, 45, 55)), ("Talkover", dk(1, 70, 80))])
    add(R, "Samplers", [("S950 Dark", er(6, 100, tone=-0.3))])
    add(F, "Texture", [("Crystal Grains", fz(blur=25, smear=60, shift=12, tilt=2, width=60, mix=45))])
    add(LI, "Mixing", [("Keys Bus Catch", lm(2, -1.5, 80)), ("Sample Peak Catch", lm(3, -1.0, 60)), ("Stem Safety", lm(0, -1.0, 100))])
    add(B, "Bus", [("Sample Bus", mb(200, 3000, [band(-20, 2, 30, 200, 1), band(-22, 2, 15, 120, 1), band(-24, 2, 5, 80, 0)]))])
    add(B, "Genres", [("Boom Bap Glue", mb(150, 2500, [band(-18, 2.5, 25, 200, 1.5), band(-20, 2, 20, 150, 1), band(-22, 2.5, 5, 80, 0)])),
                      ("Trap Loud", mb(100, 4000, [band(-16, 4, 40, 180, 2), band(-20, 3, 10, 90, 1.5), band(-24, 3, 2, 50, 1)])),
                      ("Drill Tight", mb(100, 4000, [band(-16, 4, 30, 150, 2), band(-20, 3, 8, 80, 1.5), band(-24, 3, 2, 50, 1)])),
                      ("R&B Smooth", mb(150, 3000, [band(-20, 2, 40, 250, 1), band(-22, 2, 20, 180, 1), band(-24, 2.5, 5, 100, 0)])),
                      ("Jazz Rap Gentle", mb(150, 2500, [band(-18, 1.8, 30, 250, 0.5), band(-20, 1.8, 20, 200, 0.5), band(-22, 2, 8, 120, 0)])),
                      ("Rage Smash", mb(100, 3000, [band(-22, 5, 20, 120, 3), band(-24, 5, 5, 80, 3), band(-26, 4, 1, 50, 2)])),
                      ("Gospel Warm", mb(150, 3000, [band(-20, 2.5, 30, 200, 1), band(-22, 2, 15, 150, 1), band(-24, 2.5, 5, 80, 0)])),
                      ("Pop Bright", mb(120, 3500, [band(-18, 2.5, 30, 180, 1), band(-20, 2, 15, 120, 1), band(-26, 2, 5, 80, 2)]))])
    add(V, "Plates & Springs", [("Bright Plate", rv(1, 45, 1.6, 20, 12000, 250, 18)), ("Dark Plate", rv(1, 55, 2.0, 20, 4000, 250, 18)),
                                ("Short Plate", rv(1, 30, 0.8, 10, 8000, 300, 15)), ("Long Plate", rv(1, 70, 3.5, 30, 7000, 250, 20)),
                                ("Spring-ish Boing", rv(1, 25, 1.8, 5, 4500, 500, 25, mod=80)), ("Surf Spring-ish", rv(1, 30, 2.2, 0, 5000, 400, 30, mod=70)),
                                ("Vintage Plate", rv(1, 50, 1.8, 25, 5500, 300, 18, mod=40)), ("Tight Plate Mono", rv(1, 35, 1.0, 10, 8000, 300, 15, width=30))])

    # ------------------------------------------------------------------------------------------------ Brass
    # players: 0 Trumpet 1 Trombone 2 French Horn 3 Tuba 4 Tenor Sax 5 Soul Horns 6 Brass Section 7 Low Brass
    # art: 0 Sustain 1 Vibrato 2 Staccato 3 Mute 4 Harmon 5 Fall 6 Growl. octave index 2 = 0
    br = g["br"]; BR = g["BRASS"]
    add(BR, "Soul", [("Stax Horns", br(5, 0, attack=15, release=1100, scoop=20, hum=45, tone=50)), ("Soul Horn Swells", br(5, 0, attack=200, release=1500, hum=40)),
                     ("Horn Shout", br(5, 2, hum=35, tone=65))])
    add(BR, "Boom Bap", [("Crate Horn Stab", br(5, 2, hum=50, tone=32, width=60)), ("Jazz Rap Trumpet", br(0, 1, legato=1, glide=70, tone=40, release=800)),
                         ("Dusty Sax Loop", br(4, 0, legato=1, glide=80, tone=35, release=900))])
    add(BR, "Big", [("Brass Fanfare", br(6, 2, tone=65, hum=30)), ("Epic Low Brass", br(7, 0, attack=80, release=2000, tone=45)), ("Big Band Shout", br(6, 0, scoop=25, release=1200, tone=60))])
    add(BR, "Solo", [("Tuba Solo", br(3, 0, legato=1, glide=90, tone=45, release=600)), ("Flugel-ish Mellow", br(0, 0, legato=1, glide=80, tone=35, release=1000))])
    groups = {
        "Trap & Drill": [("Drill Horn Stabs", br(6, 2, tone=50, hum=20)), ("Dark Trap Horns", br(7, 0, attack=40, release=1500, tone=38)),
                         ("Trap Trumpet Lead", br(0, 0, legato=1, glide=50, tone=55, release=700)), ("Menace Low Brass", br(7, 2, tone=40, hum=20)),
                         ("Victory Lap Brass", br(6, 0, release=1400, tone=60, scoop=10)), ("Horn Hit Drop", br(6, 5, tone=55)),
                         ("Sax Melodic Trap", br(4, 1, legato=1, glide=60, tone=50, release=700)), ("Tuba 808 Layer", br(3, 2, tone=40, hum=10))],
        "Jazz": [("Cool Muted Trumpet", br(0, 3, legato=1, glide=70, tone=40, release=800)), ("Miles-ish Harmon", br(0, 4, legato=1, glide=80, tone=42, release=900)),
                 ("Smoky Tenor", br(4, 1, legato=1, glide=80, tone=40, scoop=20)), ("Bebop Sax", br(4, 0, legato=1, glide=40, tone=55)),
                 ("Trombone Ballad", br(1, 1, legato=1, glide=120, tone=40)), ("Big Band Section", br(6, 0, scoop=15, release=1100, tone=55)),
                 ("Jazz Trumpet Falls", br(0, 5, tone=50)), ("Growl Trombone", br(1, 6, legato=1, glide=90))],
        "Funk": [("Funk Horn Stabs", br(5, 2, tone=65, hum=30)), ("Tight Section Hits", br(6, 2, tone=60, hum=25)), ("Funk Trumpet Riff", br(0, 2, tone=60)),
                 ("Sax Funk Line", br(4, 2, tone=55)), ("JB Horns", br(5, 2, tone=60, scoop=10, hum=35)), ("Funk Falls", br(5, 5, tone=55)),
                 ("Trombone Punch", br(1, 2, tone=55)), ("Disco Brass", br(6, 0, release=900, tone=65))],
        "Cinematic": [("Heroic Horns", br(2, 0, attack=80, release=2200, tone=50)), ("Tension Low Brass", br(7, 0, attack=300, release=2500, tone=40)),
                      ("Epic Trombone Hits", br(1, 2, tone=55)), ("Horn Section Swell", br(2, 0, attack=400, release=2500, tone=45)),
                      ("War Brass", br(6, 6, tone=55)), ("Distant Horns", br(2, 0, attack=150, release=2500, tone=35, width=100)),
                      ("Tuba Doom", br(3, 0, attack=60, release=1800, tone=35)), ("Fanfare Trumpets", br(0, 2, tone=65))],
        "Lo-Fi": [("Lo-Fi Trumpet", br(0, 0, legato=1, glide=80, tone=30, release=900, hum=50)), ("Sleepy Sax", br(4, 0, legato=1, glide=90, tone=30, release=1000)),
                  ("Tape Horns", br(5, 0, attack=20, release=1000, tone=30, hum=55, width=60)), ("Muted Lo-Fi", br(0, 3, legato=1, glide=80, tone=32)),
                  ("Lo-Fi Harmon", br(0, 4, legato=1, glide=90, tone=32, release=1000)), ("Dusty Trombone", br(1, 0, legato=1, glide=120, tone=30)),
                  ("Warm Horn Pad", br(2, 0, attack=300, release=2000, tone=32)), ("Lo-Fi Section", br(6, 0, attack=60, release=1200, tone=30, hum=55))],
        "Gospel & Church": [("Praise Horns", br(5, 0, scoop=25, release=1200, tone=55)), ("Church Brass Choir", br(6, 0, attack=150, release=2500, tone=45)),
                            ("Shout Section", br(6, 2, tone=60, scoop=15)), ("Gospel Sax", br(4, 1, legato=1, glide=70, tone=50, scoop=25)),
                            ("Hymn Horns", br(2, 0, attack=120, release=2200, tone=42)), ("Sunday Trumpet", br(0, 1, legato=1, glide=60, tone=55)),
                            ("Organ & Brass-ish", br(7, 0, attack=100, release=2000, tone=45)), ("Gospel Stabs", br(5, 2, tone=60, hum=35))],
        "Articulations": [("Trumpet Sustain", br(0, 0)), ("Trumpet Vibrato", br(0, 1)), ("Trumpet Staccato", br(0, 2)), ("Trumpet Mute", br(0, 3)),
                          ("Trumpet Harmon", br(0, 4)), ("Trumpet Fall", br(0, 5)), ("Trumpet Growl", br(0, 6)), ("Section Staccato", br(6, 2))],
    }
    for cat, items in groups.items(): add(BR, cat, items)

    # ------------------------------------------------------------------------------------------------ Resonator
    # modes: 0 Strings 1 Hollow 2 Glass; register 0 Low 1 Mid 2 High; octaves index 0..3
    rs = g["rs"]; RS = g["RESONATOR"]
    add(RS, "Strings", [("Sitar-ish Buzz", rs(0, 1, 1, 2500, 85, 40, 70, 45)), ("Piano Body", rs(0, 0, 2, 2000, 45, 80, 80, 35)), ("Koto Drums", rs(0, 2, 1, 900, 75, 30, 70, 55))])
    add(RS, "Hollow", [("Bottle Blow", rs(1, 1, 0, 1800, 45, 60, 60, 50)), ("Organ Pipes", rs(1, 0, 2, 3000, 50, 120, 80, 45)), ("Pan Pipe Hats", rs(1, 2, 1, 700, 65, 40, 80, 55)),
                       ("Wooden Flute Kit", rs(1, 1, 1, 1000, 55, 60, 70, 50)), ("Hollow Bass", rs(1, 0, 0, 1500, 35, 80, 40, 50))])
    add(RS, "Glass", [("Wine Glass", rs(2, 2, 0, 4000, 75, 80, 60, 45)), ("Ice Bells", rs(2, 2, 2, 3000, 90, 60, 100, 45)), ("Glass Pad", rs(2, 1, 2, 7000, 55, 300, 100, 50)),
                      ("Bright Kalimba", rs(2, 2, 1, 600, 70, 20, 60, 55))])
    add(RS, "Sound Design", [("Metal Plate", rs(2, 1, 3, 2500, 90, 50, 90, 50)), ("Infinite Ring", rs(0, 1, 3, 10000, 50, 500, 100, 40)),
                             ("Gong Hit", rs(2, 0, 2, 6000, 60, 100, 90, 55)), ("Alien Strings", rs(0, 2, 3, 3000, 95, 300, 100, 60))])
    groups = {
        "Drums": [("Tuned Kick Body", rs(0, 0, 0, 500, 40, 20, 30, 35)), ("Snare Ring", rs(0, 1, 1, 400, 70, 20, 50, 35)), ("Hat Shimmer", rs(2, 2, 1, 300, 85, 20, 80, 40)),
                  ("Break Into Key", rs(0, 1, 1, 800, 60, 40, 70, 40)), ("Tom Tune", rs(1, 0, 1, 700, 45, 30, 60, 45)), ("Rim Bells", rs(2, 1, 1, 500, 75, 20, 60, 45)),
                  ("Clap Harmonics", rs(0, 1, 2, 600, 70, 30, 80, 40)), ("Drum Bus Tone", rs(0, 1, 1, 600, 55, 40, 70, 20))],
        "Vocals": [("Vocal Harmonics", rs(0, 1, 2, 1500, 55, 80, 80, 30)), ("Choir Glow", rs(2, 1, 2, 4000, 50, 200, 100, 35)), ("Hollow Voice", rs(1, 1, 1, 1200, 50, 80, 70, 40)),
                   ("Robot Rapper", rs(1, 1, 2, 800, 80, 40, 60, 60)), ("Vocal Drone", rs(0, 0, 2, 6000, 40, 300, 90, 30)), ("Whisper Strings", rs(0, 2, 2, 3000, 60, 150, 100, 45)),
                   ("Ad-Lib Bells", rs(2, 2, 1, 2000, 75, 60, 90, 35)), ("Vocal Chord Wash", rs(2, 1, 3, 5000, 55, 250, 100, 40))],
        "Pads & Drones": [("Warm Drone", rs(0, 0, 2, 9000, 35, 400, 90, 50)), ("Glass Drone", rs(2, 1, 3, 10000, 50, 500, 100, 50)), ("Pipe Drone", rs(1, 0, 3, 10000, 40, 500, 100, 50)),
                          ("Bright Pad", rs(2, 2, 2, 8000, 75, 400, 100, 50)), ("Dark Pad", rs(0, 0, 3, 8000, 20, 400, 100, 50)), ("Hollow Pad", rs(1, 1, 2, 8000, 45, 400, 100, 50)),
                          ("Shimmer Pad", rs(2, 2, 3, 10000, 85, 500, 100, 45)), ("String Pad", rs(0, 1, 2, 9000, 55, 400, 100, 50))],
        "Samples & Loops": [("Loop In Key", rs(0, 1, 1, 1000, 55, 60, 70, 25)), ("Sample Harp Glow", rs(0, 2, 2, 1500, 65, 80, 80, 30)), ("Vinyl Ring", rs(0, 1, 1, 1200, 45, 80, 70, 25)),
                            ("Chop Bells", rs(2, 2, 1, 1500, 70, 40, 80, 30)), ("Soul Loop Strings", rs(0, 1, 2, 2000, 50, 100, 80, 25)), ("Dusty Hollow", rs(1, 1, 1, 1200, 35, 80, 60, 30)),
                            ("Loop Drone Bed", rs(0, 0, 2, 5000, 40, 300, 90, 25)), ("Glass Loop", rs(2, 1, 2, 2500, 60, 100, 90, 30))],
        "Subtle": [("Gentle Strings 15", rs(0, 1, 1, 1500, 55, 80, 70, 15)), ("Gentle Glass 15", rs(2, 1, 1, 2000, 60, 80, 80, 15)), ("Gentle Hollow 15", rs(1, 1, 1, 1500, 50, 80, 70, 15)),
                   ("Key Glue 10", rs(0, 1, 2, 1200, 50, 80, 80, 10)), ("Air Bells 10", rs(2, 2, 1, 1500, 70, 60, 90, 10)), ("Low Body 15", rs(0, 0, 1, 1200, 35, 80, 60, 15)),
                   ("Mix Bus Tone 8", rs(0, 1, 2, 1000, 50, 80, 80, 8)), ("Halo 20", rs(2, 1, 2, 3000, 55, 150, 100, 20))],
        "Short & Plucky": [("Pluck Strings", rs(0, 1, 1, 300, 75, 20, 60, 55)), ("Pluck Glass", rs(2, 2, 1, 300, 80, 20, 60, 55)), ("Pluck Hollow", rs(1, 1, 1, 300, 60, 20, 60, 55)),
                           ("Marimba-ish", rs(1, 1, 0, 400, 55, 20, 50, 60)), ("Music Box-ish", rs(2, 2, 0, 500, 85, 20, 60, 60)), ("Steel Drum-ish", rs(2, 1, 1, 600, 65, 20, 60, 55)),
                           ("Short Harp", rs(0, 2, 1, 400, 70, 20, 70, 55)), ("Low Pluck", rs(0, 0, 1, 350, 50, 20, 50, 55))],
    }
    for cat, items in groups.items(): add(RS, cat, items)

    # ------------------------------------------------------------------------------------------------ Fret top-ups
    fr, AC, NY, EL = g["fr"], g["ACOUSTIC"], g["NYLON"], g["ELECTRIC"]; FR = g["FRET"]
    add(FR, "Nylon", [("Nylon Ballad", fr(NY, decay=6, release=1.5, vmix=28, vsize=65, strum=40, volume=0)),
                      ("Nylon Muted Bounce", fr(NY, mute=35, release=0.15, strum=15, vmix=10, volume=0))])
    add(FR, "Crunch", [("Garage Crunch", fr(EL, pickup=2, pupos=80, amp=2, drive=20, cab=2, age=15, vmix=12, volume=-2)),
                       ("Soul Crunch Stabs", fr(EL, pupos=70, amp=2, drive=14, cab=1, mute=20, release=0.1, vmix=10, volume=-1))])
    add(FR, "Lead", [("Wah-ish Funk Lead", fr(EL, mode=2, glide=30, pupos=90, amp=2, drive=16, cab=2, mid=4, bright=70, vmix=12, volume=-2))])
    add(FR, "Lo-Fi & Soul", [("Tape Soul Arps", fr(EL, mode=1, strum=0, pupos=30, age=50, chorus=15, dmix=18, ddiv=3, vmix=20, volume=-2))])
    add(FR, "Ambient", [("Swell Pads", fr(EL, pupos=30, hard=20, pick=1, decay=16, release=4, vmix=60, vsize=95, dmix=25, ddiv=6, dfb=50, chorus=30, volume=-3)),
                        ("Frozen Harmonics", fr(EL, pickup=3, bright=80, stiff=35, pickpos=8, pick=1, hard=25, decay=14, release=4, vmix=55, vsize=90, volume=-4))])
    add(FR, "12-String & Doubles", [("Nylon Doubles", fr(NY, course=1, detune=7, width=100, vmix=18, volume=-1)),
                                    ("12-String Shimmer", fr(AC, course=2, detune=5, chorus=20, vmix=30, vsize=70, release=1.2, volume=-1)),
                                    ("Crunch Doubles", fr(EL, course=1, detune=8, width=100, pickup=2, amp=2, drive=18, cab=2, vmix=10, volume=-3))])
