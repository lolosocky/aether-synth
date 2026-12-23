"""LGN Pixel factory presets. Values are in parameter units (ms, %, Hz, dB, semitones, cents; choices by index).

Choice indexes:
  awave/bwave 0 Pulse12 1 Pulse25 2 Pulse50 3 Triangle 4 Saw 5 Sine 6 Organ 7 Bell 8 Reed 9 Hollow 10 Growl 11 Noise 12 Metal
  aoct/boct 0=-2 1=-1 2=0 3=+1 4=+2      aduty/bduty 0 off 1 up 2 down 3 ping-pong 4 random
  tick 0 50Hz 1 60Hz 2 120Hz 3 240Hz      chipdir 0 up 1 down 2 ping-pong
  chiparp 0 off 1 octave 2 fifth 3 power 4 major 5 minor 6 maj7 7 min7 8 sus4 9 dim 10 trill 11 2 octaves
  mode 0 poly 1 mono 2 legato
  chord 0 off 1 major 2 minor 3 7th 4 maj7 5 min7 6 sus2 7 sus4 8 power 9 add9 10 min9 11 octaves 12 key triads 13 key 7ths
  key 0=C .. 11=B   scale 0 major 1 minor 2 harmonic minor 3 dorian 4 phrygian 5 pent major 6 pent minor 7 blues
  voicing 0 close 1 open 2 wide        arp 0 off 1 up 2 down 3 up-down 4 random 5 played
  arpdiv/echodiv 0 1/64 1 1/32 2 1/16T 3 1/16 4 1/16D 5 1/8T 6 1/8 7 1/8D 8 1/4T 9 1/4 10 1/4D 11 1/2 12 1bar   arpoct 0..3 = 1..4
  console 0 Clean 1 NES 2 Game Boy 3 C64 4 Arcade      ftype 0 off 1 low 2 band 3 high
"""
try:
    from pixel_volume import PIXEL_VOLUME
except ImportError:
    PIXEL_VOLUME = {}

# shorthands
P12, P25, P50, TRI, SAW, SINE, ORGAN, BELL, REED, HOLLOW, GROWL, NOISE, METAL = range(13)
def B(wave, level, oct=2, semi=0, fine=0): return dict(bwave=wave, blevel=level, boct=oct, bsemi=semi, bfine=fine)
def env(a, d, s, r): return dict(aa=a, ad=d, **{"as": s}, ar=r)
def echo(mix, div=7, fb=35, crush=1, pp=1): return dict(echo=mix, echodiv=div, echofb=fb, echocrush=crush, pingpong=pp)
def vib(depth, rate=5.5, delay=250): return dict(vibdepth=depth, vibrate=rate, vibdelay=delay)
def arp(mode, div=3, gate=60, oct=0, swing=0): return dict(arp=mode, arpdiv=div, arpgate=gate, arpoct=oct, arpswing=swing)
def flt(t, cut, res=15): return dict(ftype=t, cutoff=cut, res=res)
def X(*parts, **kw):
    d = {}
    for p in parts: d.update(p)
    d.update(kw)
    return d

LEAD = [
    ("Hero Square",        X(env(2, 400, 75, 150), vib(25, 5.5, 300), echo(15, 7), awave=P50, mode=2, glide=50)),
    ("Thin Pulse Lead",    X(env(2, 300, 70, 140), B(P25, 40, fine=10), awave=P12, split=40, mode=1, glide=30)),
    ("Quarter Pulse",      X(env(2, 300, 70, 150), vib(20), awave=P25, twin=20, mode=2, glide=40)),
    ("Duty Sweep Lead",    X(env(2, 500, 70, 160), awave=P12, aduty=3, dutyspeed=3, mode=2, glide=40, echo=12)),
    ("Pocket Console Lead", X(env(4, 400, 70, 200), vib(30, 5, 200), echo(20, 7), awave=HOLLOW, console=2, mode=2, glide=60)),
    ("SID Saw Lead",       X(env(3, 600, 65, 200), flt(1, 3500, 45), awave=SAW, console=3, drive=20, mode=2, glide=80)),
    ("Arcade Laser Lead",  X(env(2, 300, 70, 140), awave=P25, console=4, sweep=12, sweeptime=60, mode=1, glide=20)),
    ("Boss Battle",        X(env(2, 300, 80, 120), B(SAW, 60, oct=1), echo(14, 3, 30), awave=P50, drive=25, mode=1, glide=25)),
    ("Final Level",        X(env(3, 500, 70, 220), B(P50, 50, semi=7), awave=P25, twin=30, verb=20, mode=2, glide=50)),
    ("Glide Square",       X(env(2, 400, 80, 150), vib(15, 5, 400), awave=P50, mode=2, glide=180)),
    ("Vibrato Flute",      X(env(30, 500, 80, 300), vib(35, 5, 200), awave=SINE, console=2, mode=2, glide=60, verb=15)),
    ("Bitcrush Lead",      X(env(2, 300, 75, 140), awave=P50, bits=5, rate=12000, mode=1, glide=30)),
    ("Soul Chip Lead",     X(env(4, 700, 70, 260), vib(18, 5, 350), echo(18, 7, 30), awave=ORGAN, mode=2, glide=70, verb=18)),
    ("Reed Hero",          X(env(6, 500, 80, 200), vib(20, 5.5, 300), awave=REED, mode=2, glide=50)),
    ("Growl Lead",         X(env(2, 400, 75, 160), flt(1, 2800, 30), awave=GROWL, drive=40, mode=1, glide=35)),
    ("Hollow Whistle",     X(env(8, 400, 80, 250), vib(30, 6, 250), echo(25, 7, 35), awave=HOLLOW, aoct=3, mode=2, glide=60)),
]
ARP = [
    ("Major Chip Arp",     X(env(2, 400, 70, 150), awave=P50, chiparp=4, chipspeed=1)),
    ("Minor Chip Arp",     X(env(2, 400, 70, 150), awave=P25, chiparp=5, chipspeed=1)),
    ("Maj7 Shimmer",       X(env(2, 600, 60, 300), echo(25, 7), awave=P25, chiparp=6, chipspeed=2, verb=25)),
    ("Min7 Soul Arp",      X(env(3, 700, 60, 300), awave=ORGAN, chiparp=7, chipspeed=2, verb=22, twin=20)),
    ("Octave Bounce",      X(env(2, 300, 70, 150), awave=P50, chiparp=1, chipspeed=2)),
    ("Power Chord Arp",    X(env(2, 300, 80, 150), awave=P25, chiparp=3, chipspeed=1, drive=15)),
    ("Sus Trill",          X(env(2, 400, 70, 200), awave=P50, chiparp=8, chipspeed=2, chipdir=2)),
    ("Fast Trill",         X(env(2, 400, 70, 200), awave=P12, chiparp=10, chipspeed=1, tick=2)),
    ("Cascade Rain",       X(env(2, 500, 40, 500), arp(2, 3, 600), echo(28, 7, 40), awave=P25, chord=5, verb=30)),
    ("Cascade Up",         X(env(2, 400, 50, 400), arp(1, 3, 300), awave=P50, chord=4, voicing=1, verb=20)),
    ("Random Sparkle",     X(env(1, 500, 0, 400), arp(4, 1, 200, 1), awave=BELL, verb=30, echo=15)),
    ("Up-Down Eighths",    X(env(2, 300, 60, 150), arp(3, 6, 60, 1), awave=P25)),
    ("Tracker Sixteenths", X(env(2, 200, 50, 100), arp(1, 3, 50, 1), awave=P50, chord=2)),
    ("Played Order Echo",  X(env(2, 300, 60, 150), arp(5, 6, 80), echo(30, 7, 40), awave=P12)),
]
PLUCK = [
    ("Coin Pluck",         X(env(1, 180, 0, 120), awave=P25, sweep=5, sweeptime=25)),
    ("Square Pluck",       X(env(1, 180, 0, 120), awave=P50)),
    ("Triangle Pluck",     X(env(1, 260, 0, 160), awave=TRI)),
    ("Bell Pluck",         X(env(1, 600, 0, 400), echo(20, 7), awave=BELL, verb=15)),
    ("Game Boy Pluck",     X(env(1, 200, 0, 150), awave=HOLLOW, console=2)),
    ("Thin Pluck Echo",    X(env(1, 150, 0, 120), echo(35, 7, 45), awave=P12)),
    ("Muted Pluck",        X(env(1, 140, 0, 100), flt(1, 1500, 20), awave=P50)),
    ("8-Bit Harp",         X(env(1, 900, 0, 500), B(TRI, 40, oct=3), awave=SINE, verb=25)),
    ("Kalimba Chip",       X(env(1, 400, 0, 300), awave=ORGAN, sweep=2, sweeptime=15, verb=12)),
    ("Duty Pluck",         X(env(1, 220, 0, 150), awave=P12, aduty=1, dutyspeed=1)),
]
CHORDS = [
    ("One Finger Major",   X(env(5, 800, 50, 300), B(P50, 40), awave=P25, chord=1)),
    ("One Finger Minor",   X(env(5, 800, 50, 300), B(P50, 40), awave=P25, chord=2)),
    ("Soul Min7 Keys",     X(env(4, 1200, 40, 400), awave=ORGAN, chord=5, voicing=1, verb=25, twin=25)),
    ("Maj7 Dream",         X(env(10, 1500, 50, 600), B(BELL, 30, oct=3), echo(15, 7), awave=SINE, chord=4, verb=35)),
    ("Min9 Lo-Fi",         X(env(6, 1200, 50, 500), flt(1, 4000, 10), awave=HOLLOW, chord=10, bits=8, rate=22000, verb=20)),
    ("Key Triads C Major", X(env(4, 800, 60, 300), B(P50, 35), awave=P25, chord=12, key=0, scale=0)),
    ("Key 7ths A Minor",   X(env(4, 1000, 55, 400), awave=ORGAN, chord=13, key=9, scale=1, verb=20)),
    ("Dorian 7ths",        X(env(4, 1000, 55, 400), awave=HOLLOW, chord=13, key=2, scale=3, twin=20)),
    ("Power Stabs",        X(env(1, 200, 0, 150), awave=P50, chord=8, drive=30)),
    ("Sus2 Pads",          X(env(120, 800, 80, 800), awave=TRI, chord=6, verb=30)),
    ("Wide Major Stab",    X(env(1, 250, 0, 180), awave=P25, chord=1, voicing=2)),
    ("Add9 Sparkle",       X(env(2, 900, 30, 500), echo(25, 7), awave=BELL, chord=9, verb=20)),
]
BASS = [
    ("Triangle Bass",      X(env(1, 400, 80, 100), awave=TRI, mode=1, glide=0)),
    ("NES Bass Pulse",     X(env(1, 400, 70, 100), B(TRI, 70), awave=P50, mode=1, glide=0)),
    ("Octave Bass Arp",    X(env(1, 400, 80, 100), awave=TRI, chiparp=1, chipspeed=2, mode=1, glide=0)),
    ("Sub Chip",           X(env(1, 600, 85, 120), B(P25, 30), awave=SINE, mode=1, glide=0)),
    ("Growl Bass",         X(env(1, 500, 70, 120), flt(1, 900, 40), awave=GROWL, drive=30, mode=1, glide=40)),
    ("Slide Bass",         X(env(1, 500, 75, 120), flt(1, 1800, 20), awave=SAW, mode=2, glide=120)),
    ("Game Boy Wave Bass", X(env(1, 400, 80, 100), awave=HOLLOW, console=2, mode=1, glide=0)),
    ("Pluck Bass",         X(env(1, 250, 0, 120), awave=P25, mode=1, glide=0)),
    ("SID Bass",           X(env(1, 300, 40, 120), flt(1, 700, 55), awave=SAW, console=3, mode=1, glide=20)),
    ("808 Chip",           X(env(1, 1400, 0, 300), awave=TRI, sweep=12, sweeptime=50, steps=0, mode=1, glide=0)),
]
KEYS = [
    ("Chip Organ",         X(env(3, 400, 85, 150), B(ORGAN, 40, oct=3), awave=ORGAN)),
    ("Music Box",          X(env(1, 900, 0, 600), awave=BELL, aoct=3, verb=25)),
    ("Toy Piano",          X(env(1, 700, 10, 300), B(TRI, 50, oct=3), awave=P25)),
    ("Glass Keys",         X(env(2, 1000, 30, 500), B(BELL, 35, oct=3), awave=SINE, verb=20, twin=20)),
    ("Chip Electric Piano", X(env(2, 1200, 20, 500), B(SINE, 30, oct=3), awave=HOLLOW, twin=25)),
    ("8-Bit Vibraphone",   X(env(1, 1500, 0, 800), vib(15, 6, 0), awave=SINE, verb=25)),
    ("Clavi Chip",         X(env(1, 300, 20, 120), flt(2, 1500, 30), awave=P12)),
    ("Reed Organ",         X(env(8, 400, 90, 200), vib(10, 5.5, 200), awave=REED)),
]
PAD = [
    ("Chip Choir",         X(env(400, 1000, 80, 1200), B(SINE, 40, oct=3), vib(15, 5, 300), awave=HOLLOW, verb=40, twin=40)),
    ("Slow Pulse Pad",     X(env(600, 1000, 80, 1500), awave=P25, aduty=3, dutyspeed=8, verb=35)),
    ("Pixel Strings",      X(env(300, 1000, 85, 1000), B(SAW, 60, fine=14), flt(1, 3000, 10), awave=SAW, twin=50, verb=25)),
    ("Dream Cartridge",    X(env(500, 1500, 80, 1500), echo(20, 7), awave=SINE, chord=4, verb=50)),
    ("Night Level Pad",    X(env(700, 1500, 80, 2000), flt(1, 1800, 15), awave=ORGAN, verb=45)),
    ("Glitch Pad",         X(env(300, 1000, 80, 1200), awave=SAW, bits=6, rate=8000, verb=30)),
    ("Cascade Wash",       X(env(20, 800, 60, 800), arp(1, 3, 800), echo(30, 7, 35), awave=P25, chord=5, voicing=1, verb=40)),
    ("Warm Triangle Pad",  X(env(400, 1000, 85, 1200), B(TRI, 80, fine=12), awave=TRI, verb=30)),
]
FX = [
    ("Coin Pickup",        X(env(1, 500, 0, 200), awave=P50, chiparp=8, chipspeed=4)),
    ("Jump",               X(env(1, 250, 0, 120), awave=P25, sweep=-12, sweeptime=180, framesteps=0)),
    ("Laser",              X(env(1, 220, 0, 120), awave=P12, sweep=36, sweeptime=200, framesteps=0)),
    ("Power Up",           X(env(1, 800, 0, 300), awave=P50, chiparp=4, chipspeed=1, sweep=-24, sweeptime=600)),
    ("Explosion",          X(env(1, 900, 0, 400), awave=NOISE, aoct=0, sweep=24, sweeptime=600)),
    ("Chip Kick",          X(env(1, 250, 0, 80), awave=TRI, sweep=24, sweeptime=60, framesteps=0, steps=0)),
    ("Chip Snare",         X(env(1, 180, 0, 100), B(TRI, 40, oct=2), awave=NOISE, aoct=3, sweep=12, sweeptime=40)),
    ("Chip Hat",           X(env(1, 50, 0, 30), awave=METAL, aoct=4)),
    ("Open Hat",           X(env(1, 260, 0, 150), awave=NOISE, aoct=4)),
    ("Game Over",          X(env(1, 2000, 0, 500), awave=P50, chiparp=9, chipspeed=4, chipdir=1, verb=20)),
    ("Extra Life",         X(env(1, 700, 0, 300), awave=P25, chiparp=11, chipspeed=3)),
    ("Warp Drop",          X(env(1, 900, 0, 400), vib(50, 10, 0), awave=P50, sweep=24, sweeptime=700)),
]

DRUMS = [
    ("NES Kick",           X(env(1, 220, 0, 70), awave=TRI, aoct=1, sweep=24, sweeptime=50)),
    ("Game Boy Kick",      X(env(1, 260, 0, 90), awave=P50, aoct=0, console=2, sweep=24, sweeptime=70)),
    ("Noise Snare",        X(env(1, 160, 0, 90), awave=NOISE, aoct=3)),
    ("Tone Snare",         X(env(1, 200, 0, 100), B(P50, 30, oct=2), awave=NOISE, aoct=3, sweep=8, sweeptime=40)),
    ("Metal Hat",          X(env(1, 40, 0, 25), awave=METAL, aoct=4)),
    ("Noise Clap",         X(env(1, 220, 0, 120), awave=NOISE, aoct=3, verb=15)),
    ("Chip Tom",           X(env(1, 300, 0, 120), awave=TRI, aoct=2, sweep=12, sweeptime=120)),
    ("Crash Noise",        X(env(1, 1200, 0, 600), awave=NOISE, aoct=4, verb=20)),
    ("C64 Kick",           X(env(1, 240, 0, 80), awave=TRI, console=3, aoct=1, sweep=24, sweeptime=60)),
    ("Arcade Rim",         X(env(1, 60, 0, 30), awave=P12, aoct=3, console=4)),
]
SEQ = [
    ("Up Arp 1/16",        X(env(2, 300, 60, 120), arp(1, 3, 60, 1), awave=P50)),
    ("Down Arp 1/16",      X(env(2, 300, 60, 120), arp(2, 3, 60, 1), awave=P25)),
    ("Up-Down 1/8",        X(env(2, 400, 60, 150), arp(3, 6, 70, 1), awave=P50, echo=15)),
    ("Random Arp",         X(env(2, 300, 60, 120), arp(4, 3, 55, 2), awave=P25, echo=18)),
    ("Swing Arp",          X(env(2, 300, 60, 120), arp(1, 3, 60, 1, 30), awave=ORGAN)),
    ("Triplet Arp",        X(env(2, 300, 60, 120), arp(3, 5, 60, 1), awave=P12, echo=15)),
    ("Played Order Arp",   X(env(2, 300, 60, 120), arp(5, 3, 60, 0), awave=P50)),
    ("Fast 1/32 Arp",      X(env(1, 200, 50, 80), arp(1, 1, 50, 2), awave=P25, console=1)),
    ("Bell Arp",           X(env(2, 800, 30, 300), arp(3, 6, 50, 1), awave=BELL, echo=20, verb=20)),
    ("Bass Arp",           X(env(2, 300, 70, 100), arp(1, 6, 70, 0), awave=TRI, aoct=1, mode=0)),
]

PIXEL = []
for cat, lst in (("Lead", LEAD), ("Arp", ARP), ("Pluck", PLUCK), ("Chords", CHORDS), ("Bass", BASS), ("Keys", KEYS), ("Pad", PAD), ("FX", FX), ("Drums", DRUMS), ("Sequences", SEQ)):
    for name, vals in lst:
        v = dict(vals)
        vol = PIXEL_VOLUME.get(f"{cat}/{name}")
        if vol is not None: v["volume"] = vol
        PIXEL.append((cat, name, v))
