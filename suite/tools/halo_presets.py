"""Factory presets for LGN Halo. Every preset lists every sound parameter, so switching presets never inherits one."""

BASE = dict(wave1=2, wave2=2, pw=50, oct2=2, semi2=0, detune2=7, mix2=50, sub=0, noise=0, unison=1, spread=35, drift=30,
            ftype=0, cutoff=2500, res=15, envamt=30, keytrack=50, velfilter=30, fdrive=20,
            fa=5, fd=600, fs=40, fr=500, aa=10, ad=400, **{"as": 85}, ar=600, velamp=50,
            lfoshape=0, lforate=4.5, lfodelay=400, vib=0, lfofilter=0, lfopwm=0, lfoamp=0,
            mode=0, glide=0, voices=12, chorus=1, drive=0, delaymix=0, delaydiv=2, delayfb=35, verbmix=15, verbsize=55, width=100, volume=0)


def h(**kw):
    d = dict(BASE)
    for k, v in kw.items():
        d['as' if k == 'sus' else k] = v
    return d

# shapes: 0 sine, 1 triangle, 2 saw, 3 pulse (continuous). oct2 index 2 = 0. unison index 0 = 1 voice.
# ftype: 0 LP24, 1 LP12, 2 HP, 3 BP. chorus: 0 off, 1 I, 2 II, 3 I+II. delaydiv: 0 1/16 1 1/8 2 1/8D 3 1/4 4 1/4D 5 1/2
HALO = [
    # ---- pads
    ("Pads", "Warm Analog Pad",       h(unison=1, cutoff=1400, res=10, envamt=20, fa=900, fd=1500, fs=60, aa=700, ad=1000, sus=90, ar=1600, chorus=2, verbmix=35, verbsize=70)),
    ("Pads", "Juno Strings Pad",      h(wave1=2, wave2=3, pw=40, lfopwm=40, lforate=0.8, unison=0, cutoff=3200, envamt=10, aa=500, ar=1400, chorus=2, verbmix=30)),
    ("Pads", "Velvet Pad",            h(wave1=1.6, wave2=2, mix2=40, unison=2, spread=30, cutoff=1100, res=12, envamt=15, fa=1500, aa=1200, sus=90, ar=2200, chorus=1, verbmix=40, verbsize=75)),
    ("Pads", "Soul Choir Pad",        h(wave1=2.4, wave2=1, mix2=35, unison=2, cutoff=1600, res=25, envamt=10, aa=600, ar=1800, vib=8, lfodelay=800, chorus=2, verbmix=40, verbsize=70)),
    ("Pads", "Dusty Tape Pad",        h(wave1=2, wave2=2, detune2=14, cutoff=900, res=8, envamt=10, aa=800, ar=1800, drift=80, drive=25, chorus=3, verbmix=30, width=80)),
    ("Pads", "Dream Pad",             h(wave1=0.8, wave2=2, mix2=45, unison=3, spread=50, cutoff=2200, envamt=25, fa=2500, fd=3000, fs=30, aa=1600, ar=3000, chorus=2, delaymix=20, delaydiv=4, verbmix=50, verbsize=90)),
    ("Pads", "Dark Cinematic Pad",    h(wave1=2, wave2=2, oct2=1, mix2=45, sub=40, unison=2, cutoff=600, res=20, envamt=25, fa=3000, aa=1800, ar=3000, chorus=1, verbmix=45, verbsize=85)),
    ("Pads", "Glass Pad",             h(wave1=3, wave2=0.5, pw=25, oct2=3, mix2=35, unison=2, cutoff=4500, res=30, envamt=-20, aa=600, ar=2000, lfopwm=30, lforate=0.5, chorus=2, verbmix=45)),
    ("Pads", "Supersaw Wash",         h(wave1=2, wave2=2, unison=3, spread=70, cutoff=5000, envamt=10, aa=900, ar=2500, chorus=3, verbmix=45, verbsize=80, volume=-2)),
    ("Pads", "Slow Sweep Pad",        h(unison=2, cutoff=500, res=35, envamt=0, lfofilter=45, lforate=0.12, lfodelay=0, lfoshape=1, aa=800, ar=2000, chorus=2, verbmix=35)),
    ("Pads", "Neo Soul Pad",          h(wave1=1.3, wave2=2, mix2=40, cutoff=1300, res=15, envamt=15, aa=350, ar=1200, chorus=2, verbmix=25, drift=45)),
    ("Pads", "Ambient Shimmer",       h(wave1=0.5, wave2=1, oct2=3, mix2=50, unison=2, cutoff=6000, envamt=0, aa=2500, ar=4000, lfoamp=15, lforate=6, chorus=3, delaymix=35, delaydiv=4, delayfb=55, verbmix=60, verbsize=95)),
    # ---- chords
    ("Chords", "Soul Chords",         h(wave1=2, wave2=3, pw=45, cutoff=1800, res=12, envamt=35, fd=800, fs=30, aa=8, ad=900, sus=60, ar=500, chorus=2, verbmix=20)),
    ("Chords", "Poly Keys",           h(wave1=1.5, wave2=2, mix2=30, cutoff=2200, envamt=40, fd=500, fs=20, aa=3, ad=1200, sus=30, ar=400, chorus=1, verbmix=20)),
    ("Chords", "Prophet Chords",      h(wave1=2, wave2=3, pw=35, detune2=9, cutoff=1500, res=28, envamt=45, fd=700, fs=35, aa=5, ad=800, sus=70, ar=450, chorus=0, verbmix=18, drift=40)),
    ("Chords", "Lo-Fi Chords",        h(wave1=1.2, wave2=2, cutoff=1100, res=10, envamt=25, fd=600, fs=30, aa=15, ad=900, sus=60, ar=600, drift=70, drive=25, chorus=3, verbmix=25, width=75)),
    ("Chords", "Boom Bap Chord Stack", h(wave1=2, wave2=2, detune2=12, cutoff=1300, res=15, envamt=30, aa=5, ad=600, sus=55, ar=350, drive=20, chorus=2, verbmix=15)),
    ("Chords", "Trap Chords",         h(wave1=2, wave2=3, unison=2, spread=40, cutoff=2600, res=10, envamt=20, aa=10, ar=700, chorus=2, delaymix=18, delaydiv=2, verbmix=30)),
    ("Chords", "Detuned Chords",      h(wave1=2, wave2=2, detune2=25, cutoff=2000, envamt=20, aa=10, ar=600, drift=60, chorus=1, verbmix=20)),
    ("Chords", "Wobble Chords",       h(wave1=2, unison=1, cutoff=900, res=30, envamt=10, lfofilter=40, lforate=4, lfodelay=0, aa=5, ar=400, chorus=1, verbmix=15)),
    ("Chords", "Gospel Synth Chords", h(wave1=2.5, wave2=1, oct2=3, mix2=30, cutoff=2400, res=10, envamt=20, aa=15, ar=700, vib=6, lfodelay=600, chorus=2, verbmix=30)),
    ("Chords", "Pluck Chords",        h(wave1=2, wave2=3, cutoff=700, res=25, envamt=70, fd=250, fs=0, fr=250, aa=2, ad=600, sus=0, ar=400, chorus=2, delaymix=15, delaydiv=2, verbmix=25)),
    # ---- stabs
    ("Stabs", "Synth Brass Stab",     h(wave1=2, wave2=2, detune2=10, cutoff=600, res=10, envamt=55, fa=60, fd=300, fs=40, aa=20, ad=300, sus=80, ar=200, chorus=1, verbmix=15)),
    ("Stabs", "Juno Stab",            h(wave1=2, wave2=3, pw=30, cutoff=900, res=20, envamt=60, fd=220, fs=10, aa=2, ad=350, sus=30, ar=180, chorus=2, verbmix=20)),
    ("Stabs", "House Organ Stab",     h(wave1=3, wave2=0, oct2=3, mix2=40, pw=50, cutoff=2600, res=10, envamt=20, aa=2, ad=300, sus=40, ar=150, chorus=1, verbmix=15)),
    ("Stabs", "Hard Saw Stab",        h(wave1=2, wave2=2, unison=2, spread=50, cutoff=1500, res=25, envamt=55, fd=200, fs=15, aa=1, ad=250, sus=20, ar=150, drive=35, chorus=0, verbmix=12)),
    ("Stabs", "Funk Brass",           h(wave1=2, wave2=2, oct2=1, mix2=30, cutoff=500, res=15, envamt=60, fa=40, fd=250, fs=45, aa=15, ad=250, sus=80, ar=150, vib=10, lfodelay=300, chorus=1, verbmix=15)),
    ("Stabs", "Rave Stab",            h(wave1=2, wave2=3, semi2=7, mix2=45, cutoff=1800, res=35, envamt=40, fd=180, fs=10, aa=1, ad=280, sus=10, ar=200, chorus=3, verbmix=25)),
    ("Stabs", "Detroit Stab",         h(wave1=2, wave2=2, semi2=-5, mix2=45, unison=1, cutoff=1300, res=20, envamt=45, fd=260, fs=15, aa=2, ad=300, sus=25, ar=250, chorus=2, delaymix=22, delaydiv=2, verbmix=25)),
    ("Stabs", "Short Pluck Stab",     h(wave1=2, cutoff=500, res=40, envamt=75, fd=150, fs=0, fr=150, aa=1, ad=220, sus=0, ar=150, chorus=1, verbmix=18)),
    # ---- string machines
    ("String Machine", "Solina Strings", h(wave1=2, wave2=2, oct2=3, mix2=40, detune2=5, cutoff=4500, res=5, envamt=0, aa=400, ar=1200, chorus=3, verbmix=30, volume=-1)),
    ("String Machine", "70s Ensemble", h(wave1=3, wave2=3, pw=20, oct2=3, mix2=35, lfopwm=50, lforate=0.7, cutoff=3500, envamt=0, aa=300, ar=1000, chorus=3, verbmix=25)),
    ("String Machine", "Disco Strings", h(wave1=2, wave2=2, unison=1, cutoff=3200, res=10, envamt=15, aa=150, ar=700, vib=8, lfodelay=400, chorus=2, verbmix=25)),
    ("String Machine", "Soft String Bed", h(wave1=2, wave2=1, mix2=40, cutoff=1800, envamt=0, aa=900, ar=1800, chorus=3, verbmix=35)),
    ("String Machine", "Low Strings Swell", h(wave1=2, wave2=2, oct2=1, mix2=45, cutoff=900, res=10, envamt=35, fa=1500, aa=1200, ar=1500, chorus=2, verbmix=30)),
    # ---- lo-fi
    ("Lo-Fi", "Warbly Keys",          h(wave1=1, wave2=2, mix2=25, cutoff=1500, envamt=30, fd=500, fs=20, aa=5, ad=1200, sus=30, ar=500, drift=90, vib=6, lforate=0.6, lfodelay=0, drive=20, chorus=3, verbmix=25, width=70)),
    ("Lo-Fi", "Cassette Pad",         h(wave1=1.5, wave2=2, cutoff=900, envamt=10, aa=900, ar=1800, drift=100, vib=5, lforate=0.5, lfodelay=0, drive=30, chorus=3, verbmix=30, width=70)),
    ("Lo-Fi", "Dusty Bell Chords",    h(wave1=0, wave2=1, oct2=3, mix2=45, cutoff=3000, envamt=10, aa=2, ad=1500, sus=0, ar=900, drift=60, drive=15, chorus=2, verbmix=35)),
    ("Lo-Fi", "Sleepy Saw",           h(wave1=2, cutoff=700, res=10, envamt=15, aa=60, ar=900, drift=70, drive=20, chorus=3, verbmix=30)),
    ("Lo-Fi", "Bedroom Keys",         h(wave1=1.3, wave2=0, oct2=3, mix2=20, cutoff=1300, envamt=25, aa=3, ad=1000, sus=35, ar=600, drift=50, chorus=2, verbmix=30)),
    ("Lo-Fi", "Vinyl Choir",          h(wave1=2.2, wave2=1, mix2=40, noise=6, cutoff=1200, res=30, envamt=0, lfofilter=10, lforate=0.3, lfodelay=0, aa=700, ar=1600, drift=60, chorus=2, verbmix=40, width=80)),
    # ---- bells and plucks
    ("Bells", "Synth Bell",           h(wave1=0, wave2=1, oct2=4, mix2=40, semi2=0, cutoff=6000, envamt=0, aa=1, ad=1800, sus=0, ar=1500, chorus=1, verbmix=35)),
    ("Bells", "Glass Bell",           h(wave1=0, wave2=0, semi2=7, oct2=3, mix2=35, cutoff=8000, aa=1, ad=2500, sus=0, ar=2000, chorus=2, delaymix=20, delaydiv=4, verbmix=40)),
    ("Bells", "Music Box Synth",      h(wave1=1, wave2=0, oct2=4, mix2=30, cutoff=5000, aa=1, ad=900, sus=0, ar=700, chorus=1, verbmix=35)),
    ("Bells", "Pluck",                h(wave1=2, cutoff=600, res=30, envamt=70, fd=200, fs=0, fr=200, aa=1, ad=400, sus=0, ar=300, chorus=1, verbmix=20)),
    ("Bells", "Arp Pluck",            h(wave1=3, pw=30, cutoff=900, res=35, envamt=60, fd=180, fs=0, aa=1, ad=300, sus=0, ar=200, chorus=2, delaymix=25, delaydiv=2, verbmix=25)),
    ("Bells", "Marimba Synth",        h(wave1=0, wave2=1, oct2=4, semi2=0, mix2=20, cutoff=2500, envamt=0, aa=1, ad=450, sus=0, ar=350, chorus=0, verbmix=20)),
    # ---- leads
    ("Leads", "Soft Saw Lead",        h(mode=2, glide=60, wave1=2, wave2=2, cutoff=2600, res=15, envamt=25, aa=5, ar=300, vib=12, lfodelay=400, chorus=1, delaymix=15, delaydiv=2, verbmix=20)),
    ("Leads", "Square Lead",          h(mode=2, glide=50, wave1=3, wave2=3, oct2=1, mix2=30, cutoff=3000, envamt=20, aa=3, ar=250, vib=15, lfodelay=300, chorus=0, verbmix=15)),
    ("Leads", "G-Funk Whistle",       h(mode=2, glide=90, wave1=0, wave2=1, mix2=25, cutoff=5000, envamt=0, aa=15, ar=300, vib=30, lforate=5.5, lfodelay=200, chorus=1, delaymix=15, verbmix=20)),
    ("Leads", "Mono Synth Bass",      h(mode=1, glide=30, wave1=2, wave2=3, oct2=1, mix2=40, sub=40, cutoff=500, res=25, envamt=50, fd=300, fs=20, aa=1, ad=400, sus=70, ar=150, chorus=0, verbmix=0, width=30)),
]

HALO += [
    # ---- top-ups
    ("String Machine", "Polysix Strings",  h(wave1=2, wave2=2, detune2=10, cutoff=2800, envamt=0, aa=350, ar=1300, chorus=3, verbmix=30)),
    ("String Machine", "Dark Ensemble",    h(wave1=2, wave2=3, pw=30, oct2=2, mix2=40, cutoff=1400, envamt=0, aa=500, ar=1500, chorus=3, verbmix=35)),
    ("String Machine", "Bright Strings 80s", h(wave1=2, wave2=2, oct2=3, mix2=35, cutoff=6000, envamt=0, aa=250, ar=900, chorus=2, verbmix=25)),
    ("Lo-Fi", "Lo-Fi Lead",                h(mode=2, glide=60, wave1=1, cutoff=1500, envamt=10, aa=20, ar=400, drift=90, vib=8, lforate=5, lfodelay=200, drive=20, chorus=3, verbmix=25)),
    ("Lo-Fi", "Tape Stop Pad",             h(wave1=2, wave2=1, cutoff=800, aa=600, ar=1500, drift=100, vib=10, lforate=0.3, lfodelay=0, drive=25, chorus=3, verbmix=30, width=70)),
    ("Bells", "Trap Bell",                 h(wave1=0, wave2=0, semi2=12, oct2=3, mix2=35, cutoff=6000, envamt=0, aa=1, ad=900, sus=0, ar=900, chorus=1, delaymix=20, delaydiv=2, verbmix=30)),
    ("Bells", "Pluggnb Pluck",             h(wave1=1, wave2=2, mix2=30, cutoff=1500, res=20, envamt=50, fd=300, fs=0, fr=300, aa=1, ad=500, sus=0, ar=500, chorus=2, delaymix=20, delaydiv=2, verbmix=35)),
    ("Leads", "Trap Lead",                 h(mode=2, glide=40, wave1=2, wave2=3, cutoff=3000, res=15, envamt=10, aa=5, ar=300, vib=10, lfodelay=300, chorus=1, delaymix=15, delaydiv=1, verbmix=20)),
    ("Leads", "Moog-ish Lead",             h(mode=2, glide=70, wave1=2, wave2=2, oct2=1, mix2=40, cutoff=1500, res=30, envamt=40, fd=400, fs=50, aa=5, ar=250, drive=20, chorus=0, verbmix=12)),
    ("Leads", "Sine Lead",                 h(mode=2, glide=80, wave1=0, cutoff=8000, envamt=0, aa=10, ar=400, vib=12, lfodelay=400, chorus=1, delaymix=15, verbmix=25)),
    ("Leads", "Rage Lead",                 h(mode=2, glide=20, wave1=2, wave2=2, unison=3, spread=60, cutoff=4500, res=10, aa=1, ar=250, drive=40, chorus=0, verbmix=15, volume=-3)),
    # ---- bass
    ("Bass", "Analog Bass",                h(mode=1, glide=20, wave1=2, wave2=3, oct2=1, mix2=40, cutoff=600, res=20, envamt=45, fd=250, fs=20, aa=1, ad=300, sus=80, ar=120, chorus=0, verbmix=0, width=0)),
    ("Bass", "Sub Sine Bass",              h(mode=1, glide=30, wave1=0, cutoff=2000, envamt=0, aa=2, ar=150, chorus=0, verbmix=0, width=0)),
    ("Bass", "Funk Synth Bass",            h(mode=1, glide=15, wave1=3, pw=35, cutoff=500, res=35, envamt=60, fd=180, fs=10, aa=1, ad=250, sus=60, ar=100, chorus=0, verbmix=0, width=0)),
    ("Bass", "G-Funk Bass",                h(mode=1, glide=60, wave1=1, wave2=0, mix2=40, cutoff=900, res=15, envamt=20, aa=2, ar=150, chorus=0, verbmix=0, width=0)),
    ("Bass", "Reese",                      h(mode=1, glide=20, wave1=2, wave2=2, detune2=20, cutoff=900, res=10, envamt=10, aa=2, ar=200, drive=20, chorus=0, verbmix=0, width=60)),
    ("Bass", "Acid Bass",                  h(mode=1, glide=40, wave1=2, cutoff=350, res=70, envamt=70, fd=200, fs=0, aa=1, ad=250, sus=70, ar=100, drive=30, chorus=0, verbmix=0, width=0)),
    ("Bass", "Pluck Bass",                 h(mode=1, wave1=2, wave2=3, oct2=1, mix2=30, cutoff=400, res=20, envamt=60, fd=150, fs=0, aa=1, ad=300, sus=0, ar=120, chorus=0, verbmix=0, width=0)),
    ("Bass", "Soft Round Bass",            h(mode=1, glide=25, wave1=1, cutoff=700, res=5, envamt=15, aa=4, ar=180, chorus=0, verbmix=0, width=0)),
    # ---- keys
    ("Keys", "Synth Rhodes",               h(wave1=0, wave2=1, oct2=3, mix2=25, cutoff=2500, envamt=25, fd=900, fs=20, aa=2, ad=1500, sus=25, ar=500, lfoamp=15, lforate=4.5, lfodelay=0, chorus=2, verbmix=20)),
    ("Keys", "DX-ish EP",                  h(wave1=0, wave2=0, semi2=12, oct2=3, mix2=30, cutoff=5000, envamt=0, aa=1, ad=1200, sus=20, ar=500, chorus=2, verbmix=20)),
    ("Keys", "Clav Synth",                 h(wave1=3, pw=20, cutoff=2000, res=25, envamt=50, fd=200, fs=10, aa=1, ad=300, sus=20, ar=100, chorus=0, verbmix=10)),
    ("Keys", "Organ Synth",                h(wave1=3, wave2=0, oct2=3, mix2=40, pw=50, cutoff=3500, envamt=0, aa=3, ar=120, lfoamp=10, lforate=6, lfodelay=0, chorus=1, verbmix=20)),
    ("Keys", "Soft Synth Piano",           h(wave1=1, wave2=2, mix2=20, cutoff=1800, envamt=40, fd=700, fs=10, aa=2, ad=1500, sus=10, ar=500, chorus=1, verbmix=25)),
    ("Keys", "Lo-Fi EP",                   h(wave1=0, wave2=1, oct2=3, mix2=25, cutoff=1500, envamt=20, aa=3, ad=1300, sus=25, ar=500, drift=80, drive=20, chorus=3, verbmix=25, width=70)),
    ("Keys", "Glass Keys",                 h(wave1=3, pw=15, wave2=0, oct2=3, mix2=40, cutoff=4500, res=20, envamt=20, aa=1, ad=1000, sus=30, ar=600, chorus=2, verbmix=30)),
    ("Keys", "Wurli Synth",                h(wave1=3, pw=40, wave2=1, mix2=40, cutoff=1600, res=10, envamt=30, aa=2, ad=900, sus=40, ar=300, lfoamp=25, lforate=5.5, lfodelay=0, chorus=1, verbmix=15)),
    # ---- arps & sequences
    ("Arps & Motion", "Arp Saw",           h(wave1=2, cutoff=1200, res=30, envamt=50, fd=180, fs=10, aa=1, ad=250, sus=10, ar=150, chorus=1, delaymix=25, delaydiv=2, verbmix=20)),
    ("Arps & Motion", "Arp Square",        h(wave1=3, pw=35, cutoff=1500, res=25, envamt=45, fd=200, fs=10, aa=1, ad=250, sus=10, ar=150, chorus=1, delaymix=25, delaydiv=1, verbmix=20)),
    ("Arps & Motion", "Wobble Bass Pad",   h(wave1=2, wave2=2, oct2=1, cutoff=600, res=35, lfofilter=50, lforate=2, lfodelay=0, aa=50, ar=600, chorus=1, verbmix=20)),
    ("Arps & Motion", "PWM Shimmer",       h(wave1=3, wave2=3, pw=30, lfopwm=60, lforate=3, lfodelay=0, cutoff=3000, aa=200, ar=1200, chorus=2, verbmix=35)),
    ("Arps & Motion", "Tremolo Pad",       h(wave1=2, wave2=1, cutoff=1800, aa=300, ar=1200, lfoamp=50, lforate=6, lfodelay=0, chorus=2, verbmix=30)),
    ("Arps & Motion", "Filter Sweep Chords", h(wave1=2, wave2=3, cutoff=500, res=40, lfofilter=55, lforate=0.25, lfodelay=0, lfoshape=1, aa=20, ar=600, chorus=2, verbmix=25)),
    ("Arps & Motion", "Echo Pluck",        h(wave1=2, cutoff=900, res=25, envamt=60, fd=200, fs=0, fr=200, aa=1, ad=300, sus=0, ar=300, delaymix=35, delaydiv=2, delayfb=55, verbmix=25)),
    ("Arps & Motion", "Random Filter Keys", h(wave1=2, wave2=2, cutoff=1200, res=35, lfofilter=40, lforate=6, lfodelay=0, lfoshape=4, aa=2, ar=300, chorus=1, verbmix=20)),
]

# per-preset level offsets measured by tools/sampler_level.py <build> halo
try:
    from sampler_volume import VOLUME as _V
except ImportError:
    _V = {}
_off = _V.get('halo', {})
HALO = [(c, n, dict(d, volume=round(max(-30.0, min(12.0, d['volume'] + _off.get(f"{c}/{n}", 0.0))), 1))) for c, n, d in HALO]
