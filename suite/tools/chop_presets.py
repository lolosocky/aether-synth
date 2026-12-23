"""LGN Chop playback templates.

Chop's pads hold your chops, so its presets never touch where a pad starts and ends, its note, or its stem
mix (see CHOP_KEEP). They set how all 64 pads play: one-shot or held, choked, warped to tempo, reversed ...
"""
PADS = 64
KEEP = []
for i in range(1, PADS + 1):
    for k in ("start", "end", "note", "drums", "bass", "other", "vocals"):
        KEEP.append(f"p{i}{k}")
KEEP += ["mpk", "padbank"]   # the MPK mini setup is not part of a sound

# choice indexes: time 0 Repitch 1 Warp 2 Stretch; algo 0 Tonal 1 Beats; mode 0 One Shot 1 Note On 2 Loop;
# mute 0 Off 1..8; poly 0 Poly 1 Mono
def every(**kw):
    out = {}
    for i in range(1, PADS + 1):
        for k, v in kw.items():
            out[f"p{i}{k}"] = v
    return out

def tpl(cat, name, extra=None, **kw):
    d = every(**kw)
    if extra: d.update(extra)
    return (cat, name, d)

CHOP = [
    tpl("Chops", "One Shot Chops"),
    tpl("Chops", "Choked Chops", mute=1),
    tpl("Chops", "Mono Chops", poly=1),
    tpl("Chops", "Hold To Play", mode=1, release=60),
    tpl("Chops", "Hold To Play Soft", mode=1, attack=12, release=180),
    tpl("Chops", "Gated Stabs", mode=1, release=15, decay=180, sustain=0),
    tpl("Loops", "Loop While Held", mode=2, release=30),
    tpl("Loops", "Warp Loops To Tempo", mode=2, time=1, algo=0),
    tpl("Tempo", "Warp To Tempo (Tonal)", time=1, algo=0),
    tpl("Tempo", "Warp To Tempo (Beats)", time=1, algo=1),
    tpl("Tempo", "Warp To Tempo Choked", time=1, algo=1, mute=1),
    tpl("Tempo", "Half Time", time=2, stretch=200, algo=0),
    tpl("Tempo", "Double Time", time=2, stretch=50, algo=1),
    tpl("Flip", "Reverse Chops", reverse=1),
    tpl("Flip", "Reverse Swells", reverse=1, mode=1, attack=60, release=120),
    tpl("Flip", "Pitched Down -5 (SP)", tune=-5, mute=1),
    tpl("Flip", "Pitched Down -12 Slowed", tune=-12),
    tpl("Flip", "Pitched Up +7 Chipmunk", tune=7, mute=1),
    tpl("Flip", "Keep Tempo, Down -3", time=2, stretch=100, tune=-3),
    tpl("Feel", "Soft Velocity", vel=100),
    tpl("Feel", "Flat Velocity", vel=0),
    tpl("Feel", "Short Tails", decay=250, sustain=0, release=20),
    tpl("Keys", "Keys (Melodic)", {"keys": 1}, mode=1, attack=2, release=200),
]

# ---- more templates (every category at least 8)
def per_pad(fn):
    """extra values that change across the pads: fn(pad_index_from_0) -> dict of key: value"""
    out = {}
    for i in range(PADS):
        for k, v in fn(i).items(): out[f"p{i + 1}{k}"] = v
    return out

CHOP += [
    tpl("Chops", "Choked Soft Tails", mute=1, release=120),
    tpl("Chops", "Mono Choke Fast", poly=1, mute=1, release=10),
    tpl("Loops", "Loop Choked", mode=2, mute=1, release=30),
    tpl("Loops", "Loop Beats Warp", mode=2, time=1, algo=1),
    tpl("Loops", "Loop Half Time", mode=2, time=2, stretch=200, algo=0),
    tpl("Loops", "Loop Reverse", mode=2, reverse=1),
    tpl("Loops", "Loop Soft Edges", mode=2, attack=40, release=200),
    tpl("Loops", "Loop Pitched Down", mode=2, tune=-5),
    tpl("Tempo", "Warp Tonal Choked", time=1, algo=0, mute=1),
    tpl("Tempo", "Three Quarter Time", time=2, stretch=133, algo=1),
    tpl("Tempo", "Quarter Speed", time=2, stretch=400, algo=0),
    tpl("Flip", "Pitched Down -2 Warm", tune=-2),
    tpl("Flip", "Octave Up Choked", tune=12, mute=1),
    tpl("Feel", "Hard Hits", vel=40, level=1),
    tpl("Feel", "Very Dynamic", vel=100, level=2),
    tpl("Feel", "Long Tails", release=600),
    tpl("Feel", "Tight Gate", decay=120, sustain=0, release=10),
    tpl("Feel", "Swell In", attack=150, release=200),
    tpl("Keys", "Keys Short", {"keys": 1}, mode=1, attack=1, release=60),
    tpl("Keys", "Keys Long Release", {"keys": 1}, mode=1, attack=5, release=800),
    tpl("Keys", "Keys Pad Swell", {"keys": 1}, mode=1, attack=300, release=1200),
    tpl("Keys", "Keys Mono Lead", {"keys": 1}, mode=1, poly=1, attack=2, release=150),
    tpl("Keys", "Keys Warp Tonal", {"keys": 1}, mode=1, time=1, algo=0, release=200),
    tpl("Keys", "Keys Loop Held", {"keys": 1}, mode=2, release=150),
    tpl("Keys", "Keys One Shot", {"keys": 1}),
    tpl("Pitch", "Chromatic Up (16 Pads)", per_pad(lambda i: {"tune": i % 16})),
    tpl("Pitch", "Chromatic Down (16 Pads)", per_pad(lambda i: {"tune": -(i % 16)})),
    tpl("Pitch", "Minor Scale Pads", per_pad(lambda i: {"tune": [0, 2, 3, 5, 7, 8, 10, 12][i % 8] + 12 * ((i % 16) // 8)})),
    tpl("Pitch", "Major Scale Pads", per_pad(lambda i: {"tune": [0, 2, 4, 5, 7, 9, 11, 12][i % 8] + 12 * ((i % 16) // 8)})),
    tpl("Pitch", "Pentatonic Pads", per_pad(lambda i: {"tune": [0, 3, 5, 7, 10, 12, 15, 17][i % 8]})),
    tpl("Pitch", "Octave Rows", per_pad(lambda i: {"tune": -12 + 12 * ((i % 16) // 4)})),
    tpl("Pitch", "Fifths & Octaves", per_pad(lambda i: {"tune": [0, 7, 12, -5, -12, 5, 19, 24][i % 8]})),
    tpl("Pitch", "Detuned Chorus Pads", per_pad(lambda i: {"fine": [-12, 12, -6, 6][i % 4]})),
    tpl("Levels", "16 Levels Velocity", per_pad(lambda i: {"level": -22.5 + 1.5 * (i % 16), "vel": 0})),
    tpl("Levels", "Soft To Loud Rows", per_pad(lambda i: {"level": -12 + 4 * ((i % 16) // 4)})),
    tpl("Levels", "Ghost Notes Bottom Row", per_pad(lambda i: {"level": -10 if (i % 16) < 4 else 0})),
    tpl("Levels", "Accent Top Row", per_pad(lambda i: {"level": 2 if (i % 16) >= 12 else -2})),
    tpl("Levels", "Quiet All -6", level=-6),
    tpl("Levels", "No Velocity", vel=0),
    tpl("Levels", "Full Velocity", vel=100),
    tpl("Levels", "Boost +3", level=3),
    tpl("Stereo", "Spread Left To Right", per_pad(lambda i: {"pan": -80 + int(160 * (i % 16) / 15)})),
    tpl("Stereo", "Alternate L/R", per_pad(lambda i: {"pan": -50 if i % 2 == 0 else 50})),
    tpl("Stereo", "Rows L C R C", per_pad(lambda i: {"pan": [-60, 0, 60, 0][(i % 16) // 4]})),
    tpl("Stereo", "Hard Alternate", per_pad(lambda i: {"pan": -100 if i % 2 == 0 else 100})),
    tpl("Stereo", "Slight Spread", per_pad(lambda i: {"pan": -25 + int(50 * (i % 16) / 15)})),
    tpl("Stereo", "Left Leaning", pan=-35),
    tpl("Stereo", "Right Leaning", pan=35),
    tpl("Stereo", "Centre Mono", poly=1, pan=0),
    tpl("SP & MPC", "SP-1200 Pitched Chops", tune=-3, mute=1, release=20),
    tpl("SP & MPC", "MPC Choked 16", mute=1, poly=1),
    tpl("SP & MPC", "S950 Long", release=300, tune=-2),
    tpl("SP & MPC", "Dilla Loose Tails", release=250, vel=90),
    tpl("SP & MPC", "Premier Stabs", mode=1, decay=200, sustain=0, release=15, mute=1),
    tpl("SP & MPC", "Madlib Pitched", tune=-7, release=80),
    tpl("SP & MPC", "RZA Slowed", tune=-4, time=0, release=60),
    tpl("SP & MPC", "Alchemist Choke", mute=1, release=40, vel=60),
    tpl("Envelopes", "Plucky", decay=180, sustain=0, release=30),
    tpl("Envelopes", "Pad-Like", mode=1, attack=400, release=900),
    tpl("Envelopes", "Soft Attack", attack=25),
    tpl("Envelopes", "Slow Attack", attack=250, release=150),
    tpl("Envelopes", "Long Decay Short Sustain", decay=1500, sustain=20, release=200),
    tpl("Envelopes", "Gate Hold", mode=1, release=5),
    tpl("Envelopes", "Fade Out Tails", release=1500),
    tpl("Envelopes", "Clicky Short", decay=60, sustain=0, release=5),
]
