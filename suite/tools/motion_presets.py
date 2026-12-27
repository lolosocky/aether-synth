"""Factory presets for LGN Motion (imported by presets.py).

A preset is a set of lanes plus the performance settings. Shapes are named as in dsp/Motion.h (read from it, so the
indices always match), targets and lengths by their names.
"""
import os, re

_here = os.path.dirname(os.path.abspath(__file__))
_src = open(os.path.join(_here, "..", "dsp", "Motion.h")).read()
SHAPES = re.findall(r'add\("[^"]+", "([^"]+)",', _src)
TARGETS = ["Volume", "Pan", "Width", "Low-pass", "High-pass", "Resonance", "Band-pass", "Vowel", "Drive", "Bitcrush", "Downsample",
           "Phaser", "Flanger", "Chorus", "Ring Mod", "Comb", "Pitch", "Tape Speed", "Stutter", "Reverse", "Delay Throw", "Reverb Throw", "Dry/Wet"]
# default From/To (percent) per target, as in dsp/Motion.h
RANGE = {"Volume": (0, 100), "Pan": (10, 90), "Width": (0, 100), "Low-pass": (35, 100), "High-pass": (0, 60), "Resonance": (20, 70),
         "Band-pass": (25, 80), "Vowel": (5, 100), "Drive": (0, 60), "Bitcrush": (0, 75), "Downsample": (0, 60), "Phaser": (0, 80),
         "Flanger": (0, 80), "Chorus": (0, 80), "Ring Mod": (0, 60), "Comb": (0, 70), "Pitch": (50, 25), "Tape Speed": (100, 0),
         "Stutter": (0, 40), "Reverse": (0, 60), "Delay Throw": (0, 80), "Reverb Throw": (0, 80), "Dry/Wet": (0, 100)}
LENS = ["1/16", "1/8T", "1/8", "1/4T", "1/4", "1/2", "3/4 bar", "1 bar", "2 bars", "4 bars", "8 bars", "16 bars", "32 bars"]
MODES = {"loop": 0, "once": 1, "note": 2, "hit": 3}
MOVE_Q = ["Off", "1/16", "1/8", "1/4", "1/2", "1 bar"]
DELAY = ["1/16", "1/8T", "1/8", "1/8D", "1/4T", "1/4", "1/4D", "1/2"]
XY = ["None"] + TARGETS
# stutter target values that pick each size (centre of its band)
ST = {"1/4": 100 / 12, "1/8": 300 / 12, "1/16": 500 / 12, "1/32": 700 / 12, "1/64": 900 / 12, "1/128": 1100 / 12}

def L(target, shape, length="1 bar", mode="loop", lo=None, hi=None, smooth=3, bar=1):
    assert target in TARGETS, target
    assert shape in SHAPES, shape
    d_lo, d_hi = RANGE[target]
    return dict(target=TARGETS.index(target), shape=SHAPES.index(shape), len=LENS.index(length), mode=MODES[mode],
                lo=d_lo if lo is None else lo, hi=d_hi if hi is None else hi, smooth=smooth, bar=bar)

def P(*lanes, mq="1/16", mlen=1, xt="Low-pass", yt="Stutter", ddiv="1/8D", dfb=45, vsize=70, vdecay=3.2, hit=50, mix=100, out=0):
    v = {}
    for i, ln in enumerate(lanes):
        k = f"l{i + 1}"
        v.update({k + "on": 1, k + "tgt": ln["target"], k + "shape": ln["shape"], k + "len": ln["len"], k + "mode": ln["mode"],
                  k + "lo": ln["lo"], k + "hi": ln["hi"], k + "smooth": ln["smooth"], k + "bar": ln["bar"]})
    v.update(mq=MOVE_Q.index(mq), mlen=mlen, xt=XY.index(xt), yt=XY.index(yt), ddiv=DELAY.index(ddiv), dfb=dfb, vsize=vsize, vdecay=vdecay,
             hit=hit, mix=mix, out=out)
    return v

MOTION = [
    # ---- Boom Bap Bounce: groove you can feel, nothing that sounds like an effect
    ("Boom Bap Bounce", "Dilla Drunk Gate",     P(L("Volume", "Dilla Gate", lo=35, smooth=6))),
    ("Boom Bap Bounce", "Soft Knock Pump",      P(L("Volume", "Pump Soft", "1 bar", lo=55, smooth=4))),
    ("Boom Bap Bounce", "Backbeat Lift",        P(L("High-pass", "Backbeat", lo=0, hi=18, smooth=12), L("Width", "Backbeat", lo=50, hi=70, smooth=12))),
    ("Boom Bap Bounce", "Head Nod Filter",      P(L("Low-pass", "Wobble 1/4", lo=62, hi=100, smooth=10))),
    ("Boom Bap Bounce", "Swing Chop",           P(L("Volume", "3-3-2", lo=40, smooth=5))),
    ("Boom Bap Bounce", "Off-Beat Air",         P(L("High-pass", "Off-Beat", lo=0, hi=25, smooth=8), L("Reverb Throw", "Off-Beat", lo=0, hi=18))),
    ("Boom Bap Bounce", "Loop Breathe",         P(L("Low-pass", "Breath", "2 bars", lo=70, hi=100, smooth=20), L("Volume", "Breath", "2 bars", lo=85, hi=100))),
    ("Boom Bap Bounce", "Crate Bounce",         P(L("Volume", "Pump 1/8", lo=60, smooth=4), L("Low-pass", "Pump 1/8", lo=75, hi=100, smooth=6))),
    ("Boom Bap Bounce", "Lazy Bar End",         P(L("Tape Speed", "Last Beat", lo=100, hi=82, smooth=40))),
    # ---- Sidechain Pumps
    ("Sidechain Pumps", "Pump Quarter",         P(L("Volume", "Pump 1/4", lo=20))),
    ("Sidechain Pumps", "Pump Eighth",          P(L("Volume", "Pump 1/8", lo=30))),
    ("Sidechain Pumps", "Pump Hard",            P(L("Volume", "Pump Hard", lo=5))),
    ("Sidechain Pumps", "Pump Soft Glue",       P(L("Volume", "Pump Soft", lo=60))),
    ("Sidechain Pumps", "Pump Triplet",         P(L("Volume", "Pump Triplet", lo=25))),
    ("Sidechain Pumps", "Pump + Filter",        P(L("Volume", "Pump 1/4", lo=30), L("Low-pass", "Pump 1/4", lo=55, hi=100))),
    ("Sidechain Pumps", "Pump Wide",            P(L("Volume", "Pump 1/4", lo=30), L("Width", "Pump 1/4", lo=20, hi=80))),
    ("Sidechain Pumps", "Pump Half Time",       P(L("Volume", "Pump 1/4", "2 bars", lo=25))),
    ("Sidechain Pumps", "Hit Pump",             P(L("Volume", "Ramp Up", "1/4", mode="hit", lo=15, smooth=1), hit=55)),
    # ---- Filter Moves
    ("Filter Moves", "Slow Open 4 Bars",        P(L("Low-pass", "Curve Up", "4 bars", lo=30, hi=100))),
    ("Filter Moves", "Slow Close 4 Bars",       P(L("Low-pass", "Curve Down", "4 bars", lo=30, hi=100))),
    ("Filter Moves", "Underwater Wobble",       P(L("Low-pass", "Wobble 1/8", lo=35, hi=70, smooth=6), L("Resonance", "Hold Top", lo=55, hi=55))),
    ("Filter Moves", "Thin Out Build",          P(L("High-pass", "Riser", "4 bars", lo=0, hi=62), L("Resonance", "Riser", "4 bars", lo=20, hi=55))),
    ("Filter Moves", "Talk Box Steps",          P(L("Low-pass", "Random 1/8", lo=40, hi=85, smooth=8), L("Resonance", "Hold Top", lo=65, hi=65))),
    ("Filter Moves", "Band Sweep",              P(L("Band-pass", "Triangle", "2 bars", lo=15, hi=85))),
    ("Filter Moves", "Resonant Saw",            P(L("Low-pass", "Saw Down x4", lo=40, hi=90, smooth=4), L("Resonance", "Hold Top", lo=70, hi=70))),
    ("Filter Moves", "DJ Kill Low",             P(L("High-pass", "Half Up", "2 bars", lo=0, hi=45, smooth=40))),
    ("Filter Moves", "Telephone Swell",         P(L("Band-pass", "Arc", "2 bars", lo=0, hi=50, smooth=10))),
    # ---- Stutter & Glitch
    ("Stutter & Glitch", "Roll The Last Beat",  P(L("Stutter", "Roll Up", "1 bar", lo=0, hi=ST["1/64"], smooth=0.1))),
    ("Stutter & Glitch", "Eighth Repeat End",   P(L("Stutter", "Last Beat", "1 bar", lo=0, hi=ST["1/8"], smooth=0.1))),
    ("Stutter & Glitch", "Glitch Bar",          P(L("Stutter", "Glitch", "1 bar", lo=0, hi=ST["1/32"], smooth=0.1), L("Bitcrush", "Glitch", "1 bar", lo=0, hi=40))),
    ("Stutter & Glitch", "Machine Gun Snare",   P(L("Stutter", "Last Beat", "2 bars", lo=0, hi=ST["1/32"], smooth=0.1))),
    ("Stutter & Glitch", "Half Bar Repeat",     P(L("Stutter", "Half Up", "2 bars", lo=0, hi=ST["1/4"], smooth=0.1))),
    ("Stutter & Glitch", "Stairs Stutter",      P(L("Stutter", "Stairs Up 4", "1 bar", lo=ST["1/4"], hi=ST["1/32"], smooth=0.1))),
    ("Stutter & Glitch", "Reverse Tail",        P(L("Reverse", "Last Beat", "1 bar", lo=0, hi=56, smooth=0.1))),
    ("Stutter & Glitch", "Glitch Gate",         P(L("Volume", "Glitch", lo=0, smooth=1), L("Downsample", "Glitch", lo=0, hi=45))),
    ("Stutter & Glitch", "Random Repeats",      P(L("Stutter", "Random Steps", "2 bars", lo=0, hi=ST["1/64"], smooth=0.1))),
    # ---- Tape & Vinyl
    ("Tape & Vinyl", "Tape Stop Every 4",       P(L("Tape Speed", "Last Bar Build", "4 bars", lo=100, hi=0, smooth=1))),
    ("Tape & Vinyl", "Tape Stop Every 2",       P(L("Tape Speed", "Last Bar Build", "2 bars", lo=100, hi=0, smooth=1))),
    ("Tape & Vinyl", "Wow & Flutter",           P(L("Pitch", "Tape Wow", "2 bars", lo=47, hi=50, smooth=30))),
    ("Tape & Vinyl", "Warped Record",           P(L("Pitch", "Smooth Random", "2 bars", lo=47, hi=53, smooth=40), L("Low-pass", "Hold Top", lo=72, hi=72))),
    ("Tape & Vinyl", "Spin Down End",           P(L("Tape Speed", "Last Beat", "1 bar", lo=100, hi=40, smooth=60))),
    ("Tape & Vinyl", "Rewind Last Beat",        P(L("Reverse", "Last Beat", "4 bars", lo=0, hi=85, smooth=0.1))),
    ("Tape & Vinyl", "Old Deck Drag",           P(L("Tape Speed", "Drop At End", "1 bar", lo=90, hi=100, smooth=50), L("Low-pass", "Hold Top", lo=78, hi=78))),
    ("Tape & Vinyl", "Scratch Bar End",         P(L("Reverse", "Zigzag 1/16", "1 bar", lo=0, hi=100, smooth=0.1), L("Volume", "Hold Top", lo=90, hi=90))),
    # ---- Throws
    ("Throws", "Delay On The 4",                P(L("Delay Throw", "Last Beat", lo=0, hi=85), ddiv="1/8D", dfb=50)),
    ("Throws", "Reverb On The 4",               P(L("Reverb Throw", "Last Beat", lo=0, hi=85), vsize=80, vdecay=4)),
    ("Throws", "Backbeat Echo",                 P(L("Delay Throw", "Backbeat", lo=0, hi=60), ddiv="1/8", dfb=35)),
    ("Throws", "Every 4 Bars Delay",            P(L("Delay Throw", "Last Beat", "4 bars", lo=0, hi=90), ddiv="1/4D", dfb=60)),
    ("Throws", "Dub Siren Space",               P(L("Delay Throw", "Off-Beat", "2 bars", lo=0, hi=70), L("Reverb Throw", "Last Beat", "2 bars", lo=0, hi=60), ddiv="1/4D", dfb=70)),
    ("Throws", "Cathedral Tail",                P(L("Reverb Throw", "Last Beat", "2 bars", lo=0, hi=100), vsize=100, vdecay=8)),
    ("Throws", "Slap Echo Chops",               P(L("Delay Throw", "Chop Short", lo=0, hi=50), ddiv="1/16", dfb=20)),
    ("Throws", "Wash Builder",                  P(L("Reverb Throw", "Riser", "4 bars", lo=0, hi=90), vsize=90, vdecay=6)),
    # ---- Builds & Risers
    ("Builds & Risers", "8 Bar Riser",          P(L("High-pass", "Riser", "8 bars", lo=0, hi=60), L("Reverb Throw", "Riser", "8 bars", lo=0, hi=70), L("Resonance", "Riser", "8 bars", lo=20, hi=50))),
    ("Builds & Risers", "4 Bar Riser",          P(L("High-pass", "Riser", "4 bars", lo=0, hi=60), L("Reverb Throw", "Riser", "4 bars", lo=0, hi=70))),
    ("Builds & Risers", "Pump Build",           P(L("Volume", "Pump 1/8", "1 bar", lo=0), L("High-pass", "Riser", "4 bars", lo=0, hi=50))),
    ("Builds & Risers", "Snare Roll Build",     P(L("Stutter", "Stairs Up 4", "4 bars", lo=ST["1/4"], hi=ST["1/32"], smooth=0.1), L("High-pass", "Riser", "4 bars", lo=0, hi=45))),
    ("Builds & Risers", "Pitch Climb",          P(L("Pitch", "Riser", "4 bars", lo=50, hi=75, smooth=20), L("High-pass", "Riser", "4 bars", lo=0, hi=40))),
    ("Builds & Risers", "Last Bar Lift",        P(L("High-pass", "Last Bar Build", "4 bars", lo=0, hi=55), L("Volume", "Last Bar Build", "4 bars", lo=100, hi=70))),
    ("Builds & Risers", "Drop Silence",         P(L("Volume", "Drop At End", "4 bars", lo=0, hi=100, smooth=2), L("Reverb Throw", "Drop At End", "4 bars", lo=80, hi=0))),
    ("Builds & Risers", "Wide Open Build",      P(L("Width", "Riser", "4 bars", lo=30, hi=100), L("Low-pass", "Curve Up", "4 bars", lo=40, hi=100))),
    # ---- Lo-Fi & Crush
    ("Lo-Fi & Crush", "Crunch Steps",           P(L("Bitcrush", "Random 1/8", lo=0, hi=65, smooth=2))),
    ("Lo-Fi & Crush", "Sampler Drift",          P(L("Downsample", "Smooth Random", "2 bars", lo=10, hi=40, smooth=30), L("Low-pass", "Hold Top", lo=75, hi=75))),
    ("Lo-Fi & Crush", "Dust On The 2 & 4",      P(L("Bitcrush", "Backbeat", lo=0, hi=55), L("Drive", "Backbeat", lo=0, hi=30))),
    ("Lo-Fi & Crush", "Crushed Fade In",        P(L("Bitcrush", "Curve Down", "4 bars", lo=0, hi=75), L("Downsample", "Curve Down", "4 bars", lo=0, hi=50))),
    ("Lo-Fi & Crush", "Broken Radio",           P(L("Band-pass", "Smooth Random", "2 bars", lo=30, hi=60, smooth=20), L("Drive", "Hold Middle", lo=40, hi=40), L("Volume", "Glitch", lo=60))),
    ("Lo-Fi & Crush", "Toy Sampler",            P(L("Downsample", "Hold Top", lo=45, hi=45), L("Bitcrush", "Hold Top", lo=55, hi=55), L("Low-pass", "Sine", "2 bars", lo=65, hi=90))),
    ("Lo-Fi & Crush", "Grit Pump",              P(L("Drive", "Pump 1/4", lo=55, hi=10), L("Volume", "Pump Soft", lo=60))),
    ("Lo-Fi & Crush", "Bit Riser",              P(L("Bitcrush", "Riser", "4 bars", lo=0, hi=80), L("High-pass", "Riser", "4 bars", lo=0, hi=35))),
    # ---- Space & Width
    ("Space & Width", "Auto Pan Eighths",       P(L("Pan", "Triangle", "1/4", lo=15, hi=85, smooth=4))),
    ("Space & Width", "Slow Pan Drift",         P(L("Pan", "Sine", "4 bars", lo=25, hi=75, smooth=20))),
    ("Space & Width", "Breathing Width",        P(L("Width", "Breath", "2 bars", lo=40, hi=95))),
    ("Space & Width", "Ping Pong Chops",        P(L("Pan", "Square", "1/4", lo=10, hi=90, smooth=3))),
    ("Space & Width", "Chorus Swell",           P(L("Chorus", "Arc", "2 bars", lo=0, hi=90))),
    ("Space & Width", "Jet Flanger",            P(L("Flanger", "Sine", "4 bars", lo=20, hi=100))),
    ("Space & Width", "Phase Drift",            P(L("Phaser", "Breath", "4 bars", lo=20, hi=95))),
    ("Space & Width", "Mono Into Wide",         P(L("Width", "Ramp Up", "4 bars", lo=0, hi=90))),
    # ---- Vocal FX
    ("Vocal FX", "Talking Vowels",              P(L("Vowel", "Smooth Random", "2 bars", lo=5, hi=100, smooth=20))),
    ("Vocal FX", "Wah Steps",                   P(L("Vowel", "Random 1/8", lo=5, hi=100, smooth=10))),
    ("Vocal FX", "Phone Verse",                 P(L("Band-pass", "Hold Middle", lo=50, hi=50), L("Drive", "Hold Middle", lo=30, hi=30))),
    ("Vocal FX", "Adlib Echo",                  P(L("Delay Throw", "Last Beat", "2 bars", lo=0, hi=90), ddiv="1/4", dfb=55)),
    ("Vocal FX", "Hook Lift",                   P(L("Width", "Hold Top", lo=80, hi=80), L("Chorus", "Hold Middle", lo=35, hi=35), L("Reverb Throw", "Backbeat", lo=0, hi=30))),
    ("Vocal FX", "Robot Ring",                  P(L("Ring Mod", "Hold Middle", lo=30, hi=30), L("Comb", "Sine", "2 bars", lo=10, hi=45))),
    ("Vocal FX", "Chipmunk Chop",               P(L("Pitch", "Off-Beat", lo=50, hi=75, smooth=4), L("Volume", "Gate 1/8", lo=30))),
    ("Vocal FX", "Demon Drop",                  P(L("Pitch", "Last Beat", "2 bars", lo=50, hi=10, smooth=40), L("Drive", "Last Beat", "2 bars", lo=0, hi=40))),
    # ---- Trap & Modern
    ("Trap & Modern", "Hi-Hat Roll Gate",       P(L("Volume", "Gate 1/16", lo=10))),
    ("Trap & Modern", "Triplet Chop",           P(L("Volume", "Triplet Gate", lo=10))),
    ("Trap & Modern", "Tape Stop Bar 4",        P(L("Tape Speed", "Last Bar Build", "4 bars", lo=100, hi=0, smooth=1), L("Low-pass", "Last Bar Build", "4 bars", lo=100, hi=45))),
    ("Trap & Modern", "Stutter Into Drop",      P(L("Stutter", "Roll Up", "4 bars", lo=0, hi=ST["1/64"], smooth=0.1))),
    ("Trap & Modern", "808 Dive End",           P(L("Pitch", "Last Beat", "1 bar", lo=50, hi=25, smooth=30))),
    ("Trap & Modern", "Dark Pump",              P(L("Volume", "Pump 1/4", lo=15), L("Low-pass", "Hold Top", lo=65, hi=65))),
    ("Trap & Modern", "Trance Gate",            P(L("Volume", "Trance Gate", lo=0, smooth=2))),
    ("Trap & Modern", "Half Speed Bar",         P(L("Tape Speed", "Half Up", "4 bars", lo=100, hi=50, smooth=1))),
    # ---- Transitions
    ("Transitions", "Filter Out 8",             P(L("Low-pass", "Curve Down", "8 bars", lo=25, hi=100))),
    ("Transitions", "Filter In 8",              P(L("Low-pass", "Curve Up", "8 bars", lo=25, hi=100))),
    ("Transitions", "Drop Out Last Beat",       P(L("Volume", "Drop At End", "2 bars", lo=0, hi=100, smooth=2))),
    ("Transitions", "Reverse Into Bar",         P(L("Reverse", "Last Beat", "4 bars", lo=0, hi=56, smooth=0.1), L("Reverb Throw", "Last Beat", "4 bars", lo=0, hi=50))),
    ("Transitions", "Wash Out",                 P(L("Reverb Throw", "Ramp Up", "4 bars", lo=0, hi=100), L("Volume", "Curve Down", "4 bars", lo=20, hi=100))),
    ("Transitions", "Echo Out",                 P(L("Delay Throw", "Ramp Up", "4 bars", lo=0, hi=100), L("Volume", "Curve Down", "4 bars", lo=0, hi=100), ddiv="1/4D", dfb=70)),
    ("Transitions", "Fade In 4",                P(L("Volume", "Fade In" if "Fade In" in SHAPES else "Curve Up", "4 bars", lo=0, hi=100))),
    ("Transitions", "Thin Then Slam",           P(L("High-pass", "Drop At End", "4 bars", lo=0, hi=55, smooth=5))),
    # ---- Hit Reactive (restarts on the hits of the audio: drums, chops)
    ("Hit Reactive", "Hit Filter Pluck",        P(L("Low-pass", "Spike", "1/4", mode="hit", lo=40, hi=100, smooth=1), hit=55)),
    ("Hit Reactive", "Hit Duck",                P(L("Volume", "Curve Up", "1/8", mode="hit", lo=20, smooth=1), hit=55)),
    ("Hit Reactive", "Hit Stutter",             P(L("Stutter", "Spike", "1/8", mode="hit", lo=0, hi=ST["1/32"], smooth=0.1), hit=40)),
    ("Hit Reactive", "Hit Space",               P(L("Reverb Throw", "Spike", "1/4", mode="hit", lo=0, hi=60), hit=55)),
    ("Hit Reactive", "Hit Echo",                P(L("Delay Throw", "Spike", "1/8", mode="hit", lo=0, hi=70), hit=50, ddiv="1/8")),
    ("Hit Reactive", "Hit Crunch",              P(L("Bitcrush", "Spike", "1/8", mode="hit", lo=0, hi=60), hit=55)),
    ("Hit Reactive", "Hit Pan Flick",           P(L("Pan", "Spike", "1/4", mode="hit", lo=50, hi=85), hit=55)),
    ("Hit Reactive", "Hit Wah",                 P(L("Vowel", "Ramp Up", "1/4", mode="hit", lo=5, hi=90, smooth=4), hit=55)),
    # ---- Note Triggered (hold a key below C5 in FL's piano roll or on your keys)
    ("Note Triggered", "Hold To Filter",        P(L("Low-pass", "Curve Down", "1 bar", mode="note", lo=30, hi=100))),
    ("Note Triggered", "Hold To Stutter",       P(L("Stutter", "Hold Top", "1/4", mode="note", lo=0, hi=ST["1/16"], smooth=0.1))),
    ("Note Triggered", "Hold To Gate",          P(L("Volume", "Gate 1/16", mode="note", lo=0))),
    ("Note Triggered", "Hold To Tape Stop",     P(L("Tape Speed", "Curve Down", "1/2", mode="note", lo=0, hi=100, smooth=1))),
    ("Note Triggered", "Hold To Wash",          P(L("Reverb Throw", "Hold Top", "1/4", mode="note", lo=0, hi=90), vsize=90)),
    ("Note Triggered", "Hold To Echo",          P(L("Delay Throw", "Hold Top", "1/4", mode="note", lo=0, hi=90), dfb=60)),
    ("Note Triggered", "Hold To Wobble",        P(L("Low-pass", "Wobble 1/8", "1 bar", mode="note", lo=35, hi=80), L("Resonance", "Hold Top", "1 bar", mode="note", lo=60, hi=60))),
    ("Note Triggered", "Hold To Crush",         P(L("Bitcrush", "Hold Top", "1/4", mode="note", lo=0, hi=70), L("Downsample", "Hold Top", "1/4", mode="note", lo=0, hi=40))),
    # ---- Performance XY (no lanes: grab the pad, then Catch what you liked)
    ("Performance XY", "Filter x Stutter",      P(xt="Low-pass", yt="Stutter")),
    ("Performance XY", "Filter x Resonance",    P(xt="Low-pass", yt="Resonance")),
    ("Performance XY", "Pan x Width",           P(xt="Pan", yt="Width")),
    ("Performance XY", "Delay x Reverb",        P(xt="Delay Throw", yt="Reverb Throw", dfb=55)),
    ("Performance XY", "Tape x Crush",          P(xt="Tape Speed", yt="Bitcrush")),
    ("Performance XY", "Vowel x Drive",         P(xt="Vowel", yt="Drive")),
    ("Performance XY", "Pitch x Reverse",       P(xt="Pitch", yt="Reverse")),
    ("Performance XY", "High-pass x Volume",    P(xt="High-pass", yt="Volume")),
    # ---- Producer Styles
    ("Producer Styles", "Dilla Wobble Gate",    P(L("Volume", "Dilla Gate", lo=30, smooth=5), L("Pitch", "Tape Wow", "2 bars", lo=48, hi=50, smooth=30))),
    ("Producer Styles", "Madlib Warble",        P(L("Pitch", "Smooth Random", "4 bars", lo=47, hi=52, smooth=50), L("Downsample", "Hold Top", lo=20, hi=20), L("Low-pass", "Breath", "4 bars", lo=65, hi=85))),
    ("Producer Styles", "Alchemist Filter Ride", P(L("Low-pass", "Smooth Random", "8 bars", lo=45, hi=100, smooth=40))),
    ("Producer Styles", "Griselda Grit",        P(L("Drive", "Hold Middle", lo=22, hi=22), L("Low-pass", "Hold Top", lo=80, hi=80), L("Tape Speed", "Last Bar Build", "8 bars", lo=100, hi=60, smooth=20))),
    ("Producer Styles", "Pete Rock Filter Horns", P(L("High-pass", "Sine", "4 bars", lo=0, hi=35, smooth=20), L("Low-pass", "Sine", "4 bars", lo=75, hi=100, smooth=20))),
    ("Producer Styles", "Kanye Soul Chop",      P(L("Pitch", "Hold Top", lo=58, hi=58), L("Volume", "Chop Short", lo=25, smooth=3))),
    ("Producer Styles", "Metro Tape Stop",      P(L("Tape Speed", "Last Bar Build", "8 bars", lo=100, hi=0, smooth=1), L("Volume", "Pump 1/4", lo=40))),
    ("Producer Styles", "DOOM Dusty Drift",     P(L("Bitcrush", "Hold Middle", lo=35, hi=35), L("Pitch", "Tape Wow", "4 bars", lo=47, hi=50, smooth=40), L("Low-pass", "Hold Top", lo=72, hi=72))),
]
