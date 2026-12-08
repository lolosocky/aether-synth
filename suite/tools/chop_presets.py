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
