"""Factory presets for LGN's sampled instruments (Strings, Woodwinds, Mallets, Bass). Used by presets.py."""


def sp(player, art=0, octave=2, attack=0, release=900, legato=0, glide=90, scoop=0, fall=0, vib=0, trem=0, tremrate=5.5,
       drive=0, room=0, hum=30, vel=60, tone=50, width=100, tune=0, vol=0, char1=50, char2=30):
    return dict(volume=vol, player=player, art=art, octave=octave, attack=attack, release=release, legato=legato, glide=glide,
                scoop=scoop, fall=fall, vibrato=vib, tremolo=trem, tremrate=tremrate, drive=drive, room=room, humanize=hum,
                velocity=vel, tone=tone, width=width, tune=tune, char1=char1, char2=char2)


KEEP = ["fold", "keyswitch", "modwheel"]

# players: 0 Violins, 1 Violas, 2 Cellos, 3 Double Bass, 4 Solo Violin, 5 Harp, 6 Full Strings, 7 Soul Strings,
#          8 Octave Violins, 9 Low Strings, 10 Strings & Harp, 11 Chamber
# articulations: 0 Sustain, 1 Tremolo, 2 Spiccato, 3 Pizzicato. octave index 2 = 0
STRINGS = [
    ("Soul", "Philly Soul Strings",      sp(7, 0, attack=60, release=1300, room=30, tone=55, hum=40)),
    ("Soul", "Sample Flip Strings",      sp(7, 0, attack=30, release=1100, room=20, tone=35, drive=25, width=80)),
    ("Soul", "Soul String Stabs",        sp(7, 2, room=25, tone=55)),
    ("Soul", "Octave Violin Hook",       sp(8, 0, attack=40, release=1000, room=25, tone=55)),
    ("Soul", "Dusty Pizzicato",          sp(7, 3, release=300, room=20, tone=35, drive=20)),
    ("Boom Bap", "Dark Cello Loop",      sp(2, 0, attack=50, release=1200, tone=35, room=20, drive=15)),
    ("Boom Bap", "Chopped Spiccato",     sp(6, 2, tone=40, drive=30, room=15, width=80)),
    ("Boom Bap", "Pizz Bounce",          sp(9, 3, release=250, tone=45, room=15)),
    ("Boom Bap", "Tremolo Tension",      sp(9, 1, attack=80, release=1400, room=30, tone=40)),
    ("Boom Bap", "Gritty Violins",       sp(0, 0, attack=40, release=900, tone=30, drive=45, width=70)),
    ("Cinematic", "Full Orchestra Pad",  sp(6, 0, attack=220, release=2400, room=55, hum=40)),
    ("Cinematic", "Epic Low Strings",    sp(9, 0, attack=120, release=2000, room=45, tone=45)),
    ("Cinematic", "Tremolo Rise",        sp(6, 1, attack=400, release=2200, room=55)),
    ("Cinematic", "Big Stabs",           sp(6, 2, room=45, tone=60)),
    ("Cinematic", "Strings & Harp",      sp(10, 0, attack=90, release=1800, room=50)),
    ("Solo", "Solo Violin Lead",         sp(4, 0, legato=1, glide=80, release=700, room=30, vib=20)),
    ("Solo", "Expressive Cello",         sp(2, 0, legato=1, glide=110, release=900, room=30, vib=25, tone=45)),
    ("Solo", "Upright Bowed Bass",       sp(3, 0, legato=1, glide=90, release=600, room=15, tone=45)),
    ("Solo", "Harp Plucks",              sp(5, 3, release=1800, room=40)),
    ("Solo", "Harp Glissando Bed",       sp(5, 3, release=3000, room=60, hum=40, width=100)),
    ("Solo", "Chamber Trio",             sp(11, 0, attack=60, release=1200, room=35)),
]

# players: 0 Flute, 1 Piccolo, 2 Clarinet, 3 Oboe, 4 Bassoon, 5 Recorder, 6 Ocarina, 7 Harmonica, 8 Doubled Flutes,
#          9 Flute & Clarinet, 10 Woodwind Section, 11 Low Reeds
# articulations: 0 Sustain, 1 Vibrato, 2 Staccato
WOODWINDS = [
    ("Soul", "Soul Flute",                sp(0, 1, legato=1, glide=70, release=600, room=30, tone=50)),
    ("Soul", "Doubled Soul Flutes",       sp(8, 1, release=800, room=35, tone=45)),
    ("Soul", "Dusty Flute Sample",        sp(0, 1, release=700, room=20, tone=30, drive=30, width=70)),
    ("Soul", "Flute & Clarinet Hook",     sp(9, 0, attack=20, release=800, room=30, vol=2)),
    ("Drill", "Drill Flute",              sp(0, 1, legato=1, glide=60, release=500, room=25, tone=55)),
    ("Drill", "Dark Drill Flute",         sp(0, 0, legato=1, glide=80, release=600, room=35, tone=38, vol=4)),
    ("Drill", "Piccolo Melody",           sp(1, 0, legato=1, glide=50, release=400, room=30)),
    ("Drill", "Flute Stabs",              sp(0, 2, room=25, tone=55)),
    ("Boom Bap", "Jazz Clarinet",         sp(2, 0, legato=1, glide=90, release=600, room=25, scoop=20)),
    ("Boom Bap", "Late Night Oboe",       sp(3, 1, legato=1, glide=80, release=700, room=30, tone=45)),
    ("Boom Bap", "Bassoon Bass",          sp(4, 2, release=250, tone=40, room=10)),
    ("Boom Bap", "Blues Harmonica",       sp(7, 0, legato=1, glide=60, release=400, room=20, scoop=35, drive=20, tone=32)),
    ("Lo-Fi", "Recorder Melody",          sp(5, 0, release=500, room=30, tone=40, drive=15)),
    ("Lo-Fi", "Ocarina Dream",            sp(6, 0, legato=1, glide=90, release=900, room=55, tone=45)),
    ("Lo-Fi", "Warm Woodwind Pad",        sp(10, 0, attack=180, release=1600, room=50, tone=40)),
    ("Lo-Fi", "Low Reed Swell",           sp(11, 0, attack=250, release=1400, room=40, tone=40)),
    ("Orchestral", "Woodwind Section",    sp(10, 0, attack=40, release=1000, room=45)),
    ("Orchestral", "Section Staccato",    sp(10, 2, room=40)),
    ("Orchestral", "Expressive Oboe",     sp(3, 1, legato=1, glide=100, release=900, room=45, vib=20)),
    ("Orchestral", "Bassoon Line",        sp(4, 1, legato=1, glide=90, release=700, room=35)),
]

# players: 0 Vibraphone, 1 Soft Vibes, 2 Marimba, 3 Glockenspiel, 4 Xylophone, 5 Tubular Bells, 6 Kalimba,
#          7 Hand Chimes, 8 Music Box, 9 Celesta, 10 Vibes & Glock, 11 Lullaby
MALLETS = [
    ("Soul", "Motor Vibes",               sp(0, release=2500, trem=55, tremrate=5, room=30)),
    ("Soul", "Soft Jazz Vibes",           sp(1, release=2200, trem=30, tremrate=4, room=30, tone=45)),
    ("Soul", "Dusty Vibes",               sp(1, release=1800, trem=20, room=20, tone=30, drive=30, width=70)),
    ("Soul", "Dry Vibes",                 sp(0, release=400, room=10)),
    ("Lo-Fi", "Lo-Fi Kalimba",            sp(6, release=1500, room=25, tone=35, drive=20)),
    ("Lo-Fi", "Music Box Memories",       sp(8, release=3000, room=45, tone=45)),
    ("Lo-Fi", "Warped Music Box",         sp(8, release=2500, room=35, tone=30, drive=25, tune=-15, hum=60)),
    ("Lo-Fi", "Celesta Lullaby",          sp(11, release=3000, room=50)),
    ("Lo-Fi", "Soft Celesta",             sp(9, release=2200, room=35, tone=40)),
    ("Bright", "Glockenspiel Sparkle",    sp(3, release=2500, room=40)),
    ("Bright", "Vibes & Glock",           sp(10, release=2500, trem=25, room=35)),
    ("Bright", "Xylophone Bounce",        sp(4, release=800, room=20)),
    ("Bright", "Hand Chime Bed",          sp(7, release=4000, room=55)),
    ("Bright", "Celesta Hook",            sp(9, release=1500, room=30, tone=60)),
    ("Wood", "Marimba",                   sp(2, release=1200, room=25)),
    ("Wood", "Muted Marimba",             sp(2, release=200, room=10, tone=40)),
    ("Wood", "Marimba Drill Bounce",      sp(2, release=700, room=20, tone=55, drive=15)),
    ("Bells", "Tubular Bells",            sp(5, release=4000, room=45)),
    ("Bells", "Church Bells Dark",        sp(5, release=4500, room=65, tone=35, octave=1)),
    ("Bells", "Horror Music Box",         sp(8, release=4000, room=60, tone=35, tune=-30, octave=1)),
]

# players: 0 Finger Bass, 1 Pick Bass, 2 Upright Bass, 3 Bowed Bass, 4 Finger + Upright, 5 Octave Bass
# articulations: 0 Sustain, 1 Staccato
BASS = [
    ("Soul", "Soul Finger Bass",          sp(0, release=200, tone=32, room=5, width=30)),
    ("Soul", "Motown Bass",               sp(0, release=150, tone=28, drive=20, width=20)),
    ("Soul", "Warm Upright",              sp(2, release=250, tone=45, room=10, width=40)),
    ("Soul", "Fretless Slides",           sp(0, legato=1, glide=110, release=250, tone=32, width=30)),
    ("Boom Bap", "Dusty Jazz Bass",       sp(0, release=180, tone=22, drive=35, width=20)),
    ("Boom Bap", "Boom Bap Upright",      sp(2, release=200, tone=40, drive=20, width=30)),
    ("Boom Bap", "Short Thumpy Bass",     sp(0, 1, release=120, tone=35, drive=25, width=20)),
    ("Boom Bap", "Layered Bass",          sp(4, release=200, tone=40, width=40)),
    ("Funk", "Funk Finger",               sp(0, 1, release=120, tone=60, drive=15, width=30)),
    ("Funk", "Picked Bass",               sp(1, release=180, tone=55, width=30)),
    ("Funk", "Octave Funk",               sp(5, 1, release=120, tone=55, width=40)),
    ("Funk", "Gritty Pick",               sp(1, release=150, tone=50, drive=45, width=20)),
    ("Bowed", "Bowed Bass Line",          sp(3, legato=1, glide=90, release=500, room=20, tone=45)),
    ("Bowed", "Bowed Bass Spiccato",      sp(3, 1, release=250, room=20)),
    ("Bowed", "Dark Drone",               sp(3, attack=200, release=1500, room=40, tone=35)),
]

# players: 0 Grand Piano, 1 Upright Piano, 2 Old Upright, 3 Rhodes, 4 Wurlitzer, 5 Gospel Organ, 6 Jazz Organ,
#          7 Full Organ, 8 Soft Organ, 9 Pipe Organ, 10 Piano & Rhodes, 11 Rhodes Octaves
# char1 = bark (pickup), char2 = bell / key click, tremolo = suitcase tremolo or Leslie amount, tremrate = speed
KEYS = [
    ("Piano", "Grand Piano",              sp(0, release=350, room=25)),
    ("Piano", "Intimate Grand",           sp(0, release=300, room=15, tone=40, vel=75)),
    ("Piano", "Soul Upright",             sp(1, release=300, room=20, tone=45)),
    ("Piano", "Dusty Old Upright",        sp(2, release=250, room=20, tone=30, drive=30, width=70)),
    ("Piano", "Lo-Fi Piano",              sp(1, release=250, room=25, tone=25, drive=25, tune=-8, width=60)),
    ("Electric", "Suitcase Rhodes",       sp(3, release=300, char1=45, char2=30, trem=45, tremrate=4.5, room=20)),
    ("Electric", "Barking Rhodes",        sp(3, release=250, char1=85, char2=45, trem=0, drive=20, room=15)),
    ("Electric", "Neo Soul Rhodes",       sp(3, release=350, char1=35, char2=20, trem=30, tremrate=3.5, room=25, tone=40)),
    ("Electric", "Dusty Rhodes",          sp(3, release=300, char1=55, char2=25, trem=20, room=20, tone=30, drive=35, width=70)),
    ("Electric", "Bell Rhodes",           sp(3, release=400, char1=30, char2=85, trem=35, room=35)),
    ("Electric", "Wurlitzer",             sp(4, release=250, char1=50, char2=30, trem=0, room=15)),
    ("Electric", "Wurli Tremolo",         sp(4, release=250, char1=55, char2=30, trem=55, tremrate=5.5, room=20)),
    ("Electric", "Gritty Wurli",          sp(4, release=200, char1=90, char2=45, drive=40, room=10, tone=55)),
    ("Organ", "Gospel Organ",             sp(5, release=80, char2=40, trem=80, tremrate=5.5, drive=25, room=20)),
    ("Organ", "Church Fast Leslie",       sp(5, release=80, char2=35, trem=90, tremrate=8, drive=30, room=30)),
    ("Organ", "Jazz Organ",               sp(6, release=60, char2=50, trem=60, tremrate=5.5, drive=15, room=15)),
    ("Organ", "Full Organ Grit",          sp(7, release=80, char2=40, trem=75, tremrate=6, drive=55, room=15)),
    ("Organ", "Soft Ballad Organ",        sp(8, release=150, char2=15, trem=60, tremrate=5.5, room=30, tone=40, vol=3)),
    ("Organ", "Straight Organ",           sp(5, release=60, char2=30, trem=0, drive=10, room=10)),
    ("Organ", "Pipe Organ",               sp(9, release=1500, room=60)),
    ("Layers", "Piano & Rhodes",          sp(10, release=350, char1=40, trem=25, room=25)),
    ("Layers", "Rhodes Octaves",          sp(11, release=350, char1=40, char2=40, trem=35, room=30)),
]


import sampler_more
sampler_more.extend(sp, STRINGS, WOODWINDS, MALLETS, BASS, KEYS)

# per-preset level offsets measured by tools/sampler_level.py, so every preset plays at the same loudness
try:
    from sampler_volume import VOLUME
except ImportError:
    VOLUME = {}


def _levelled(plugin, lst):
    off = VOLUME.get(plugin, {})
    return [(c, n, dict(d, volume=round(max(-30.0, min(12.0, d['volume'] + off.get(f"{c}/{n}", 0.0))), 1))) for c, n, d in lst]


STRINGS = _levelled('strings', STRINGS)
WOODWINDS = _levelled('woodwinds', WOODWINDS)
MALLETS = _levelled('mallets', MALLETS)
BASS = _levelled('bass', BASS)
KEYS = _levelled('keys', KEYS)
