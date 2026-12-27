"""LGN Strike: the per-pad sound library and the factory kits.

A sound is a model plus values for the pad controls (tune st, decay ms, pitch st, pdecay ms, tone %, snap %, ndecay ms,
color %, drive %, click %, level dB, pan %, vel %, send %). A kit is eight sounds (pads 1-8) plus the machine settings.
Models: 0 Kick 808, 1 Kick 909, 2 Kick Modern, 3 Kick Acoustic, 4 808 Boom, 5 Snare 808, 6 Snare 909, 7 Snare Modern,
8 Snare Acoustic, 9 Clap, 10 Snap, 11 Rim, 12 Clave, 13 Hat Closed, 14 Hat Open, 15 Cymbal, 16 Cowbell, 17 Tom Analog,
18 Tom Simmons, 19 Conga, 20 Shaker, 21 Tambourine, 22 FM Perc, 23 Zap, 24 Noise FX,
25 Kick Real, 26 Snare Real, 27 Tom Real, 28 Hat Real, 29 Ride Real, 30 Side Stick.
Characters: 0 Clean 1 Analog 2 MPC60 3 SP-1200 4 LinnDrum 5 Cassette 6 Vinyl 7 Modern.
"""
import os

SOUNDS = []   # (category, name, dict)
def S(cat, name, model, **kw):
    d = dict(model=model)
    if model <= 4: d.update(snap=0, ndecay=15)   # kicks: no noise layer unless asked for
    d.update(kw); SOUNDS.append((cat, name, d))

# ---------------------------------------------------------------- kicks
S("Kick", "808 Kick Classic", 0, decay=650, pitch=3, pdecay=20, click=20, color=0, tone=45)
S("Kick", "808 Kick Long", 0, decay=1500, pitch=3, pdecay=22, click=18, tone=40)
S("Kick", "808 Kick Short", 0, decay=260, pitch=4, pdecay=18, click=25, tone=50)
S("Kick", "808 Kick Tight", 0, decay=320, pitch=7, pdecay=14, click=40, tone=55)
S("Kick", "808 Kick Saturated", 0, decay=600, pitch=4, pdecay=20, click=25, color=60, drive=30)
S("Kick", "808 Kick Deep", 0, tune=-3, decay=950, pitch=3, pdecay=24, click=15, tone=35)
S("Kick", "808 Kick High", 0, tune=4, decay=420, pitch=4, pdecay=16, click=30)
S("Kick", "909 Kick Classic", 1, decay=450, pitch=24, pdecay=22, snap=40, ndecay=15, click=50, drive=25, color=30, tone=60)
S("Kick", "909 Kick Hard", 1, decay=430, pitch=26, pdecay=20, snap=45, ndecay=14, click=60, drive=60, color=40, tone=65)
S("Kick", "909 Kick Long", 1, decay=850, pitch=22, pdecay=26, snap=35, ndecay=16, click=45, drive=30, color=30)
S("Kick", "909 Kick Punchy", 1, decay=380, pitch=32, pdecay=14, snap=40, ndecay=12, click=65, drive=35, color=25)
S("Kick", "909 Kick Techno", 1, tune=-2, decay=650, pitch=24, pdecay=24, snap=30, ndecay=14, click=45, drive=50, color=45)
S("Kick", "909 Kick Soft", 1, decay=420, pitch=20, pdecay=24, snap=20, ndecay=12, click=20, drive=10, color=20, tone=45)
S("Kick", "Trap Kick", 2, decay=360, pitch=30, pdecay=30, click=55, color=50, drive=20, snap=10, ndecay=10, tone=65)
S("Kick", "Rage Kick", 2, decay=300, pitch=34, pdecay=26, click=70, color=70, drive=60, snap=15, ndecay=10, tone=75)
S("Kick", "Drill Kick", 2, tune=1, decay=270, pitch=34, pdecay=24, click=45, color=45, drive=25, tone=60)
S("Kick", "Pop Kick", 2, decay=300, pitch=26, pdecay=28, click=40, color=40, drive=15)
S("Kick", "EDM Kick", 2, decay=520, pitch=36, pdecay=40, click=60, color=55, drive=30, tone=70)
S("Kick", "Hardstyle Kick", 2, tune=1, decay=720, pitch=40, pdecay=60, click=60, color=90, drive=90, tone=80)
S("Kick", "Techno Rumble Kick", 1, tune=-3, decay=950, pitch=22, pdecay=30, snap=25, ndecay=14, click=35, drive=55, color=50, send=35)
S("Kick", "Phonk Kick", 2, decay=420, pitch=30, pdecay=32, click=50, color=65, drive=75, tone=55)
S("Kick", "Afro Kick", 2, tune=2, decay=230, pitch=18, pdecay=22, click=30, color=30, drive=10)
S("Kick", "House Kick", 1, decay=400, pitch=26, pdecay=30, snap=25, ndecay=12, click=40, drive=20, color=20, tone=55)
S("Kick", "Deep House Kick", 1, tune=-2, decay=480, pitch=20, pdecay=34, snap=15, ndecay=12, click=25, drive=10, color=10, tone=40)
S("Kick", "Hyperpop Kick", 2, tune=2, decay=220, pitch=38, pdecay=20, click=80, color=80, drive=85, tone=85)
S("Kick", "Jersey Kick", 2, decay=200, pitch=28, pdecay=18, click=55, color=50, drive=30)
S("Kick", "Lo-Fi Kick", 0, decay=300, pitch=6, pdecay=20, click=12, tone=25, drive=15, dust=35)
S("Kick", "Boom Bap Kick", 3, decay=320, pitch=6, pdecay=28, tone=35, snap=35, ndecay=25, color=45, drive=25, click=25, dust=30)
S("Kick", "Dusty Kick", 3, tune=-1, decay=280, pitch=5, pdecay=26, tone=28, snap=25, ndecay=20, color=30, drive=35, click=15, dust=40)
S("Kick", "Acoustic Kick Dry", 3, decay=260, pitch=6, pdecay=30, tone=45, snap=45, ndecay=22, color=40, click=35)
S("Kick", "Acoustic Kick Open", 3, decay=650, pitch=5, pdecay=36, tone=50, snap=40, ndecay=28, color=70, click=30)
S("Kick", "Funk Kick", 3, tune=1, decay=240, pitch=7, pdecay=24, tone=60, snap=55, ndecay=20, color=40, click=40)
S("Kick", "Jazz Kick", 3, tune=5, decay=520, pitch=4, pdecay=30, tone=45, snap=20, ndecay=24, color=75, click=15)
S("Kick", "Rock Kick", 3, decay=350, pitch=8, pdecay=26, tone=60, snap=60, ndecay=18, color=50, drive=30, click=55)
S("Kick", "Electro Kick", 0, tune=2, decay=380, pitch=12, pdecay=18, click=45, color=30, drive=20, tone=60)
S("Kick", "Synthwave Kick", 1, decay=500, pitch=18, pdecay=30, snap=20, ndecay=14, click=30, drive=15, color=10, send=20)
S("Kick", "Minimal Kick", 0, tune=3, decay=200, pitch=8, pdecay=14, click=35, tone=60)
S("Kick", "Reggaeton Kick", 2, decay=330, pitch=24, pdecay=30, click=45, color=40, drive=20)
S("Kick", "Industrial Kick", 1, tune=-1, decay=500, pitch=28, pdecay=22, snap=50, ndecay=20, click=70, drive=95, color=60)
S("808", "808 Boom Long", 4, decay=2400, pitch=7, pdecay=40, color=15, click=15)
S("808", "808 Boom Distorted", 4, decay=2000, pitch=9, pdecay=36, color=65, drive=50, click=20)
S("808", "808 Boom Short", 4, decay=850, pitch=8, pdecay=32, color=20, click=20)
S("808", "Sub Boom", 4, tune=-2, decay=3200, pitch=4, pdecay=40, color=0, click=10)
S("808", "808 Boom Punch", 4, decay=1600, pitch=14, pdecay=26, color=30, click=35, drive=20)
S("808", "Rage 808 Boom", 4, decay=2200, pitch=10, pdecay=30, color=80, drive=70, click=25)
# ---------------------------------------------------------------- snares
S("Snare", "808 Snare Classic", 5, decay=120, pitch=2, pdecay=15, tone=55, snap=55, ndecay=160, color=40, click=20)
S("Snare", "808 Snare Snappy", 5, decay=110, pitch=2, pdecay=15, tone=65, snap=85, ndecay=230, color=40, click=25)
S("Snare", "808 Snare Tight", 5, tune=3, decay=80, pitch=2, pdecay=12, tone=60, snap=60, ndecay=100, color=35, click=30)
S("Snare", "808 Snare Low", 5, tune=-4, decay=160, pitch=3, pdecay=18, tone=50, snap=50, ndecay=180, color=30, click=15)
S("Snare", "909 Snare Classic", 6, decay=140, pitch=5, pdecay=18, tone=70, snap=65, ndecay=210, color=40, click=25)
S("Snare", "909 Snare Bright", 6, tune=2, decay=120, pitch=5, pdecay=16, tone=85, snap=75, ndecay=200, color=45, click=35)
S("Snare", "909 Snare Fat", 6, tune=-2, decay=220, pitch=6, pdecay=22, tone=65, snap=60, ndecay=260, color=35, drive=30, click=25)
S("Snare", "909 Snare Short", 6, tune=1, decay=90, pitch=4, pdecay=14, tone=75, snap=60, ndecay=120, color=40, click=30)
S("Snare", "Trap Snare", 7, tune=2, decay=150, pitch=10, pdecay=12, tone=70, snap=75, ndecay=180, color=0, click=45, drive=20)
S("Snare", "Drill Snare", 7, tune=6, decay=110, pitch=12, pdecay=10, tone=80, snap=80, ndecay=150, color=0, click=60, drive=15)
S("Snare", "Rage Snare", 7, tune=3, decay=140, pitch=12, pdecay=12, tone=80, snap=80, ndecay=170, color=30, click=60, drive=60)
S("Snare", "Pop Snare", 7, decay=170, pitch=8, pdecay=14, tone=65, snap=70, ndecay=220, color=50, click=40, send=30)
S("Snare", "Clap Snare", 7, tune=1, decay=130, pitch=8, pdecay=12, tone=70, snap=80, ndecay=200, color=100, click=35)
S("Snare", "Hyperpop Snare", 7, tune=7, decay=100, pitch=14, pdecay=10, tone=90, snap=85, ndecay=140, color=60, click=70, drive=70)
S("Snare", "Phonk Snare", 7, tune=-1, decay=160, pitch=8, pdecay=14, tone=55, snap=70, ndecay=200, color=40, click=40, drive=55)
S("Snare", "Jersey Snare", 7, tune=4, decay=100, pitch=10, pdecay=10, tone=75, snap=75, ndecay=130, color=70, click=45)
S("Snare", "Boom Bap Snare", 8, decay=180, pitch=3, pdecay=18, tone=45, snap=70, ndecay=230, color=60, drive=25, click=40, dust=40)
S("Snare", "Dusty Snare", 8, tune=-1, decay=170, pitch=3, pdecay=18, tone=35, snap=65, ndecay=210, color=50, drive=35, click=30, dust=55)
S("Snare", "Lo-Fi Snare", 8, tune=1, decay=150, pitch=2, pdecay=16, tone=30, snap=60, ndecay=200, color=55, drive=20, click=20, dust=60)
S("Snare", "Rimshot Snare", 8, tune=2, decay=160, pitch=4, pdecay=14, tone=60, snap=55, ndecay=200, color=40, click=90)
S("Snare", "Acoustic Snare Tight", 8, tune=2, decay=150, pitch=3, pdecay=15, tone=60, snap=65, ndecay=180, color=60, click=45)
S("Snare", "Acoustic Snare Fat", 8, tune=-3, decay=250, pitch=3, pdecay=20, tone=50, snap=70, ndecay=340, color=70, click=35)
S("Snare", "Funk Snare", 8, tune=4, decay=140, pitch=3, pdecay=14, tone=65, snap=65, ndecay=190, color=55, click=50)
S("Snare", "Piccolo Snare", 8, tune=9, decay=100, pitch=3, pdecay=12, tone=70, snap=70, ndecay=150, color=60, click=50)
S("Snare", "Brush Snare", 8, decay=30, pitch=0, pdecay=10, tone=30, snap=100, ndecay=420, color=100, click=0, vel=90)
S("Snare", "Rock Snare", 8, decay=200, pitch=4, pdecay=18, tone=60, snap=75, ndecay=260, color=70, drive=35, click=60, send=25)
S("Snare", "Electro Snare", 5, tune=5, decay=90, pitch=6, pdecay=12, tone=75, snap=70, ndecay=150, color=50, drive=25, click=30)
S("Snare", "Synthwave Snare", 6, tune=-1, decay=180, pitch=6, pdecay=20, tone=65, snap=70, ndecay=300, color=40, send=60)
S("Snare", "Gated Snare", 6, decay=160, pitch=5, pdecay=16, tone=70, snap=85, ndecay=240, color=45, drive=40, send=70)
S("Snare", "Reggaeton Snare", 7, tune=3, decay=120, pitch=10, pdecay=12, tone=70, snap=70, ndecay=150, color=20, click=40)
S("Snare", "Garage Snare", 7, tune=5, decay=110, pitch=8, pdecay=10, tone=75, snap=70, ndecay=140, color=30, click=45)
S("Snare", "Industrial Snare", 6, tune=-2, decay=200, pitch=8, pdecay=16, tone=80, snap=90, ndecay=280, color=60, drive=90, click=60)
# ---------------------------------------------------------------- claps and snaps
S("Clap", "808 Clap", 9, decay=260, tone=45, color=40, click=10)
S("Clap", "909 Clap", 9, decay=320, tone=55, color=25, click=15)
S("Clap", "Trap Clap", 9, decay=230, tone=62, color=30, drive=20, click=20)
S("Clap", "Big Room Clap", 9, decay=520, tone=55, color=35, send=45)
S("Clap", "Tight Clap", 9, decay=120, tone=60, color=15, click=20)
S("Clap", "Lo-Fi Clap", 9, decay=220, tone=30, color=40, drive=20, dust=50)
S("Clap", "Jersey Clap", 9, decay=150, tone=65, color=20, click=30)
S("Clap", "Loose Clap", 9, decay=300, tone=50, color=90)
S("Clap", "Distorted Clap", 9, decay=240, tone=55, color=35, drive=75, click=20)
S("Clap", "Hall Clap", 9, decay=350, tone=50, color=45, send=80)
S("Clap", "Finger Snap", 10, decay=90, tone=55, color=30, click=30)
S("Clap", "Snap Tight", 10, decay=60, tone=65, color=15, click=40)
S("Clap", "Snap Big", 10, decay=140, tone=50, color=50, click=30, send=45)
S("Clap", "Snap Low", 10, tune=-5, decay=110, tone=40, color=60, click=25)
# ---------------------------------------------------------------- hats and cymbals
S("Hat", "808 Hat Closed", 13, decay=45, tone=65, color=0, click=10)
S("Hat", "909 Hat Closed", 13, decay=55, tone=80, color=70, click=15)
S("Hat", "Trap Hat", 13, decay=38, tone=85, color=40, click=20)
S("Hat", "Drill Hat", 13, tune=2, decay=30, tone=90, color=45, click=25)
S("Hat", "Tight Hat", 13, decay=20, tone=80, color=30, click=20)
S("Hat", "Lo-Fi Hat", 13, decay=50, tone=40, color=50, click=10, dust=45)
S("Hat", "Dusty Hat", 13, decay=60, tone=35, color=65, drive=20, dust=45)
S("Hat", "Metallic Hat", 13, tune=3, decay=50, tone=55, color=0, click=15)
S("Hat", "Noise Hat", 13, decay=40, tone=85, color=100, click=10)
S("Hat", "Rage Hat", 13, decay=35, tone=90, color=50, drive=50, click=30)
S("Hat", "House Hat", 13, decay=70, tone=75, color=60, click=10)
S("Hat", "Shuffle Hat", 13, decay=90, tone=70, color=55, click=10)
S("Open Hat", "808 Open Hat", 14, decay=480, tone=65, color=0)
S("Open Hat", "909 Open Hat", 14, decay=420, tone=80, color=70)
S("Open Hat", "Trap Open Hat", 14, decay=320, tone=85, color=40)
S("Open Hat", "Long Open Hat", 14, decay=950, tone=70, color=50)
S("Open Hat", "Pedal Hat", 14, decay=130, tone=55, color=30)
S("Open Hat", "Lo-Fi Open Hat", 14, decay=350, tone=40, color=55, dust=40)
S("Open Hat", "House Open Hat", 14, decay=260, tone=78, color=65)
S("Open Hat", "Sizzle Hat", 14, decay=700, tone=88, color=80)
S("Cymbal", "808 Cymbal", 15, decay=1800, tone=60, color=30, snap=30, ndecay=1200)
S("Cymbal", "Crash", 15, decay=2600, tone=65, color=70, snap=60, ndecay=2000)
S("Cymbal", "Ride", 15, decay=2100, tone=72, color=12, snap=15, ndecay=600, click=55)
S("Cymbal", "Ride Bell", 15, tune=5, decay=1300, tone=60, color=0, click=40)
S("Cymbal", "China", 15, tune=-2, decay=1700, tone=55, color=60, snap=50, ndecay=1200, drive=50)
S("Cymbal", "Splash", 15, tune=3, decay=750, tone=75, color=60, snap=50, ndecay=600)
S("Cymbal", "Trash Crash", 15, decay=1400, tone=70, color=75, snap=70, ndecay=1000, drive=70)
# ---------------------------------------------------------------- percussion
S("Perc", "808 Cowbell", 16, decay=260, tone=40, color=0)
S("Perc", "Phonk Cowbell", 16, decay=480, tone=55, color=10, drive=40)
S("Perc", "Agogo High", 16, tune=7, decay=190, tone=55, color=20)
S("Perc", "Agogo Low", 16, tune=2, decay=220, tone=45, color=20)
S("Perc", "Distorted Cowbell", 16, decay=400, tone=50, color=15, drive=75)
S("Perc", "808 Rim", 11, decay=30, color=40, drive=20, click=30)
S("Perc", "Rim Wood", 11, decay=40, color=80, click=20)
S("Perc", "Rim High", 11, tune=5, decay=25, color=30, click=40)
S("Perc", "808 Clave", 12, decay=60, color=60)
S("Perc", "Woodblock", 12, tune=-5, decay=80, color=40)
S("Perc", "Conga Low", 19, tune=-2, decay=220, pitch=2, pdecay=20, color=30, click=20)
S("Perc", "Conga High", 19, tune=4, decay=180, pitch=2, pdecay=18, color=30, click=20)
S("Perc", "Bongo", 19, tune=12, decay=110, pitch=2, pdecay=12, color=40, click=25)
S("Perc", "Slap Conga", 19, tune=3, decay=140, pitch=3, pdecay=14, color=85, click=30)
S("Perc", "Timbale", 19, tune=9, decay=260, pitch=1, pdecay=10, color=30, drive=20, click=40, send=20)
S("Perc", "Shaker", 20, decay=90, tone=70, color=30)
S("Perc", "Shaker Soft", 20, decay=120, tone=60, color=75)
S("Perc", "Maracas", 20, decay=50, tone=85, color=15)
S("Perc", "Cabasa", 20, decay=70, tone=78, color=45)
S("Perc", "Tambourine", 21, decay=210, tone=60, color=40)
S("Perc", "Tambourine Shake", 21, decay=320, tone=65, color=90)
S("Perc", "FM Woodblock", 22, tune=7, decay=80, pitch=12, pdecay=10, color=15)
S("Perc", "FM Bell", 22, tune=12, decay=900, pitch=18, pdecay=300, color=80, send=30)
S("Perc", "FM Marimba", 22, decay=420, pitch=8, pdecay=50, color=45)
S("Perc", "FM Metal", 22, tune=5, decay=300, pitch=30, pdecay=80, color=95)
S("Perc", "FM Pluck", 22, tune=12, decay=180, pitch=20, pdecay=25, color=30)
S("Perc", "FM Log Drum", 22, tune=-12, decay=350, pitch=10, pdecay=30, color=15, drive=20)
S("Tom", "808 Tom Low", 17, tune=-5, decay=450, pitch=4, pdecay=60, snap=10, color=20)
S("Tom", "808 Tom Mid", 17, tune=0, decay=380, pitch=4, pdecay=55, snap=10, color=20)
S("Tom", "808 Tom High", 17, tune=5, decay=320, pitch=4, pdecay=50, snap=10, color=20)
S("Tom", "909 Tom Low", 17, tune=-4, decay=400, pitch=8, pdecay=40, snap=40, ndecay=60, color=60, click=30)
S("Tom", "909 Tom High", 17, tune=5, decay=300, pitch=8, pdecay=35, snap=40, ndecay=50, color=60, click=30)
S("Tom", "Simmons Tom Low", 18, tune=-4, decay=550, pitch=12, pdecay=200, snap=40, ndecay=100, color=50, send=30)
S("Tom", "Simmons Tom Mid", 18, tune=1, decay=480, pitch=12, pdecay=180, snap=40, ndecay=90, color=50, send=30)
S("Tom", "Simmons Tom High", 18, tune=6, decay=420, pitch=12, pdecay=160, snap=40, ndecay=80, color=50, send=30)
S("Tom", "Acoustic Tom Floor", 17, tune=-7, decay=650, pitch=3, pdecay=60, snap=25, ndecay=70, color=60, click=30, send=20)
S("Tom", "Acoustic Tom Rack", 17, tune=2, decay=480, pitch=3, pdecay=50, snap=25, ndecay=60, color=60, click=30, send=20)
S("Tom", "Electro Tom", 18, tune=0, decay=300, pitch=20, pdecay=80, snap=10, color=20)
# ---------------------------------------------------------------- FX
S("FX", "Laser Zap", 23, tune=12, decay=160, pitch=48, pdecay=40)
S("FX", "Pew", 23, tune=24, decay=90, pitch=36, pdecay=20, color=60)
S("FX", "Electro Zap", 23, tune=6, decay=220, pitch=40, pdecay=30, color=100, drive=40)
S("FX", "Drop Zap", 23, tune=-12, decay=900, pitch=48, pdecay=400)
S("FX", "Noise Sweep", 24, decay=900, pitch=36, pdecay=500, tone=30, color=50, send=40)
S("FX", "Noise Burst", 24, decay=180, pitch=12, pdecay=60, tone=60, color=20)
S("FX", "White Crash", 24, decay=1500, pitch=0, pdecay=100, tone=75, color=0, send=50)
S("FX", "Vinyl Scratch", 24, decay=120, pitch=24, pdecay=40, tone=50, color=90, drive=30)
S("FX", "Reverse Tail", 9, decay=900, tone=40, color=95, send=90)

# ---------------------------------------------------------------- artist-lane sounds (the six style tabs)
# grimy NY: dark knocking kicks, cracking snares with a room, gritty hats
S("Kick", "Grime Kick", 3, tune=-2, decay=300, pitch=7, pdecay=24, tone=32, snap=40, ndecay=22, color=45, drive=55, click=30, dust=45)
S("Kick", "Knock Kick", 3, decay=220, pitch=9, pdecay=20, tone=40, snap=55, ndecay=18, color=35, drive=45, click=45, dust=40)
S("Snare", "Concrete Snare", 8, tune=-2, decay=190, pitch=3, pdecay=16, tone=42, snap=90, ndecay=260, color=65, drive=50, click=30, send=30, dust=80)
S("Snare", "Cold Crack Snare", 8, tune=3, decay=140, pitch=3, pdecay=14, tone=55, snap=85, ndecay=200, color=45, drive=40, click=45, send=25, dust=75)
S("Hat", "Rust Hat", 13, decay=45, tone=30, color=75, drive=35, vel=60, dust=55)
S("Open Hat", "Rust Open Hat", 14, decay=280, tone=32, color=70, drive=30, dust=50)
S("Perc", "Gutter Rim", 11, tune=-3, decay=45, color=85, drive=45, click=25, dust=55)
S("Clap", "Basement Snap", 10, tune=-4, decay=120, tone=38, color=70, drive=30, click=20, send=35, dust=75)
S("Cymbal", "Dark Ride", 15, tune=-3, decay=1800, tone=45, color=25, snap=20, ndecay=500, click=45, dust=35)
S("Snare", "Pyrex Snare", 8, decay=200, pitch=4, pdecay=18, tone=55, snap=80, ndecay=260, color=70, drive=45, click=35, dust=70, send=30)
S("Clap", "Butcher Clap", 9, decay=240, tone=34, color=45, drive=30, dust=75, send=20)
S("Clap", "Mobsta Snap", 10, decay=100, tone=48, color=40, click=15, drive=25, dust=75, send=30)
S("Clap", "Flygod Snap", 10, tune=-5, decay=120, tone=38, color=60, click=15, drive=30, dust=80, send=35)
S("Hat", "Winter Hat", 13, decay=60, tone=32, color=65, drive=25, dust=55)
S("Hat", "Pyrex Hat", 13, decay=50, tone=36, color=50, drive=20, dust=55)
# psychedelic trap: punchy kicks, distorted booms, wet snares and rims
S("Kick", "Astro Kick", 2, tune=-1, decay=340, pitch=30, pdecay=28, click=50, color=55, drive=35, tone=60)
S("808", "Astro 808", 4, decay=2600, pitch=12, pdecay=34, color=70, drive=60, click=25)
S("808", "Haze 808 Sub", 4, tune=-1, decay=3000, pitch=6, pdecay=40, color=35, drive=25, click=15)
S("Snare", "Astro Snare", 7, tune=1, decay=160, pitch=9, pdecay=13, tone=62, snap=78, ndecay=230, color=30, click=40, drive=30, send=45)
S("Clap", "Haze Clap", 9, decay=340, tone=50, color=55, drive=25, send=60)
S("Hat", "Astro Hat", 13, decay=34, tone=78, color=45, click=20, drive=15)
S("Open Hat", "Haze Open Hat", 14, decay=520, tone=70, color=55, send=30)
S("Perc", "Cave Rim", 11, tune=-2, decay=50, color=55, drive=30, click=30, send=70)
S("FX", "Siren Zap", 23, tune=5, decay=600, pitch=24, pdecay=300, color=50, drive=30, send=50)
# soul chops, 808 heartbreak, industrial and stadium
S("Kick", "Soul Chop Kick", 3, tune=1, decay=260, pitch=8, pdecay=22, tone=50, snap=50, ndecay=20, color=40, drive=30, click=40)
S("Snare", "Linn Snare Hard", 8, tune=1, decay=170, pitch=3, pdecay=15, tone=62, snap=80, ndecay=240, color=60, drive=25, click=60, send=30)
S("Kick", "Heartbreak Kick", 0, tune=-2, decay=1400, pitch=4, pdecay=24, click=22, tone=40, color=20)
S("Clap", "Heartbreak Clap", 9, decay=380, tone=48, color=50, send=55)
S("Tom", "Taiko Tom", 17, tune=-9, decay=800, pitch=6, pdecay=70, snap=35, ndecay=90, color=70, click=45, drive=25, send=40)
S("Kick", "Distorted Room Kick", 1, tune=-2, decay=600, pitch=26, pdecay=24, snap=45, ndecay=22, click=60, drive=100, color=70, send=20)
S("Snare", "Scream Snare", 6, tune=-3, decay=220, pitch=7, pdecay=16, tone=85, snap=95, ndecay=300, color=65, drive=100, click=70)
S("Clap", "Gospel Clap", 9, decay=300, tone=55, color=95, send=40)
# melodic, glossy trap: softer kicks, smooth 808s, wet snaps
S("Kick", "Silk Kick", 2, decay=300, pitch=26, pdecay=26, click=35, color=35, drive=10, tone=50)
S("808", "Glide 808", 4, decay=2200, pitch=5, pdecay=30, color=25, drive=15, click=15)
S("Snare", "Velvet Snare", 7, tune=-1, decay=150, pitch=7, pdecay=14, tone=55, snap=65, ndecay=200, color=20, click=25, send=40)
S("Clap", "Wet Snap", 10, tune=1, decay=130, tone=58, color=40, click=30, send=65)
S("Hat", "Silk Hat", 13, decay=40, tone=72, color=35, click=12)
S("Open Hat", "Silk Open Hat", 14, decay=420, tone=70, color=45, send=25)
S("Perc", "Bounce Perc", 22, tune=7, decay=220, pitch=14, pdecay=20, color=30, send=35)
S("Perc", "Glass Rim", 11, tune=4, decay=30, color=25, click=45, send=40)
# loose crate-dug boom bap off library records
S("Kick", "Crate Kick", 3, tune=-1, decay=340, pitch=5, pdecay=30, tone=30, snap=30, ndecay=25, color=55, drive=40, click=20, dust=35)
S("Snare", "Thin Crunch Snare", 8, tune=4, decay=120, pitch=3, pdecay=14, tone=40, snap=75, ndecay=180, color=70, drive=60, click=45, dust=60)
S("Snare", "Library Snare", 8, tune=-1, decay=200, pitch=3, pdecay=18, tone=38, snap=70, ndecay=280, color=75, drive=30, click=35, send=30, dust=60)
S("Hat", "Loose Hat", 13, decay=75, tone=38, color=60, drive=25, vel=85, dust=40)
S("Open Hat", "Library Open Hat", 14, decay=300, tone=38, color=60, drive=20, dust=40)
S("Tom", "Villain Tom", 17, tune=-3, decay=380, pitch=4, pdecay=40, snap=30, ndecay=60, color=65, click=30, drive=30)
S("Perc", "Dusty Bongo", 19, tune=10, decay=120, pitch=2, pdecay=12, color=55, click=20, drive=20, dust=45)
S("Perc", "Tape Rim", 11, decay=40, color=75, click=15, drive=25, dust=45)
# Atlanta trap: hard clean kicks, sliding 808s, crisp snares, fast hats
S("Kick", "ATL Kick", 2, tune=1, decay=280, pitch=32, pdecay=24, click=60, color=55, drive=30, tone=70)
S("808", "ATL 808", 4, decay=2000, pitch=12, pdecay=28, color=50, drive=40, click=30)
S("Snare", "ATL Snare", 7, tune=3, decay=120, pitch=11, pdecay=11, tone=78, snap=80, ndecay=160, color=10, click=55, drive=25)
S("Clap", "ATL Clap", 9, decay=200, tone=66, color=25, drive=25, click=25)
S("Hat", "ATL Hat", 13, tune=1, decay=30, tone=88, color=42, click=25)
S("Open Hat", "ATL Open Hat", 14, decay=280, tone=85, color=45)
S("Perc", "ATL Rim", 11, tune=3, decay=30, color=35, drive=25, click=40)
S("Perc", "Triplet Knock", 22, tune=9, decay=90, pitch=14, pdecay=10, color=15)

# ---------------------------------------------------------------- the Real models: drums that vibrate like drums, then sampled off a record
# Kick Real: decay = the head's ring, pitch / sweep time = how far the head's pitch falls, tone = beater hardness, snap = air from the
# port, colour = resonant head, click = beater slap and shell. Snare Real: snap = wires, snap decay = how long they hang on,
# colour = head ring, click = rim crack. Hat / Ride Real: decay = ring, snap = sizzle, colour = plate weight / bell. Dust = sampled.
KR, SR, TR, HR, RR, SS = 25, 26, 27, 28, 29, 30
S("Kick", "Real Kick Dry", KR, tune=1, decay=380, pitch=3, pdecay=35, tone=40, snap=15, ndecay=60, color=20, click=40, drive=10, dust=20)
S("Kick", "Real Kick Open", KR, decay=700, pitch=3, pdecay=45, tone=35, snap=25, ndecay=90, color=55, click=30, drive=5, dust=20)
S("Snare", "Real Snare Tight", SR, tune=4, decay=200, pitch=1, pdecay=18, tone=60, snap=75, ndecay=160, color=30, click=35, drive=5, dust=20)
S("Snare", "Real Snare Fat", SR, decay=320, pitch=1.5, pdecay=22, tone=45, snap=65, ndecay=240, color=60, click=20, drive=5, dust=20)
S("Snare", "Real Snare Rimshot", SR, tune=3, decay=260, pitch=1, pdecay=18, tone=70, snap=70, ndecay=200, color=50, click=80, drive=10, dust=20)
S("Hat", "Real Hat Closed", HR, decay=90, tone=50, snap=30, ndecay=40, color=35, click=30, drive=0, dust=20)
S("Open Hat", "Real Hat Open", HR, decay=650, tone=50, snap=35, ndecay=200, color=35, click=25, drive=0, dust=20)
S("Open Hat", "Real Hat Pedal", HR, decay=55, tone=35, snap=20, ndecay=30, color=50, click=8, drive=0, vel=40, dust=20)
S("Tom", "Real Tom Floor", TR, tune=-5, decay=900, pitch=2, pdecay=70, tone=45, snap=20, ndecay=40, color=45, click=25, drive=5, dust=20)
S("Tom", "Real Tom Rack", TR, tune=3, decay=600, pitch=2, pdecay=55, tone=50, snap=20, ndecay=40, color=40, click=25, drive=5, dust=20)
S("Tom", "Real Tom High", TR, tune=8, decay=450, pitch=2, pdecay=45, tone=55, snap=20, ndecay=35, color=35, click=25, drive=5, dust=20)
S("Cymbal", "Real Ride", RR, decay=3000, tone=55, snap=25, ndecay=300, color=35, click=40, drive=0, dust=20)
S("Cymbal", "Real Ride Bell", RR, tune=2, decay=2600, tone=60, snap=15, ndecay=300, color=90, click=50, drive=0, dust=20)
S("Cymbal", "Real Crash", RR, tune=-2, decay=3500, tone=65, snap=65, ndecay=600, color=10, click=20, drive=0, dust=20)
S("Perc", "Side Stick", SS, decay=100, tone=50, snap=15, ndecay=20, color=40, click=30, drive=0, dust=20)
S("Perc", "Real Bongo", TR, tune=14, decay=220, pitch=3, pdecay=25, tone=60, snap=10, ndecay=20, color=20, click=30, drive=0, dust=30)
S("Perc", "Real Conga", TR, tune=9, decay=320, pitch=2.5, pdecay=30, tone=55, snap=10, ndecay=20, color=15, click=35, drive=0, dust=30)

# J Dilla: a knocking, slightly muffled kick, a loose cracking snare, soft hats, claps and shakers, everything a little behind the beat
S("Kick", "Dilla Knock Kick", KR, tune=2, decay=420, pitch=4, pdecay=30, tone=55, snap=20, ndecay=50, color=30, click=55, drive=25, dust=45)
S("Snare", "Dilla Loose Snare", SR, tune=3, decay=240, pitch=1, pdecay=16, tone=55, snap=85, ndecay=280, color=40, click=30, drive=20, dust=55)
S("Snare", "Dilla Ghost Snare", SR, tune=3, decay=160, pitch=1, pdecay=16, tone=35, snap=70, ndecay=200, color=35, click=10, drive=10, vel=90, level=-7, dust=55)
S("Hat", "Dilla Hat", HR, decay=70, tone=40, snap=30, ndecay=30, color=45, click=25, drive=10, dust=50)
S("Open Hat", "Dilla Open Hat", HR, decay=420, tone=40, snap=30, ndecay=150, color=45, click=20, drive=10, dust=50)
S("Clap", "Dilla Clap", 9, decay=280, tone=40, color=60, drive=15, click=20, dust=60)
S("Perc", "Dilla Shaker", 20, decay=90, tone=50, color=40, dust=50)
S("Perc", "Dilla Side Stick", SS, tune=-1, decay=90, tone=45, snap=10, ndecay=20, color=50, click=25, dust=50)
# Pete Rock: SP-1200 punch, a hard bright snare, crisp hats and tambourine
S("Kick", "Pete Rock SP Kick", KR, tune=1, decay=360, pitch=5, pdecay=25, tone=60, snap=10, ndecay=40, color=25, click=60, drive=40, dust=35)
S("Snare", "Pete Rock Crack Snare", SR, tune=5, decay=220, pitch=1.5, pdecay=14, tone=70, snap=80, ndecay=220, color=45, click=65, drive=35, dust=40)
S("Hat", "Pete Rock Hat", HR, decay=80, tone=60, snap=40, ndecay=35, color=25, click=35, drive=15, dust=35)
S("Open Hat", "Pete Rock Open Hat", HR, decay=500, tone=60, snap=45, ndecay=180, color=25, click=30, drive=10, dust=35)
S("Perc", "Pete Rock Tambourine", 21, decay=180, tone=60, color=40, dust=35)
S("Perc", "Mecca Rim", SS, tune=2, decay=80, tone=60, snap=15, ndecay=20, color=60, click=45, drive=20, dust=35)
# Alchemist: dark and dusty, a heavy kick, a thick snare that rings, hats pushed way back
S("Kick", "Alc Dust Kick", KR, tune=-1, decay=520, pitch=3, pdecay=40, tone=30, snap=30, ndecay=80, color=45, click=25, drive=20, dust=70)
S("Snare", "Alc Thud Snare", SR, tune=-2, decay=300, pitch=1, pdecay=20, tone=35, snap=55, ndecay=260, color=65, click=15, drive=25, send=15, dust=75)
S("Hat", "Alc Hat", HR, decay=60, tone=30, snap=20, ndecay=30, color=65, click=15, drive=10, dust=65)
S("Open Hat", "Alc Open Hat", HR, decay=380, tone=30, snap=25, ndecay=150, color=65, click=10, drive=10, dust=65)
S("Perc", "Alc Side Stick", SS, tune=-3, decay=120, tone=40, snap=10, ndecay=20, color=35, click=20, dust=70)
S("Cymbal", "Alc Dark Ride", RR, tune=-3, decay=3000, tone=35, snap=20, ndecay=300, color=30, click=30, dust=55)
# Madlib: crunchy, overdriven and loose, the drums sound pulled off a worn record
S("Kick", "Madlib Crunch Kick", KR, decay=340, pitch=4, pdecay=30, tone=45, snap=25, ndecay=50, color=35, click=45, drive=55, dust=85)
S("Snare", "Madlib Crunch Snare", SR, tune=2, decay=210, pitch=1, pdecay=16, tone=50, snap=80, ndecay=200, color=35, click=40, drive=50, dust=90)
S("Hat", "Madlib Hat", HR, decay=75, tone=45, snap=40, ndecay=35, color=40, click=25, drive=30, dust=85)
S("Open Hat", "Madlib Open Hat", HR, decay=450, tone=45, snap=40, ndecay=160, color=40, click=20, drive=25, dust=85)
S("Perc", "Madlib Bongo", TR, tune=14, decay=220, pitch=3, pdecay=25, tone=60, snap=10, ndecay=20, color=20, click=30, drive=20, dust=80)
S("Perc", "Madlib Conga", TR, tune=9, decay=320, pitch=2.5, pdecay=30, tone=55, snap=10, ndecay=20, color=15, click=35, drive=20, dust=80)
# 9th Wonder: clean soul-sample drums, a hard bright snare with a clap layered on top
S("Kick", "9th Soul Kick", KR, tune=2, decay=400, pitch=4, pdecay=30, tone=55, snap=15, ndecay=50, color=30, click=50, drive=15, dust=25)
S("Snare", "9th Hard Snare", SR, tune=4, decay=230, pitch=1, pdecay=16, tone=65, snap=80, ndecay=220, color=40, click=55, drive=20, dust=25)
S("Clap", "9th Clap Layer", 9, decay=220, tone=55, color=45, drive=10, click=25, send=10, dust=25)
S("Hat", "9th Hat", HR, decay=65, tone=60, snap=35, ndecay=30, color=30, click=30, drive=5, dust=20)
S("Open Hat", "9th Open Hat", HR, decay=480, tone=60, snap=35, ndecay=170, color=30, click=25, drive=5, dust=20)
# Apollo Brown: heavy, warm, chunky knock with a fat ringing snare
S("Kick", "Apollo Brick Kick", KR, decay=480, pitch=4, pdecay=35, tone=45, snap=25, ndecay=70, color=40, click=50, drive=45, dust=55)
S("Snare", "Apollo Thick Snare", SR, tune=1, decay=300, pitch=1.5, pdecay=20, tone=50, snap=75, ndecay=300, color=60, click=40, drive=40, send=10, dust=60)
S("Hat", "Apollo Hat", HR, decay=85, tone=45, snap=35, ndecay=35, color=50, click=25, drive=20, dust=55)
S("Open Hat", "Apollo Open Hat", HR, decay=520, tone=45, snap=35, ndecay=180, color=50, click=20, drive=15, dust=55)
# Knxwledge: soft, warm, tape-worn drums that sit under the sample
S("Kick", "Knx Tape Kick", KR, tune=1, decay=380, pitch=3, pdecay=35, tone=30, snap=20, ndecay=50, color=30, click=25, drive=15, dust=60)
S("Snare", "Knx Soft Snare", SR, tune=3, decay=200, pitch=1, pdecay=16, tone=35, snap=70, ndecay=180, color=35, click=15, drive=10, dust=65)
S("Hat", "Knx Hat", HR, decay=55, tone=30, snap=25, ndecay=25, color=50, click=10, drive=5, dust=60)
S("Open Hat", "Knx Open Hat", HR, decay=350, tone=30, snap=25, ndecay=140, color=50, click=10, drive=5, dust=60)
S("Perc", "Knx Rim", SS, tune=1, decay=70, tone=40, snap=10, ndecay=20, color=45, click=15, dust=60)

# ---------------------------------------------------------------- modern artist tabs (Dec 2026): ten more lanes across genres
# Metro Boomin: dark cinematic trap, a hard short kick, a long heavy 808, a dry crack snare, rolling hats, orchestral hits
S("Kick", "Metro Kick", 2, tune=-1, decay=260, pitch=34, pdecay=22, click=65, color=50, drive=30, tone=68)
S("808", "Metro 808", 4, tune=-1, decay=2800, pitch=9, pdecay=32, color=55, drive=45, click=25)
S("Snare", "Metro Snare", 7, tune=2, decay=130, pitch=10, pdecay=11, tone=74, snap=82, ndecay=170, color=15, click=55, drive=20, send=15)
S("Clap", "Metro Clap", 9, decay=230, tone=60, color=35, drive=20, click=20, send=25)
S("Hat", "Metro Hat", 13, decay=28, tone=84, color=40, click=22)
S("Open Hat", "Metro Open Hat", 14, decay=320, tone=80, color=45, send=15)
S("Tom", "Orchestra Hit Tom", 17, tune=-7, decay=900, pitch=5, pdecay=80, snap=55, ndecay=140, color=80, click=50, drive=30, send=60)
S("FX", "Dark Riser", 24, tune=-3, decay=1400, tone=30, color=60, send=55)
# Playboi Carti / Opium rage: blown-out kicks and 808s, clipped snares, harsh hats, lasers
S("Kick", "Vamp Kick", 2, tune=1, decay=240, pitch=36, pdecay=20, click=70, color=75, drive=85, tone=75)
S("808", "Vamp 808", 4, decay=2400, pitch=14, pdecay=28, color=90, drive=95, click=35)
S("Snare", "Vamp Snare", 7, tune=4, decay=150, pitch=12, pdecay=12, tone=85, snap=90, ndecay=200, color=55, click=65, drive=80)
S("Clap", "Vamp Clap", 9, decay=200, tone=70, color=60, drive=75, click=30)
S("Hat", "Vamp Hat", 13, tune=3, decay=26, tone=95, color=60, click=30, drive=40)
S("FX", "Vamp Laser", 23, tune=12, decay=350, pitch=30, pdecay=180, color=60, drive=50, send=30)
# Pop Smoke drill: sliding 808s, sharp tuned-up snares, skippy triplet hats, woody rims
S("Kick", "Woo Kick", 2, tune=1, decay=250, pitch=36, pdecay=22, click=55, color=50, drive=30, tone=65)
S("808", "Woo Slide 808", 4, tune=-1, decay=2600, pitch=14, pdecay=38, color=60, drive=50, click=20)
S("Snare", "Woo Snare", 7, tune=7, decay=105, pitch=13, pdecay=9, tone=84, snap=86, ndecay=140, color=5, click=65, drive=20)
S("Hat", "Woo Hat", 13, tune=3, decay=24, tone=92, color=50, click=28)
S("Perc", "Woo Rim", 11, tune=5, decay=28, color=40, click=50, drive=20)
S("Perc", "Drill Woodblock", 12, tune=2, decay=60, color=40, click=30)
# Drake / OVO (40): muffled, filtered, roomy drums that sit way under the vocal
S("Kick", "OVO Kick", 2, tune=-2, decay=380, pitch=18, pdecay=30, click=12, color=20, drive=5, tone=25)
S("808", "OVO 808", 4, tune=-1, decay=2400, pitch=4, pdecay=30, color=15, drive=10, click=10)
S("Snare", "OVO Rimshot", 8, tune=-1, decay=140, pitch=3, pdecay=14, tone=30, snap=50, ndecay=200, color=50, click=40, drive=10, send=55)
S("Clap", "OVO Snap", 10, tune=-2, decay=140, tone=36, color=35, click=15, send=65)
S("Hat", "OVO Hat", 13, decay=40, tone=45, color=30, click=10)
S("Open Hat", "OVO Open Hat", 14, decay=380, tone=42, color=35, send=30)
S("Perc", "Toronto Rim", 11, tune=-2, decay=40, color=30, click=25, send=60)
# Kendrick Lamar / West Coast (Mustard to GNX): ratchet claps, snappy kicks, a bouncy 808, finger snaps
S("Kick", "West Kick", 0, tune=2, decay=380, pitch=6, pdecay=16, click=45, tone=58, color=20, drive=15)
S("808", "West Bounce 808", 4, tune=1, decay=900, pitch=10, pdecay=22, color=35, drive=25, click=30)
S("Clap", "Ratchet Clap", 9, decay=180, tone=68, color=30, drive=20, click=30)
S("Clap", "Compton Snap", 10, tune=2, decay=110, tone=62, color=30, click=35, send=20)
S("Snare", "GNX Snare", 7, tune=2, decay=140, pitch=9, pdecay=12, tone=70, snap=78, ndecay=180, color=25, click=50, drive=25)
S("Hat", "West Hat", 13, decay=34, tone=78, color=35, click=20)
S("Perc", "Lowrider Cowbell", 16, tune=-2, decay=140, color=40, drive=15)
S("Snare", "TPAB Snare", 26, tune=3, decay=220, pitch=1, pdecay=14, tone=60, snap=80, ndecay=220, color=40, click=40, drive=15, dust=20)
# Tyler, The Creator: live funk drums with crunch, fuzzy kicks, ringing toms, bright ride
S("Kick", "Igor Kick", 25, tune=-1, decay=420, pitch=4, pdecay=30, tone=45, snap=25, ndecay=50, color=40, click=45, drive=70, dust=25)
S("Snare", "Igor Snare", 26, tune=2, decay=230, pitch=1, pdecay=16, tone=60, snap=85, ndecay=240, color=45, click=50, drive=65, dust=25)
S("Snare", "Flower Boy Snare", 26, tune=4, decay=200, pitch=1, pdecay=14, tone=65, snap=75, ndecay=200, color=35, click=40, drive=15, send=25, dust=15)
S("Hat", "Golf Hat", 28, decay=70, tone=60, snap=35, ndecay=30, color=30, click=30, drive=15)
S("Open Hat", "Golf Open Hat", 28, decay=450, tone=60, snap=40, ndecay=170, color=30, click=25, drive=15)
S("Tom", "Chromakopia Tom", 27, tune=-2, decay=600, pitch=3, pdecay=60, tone=50, snap=20, ndecay=60, color=55, click=35, drive=45)
S("Cymbal", "Golf Ride", 29, decay=2600, tone=65, snap=30, ndecay=300, color=45, click=40)
# Kaytranada: bouncy house kicks under R&B, crisp swung hats, short claps, congas
S("Kick", "Kaytra Kick", 1, tune=1, decay=300, pitch=24, pdecay=22, snap=20, ndecay=12, click=45, drive=25, color=25, tone=60)
S("Snare", "Kaytra Snare", 6, tune=2, decay=120, pitch=8, pdecay=12, tone=65, snap=70, ndecay=140, color=30, click=40, drive=20)
S("Clap", "Kaytra Clap", 9, decay=150, tone=62, color=30, drive=15, click=25)
S("Hat", "Kaytra Hat", 13, decay=38, tone=70, color=40, click=18, drive=10)
S("Open Hat", "Kaytra Open Hat", 14, decay=220, tone=68, color=40)
S("Perc", "Kaytra Conga", 19, tune=5, decay=160, pitch=3, pdecay=14, color=60, click=25)
S("Perc", "Bubble Perc", 22, tune=12, decay=120, pitch=18, pdecay=16, color=25, send=25)
# Burna Boy / Afrobeats: soft round kicks, rim-led snares, busy shakers, talking congas, log and bell
S("Kick", "Lagos Kick", 2, tune=2, decay=240, pitch=16, pdecay=24, click=25, color=25, drive=8, tone=45)
S("Snare", "Lagos Rim Snare", 11, tune=1, decay=60, color=55, click=40, drive=10, send=25)
S("Clap", "Lagos Clap", 9, decay=170, tone=58, color=40, click=20, send=20)
S("Perc", "Afro Shaker", 20, decay=70, tone=62, color=45)
S("Perc", "Talking Conga", 19, tune=2, decay=200, pitch=6, pdecay=40, color=70, click=25)
S("Perc", "Afro Bell", 16, tune=4, decay=120, color=25)
S("Perc", "Afro Log", 22, tune=-7, decay=260, pitch=8, pdecay=26, color=20, drive=10)
# Bad Bunny / reggaeton: dembow kick and snare, timbales, tight rims, trap-latino hats
S("Kick", "Dembow Kick", 2, decay=300, pitch=26, pdecay=28, click=50, color=40, drive=20, tone=60)
S("Snare", "Dembow Snare", 7, tune=4, decay=110, pitch=10, pdecay=10, tone=72, snap=75, ndecay=130, color=25, click=50, drive=15)
S("Clap", "Perreo Clap", 9, decay=160, tone=64, color=35, drive=15, click=25)
S("Perc", "Dembow Timbale", 17, tune=9, decay=180, pitch=4, pdecay=20, snap=30, ndecay=40, color=70, click=40)
S("Perc", "Dembow Rim", 11, tune=4, decay=32, color=45, click=45)
S("Hat", "Perreo Hat", 13, decay=32, tone=80, color=40, click=20)
S("Perc", "Guiro", 20, decay=160, tone=55, color=70)
# Tyla / amapiano: a deep soft kick, the log drum bass (plays in key on pad 6), shakers, wide claps
S("Kick", "Piano Kick", 1, tune=-1, decay=340, pitch=18, pdecay=30, snap=10, ndecay=12, click=25, drive=10, color=15, tone=45)
S("Perc", "Amapiano Log Drum", 22, tune=-12, decay=520, pitch=12, pdecay=34, color=20, drive=30)
S("Perc", "Log Drum Short", 22, tune=-12, decay=260, pitch=14, pdecay=24, color=25, drive=35)
S("Clap", "Piano Clap", 9, decay=260, tone=55, color=45, send=45)
S("Perc", "Piano Shaker", 20, decay=110, tone=58, color=40)
S("Hat", "Piano Hat", 13, decay=45, tone=62, color=35, click=12)
S("Open Hat", "Piano Open Hat", 14, decay=300, tone=60, color=40, send=20)
S("Perc", "Piano Woodblock", 12, tune=-1, decay=70, color=35, click=25, send=30)

SOUND_BY_NAME = {n: (c, d) for c, n, d in SOUNDS}

# ---------------------------------------------------------------- kits
# pads: kick, snare, clap, closed hat, open hat, perc/tom, rim/perc, cymbal/fx. Notes C1 D1 D#1 F#1 A#1 A1 C#1 C#2.
# pads 9-16 (added later, so a kit lists eight and the rest are chosen to match it): kick 2, snare 2, pedal hat, low /
# mid / high tom, perc 2, ride or crash. General MIDI notes 35 40 44 41 47 50 54 51. On an MPC the Pad Layout setting
# puts pads 1-16 on bank A pads A01-A16 instead.
NOTES = [36, 38, 39, 42, 46, 45, 37, 49, 35, 40, 44, 41, 47, 50, 54, 51]
STRIKE = []


def _family(name):
    return name.split()[0]


def _pick(cat, avoid, prefer_family=None, prefer_model=None, fallback=None):
    cands = [n for c, n, d in SOUNDS if c == cat and n not in avoid]
    if prefer_family:
        f = [n for n in cands if _family(n) == prefer_family]
        if f:
            return f[0]
    if prefer_model is not None:
        m = [n for n in cands if SOUND_BY_NAME[n][1]['model'] == prefer_model]
        if m:
            return m[0]
    if fallback and fallback not in avoid:
        return fallback
    return cands[0]


def extra_pads(pads, char):
    """Eight more sounds that belong with a kit's first eight: same machine family where the library has one."""
    used = set(pads)
    kick, snare = pads[0], pads[1]
    out = []
    k_cat = SOUND_BY_NAME[kick][0]
    k2 = _pick('Kick', used, _family(kick), SOUND_BY_NAME[kick][1]['model'], '808 Kick Long') if k_cat == 'Kick' else \
        _pick('Kick', used, None, 0, '808 Kick Classic')
    used.add(k2); out.append(k2)
    s_cat = SOUND_BY_NAME[snare][0]
    s2 = _pick('Snare', used, _family(snare), SOUND_BY_NAME[snare][1]['model'] if s_cat == 'Snare' else None, '808 Snare Snappy')
    used.add(s2); out.append(s2)
    ph = 'Pedal Hat' if 'Pedal Hat' not in used else _pick('Open Hat', used, _family(pads[4]))
    used.add(ph); out.append(ph)
    fam = _family(kick)
    vintage = char in (2, 3, 4, 5, 6) or fam in ('Acoustic', 'Funk', 'Jazz', 'Rock', 'Boom', 'Dusty', 'Lo-Fi')
    if fam == '909' or _family(pads[5]) == '909':
        toms = ['909 Tom Low', '909 Tom High', '909 Tom High']
    elif any('Simmons' in p for p in pads) or fam == 'Synthwave':
        toms = ['Simmons Tom Low', 'Simmons Tom Mid', 'Simmons Tom High']
    elif vintage:
        toms = ['Acoustic Tom Floor', 'Acoustic Tom Rack', 'Acoustic Tom Rack']
    else:
        toms = ['808 Tom Low', '808 Tom Mid', '808 Tom High']
    out += toms
    if vintage:
        order = ['Tambourine', 'Shaker Soft', 'Cabasa', 'Bongo', 'Rim Wood']
    elif char == 7 or fam in ('Trap', 'Drill', 'Rage', 'ATL', 'Phonk'):
        order = ['Triplet Knock', 'ATL Rim', 'Bounce Perc', 'Rim High', 'Agogo Low']
    else:
        order = ['808 Clave', 'Woodblock', 'Rim High', 'Shaker', 'Agogo High']
    perc = next((n for n in order if n not in used), _pick('Perc', used))
    used.add(perc); out.append(perc)
    last = SOUND_BY_NAME[pads[7]][0]
    if pads[7] in ('Ride', 'Dark Ride', 'Ride Bell'):
        cym = 'Crash'
    else:
        cym = 'Ride Bell' if vintage and 'Ride Bell' not in used else ('Ride' if 'Ride' not in used else 'Dark Ride')
    if last != 'Cymbal' and cym not in used:
        pass
    out.append(cym if cym not in used else _pick('Cymbal', used))
    return out


# the same tom sound on two pads is tuned apart (low, mid, high)
_TOM_TUNE = {('909 Tom High', 13): -3, ('Acoustic Tom Rack', 14): 4}


def kit(cat, name, pads, char=0, amount=60, glue=20, clip=20, vmix=100, vsize=35, human=15, width=100, vol=0, melodic=0, levels=None, tunes=None, extras=None):
    vals = dict(character=char, amount=amount, glue=glue, clip=clip, vmix=vmix, vsize=vsize, humanize=human, width=width, volume=vol, melodic=melodic)
    assert len(pads) == 8, name
    pads = list(pads) + (list(extras) if extras else extra_pads(pads, char))
    assert len(pads) == 16, name
    for i, sname in enumerate(pads):
        c, d = SOUND_BY_NAME[sname]
        for k, v in d.items(): vals[f"p{i+1}{k}"] = v
        vals[f"p{i+1}note"] = NOTES[i]
        vals[f"p{i+1}choke"] = 1 if i in (3, 4, 10) else 0
        vals[f"p{i+1}sound"] = sname
        if (sname, i + 1) in _TOM_TUNE: vals[f"p{i+1}tune"] = vals.get(f"p{i+1}tune", 0) + _TOM_TUNE[(sname, i + 1)]
        if levels and i < len(levels) and levels[i]: vals[f"p{i+1}level"] = vals.get(f"p{i+1}level", 0) + levels[i]
        if tunes and i < len(tunes) and tunes[i]: vals[f"p{i+1}tune"] = vals.get(f"p{i+1}tune", 0) + tunes[i]
    STRIKE.append((cat, name, vals))

# classic machines
kit("Classic", "808 Classic", ["808 Kick Classic", "808 Snare Classic", "808 Clap", "808 Hat Closed", "808 Open Hat", "808 Cowbell", "808 Rim", "808 Cymbal"], char=1, amount=30)
kit("Classic", "808 Long Boom", ["808 Kick Long", "808 Snare Snappy", "808 Clap", "808 Hat Closed", "808 Open Hat", "808 Tom Low", "808 Clave", "808 Cymbal"], char=1, amount=30)
kit("Classic", "909 Classic", ["909 Kick Classic", "909 Snare Classic", "909 Clap", "909 Hat Closed", "909 Open Hat", "909 Tom Low", "808 Rim", "Crash"], char=1, amount=25)
kit("Classic", "909 Hard", ["909 Kick Hard", "909 Snare Bright", "909 Clap", "909 Hat Closed", "909 Open Hat", "909 Tom High", "Rim High", "Ride"], char=7, amount=40, glue=35)
kit("Classic", "606 Style", ["808 Kick Tight", "808 Snare Tight", "Tight Clap", "Metallic Hat", "Pedal Hat", "808 Tom High", "808 Rim", "808 Cymbal"], char=1, amount=40, levels=[0, 0, -3, 0, 0, 0, 0, -3])
kit("Classic", "707 Style", ["909 Kick Soft", "909 Snare Short", "909 Clap", "Noise Hat", "909 Open Hat", "909 Tom High", "Rim High", "Crash"], char=4, amount=35)
kit("Classic", "LinnDrum Style", ["Acoustic Kick Dry", "Acoustic Snare Tight", "Snap Tight", "House Hat", "Pedal Hat", "Acoustic Tom Rack", "808 Rim", "Tambourine"], char=4, amount=70, vsize=30)
kit("Classic", "CR-78 Style", ["Minimal Kick", "808 Snare Tight", "Snap Tight", "Metallic Hat", "Pedal Hat", "Bongo", "Woodblock", "Maracas"], char=1, amount=50, levels=[0, -2, -4, 0, 0, 0, 0, 0])
kit("Classic", "Simmons 80s", ["Synthwave Kick", "Gated Snare", "Big Room Clap", "House Hat", "House Open Hat", "Simmons Tom Mid", "Electro Tom", "Crash"], char=1, amount=30, vsize=55)
kit("Classic", "Electro 82", ["Electro Kick", "Electro Snare", "808 Clap", "808 Hat Closed", "808 Open Hat", "808 Cowbell", "808 Clave", "Laser Zap"], char=1, amount=40)
# vintage samplers
kit("Vintage", "SP-1200 Boom Bap", ["Boom Bap Kick", "Boom Bap Snare", "Lo-Fi Clap", "Dusty Hat", "Lo-Fi Open Hat", "Conga Low", "Rim Wood", "Tambourine"], char=3, amount=80, glue=35, human=30)
kit("Vintage", "MPC60 Dusty", ["Dusty Kick", "Dusty Snare", "Lo-Fi Clap", "Lo-Fi Hat", "Lo-Fi Open Hat", "Shaker Soft", "Rim Wood", "Ride"], char=2, amount=80, glue=30, human=35)
kit("Vintage", "MPC Soul Kit", ["Funk Kick", "Funk Snare", "Snap Big", "Shuffle Hat", "Pedal Hat", "Conga High", "Rim Wood", "Tambourine"], char=2, amount=70, human=35)
kit("Vintage", "SP Crunch", ["Rock Kick", "Rimshot Snare", "Distorted Clap", "Dusty Hat", "Lo-Fi Open Hat", "Timbale", "808 Rim", "China"], char=3, amount=100, glue=50, clip=40, human=25)
kit("Vintage", "Linn Funk", ["Funk Kick", "Acoustic Snare Tight", "Snap Tight", "House Hat", "Pedal Hat", "Conga High", "Agogo High", "Tambourine Shake"], char=4, amount=80, human=20)
kit("Vintage", "Cassette Beat", ["Lo-Fi Kick", "Lo-Fi Snare", "Lo-Fi Clap", "Lo-Fi Hat", "Lo-Fi Open Hat", "FM Marimba", "Rim Wood", "Shaker Soft"], char=5, amount=80, human=30)
kit("Vintage", "Vinyl Breaks", ["Acoustic Kick Open", "Acoustic Snare Fat", "Snap Big", "Shuffle Hat", "Lo-Fi Open Hat", "Acoustic Tom Floor", "Rimshot Snare", "Ride"], char=6, amount=85, human=35, vsize=40)
kit("Vintage", "Dilla Kit", ["Dusty Kick", "Lo-Fi Snare", "Snap Low", "Lo-Fi Hat", "Pedal Hat", "Shaker Soft", "Rim Wood", "Ride Bell"], char=2, amount=90, human=45, glue=30)
kit("Vintage", "Madlib Crate", ["Boom Bap Kick", "Dusty Snare", "Loose Clap", "Dusty Hat", "Lo-Fi Open Hat", "Bongo", "Woodblock", "Tambourine"], char=6, amount=90, human=40)
kit("Vintage", "Jazz Brushes", ["Jazz Kick", "Brush Snare", "Finger Snap", "Shuffle Hat", "Pedal Hat", "Acoustic Tom Rack", "Rim Wood", "Ride"], char=6, amount=50, human=50, vsize=45)
# hip-hop now
kit("Trap", "Trap Modern", ["Trap Kick", "Trap Snare", "Trap Clap", "Trap Hat", "Trap Open Hat", "808 Boom Long", "Rim High", "Crash"], char=7, amount=40, glue=30)
kit("Trap", "Trap Dark", ["808 Kick Deep", "Clap Snare", "Trap Clap", "Trap Hat", "Trap Open Hat", "808 Boom Long", "Agogo Low", "Noise Sweep"], char=7, amount=35, glue=30)
kit("Trap", "Atlanta Bounce", ["Trap Kick", "808 Snare Snappy", "808 Clap", "Trap Hat", "808 Open Hat", "808 Boom Punch", "808 Rim", "808 Cymbal"], char=1, amount=40)
kit("Trap", "Drill UK", ["Drill Kick", "Drill Snare", "Trap Clap", "Drill Hat", "Trap Open Hat", "808 Boom Long", "Rim High", "Crash"], char=7, amount=35, glue=25)
kit("Trap", "NY Drill", ["Drill Kick", "Drill Snare", "Tight Clap", "Drill Hat", "Pedal Hat", "808 Boom Distorted", "808 Rim", "Laser Zap"], char=7, amount=45, glue=30)
kit("Trap", "Rage Kit", ["Rage Kick", "Rage Snare", "Distorted Clap", "Rage Hat", "Trap Open Hat", "Rage 808 Boom", "Electro Zap", "Trash Crash"], char=7, amount=60, glue=40, clip=45)
kit("Trap", "Phonk Kit", ["Phonk Kick", "Phonk Snare", "Lo-Fi Clap", "Dusty Hat", "Lo-Fi Open Hat", "808 Boom Distorted", "Phonk Cowbell", "Vinyl Scratch"], char=5, amount=55, glue=40, clip=40)
kit("Trap", "Pluggnb Kit", ["808 Kick Short", "Clap Snare", "Trap Clap", "Trap Hat", "Trap Open Hat", "808 Boom Long", "FM Bell", "Ride Bell"], char=1, amount=30, vsize=45)
kit("Trap", "Memphis Kit", ["808 Kick Saturated", "808 Snare Snappy", "Lo-Fi Clap", "808 Hat Closed", "808 Open Hat", "Phonk Cowbell", "808 Rim", "808 Cymbal"], char=5, amount=70, glue=30)
kit("Trap", "Detroit Kit", ["Trap Kick", "Tight Clap", "Jersey Clap", "Tight Hat", "Pedal Hat", "808 Boom Punch", "Rim High", "Laser Zap"], char=7, amount=40, glue=35)
kit("Trap", "Hyperpop Kit", ["Hyperpop Kick", "Hyperpop Snare", "Distorted Clap", "Rage Hat", "Sizzle Hat", "Rage 808 Boom", "Pew", "Trash Crash"], char=7, amount=80, glue=45, clip=60)
kit("Hip-Hop", "Boom Bap Classic", ["Boom Bap Kick", "Boom Bap Snare", "Snap Big", "Dusty Hat", "Lo-Fi Open Hat", "Conga Low", "Rim Wood", "Ride"], char=3, amount=60, human=30)
kit("Hip-Hop", "West Coast", ["808 Kick Classic", "Clap Snare", "808 Clap", "808 Hat Closed", "808 Open Hat", "Tambourine", "808 Rim", "Laser Zap"], char=1, amount=40, human=20)
kit("Hip-Hop", "Jersey Club", ["Jersey Kick", "Jersey Snare", "Jersey Clap", "Tight Hat", "Pedal Hat", "808 Boom Short", "Rim High", "Noise Burst"], char=7, amount=35)
kit("Hip-Hop", "Lo-Fi Hip-Hop", ["Lo-Fi Kick", "Lo-Fi Snare", "Snap Low", "Lo-Fi Hat", "Lo-Fi Open Hat", "Shaker Soft", "Rim Wood", "Ride Bell"], char=5, amount=90, human=40)
kit("Hip-Hop", "Southern Soul", ["Acoustic Kick Dry", "Funk Snare", "Snap Big", "Shuffle Hat", "Pedal Hat", "Tambourine", "Rim Wood", "Ride"], char=6, amount=60, human=35)
kit("Hip-Hop", "Golden Era Knock", ["Knock Kick", "Boom Bap Snare", "Snap Big", "Dusty Hat", "Lo-Fi Open Hat", "Tambourine", "Rim Wood", "Ride"], char=3, amount=70, glue=35, human=30)
kit("Hip-Hop", "G-Funk Bounce", ["808 Kick Long", "Clap Snare", "808 Clap", "808 Hat Closed", "808 Open Hat", "Shaker", "808 Rim", "808 Cymbal"], char=1, amount=35, human=15)
kit("Hip-Hop", "Jazz Rap", ["Jazz Kick", "Brush Snare", "Finger Snap", "Shuffle Hat", "Pedal Hat", "Bongo", "Side Stick", "Ride"], char=6, amount=65, human=40, vsize=45)
# electronic
kit("House", "House Classic", ["House Kick", "909 Snare Short", "909 Clap", "House Hat", "House Open Hat", "Shaker", "Rim High", "Ride"], char=1, amount=30)
kit("House", "Deep House", ["Deep House Kick", "808 Snare Tight", "808 Clap", "House Hat", "House Open Hat", "Conga High", "Rim Wood", "Ride"], char=1, amount=30, vsize=45)
kit("House", "Garage 2-Step", ["House Kick", "Garage Snare", "Tight Clap", "Shuffle Hat", "House Open Hat", "808 Boom Short", "Rim High", "Shaker"], char=7, amount=25, human=25)
kit("House", "Disco", ["Acoustic Kick Dry", "Funk Snare", "Big Room Clap", "House Hat", "Sizzle Hat", "Conga High", "Tambourine", "Crash"], char=6, amount=40, human=30)
kit("House", "Afro House", ["Afro Kick", "808 Snare Tight", "Tight Clap", "Shaker", "House Open Hat", "Conga Low", "Agogo High", "Bongo"], char=1, amount=30, human=30)
kit("House", "Chicago Jack", ["909 Kick Classic", "909 Snare Classic", "909 Clap", "909 Hat Closed", "909 Open Hat", "808 Cowbell", "Rim High", "Ride"], char=4, amount=50, human=10)
kit("House", "Tech House", ["House Kick", "808 Snare Tight", "Tight Clap", "Tight Hat", "House Open Hat", "Shaker", "Rim Wood", "Noise Burst"], char=1, amount=25, glue=30)
kit("House", "Soulful House", ["Deep House Kick", "Funk Snare", "Gospel Clap", "House Hat", "House Open Hat", "Tambourine", "Conga High", "Ride"], char=6, amount=40, human=20, vsize=45)
kit("Techno", "Techno Warehouse", ["909 Kick Techno", "909 Snare Fat", "909 Clap", "909 Hat Closed", "909 Open Hat", "Techno Rumble Kick", "Rim High", "Ride"], char=7, amount=40, glue=35, vsize=55)
kit("Techno", "Berlin Minimal", ["Minimal Kick", "808 Snare Tight", "Tight Clap", "Metallic Hat", "Pedal Hat", "FM Woodblock", "808 Clave", "FM Metal"], char=1, amount=30)
kit("Techno", "Industrial", ["Industrial Kick", "Industrial Snare", "Distorted Clap", "Rage Hat", "Sizzle Hat", "Distorted Cowbell", "FM Metal", "Trash Crash"], char=7, amount=70, glue=50, clip=55, vsize=60)
kit("Techno", "Acid Techno", ["909 Kick Punchy", "909 Snare Bright", "909 Clap", "909 Hat Closed", "909 Open Hat", "909 Tom High", "Rim High", "Electro Zap"], char=7, amount=40, glue=35)
kit("Techno", "Detroit Techno", ["909 Kick Classic", "909 Snare Classic", "909 Clap", "909 Hat Closed", "909 Open Hat", "808 Clave", "Rim High", "Ride"], char=4, amount=50)
kit("Techno", "Hard Techno", ["909 Kick Hard", "Industrial Snare", "Distorted Clap", "Metallic Hat", "Sizzle Hat", "Techno Rumble Kick", "Rim High", "Trash Crash"], char=7, amount=55, clip=50, glue=40)
kit("Techno", "Dub Techno", ["909 Kick Soft", "808 Snare Low", "808 Clap", "Noise Hat", "909 Open Hat", "Rim Wood", "808 Rim", "Dark Ride"], char=1, amount=30, vsize=80)
kit("Techno", "Rumble Techno", ["Techno Rumble Kick", "909 Snare Short", "909 Clap", "909 Hat Closed", "909 Open Hat", "FM Metal", "Rim High", "Ride Bell"], char=1, amount=35, glue=35)
kit("Electronic", "EDM Festival", ["EDM Kick", "Pop Snare", "Big Room Clap", "Trap Hat", "Trap Open Hat", "Noise Sweep", "Rim High", "Crash"], char=7, amount=60, glue=40, clip=35)
kit("Electronic", "Hardstyle", ["Hardstyle Kick", "Industrial Snare", "Big Room Clap", "Noise Hat", "Sizzle Hat", "White Crash", "Pew", "Crash"], char=7, amount=80, glue=45, clip=60)
kit("Electronic", "Synthwave", ["Synthwave Kick", "Synthwave Snare", "Big Room Clap", "House Hat", "House Open Hat", "Simmons Tom Low", "Simmons Tom High", "Crash"], char=1, amount=30, vsize=60)
kit("Electronic", "80s Pop", ["Acoustic Kick Dry", "Gated Snare", "Hall Clap", "House Hat", "Pedal Hat", "Simmons Tom Mid", "808 Rim", "Tambourine"], char=4, amount=60, vsize=55)
kit("Electronic", "Drum and Bass", ["909 Kick Punchy", "Funk Snare", "Tight Clap", "Tight Hat", "House Open Hat", "Acoustic Tom Rack", "Rim High", "Ride"], char=7, amount=30, glue=35, human=25)
kit("Electronic", "Jungle Breaks", ["Acoustic Kick Dry", "Rimshot Snare", "Snap Tight", "Shuffle Hat", "Lo-Fi Open Hat", "Conga High", "Rim Wood", "Ride"], char=3, amount=70, human=35, glue=35)
kit("Electronic", "Glitch", ["Minimal Kick", "Electro Snare", "Tight Clap", "Noise Hat", "Pedal Hat", "FM Pluck", "Pew", "Vinyl Scratch"], char=3, amount=60)
kit("Electronic", "Ambient", ["Deep House Kick", "Brush Snare", "Snap Big", "Shaker Soft", "Long Open Hat", "FM Bell", "FM Marimba", "Noise Sweep"], char=5, amount=40, vsize=85, human=30)
# world and pop
kit("World", "Afrobeats", ["Afro Kick", "Reggaeton Snare", "Tight Clap", "Shaker", "Pedal Hat", "Conga Low", "Agogo High", "Tambourine"], char=1, amount=30, human=30)
kit("World", "Amapiano", ["Afro Kick", "808 Snare Tight", "Tight Clap", "Shaker", "House Open Hat", "FM Log Drum", "Woodblock", "Cabasa"], char=1, amount=30, human=25, vsize=45)
kit("World", "Reggaeton", ["Reggaeton Kick", "Reggaeton Snare", "Tight Clap", "Trap Hat", "Pedal Hat", "Timbale", "Rim High", "Shaker"], char=7, amount=30)
kit("World", "Dancehall", ["808 Kick Tight", "Reggaeton Snare", "Jersey Clap", "Tight Hat", "Pedal Hat", "Timbale", "808 Rim", "Laser Zap"], char=1, amount=35, human=20)
kit("World", "Latin Percussion", ["Acoustic Kick Dry", "Rimshot Snare", "Finger Snap", "Shaker", "Pedal Hat", "Conga High", "Agogo High", "Bongo"], char=6, amount=40, human=40)
kit("World", "Baile Funk", ["808 Kick Short", "Clap Snare", "Jersey Clap", "Trap Hat", "Pedal Hat", "Conga Low", "Agogo Low", "Pew"], char=7, amount=40)
kit("World", "Afro Swing", ["Afro Kick", "Pop Snare", "Snap Tight", "Shaker", "House Open Hat", "Conga Low", "Rim Wood", "Agogo High"], char=1, amount=30, human=20)
kit("World", "Gqom", ["Afro Kick", "Industrial Snare", "Tight Clap", "Tight Hat", "House Open Hat", "Timbale", "FM Log Drum", "Woodblock"], char=7, amount=40, glue=35)
kit("Pop", "Pop Radio", ["Pop Kick", "Pop Snare", "Big Room Clap", "Trap Hat", "Trap Open Hat", "808 Boom Short", "Finger Snap", "Crash"], char=7, amount=30, glue=30)
kit("Pop", "Pop Ballad", ["Acoustic Kick Open", "Acoustic Snare Fat", "Hall Clap", "House Hat", "Pedal Hat", "Acoustic Tom Floor", "Rim Wood", "Crash"], char=1, amount=30, vsize=60, human=30)
kit("Pop", "R&B Smooth", ["808 Kick Short", "Clap Snare", "Finger Snap", "Trap Hat", "Pedal Hat", "808 Boom Long", "Rim Wood", "FM Bell"], char=1, amount=30, vsize=45, human=20)
kit("Pop", "Rock Room", ["Rock Kick", "Rock Snare", "Big Room Clap", "Shuffle Hat", "Sizzle Hat", "Acoustic Tom Floor", "Acoustic Tom Rack", "Crash"], char=1, amount=40, vsize=45, human=35, glue=40)
kit("Pop", "Funk Live", ["Funk Kick", "Funk Snare", "Snap Big", "Shuffle Hat", "Pedal Hat", "Acoustic Tom Rack", "Rimshot Snare", "Ride"], char=6, amount=40, human=40)
kit("Pop", "Hyperpop", ["Hyperpop Kick", "Hyperpop Snare", "Big Room Clap", "Tight Hat", "Trap Open Hat", "808 Boom Punch", "Pew", "White Crash"], char=7, amount=50, clip=50)
kit("Pop", "Indie Pop", ["Acoustic Kick Dry", "Acoustic Snare Tight", "Finger Snap", "Real Hat Closed", "Real Hat Open", "Tambourine", "Side Stick", "Real Crash"], char=6, amount=40, human=25)
kit("Pop", "Synth Pop", ["Synthwave Kick", "Gated Snare", "Big Room Clap", "House Hat", "House Open Hat", "Simmons Tom Mid", "808 Clave", "Crash"], char=4, amount=45)
# kick-led melodic kits: the 808 boom plays chromatically from C3
kit("Melodic", "Trap 808 Keys", ["Trap Kick", "Trap Snare", "Trap Clap", "Trap Hat", "Trap Open Hat", "808 Boom Long", "Rim High", "Crash"], char=7, amount=40, glue=30, melodic=6)
kit("Melodic", "Rage 808 Keys", ["Rage Kick", "Rage Snare", "Distorted Clap", "Rage Hat", "Trap Open Hat", "Rage 808 Boom", "Electro Zap", "Trash Crash"], char=7, amount=60, glue=40, clip=45, melodic=6)
kit("Melodic", "Simmons Tom Keys", ["Synthwave Kick", "Gated Snare", "Big Room Clap", "House Hat", "House Open Hat", "Simmons Tom Mid", "Electro Tom", "Crash"], char=1, amount=30, vsize=55, melodic=6)
kit("Melodic", "Log Drum Keys", ["Afro Kick", "808 Snare Tight", "Tight Clap", "Shaker", "House Open Hat", "FM Log Drum", "Woodblock", "Cabasa"], char=1, amount=30, melodic=6)
kit("Melodic", "FM Bell Keys", ["Deep House Kick", "Brush Snare", "Snap Big", "Shaker Soft", "Long Open Hat", "FM Bell", "FM Marimba", "Noise Sweep"], char=5, amount=40, vsize=85, melodic=6)
kit("Melodic", "Glide 808 Keys", ["Silk Kick", "Velvet Snare", "Wet Snap", "Silk Hat", "Silk Open Hat", "Glide 808", "Glass Rim", "Reverse Tail"], char=7, amount=30, glue=30, vsize=70, melodic=6)
kit("Melodic", "Sub Boom Keys", ["808 Kick Deep", "808 Snare Classic", "808 Clap", "808 Hat Closed", "808 Open Hat", "Sub Boom", "808 Rim", "808 Cymbal"], char=1, amount=30, melodic=6)
kit("Melodic", "Taiko Tom Keys", ["Acoustic Kick Open", "Gated Snare", "Big Room Clap", "Shaker", "Long Open Hat", "Taiko Tom", "Woodblock", "Crash"], char=1, amount=35, vsize=60, melodic=6)
# ---------------------------------------------------------------- artist style tabs (hand-tuned, not multiplied through the machines)
G = "Griselda Style"
kit(G, "Grime Season", ["Grime Kick", "Concrete Snare", "Basement Snap", "Rust Hat", "Rust Open Hat", "Villain Tom", "Gutter Rim", "Dark Ride"], char=3, amount=70, glue=40, clip=30, vsize=30, human=25)
kit(G, "Butcher Block", ["Knock Kick", "Cold Crack Snare", "Butcher Clap", "Rust Hat", "Pedal Hat", "Conga Low", "Gutter Rim", "Ride"], char=3, amount=75, glue=45, clip=35, human=20)
kit(G, "Buffalo Winter", ["Grime Kick", "Cold Crack Snare", "Basement Snap", "Winter Hat", "Rust Open Hat", "Acoustic Tom Floor", "Rim Wood", "Dark Ride"], char=2, amount=75, glue=35, vsize=40, human=25)
kit(G, "No Hats Needed", ["Knock Kick", "Concrete Snare", "Basement Snap", "Rust Hat", "Rust Open Hat", "Villain Tom", "Gutter Rim", "Reverse Tail"], char=3, amount=80, glue=50, clip=40, human=20, levels=[0, 0, 0, -8, -6, 0, 0, -3])
kit(G, "Flygod Drums", ["Crate Kick", "Concrete Snare", "Flygod Snap", "Rust Hat", "Lo-Fi Open Hat", "Timbale", "Gutter Rim", "China"], char=6, amount=70, glue=40, human=25)
kit(G, "Pyrex Room", ["Grime Kick", "Pyrex Snare", "Basement Snap", "Pyrex Hat", "Rust Open Hat", "Acoustic Tom Rack", "Rimshot Snare", "Dark Ride"], char=2, amount=65, glue=35, vsize=55, human=20)
kit(G, "Tuned Down Grime", ["Grime Kick", "Concrete Snare", "Basement Snap", "Rust Hat", "Rust Open Hat", "Villain Tom", "Gutter Rim", "Dark Ride"], char=3, amount=85, glue=45, clip=40, human=25, tunes=[-2, -3, -3, -2, -2, -3, -3, -2])
kit(G, "Mobsta Knock", ["Knock Kick", "Cold Crack Snare", "Mobsta Snap", "Rust Hat", "Pedal Hat", "Dusty Bongo", "Tape Rim", "Ride Bell"], char=3, amount=75, glue=50, clip=45, human=15)

T = "Travis Scott Style"
kit(T, "Astro Night", ["Astro Kick", "Astro Snare", "Haze Clap", "Astro Hat", "Haze Open Hat", "Astro 808", "Cave Rim", "Reverse Tail"], char=7, amount=40, glue=35, clip=35, vsize=75, human=8, melodic=6)
kit(T, "Rodeo Haze", ["Astro Kick", "Astro Snare", "Haze Clap", "Trap Hat", "Haze Open Hat", "Haze 808 Sub", "Cave Rim", "Siren Zap"], char=5, amount=45, glue=30, vsize=80, human=8, melodic=6)
kit(T, "Cactus Bounce", ["Trap Kick", "Clap Snare", "Haze Clap", "Astro Hat", "Trap Open Hat", "Astro 808", "Cave Rim", "Noise Sweep"], char=7, amount=45, glue=35, clip=40, vsize=70, human=6, melodic=6)
kit(T, "Sicko Switch", ["Rage Kick", "Astro Snare", "Distorted Clap", "Rage Hat", "Haze Open Hat", "Rage 808 Boom", "Cave Rim", "Siren Zap"], char=7, amount=60, glue=45, clip=55, vsize=70, human=5, melodic=6)
kit(T, "Utopia Smoke", ["Astro Kick", "Velvet Snare", "Haze Clap", "Astro Hat", "Haze Open Hat", "Haze 808 Sub", "Simmons Tom Low", "Reverse Tail"], char=1, amount=40, glue=30, vsize=90, human=8, melodic=6)
kit(T, "Wet Rims", ["Astro Kick", "Astro Snare", "Wet Snap", "Astro Hat", "Haze Open Hat", "Astro 808", "Cave Rim", "Laser Zap"], char=7, amount=35, glue=30, vsize=85, human=6, melodic=6)
kit(T, "Highest Room", ["Distorted Room Kick", "Gated Snare", "Haze Clap", "Rage Hat", "Sizzle Hat", "Astro 808", "Cave Rim", "Trash Crash"], char=7, amount=55, glue=45, clip=50, vsize=80, human=5, melodic=6)
kit(T, "Psychedelic Tape", ["Astro Kick", "Astro Snare", "Haze Clap", "Astro Hat", "Haze Open Hat", "Haze 808 Sub", "Cave Rim", "Siren Zap"], char=5, amount=70, glue=30, vsize=80, human=10, melodic=6)

K = "Kanye Style"
kit(K, "Chipmunk Soul", ["Soul Chop Kick", "Linn Snare Hard", "Snap Big", "Dusty Hat", "Lo-Fi Open Hat", "Tambourine", "Rim Wood", "Crash"], char=2, amount=65, glue=40, vsize=40, human=20)
kit(K, "College Drums", ["Boom Bap Kick", "Linn Snare Hard", "Gospel Clap", "House Hat", "Pedal Hat", "Conga High", "Rim Wood", "Tambourine Shake"], char=4, amount=60, glue=35, human=20)
kit(K, "Heartbreak 808", ["Heartbreak Kick", "808 Snare Snappy", "Heartbreak Clap", "808 Hat Closed", "808 Open Hat", "Taiko Tom", "808 Rim", "808 Cymbal"], char=1, amount=40, glue=25, vsize=80, human=5)
kit(K, "Taiko Heartbreak", ["Heartbreak Kick", "Gated Snare", "Heartbreak Clap", "808 Hat Closed", "808 Open Hat", "Taiko Tom", "Woodblock", "808 Cymbal"], char=1, amount=45, glue=30, vsize=85, human=8, melodic=6)
kit(K, "Twisted Fantasy", ["Acoustic Kick Open", "Acoustic Snare Fat", "Gospel Clap", "House Hat", "Long Open Hat", "Taiko Tom", "Rimshot Snare", "Crash"], char=7, amount=40, glue=45, vsize=75, human=15)
kit(K, "Industrial Scream", ["Distorted Room Kick", "Scream Snare", "Distorted Clap", "Rage Hat", "Sizzle Hat", "Electro Tom", "Distorted Cowbell", "Noise Burst"], char=7, amount=70, glue=55, clip=60, vsize=40, human=5)
kit(K, "Gospel Stomp", ["Rock Kick", "Rimshot Snare", "Gospel Clap", "Tambourine", "Tambourine Shake", "Acoustic Tom Floor", "Snap Big", "Crash"], char=2, amount=55, glue=40, vsize=60, human=25)
kit(K, "Soul Loop Breaks", ["Soul Chop Kick", "Funk Snare", "Loose Clap", "Shuffle Hat", "Lo-Fi Open Hat", "Bongo", "Rim Wood", "Ride"], char=6, amount=65, glue=35, human=30)

D_ = "Don Toliver Style"
kit(D_, "Silk Bounce", ["Silk Kick", "Velvet Snare", "Wet Snap", "Silk Hat", "Silk Open Hat", "Glide 808", "Glass Rim", "Reverse Tail"], char=7, amount=30, glue=30, vsize=70, human=8, melodic=6)
kit(D_, "Lemonade Nights", ["Silk Kick", "Pop Snare", "Wet Snap", "Silk Hat", "Silk Open Hat", "Glide 808", "Bounce Perc", "Splash"], char=1, amount=35, glue=30, vsize=75, human=8, melodic=6)
kit(D_, "Heaven Glide", ["Silk Kick", "Velvet Snare", "Haze Clap", "Trap Hat", "Silk Open Hat", "Haze 808 Sub", "Glass Rim", "Noise Sweep"], char=5, amount=45, glue=25, vsize=85, human=10, melodic=6)
kit(D_, "Cardigan Groove", ["Pop Kick", "Velvet Snare", "Finger Snap", "Silk Hat", "Pedal Hat", "Glide 808", "Bounce Perc", "Shaker"], char=1, amount=30, glue=30, vsize=60, human=12, melodic=6)
kit(D_, "After Party Snaps", ["Silk Kick", "Snap Tight", "Wet Snap", "Silk Hat", "Silk Open Hat", "Glide 808", "Glass Rim", "FM Bell"], char=7, amount=30, glue=30, vsize=70, human=6, melodic=6)
kit(D_, "Love Sick Room", ["Silk Kick", "Velvet Snare", "Heartbreak Clap", "Silk Hat", "Silk Open Hat", "Glide 808", "Simmons Tom High", "Reverse Tail"], char=1, amount=40, glue=25, vsize=90, human=8, melodic=6)
kit(D_, "Melodic Pluck Kit", ["Silk Kick", "Velvet Snare", "Wet Snap", "Silk Hat", "Silk Open Hat", "Bounce Perc", "Glass Rim", "FM Pluck"], char=7, amount=30, glue=30, vsize=70, human=6, melodic=6)
kit(D_, "Hardstone Slide", ["Pop Kick", "Velvet Snare", "Haze Clap", "Trap Hat", "Silk Open Hat", "Glide 808", "Bounce Perc", "Noise Sweep"], char=5, amount=40, glue=30, vsize=75, human=8, melodic=6)

M = "MF DOOM Style"
kit(M, "Villain Crate", ["Crate Kick", "Library Snare", "Snap Low", "Loose Hat", "Library Open Hat", "Villain Tom", "Tape Rim", "Ride"], char=6, amount=75, glue=35, human=35)
kit(M, "Metal Face Drums", ["Crate Kick", "Thin Crunch Snare", "Lo-Fi Clap", "Loose Hat", "Library Open Hat", "Dusty Bongo", "Tape Rim", "China"], char=3, amount=80, glue=40, clip=35, human=30)
kit(M, "Mask Dust", ["Dusty Kick", "Library Snare", "Loose Clap", "Loose Hat", "Lo-Fi Open Hat", "Villain Tom", "Rim Wood", "Ride Bell"], char=6, amount=85, glue=30, human=40)
kit(M, "Rhinestone Loop", ["Crate Kick", "Thin Crunch Snare", "Snap Low", "Shuffle Hat", "Library Open Hat", "Dusty Bongo", "Woodblock", "Tambourine"], char=2, amount=75, glue=35, human=35)
kit(M, "Cartoon Library", ["Jazz Kick", "Brush Snare", "Finger Snap", "Loose Hat", "Pedal Hat", "Conga High", "Woodblock", "Ride"], char=6, amount=70, glue=25, vsize=45, human=40)
kit(M, "Supervillain SP", ["Crate Kick", "Thin Crunch Snare", "Lo-Fi Clap", "Loose Hat", "Library Open Hat", "Villain Tom", "Tape Rim", "Vinyl Scratch"], char=3, amount=90, glue=40, clip=40, human=30, tunes=[-2, -2, -2, 0, 0, -2, 0, 0])
kit(M, "Basement Tape", ["Crate Kick", "Library Snare", "Snap Low", "Loose Hat", "Library Open Hat", "Villain Tom", "Tape Rim", "Ride"], char=5, amount=80, glue=35, human=35)
kit(M, "Doomsday Soul", ["Dusty Kick", "Thin Crunch Snare", "Snap Low", "Shuffle Hat", "Lo-Fi Open Hat", "Dusty Bongo", "Tape Rim", "Ride Bell"], char=3, amount=85, glue=40, clip=30, human=35, tunes=[-1, -1, 0, 0, 0, 0, 0, 0])

B = "Lil Baby Style"
kit(B, "ATL Hard", ["ATL Kick", "ATL Snare", "ATL Clap", "ATL Hat", "ATL Open Hat", "ATL 808", "ATL Rim", "Crash"], char=7, amount=45, glue=40, clip=40, vsize=30, human=4, melodic=6)
kit(B, "Pain Bounce", ["ATL Kick", "ATL Snare", "Trap Clap", "ATL Hat", "ATL Open Hat", "ATL 808", "Triplet Knock", "Reverse Tail"], char=7, amount=40, glue=35, clip=35, vsize=45, human=4, melodic=6)
kit(B, "Drip Snaps", ["ATL Kick", "Snap Tight", "ATL Clap", "ATL Hat", "ATL Open Hat", "ATL 808", "ATL Rim", "Splash"], char=7, amount=40, glue=35, clip=40, human=4, melodic=6)
kit(B, "Southside Slide", ["Trap Kick", "ATL Snare", "ATL Clap", "Trap Hat", "Trap Open Hat", "808 Boom Distorted", "ATL Rim", "Crash"], char=7, amount=50, glue=40, clip=45, human=4, melodic=6)
kit(B, "Harder Than Ever", ["ATL Kick", "Drill Snare", "Distorted Clap", "ATL Hat", "ATL Open Hat", "ATL 808", "ATL Rim", "Trash Crash"], char=7, amount=60, glue=45, clip=55, human=3, melodic=6)
kit(B, "Melodic Pain", ["ATL Kick", "ATL Snare", "Haze Clap", "ATL Hat", "ATL Open Hat", "Glide 808", "Triplet Knock", "FM Bell"], char=1, amount=35, glue=30, vsize=60, human=5, melodic=6)
kit(B, "Clean Drip", ["ATL Kick", "ATL Snare", "ATL Clap", "ATL Hat", "ATL Open Hat", "ATL 808", "ATL Rim", "Crash"], char=0, amount=0, glue=30, clip=25, human=3, melodic=6)
kit(B, "4PF Stadium", ["ATL Kick", "ATL Snare", "ATL Clap", "ATL Hat", "ATL Open Hat", "ATL 808", "Triplet Knock", "Crash"], char=7, amount=45, glue=45, clip=45, vsize=55, human=4, melodic=6)
ARTIST_TABS = (G, T, K, D_, M, B)

# ---------------------------------------------------------------- crate-digger tabs: all sixteen pads on the Real models
def real_extras(kick2, snare2, perc="Side Stick", cym="Real Ride", pedal="Real Hat Pedal"):
    return [kick2, snare2, pedal, "Real Tom Floor", "Real Tom Rack", "Real Tom High", perc, cym]

DL = "J Dilla Style"
kit(DL, "Donut Shop", ["Dilla Knock Kick", "Dilla Loose Snare", "Dilla Clap", "Dilla Hat", "Dilla Open Hat", "Dilla Shaker", "Dilla Side Stick", "Real Ride"], char=2, amount=75, glue=35, vsize=30, human=40,
    extras=real_extras("Real Kick Dry", "Dilla Ghost Snare", "Real Conga", "Real Ride Bell"))
kit(DL, "Slum Village Knock", ["Dilla Knock Kick", "Dilla Ghost Snare", "Dilla Clap", "Dilla Hat", "Dilla Open Hat", "Real Bongo", "Dilla Side Stick", "Real Ride Bell"], char=2, amount=85, glue=40, clip=30, vsize=25, human=45,
    extras=real_extras("Real Kick Open", "Dilla Loose Snare", "Dilla Shaker"))
kit(DL, "Detroit Filter", ["Dilla Knock Kick", "Dilla Loose Snare", "Dilla Clap", "Dilla Hat", "Dilla Open Hat", "Dilla Shaker", "Dilla Side Stick", "Real Ride"], char=6, amount=70, glue=35, vsize=35, human=40,
    tunes=[-1, -1, -1, 0, 0, 0, -1, 0], extras=real_extras("Real Kick Dry", "Dilla Ghost Snare", "Real Conga", "Real Crash"))
kit(DL, "Drunk Swing", ["Dilla Knock Kick", "Dilla Ghost Snare", "Dilla Clap", "Dilla Hat", "Dilla Open Hat", "Dilla Shaker", "Dilla Side Stick", "Real Ride Bell"], char=3, amount=80, glue=40, clip=25, vsize=25, human=60,
    extras=real_extras("Real Kick Open", "Dilla Loose Snare", "Real Bongo", "Real Ride"))
kit(DL, "Ruff Draft", ["Real Kick Dry", "Dilla Loose Snare", "Dilla Clap", "Dilla Hat", "Dilla Open Hat", "Real Conga", "Dilla Side Stick", "Real Crash"], char=5, amount=85, glue=45, clip=40, vsize=30, human=40,
    extras=real_extras("Dilla Knock Kick", "Real Snare Rimshot", "Dilla Shaker", "Real Ride"))
kit(DL, "Welcome 2 Detroit", ["Dilla Knock Kick", "Real Snare Tight", "Dilla Clap", "Dilla Hat", "Dilla Open Hat", "Real Bongo", "Dilla Side Stick", "Real Ride"], char=2, amount=70, glue=40, vsize=35, human=35,
    extras=real_extras("Real Kick Dry", "Dilla Ghost Snare", "Real Conga", "Real Ride Bell"))
kit(DL, "Fantastic Room", ["Real Kick Open", "Dilla Loose Snare", "Dilla Clap", "Dilla Hat", "Dilla Open Hat", "Dilla Shaker", "Dilla Side Stick", "Real Ride"], char=6, amount=60, glue=30, vsize=60, human=40,
    tunes=[-1, 0, 0, 0, 0, 0, 0, 0], extras=real_extras("Dilla Knock Kick", "Real Snare Fat", "Real Conga", "Real Crash"))
kit(DL, "Lightworks Bounce", ["Dilla Knock Kick", "Dilla Ghost Snare", "Dilla Clap", "Dilla Hat", "Dilla Open Hat", "Real Conga", "Dilla Side Stick", "Real Ride Bell"], char=7, amount=40, glue=40, clip=30, vsize=25, human=35,
    extras=real_extras("Real Kick Dry", "Real Snare Tight", "Dilla Shaker", "Real Ride"))

PR = "Pete Rock Style"
kit(PR, "SP Soul Brother", ["Pete Rock SP Kick", "Pete Rock Crack Snare", "Dilla Clap", "Pete Rock Hat", "Pete Rock Open Hat", "Pete Rock Tambourine", "Mecca Rim", "Real Ride"], char=3, amount=80, glue=40, clip=30, vsize=30, human=25,
    extras=real_extras("Real Kick Dry", "Real Snare Rimshot", "Real Conga", "Real Crash"))
kit(PR, "Mecca Swing", ["Pete Rock SP Kick", "Real Snare Rimshot", "9th Clap Layer", "Pete Rock Hat", "Pete Rock Open Hat", "Pete Rock Tambourine", "Mecca Rim", "Real Ride Bell"], char=3, amount=90, glue=45, clip=35, vsize=25, human=25,
    extras=real_extras("Real Kick Open", "Pete Rock Crack Snare", "Real Bongo", "Real Ride"))
kit(PR, "Horn Loop Drums", ["Real Kick Dry", "Pete Rock Crack Snare", "Dilla Clap", "Pete Rock Hat", "Pete Rock Open Hat", "Real Conga", "Mecca Rim", "Real Crash"], char=3, amount=70, glue=35, vsize=40, human=25,
    extras=real_extras("Pete Rock SP Kick", "Real Snare Tight", "Pete Rock Tambourine", "Real Ride"))
kit(PR, "Reminisce Break", ["Pete Rock SP Kick", "Pete Rock Crack Snare", "9th Clap Layer", "Pete Rock Hat", "Pete Rock Open Hat", "Pete Rock Tambourine", "Mecca Rim", "Real Ride"], char=3, amount=85, glue=45, clip=35, vsize=35, human=30,
    tunes=[-1, -1, -1, 0, 0, 0, 0, 0], extras=real_extras("Real Kick Open", "Real Snare Fat", "Real Bongo", "Real Crash"))
kit(PR, "Mainline Swing", ["Real Kick Open", "Pete Rock Crack Snare", "Dilla Clap", "Pete Rock Hat", "Pete Rock Open Hat", "Real Bongo", "Mecca Rim", "Real Ride Bell"], char=2, amount=75, glue=40, vsize=30, human=30,
    extras=real_extras("Pete Rock SP Kick", "Real Snare Rimshot", "Pete Rock Tambourine", "Real Ride"))
kit(PR, "Tears Filtered", ["Pete Rock SP Kick", "Real Snare Tight", "Dilla Clap", "Pete Rock Hat", "Pete Rock Open Hat", "Pete Rock Tambourine", "Mecca Rim", "Real Ride"], char=6, amount=80, glue=40, vsize=45, human=25,
    extras=real_extras("Real Kick Dry", "Pete Rock Crack Snare", "Real Conga", "Real Crash"))
kit(PR, "Chocolate Boy Knock", ["Pete Rock SP Kick", "Pete Rock Crack Snare", "9th Clap Layer", "Pete Rock Hat", "Pete Rock Open Hat", "Real Conga", "Mecca Rim", "Real Crash"], char=3, amount=95, glue=50, clip=45, vsize=25, human=25,
    extras=real_extras("Real Kick Open", "Real Snare Rimshot", "Pete Rock Tambourine", "Real Ride Bell"))
kit(PR, "Basement Mecca", ["Real Kick Dry", "Real Snare Fat", "Dilla Clap", "Pete Rock Hat", "Pete Rock Open Hat", "Pete Rock Tambourine", "Mecca Rim", "Real Ride"], char=5, amount=80, glue=40, vsize=40, human=30,
    extras=real_extras("Pete Rock SP Kick", "Pete Rock Crack Snare", "Real Bongo", "Real Crash"))

AL = "Alchemist Style"
kit(AL, "Dusty Fingers", ["Alc Dust Kick", "Alc Thud Snare", "Dilla Clap", "Alc Hat", "Alc Open Hat", "Real Conga", "Alc Side Stick", "Alc Dark Ride"], char=2, amount=80, glue=40, vsize=40, human=25,
    extras=real_extras("Real Kick Open", "Real Snare Fat", "Real Bongo", "Real Crash"))
kit(AL, "No Hats Alchemy", ["Alc Dust Kick", "Alc Thud Snare", "Alc Side Stick", "Alc Hat", "Alc Open Hat", "Real Tom Floor", "Alc Side Stick", "Alc Dark Ride"], char=6, amount=85, glue=45, clip=30, vsize=45, human=25,
    levels=[0, 0, -4, -10, -8, 0, 0, -4], extras=real_extras("Real Kick Open", "Real Snare Fat", "Real Conga", "Real Crash"))
kit(AL, "Rapture Room", ["Alc Dust Kick", "Real Snare Fat", "Dilla Clap", "Alc Hat", "Alc Open Hat", "Real Bongo", "Alc Side Stick", "Alc Dark Ride"], char=2, amount=75, glue=35, vsize=60, human=25,
    tunes=[-2, -2, -2, 0, 0, -2, -2, 0], extras=real_extras("Real Kick Dry", "Alc Thud Snare", "Real Conga", "Real Ride Bell"))
kit(AL, "Craters Dark", ["Alc Dust Kick", "Alc Thud Snare", "Alc Side Stick", "Alc Hat", "Alc Open Hat", "Real Tom Floor", "Alc Side Stick", "Alc Dark Ride"], char=6, amount=90, glue=45, clip=30, vsize=55, human=25,
    tunes=[-2, -3, -2, 0, 0, -2, -2, 0], extras=real_extras("Real Kick Open", "Real Snare Fat", "Real Conga", "Real Crash"))
kit(AL, "Russian Roulette", ["Real Kick Open", "Alc Thud Snare", "Dilla Clap", "Alc Hat", "Alc Open Hat", "Real Bongo", "Alc Side Stick", "Alc Dark Ride"], char=2, amount=80, glue=40, vsize=50, human=25,
    extras=real_extras("Alc Dust Kick", "Real Snare Rimshot", "Real Conga", "Real Ride Bell"))
kit(AL, "Mobb Dust", ["Alc Dust Kick", "Real Snare Fat", "Dilla Clap", "Alc Hat", "Alc Open Hat", "Real Conga", "Alc Side Stick", "Real Crash"], char=3, amount=85, glue=45, clip=40, vsize=30, human=20,
    extras=real_extras("Real Kick Dry", "Alc Thud Snare", "Real Bongo", "Alc Dark Ride"))
kit(AL, "Chemical Loops", ["Alc Dust Kick", "Alc Thud Snare", "Alc Side Stick", "Alc Hat", "Alc Open Hat", "Real Conga", "Alc Side Stick", "Alc Dark Ride"], char=5, amount=85, glue=35, vsize=45, human=30,
    extras=real_extras("Real Kick Open", "Real Snare Tight", "Real Bongo", "Real Ride"))
kit(AL, "Ugly Room", ["Real Kick Dry", "Alc Thud Snare", "Dilla Clap", "Alc Hat", "Alc Open Hat", "Real Tom Floor", "Alc Side Stick", "Real Ride"], char=7, amount=40, glue=45, clip=35, vsize=55, human=20,
    extras=real_extras("Alc Dust Kick", "Real Snare Fat", "Real Conga", "Alc Dark Ride"))

ML = "Madlib Style"
kit(ML, "Beat Konducta", ["Madlib Crunch Kick", "Madlib Crunch Snare", "Dilla Clap", "Madlib Hat", "Madlib Open Hat", "Madlib Bongo", "Dilla Side Stick", "Real Ride"], char=6, amount=90, glue=40, clip=35, human=40,
    extras=real_extras("Real Kick Dry", "Real Snare Rimshot", "Madlib Conga", "Real Crash"))
kit(ML, "Quasimoto Tape", ["Madlib Crunch Kick", "Madlib Crunch Snare", "Dilla Clap", "Madlib Hat", "Madlib Open Hat", "Madlib Conga", "Knx Rim", "Real Ride Bell"], char=5, amount=90, glue=35, human=45,
    tunes=[0, 1, 0, 0, 0, 0, 0, 0], extras=real_extras("Real Kick Open", "Dilla Ghost Snare", "Madlib Bongo", "Real Ride"))
kit(ML, "Crate Loop 303", ["Madlib Crunch Kick", "Real Snare Tight", "Madlib Crunch Snare", "Madlib Hat", "Madlib Open Hat", "Madlib Bongo", "Dilla Side Stick", "Real Ride"], char=3, amount=85, glue=45, clip=40, human=40,
    extras=real_extras("Real Kick Dry", "Real Snare Fat", "Madlib Conga", "Real Crash"))
kit(ML, "Madvillain Room", ["Madlib Crunch Kick", "Madlib Crunch Snare", "Dilla Clap", "Madlib Hat", "Madlib Open Hat", "Madlib Bongo", "Knx Rim", "Real Ride"], char=6, amount=90, glue=40, vsize=40, human=45,
    tunes=[-1, -1, 0, 0, 0, 0, 0, 0], extras=real_extras("Real Kick Open", "Real Snare Fat", "Madlib Conga", "Real Crash"))
kit(ML, "Medicine Show", ["Real Kick Dry", "Madlib Crunch Snare", "Dilla Clap", "Madlib Hat", "Madlib Open Hat", "Madlib Conga", "Dilla Side Stick", "Real Ride Bell"], char=2, amount=85, glue=40, clip=30, human=40,
    extras=real_extras("Madlib Crunch Kick", "Real Snare Rimshot", "Madlib Bongo", "Real Ride"))
kit(ML, "Brazil Diggin", ["Madlib Crunch Kick", "Real Snare Tight", "Dilla Clap", "Madlib Hat", "Madlib Open Hat", "Madlib Conga", "Dilla Side Stick", "Real Ride"], char=6, amount=80, glue=35, vsize=45, human=50,
    extras=real_extras("Real Kick Dry", "Madlib Crunch Snare", "Madlib Bongo", "Real Crash"))
kit(ML, "Yesterdays Jazz", ["Real Kick Open", "Dilla Ghost Snare", "Dilla Clap", "Madlib Hat", "Madlib Open Hat", "Madlib Bongo", "Dilla Side Stick", "Real Ride"], char=6, amount=75, glue=30, vsize=55, human=50,
    extras=real_extras("Madlib Crunch Kick", "Real Snare Fat", "Madlib Conga", "Real Ride Bell"))
kit(ML, "Bad Neighbor Crunch", ["Madlib Crunch Kick", "Madlib Crunch Snare", "Madlib Crunch Snare", "Madlib Hat", "Madlib Open Hat", "Madlib Conga", "Knx Rim", "Real Crash"], char=3, amount=95, glue=50, clip=50, human=35,
    extras=real_extras("Real Kick Dry", "Real Snare Rimshot", "Madlib Bongo", "Real Ride"))

NW = "9th Wonder Style"
kit(NW, "Little Brother Soul", ["9th Soul Kick", "9th Hard Snare", "9th Clap Layer", "9th Hat", "9th Open Hat", "Pete Rock Tambourine", "Side Stick", "Real Ride"], char=6, amount=45, glue=40, vsize=30, human=15,
    extras=real_extras("Real Kick Dry", "Real Snare Tight", "Real Conga", "Real Crash"))
kit(NW, "Fruity Chop", ["9th Soul Kick", "9th Hard Snare", "9th Clap Layer", "9th Hat", "9th Open Hat", "Real Conga", "Side Stick", "Real Ride Bell"], char=0, amount=0, glue=45, clip=30, vsize=25, human=10,
    extras=real_extras("Real Kick Open", "Real Snare Rimshot", "Pete Rock Tambourine", "Real Crash"))
kit(NW, "Jamla Clap Snare", ["9th Soul Kick", "9th Clap Layer", "9th Hard Snare", "9th Hat", "9th Open Hat", "Pete Rock Tambourine", "Side Stick", "Real Crash"], char=2, amount=55, glue=40, vsize=35, human=15,
    extras=real_extras("Real Kick Dry", "Real Snare Fat", "Real Bongo", "Real Ride"))
kit(NW, "Minstrel Soul", ["9th Soul Kick", "9th Hard Snare", "9th Clap Layer", "9th Hat", "9th Open Hat", "Pete Rock Tambourine", "Side Stick", "Real Ride"], char=2, amount=60, glue=45, vsize=30, human=15,
    tunes=[-1, 0, 0, 0, 0, 0, 0, 0], extras=real_extras("Real Kick Open", "Real Snare Tight", "Real Conga", "Real Crash"))
kit(NW, "Black Album Bounce", ["9th Soul Kick", "9th Clap Layer", "9th Hard Snare", "9th Hat", "9th Open Hat", "Real Conga", "Side Stick", "Real Crash"], char=7, amount=40, glue=45, clip=35, vsize=25, human=10,
    extras=real_extras("Real Kick Dry", "Real Snare Rimshot", "Pete Rock Tambourine", "Real Ride"))
kit(NW, "Dream Merchant", ["9th Soul Kick", "9th Hard Snare", "9th Clap Layer", "9th Hat", "9th Open Hat", "Pete Rock Tambourine", "Side Stick", "Real Ride Bell"], char=6, amount=55, glue=40, vsize=40, human=15,
    extras=real_extras("Real Kick Open", "Real Snare Fat", "Real Bongo", "Real Ride"))
kit(NW, "Chopped Soul 85", ["9th Soul Kick", "9th Hard Snare", "Dilla Clap", "9th Hat", "9th Open Hat", "Real Bongo", "Side Stick", "Real Ride"], char=3, amount=70, glue=45, clip=30, vsize=30, human=15,
    extras=real_extras("Real Kick Dry", "Real Snare Tight", "Pete Rock Tambourine", "Real Crash"))
kit(NW, "Clean Fruity", ["9th Soul Kick", "9th Hard Snare", "9th Clap Layer", "9th Hat", "9th Open Hat", "Pete Rock Tambourine", "Side Stick", "Real Crash"], char=0, amount=0, glue=40, clip=25, vsize=20, human=8,
    extras=real_extras("Real Kick Open", "Real Snare Rimshot", "Real Conga", "Real Ride Bell"))

AB = "Apollo Brown Style"
kit(AB, "Brick Knock", ["Apollo Brick Kick", "Apollo Thick Snare", "Dilla Clap", "Apollo Hat", "Apollo Open Hat", "Real Conga", "Side Stick", "Real Ride"], char=2, amount=85, glue=45, clip=35, vsize=35, human=20,
    extras=real_extras("Real Kick Open", "Real Snare Fat", "Real Bongo", "Real Crash"))
kit(AB, "Motor City Soul", ["Apollo Brick Kick", "Apollo Thick Snare", "9th Clap Layer", "Apollo Hat", "Apollo Open Hat", "Pete Rock Tambourine", "Mecca Rim", "Real Ride Bell"], char=3, amount=80, glue=45, clip=35, vsize=30, human=20,
    extras=real_extras("Real Kick Dry", "Real Snare Rimshot", "Real Conga", "Real Ride"))
kit(AB, "Heavy Dust", ["Apollo Brick Kick", "Real Snare Fat", "Dilla Clap", "Apollo Hat", "Apollo Open Hat", "Real Tom Floor", "Alc Side Stick", "Alc Dark Ride"], char=6, amount=85, glue=45, clip=30, vsize=40, human=20,
    tunes=[-1, -2, -2, 0, 0, -1, -2, 0], extras=real_extras("Real Kick Open", "Apollo Thick Snare", "Real Bongo", "Real Crash"))
kit(AB, "Thirty Eight Knock", ["Apollo Brick Kick", "Apollo Thick Snare", "Dilla Clap", "Apollo Hat", "Apollo Open Hat", "Real Conga", "Mecca Rim", "Real Ride"], char=3, amount=90, glue=50, clip=40, vsize=30, human=20,
    extras=real_extras("Real Kick Open", "Real Snare Rimshot", "Real Bongo", "Real Crash"))
kit(AB, "Clouds In The Sky", ["Apollo Brick Kick", "Real Snare Fat", "9th Clap Layer", "Apollo Hat", "Apollo Open Hat", "Pete Rock Tambourine", "Side Stick", "Real Ride Bell"], char=6, amount=80, glue=40, vsize=50, human=20,
    extras=real_extras("Real Kick Dry", "Apollo Thick Snare", "Real Conga", "Real Ride"))
kit(AB, "Grandeur Room", ["Real Kick Open", "Apollo Thick Snare", "Dilla Clap", "Apollo Hat", "Apollo Open Hat", "Real Tom Floor", "Side Stick", "Real Crash"], char=2, amount=75, glue=45, vsize=55, human=20,
    tunes=[-1, -1, -1, 0, 0, -1, 0, 0], extras=real_extras("Apollo Brick Kick", "Real Snare Fat", "Real Bongo", "Real Ride"))
kit(AB, "Detroit Grit", ["Apollo Brick Kick", "Apollo Thick Snare", "Apollo Thick Snare", "Apollo Hat", "Apollo Open Hat", "Real Conga", "Alc Side Stick", "Alc Dark Ride"], char=5, amount=90, glue=50, clip=45, vsize=30, human=20,
    extras=real_extras("Real Kick Dry", "Real Snare Rimshot", "Real Bongo", "Real Crash"))
kit(AB, "Crate Gospel", ["Apollo Brick Kick", "Real Snare Tight", "9th Clap Layer", "Apollo Hat", "Apollo Open Hat", "Pete Rock Tambourine", "Mecca Rim", "Real Ride"], char=3, amount=80, glue=45, clip=30, vsize=35, human=25,
    extras=real_extras("Real Kick Open", "Apollo Thick Snare", "Real Conga", "Real Ride Bell"))

KX = "Knxwledge Style"
kit(KX, "Tape Warm", ["Knx Tape Kick", "Knx Soft Snare", "Dilla Clap", "Knx Hat", "Knx Open Hat", "Dilla Shaker", "Knx Rim", "Real Ride"], char=5, amount=80, glue=30, vsize=35, human=35,
    extras=real_extras("Real Kick Dry", "Dilla Ghost Snare", "Real Bongo", "Real Ride Bell"))
kit(KX, "Hud Dreams", ["Knx Tape Kick", "Knx Soft Snare", "Dilla Clap", "Knx Hat", "Knx Open Hat", "Real Conga", "Knx Rim", "Real Ride Bell"], char=5, amount=90, glue=30, vsize=45, human=40,
    tunes=[-1, -1, -1, 0, 0, 0, 0, 0], extras=real_extras("Real Kick Open", "Real Snare Fat", "Dilla Shaker", "Real Ride"))
kit(KX, "Soft Loop", ["Knx Tape Kick", "Dilla Ghost Snare", "Knx Soft Snare", "Knx Hat", "Knx Open Hat", "Dilla Shaker", "Knx Rim", "Real Ride"], char=6, amount=70, glue=30, vsize=40, human=35,
    extras=real_extras("Real Kick Dry", "Real Snare Tight", "Real Bongo", "Real Crash"))
kit(KX, "Meek Vol", ["Knx Tape Kick", "Knx Soft Snare", "Dilla Clap", "Knx Hat", "Knx Open Hat", "Dilla Shaker", "Knx Rim", "Real Ride Bell"], char=5, amount=95, glue=35, vsize=40, human=45,
    tunes=[-1, -1, 0, 0, 0, 0, 0, 0], extras=real_extras("Real Kick Dry", "Dilla Ghost Snare", "Real Conga", "Real Ride"))
kit(KX, "Stones Throw Wobble", ["Knx Tape Kick", "Dilla Ghost Snare", "Dilla Clap", "Knx Hat", "Knx Open Hat", "Real Bongo", "Knx Rim", "Real Ride"], char=6, amount=85, glue=30, vsize=45, human=50,
    extras=real_extras("Real Kick Open", "Knx Soft Snare", "Dilla Shaker", "Real Crash"))
kit(KX, "Gentle Chop", ["Real Kick Dry", "Knx Soft Snare", "Dilla Clap", "Knx Hat", "Knx Open Hat", "Dilla Shaker", "Knx Rim", "Real Ride Bell"], char=2, amount=70, glue=30, vsize=35, human=35,
    extras=real_extras("Knx Tape Kick", "Real Snare Tight", "Real Conga", "Real Ride"))
kit(KX, "Bedroom Session", ["Knx Tape Kick", "Knx Soft Snare", "Knx Soft Snare", "Knx Hat", "Knx Open Hat", "Real Conga", "Knx Rim", "Real Ride"], char=5, amount=75, glue=25, vsize=55, human=40,
    extras=real_extras("Real Kick Open", "Dilla Ghost Snare", "Dilla Shaker", "Real Ride Bell"))
kit(KX, "Warped Loop", ["Knx Tape Kick", "Dilla Ghost Snare", "Dilla Clap", "Knx Hat", "Knx Open Hat", "Dilla Shaker", "Knx Rim", "Real Crash"], char=6, amount=95, glue=35, vsize=40, human=45,
    tunes=[-2, -1, -1, 0, 0, 0, 0, 0], extras=real_extras("Real Kick Dry", "Real Snare Fat", "Real Bongo", "Real Ride"))

ARTIST_TABS = ARTIST_TABS + (DL, PR, AL, ML, NW, AB, KX)

# ---------------------------------------------------------------- modern artist tabs (Dec 2026)
MB = "Metro Boomin Style"
kit(MB, "Heroes & Villains", ["Metro Kick", "Metro Snare", "Metro Clap", "Metro Hat", "Metro Open Hat", "Metro 808", "ATL Rim", "Dark Riser"], char=7, amount=40, glue=40, clip=40, vsize=55, human=4, melodic=6, extras=["Trap Kick", "Trap Snare", "Pedal Hat", "Orchestra Hit Tom", "Taiko Tom", "Simmons Tom High", "Triplet Knock", "Crash"])
kit(MB, "Savage Mode", ["Metro Kick", "Metro Snare", "Metro Clap", "Metro Hat", "Metro Open Hat", "Metro 808", "808 Rim", "Reverse Tail"], char=7, amount=45, glue=40, clip=45, vsize=40, human=3, melodic=6)
kit(MB, "Spider Verse", ["Metro Kick", "Gated Snare", "Metro Clap", "Metro Hat", "Metro Open Hat", "Metro 808", "Orchestra Hit Tom", "Crash"], char=7, amount=40, glue=45, clip=40, vsize=70, human=4, melodic=6)
kit(MB, "Dark Orchestra", ["Metro Kick", "Metro Snare", "Hall Clap", "Metro Hat", "Metro Open Hat", "Metro 808", "Orchestra Hit Tom", "Dark Riser"], char=7, amount=35, glue=40, vsize=80, human=4, melodic=6)
kit(MB, "Mask Off Flutes", ["Trap Kick", "Metro Snare", "Metro Clap", "Metro Hat", "Metro Open Hat", "808 Boom Long", "Triplet Knock", "Splash"], char=7, amount=35, glue=35, clip=35, vsize=50, human=4, melodic=6)
kit(MB, "Not All Heroes", ["Metro Kick", "Metro Snare", "Metro Clap", "Metro Hat", "Metro Open Hat", "Metro 808", "Taiko Tom", "Trash Crash"], char=7, amount=55, glue=45, clip=50, vsize=60, human=3, melodic=6)
kit(MB, "Tape Metro", ["Metro Kick", "Metro Snare", "Metro Clap", "Metro Hat", "Metro Open Hat", "Metro 808", "ATL Rim", "Reverse Tail"], char=5, amount=65, glue=35, clip=35, vsize=55, human=5, melodic=6)
kit(MB, "Young Metro Trust", ["Metro Kick", "ATL Snare", "Metro Clap", "Metro Hat", "ATL Open Hat", "Metro 808", "808 Cowbell", "Crash"], char=7, amount=45, glue=40, clip=45, vsize=35, human=3, melodic=6)

PC = "Playboi Carti Style"
kit(PC, "Whole Lotta Red", ["Vamp Kick", "Vamp Snare", "Vamp Clap", "Vamp Hat", "Sizzle Hat", "Vamp 808", "Electro Zap", "Trash Crash"], char=7, amount=70, glue=50, clip=65, vsize=35, human=3, melodic=6)
kit(PC, "Opium Night", ["Vamp Kick", "Rage Snare", "Distorted Clap", "Vamp Hat", "Trap Open Hat", "Vamp 808", "Vamp Laser", "Reverse Tail"], char=7, amount=65, glue=45, clip=60, vsize=55, human=3, melodic=6)
kit(PC, "Baby Voice Bounce", ["Rage Kick", "Vamp Snare", "Vamp Clap", "Vamp Hat", "Trap Open Hat", "Rage 808 Boom", "Pew", "Splash"], char=7, amount=60, glue=45, clip=55, vsize=30, human=3, melodic=6)
kit(PC, "Blown Speakers", ["Vamp Kick", "Vamp Snare", "Distorted Clap", "Vamp Hat", "Sizzle Hat", "Vamp 808", "Distorted Cowbell", "Noise Burst"], char=7, amount=85, glue=55, clip=80, vsize=25, human=2, melodic=6)
kit(PC, "Die Lit Synths", ["Rage Kick", "Rage Snare", "Vamp Clap", "Rage Hat", "Trap Open Hat", "Vamp 808", "Vamp Laser", "White Crash"], char=7, amount=55, glue=45, clip=55, vsize=45, human=3, melodic=6)
kit(PC, "Music Vamps", ["Vamp Kick", "Vamp Snare", "Vamp Clap", "Vamp Hat", "Haze Open Hat", "Vamp 808", "Vamp Laser", "Siren Zap"], char=5, amount=60, glue=45, clip=60, vsize=50, human=3, melodic=6)
kit(PC, "Hyper Rage", ["Hyperpop Kick", "Vamp Snare", "Distorted Clap", "Vamp Hat", "Sizzle Hat", "Vamp 808", "Electro Zap", "Trash Crash"], char=7, amount=80, glue=50, clip=70, vsize=30, human=2, melodic=6)
kit(PC, "Mosh Pit", ["Distorted Room Kick", "Scream Snare", "Vamp Clap", "Vamp Hat", "Sizzle Hat", "Vamp 808", "Vamp Laser", "Trash Crash"], char=7, amount=75, glue=55, clip=70, vsize=50, human=3, melodic=6)

PS = "Pop Smoke Style"
kit(PS, "Woo Drill", ["Woo Kick", "Woo Snare", "Tight Clap", "Woo Hat", "Trap Open Hat", "Woo Slide 808", "Woo Rim", "Crash"], char=7, amount=40, glue=35, clip=40, vsize=35, human=3, melodic=6)
kit(PS, "Brooklyn Slide", ["Woo Kick", "Woo Snare", "Trap Clap", "Woo Hat", "Pedal Hat", "Woo Slide 808", "Drill Woodblock", "Laser Zap"], char=7, amount=45, glue=35, clip=45, vsize=30, human=3, melodic=6)
kit(PS, "Dior Bounce", ["Drill Kick", "Woo Snare", "Snap Tight", "Woo Hat", "Trap Open Hat", "Woo Slide 808", "Woo Rim", "Splash"], char=7, amount=40, glue=35, clip=40, vsize=40, human=3, melodic=6)
kit(PS, "London Drill", ["Woo Kick", "Drill Snare", "Tight Clap", "Drill Hat", "Trap Open Hat", "Woo Slide 808", "Rim High", "Reverse Tail"], char=7, amount=35, glue=30, clip=35, vsize=40, human=3, melodic=6)
kit(PS, "Canarsie Gloom", ["Woo Kick", "Woo Snare", "Tight Clap", "Woo Hat", "Trap Open Hat", "Woo Slide 808", "Drill Woodblock", "Dark Riser"], char=5, amount=55, glue=35, clip=40, vsize=55, human=3, melodic=6)
kit(PS, "Faith Drill", ["Woo Kick", "Woo Snare", "Gospel Clap", "Woo Hat", "Trap Open Hat", "Woo Slide 808", "Woo Rim", "Crash"], char=7, amount=40, glue=40, clip=40, vsize=60, human=3, melodic=6)
kit(PS, "Sample Drill", ["Woo Kick", "Woo Snare", "Lo-Fi Clap", "Woo Hat", "Lo-Fi Open Hat", "Woo Slide 808", "Woo Rim", "Vinyl Scratch"], char=6, amount=55, glue=35, clip=35, vsize=35, human=3, melodic=6)
kit(PS, "Bronx Hard", ["Woo Kick", "Woo Snare", "Distorted Clap", "Woo Hat", "Pedal Hat", "808 Boom Distorted", "Drill Woodblock", "Trash Crash"], char=7, amount=60, glue=45, clip=55, vsize=30, human=3, melodic=6)

DR = "Drake Style"
kit(DR, "6 God Muffle", ["OVO Kick", "OVO Rimshot", "OVO Snap", "OVO Hat", "OVO Open Hat", "OVO 808", "Toronto Rim", "Reverse Tail"], char=1, amount=30, glue=25, vsize=80, vmix=110, human=10, melodic=6)
kit(DR, "Marvins Room", ["OVO Kick", "OVO Rimshot", "Heartbreak Clap", "OVO Hat", "OVO Open Hat", "OVO 808", "Toronto Rim", "Noise Sweep"], char=5, amount=50, glue=25, vsize=90, vmix=120, human=10, melodic=6)
kit(DR, "Take Care Bounce", ["OVO Kick", "Velvet Snare", "OVO Snap", "OVO Hat", "OVO Open Hat", "OVO 808", "Glass Rim", "FM Bell"], char=1, amount=30, glue=30, vsize=75, human=8, melodic=6)
kit(DR, "Views Winter", ["OVO Kick", "OVO Rimshot", "OVO Snap", "Silk Hat", "OVO Open Hat", "OVO 808", "Toronto Rim", "Reverse Tail"], char=7, amount=30, glue=30, vsize=85, human=8, melodic=6)
kit(DR, "Soul Sample Drake", ["Soul Chop Kick", "OVO Rimshot", "Snap Big", "Dusty Hat", "Lo-Fi Open Hat", "OVO 808", "Rim Wood", "Ride"], char=2, amount=55, glue=35, vsize=60, human=15, melodic=6)
kit(DR, "Honestly Dance", ["Deep House Kick", "OVO Rimshot", "OVO Snap", "House Hat", "House Open Hat", "Shaker Soft", "Toronto Rim", "Splash"], char=1, amount=25, glue=30, vsize=70, human=12)
kit(DR, "Toronto Drill", ["Drill Kick", "Woo Snare", "OVO Snap", "Drill Hat", "OVO Open Hat", "OVO 808", "Toronto Rim", "Reverse Tail"], char=7, amount=35, glue=30, vsize=60, human=3, melodic=6)
kit(DR, "Late Night Filter", ["OVO Kick", "OVO Rimshot", "OVO Snap", "OVO Hat", "OVO Open Hat", "OVO 808", "Toronto Rim", "Noise Sweep"], char=5, amount=70, glue=25, vsize=85, vmix=120, human=10, melodic=6, levels=[0, -1, -1, -3, -3, 0, -2, -2])

KL = "Kendrick Lamar Style"
kit(KL, "GNX Bounce", ["West Kick", "GNX Snare", "Ratchet Clap", "West Hat", "Trap Open Hat", "West Bounce 808", "Compton Snap", "Crash"], char=7, amount=40, glue=40, clip=40, vsize=35, human=4, melodic=6)
kit(KL, "Ratchet Claps", ["West Kick", "Ratchet Clap", "Compton Snap", "West Hat", "Pedal Hat", "West Bounce 808", "Lowrider Cowbell", "Splash"], char=7, amount=35, glue=40, clip=40, vsize=30, human=4, melodic=6)
kit(KL, "Not Like Us", ["West Kick", "Ratchet Clap", "Compton Snap", "West Hat", "Trap Open Hat", "West Bounce 808", "Rim High", "Crash"], char=7, amount=40, glue=45, clip=45, vsize=30, human=3, melodic=6)
kit(KL, "Butterfly Jazz", ["Real Kick Dry", "TPAB Snare", "Finger Snap", "Real Hat Closed", "Real Hat Open", "Real Bongo", "Side Stick", "Real Ride"], char=2, amount=55, glue=30, vsize=55, human=30,
    extras=real_extras("Real Kick Open", "Brush Snare", "Shaker Soft", "Real Ride Bell"))
kit(KL, "DAMN Humble", ["Boom Bap Kick", "GNX Snare", "Snap Big", "West Hat", "Pedal Hat", "808 Boom Long", "Rim Wood", "Crash"], char=7, amount=45, glue=40, clip=40, vsize=40, human=8, melodic=6)
kit(KL, "Good Kid City", ["West Kick", "Boom Bap Snare", "Compton Snap", "Dusty Hat", "Lo-Fi Open Hat", "West Bounce 808", "Lowrider Cowbell", "Ride"], char=4, amount=55, glue=35, vsize=45, human=12, melodic=6)
kit(KL, "Mr Morale Room", ["Real Kick Open", "TPAB Snare", "Finger Snap", "Real Hat Closed", "Real Hat Open", "Real Conga", "Side Stick", "Real Crash"], char=1, amount=40, glue=30, vsize=70, human=25,
    extras=real_extras("Real Kick Dry", "Real Snare Tight", "Shaker", "Real Ride"))
kit(KL, "Westside Funk", ["West Kick", "Funk Snare", "Ratchet Clap", "Shuffle Hat", "Pedal Hat", "West Bounce 808", "Lowrider Cowbell", "Tambourine"], char=1, amount=45, glue=35, vsize=40, human=15, melodic=6)

TC = "Tyler The Creator Style"
kit(TC, "Igor Fuzz", ["Igor Kick", "Igor Snare", "Distorted Clap", "Golf Hat", "Golf Open Hat", "Chromakopia Tom", "Side Stick", "Golf Ride"], char=7, amount=60, glue=50, clip=55, vsize=40, human=12,
    extras=real_extras("Real Kick Open", "Flower Boy Snare", "Real Bongo", "Real Crash"))
kit(TC, "Flower Boy Garden", ["Real Kick Open", "Flower Boy Snare", "Finger Snap", "Golf Hat", "Golf Open Hat", "Real Conga", "Side Stick", "Golf Ride"], char=1, amount=40, glue=30, vsize=65, human=18,
    extras=real_extras("Real Kick Dry", "Brush Snare", "Shaker Soft", "Real Ride Bell"))
kit(TC, "Chromakopia March", ["Igor Kick", "Igor Snare", "Gospel Clap", "Golf Hat", "Golf Open Hat", "Chromakopia Tom", "Real Bongo", "Real Crash"], char=3, amount=70, glue=50, clip=50, vsize=50, human=12,
    extras=real_extras("Real Kick Dry", "Real Snare Rimshot", "Tambourine", "Golf Ride"))
kit(TC, "Call Me Funk", ["Real Kick Dry", "Real Snare Rimshot", "Loose Clap", "Golf Hat", "Golf Open Hat", "Real Conga", "Side Stick", "Golf Ride"], char=2, amount=55, glue=40, vsize=45, human=20,
    extras=real_extras("Igor Kick", "Flower Boy Snare", "Tambourine Shake", "Real Crash"))
kit(TC, "Wolf Gang Knock", ["Igor Kick", "Real Snare Fat", "Lo-Fi Clap", "Golf Hat", "Golf Open Hat", "Chromakopia Tom", "Side Stick", "China"], char=6, amount=70, glue=45, clip=45, vsize=35, human=15,
    extras=real_extras("Real Kick Open", "Igor Snare", "Real Bongo", "Golf Ride"))
kit(TC, "Cherry Bomb Blast", ["Igor Kick", "Igor Snare", "Distorted Clap", "Golf Hat", "Sizzle Hat", "Chromakopia Tom", "Distorted Cowbell", "Trash Crash"], char=7, amount=85, glue=55, clip=75, vsize=35, human=10,
    extras=real_extras("Distorted Room Kick", "Scream Snare", "Real Bongo", "Real Crash"))
kit(TC, "Soft Neo Soul", ["Real Kick Dry", "Flower Boy Snare", "Finger Snap", "Golf Hat", "Golf Open Hat", "Real Bongo", "Side Stick", "Golf Ride"], char=5, amount=50, glue=25, vsize=55, human=25,
    extras=real_extras("Real Kick Open", "Dilla Ghost Snare", "Shaker Soft", "Real Ride Bell"))
kit(TC, "Golf Wang Live", ["Real Kick Open", "Real Snare Tight", "Snap Big", "Golf Hat", "Golf Open Hat", "Chromakopia Tom", "Side Stick", "Golf Ride"], char=7, amount=40, glue=40, vsize=50, human=18,
    extras=real_extras("Igor Kick", "Igor Snare", "Real Conga", "Real Crash"))

KT = "Kaytranada Style"
kit(KT, "99.9 Bounce", ["Kaytra Kick", "Kaytra Snare", "Kaytra Clap", "Kaytra Hat", "Kaytra Open Hat", "Kaytra Conga", "Rim High", "Shaker"], char=1, amount=35, glue=35, vsize=40, human=30)
kit(KT, "Bubba Groove", ["Kaytra Kick", "Kaytra Clap", "Snap Tight", "Kaytra Hat", "Kaytra Open Hat", "Bubble Perc", "Rim Wood", "Shaker Soft"], char=7, amount=30, glue=35, vsize=35, human=30)
kit(KT, "Montreal Swing", ["Kaytra Kick", "Kaytra Snare", "Kaytra Clap", "Shuffle Hat", "Kaytra Open Hat", "Kaytra Conga", "Bubble Perc", "Ride"], char=2, amount=55, glue=35, vsize=40, human=40)
kit(KT, "Timeless Filter", ["Kaytra Kick", "Kaytra Snare", "Kaytra Clap", "Kaytra Hat", "Kaytra Open Hat", "Kaytra Conga", "Rim High", "Noise Sweep"], char=5, amount=55, glue=30, vsize=50, human=30)
kit(KT, "Disco Funk Kay", ["House Kick", "Funk Snare", "Kaytra Clap", "Kaytra Hat", "Kaytra Open Hat", "Kaytra Conga", "Tambourine", "Ride"], char=4, amount=50, glue=35, vsize=45, human=30)
kit(KT, "Afterhours Kay", ["Deep House Kick", "Kaytra Snare", "Kaytra Clap", "Kaytra Hat", "Kaytra Open Hat", "Bubble Perc", "Rim Wood", "Shaker Soft"], char=1, amount=30, glue=30, vsize=60, human=30)
kit(KT, "R&B Kay", ["Kaytra Kick", "Velvet Snare", "Wet Snap", "Kaytra Hat", "Kaytra Open Hat", "Kaytra Conga", "Glass Rim", "Shaker"], char=7, amount=30, glue=30, vsize=55, human=25)
kit(KT, "Dusty Kay", ["Kaytra Kick", "Kaytra Snare", "Kaytra Clap", "Kaytra Hat", "Kaytra Open Hat", "Kaytra Conga", "Rim High", "Shaker"], char=6, amount=75, glue=35, vsize=40, human=35)

BB = "Burna Boy Style"
kit(BB, "African Giant", ["Lagos Kick", "Lagos Rim Snare", "Lagos Clap", "Afro Shaker", "Pedal Hat", "Talking Conga", "Afro Bell", "Cabasa"], char=1, amount=30, glue=30, vsize=40, human=30)
kit(BB, "Lagos Nights", ["Lagos Kick", "Lagos Rim Snare", "Lagos Clap", "Afro Shaker", "House Open Hat", "Talking Conga", "Afro Log", "Tambourine"], char=7, amount=30, glue=30, vsize=50, human=25, melodic=6)
kit(BB, "Twice As Tall", ["Lagos Kick", "Reggaeton Snare", "Lagos Clap", "Afro Shaker", "Pedal Hat", "Talking Conga", "Afro Bell", "Splash"], char=7, amount=35, glue=35, vsize=40, human=25)
kit(BB, "Afro Fusion", ["Lagos Kick", "Lagos Rim Snare", "Snap Tight", "Afro Shaker", "Pedal Hat", "Slap Conga", "Afro Bell", "Agogo High"], char=1, amount=30, glue=30, vsize=40, human=35)
kit(BB, "Highlife Groove", ["Afro Kick", "Lagos Rim Snare", "Lagos Clap", "Maracas", "Pedal Hat", "Talking Conga", "Agogo Low", "Agogo High"], char=2, amount=50, glue=30, vsize=45, human=35)
kit(BB, "Afro Swing Bounce", ["Lagos Kick", "Pop Snare", "Lagos Clap", "Afro Shaker", "House Open Hat", "Afro Log", "Afro Bell", "Shaker Soft"], char=7, amount=30, glue=35, vsize=45, human=25, melodic=6)
kit(BB, "Fela Live", ["Real Kick Dry", "Real Snare Tight", "Lagos Clap", "Afro Shaker", "Real Hat Open", "Talking Conga", "Afro Bell", "Real Ride"], char=6, amount=60, glue=30, vsize=50, human=40,
    extras=real_extras("Lagos Kick", "Lagos Rim Snare", "Slap Conga", "Real Crash"))
kit(BB, "Wizkid Smooth", ["Lagos Kick", "Lagos Rim Snare", "Wet Snap", "Afro Shaker", "Silk Open Hat", "Talking Conga", "Glass Rim", "Shaker Soft"], char=1, amount=25, glue=30, vsize=60, human=25)

BN = "Bad Bunny Style"
kit(BN, "Dembow Classic", ["Dembow Kick", "Dembow Snare", "Perreo Clap", "Perreo Hat", "Pedal Hat", "Dembow Timbale", "Dembow Rim", "Guiro"], char=7, amount=30, glue=35, vsize=35, human=4)
kit(BN, "Perreo Night", ["Dembow Kick", "Dembow Snare", "Perreo Clap", "Perreo Hat", "Trap Open Hat", "808 Boom Short", "Dembow Rim", "Siren Zap"], char=7, amount=35, glue=40, clip=40, vsize=40, human=4, melodic=6)
kit(BN, "Trap Latino", ["Trap Kick", "Dembow Snare", "Trap Clap", "Perreo Hat", "Trap Open Hat", "808 Boom Long", "Dembow Rim", "Crash"], char=7, amount=40, glue=35, clip=40, vsize=40, human=3, melodic=6)
kit(BN, "San Juan Summer", ["Dembow Kick", "Dembow Snare", "Perreo Clap", "Perreo Hat", "Pedal Hat", "Dembow Timbale", "Bongo", "Guiro"], char=1, amount=30, glue=30, vsize=45, human=8)
kit(BN, "Old School Reggaeton", ["Reggaeton Kick", "Reggaeton Snare", "Perreo Clap", "Perreo Hat", "Pedal Hat", "Dembow Timbale", "Dembow Rim", "Guiro"], char=4, amount=60, glue=35, vsize=35, human=6)
kit(BN, "Moscow Dembow", ["Dembow Kick", "Dembow Snare", "Distorted Clap", "Perreo Hat", "Sizzle Hat", "808 Boom Distorted", "Dembow Rim", "Laser Zap"], char=7, amount=55, glue=45, clip=55, vsize=35, human=3, melodic=6)
kit(BN, "Bachata Room", ["Jazz Kick", "Dembow Rim", "Finger Snap", "Guiro", "Pedal Hat", "Bongo", "Rim Wood", "Real Ride"], char=1, amount=30, glue=25, vsize=55, human=20)
kit(BN, "Cassette Perreo", ["Dembow Kick", "Dembow Snare", "Perreo Clap", "Perreo Hat", "Pedal Hat", "Dembow Timbale", "Dembow Rim", "Guiro"], char=5, amount=70, glue=35, vsize=40, human=6)

TY = "Tyla Style"
kit(TY, "Water Log", ["Piano Kick", "808 Snare Tight", "Piano Clap", "Piano Shaker", "Piano Open Hat", "Amapiano Log Drum", "Piano Woodblock", "Cabasa"], char=1, amount=30, glue=30, vsize=55, human=20, melodic=6)
kit(TY, "Amapiano Deep", ["Piano Kick", "Lagos Rim Snare", "Piano Clap", "Piano Shaker", "Piano Open Hat", "Amapiano Log Drum", "Piano Woodblock", "Shaker Soft"], char=7, amount=30, glue=30, vsize=60, human=20, melodic=6)
kit(TY, "Joburg Groove", ["Piano Kick", "808 Snare Tight", "Piano Clap", "Piano Hat", "Piano Open Hat", "Log Drum Short", "Piano Woodblock", "Cabasa"], char=1, amount=30, glue=35, vsize=50, human=20, melodic=6)
kit(TY, "Private School", ["Piano Kick", "Brush Snare", "Finger Snap", "Piano Shaker", "Piano Open Hat", "Amapiano Log Drum", "FM Marimba", "Shaker Soft"], char=5, amount=40, glue=25, vsize=65, human=25, melodic=6)
kit(TY, "Log Drum Heavy", ["Piano Kick", "808 Snare Tight", "Piano Clap", "Piano Shaker", "Piano Open Hat", "Log Drum Short", "Piano Woodblock", "Cabasa"], char=7, amount=40, glue=40, clip=40, vsize=50, human=15, melodic=6, levels=[0, 0, 0, 0, 0, 2, 0, 0])
kit(TY, "Pop Piano", ["Pop Kick", "Pop Snare", "Piano Clap", "Piano Hat", "Piano Open Hat", "Amapiano Log Drum", "Glass Rim", "Splash"], char=7, amount=30, glue=35, vsize=55, human=12, melodic=6)
kit(TY, "Sunset Piano", ["Piano Kick", "808 Snare Tight", "Heartbreak Clap", "Piano Shaker", "Piano Open Hat", "Amapiano Log Drum", "FM Bell", "Shaker Soft"], char=1, amount=30, glue=25, vsize=75, human=20, melodic=6)
kit(TY, "Gqom Night", ["Afro Kick", "Industrial Snare", "Piano Clap", "Piano Hat", "Piano Open Hat", "Log Drum Short", "Piano Woodblock", "Timbale"], char=7, amount=45, glue=40, clip=40, vsize=45, human=12, melodic=6)

ARTIST_TABS = ARTIST_TABS + (MB, PC, PS, DR, KL, TC, KT, BB, BN, TY)

# every kit again through the other machines, so any genre can sound vintage or modern
MACHINES = [("SP-1200", 3, 80), ("MPC60", 2, 80), ("Cassette", 5, 80), ("Vinyl", 6, 80), ("Modern", 7, 60), ("LinnDrum", 4, 70)]
for cat, name, vals in list(STRIKE):
    if cat in ("Melodic",) + ARTIST_TABS: continue
    for mname, mchar, mamt in MACHINES:
        if cat in ("Vintage",) and mname in ("Modern",): continue
        if cat in ("Trap", "Electronic", "Techno") and mname in ("LinnDrum",): continue
        v = dict(vals); v["character"] = mchar; v["amount"] = mamt
        STRIKE.append((f"{cat} x {mname}", f"{name} ({mname})", v))

# kit levels are measured by tools/strike_level.py; sounds are already level-matched in the library
STRIKE_SOUND_LEVEL = {}
try:
    from strike_levels import STRIKE_SOUND_LEVEL
except ImportError:
    pass
# apply the measured sound levels inside the kits too, and keep only parameter values (drop the sound name tag)
for _c, _n, _v in STRIKE:
    for i in range(1, 17):
        sname = _v.pop(f"p{i}sound")
        _v[f"p{i}level"] = round(_v.get(f"p{i}level", 0.0) + STRIKE_SOUND_LEVEL.get(sname, 0.0), 1)

def write_sounds(path):
    """strike/Sounds.inc: the per-pad library the editor's browser loads from."""
    keys = ["model", "tune", "decay", "pitch", "pdecay", "tone", "snap", "ndecay", "color", "drive", "click", "dust", "level", "pan", "vel", "send"]
    defaults = dict(model=0, tune=0, decay=400, pitch=12, pdecay=30, tone=50, snap=30, ndecay=120, color=30, drive=10, click=30, dust=0, level=0, pan=0, vel=70, send=0)
    with open(path, "w") as f:
        f.write("// Generated by tools/strike_presets.py: the LGN Strike sound library.\n")
        f.write("struct StrikeSound { const char* category; const char* name; float v[16]; };\nconstexpr int kStrikeSoundKeys = 16;\n")
        f.write("inline const std::vector<StrikeSound>& strikeSounds() {\n    static const std::vector<StrikeSound> s = {\n")
        for c, n, d in SOUNDS:
            vals = dict(defaults); vals.update(d); vals["level"] = round(vals["level"] + STRIKE_SOUND_LEVEL.get(n, 0.0), 1)
            f.write(f'        {{ "{c}", "{n}", {{ ' + ", ".join(f"{float(vals[k])}f" for k in keys) + " } },\n")
        f.write("    };\n    return s;\n}\n")
        f.write('inline const char* const* strikeSoundKeys() { static const char* k[16] = { ' + ", ".join(f'"{k}"' for k in keys) + " }; return k; }\n")
