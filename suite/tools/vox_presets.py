"""LGN Vox factory presets. Each preset names its cut; the index comes from vox/samples/sounds.json (written with the
pack), so re-cutting the pack keeps every preset on the same recording."""
import json, os

_here = os.path.dirname(os.path.abspath(__file__))
_names = [s["name"] for s in json.load(open(os.path.join(_here, "..", "vox", "samples", "sounds.json")))]

def v(cut, *bases, **kw):
    """A preset on the named cut: the shared shapes in order, then this preset's own values on top."""
    if cut not in _names: raise KeyError(f"LGN Vox preset names a cut that is not in the pack: {cut}")
    d = dict(sound=_names.index(cut) + 1)
    for b in bases: d.update(b)
    d.update(kw)
    return d

# common shapes
KEYS = dict(attack=4, decay=900, sustain=85, release=450, verb=18, vsize=45, vdecay=1.8)
PAD = dict(attack=380, decay=2000, sustain=100, release=1800, verb=35, vsize=70, vdecay=3.5, chorus=25)
HIT = dict(keytrack=0, gate=0, loop=0, attack=0, release=120)
CHOP = dict(gate=0, loop=0, attack=1, release=90)
DUST = dict(crush=28, tone=-35, chorus=15)
NAT = dict(engine=1)

VOX = [
    # ---------------------------------------------------------------- Soul Keys: sung notes played like keys
    ("Soul Keys", "Ana Keys", v("Ana C", KEYS)),
    ("Soul Keys", "Ana Soft Keys", v("Ana C Soft", KEYS, tone=-15)),
    ("Soul Keys", "Duuu Keys", v("Duuu", KEYS, chorus=12)),
    ("Soul Keys", "Laa Keys", v("Laa", KEYS, delay=12, ddiv=3)),
    ("Soul Keys", "Snippet Keys", v("Snippet Note 2", KEYS)),
    ("Soul Keys", "Long Note Keys", v("Long Note", KEYS, release=900)),
    ("Soul Keys", "Uuuhh Keys", v("Uuuhh", KEYS, chorus=20)),
    ("Soul Keys", "Aaahh Keys", v("Aaahh", KEYS, verb=28)),
    ("Soul Keys", "Natural Keys", v("Ana A", KEYS, **NAT)),
    ("Soul Keys", "Scale Keys", v("Scale Note 3", KEYS)),
    # ---------------------------------------------------------------- Choir Pads: rooms full of voices, held
    ("Choir Pads", "Church Pad", v("Church Choir 2", PAD)),
    ("Choir Pads", "Chapel Pad", v("Chapel Choir 1", PAD)),
    ("Choir Pads", "Prague Pad", v("Prague Choir 2", PAD, tone=-10)),
    ("Choir Pads", "Orthodox Pad", v("Orthodox Choir 1", PAD, octdown=35)),
    ("Choir Pads", "Women Choir Pad", v("Women Choir 2", PAD)),
    ("Choir Pads", "Sacrament Pad", v("Sacrament 1", PAD, vdecay=5)),
    ("Choir Pads", "Friends Pad", v("Friends Choir 1", PAD)),
    ("Choir Pads", "Octave Choir Pad", v("Choir Octave 2", PAD)),
    ("Choir Pads", "Judas Pad", v("So Long Judas 2", PAD)),
    # ---------------------------------------------------------------- Gospel Stacks: harmonies and chords
    ("Gospel Stacks", "Triad Stack", v("Triad Ah", attack=60, release=900, unison=2, detune=8, chorus=20, verb=22)),
    ("Gospel Stacks", "Fly Away", v("Fly Away Trio 1", attack=20, release=700, verb=20)),
    ("Gospel Stacks", "How Long Highs", v("How Long High 1", attack=40, release=800, unison=2, detune=6, verb=20)),
    ("Gospel Stacks", "How Long Mids", v("How Long Mid 1", attack=40, release=800, verb=20)),
    ("Gospel Stacks", "How Long Lows", v("How Long Low 1", attack=40, release=800, octdown=25, verb=18)),
    ("Gospel Stacks", "Harmony 80", v("Harmony 80b", attack=30, release=600, verb=18, tone=-8)),
    ("Gospel Stacks", "Angelic Chord", v("Angelic Chords 1", attack=80, release=1200, verb=30, chorus=15)),
    ("Gospel Stacks", "Cluster Choir", v("Cluster Choir", attack=200, release=1500, verb=30)),
    ("Gospel Stacks", "Sisters", v("Sisters 1", attack=20, release=700, verb=22)),
    ("Gospel Stacks", "Third Duo", v("Minor Third Duo", attack=10, release=500, unison=2, detune=10)),
    # ---------------------------------------------------------------- Angelic Air: high, airy, big room
    ("Angelic Air", "Air F", v("Air F", attack=150, release=2000, verb=45, vsize=80, vdecay=5, octup=20)),
    ("Angelic Air", "Air C#", v("Air C#", attack=150, release=2000, verb=45, vsize=80, vdecay=5)),
    ("Angelic Air", "Angel High", v("Angel High Note", attack=300, release=2500, verb=50, vsize=85, vdecay=6, chorus=20)),
    ("Angelic Air", "Opera Shine", v("Opera High", attack=60, release=1500, verb=40, vsize=75, delay=15, ddiv=5)),
    ("Angelic Air", "Air Unison", v("Air E", attack=200, release=2200, unison=3, detune=14, spread=90, verb=45, vsize=80)),
    ("Angelic Air", "Heaven Octaves", v("Air D#", attack=250, release=2500, octup=40, octdown=25, verb=50, vsize=85, vdecay=6)),
    ("Angelic Air", "Aaahh Halo", v("Aaahh", attack=400, release=2500, octup=30, verb=55, vsize=85, vdecay=7, chorus=25)),
    ("Angelic Air", "High Hum Air", v("High Hum", attack=150, release=1800, verb=45, vsize=80, delay=18, ddiv=6)),
    # ---------------------------------------------------------------- Boom Bap Chops: dusty sung phrases on the pads
    ("Boom Bap Chops", "Just Be Yourself", v("Just Be Yourself", CHOP, DUST)),
    ("Boom Bap Chops", "Bye Bye", v("Bye Bye", CHOP, DUST)),
    ("Boom Bap Chops", "My Life", v("My Life", CHOP, DUST)),
    ("Boom Bap Chops", "Oh No", v("Oh No", CHOP, DUST, ftype=2, cutoff=220)),
    ("Boom Bap Chops", "Better Not", v("Better Not", CHOP, DUST)),
    ("Boom Bap Chops", "Who Is Waiting", v("Who Is Waiting", CHOP, DUST, pitch=-2)),
    ("Boom Bap Chops", "Feeling", v("Feeling", CHOP, crush=20, tone=-25, drive=20)),
    ("Boom Bap Chops", "You And Me", v("You And Me", CHOP, crush=22, tone=-30)),
    ("Boom Bap Chops", "Doodle Flip", v("Doodle 5", CHOP, DUST, pitch=-3)),
    ("Boom Bap Chops", "Dry Chop", v("Dry Chops 2", CHOP, crush=15, tone=-20)),
    # ---------------------------------------------------------------- Soul Phrases: clean lines, warm room
    ("Soul Phrases", "Questions Inside", v("Questions Inside", gate=0, loop=0, release=300, verb=20, tone=-5)),
    ("Soul Phrases", "Bravest Decisions", v("Bravest Decisions", gate=0, loop=0, release=300, verb=20)),
    ("Soul Phrases", "Flowers", v("Flowers", gate=0, loop=0, release=300, verb=22)),
    ("Soul Phrases", "Waiting For Miracle", v("Waiting For Miracle", gate=0, loop=0, release=300, verb=22, delay=10)),
    ("Soul Phrases", "Ecstasy", v("Ecstasy 1", gate=0, loop=0, release=300, verb=18)),
    ("Soul Phrases", "Take Me Away", v("Take Me Away", gate=0, loop=0, release=300, verb=18)),
    ("Soul Phrases", "Let It Go", v("Let It Go Outro 1", gate=0, loop=0, release=300, verb=18)),
    ("Soul Phrases", "Riff", v("Riff 1", gate=0, loop=0, release=300, verb=20)),
    ("Soul Phrases", "Melody", v("Melody 1", gate=0, loop=0, release=300, verb=22)),
    ("Soul Phrases", "Pretty Vocalizing", v("Pretty Vocalizing", gate=0, loop=0, release=300, verb=24)),
    # ---------------------------------------------------------------- Adlib Hits: one per pad, plays as recorded
    ("Adlib Hits", "Ah Yeah", v("Ah Yeah", HIT)),
    ("Adlib Hits", "Yeah-Uh", v("Yeah-Uh", HIT)),
    ("Adlib Hits", "Hey Low", v("Hey Low", HIT)),
    ("Adlib Hits", "Brrt", v("Brrt", HIT)),
    ("Adlib Hits", "Wah", v("Wah", HIT)),
    ("Adlib Hits", "Yuhhh", v("Yuhhh", HIT)),
    ("Adlib Hits", "Ayy", v("Ayy", HIT)),
    ("Adlib Hits", "Damn", v("Damn", HIT)),
    ("Adlib Hits", "Let's Go", v("Let's Go", HIT)),
    ("Adlib Hits", "Hold Up", v("Hold Up", HIT)),
    # ---------------------------------------------------------------- Hype Shouts: big, driven, echoed
    ("Hype Shouts", "Hey Huge", v("Hey Huge", HIT, drive=25, verb=20)),
    ("Hype Shouts", "Big Hey Crowd", v("Big Hey Crowd", HIT, drive=20, verb=25)),
    ("Hype Shouts", "Hey Men", v("Hey Men", HIT, delay=25, ddiv=3, dfeed=30)),
    ("Hype Shouts", "Yeah Crowd", v("Yeah Crowd 2a", HIT, verb=20)),
    ("Hype Shouts", "Are You Ready", v("Are You Ready", HIT, delay=30, ddiv=5, dfeed=40, verb=20)),
    ("Hype Shouts", "Make Some Noise", v("Make Some Noise", HIT, drive=30, delay=20, ddiv=3)),
    ("Hype Shouts", "Woohoo", v("Woohoo", HIT, verb=25)),
    ("Hype Shouts", "OH YEAH", v("OH YEAH", HIT, drive=20, delay=25, ddiv=5, dfeed=35)),
    ("Hype Shouts", "One More Time", v("One More Time", HIT, delay=30, ddiv=3, dfeed=45)),
    # ---------------------------------------------------------------- Hums & Lullabies
    ("Hums", "Girlfriend Hum", v("Girlfriend Hum 1", gate=0, loop=0, release=500, verb=25)),
    ("Hums", "Folk Hum", v("Folk Hum 1", gate=0, loop=0, release=500, verb=22)),
    ("Hums", "Lullaby", v("Lullaby Hum 1", gate=0, loop=0, release=500, verb=30, tone=-10)),
    ("Hums", "Soft Hum", v("Soft Hum 1", gate=0, loop=0, release=500, verb=25)),
    ("Hums", "Hum Notes", v("Hum Notes", attack=20, release=600, verb=25)),
    ("Hums", "Two-Note Hum", v("Two-Note Hum", gate=0, loop=0, release=400, verb=22)),
    ("Hums", "Male Hum Keys", v("Male Hum", attack=20, release=600, verb=20)),
    ("Hums", "Mmh Pad", v("Mmh Proud 1", attack=200, release=1500, verb=35, chorus=20)),
    ("Hums", "Room Hum", v("Room Hum 1", gate=0, loop=0, release=600, verb=30)),
    # ---------------------------------------------------------------- Low Men: baritone and tenor
    ("Low Men", "Baritone Ah", v("Baritone D2", attack=40, release=900, verb=20)),
    ("Low Men", "Baritone Eb", v("Baritone Eb2", attack=40, release=900, verb=20, tone=-10)),
    ("Low Men", "Tenor A", v("Tenor A3", attack=30, release=800, verb=20)),
    ("Low Men", "Tenor B", v("Tenor B3", attack=30, release=800, verb=20)),
    ("Low Men", "Tenor High", v("Tenor Db4", attack=30, release=800, verb=22)),
    ("Low Men", "Deep Arh", v("Deep D Arh", attack=100, release=1500, verb=25, octdown=30)),
    ("Low Men", "Male Vowels", v("Low Male Ah", attack=30, release=700, verb=18)),
    ("Low Men", "Male Ahh", v("Male Ahh", attack=20, release=700, verb=18)),
    ("Low Men", "Monk Stack", v("Low Male Oh", attack=300, release=2000, unison=3, detune=10, octdown=30, verb=40, vsize=75)),
    # ---------------------------------------------------------------- Formant FX: Natural engine tricks
    ("Formant FX", "Tiny Voice", v("Ana E", **NAT, formant=6, attack=4, release=400, verb=15)),
    ("Formant FX", "Giant Voice", v("Ana E", **NAT, formant=-6, attack=4, release=500, verb=20)),
    ("Formant FX", "Slow Phrase", v("Just Be Yourself", **NAT, speed=55, gate=0, loop=0, release=400, verb=25)),
    ("Formant FX", "Double Time", v("Questions Inside", **NAT, speed=180, gate=0, loop=0, release=200)),
    ("Formant FX", "Deep Soul", v("Flowers", **NAT, formant=-3, pitch=-5, gate=0, loop=0, release=300, verb=20)),
    ("Formant FX", "Bright Soul", v("Flowers", **NAT, formant=3, pitch=3, gate=0, loop=0, release=300, verb=20)),
    ("Formant FX", "Choir Shift", v("Church Choir 2", **NAT, formant=-4, attack=300, release=2000, verb=35)),
    ("Formant FX", "Robot Hum", v("Hum", **NAT, formant=-8, crush=20, attack=10, release=400)),
    # ---------------------------------------------------------------- Lo-Fi Dust: crushed and warm
    ("Lo-Fi Dust", "Dusty Ana", v("Ana G", KEYS, crush=35, tone=-40, chorus=25)),
    ("Lo-Fi Dust", "Tape Choir", v("Chapel Choir 2", PAD, crush=30, tone=-35)),
    ("Lo-Fi Dust", "Old Radio Hey", v("Hey (Sung)", CHOP, ftype=3, cutoff=1400, reso=30, crush=30)),
    ("Lo-Fi Dust", "Warm Doodle", v("Doodle 3", CHOP, crush=25, tone=-45, drive=15)),
    ("Lo-Fi Dust", "Dusty Scat", v("Scat Happy 2", CHOP, crush=30, tone=-35)),
    ("Lo-Fi Dust", "Vinyl Hum", v("Folk Hum 2", gate=0, loop=0, release=500, crush=30, tone=-40, chorus=30)),
    ("Lo-Fi Dust", "Crushed Triad", v("Triad Ah", attack=60, release=900, crush=40, tone=-30)),
    ("Lo-Fi Dust", "Muffled Riff", v("Riff 2", CHOP, ftype=1, cutoff=1800, reso=20, crush=20)),
    # ---------------------------------------------------------------- Reverse & Swells
    ("Reverse & Swells", "Reverse Aaahh", v("Aaahh", reverse=1, loop=0, gate=0, attack=5, release=300, verb=30)),
    ("Reverse & Swells", "Reverse Choir", v("Church Choir 1", reverse=1, loop=0, gate=0, release=400, verb=35)),
    ("Reverse & Swells", "Reverse Phrase", v("Bravest Decisions 2", reverse=1, loop=0, gate=0, release=300, verb=25)),
    ("Reverse & Swells", "Reverse Yeah", v("Oh Yeah", HIT, reverse=1, verb=30)),
    ("Reverse & Swells", "Swell Air", v("Air C#", attack=1500, release=2500, verb=45, vsize=80)),
    ("Reverse & Swells", "Swell Stack", v("How Long Mid 2", attack=1200, release=2000, verb=35)),
    ("Reverse & Swells", "Reverse Hum", v("Lullaby Hum 2", reverse=1, loop=0, gate=0, release=400, verb=30)),
    ("Reverse & Swells", "Swell Low Men", v("Baritone B2", attack=1400, release=2200, verb=35, octup=25)),
    # ---------------------------------------------------------------- Dark & Eerie
    ("Dark & Eerie", "Spooky Stack", v("Spooky Stack", attack=150, release=2000, verb=45, vsize=85, vdecay=6)),
    ("Dark & Eerie", "Low Chant", v("Low Chant 1", gate=0, loop=0, release=500, verb=35, tone=-20)),
    ("Dark & Eerie", "High Chant", v("High Chant", gate=0, loop=0, release=500, verb=35, delay=20, ddiv=6)),
    ("Dark & Eerie", "Haunted Choir", v("Orthodox Choir 2", PAD, pitch=-5, tone=-25)),
    ("Dark & Eerie", "Under Water", v("Ana D", KEYS, ftype=1, cutoff=600, reso=40)),
    ("Dark & Eerie", "Sargam Ghost", v("Sargam", gate=0, loop=0, release=500, reverse=1, verb=45)),
    ("Dark & Eerie", "Desert Night", v("Desert C#", attack=200, release=2000, verb=40, delay=18, ddiv=6, dfeed=50)),
    ("Dark & Eerie", "Giant Choir", v("Prague Choir 3", PAD, **NAT, formant=-6, pitch=-7)),
    # ---------------------------------------------------------------- Mono Leads: one voice, gliding
    ("Mono Leads", "Glide Ana", v("Ana A", voicemode=2, glide=120, attack=8, release=300, verb=18)),
    ("Mono Leads", "Glide Long Note", v("Long Note", voicemode=2, glide=180, attack=10, release=350, verb=20, **NAT)),
    ("Mono Leads", "Glide Tenor", v("Tenor A3", voicemode=2, glide=150, attack=20, release=400, verb=18)),
    ("Mono Leads", "Glide Air", v("Air E", voicemode=2, glide=200, attack=40, release=600, verb=35)),
    ("Mono Leads", "Glide Duuu", v("Duuu", voicemode=2, glide=100, attack=8, release=300, verb=18, chorus=15)),
    ("Mono Leads", "Mono Snippet", v("Snippet Note 1", voicemode=1, glide=60, attack=6, release=250, verb=15)),
    ("Mono Leads", "Glide Opera", v("Opera High", voicemode=2, glide=220, attack=30, release=500, verb=35, **NAT)),
    ("Mono Leads", "Glide Hum", v("Hum Notes", voicemode=2, glide=150, attack=10, release=400, verb=22)),
]
