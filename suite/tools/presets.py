#!/usr/bin/env python3
"""Factory presets for the LGN suite.

Each plugin gets <plugin>/Presets.inc, a C++ function returning its preset list.
Values are in real units (Hz, dB, ms, %, choice index). Any parameter a preset leaves out
goes to its default when the preset loads, so each preset is complete on its own.

Run from suite/:  python3 tools/presets.py
"""
import os, sys

# ---------------------------------------------------------------- EQ
# band shorthand: lc/hc = (freq, slope 0=12 1=24 2=48 dB/oct); others = (freq, gain, q)
def eq(lc=None, hc=None, ls=None, b1=None, b2=None, b3=None, hs=None, out=0):
    v = {}
    if lc: v.update(lc_on=1, lc_freq=lc[0], lc_slope=lc[1])
    if hc: v.update(hc_on=1, hc_freq=hc[0], hc_slope=hc[1])
    for name, band in (("ls", ls), ("b1", b1), ("b2", b2), ("b3", b3), ("hs", hs)):
        if band: v.update({f"{name}_freq": band[0], f"{name}_gain": band[1], f"{name}_q": band[2]})
    if out: v["out"] = out
    return v

EQ = [
    ("Vocals", "Lead Vocal Clarity",  eq(lc=(90, 1), b1=(250, -2.5, 1.2), b2=(3000, 2, 1.0), hs=(10000, 3, 0.707))),
    ("Vocals", "Rap Vocal Upfront",   eq(lc=(110, 1), b1=(300, -3, 1.4), b2=(4500, 2.5, 1.2), b3=(7500, -1.5, 4), hs=(12000, 2.5, 0.707))),
    ("Vocals", "Vocal De-Box",        eq(lc=(100, 1), b1=(420, -3.5, 1.8), b2=(1000, -1.5, 2), hs=(12000, 2, 0.707))),
    ("Vocals", "Backing Vocals",      eq(lc=(200, 1), b1=(350, -3, 1.0), b2=(2500, -1.5, 0.8), hs=(10000, 2, 0.707))),
    ("Vocals", "Air Lift",            eq(hs=(14000, 3.5, 0.6))),
    ("Drums", "Kick Punch",           eq(lc=(30, 2), b1=(62, 3, 1.4), b2=(350, -4, 1.6), b3=(3500, 3, 1.2))),
    ("Drums", "Snare Crack",          eq(lc=(80, 1), b1=(200, 2, 1.4), b2=(900, -2.5, 2), b3=(5000, 3, 1.0), hs=(10000, 1.5, 0.707))),
    ("Drums", "Hi-Hat Smooth",        eq(lc=(300, 2), b3=(6500, -2, 3), hs=(12000, 1.5, 0.707))),
    ("Drums", "808 Clean Low End",    eq(lc=(28, 2), b1=(55, 2, 1.0), b2=(250, -3, 1.2), b3=(900, 2, 1.2), hc=(9000, 0))),
    ("Drums", "Drum Bus",             eq(lc=(25, 1), ls=(80, 1.5, 0.707), b1=(400, -1.5, 1.0), hs=(10000, 2, 0.707))),
    ("Instruments", "Bass Definition", eq(lc=(35, 2), ls=(80, 1.5, 0.707), b1=(250, -2.5, 1.2), b2=(800, 2, 1.2), hc=(5000, 0))),
    ("Instruments", "Acoustic Guitar", eq(lc=(90, 1), b1=(200, -2.5, 1.2), b2=(2500, 1.5, 1.0), hs=(10000, 2, 0.707))),
    ("Instruments", "Piano Brighten",  eq(lc=(50, 1), b1=(300, -2, 1.0), hs=(8000, 2.5, 0.707))),
    ("Instruments", "Synth Lead Bite", eq(lc=(150, 1), b1=(500, -2, 1.2), b2=(2800, 2.5, 1.0), hc=(16000, 1))),
    ("Instruments", "Pad Make Room",   eq(lc=(200, 1), b1=(400, -2, 0.9), b2=(3000, -2, 0.8), hc=(12000, 0))),
    ("Mix & Master", "Master Polish",  eq(lc=(20, 2), ls=(60, 0.8, 0.7), b1=(300, -0.8, 0.8), hs=(12000, 1.2, 0.7))),
    ("Mix & Master", "Mud Cleanup",    eq(lc=(30, 1), b1=(280, -2, 0.9))),
    ("Mix & Master", "Subsonic Filter", eq(lc=(30, 2))),
    ("Creative", "Telephone",          eq(lc=(400, 2), hc=(3400, 2), b2=(1500, 4, 1.0))),
    ("Creative", "Lo-Fi Radio",        eq(lc=(250, 1), hc=(5000, 1), b1=(1000, 3, 0.8))),
]

# ---------------------------------------------------------------- Compressor  (style 0 Clean, 1 Glue, 2 Punch)
# Makeup is set by measurement (tests/host_test prints each preset's loudness change on a mix-level
# test signal peaking near -6 dBFS) so every preset lands within about 1 dB of unity: switching presets
# compares the sound, not the volume.
def comp(th, ra, at, rel, knee=6, makeup=0, mix=100, hpf=20, style=0):
    return dict(thresh=th, ratio=ra, attack=at, release=rel, knee=knee, makeup=makeup, mix=mix, schpf=hpf, style=style)

COMP = [
    ("Vocals", "Vocal Leveler",        comp(-24, 3, 5, 60, knee=6, makeup=3.5)),
    ("Vocals", "Rap Vocal Upfront",    comp(-28, 6, 2, 50, knee=3, style=2, makeup=10)),
    ("Vocals", "Vocal Gentle Glue",    comp(-20, 2, 15, 120, knee=10, style=1, makeup=1.5)),
    ("Vocals", "Vocal Parallel Body",  comp(-36, 8, 3, 80, knee=4, mix=35, style=2, makeup=15.5)),
    ("Drums", "Kick Punch",            comp(-18, 4, 25, 80, knee=3, style=2, makeup=2)),
    ("Drums", "Snare Snap",            comp(-20, 5, 15, 70, knee=3, style=2, makeup=3.5)),
    ("Drums", "Drum Bus Glue",         comp(-16, 2, 30, 150, knee=6, hpf=60, style=1, makeup=0.5)),
    ("Drums", "Drum Smash (Parallel)", comp(-40, 20, 1, 60, knee=0, mix=40, style=2, makeup=19.5)),
    ("Bass", "Bass Control",           comp(-22, 4, 15, 100, knee=6, makeup=2.5)),
    ("Bass", "808 Sustain",            comp(-26, 4, 30, 200, knee=6, makeup=4.5)),
    ("Instruments", "Acoustic Gentle", comp(-20, 2.5, 15, 120, knee=8, makeup=1.5)),
    ("Instruments", "Synth Even Out",  comp(-22, 3, 10, 100, knee=8, style=1, makeup=3)),
    ("Mix Bus", "Mix Bus Glue",        comp(-12, 2, 30, 300, knee=6, hpf=100, style=1)),
    ("Mix Bus", "Master Transparent",  comp(-8, 1.5, 30, 200, knee=12, hpf=80, style=1)),
    ("Mix Bus", "NY Parallel",         comp(-30, 8, 3, 80, knee=2, mix=30, style=2, makeup=12.5)),
    ("Utility", "Peak Catcher",        comp(-6, 10, 0.3, 50, knee=2)),
]

# ---------------------------------------------------------------- De-esser  (mode 0 Split, 1 Wide)
def ds(f, th, rng, sm=60, mode=0): return dict(freq=f, thresh=th, range=rng, smooth=sm, mode=mode)
DEESS = [
    ("Vocals", "Male Vocal",          ds(5000, -30, 6, 50)),
    ("Vocals", "Female Vocal",        ds(7000, -30, 6, 50)),
    ("Vocals", "Rap Vocal",           ds(6000, -32, 8, 40)),
    ("Vocals", "Transparent",         ds(6500, -26, 4, 80)),
    ("Vocals", "Harsh Sibilance",     ds(7500, -36, 12, 40)),
    ("Vocals", "Backing Vocals",      ds(6500, -34, 10, 50, mode=1)),
    ("Instruments", "Hi-Hat Tamer",   ds(9000, -30, 6, 30, mode=1)),
    ("Instruments", "Overheads",      ds(8000, -28, 5, 50, mode=1)),
    ("Instruments", "Guitar Squeaks", ds(3000, -32, 6, 40)),
    ("Mix Bus", "Master De-Harsh",    ds(8000, -24, 3, 100, mode=1)),
]

# ---------------------------------------------------------------- Saturator  (mode 0 Tape, 1 Tube, 2 Transistor, 3 Fuzz)
def sat(mode, drive, tone=0, mix=100, out=0, auto=1):
    return dict(mode=mode, drive=drive, tone=tone, mix=mix, out=out, autogain=auto)
SAT = [
    ("Vocals", "Tube Vocal Warmth",    sat(1, 8, 0.1)),
    ("Vocals", "Vocal Edge",           sat(2, 10, 0.25, mix=50)),
    ("Drums", "Snare Bite",            sat(2, 10, 0.3)),
    ("Drums", "Drum Crush (Parallel)", sat(2, 22, 0.1, mix=35)),
    ("Drums", "Kick Thump",            sat(0, 9, -0.25)),
    ("Bass", "808 Distortion",         sat(2, 16, 0.15)),
    ("Bass", "808 Heavy Clip",         sat(3, 20, 0.0, mix=70)),
    ("Bass", "Tube Bass Grit",         sat(1, 14, -0.2)),
    ("Instruments", "Rage Lead Fuzz",  sat(3, 24, 0.3)),
    ("Instruments", "Keys Warmth",     sat(1, 6, -0.1)),
    ("Mix Bus", "Tape Warmth",         sat(0, 6, -0.1)),
    ("Mix Bus", "Tape Bus Glue",       sat(0, 4, 0.0)),
    ("Mix Bus", "Master Analog Colour", sat(0, 2.5, 0.0)),
    ("Creative", "Lo-Fi Crunch",       sat(3, 12, -0.5, mix=50)),
]

# ---------------------------------------------------------------- Reverb  (character 0 Room, 1 Plate, 2 Hall, 3 Space)
def rv(ch, size, decay, pre, damp, lowcut, mix, width=100, mod=30):
    return dict(character=ch, size=size, decay=decay, predelay=pre, damp=damp, lowcut=lowcut, mix=mix, width=width, mod=mod)
VERB = [
    ("Vocals", "Vocal Plate",         rv(1, 50, 1.8, 40, 8000, 200, 20, mod=20)),
    ("Vocals", "Rap Vocal Room",      rv(0, 30, 0.8, 15, 6500, 250, 12, mod=15)),
    ("Vocals", "Ballad Hall",         rv(2, 75, 3.2, 60, 6000, 180, 22)),
    ("Drums", "Drum Room",            rv(0, 35, 0.6, 5, 9000, 120, 15, mod=10)),
    ("Drums", "Snare Plate",          rv(1, 45, 1.4, 10, 9000, 250, 20, mod=15)),
    ("Drums", "Small Room",           rv(0, 20, 0.4, 0, 8000, 150, 15, mod=10)),
    ("Spaces", "Concert Hall",        rv(2, 85, 2.8, 25, 7000, 100, 25)),
    ("Spaces", "Ambient Space",       rv(3, 100, 10, 80, 5000, 300, 35, mod=60)),
    ("Spaces", "Endless Pad",         rv(3, 100, 18, 40, 4500, 250, 50, mod=70)),
    ("Sends (100% wet)", "Send Plate", rv(1, 55, 2.0, 30, 7500, 250, 100, mod=20)),
    ("Sends (100% wet)", "Send Hall",  rv(2, 70, 2.6, 40, 6500, 200, 100)),
    ("Sends (100% wet)", "Send Room",  rv(0, 30, 0.7, 10, 7000, 200, 100, mod=10)),
]

# ---------------------------------------------------------------- Delay  (division index into delayDivisions(); mode 0 Stereo, 1 Ping-Pong, 2 Mono)
DIV = {"1/32": 0, "1/16T": 1, "1/16": 2, "1/16D": 3, "1/8T": 4, "1/8": 5, "1/8D": 6, "1/4T": 7, "1/4": 8, "1/4D": 9, "1/2T": 10, "1/2": 11, "1/2D": 12, "1/1": 13}
def dl(div=None, ms=None, fb=35, mix=25, lc=150, hc=8000, warmth=25, wow=10, duck=0, spread=0, mode=1):
    v = dict(feedback=fb, mix=mix, lowcut=lc, highcut=hc, warmth=warmth, wow=wow, duck=duck, spread=spread, mode=mode)
    if div: v.update(sync=1, division=DIV[div])
    else: v.update(sync=0, time=ms)
    return v
DELAY = [
    ("Vocals", "Vocal Slapback",      dl(ms=110, fb=8, mix=15, lc=300, hc=5000, warmth=30, wow=5, mode=2)),
    ("Vocals", "Vocal 1/4 Throw",     dl("1/4", fb=30, mix=18, lc=250, hc=6000, duck=50)),
    ("Vocals", "Ad-Lib Echo",         dl("1/8", fb=45, mix=25, lc=400, hc=4500, duck=40)),
    ("Vocals", "Doubler",             dl(ms=18, fb=0, mix=30, lc=150, hc=12000, warmth=10, wow=20, spread=12, mode=0)),
    ("Rhythmic", "1/8 Dotted Ping-Pong", dl("1/8D", fb=35, mix=20, duck=30)),
    ("Rhythmic", "1/16 Synth Rhythm", dl("1/16", fb=40, mix=22, hc=8000)),
    ("Rhythmic", "Triplet Bounce",    dl("1/8T", fb=35, mix=20, hc=7000)),
    ("Character", "Tape Echo",        dl(ms=350, fb=45, mix=25, lc=150, hc=4000, warmth=60, wow=35, mode=2)),
    ("Character", "Dub Delay",        dl("1/4D", fb=70, mix=30, lc=300, hc=3000, warmth=50, wow=20)),
    ("Character", "Ambient Wash",     dl("1/2", fb=65, mix=35, hc=5000, warmth=30, wow=25, duck=20)),
    ("Character", "Guitar Slapback",  dl(ms=120, fb=10, mix=22, warmth=40, wow=5, mode=2)),
    ("Sends (100% wet)", "Send 1/4",  dl("1/4", fb=35, mix=100, lc=250, hc=6000)),
    ("Sends (100% wet)", "Send 1/8 Dotted", dl("1/8D", fb=35, mix=100, lc=250, hc=6000)),
]

# ---------------------------------------------------------------- Limiter
def lm(inp, ceil, rel, tp=1, auto=1): return dict(input=inp, ceiling=ceil, release=rel, truepeak=tp, autorel=auto)
LIMIT = [
    ("Mastering", "Streaming (-1 dBTP)",  lm(4, -1.0, 80)),
    ("Mastering", "Loud Master",          lm(8, -0.3, 50)),
    ("Mastering", "Hip-Hop Loud",         lm(10, -0.8, 40)),
    ("Mastering", "Transparent Safety",   lm(0, -0.3, 100)),
    ("Mastering", "Club Master",          lm(7, -0.5, 60)),
    ("Mixing", "Mix Bus Peak Catch",      lm(2, -1.0, 60)),
    ("Mixing", "Drum Bus Smash",          lm(12, -1.0, 20, tp=0, auto=0)),
    ("Mixing", "808 Limit",               lm(6, -1.0, 30, tp=0)),
    ("Mixing", "Vocal Peak Control",      lm(3, -3.0, 50)),
]

# ---------------------------------------------------------------- Clipper
# shape: 0 Hard 1 Smooth 2 Soft 3 Analog 4 Tape; os: 0 1x .. 4 16x; split: 0 Off 1 60 2 90 3 120 4 180 5 250 Hz
def cl(inp, shape, knee=25, ceil=-0.1, os=2, split=0, mix=100, out=0, auto=0, strict=1, delta=0):
    return dict(input=inp, shape=shape, knee=knee, ceiling=ceil, os=os, split=split, mix=mix, output=out, autogain=auto, strict=strict, delta=delta)
CLIP = [
    ("Drums", "Drum Bus Punch",            cl(4, 0, 20, -1.0)),
    ("Drums", "Snare Crack",               cl(6, 0, 10, -1.0)),
    ("Drums", "Kick Click",                cl(5, 1, ceil=-1.0)),
    ("Drums", "Boom Bap Grit",             cl(7, 3, mix=85, ceil=-1.0)),
    ("Drums", "Breakbeat Crunch",          cl(9, 3, ceil=-1.0, os=1)),
    ("Drums", "Trap Drums Loud",           cl(8, 0, 0, -0.5, os=3)),
    ("Drums", "Parallel Smash",            cl(14, 0, 0, -1.0, mix=40)),
    ("Drums", "Hat Tamer",                 cl(3, 2, ceil=-2.0)),
    ("808", "808 Clip",                    cl(6, 0, 30, -1.0, os=3)),
    ("808", "808 Warmth",                  cl(6, 4, ceil=-1.0)),
    ("808", "808 Distorted",               cl(14, 3, ceil=-1.0, os=3)),
    ("808", "808 Clean Sub, Dirty Top",    cl(8, 0, 20, -1.0, os=3, split=2)),
    ("Master", "Hip-Hop Master Loud",      cl(5, 1, ceil=-0.3, os=4)),
    ("Master", "Transparent Master",       cl(3, 1, ceil=-0.3, os=4)),
    ("Master", "Trap Master",              cl(7, 0, 40, -0.3, os=3, split=2)),
    ("Master", "Bass Split Master",        cl(5, 1, ceil=-0.3, os=3, split=3)),
    ("Master", "Pre-Limiter Clip",         cl(3, 2, ceil=-1.5, os=3)),
    ("Master", "Streaming Safe",           cl(2, 1, ceil=-1.0, os=4)),
    ("Master", "Lo-Fi Master",             cl(6, 4, ceil=-1.0, os=1)),
    ("Mix", "Vocal Peak Shave",            cl(3, 2, ceil=-3.0)),
    ("Mix", "Soft Glue",                   cl(2, 2, ceil=-1.0)),
    ("Mix", "Tape Saturation",             cl(6, 4, ceil=-1.0, auto=1)),
    ("Mix", "Synth Bite",                  cl(10, 4, ceil=-1.0, auto=1)),
    ("Mix", "Guitar Fuzz",                 cl(18, 3, ceil=-3.0, auto=1)),
    ("Creative", "Digital Grit (No Oversampling)", cl(12, 0, 0, -1.0, os=0)),
    ("Creative", "Sample Crunch",          cl(9, 0, 10, -1.0, os=0, mix=70)),
    ("Creative", "Hear What You Cut",      cl(6, 0, 20, -1.0, delta=1)),
]

# ---------------------------------------------------------------- Freeze
# size: 0 1024, 1 2048, 2 4096, 3 8192
def fz(freeze=0, fade=300, blur=0, smear=0, shift=0, tilt=0, width=0, size=2, mix=100, out=0, midi=0):
    return dict(freeze=freeze, fade=fade, blur=blur, smear=smear, shift=shift, tilt=tilt, width=width, size=size, mix=mix, output=out, midi=midi)
FREEZE = [
    ("Freeze", "Infinite Pad",              fz(1, 800, smear=15, width=40)),
    ("Freeze", "Choir Hold",                fz(1, 1200, smear=30, width=70, size=3)),
    ("Freeze", "Dark Drone",                fz(1, 1500, smear=20, shift=-12, tilt=-3, width=60, size=3)),
    ("Freeze", "Glass Shimmer",             fz(1, 600, smear=10, shift=12, tilt=2, width=50, mix=60)),
    ("Freeze", "Fifth Up",                  fz(1, 400, smear=10, shift=7, width=40, mix=70)),
    ("Freeze", "Sub Freeze",                fz(1, 500, shift=-12, tilt=-2, size=3)),
    ("Freeze", "Vocal Freeze",              fz(1, 200, smear=5, width=30, size=1)),
    ("Freeze", "Stutter Freeze",            fz(1, 20, size=0)),
    ("Blur", "Light Wash",                  fz(blur=25, mix=50)),
    ("Blur", "Spectral Reverb",             fz(blur=55, smear=40, width=60, mix=45)),
    ("Blur", "Dream Blur",                  fz(blur=60, smear=25, tilt=-1.5, width=50, mix=60)),
    ("Blur", "Long Smear",                  fz(blur=80, smear=50, width=50, mix=70)),
    ("Blur", "Ghost Trail",                 fz(blur=45, smear=60, width=40, mix=35)),
    ("Blur", "Ad-lib Tail",                 fz(blur=50, smear=30, width=50, mix=40, size=1)),
    ("Texture", "Granular Wash",            fz(blur=40, smear=80, width=60, mix=70)),
    ("Texture", "Noise Bloom",              fz(blur=30, smear=100, tilt=1, width=70, mix=60)),
    ("Texture", "Underwater",               fz(blur=40, smear=20, tilt=-4, mix=80)),
    ("Texture", "Bright Air",               fz(blur=30, smear=30, tilt=3, width=60, mix=40)),
    ("Texture", "Octave Down Haze",         fz(blur=35, smear=25, shift=-12, tilt=-1, width=40, mix=50)),
    ("MIDI", "Hold A Key To Freeze",        fz(fade=150, midi=1)),
    ("MIDI", "Key Pad",                     fz(fade=600, smear=15, width=50, midi=1)),
    ("MIDI", "Key Shimmer",                 fz(fade=400, smear=10, shift=12, width=50, mix=60, midi=1)),
]

# ---------------------------------------------------------------- Gravity  (key and scale are left alone: they belong to the song)
def gv(pull, drift, mass, floor, mix=100): return dict(pull=pull, drift=drift, mass=mass, floor=floor, mix=mix)
GRAVITY = [
    ("Subtle", "Gentle Tune",       gv(35, 150, 10, 150)),
    ("Subtle", "Gentle Blend",      gv(100, 80, 20, 150, mix=30)),
    ("Subtle", "Harmonic Glow",     gv(80, 80, 50, 150, mix=40)),
    ("Lock", "Lock to Key",         gv(100, 20, 30, 120)),
    ("Lock", "808 Tuner",           gv(90, 40, 20, 40)),
    ("Lock", "Drums Into Key",      gv(70, 30, 40, 200)),
    ("Creative", "Vocal Hum",       gv(60, 200, 60, 250, mix=60)),
    ("Creative", "Slow Morph",      gv(100, 1000, 30, 150)),
    ("Creative", "Noise to Tone",   gv(100, 10, 100, 80)),
]

# ---------------------------------------------------------------- Duck  (rate 0=1/1 1=1/2 2=1/4 3=1/8 4=1/16; mode 0 Tempo, 1 Kick)
def dk(mode, amount, release, rate=2): return dict(mode=mode, amount=amount, release=release, rate=rate)
DUCK = [
    ("Tempo", "Classic 1/4 Pump",   dk(0, 75, 50)),
    ("Tempo", "Subtle Breathing",   dk(0, 35, 45)),
    ("Tempo", "Hard EDM Pump",      dk(0, 100, 60)),
    ("Tempo", "1/8 Groove",         dk(0, 60, 35, rate=3)),
    ("Tempo", "1/16 Stutter",       dk(0, 85, 20, rate=4)),
    ("Tempo", "Half-Time Swell",    dk(0, 70, 70, rate=1)),
    ("Tempo", "Bar Swell",          dk(0, 85, 85, rate=0)),
    ("Kick", "808 Under Kick",      dk(1, 85, 15)),
    ("Kick", "Bass Make Room",      dk(1, 70, 30)),
    ("Kick", "Pad Pump",            dk(1, 85, 60)),
    ("Kick", "Vocal Nudge",         dk(1, 25, 25)),
    ("Kick", "Mix Bus Bounce",      dk(1, 30, 35)),
]

# ---------------------------------------------------------------- Fret (guitar)
# choices: mode 0 Guitar 1 Free 2 Legato | strumdir 0 Down 1 Up 2 Alt | pick 0 Pick 1 Finger 2 Thumb | course 0 Single 1 Double 2 12-String
#          body 0 None 1 Dreadnought 2 Parlor 3 Classical 4 Jumbo 5 Archtop | pickup 0 Off 1 Single 2 Humbucker 3 Piezo
#          amp 0 Off 1 Clean 2 Crunch 3 Lead 4 Fuzz | cab 0 Off 1 1x12 2 2x12 3 4x12 | ddiv 0 1/16 1 1/8T 2 1/8 3 1/8D 4 1/4T 5 1/4 6 1/4D 7 1/2
#          tuning 0 Standard 1 Drop D 2 Half Down 3 Open D 4 DADGAD 5 Open G
ACOUSTIC = dict(body=1, pickup=0, amp=0, cab=0, vmix=15)
NYLON = dict(body=3, pick=1, bright=42, stiff=5, noise=12, hard=45, pickup=0, amp=0, cab=0)
ELECTRIC = dict(body=0, pickup=1, pupos=50, amp=1, drive=6, cab=1, vmix=15, noise=20)
REAL = dict(source=1, body=0, pickup=0, amp=0, cab=0, vmix=15)   # the recordings: clean electric
REAL_NYLON = dict(source=2, body=0, pickup=0, amp=0, cab=0, vmix=18)   # and nylon
def fr(base, **kw): d = dict(base); d.update(kw); return d
FRET = [
    ("Acoustic", "Steel Strummer",        fr(ACOUSTIC, strum=35, release=0.6, bright=60, decay=5)),
    ("Acoustic", "Campfire Dreadnought",  fr(ACOUSTIC, bodyamt=85, bright=55, strum=45, humanize=45, release=0.8, vmix=10)),
    ("Acoustic", "Bright Jumbo",          fr(ACOUSTIC, body=4, bright=72, decay=6, noise=40, release=0.7)),
    ("Acoustic", "Parlor Fingerpicking",  fr(ACOUSTIC, body=2, pick=1, hard=45, pickpos=22, strum=0, release=1.2, bright=50, vmix=18)),
    ("Acoustic", "Pop Acoustic",          fr(ACOUSTIC, bright=68, hard=70, decay=4, release=0.5, chorus=10, vmix=16, width=75)),
    ("Acoustic", "Muted Acoustic Rhythm", fr(ACOUSTIC, mute=45, release=0.15, strum=25, bright=55, vmix=10)),
    ("Acoustic", "Soft Fingerstyle",      fr(ACOUSTIC, pick=1, hard=35, bright=45, decay=6, release=1.5, vmix=22, strum=0)),
    ("Acoustic", "DADGAD Drone",          fr(ACOUSTIC, tuning=4, release=2, decay=8, vmix=25, vsize=70)),
    ("Acoustic", "Open G Slide",          fr(ACOUSTIC, tuning=5, mode=2, glide=120, vib=12, decay=6, release=1, bright=58)),
    ("Acoustic", "Bedroom Demo",          fr(ACOUSTIC, body=2, bright=50, hard=50, release=0.5, vmix=8, age=15)),
    ("Nylon", "Classical Nylon",          fr(NYLON, decay=4, release=1, vmix=20)),
    ("Nylon", "Bossa Thumb",              fr(NYLON, pick=2, bright=38, hard=40, release=0.4, strum=25, vmix=14)),
    ("Nylon", "Flamenco Bright",          fr(NYLON, bright=62, hard=80, strum=18, humanize=50, noise=25, release=0.5, vmix=16)),
    ("Nylon", "Lo-Fi Nylon Loop",         fr(NYLON, bright=35, age=55, vmix=18, release=0.8)),
    ("Nylon", "Spanish Lead",             fr(NYLON, mode=2, bright=50, vib=8, vibrate=5, glide=40, release=0.8, vmix=20)),
    ("Nylon", "Nylon Wash",               fr(NYLON, bright=40, decay=10, release=3, vmix=45, vsize=85, chorus=20, dmix=18, ddiv=3)),
    ("Clean Electric", "Glassy Single Coil", fr(ELECTRIC, bright=62, treble=2)),
    ("Clean Electric", "Neo-Soul Chorus",    fr(ELECTRIC, pupos=30, drive=5, chorus=45, chrate=0.6, vmix=22, pick=1, hard=50, bright=55, strum=20)),
    ("Clean Electric", "Funk Scratch",       fr(ELECTRIC, pupos=85, mute=25, release=0.06, bright=75, hard=80, drive=8, treble=3, mid=2, strum=8, vmix=8)),
    ("Clean Electric", "Clean Twin Reverb",  fr(ELECTRIC, pupos=60, drive=4, cab=2, vmix=30, vsize=55, treble=2, bright=60)),
    ("Clean Electric", "Bridge Twang",       fr(ELECTRIC, pupos=100, drive=10, bright=72, treble=3, mid=2, vmix=12, dmix=12, ddiv=2, dfb=10)),
    ("Clean Electric", "Jazz Box",           fr(ELECTRIC, body=5, bodyamt=35, pickup=2, pupos=0, drive=4, bright=35, treble=-4, bass=2, pick=2, vmix=14)),
    ("Clean Electric", "Clean Arpeggio Delay", fr(ELECTRIC, pupos=40, dmix=28, ddiv=3, dfb=38, vmix=25, chorus=15)),
    ("Clean Electric", "Warm Neck Pickup",   fr(ELECTRIC, pickup=2, pupos=0, bright=48, bass=2, treble=-2, vmix=18)),
    ("Crunch", "Blues Crunch",            fr(ELECTRIC, pickup=2, pupos=70, amp=2, drive=18, cab=2, mid=2, vmix=12)),
    ("Crunch", "Classic Rock Rhythm",     fr(ELECTRIC, pickup=2, pupos=100, amp=2, drive=24, cab=3, course=1, detune=6, width=90, mid=1, vmix=10)),
    ("Crunch", "Indie Jangle Crunch",     fr(ELECTRIC, pupos=80, amp=2, drive=12, chorus=15, vmix=18, bright=66)),
    ("Crunch", "Palm Mute Chug",          fr(ELECTRIC, pickup=2, pupos=100, amp=2, drive=26, cab=3, mute=55, release=0.05, strum=6, bass=3, vmix=6)),
    ("Crunch", "Punk Power",              fr(ELECTRIC, pickup=2, pupos=100, amp=2, drive=28, cab=3, course=1, width=100, strum=10, vmix=8)),
    ("Crunch", "Edge of Breakup",         fr(ELECTRIC, pupos=60, amp=2, drive=10, vmix=16)),
    ("Lead", "Singing Lead",              fr(ELECTRIC, mode=2, glide=50, vib=10, vibrate=5.5, pickup=2, pupos=0, amp=3, drive=30, cab=3, dmix=22, ddiv=3, dfb=35, vmix=18, decay=10, release=0.5)),
    ("Lead", "Shred Lead",                fr(ELECTRIC, mode=2, glide=25, pickup=2, pupos=100, amp=3, drive=36, cab=3, dmix=12, vmix=12, mid=3)),
    ("Lead", "Blues Lead",                fr(ELECTRIC, mode=2, glide=70, vib=14, vibrate=5, pickup=2, pupos=40, amp=2, drive=22, cab=2, vmix=16)),
    ("Lead", "Slide Lead",                fr(ELECTRIC, mode=2, glide=160, vib=8, pupos=80, amp=2, drive=18, vmix=22, bright=58)),
    ("Lead", "Fuzz Lead",                 fr(ELECTRIC, mode=2, glide=40, pickup=2, pupos=0, amp=4, drive=30, cab=2, dmix=18, ddiv=3)),
    ("Lead", "80s Chorus Lead",           fr(ELECTRIC, mode=2, pickup=2, pupos=100, amp=3, drive=28, cab=3, chorus=40, dmix=25, ddiv=3, dfb=40, vmix=30)),
    ("Lead", "Drop D Metal Rhythm",       fr(ELECTRIC, tuning=1, pickup=2, pupos=100, amp=3, drive=34, cab=3, mute=35, release=0.05, bass=3, mid=-2, treble=2, course=1, width=100, strum=4, vmix=6)),
    ("Lo-Fi & Soul", "Dusty Soul Sample",  fr(ELECTRIC, pupos=20, drive=8, age=60, vmix=20, chorus=10, bright=45, release=0.4)),
    ("Lo-Fi & Soul", "Rainy Window Nylon", fr(NYLON, age=45, vmix=25, bright=38, release=1, strum=50)),
    ("Lo-Fi & Soul", "70s Soul Rhythm",    fr(ELECTRIC, pupos=90, drive=10, mute=15, release=0.1, treble=3, age=25, vmix=12)),
    ("Lo-Fi & Soul", "Vinyl Jazz Chords",  fr(ELECTRIC, body=5, bodyamt=40, pickup=2, pupos=0, pick=2, age=55, vmix=18, bright=35)),
    ("Lo-Fi & Soul", "Tape-Warped Acoustic", fr(ACOUSTIC, age=75, vmix=18, chorus=15)),
    ("Lo-Fi & Soul", "Bedroom Lo-Fi Clean", fr(ELECTRIC, pupos=30, age=40, chorus=25, vmix=25)),
    ("Lo-Fi & Soul", "Boom Bap Loop",      fr(ELECTRIC, pickup=2, pupos=0, drive=12, age=50, mute=10, release=0.3, vmix=10, bright=40)),
    ("Ambient", "Shimmer Swell",          fr(ELECTRIC, pupos=40, decay=14, release=4, vmix=55, vsize=95, dmix=30, ddiv=6, dfb=55, chorus=25, hard=30, pick=1, strum=80)),
    ("Ambient", "Endless Pad",            fr(ACOUSTIC, pick=1, hard=25, decay=18, release=5, vmix=65, vsize=100, dmix=35, ddiv=7, dfb=60, chorus=30)),
    ("Ambient", "Dreamy Arps",            fr(ELECTRIC, dmix=35, ddiv=3, dfb=50, vmix=40, vsize=80, chorus=35)),
    ("Ambient", "Post-Rock Wall",         fr(ELECTRIC, pickup=2, amp=2, drive=20, cab=3, dmix=30, ddiv=3, dfb=55, vmix=55, vsize=95, course=1, width=100)),
    ("Ambient", "Glass Harmonics",        fr(ELECTRIC, pickup=3, amp=0, cab=0, bright=85, stiff=40, pickpos=6, hard=30, pick=1, decay=12, release=3, vmix=50, chorus=20)),
    ("Ambient", "Night Drive",            fr(ELECTRIC, pupos=30, cab=2, chorus=40, dmix=25, ddiv=3, vmix=40, age=15)),
    ("Trap & Rage", "Trap Guitar Loop",   fr(ELECTRIC, pupos=40, chorus=20, vmix=30, vsize=60, age=20, dmix=15, ddiv=3, bright=55, strum=25)),
    ("Trap & Rage", "Sad Trap Acoustic",  fr(ACOUSTIC, pick=1, hard=40, vmix=30, age=25, bright=50, release=0.8, strum=40, chorus=10)),
    ("Trap & Rage", "Melodic Drill Guitar", fr(ELECTRIC, dmix=22, ddiv=1, dfb=40, vmix=28, age=10, pick=1, hard=55)),
    ("Trap & Rage", "Rage Fuzz Guitar",   fr(ELECTRIC, amp=4, drive=32, cab=3, pickup=2, pupos=100, course=1, width=100, vmix=20, mid=-2)),
    ("Trap & Rage", "Rage Stab",          fr(ELECTRIC, pickup=2, pupos=100, amp=3, drive=30, cab=3, mute=30, release=0.1, dmix=20, ddiv=2, vmix=15)),
    ("Trap & Rage", "Astro Wash",         fr(ELECTRIC, chorus=50, chrate=0.4, dmix=30, ddiv=3, dfb=45, vmix=50, vsize=85, age=20, width=95)),
    ("Trap & Rage", "Pluggnb Clean",      fr(ELECTRIC, pupos=30, chorus=30, vmix=35, bright=60, release=0.6, dmix=12)),
    ("Trap & Rage", "Dark Trap Nylon",    fr(NYLON, bright=35, age=30, vmix=35, vsize=70, dmix=15, ddiv=3, release=1)),
    ("12-String & Doubles", "Jangle 12-String",   fr(ACOUSTIC, course=2, detune=5, bright=66, vmix=18, strum=40)),
    ("12-String & Doubles", "Electric 12-String", fr(ELECTRIC, course=2, pupos=70, chorus=10, vmix=18, bright=64)),
    ("12-String & Doubles", "Doubled Wall Acoustic", fr(ACOUSTIC, course=1, detune=9, width=100, body=4, vmix=16)),
    ("12-String & Doubles", "Folk 12-String",     fr(ACOUSTIC, course=2, detune=4, body=4, bright=60, release=1.0, strum=55, humanize=50)),
    ("12-String & Doubles", "Chorus Doubles Clean", fr(ELECTRIC, course=1, chorus=30, width=100, vmix=22)),
    # Real Electric: recordings of a Fender through a clean amp (FreePats FSBS, CC0) played by Fret's strum engine.
    # The string, body and pickup models sit out; Fret's amp, cab and effects still apply.
    ("Real Electric", "Real Clean",            fr(REAL, release=0.8, vmix=14)),
    ("Real Electric", "Real Neo-Soul Chorus",  fr(REAL, chorus=40, chrate=0.6, vmix=22, strum=20, release=0.9, width=75)),
    ("Real Electric", "Real Soul Rhythm",      fr(REAL, strum=14, release=0.3, vmix=12, age=10)),
    ("Real Electric", "Real Jazz Chords",      fr(REAL, amp=1, drive=3, treble=-4, bass=2, strum=25, release=1.0, vmix=16)),
    ("Real Electric", "Real Dusty Loop",       fr(REAL, age=45, chorus=10, vmix=18, release=0.7)),
    ("Real Electric", "Real Boom Bap Guitar",  fr(REAL, amp=1, drive=6, age=35, vmix=12, width=50, release=0.5)),
    ("Real Electric", "Real Arpeggio Delay",   fr(REAL, mode=1, strum=0, dmix=26, ddiv=3, dfb=35, vmix=24, release=1.2)),
    ("Real Electric", "Real Ambient Wash",     fr(REAL, chorus=20, dmix=20, ddiv=3, dfb=40, vmix=45, vsize=85, release=2.5)),
    ("Real Electric", "Real Funk Scratch",     fr(REAL, mute=40, release=0.08, strum=8, amp=1, drive=6, treble=3, mid=2, vmix=8)),
    ("Real Electric", "Real R&B Clean",        fr(REAL, chorus=20, vmix=25, width=85, release=1.0, strum=18)),
    ("Real Electric", "Real Lo-Fi Bedroom",    fr(REAL, amp=1, drive=4, age=55, vmix=10, release=0.6)),
    ("Real Electric", "Real Twin Reverb",      fr(REAL, amp=1, drive=4, cab=2, treble=2, vmix=32, vsize=55, release=0.9)),
    ("Real Electric", "Real Blues Crunch",     fr(REAL, amp=2, drive=16, cab=2, mid=2, vmix=12, release=0.6)),
    ("Real Electric", "Real Singing Lead",     fr(REAL, mode=2, glide=40, amp=3, drive=26, cab=3, dmix=20, ddiv=3, dfb=30, vmix=16, release=0.4)),
    # Real Nylon: a Spanish classical guitar recorded with a microphone (FreePats, CC0)
    ("Real Nylon", "Real Classical",          fr(REAL_NYLON, release=1.0, vmix=20)),
    ("Real Nylon", "Real Bossa",              fr(REAL_NYLON, strum=22, release=0.4, vmix=14, humanize=40)),
    ("Real Nylon", "Real Lo-Fi Nylon",        fr(REAL_NYLON, age=50, vmix=16, release=0.8)),
    ("Real Nylon", "Real Nylon Wash",         fr(REAL_NYLON, chorus=18, dmix=18, ddiv=3, dfb=35, vmix=45, vsize=85, release=2.5)),
    ("Real Nylon", "Real Spanish Lead",       fr(REAL_NYLON, mode=2, glide=40, release=0.8, vmix=20)),
    ("Real Nylon", "Real Boom Bap Nylon",     fr(REAL_NYLON, age=30, vmix=12, width=45, release=0.6, strum=30)),
    ("Real Nylon", "Real Sad Trap Nylon",     fr(REAL_NYLON, vmix=30, vsize=70, dmix=14, ddiv=3, dfb=25, release=1.2, width=80)),
    ("Real Nylon", "Real Fingerpicked",       fr(REAL_NYLON, mode=1, strum=0, release=1.4, vmix=18)),
]

# ---------------------------------------------------------------- Distance  (space 0 Studio 1 Room 2 Club 3 Hall 4 Street 5 Stadium 6 Field)
import math
def ds_(m, space, angle=0, keep=50, air=100, doppler=50, width=100):
    return dict(distance=round(math.log(m / 0.15) / math.log(1000), 4), space=space, angle=angle, keep=keep, air=air, doppler=doppler, width=width)
DISTANCE = [
    ("Close", "In Your Ear",          ds_(0.2, 0)),
    ("Close", "Whisper Right",        ds_(0.3, 0, angle=40)),
    ("Close", "Vocal Booth",          ds_(0.6, 0)),
    ("Close", "Ad-Lib Left",          ds_(2, 1, angle=-60)),
    ("Close", "Ad-Lib Right",         ds_(2, 1, angle=60)),
    ("Room", "Across the Room",       ds_(4, 1)),
    ("Room", "Corner of the Room",    ds_(6, 1, angle=-35)),
    ("Room", "Behind the Band",       ds_(8, 2, keep=60)),
    ("Venue", "Back of the Club",     ds_(18, 2, keep=65)),
    ("Venue", "Hall Seat",            ds_(12, 3, keep=60)),
    ("Venue", "Far Choir",            ds_(25, 3, keep=70, width=100)),
    ("Venue", "Stadium PA",           ds_(80, 5, keep=75)),
    ("Outside", "Down the Street",    ds_(40, 4, angle=30, keep=60)),
    ("Outside", "Next Block Over",    ds_(90, 4, angle=-20, keep=70)),
    ("Outside", "Across the Field",   ds_(120, 6, keep=75)),
    ("Outside", "Passing Car (automate distance)", ds_(15, 6, angle=50, doppler=100, keep=60)),
]

# ---------------------------------------------------------------- Era  (era: 0 Shellac 78, 1 AM Radio, 2 Soul Vinyl, 3 Cassette, 4 SP-1200, 5 MPC60, 6 S950,
#                                         7 VHS, 8 Boombox, 9 MP3 128k, 10 Phone Speaker, 11 Answering Machine)
def er(era, age=75, grit=100, wobble=100, noise=100, tone=0, width=100, mix=100, out=0):
    return dict(era=era, age=age, grit=grit, wobble=wobble, noise=noise, tone=tone, width=width, mix=mix, out=out)
ERA = [
    ("Vinyl & Shellac", "Dusty Soul Record",   er(2, 85)),
    ("Vinyl & Shellac", "Clean Vinyl Warmth",  er(2, 45, noise=25)),
    ("Vinyl & Shellac", "Shellac 78",          er(0, 100)),
    ("Samplers", "SP-1200 Drums",              er(4, 100)),
    ("Samplers", "SP-1200 Pitched Down",       er(4, 100, grit=135, tone=-0.2)),
    ("Samplers", "MPC60 Warmth",               er(5, 90)),
    ("Samplers", "S950 Filtered",              er(6, 100)),
    ("Samplers", "Parallel SP Grit",           er(4, 100, grit=150, mix=45)),
    ("Tape", "Cassette Demo",                  er(3, 80)),
    ("Tape", "Worn Tape",                      er(3, 100, wobble=160, noise=130)),
    ("Tape", "VHS Memory",                     er(7, 90)),
    ("Tape", "Boombox Bump",                   er(8, 85)),
    ("Devices & Broadcast", "AM Radio Intro",  er(1, 100)),
    ("Devices & Broadcast", "MP3 2003",        er(9, 80)),
    ("Devices & Broadcast", "Phone Speaker",   er(10, 100)),
    ("Devices & Broadcast", "Voicemail",       er(11, 100)),
    ("Mix Bus", "Lo-Fi Bus Glue",              er(2, 35, noise=20, wobble=50)),
]

# ---------------------------------------------------------------- Swing  (grid 0 = 1/8, 1 = 1/16; steps s1..s16 in % of a step, + late / - early)
def sw(swing, grid=1, humanize=0, tail=0, **steps):
    d = dict(grid=grid, swing=swing, humanize=humanize, tail=tail)
    for k, v in steps.items(): d[k] = v
    return d
SWING = [
    ("Classic", "Straight",            sw(50)),
    ("Classic", "MPC 54%",             sw(54)),
    ("Classic", "MPC 58%",             sw(58)),
    ("Classic", "MPC 62%",             sw(62)),
    ("Classic", "Triplet 16ths",       sw(66.7)),
    ("Classic", "1/8 Shuffle",         sw(66.7, grid=0)),
    ("Classic", "Hard Swing 75%",      sw(75)),
    ("Hip-Hop", "Dilla Drunk",         sw(57, humanize=5, s2=4, s3=-4, s5=10, s6=6, s10=2, s11=-4, s13=10, s14=8, s16=-3)),
    ("Hip-Hop", "Lazy Snare",          sw(54, s5=14, s13=14)),
    ("Hip-Hop", "Neo-Soul Pocket",     sw(60, humanize=4, s5=8, s13=8)),
    ("Hip-Hop", "90s Boom Bap",        sw(60, s5=5, s13=5)),
    ("Hip-Hop", "Trap Bounce",         sw(54, s14=-5, s16=-5)),
    ("Hip-Hop", "Rushed Hats",         sw(50, s2=-8, s4=-8, s6=-8, s8=-8, s10=-8, s12=-8, s14=-8, s16=-8)),
    ("Hip-Hop", "Drunk Hats",          sw(55, humanize=12)),
    ("Hip-Hop", "Half-Time Shuffle",   sw(62, grid=0)),
]

# ---------------------------------------------------------------- Mood  (flip: 0 Maj->Min, 1 Maj->Harm Min, 2 Maj->Dorian, 3 Maj 3rd only, 4 Min->Maj, 5 Min->Dorian, 6 Min 3rd only)
def md(flip, mood=100, glide=30, floor=40, mix=100): return dict(flip=flip, mood=mood, glide=glide, floor=floor, mix=mix)
MOOD = [
    ("Major to Minor", "Sad Flip",           md(0)),
    ("Major to Minor", "Dark Harmonic",      md(1)),
    ("Major to Minor", "Dorian Soul",        md(2)),
    ("Major to Minor", "Just the Third",     md(3)),
    ("Major to Minor", "Blue Third",         md(3, mood=50)),
    ("Minor to Major", "Happy Flip",         md(4)),
    ("Minor to Major", "Minor to Dorian",    md(5)),
    ("Minor to Major", "Brighten the Third", md(6)),
    ("Motion", "Slow Morph (automate Mood)", md(0, glide=400)),
    ("Motion", "Bass Safe",                  md(0, floor=150)),
]

# Preset volumes, measured: each preset was rendered playing a strummed progression (or a melody, for the legato
# presets; host_test --demos) and its volume set so every preset has the same average loudness, peaks <= -1 dBFS.
FRET_VOLUME = {'Steel Strummer': 2.0, 'Campfire Dreadnought': 3.0, 'Bright Jumbo': 1.5, 'Parlor Fingerpicking': -2.5, 'Pop Acoustic': 3.0, 'Muted Acoustic Rhythm': 4.0, 'Soft Fingerstyle': -3.5, 'DADGAD Drone': 0.5, 'Open G Slide': 6.5, 'Bedroom Demo': 1.5, 'Classical Nylon': -2.0, 'Bossa Thumb': -4.5, 'Flamenco Bright': -1.0, 'Lo-Fi Nylon Loop': -3.0, 'Spanish Lead': 3.0, 'Nylon Wash': -3.0, 'Glassy Single Coil': -1.5, 'Neo-Soul Chorus': -4.0, 'Funk Scratch': -3.0, 'Clean Twin Reverb': 0.0, 'Bridge Twang': -0.5, 'Jazz Box': -10.0, 'Clean Arpeggio Delay': 0.0, 'Warm Neck Pickup': -5.0, 'Blues Crunch': -2.0, 'Classic Rock Rhythm': -4.5, 'Indie Jangle Crunch': 3.0, 'Palm Mute Chug': -2.0, 'Punk Power': -5.5, 'Edge of Breakup': 1.5, 'Singing Lead': -5.0, 'Shred Lead': -5.5, 'Blues Lead': 0.0, 'Slide Lead': 6.0, 'Fuzz Lead': -1.5, '80s Chorus Lead': 1.0, 'Drop D Metal Rhythm': -4.5, 'Dusty Soul Sample': -3.0, 'Rainy Window Nylon': -2.5, '70s Soul Rhythm': 1.0, 'Vinyl Jazz Chords': -10.0, 'Tape-Warped Acoustic': 1.5, 'Bedroom Lo-Fi Clean': -1.5, 'Boom Bap Loop': -5.5, 'Shimmer Swell': -5.0, 'Endless Pad': -4.0, 'Dreamy Arps': 1.0, 'Post-Rock Wall': -2.5, 'Glass Harmonics': -5.5, 'Night Drive': 0.5, 'Trap Guitar Loop': -1.5, 'Sad Trap Acoustic': -2.0, 'Melodic Drill Guitar': -4.0, 'Rage Fuzz Guitar': -2.5, 'Rage Stab': -2.5, 'Astro Wash': 1.5, 'Pluggnb Clean': -0.5, 'Dark Trap Nylon': -2.0, 'Jangle 12-String': -0.5, 'Electric 12-String': -2.0, 'Doubled Wall Acoustic': 0.0, 'Folk 12-String': 0.5, 'Chorus Doubles Clean': -3.5, 'Real Spanish Lead': 4.0, 'Real Singing Lead': 3.0}
for _c, _n, _v in FRET: _v.setdefault("volume", FRET_VOLUME.get(_n, 0.0))

def sn(att=0, sus=0, speed=15, length=250, focus=20, mix=100, out=0, guard=1, delta=0):
    return dict(attack=att, sustain=sus, speed=speed, length=length, focus=focus, mix=mix, output=out, guard=guard, delta=delta)
SNAP = [
    ("Drums", "Kick Punch",               sn(45, -10, speed=20, focus=20)),
    ("Drums", "Kick Tighten",             sn(20, -45, length=180)),
    ("Drums", "Snare Crack",              sn(55, 0, speed=10, focus=150)),
    ("Drums", "Snare Fatten",             sn(10, 40, length=300, focus=150)),
    ("Drums", "Clap Snap",                sn(60, -20, speed=8, focus=300)),
    ("Drums", "Hats Tick",                sn(40, -30, speed=5, length=120, focus=500)),
    ("Drums", "Hats Soften",              sn(-40, 0, speed=6, focus=500)),
    ("Drums", "Room Kill",                sn(0, -70, length=200, focus=100)),
    ("Drums", "Drum Bus Punch",           sn(30, -10, speed=15, focus=80, mix=70)),
    ("Drums", "Boom Bap Knock",           sn(50, 15, speed=18, length=300, focus=60)),
    ("Bass", "808 Click",                 sn(35, 0, speed=6, focus=120)),
    ("Bass", "808 Shorten",               sn(0, -50, length=400, focus=20)),
    ("Bass", "808 Bloom",                 sn(0, 40, length=600, focus=20)),
    ("Samples", "Loop Punch",             sn(30, -15, focus=80, mix=60)),
    ("Samples", "Dull Transients",        sn(-50, 20, speed=20)),
    ("Samples", "Dry Out Reverb",         sn(10, -60, length=350, focus=150)),
    ("Instruments", "Pluck Definition",   sn(35, -10, speed=8, focus=200)),
    ("Instruments", "Keys Sustain",       sn(-10, 35, length=500)),
    ("Utility", "Listen To Attack",       sn(60, 0, delta=1)),
]

def wd(w=100, mb=0, hz=120, bal=0, gain=0, fl=0, fr=0, swap=0, mode=0):
    return dict(width=w, monobass=mb, monohz=hz, balance=bal, gain=gain, flipl=fl, flipr=fr, swap=swap, mode=mode)
WIDTH = [
    ("Mix", "Bypass Width",               wd()),
    ("Mix", "Mono Bass 120",              wd(mb=1, hz=120)),
    ("Mix", "808 Mono 150",               wd(mb=1, hz=150)),
    ("Mix", "Master Width Safe",          wd(110, 1, 120)),
    ("Wide", "Pad Wide",                  wd(150, 1, 200)),
    ("Wide", "Hats Spread",               wd(140, 1, 300)),
    ("Wide", "Sample Wide",               wd(130, 1, 150)),
    ("Wide", "Extra Wide",                wd(180, 1, 250)),
    ("Narrow", "Narrow 50",               wd(50)),
    ("Narrow", "Mono",                    wd(mode=1)),
    ("Narrow", "Tighten Sample",          wd(75, 1, 150)),
    ("Check", "Mono Check",               wd(mode=1)),
    ("Check", "Side Only",                wd(mode=4)),
    ("Check", "Left Only",                wd(mode=2)),
    ("Check", "Right Only",               wd(mode=3)),
    ("Fix", "Flip Right Phase",           wd(fr=1)),
    ("Fix", "Swap Channels",              wd(swap=1)),
]

def mo(mode, rate=0.6, depth=50, fb=0, spread=90, voices=1, stages=2, delay=12, tone=18000, mix=50, out=0, sync=0, div=2):
    return dict(mode=mode, rate=rate, depth=depth, feedback=fb, spread=spread, voices=voices, stages=stages, delay=delay, tone=tone, mix=mix, output=out, sync=sync, div=div)
MOD = [
    ("Chorus", "Classic Chorus",          mo(0, 0.6, 45, voices=1, mix=45)),
    ("Chorus", "Juno Wide",               mo(0, 0.5, 40, spread=180, voices=1, delay=8, mix=50)),
    ("Chorus", "Lush Keys",               mo(0, 0.35, 60, voices=3, delay=14, tone=9000, mix=45)),
    ("Chorus", "Guitar Shimmer",          mo(0, 0.9, 35, voices=2, delay=10, mix=35)),
    ("Chorus", "Pad Ensemble",            mo(0, 0.25, 70, voices=3, delay=18, tone=8000, mix=55)),
    ("Chorus", "Subtle Width",            mo(0, 0.4, 25, voices=1, delay=7, mix=25)),
    ("Chorus", "Lo-Fi Detune",            mo(0, 1.6, 30, voices=0, delay=6, tone=5000, mix=40)),
    ("Flanger", "Jet Sweep",              mo(1, 0.12, 80, 70, mix=50)),
    ("Flanger", "Hat Flange",             mo(1, 0, 60, 50, sync=1, div=1, mix=40)),
    ("Flanger", "Metal Flange",           mo(1, 0.3, 50, -80, mix=50)),
    ("Flanger", "Slow Through Zero",      mo(1, 0.05, 90, 30, spread=0, mix=50)),
    ("Phaser", "Classic Phase",           mo(2, 0.4, 70, 30, stages=1, mix=50)),
    ("Phaser", "Keys Phase",              mo(2, 0.25, 60, 20, stages=2, tone=12000, mix=50)),
    ("Phaser", "Deep Twelve",             mo(2, 0.15, 85, 60, stages=5, mix=50)),
    ("Phaser", "Synced Phase",            mo(2, 0, 70, 40, stages=2, sync=1, div=2, mix=50)),
    ("Vibrato", "Tape Warble",            mo(3, 0.7, 15, spread=0, tone=9000)),
    ("Vibrato", "Lo-Fi Wobble",           mo(3, 3.5, 12, spread=0, tone=7000)),
    ("Vibrato", "Seasick",                mo(3, 0.3, 60, spread=30)),
    ("Vibrato", "Vibrato",                mo(3, 5.5, 20, spread=0)),
]

METER = [(cat, name, dict(target=i)) for i, (cat, name) in enumerate([
    ("Targets", "Boom Bap"), ("Targets", "Lo-Fi"), ("Targets", "Trap"), ("Targets", "Drill"),
    ("Targets", "Rage"), ("Targets", "Melodic"), ("Targets", "Streaming")])]

def band(th, ra, at, rel, mk=0, solo=0, byp=0): return (th, ra, at, rel, mk, solo, byp)
def mb(lo, hi, bands, inp=0, out=0, mix=100):
    d = dict(lowhz=lo, highhz=hi, input=inp, output=out, mix=mix)
    for b, (th, ra, at, rel, mk, solo, byp) in enumerate(bands):
        d.update({f"thresh{b}": th, f"ratio{b}": ra, f"attack{b}": at, f"release{b}": rel, f"makeup{b}": mk, f"solo{b}": solo, f"bypass{b}": byp})
    return d
MULTIBAND = [
    ("Master", "Gentle Glue",             mb(150, 2500, [band(-20, 2, 30, 200, 1), band(-22, 1.8, 15, 150, 1), band(-24, 1.8, 5, 100, 1)])),
    ("Master", "Hip-Hop Master",          mb(120, 3000, [band(-18, 3, 30, 180, 2), band(-20, 2, 15, 120, 1), band(-22, 2, 5, 80, 1)])),
    ("Master", "Trap Master",             mb(100, 4000, [band(-16, 4, 40, 200, 2), band(-20, 2.5, 12, 100, 1.5), band(-24, 2.5, 3, 60, 1)])),
    ("Master", "Boom Bap Master",         mb(150, 2500, [band(-18, 2.5, 25, 220, 1.5), band(-20, 2, 20, 160, 1), band(-22, 3, 5, 80, 0)])),
    ("Master", "Lo-Fi Master",            mb(180, 2000, [band(-20, 2, 40, 250, 1), band(-22, 2, 25, 200, 1), band(-26, 3, 10, 150, -1)])),
    ("Master", "Low End Control",         mb(120, 2500, [band(-22, 4, 30, 160, 2), band(0, 1, 10, 100), band(0, 1, 5, 80)])),
    ("Master", "Tame Harsh Top",          mb(200, 4500, [band(0, 1, 30, 200), band(0, 1, 10, 100), band(-26, 3, 2, 60)])),
    ("Bus", "808 Bus Control",            mb(90, 1000, [band(-20, 4, 20, 150, 2), band(-22, 2.5, 8, 100, 1), band(0, 1, 5, 80)])),
    ("Bus", "Drum Bus Tight",             mb(120, 4000, [band(-18, 3, 20, 120, 1), band(-22, 3, 10, 80, 1.5), band(-24, 2, 3, 60, 0)])),
    ("Bus", "Sample Smoother",            mb(250, 3500, [band(-24, 2, 30, 200, 1), band(-22, 2.5, 15, 150, 1), band(-26, 3, 5, 80, 0)])),
    ("Bus", "Mud Clamp",                  mb(200, 600, [band(0, 1, 30, 200), band(-26, 4, 10, 100, 0), band(0, 1, 5, 80)])),
    ("Bus", "Beat Bus OTT-ish",           mb(120, 2500, [band(-30, 6, 5, 60, 6), band(-30, 6, 3, 50, 6), band(-30, 6, 1, 40, 6)], mix=40)),
    ("Utility", "Solo Low",               mb(150, 2500, [band(0, 1, 30, 200, solo=1), band(0, 1, 10, 100), band(0, 1, 5, 80)])),
    ("Utility", "Solo Mid",               mb(150, 2500, [band(0, 1, 30, 200), band(0, 1, 10, 100, solo=1), band(0, 1, 5, 80)])),
    ("Utility", "Solo High",              mb(150, 2500, [band(0, 1, 30, 200), band(0, 1, 10, 100), band(0, 1, 5, 80, solo=1)])),
]

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from haze_presets import HAZE
import strike_presets
from strike_presets import STRIKE
from chop_presets import CHOP, KEEP as CHOP_KEEP
from pixel_presets import PIXEL
import sampler_presets as smp_presets
from halo_presets import HALO

# LGN Progression. Moods: 0 Soulful 1 Dark 2 Dreamy 3 Tense 4 Uplifting 5 Jazzy 6 Trap 7 Drill.
# chords is the count minus 2; voicing 0 Close 1 Spread 2 Open 3 Drop 2; rhythm 0 Hold 1 Quarters 2 Eighths 3 Stabs 4 Pushed 5 Arp.
def pg(mood, colour=55, chords=4, length=1, voicing=0, octave=1, rhythm=0, strum=0, human=15, bass=0, sound=0):
    return dict(mood=mood, complexity=colour, chords=chords - 2, length=length, voicing=voicing, octave=octave, rhythm=rhythm, strum=strum, humanize=human, bass=bass, sound=sound)
PROGRESSION = [
    ("Soul", "Soul Sample Keys",        pg(0, 75, voicing=1, strum=18, human=25)),
    ("Soul", "Church Organ Chops",      pg(0, 60, voicing=2, sound=1, length=2)),
    ("Soul", "Neo Soul Ninths",         pg(5, 90, voicing=3, rhythm=4, strum=12, human=30)),
    ("Boom Bap", "Dusty Jazz Loop",     pg(5, 80, voicing=3, rhythm=3, human=25)),
    ("Boom Bap", "Golden Era Minor",    pg(0, 45, voicing=0, rhythm=3)),
    ("Boom Bap", "Lo-Fi Pushed Keys",   pg(2, 75, voicing=1, rhythm=4, strum=20, human=35)),
    ("Trap", "Dark Trap Pad",           pg(6, 25, voicing=1, sound=1, length=2, octave=0)),
    ("Trap", "Trap Bell Stabs",         pg(6, 40, rhythm=3, sound=2, octave=2)),
    ("Trap", "Melodic Trap Arp",        pg(1, 60, rhythm=5, sound=2, octave=2, chords=4)),
    ("Drill", "Drill Minor Stabs",      pg(7, 30, rhythm=3, sound=2, octave=1)),
    ("Drill", "Drill Choir Pad",        pg(7, 55, voicing=1, sound=1, length=2)),
    ("Cinematic", "Tense Strings",      pg(3, 70, voicing=2, sound=1, length=2)),
    ("Cinematic", "Villain Theme",      pg(1, 80, voicing=1, sound=1, octave=0)),
    ("Cinematic", "Dreamy Pad",         pg(2, 85, voicing=2, sound=1, length=2, octave=2)),
    ("R&B", "R&B Pocket",               pg(5, 85, voicing=3, rhythm=4, strum=10, human=25)),
    ("R&B", "Uplifting Gospel",         pg(4, 70, voicing=1, rhythm=1, strum=8)),
    ("Writing", "Simple Triads",        pg(0, 0, voicing=0)),
    ("Writing", "Eight Bar Journey",    pg(0, 60, chords=8, voicing=0)),
    ("Writing", "Two Chord Vamp",       pg(1, 60, chords=2, length=2, voicing=1)),
    ("Writing", "With Bass Notes",      pg(0, 55, voicing=0, bass=1)),
]

# LGN Bassline. Styles: 0 Boom Bap 1 Trap 808 2 Drill 3 Lo-Fi 4 R&B 5 Funk 6 Walking. register 0 Low 1 Mid 2 High.
def bl(style, dens=50, sync=50, glide=35, swing=0, reg=1, decay=1100, drive=30):
    return dict(style=style, density=dens, sync=sync, glide=glide, swing=swing, register=reg, decay=decay, drive=drive)
BASSLINE = [
    ("Boom Bap", "Boom Bap Root Walk",    bl(0, 45, 45, 10, 35, decay=500, drive=15)),
    ("Boom Bap", "Dilla Pocket",          bl(0, 60, 65, 10, 60, decay=450, drive=20)),
    ("Boom Bap", "Sparse Knock",          bl(0, 20, 30, 5, 20, decay=600)),
    ("Trap", "Trap 808 Classic",          bl(1, 45, 50, 35, decay=1600, drive=35)),
    ("Trap", "Trap 808 Bouncy",           bl(1, 75, 70, 50, decay=900, drive=40)),
    ("Trap", "Long 808 Holds",            bl(1, 10, 30, 25, decay=2600, drive=25, reg=0)),
    ("Drill", "UK Drill Slides",          bl(2, 60, 70, 75, decay=1400, drive=40)),
    ("Drill", "NY Drill Bounce",          bl(2, 75, 80, 60, decay=1100, drive=55)),
    ("Lo-Fi", "Lo-Fi Lazy",               bl(3, 40, 35, 10, 45, decay=700, drive=10)),
    ("Lo-Fi", "Lo-Fi Halves",             bl(3, 15, 20, 5, 30, decay=900, drive=5)),
    ("R&B", "R&B Pocket",                 bl(4, 55, 60, 20, 25, decay=650, drive=15)),
    ("R&B", "Slow Jam",                   bl(4, 35, 45, 30, 15, decay=1000, drive=10, reg=0)),
    ("Funk", "Funk Octaves",              bl(5, 65, 65, 10, 15, decay=350, drive=30, reg=2)),
    ("Funk", "Busy Funk",                 bl(5, 90, 75, 15, 20, decay=300, drive=35, reg=2)),
    ("Jazz", "Walking Upright",           bl(6, 30, 20, 5, 40, decay=500, drive=5, reg=2)),
    ("Jazz", "Walking With Pickups",      bl(6, 80, 40, 10, 50, decay=450, drive=5, reg=2)),
    # Mike Dean: long gliding synth-bass holds under the chords, Moog drive, notes that sustain into each other
    ("Mike Dean", "Dean Glide Holds",     bl(1, 25, 40, 85, decay=2800, drive=45, reg=0)),
    ("Mike Dean", "Rodeo Low End",        bl(1, 40, 55, 70, decay=2200, drive=55)),
    ("Mike Dean", "Moog Root Pulse",      bl(4, 55, 45, 60, 10, decay=1400, drive=50)),
    ("Mike Dean", "Astro Slides",         bl(2, 45, 60, 95, decay=2600, drive=40)),
    ("Mike Dean", "Outro Octave Bass",    bl(5, 50, 50, 55, 10, decay=1200, drive=60, reg=2)),
    ("Mike Dean", "Slow Burn Sub",        bl(4, 20, 30, 80, decay=3000, drive=30, reg=0)),
    ("Mike Dean", "Syncopated Moog",      bl(1, 70, 80, 50, 15, decay=900, drive=55)),
    ("Mike Dean", "Weeknd Night Drive",   bl(4, 45, 55, 65, decay=1800, drive=40)),
]

def ml(style, dens=50, rep=65, rng=50, swing=0, reg=1, sound=0, chords=1):
    return dict(style=style, density=dens, repeat=rep, range=rng, swing=swing, register=reg, sound=sound, chords=chords)
# styles: 0 Hook, 1 Melodic Rap, 2 Trap Lead, 3 Boom Bap Keys, 4 R&B, 5 Arp, 6 Counter
# sounds: 0 Bell, 1 Keys, 2 Lead, 3 Pluck, 4 Off
MELODY = [
    ("Hook", "Singalong Hook",           ml(0, 45, 80, 45, sound=2)),
    ("Hook", "Stadium Hook",             ml(0, 60, 75, 70, reg=2, sound=2)),
    ("Hook", "Soul Sample Hook",         ml(0, 40, 70, 40, swing=35, sound=1)),
    ("Melodic Rap", "Toliver Float",     ml(1, 55, 70, 40, sound=2)),
    ("Melodic Rap", "Triplet Runs",      ml(1, 80, 60, 45, sound=2)),
    ("Melodic Rap", "Late Night Flow",   ml(1, 40, 80, 30, swing=15, reg=0, sound=1)),
    ("Trap", "Trap Bell Loop",           ml(2, 60, 85, 40, reg=2, sound=0)),
    ("Trap", "Dark Bell Riff",           ml(2, 45, 80, 30, sound=0)),
    ("Trap", "Busy Pluck Lead",          ml(2, 85, 70, 55, sound=3)),
    ("Boom Bap", "Dusty Keys Answers",   ml(3, 45, 60, 55, swing=45, sound=1)),
    ("Boom Bap", "Jazzy Fills",          ml(3, 70, 45, 70, swing=55, sound=1)),
    ("Boom Bap", "Sparse Piano",         ml(3, 25, 70, 40, swing=30, sound=1)),
    ("R&B", "R&B Runs",                  ml(4, 65, 55, 55, swing=20, sound=1)),
    ("R&B", "Slow Jam Lead",             ml(4, 40, 70, 45, swing=10, sound=2)),
    ("Arp", "Rising Arp",                ml(5, 55, 85, 50, reg=2, sound=3)),
    ("Arp", "Bell Arp",                  ml(5, 40, 90, 40, reg=2, sound=0)),
    ("Arp", "Sixteenth Arp",             ml(5, 95, 85, 60, sound=3)),
    ("Counter", "Guide Tones",           ml(6, 30, 70, 40, reg=0, sound=2)),
    ("Counter", "Moving Counter",        ml(6, 70, 60, 50, sound=1)),
    ("Counter", "High Pad Line",         ml(6, 40, 80, 35, reg=2, sound=2)),
]

def rs(mode, reg=1, octs=1, decay=1500, tone=60, glide=60, width=70, mix=50, inp=0, chord=None):
    d = dict(mode=mode, register=reg, octaves=octs, decay=decay, tone=tone, glide=glide, width=width, mix=mix, input=inp)
    if chord is not None: d["chord"] = chord
    return d
# modes: 0 Strings, 1 Hollow, 2 Glass. octaves index: 0..3 = 1..4 octaves
RESONATOR = [
    ("Strings", "Sympathetic Strings",   rs(0, 1, 1, 1800, 55, 60, 70, 45)),
    ("Strings", "Harp Drums",            rs(0, 1, 2, 900, 70, 40, 85, 55)),
    ("Strings", "Long Drone",            rs(0, 0, 2, 8000, 40, 300, 80, 40)),
    ("Strings", "Tight Pluck",           rs(0, 1, 1, 250, 80, 20, 60, 60)),
    ("Strings", "Dark Wood",             rs(0, 0, 1, 1200, 20, 80, 60, 50)),
    ("Hollow", "Hollow Pipes",           rs(1, 1, 1, 1500, 50, 80, 70, 50)),
    ("Hollow", "Clarinet Hats",          rs(1, 1, 2, 600, 65, 40, 80, 60)),
    ("Hollow", "Tunnel Drone",           rs(1, 0, 2, 6000, 35, 400, 90, 45)),
    ("Glass", "Glass Bells",             rs(2, 2, 1, 2500, 70, 60, 80, 50)),
    ("Glass", "Crystal Rain",            rs(2, 2, 2, 5000, 85, 150, 100, 45)),
    ("Glass", "Kalimba Hits",            rs(2, 1, 1, 700, 55, 20, 60, 60)),
    ("Glass", "Frozen Choir",            rs(2, 1, 3, 9000, 45, 500, 100, 55)),
    ("Sound Design", "Tuned Noise Wash", rs(0, 1, 3, 4000, 60, 250, 100, 100, inp=-6)),
    ("Sound Design", "Pitched Snare",    rs(0, 1, 0, 400, 75, 10, 40, 35)),
    ("Sound Design", "Subtle Glue",      rs(0, 1, 1, 1200, 50, 80, 60, 15)),
    ("Sound Design", "Robot Choir",      rs(1, 1, 3, 3000, 90, 200, 100, 70)),
]

def br(player, art=0, octave=2, attack=0, release=1200, legato=0, glide=90, scoop=0, fall=0, vib=0, hum=35, vel=60, tone=50, width=100, vol=0):
    return dict(volume=vol, player=player, art=art, octave=octave, attack=attack, release=release, legato=legato, glide=glide,
                scoop=scoop, fall=fall, vibrato=vib, humanize=hum, velocity=vel, tone=tone, width=width)
# players: 0 Trumpet, 1 Trombone, 2 French Horn, 3 Tuba, 4 Tenor Sax, 5 Soul Horns, 6 Brass Section, 7 Low Brass
# articulations: 0 Sustain, 1 Vibrato, 2 Staccato, 3 Mute, 4 Harmon, 5 Fall, 6 Growl. octave index 2 = 0
BRASS = [
    ("Soul", "Soul Horn Stabs",          br(5, 2, hum=40, tone=55)),
    ("Soul", "Memphis Section",          br(5, 0, attack=25, release=1400, scoop=15, hum=45)),
    ("Soul", "Hook Horns",               br(5, 0, scoop=40, hum=45, tone=55)),
    ("Soul", "Soul Horns Fall Off",      br(5, 0, fall=60, release=900)),
    ("Soul", "Sample Flip Horns",        br(5, 2, hum=55, tone=35, width=70)),
    ("Boom Bap", "Dusty Trumpet Line",   br(0, 0, legato=1, glide=70, tone=35, release=900, vol=2)),
    ("Boom Bap", "Late Night Harmon",    br(0, 4, legato=1, glide=80, tone=45, release=900, vol=3)),
    ("Boom Bap", "Muted Trumpet Stabs",  br(0, 3, release=300, tone=45)),
    ("Boom Bap", "Trombone Growl Hits",  br(1, 6, release=400)),
    ("Boom Bap", "Tuba Bass",            br(3, 0, attack=4, release=500, hum=10, tone=40, vol=-4)),
    ("Big", "Brass Section Stabs",       br(6, 2, hum=40, tone=60)),
    ("Big", "Big Brass Swell",           br(6, 0, attack=260, release=2200, hum=40)),
    ("Big", "Victory Brass",             br(6, 0, release=1600, tone=65, scoop=10)),
    ("Big", "Horn Choir",                br(2, 0, attack=120, release=2500, tone=45, vol=-3)),
    ("Big", "Low Brass Drone",           br(7, 0, attack=200, release=2400, tone=40)),
    ("Solo", "Trumpet Lead",             br(0, 1, legato=1, glide=60)),
    ("Solo", "Smooth Tenor Sax",         br(4, 0, legato=1, glide=70, tone=45)),
    ("Solo", "Tenor Sax Vibrato",        br(4, 1, legato=1, glide=60)),
    ("Solo", "Trombone Slides",          br(1, 0, legato=1, glide=180)),
    ("Solo", "Trombone Falls",           br(1, 5, vol=-3)),
    ("Solo", "French Horn Stabs",        br(2, 2, tone=55, vol=-5)),
]

# ---------------------------------------------------------------- LGN Filter
# models: 0 LP12 1 LP24 2 Ladder 3 Diode 4 MS-20 5 HP12 6 HP24 7 BP12 8 BP24 9 Notch 10 Peak 11 Comb+ 12 Comb- 13 Vowel 14 Phase
# divisions: 0 4 bars 1 2 bars 2 1 bar 3 1/2 4 1/4 5 1/8 6 1/16 7 1/32 8 1/2T 9 1/4T 10 1/8T 11 1/16T 12 1/2D 13 1/4D 14 1/8D
# routing: 0 single 1 serial 2 parallel 3 stereo 4 mid/side;  LFO shapes: 0 sine 1 tri 2 saw up 3 saw down 4 square 5 S&H 6 smooth
def fl(model=2, cut=1200, res=30, drive=0, **kw):
    d = dict(atype=model, acut=cut, ares=res, adrive=drive); d.update(kw); return d
def steps(vals, **kw):
    d = {f"s{i + 1}": v for i, v in enumerate(vals)}; d.update(kw); return d
def dj(pos, **kw): d = dict(mode=1, dj=pos, ares=25); d.update(kw); return d
FILTER = [
    ("DJ Sweeps", "DJ Open",                     dj(0)),
    ("DJ Sweeps", "DJ Low Cut Build",            dj(45, ares=35)),
    ("DJ Sweeps", "DJ Muffled Breakdown",        dj(-60, ares=20)),
    ("DJ Sweeps", "DJ Club Kill",                dj(-80, ares=45)),
    ("DJ Sweeps", "DJ Thin Out",                 dj(70, ares=40)),
    ("DJ Sweeps", "DJ Resonant Sweep",           dj(-40, ares=70)),
    ("DJ Sweeps", "DJ Slow Wobble",              dj(-35, ares=40, lfodepth=18, lfodiv=1, lfoshape=0)),
    ("DJ Sweeps", "DJ Radio Edge",               dj(55, ares=55, adrive=20)),

    ("Sample Flips", "Bass Out (Flip Prep)",     fl(6, 180, 10)),
    ("Sample Flips", "Hi Cut Warmth",            fl(1, 5200, 10)),
    ("Sample Flips", "Muffled Soul Loop",        fl(2, 900, 25, 10)),
    ("Sample Flips", "Filtered Intro Loop",      fl(2, 600, 35, lfodepth=0)),
    ("Sample Flips", "Mid Only Sample",          fl(1, 3800, 15, routing=1, bon=1, btype=6, bcut=280, bres=10)),
    ("Sample Flips", "Pete Rock Filter",         fl(6, 140, 20, routing=1, bon=1, btype=1, bcut=6500, bres=15)),
    ("Sample Flips", "Dilla Low Pass",           fl(2, 1400, 30, 15)),
    ("Sample Flips", "Bassline From Sample",     fl(1, 220, 20, 10)),

    ("Lo-Fi & Dusty", "Dusty Cassette",          fl(2, 3200, 20, 25, routing=1, bon=1, btype=5, bcut=110)),
    ("Lo-Fi & Dusty", "Old Radio",               fl(8, 1500, 35, 35)),
    ("Lo-Fi & Dusty", "Behind The Wall",         fl(1, 450, 15, 5)),
    ("Lo-Fi & Dusty", "Wobbly Tape Filter",      fl(2, 2600, 20, 20, lfodepth=6, lfosync=0, lforate=0.6, lfoshape=6)),
    ("Lo-Fi & Dusty", "Phone Speaker",           fl(8, 1800, 25, 30, routing=1, bon=1, btype=6, bcut=500)),
    ("Lo-Fi & Dusty", "Late Night Muffle",       fl(2, 700, 20, 10, lfodepth=4, lfosync=0, lforate=0.15, lfoshape=6)),
    ("Lo-Fi & Dusty", "Crackle Room",            fl(4, 2400, 30, 35)),
    ("Lo-Fi & Dusty", "VHS Haze",                fl(2, 1900, 15, 30, lfodepth=8, lfosync=0, lforate=0.35, lfoshape=6, spread=0.3)),

    ("Rhythmic LFO", "Quarter Pump",             fl(2, 600, 35, lfodepth=35, lfodiv=4, lfoshape=3)),
    ("Rhythmic LFO", "Eighth Chop",              fl(1, 500, 25, lfodepth=40, lfodiv=5, lfoshape=4)),
    ("Rhythmic LFO", "Sixteenth Shimmer",        fl(2, 1500, 40, lfodepth=25, lfodiv=6, lfoshape=1)),
    ("Rhythmic LFO", "Triplet Wobble",           fl(2, 400, 55, 20, lfodepth=45, lfodiv=10, lfoshape=0)),
    ("Rhythmic LFO", "Dubstep Wub 1/8T",         fl(4, 300, 60, 35, lfodepth=55, lfodiv=10, lfoshape=0)),
    ("Rhythmic LFO", "Random Steps 1/16",        fl(2, 1200, 45, lfodepth=35, lfodiv=6, lfoshape=5)),
    ("Rhythmic LFO", "Saw Rise Bar",             fl(2, 300, 40, lfodepth=40, lfodiv=2, lfoshape=2)),
    ("Rhythmic LFO", "Stereo Swirl",             fl(1, 1000, 45, lfodepth=30, lfodiv=3, lfoshape=0, lfostereo=90)),

    ("Step Sequences", "Classic 16 Steps",       steps([90, -40, 20, -80, 60, -60, 30, -90, 90, -40, 20, -80, 60, -20, 40, -100], **fl(2, 700, 55), seqdepth=55, seqdiv=6, seqglide=10)),
    ("Step Sequences", "Acid Gate",              steps([100, -100, 60, -100, 100, -100, -100, 80, 100, -100, 60, -100, 40, 70, -100, 100], **fl(3, 500, 70, 30), seqdepth=60, seqdiv=6, seqglide=5)),
    ("Step Sequences", "Rising Stairs",          steps([-100, -75, -50, -25, 0, 25, 50, 75, 100, 75, 50, 25, 0, -25, -50, -75], **fl(2, 900, 45), seqdepth=45, seqdiv=6, seqglide=40)),
    ("Step Sequences", "Bounce Eighths",         steps([80, -60, 80, -60, 40, -80, 80, -60], **fl(1, 800, 40), seqsteps=7, seqdepth=45, seqdiv=5, seqglide=20)),
    ("Step Sequences", "Trap Hat Filter",        steps([100, -50, 30, -50, 100, -50, 70, 20, 100, -50, 30, -50, 100, 60, -20, 80], **fl(6, 2500, 30), seqdepth=40, seqdiv=7, seqglide=5)),
    ("Step Sequences", "Triplet Pattern",        steps([90, -30, -90, 90, -30, -90, 60, 0, -60, 90, -30, -90], **fl(2, 900, 50), seqsteps=11, seqdepth=50, seqdiv=11, seqglide=15)),
    ("Step Sequences", "Slow Bar Steps",         steps([-80, 20, -40, 80], **fl(1, 1000, 35), seqsteps=3, seqdepth=50, seqdiv=4, seqglide=60)),
    ("Step Sequences", "Glitch Steps",           steps([100, -100, -20, 90, -100, 40, -80, 100, -60, 100, -100, 20, 80, -100, 60, -40], **fl(7, 1500, 60, 20), seqdepth=55, seqdiv=7, seqglide=0)),

    ("Envelope & Auto-Wah", "Funk Auto-Wah",     fl(7, 500, 70, envdepth=55, envatk=3, envrel=120, envsens=60)),
    ("Envelope & Auto-Wah", "Bass Quack",        fl(2, 250, 65, 20, envdepth=60, envatk=2, envrel=90, envsens=55)),
    ("Envelope & Auto-Wah", "Clav Wah",          fl(8, 600, 65, envdepth=50, envatk=4, envrel=150, envsens=55)),
    ("Envelope & Auto-Wah", "Guitar Envelope",   fl(1, 400, 55, envdepth=55, envatk=5, envrel=200, envsens=50)),
    ("Envelope & Auto-Wah", "Reverse Wah",       fl(2, 3000, 55, envdepth=-50, envatk=5, envrel=200, envsens=55)),
    ("Envelope & Auto-Wah", "Drum Breath",       fl(1, 900, 30, envdepth=40, envatk=1, envrel=80, envsens=45)),
    ("Envelope & Auto-Wah", "Slow Bloom",        fl(2, 300, 35, envdepth=45, envatk=80, envrel=900, envsens=50)),
    ("Envelope & Auto-Wah", "Vowel Talk",        fl(13, 400, 55, envdepth=45, envatk=10, envrel=160, envsens=55)),

    ("Sidechain Pump", "Kick Duck Filter",       fl(2, 8000, 20, envside=1, envdepth=-55, envatk=1, envrel=180, envsens=60)),
    ("Sidechain Pump", "Pump High-Pass",         fl(6, 40, 20, envside=1, envdepth=60, envatk=1, envrel=200, envsens=60)),
    ("Sidechain Pump", "Loop Breathe",           fl(1, 6000, 25, envside=1, envdepth=-45, envatk=2, envrel=260, envsens=55)),
    ("Sidechain Pump", "Bass Makes Room",        fl(6, 30, 15, envside=1, envdepth=50, envatk=1, envrel=150, envsens=65)),
    ("Sidechain Pump", "Hat Follows Kick",       fl(1, 12000, 20, envside=1, envdepth=-35, envatk=1, envrel=120, envsens=55)),
    ("Sidechain Pump", "Pump Quarter (No SC)",   fl(1, 6000, 25, lfodepth=-40, lfodiv=4, lfoshape=3)),
    ("Sidechain Pump", "Pump Eighth (No SC)",    fl(1, 5000, 25, lfodepth=-35, lfodiv=5, lfoshape=3)),
    ("Sidechain Pump", "Ghost Sidechain Wah",    fl(7, 700, 55, envside=1, envdepth=45, envatk=3, envrel=140, envsens=55)),

    ("Acid & Squelch", "303 Squelch",            fl(3, 350, 80, 35, keytrack=50, adsrdepth=55, adsra=1, adsrd=220, adsrs=0, adsrr=150)),
    ("Acid & Squelch", "Acid Screamer",          fl(3, 500, 90, 60, keytrack=50, adsrdepth=60, adsra=1, adsrd=160, adsrr=100, hq=1)),
    ("Acid & Squelch", "Rubber Bass",            fl(2, 260, 60, 30, keytrack=60, adsrdepth=40, adsrd=300, adsrs=10)),
    ("Acid & Squelch", "MS-20 Growl",            fl(4, 400, 80, 55, keytrack=40, adsrdepth=45, adsrd=250, hq=1)),
    ("Acid & Squelch", "Snappy Pluck Filter",    fl(2, 300, 50, 15, adsrdepth=65, adsra=1, adsrd=150, adsrs=0, adsrr=120)),
    ("Acid & Squelch", "Slow Opening Pad",       fl(1, 300, 30, adsrdepth=55, adsra=900, adsrd=2000, adsrs=60, adsrr=1500)),
    ("Acid & Squelch", "Keytracked Low-Pass",    fl(2, 900, 35, keytrack=100)),
    ("Acid & Squelch", "Acid Steps",             steps([100, 20, -60, 80, -100, 40, 100, -20, 60, -80, 100, 0, -40, 80, -100, 60], **fl(3, 450, 85, 40), seqdepth=50, seqdiv=6, seqglide=25)),

    ("Formant & Vowel", "Vowel Morph",           fl(13, 400, 55, lfodepth=25, lfodiv=2, lfoshape=1)),
    ("Formant & Vowel", "Talk Box Steps",        steps([-60, 20, 80, -20, 40, -80, 60, 0], **fl(13, 500, 60), seqsteps=7, seqdepth=45, seqdiv=5, seqglide=35)),
    ("Formant & Vowel", "Robot Mouth",           fl(13, 600, 70, 30, lfodepth=30, lfodiv=6, lfoshape=5)),
    ("Formant & Vowel", "Ooh Pad",               fl(13, 120, 45)),
    ("Formant & Vowel", "Aah Pad",               fl(13, 60, 45)),
    ("Formant & Vowel", "Yoi Wobble",            fl(13, 300, 60, lfodepth=30, lfodiv=10, lfoshape=0)),
    ("Formant & Vowel", "Formant Wah",           fl(13, 200, 60, envdepth=50, envatk=5, envrel=150, envsens=55)),
    ("Formant & Vowel", "Stereo Choir Vowels",   fl(13, 400, 50, lfodepth=20, lfodiv=1, lfoshape=0, lfostereo=120)),

    ("Comb & Metal", "Metallic Comb",            fl(11, 220, 75)),
    ("Comb & Metal", "Hollow Tube",              fl(12, 180, 70)),
    ("Comb & Metal", "Comb Sweep",               fl(11, 150, 70, lfodepth=30, lfodiv=1, lfoshape=1)),
    ("Comb & Metal", "Tuned Drum Ring",          fl(11, 110, 85, keytrack=100)),
    ("Comb & Metal", "Flanged Hats",             fl(12, 2000, 60, lfodepth=20, lfodiv=2, lfoshape=0)),
    ("Comb & Metal", "Robot Voice Comb",         fl(11, 140, 80, 20, lfodepth=10, lfodiv=6, lfoshape=5)),
    ("Comb & Metal", "Spring Box",               fl(12, 400, 80, 20, envdepth=25, envsens=50)),
    ("Comb & Metal", "Bell Resonator",           fl(11, 330, 92)),

    ("Stereo & Mid/Side", "Wide Side Air",       fl(1, 20000, 10, routing=4, bon=1, btype=6, bcut=600, bres=10)),
    ("Stereo & Mid/Side", "Mono Bass Side Cut",  fl(1, 20000, 10, routing=4, bon=1, btype=6, bcut=180, bres=5)),
    ("Stereo & Mid/Side", "Dark Sides",          fl(1, 20000, 10, routing=4, bon=1, btype=1, bcut=2500, bres=10)),
    ("Stereo & Mid/Side", "Ping-Pong Filters",   fl(2, 600, 50, routing=3, bon=1, btype=2, bcut=600, bres=50, bmod=-100, lfodepth=35, lfodiv=4, lfoshape=0)),
    ("Stereo & Mid/Side", "Stereo Spread Sweep", fl(2, 900, 40, spread=1.2, lfodepth=25, lfodiv=1, lfoshape=0)),
    ("Stereo & Mid/Side", "L/R Split Colours",   fl(1, 1500, 40, routing=3, bon=1, btype=8, bcut=1500, bres=45)),
    ("Stereo & Mid/Side", "Mid Focus",           fl(8, 1500, 20, routing=4, bon=0)),
    ("Stereo & Mid/Side", "Wide Phase Swirl",    fl(14, 800, 50, lfodepth=30, lfodiv=1, lfoshape=0, lfostereo=180)),

    ("Drive & Grit", "Ladder Overdrive",         fl(2, 2500, 35, 55, hq=1)),
    ("Drive & Grit", "Diode Crunch",             fl(3, 1800, 40, 60, hq=1)),
    ("Drive & Grit", "MS-20 Scream",             fl(4, 1500, 85, 70, hq=1)),
    ("Drive & Grit", "Hot Band",                 fl(8, 1200, 40, 70)),
    ("Drive & Grit", "Grit Bass",                fl(2, 500, 40, 65, routing=1, bon=1, btype=5, bcut=40)),
    ("Drive & Grit", "Saturated Peak",           fl(10, 900, 45, 40)),
    ("Drive & Grit", "Fuzz Filter",              fl(4, 3000, 60, 85, hq=1)),
    ("Drive & Grit", "Warm Glue Low-Pass",       fl(2, 12000, 15, 25)),

    ("Build-Ups & Drops", "4-Bar High-Pass Riser", fl(6, 40, 45, lfodepth=55, lfodiv=0, lfoshape=2)),
    ("Build-Ups & Drops", "2-Bar Riser",         fl(6, 60, 50, lfodepth=55, lfodiv=1, lfoshape=2)),
    ("Build-Ups & Drops", "4-Bar Low-Pass Fall",  fl(2, 15000, 40, lfodepth=-55, lfodiv=0, lfoshape=2)),
    ("Build-Ups & Drops", "Resonant Rise",       fl(2, 200, 75, lfodepth=60, lfodiv=0, lfoshape=2)),
    ("Build-Ups & Drops", "Tension Wobble Rise", fl(6, 100, 55, lfodepth=45, lfodiv=1, lfoshape=2, spread=0.5)),
    ("Build-Ups & Drops", "Drop Muffle",         fl(1, 350, 20)),
    ("Build-Ups & Drops", "Breakdown Underwater", fl(2, 280, 45, lfodepth=8, lfodiv=1, lfoshape=0)),
    ("Build-Ups & Drops", "Transition Sweep Down", fl(6, 3000, 50, lfodepth=-50, lfodiv=1, lfoshape=2)),

    ("Phase & Movement", "Classic Phase",        fl(14, 700, 55, lfodepth=30, lfosync=0, lforate=0.4, lfoshape=0)),
    ("Phase & Movement", "Slow Jet",             fl(14, 600, 70, lfodepth=35, lfodiv=0, lfoshape=1)),
    ("Phase & Movement", "Keys Swirl",           fl(14, 900, 45, lfodepth=25, lfosync=0, lforate=0.8, lfoshape=0, lfostereo=90)),
    ("Phase & Movement", "Notch Sweep",          fl(9, 800, 45, lfodepth=35, lfodiv=2, lfoshape=1)),
    ("Phase & Movement", "Breathing Band",       fl(7, 900, 35, lfodepth=25, lfosync=0, lforate=0.25, lfoshape=6)),
    ("Phase & Movement", "Drifting Low-Pass",    fl(2, 1600, 30, lfodepth=15, lfosync=0, lforate=0.1, lfoshape=6)),
    ("Phase & Movement", "Peak Ripple",          fl(10, 1200, 50, lfodepth=25, lfodiv=3, lfoshape=0)),
    ("Phase & Movement", "Wah Pedal Rock",       fl(7, 600, 65, lfodepth=30, lfodiv=4, lfoshape=1)),

    ("Mix Utility", "Clean High-Pass 30",        fl(6, 30, 5, autogain=0)),
    ("Mix Utility", "Clean High-Pass 100",       fl(6, 100, 5, autogain=0)),
    ("Mix Utility", "Clean Low-Pass 12k",        fl(1, 12000, 5, autogain=0)),
    ("Mix Utility", "Band 300-3k",               fl(6, 300, 5, routing=1, bon=1, btype=1, bcut=3000, bres=5, autogain=0)),
    ("Mix Utility", "Notch Out Ring",            fl(9, 1000, 60, autogain=0)),
    ("Mix Utility", "Telephone",                 fl(8, 1400, 30, 20)),
    ("Mix Utility", "Walkie Talkie",             fl(8, 1800, 45, 50)),
    ("Mix Utility", "Sub Only",                  fl(1, 90, 10)),
]

import presets_more, vox_presets, motion_presets
presets_more.extend(globals())
# Brass presets added later are level-matched by tools/sampler_level.py <build> brass (offsets on top of their own volume)
_bv = smp_presets.VOLUME.get('brass', {})
BRASS = [(c, n, dict(d, volume=round(max(-30.0, min(12.0, d['volume'] + _bv.get(f"{c}/{n}", 0.0))), 1))) for c, n, d in BRASS]

PLUGINS = {
    "eq": (EQ, ["spectrum"]),
    "comp": (COMP, []),
    "deess": (DEESS, ["listen"]),
    "saturate": (SAT, []),
    "verb": (VERB, ["freeze"]),
    "delay": (DELAY, []),
    "limit": (LIMIT, []),
    "clip": (CLIP, []),
    "freeze": (FREEZE, []),
    "snap": (SNAP, []),
    "width": (WIDTH, []),
    "mod": (MOD, []),
    "meter": (METER, ["autoreset"]),
    "multiband": (MULTIBAND, ["view"]),
    "gravity": (GRAVITY, ["key", "scale"]),
    "duck": (DUCK, []),
    "fret": (FRET, []),
    "distance": (DISTANCE, []),
    "era": (ERA, []),
    "swing": (SWING, []),
    "mood": (MOOD, ["key"]),
    "haze": (HAZE, []),
    "strike": (STRIKE, []),
    "chop": (CHOP, CHOP_KEEP),
    "progression": (PROGRESSION, ["key", "scale", "follow", "volume", "instrument", "gpattern", "gposition", "gtone"]),
    "bassline": (BASSLINE, ["follow", "volume"]),
    "melody": (MELODY, ["follow", "volume"]),
    "resonator": (RESONATOR, ["source", "key", "chord", "output"]),
    "brass": (BRASS, ["keyswitch", "modwheel"]),
    "pixel": (PIXEL, []),
    "strings": (smp_presets.STRINGS, smp_presets.KEEP),
    "woodwinds": (smp_presets.WOODWINDS, smp_presets.KEEP),
    "mallets": (smp_presets.MALLETS, smp_presets.KEEP),
    "bass": (smp_presets.BASS, smp_presets.KEEP),
    "keys": (smp_presets.KEYS, smp_presets.KEEP),
    "halo": (HALO, []),
    "filter": (FILTER, []),
    "vox": (vox_presets.VOX, []),
    "motion": (motion_presets.MOTION, ["move", "xyon", "x", "y"]),
}

def num(x):
    s = repr(float(x))
    return s + "f"

here = os.path.dirname(os.path.abspath(__file__))
for folder, (presets, keep) in PLUGINS.items():
    # Plain constant tables plus a loop: a single huge nested initializer of
    # strings takes compilers (Apple clang above all) a very long time to optimize.
    lines = ["// Generated by tools/presets.py. Edit the presets there and re-run it.",
             "inline std::vector<lgn::Processor::Preset> factoryPresets() {",
             "    struct V { const char* k; float v; };",
             "    struct P { const char* cat; const char* name; int start, count; };",
             "    static const V vals[] = {"]
    heads, start = [], 0
    for cat, name, vals in presets:
        if vals: lines.append("        " + ", ".join(f'{{"{k}",{num(v)}}}' for k, v in vals.items()) + ",")
        heads.append(f'        {{ "{cat}", "{name}", {start}, {len(vals)} }},')
        start += len(vals)
    if start == 0: lines.append('        { "", 0.0f },')
    lines += ["    };", "    static const P heads[] = {"] + heads + ["    };",
              "    (void) vals;",
              "    std::vector<lgn::Processor::Preset> out;",
              "    out.reserve(sizeof(heads) / sizeof(heads[0]));",
              "    for (const auto& h : heads) {",
              "        lgn::Processor::Preset p { juce::String(h.cat), juce::String(h.name), {} };",
              "        p.values.reserve((size_t) h.count);",
              "        for (int i = 0; i < h.count; ++i) p.values.emplace_back(juce::String(vals[h.start + i].k), vals[h.start + i].v);",
              "        out.push_back(std::move(p));",
              "    }",
              "    return out;",
              "}",
              "inline juce::StringArray presetKeep() { return { " + ", ".join(f'"{k}"' for k in keep) + " }; }", ""]
    with open(os.path.join(here, "..", folder, "Presets.inc"), "w") as f: f.write("\n".join(lines))
    print(f"{folder}: {len(presets)} presets")

# LGN Strike's per-pad sound library
strike_presets.write_sounds(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "strike", "Sounds.inc"))
