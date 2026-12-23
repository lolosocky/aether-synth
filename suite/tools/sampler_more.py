"""More presets for the sampled instruments: every one gets at least 10 categories of 8. Used by sampler_presets.py."""


def extend(sp, STRINGS, WOODWINDS, MALLETS, BASS, KEYS):
    def add(lst, cat, items):
        for name, v in items: lst.append((cat, name, v))

    # ------------------------------------------------------------------ Strings
    # players: 0 Violins 1 Violas 2 Cellos 3 Double Bass 4 Solo Violin 5 Harp 6 Full 7 Soul 8 Octave Violins 9 Low 10 Strings & Harp 11 Chamber
    # art: 0 Sustain 1 Tremolo 2 Spiccato 3 Pizzicato
    S = STRINGS
    add(S, "Soul", [("Al Green Strings", sp(7, 0, attack=80, release=1400, room=35, tone=50, hum=45)),
                    ("Soul Swell", sp(7, 0, attack=300, release=1600, room=35, tone=50)),
                    ("Motown Violins", sp(0, 0, attack=50, release=1000, room=30, tone=60))])
    add(S, "Boom Bap", [("Crate Strings", sp(6, 0, attack=40, release=1000, tone=30, drive=35, room=15, width=70)),
                        ("Viola Loop", sp(1, 0, attack=50, release=1000, tone=40, drive=20, room=20)),
                        ("Pizz Knock", sp(7, 3, release=200, tone=40, drive=25, room=10))])
    add(S, "Cinematic", [("Heroic Violins", sp(8, 0, attack=150, release=2000, room=50, tone=60)),
                         ("Dark Cello Section", sp(2, 0, attack=180, release=2200, room=50, tone=40)),
                         ("Suspense Tremolo", sp(9, 1, attack=200, release=2000, room=55, tone=40))])
    add(S, "Solo", [("Solo Viola", sp(1, 0, legato=1, glide=90, release=800, room=30, vib=20)),
                    ("Gypsy Violin", sp(4, 0, legato=1, glide=60, release=500, room=25, vib=35, scoop=20))])
    add(S, "Lo-Fi", [("Lo-Fi Strings Loop", sp(7, 0, attack=60, release=1200, room=25, tone=30, drive=20, tune=-10, width=60, hum=50)),
                     ("Warped Violins", sp(0, 0, attack=50, release=1100, room=25, tone=30, drive=15, tune=-20, width=60)),
                     ("Tape Cello", sp(2, 0, attack=60, release=1200, room=20, tone=28, drive=25, tune=-8)),
                     ("Sleepy Pizz", sp(7, 3, release=400, room=30, tone=30, drive=10, width=60)),
                     ("Dusty Harp", sp(5, 3, release=1500, room=30, tone=30, drive=20, width=60)),
                     ("Bedroom Quartet", sp(11, 0, attack=70, release=1200, room=20, tone=35, drive=15)),
                     ("Vinyl Tremolo", sp(6, 1, attack=100, release=1400, room=25, tone=30, drive=20, width=60)),
                     ("Faded Swell", sp(6, 0, attack=500, release=2000, room=35, tone=30, tune=-12))])
    add(S, "Trap & Drill", [("Drill Violin Lead", sp(4, 0, legato=1, glide=60, release=500, room=25, tone=55)),
                            ("Dark Trap Strings", sp(9, 0, attack=80, release=1500, room=35, tone=38)),
                            ("Drill Pizz Melody", sp(0, 3, release=300, room=25, tone=55)),
                            ("Trap Spiccato", sp(6, 2, room=25, tone=55)),
                            ("Menacing Cellos", sp(2, 0, attack=60, release=1300, room=30, tone=40, drive=15)),
                            ("Tremolo Dread", sp(9, 1, attack=60, release=1500, room=35, tone=38)),
                            ("Octave Violin Drill", sp(8, 0, attack=30, release=800, room=30, tone=58)),
                            ("Harp Trap Bed", sp(5, 3, release=2500, room=45, tone=50))])
    add(S, "Pizzicato", [("Classic Pizz", sp(6, 3, release=300, room=30)), ("Violin Pizz", sp(0, 3, release=250, room=25)),
                         ("Cello Pizz", sp(2, 3, release=350, room=25, tone=45)), ("Bass Pizz", sp(3, 3, release=400, room=20, tone=45)),
                         ("Chamber Pizz", sp(11, 3, release=300, room=30)), ("Octave Pizz", sp(8, 3, release=250, room=25)),
                         ("Soft Pizz", sp(7, 3, release=300, room=35, tone=40, vel=80)), ("Bright Pizz", sp(0, 3, release=200, room=20, tone=65))])
    add(S, "Pads & Swells", [("Slow Swell Pad", sp(6, 0, attack=800, release=2500, room=50)),
                             ("Warm Viola Pad", sp(1, 0, attack=400, release=2200, room=45, tone=45)),
                             ("Cello Drone", sp(2, 0, attack=600, release=3000, room=50, tone=40)),
                             ("Airy Violin Pad", sp(0, 0, attack=500, release=2500, room=55, tone=58)),
                             ("Low Strings Bed", sp(9, 0, attack=400, release=2500, room=45, tone=40)),
                             ("Soul Pad", sp(7, 0, attack=350, release=2200, room=40, tone=48)),
                             ("Shimmer Tremolo Pad", sp(6, 1, attack=700, release=2500, room=60, tone=55)),
                             ("Strings & Harp Bed", sp(10, 0, attack=300, release=2500, room=55))])
    add(S, "Stabs & Spiccato", [("Orchestra Hit", sp(6, 2, room=50, tone=60, drive=10)), ("Violin Spiccato", sp(0, 2, room=25)),
                                ("Cello Spiccato", sp(2, 2, room=25, tone=45)), ("Low Spiccato Chug", sp(9, 2, room=20, tone=40)),
                                ("Chamber Stabs", sp(11, 2, room=30)), ("Soul Stab Short", sp(7, 2, room=20, tone=55, release=200)),
                                ("Octave Stabs", sp(8, 2, room=30)), ("Gritty Stabs", sp(6, 2, room=15, tone=40, drive=40))])
    add(S, "Chamber & Quartet", [("String Quartet", sp(11, 0, attack=50, release=1100, room=30)),
                                 ("Quartet Tremolo", sp(11, 1, attack=60, release=1200, room=30)),
                                 ("Intimate Violins", sp(0, 0, attack=40, release=900, room=20, vel=75)),
                                 ("Viola & Cello", sp(1, 0, attack=60, release=1100, room=30, tone=45)),
                                 ("Baroque Chamber", sp(11, 0, attack=30, release=800, room=40, tone=55, vib=10)),
                                 ("Recital Hall", sp(11, 0, attack=60, release=1500, room=55)),
                                 ("Parlor Strings", sp(11, 0, attack=50, release=1000, room=25, tone=45)),
                                 ("Chamber Harp Duo", sp(10, 0, attack=60, release=1500, room=40))])

    # ------------------------------------------------------------------ Woodwinds
    # players: 0 Flute 1 Piccolo 2 Clarinet 3 Oboe 4 Bassoon 5 Recorder 6 Ocarina 7 Harmonica 8 Doubled Flutes 9 Flute & Clarinet
    #          10 Section 11 Low Reeds;  art: 0 Sustain 1 Vibrato 2 Staccato
    W = WOODWINDS
    add(W, "Soul", [("Smooth Soul Clarinet", sp(2, 1, legato=1, glide=80, release=700, room=30, tone=45)),
                    ("Soul Oboe", sp(3, 1, legato=1, glide=80, release=700, room=30, tone=45)),
                    ("Breathy Flute Pad", sp(8, 0, attack=150, release=1200, room=40, tone=45)),
                    ("Funky Flute Stabs", sp(0, 2, room=20, tone=55))])
    add(W, "Drill", [("Drill Recorder", sp(5, 0, legato=1, glide=60, release=500, room=30, tone=50)),
                     ("Drill Ocarina", sp(6, 0, legato=1, glide=60, release=600, room=35, tone=50)),
                     ("Drill Doubled Flutes", sp(8, 1, legato=1, glide=60, release=600, room=30, tone=55)),
                     ("Drill Clarinet", sp(2, 0, legato=1, glide=60, release=500, room=30, tone=50))])
    add(W, "Boom Bap", [("Dusty Clarinet Loop", sp(2, 0, release=600, room=20, tone=30, drive=30, width=70)),
                        ("Jazz Flute", sp(0, 1, legato=1, glide=70, release=500, room=20, tone=48, scoop=15)),
                        ("Crate Oboe", sp(3, 0, release=600, room=20, tone=32, drive=25, width=70)),
                        ("Harmonica Loop", sp(7, 0, release=400, room=15, tone=32, drive=25, width=60))])
    add(W, "Lo-Fi", [("Lo-Fi Flute", sp(0, 1, release=700, room=30, tone=30, drive=20, tune=-10, width=60)),
                     ("Sleepy Clarinet", sp(2, 0, release=800, room=35, tone=30, tune=-8)),
                     ("Tape Recorder", sp(5, 0, release=600, room=30, tone=28, drive=20, tune=-15)),
                     ("Dreamy Section", sp(10, 0, attack=250, release=1800, room=50, tone=35))])
    add(W, "Orchestral", [("Piccolo Flourish", sp(1, 2, room=40)), ("Clarinet Solo", sp(2, 1, legato=1, glide=90, release=800, room=45)),
                          ("Flute Solo", sp(0, 1, legato=1, glide=90, release=800, room=45, vib=15)),
                          ("Low Reeds Section", sp(11, 0, attack=60, release=1200, room=45))])
    add(W, "Trap", [("Trap Flute Hook", sp(0, 1, legato=1, glide=50, release=500, room=30, tone=55)),
                    ("Flute Trap Stabs", sp(0, 2, room=30, tone=60)),
                    ("Dark Ocarina", sp(6, 0, legato=1, glide=70, release=700, room=40, tone=38)),
                    ("Piccolo Trap", sp(1, 0, legato=1, glide=40, release=400, room=30, tone=55)),
                    ("Doubled Flute Melody", sp(8, 1, legato=1, glide=50, release=600, room=35)),
                    ("Melodic Clarinet", sp(2, 1, legato=1, glide=60, release=600, room=35, tone=52)),
                    ("Recorder Bounce", sp(5, 2, room=30, tone=55)),
                    ("Wide Flute Pad", sp(8, 0, attack=200, release=1500, room=50, width=100))])
    add(W, "Jazz", [("Cool Jazz Clarinet", sp(2, 1, legato=1, glide=90, release=600, room=25, scoop=25)),
                    ("Bebop Flute", sp(0, 0, legato=1, glide=40, release=400, room=20, tone=55)),
                    ("Smoky Oboe", sp(3, 0, legato=1, glide=90, release=600, room=25, tone=40, scoop=15)),
                    ("Blues Harp Wail", sp(7, 1, legato=1, glide=80, release=500, room=20, scoop=40, drive=25)),
                    ("Bassoon Walk", sp(4, 2, release=300, room=20, tone=45)),
                    ("Flute & Clarinet Unison", sp(9, 0, legato=1, glide=60, release=600, room=25)),
                    ("Late Night Reeds", sp(11, 1, release=900, room=30, tone=40)),
                    ("Jazz Club Flute", sp(0, 1, release=600, room=35, tone=45))])
    add(W, "World & Folk", [("Ocarina Village", sp(6, 0, legato=1, glide=60, release=700, room=40)),
                            ("Folk Recorder", sp(5, 0, release=500, room=35, tone=50)),
                            ("Country Harmonica", sp(7, 0, legato=1, glide=60, release=400, room=25, scoop=30)),
                            ("Pan Flute-ish", sp(0, 0, legato=1, glide=90, release=900, room=55, tone=42)),
                            ("Celtic Piccolo", sp(1, 1, legato=1, glide=50, release=500, room=40)),
                            ("Shepherd Flute", sp(0, 1, legato=1, glide=80, release=800, room=60, tone=40)),
                            ("Harmonica Chords", sp(7, 0, release=300, room=20)),
                            ("Ocarina Lullaby", sp(6, 0, release=1200, room=55, tone=42))])
    add(W, "Pads & Beds", [("Section Pad", sp(10, 0, attack=400, release=2200, room=55)),
                           ("Low Reed Drone", sp(11, 0, attack=500, release=2500, room=50, tone=38)),
                           ("Flute Choir", sp(8, 0, attack=300, release=2000, room=60, tone=45)),
                           ("Clarinet Bed", sp(2, 0, attack=300, release=1800, room=45, tone=40)),
                           ("Ocarina Air", sp(6, 0, attack=250, release=2000, room=60, tone=40)),
                           ("Bassoon Bed", sp(4, 0, attack=300, release=1800, room=45, tone=38)),
                           ("Oboe Swell", sp(3, 0, attack=400, release=1800, room=50)),
                           ("Mixed Winds Pad", sp(9, 0, attack=350, release=2000, room=55))])
    add(W, "Staccato & Stabs", [("Flute Staccato", sp(0, 2, room=25)), ("Clarinet Staccato", sp(2, 2, room=25)),
                                ("Oboe Staccato", sp(3, 2, room=25)), ("Bassoon Bounce", sp(4, 2, room=20, tone=45)),
                                ("Section Stabs", sp(10, 2, room=30, tone=55)), ("Low Reed Stabs", sp(11, 2, room=25, tone=42)),
                                ("Piccolo Pops", sp(1, 2, room=25)), ("Doubled Flute Stabs", sp(8, 2, room=30))])

    # ------------------------------------------------------------------ Mallets
    # players: 0 Vibraphone 1 Soft Vibes 2 Marimba 3 Glockenspiel 4 Xylophone 5 Tubular Bells 6 Kalimba 7 Hand Chimes 8 Music Box
    #          9 Celesta 10 Vibes & Glock 11 Lullaby
    M = MALLETS
    add(M, "Soul", [("Vibes Ballad", sp(1, release=2600, trem=40, tremrate=4, room=40, tone=45)),
                    ("Roy Ayers Vibes", sp(0, release=2200, trem=50, tremrate=5.5, room=25, tone=55)),
                    ("Soul Glock", sp(3, release=1800, room=30, tone=45)),
                    ("Warm Celesta", sp(9, release=2000, room=30, tone=42))])
    add(M, "Lo-Fi", [("Tape Vibes", sp(1, release=1800, trem=25, room=25, tone=30, drive=20, tune=-10, width=60)),
                     ("Lo-Fi Marimba", sp(2, release=900, room=20, tone=30, drive=20, width=60)),
                     ("Dusty Glock", sp(3, release=1500, room=25, tone=30, drive=25, width=60))])
    add(M, "Bright", [("Twinkle Glock", sp(3, release=3000, room=50, tone=60)), ("Bright Kalimba", sp(6, release=1200, room=25, tone=60)),
                      ("Sparkle Chimes", sp(7, release=3000, room=50, tone=60))])
    add(M, "Wood", [("Soft Marimba", sp(2, release=1500, room=35, tone=40, vel=80)), ("Xylophone Dry", sp(4, release=300, room=10)),
                    ("Kalimba Wood", sp(6, release=900, room=15, tone=45)), ("Marimba Hall", sp(2, release=1800, room=50)),
                    ("Xylo Cartoon", sp(4, release=600, room=25, tone=60))])
    add(M, "Bells", [("Wedding Bells", sp(5, release=4000, room=55, tone=55)), ("Hand Chime Church", sp(7, release=4000, room=65)),
                     ("Celesta Bells", sp(9, release=3000, room=50)), ("Glock Bells", sp(3, release=3500, room=55)),
                     ("Dark Tubular", sp(5, release=4500, room=60, tone=35))])
    add(M, "Trap & Drill", [("Trap Bell Melody", sp(3, release=2000, room=35, tone=55)), ("Drill Marimba", sp(2, release=600, room=20, tone=55)),
                            ("Dark Music Box", sp(8, release=3000, room=50, tone=38, octave=1)), ("Kalimba Trap", sp(6, release=1500, room=30, tone=50)),
                            ("Celesta Plugg", sp(9, release=2500, room=40, tone=55)), ("Xylo Drill", sp(4, release=500, room=20, tone=55)),
                            ("Glock Hook", sp(3, release=1500, room=30, tone=60)), ("Haunted Lullaby", sp(11, release=3500, room=55, tone=38, tune=-15))])
    add(M, "Kalimba & Music Box", [("Kalimba Classic", sp(6, release=1500, room=25)), ("Kalimba Dream", sp(6, release=2500, room=50, tone=45)),
                                   ("Kalimba Short", sp(6, release=500, room=10)), ("Music Box", sp(8, release=3000, room=40)),
                                   ("Music Box Bright", sp(8, release=2500, room=30, tone=60)), ("Broken Music Box", sp(8, release=2500, room=35, tune=-35, drive=25, hum=70)),
                                   ("Lullaby Box", sp(11, release=3000, room=45)), ("Kalimba Low", sp(6, release=1500, room=25, octave=1))])
    add(M, "Jazz", [("Jazz Vibes", sp(0, release=2000, trem=0, room=25)), ("Bebop Vibes", sp(0, release=1000, room=20, tone=55)),
                    ("Cool Vibes", sp(1, release=2400, trem=20, tremrate=3, room=30)), ("Vibes & Glock Jazz", sp(10, release=2000, room=30)),
                    ("Vibes Short Comp", sp(0, release=500, room=15)), ("Late Night Vibes", sp(1, release=2600, trem=35, tremrate=3.5, room=40, tone=40)),
                    ("Marimba Jazz", sp(2, release=1000, room=25, tone=50)), ("Celesta Jazz", sp(9, release=1800, room=30))])
    add(M, "Ambient", [("Chime Cloud", sp(7, release=5000, room=75, width=100)), ("Vibes Haze", sp(1, release=4000, trem=30, tremrate=2, room=70, tone=40)),
                       ("Glass Bells", sp(3, release=5000, room=70, tone=50)), ("Celesta Mist", sp(9, release=4500, room=70, tone=45)),
                       ("Bell Drone", sp(5, attack=200, release=5000, room=75, tone=40)), ("Kalimba Rain", sp(6, release=3500, room=65, tone=45)),
                       ("Lullaby Space", sp(11, release=5000, room=75)), ("Marimba Float", sp(2, release=3000, room=65, tone=45))])
    add(M, "Cinematic", [("Tension Glock", sp(3, release=3000, room=60, tone=45)), ("Epic Tubular", sp(5, release=5000, room=70, octave=1)),
                         ("Fairy Celesta", sp(9, release=3500, room=60, tone=60)), ("Mystery Vibes", sp(1, release=3500, trem=50, tremrate=3, room=60, tone=40)),
                         ("Toy Box Horror", sp(8, release=4000, room=60, tune=-40, tone=35)), ("Chimes Reveal", sp(7, release=4500, room=70)),
                         ("Xylo Skeleton", sp(4, release=800, room=45, tone=45)), ("Marimba Suspense", sp(2, release=1500, room=55, tone=40, octave=1))])

    # ------------------------------------------------------------------ Bass
    # players: 0 Finger 1 Pick 2 Upright 3 Bowed 4 Finger + Upright 5 Octave;  art: 0 Sustain 1 Staccato
    B = BASS
    add(B, "Soul", [("Jamerson Thump", sp(0, release=120, tone=25, drive=15, width=20)), ("Warm Soul Pick", sp(1, release=200, tone=40, width=30)),
                    ("Smooth R&B Bass", sp(0, legato=1, glide=80, release=250, tone=38, width=30)), ("Upright Soul Walk", sp(2, 1, release=180, tone=42, width=30))])
    add(B, "Boom Bap", [("SP Bass", sp(0, release=150, tone=25, drive=40, width=20, tune=-5)), ("Basement Upright", sp(2, release=220, tone=35, drive=30, width=20)),
                        ("Chopped Bass Stab", sp(0, 1, release=80, tone=30, drive=30, width=20)), ("Crate Octave Bass", sp(5, release=150, tone=35, drive=25, width=30))])
    add(B, "Funk", [("Slap-ish Pop", sp(0, 1, release=100, tone=70, drive=20, width=30)), ("Funk Octaves Long", sp(5, release=200, tone=60, width=40)),
                    ("P-Funk Bass", sp(1, 1, release=120, tone=60, drive=25, width=30)), ("Disco Pick", sp(1, release=150, tone=65, width=30))])
    add(B, "Bowed", [("Bowed Bass Swell", sp(3, attack=300, release=1200, room=35, tone=40)), ("Bowed Tension", sp(3, attack=100, release=1000, room=30, tone=40, vib=15)),
                     ("Bowed Short", sp(3, 1, release=200, room=20)), ("Bowed Low Pad", sp(3, attack=400, release=2000, room=45, tone=35, octave=1)),
                     ("Bowed Expressive", sp(3, legato=1, glide=120, release=700, room=30, vib=25))])
    add(B, "Jazz", [("Jazz Walking Upright", sp(2, release=250, tone=45, room=15, width=40)), ("Upright Pluck Short", sp(2, 1, release=150, tone=45, room=10)),
                    ("Smoky Club Bass", sp(2, release=300, tone=38, room=25, width=40)), ("Fretless Jazz", sp(0, legato=1, glide=130, release=300, tone=40, width=30)),
                    ("Bebop Upright", sp(2, release=180, tone=50, room=15)), ("Ballad Upright", sp(2, release=400, tone=40, room=25, vel=75)),
                    ("Jazz Layer", sp(4, release=250, tone=42, room=15)), ("Upright Slides", sp(2, legato=1, glide=100, release=250, tone=42))])
    add(B, "Lo-Fi", [("Lo-Fi Finger", sp(0, release=200, tone=25, drive=25, tune=-8, width=20)), ("Dusty Upright", sp(2, release=250, tone=30, drive=25, tune=-6, width=20)),
                     ("Tape Bass", sp(0, release=180, tone=22, drive=35, width=20)), ("Sleepy Bass", sp(0, release=300, tone=28, width=20, vel=80)),
                     ("Lo-Fi Octaves", sp(5, release=180, tone=30, drive=20, width=30)), ("Mellow Upright", sp(2, release=350, tone=32, room=15)),
                     ("Warped Bass", sp(0, release=200, tone=25, drive=30, tune=-15)), ("Lo-Fi Pick", sp(1, release=180, tone=30, drive=25, width=20))])
    add(B, "R&B & Neo-Soul", [("Neo-Soul Finger", sp(0, legato=1, glide=70, release=220, tone=35, width=30)),
                              ("Slide R&B", sp(0, legato=1, glide=120, release=300, tone=35, width=30)),
                              ("D'Angelo-ish", sp(0, release=200, tone=28, drive=15, width=20)),
                              ("Silky Upright", sp(2, legato=1, glide=80, release=300, tone=40, room=15)),
                              ("90s R&B Bass", sp(0, release=180, tone=40, width=30)),
                              ("Gospel Bass", sp(0, release=200, tone=45, drive=10, width=30)),
                              ("Quiet Storm", sp(0, legato=1, glide=90, release=350, tone=32, room=10, vel=80)),
                              ("Octave Neo", sp(5, release=200, tone=40, width=40))])
    add(B, "Rock & Pop", [("Rock Pick", sp(1, release=180, tone=55, drive=35, width=20)), ("Pop Finger", sp(0, release=200, tone=50, width=30)),
                          ("Punk Pick", sp(1, 1, release=100, tone=60, drive=45, width=20)), ("Indie Bass", sp(1, release=200, tone=45, drive=20, width=30)),
                          ("Driving Eighths", sp(1, 1, release=120, tone=55, drive=25)), ("Clean Pop Pick", sp(1, release=150, tone=55, width=30)),
                          ("Grunge Bass", sp(1, release=200, tone=40, drive=60, width=20)), ("Ballad Finger", sp(0, release=350, tone=40, width=30))])
    add(B, "Short & Plucky", [("Staccato Finger", sp(0, 1, release=80, tone=40)), ("Staccato Pick", sp(1, 1, release=80, tone=55)),
                              ("Staccato Upright", sp(2, 1, release=100, tone=45)), ("Muted Thump", sp(0, 1, release=60, tone=25)),
                              ("Octave Stabs", sp(5, 1, release=80, tone=50)), ("Layered Pluck", sp(4, 1, release=100, tone=42)),
                              ("Bowed Stabs", sp(3, 1, release=120, tone=45)), ("Click Pluck", sp(1, 1, release=60, tone=70))])
    add(B, "Gritty", [("Overdriven Finger", sp(0, release=200, tone=40, drive=60, width=20)), ("Fuzz Pick", sp(1, release=180, tone=45, drive=75, width=20)),
                      ("Distorted Upright", sp(2, release=200, tone=40, drive=55, width=20)), ("Dirty Octaves", sp(5, release=180, tone=45, drive=55, width=30)),
                      ("Grit Bowed", sp(3, release=600, tone=40, drive=45, room=15)), ("Broken Amp Bass", sp(0, release=200, tone=30, drive=80)),
                      ("Crunch Layer", sp(4, release=200, tone=45, drive=45)), ("Rage Bass Gtr", sp(1, 1, release=120, tone=55, drive=70))])

    # ------------------------------------------------------------------ Keys
    # players: 0 Grand 1 Upright 2 Old Upright 3 Rhodes 4 Wurlitzer 5 Gospel Organ 6 Jazz Organ 7 Full Organ 8 Soft Organ 9 Pipe Organ
    #          10 Piano & Rhodes 11 Rhodes Octaves;  char1 bark, char2 bell / key click, tremolo + tremrate
    K = KEYS
    add(K, "Piano", [("Bright Pop Grand", sp(0, release=300, room=20, tone=62)), ("Concert Grand", sp(0, release=500, room=45)),
                     ("Felt Upright", sp(1, release=300, room=20, tone=30, vel=80))])
    add(K, "Organ", [("Slow Leslie Ballad", sp(8, release=150, char2=20, trem=60, tremrate=1.5, room=30, tone=42))])
    add(K, "Layers", [("Grand & Organ", sp(10, release=400, char1=35, char2=25, room=35)), ("Wide Piano & Rhodes", sp(10, release=350, room=30, width=100)),
                      ("Dusty Layer", sp(10, release=300, room=20, tone=30, drive=25, width=70)), ("Rhodes Octave Bells", sp(11, release=400, char2=70, room=35)),
                      ("Bright Layer", sp(10, release=350, room=25, tone=60)), ("Lo-Fi Octaves", sp(11, release=350, trem=30, room=25, tone=30, drive=20))])
    add(K, "Boom Bap", [("Crate Piano", sp(2, release=250, room=15, tone=28, drive=35, width=60)), ("SP Rhodes", sp(3, release=250, char1=60, trem=15, tone=30, drive=35, width=60)),
                        ("Dusty Wurli", sp(4, release=200, char1=60, tone=30, drive=35, width=60)), ("Jazz Loop Piano", sp(1, release=300, room=20, tone=35, drive=20)),
                        ("Basement Organ", sp(6, release=80, char2=40, trem=40, drive=30, room=10, tone=40)), ("Chopped Grand", sp(0, release=200, room=15, tone=38, drive=20)),
                        ("Soul Sample Keys", sp(10, release=300, room=20, tone=32, drive=25, width=60)), ("Muffled Upright", sp(2, release=300, room=20, tone=22, drive=20))])
    add(K, "Lo-Fi", [("Lo-Fi Rhodes", sp(3, release=350, char1=40, trem=25, room=25, tone=30, drive=20, tune=-10, width=60)),
                     ("Tape Piano", sp(1, release=300, room=25, tone=28, drive=20, tune=-12, width=60)),
                     ("Sleepy Wurli", sp(4, release=300, char1=40, trem=40, tremrate=4, room=25, tone=30, tune=-8)),
                     ("Rainy Grand", sp(0, release=450, room=35, tone=30, vel=80)),
                     ("Cassette Organ", sp(8, release=150, trem=50, tremrate=4, room=25, tone=30, drive=20, tune=-10)),
                     ("Study Keys", sp(10, release=350, room=30, tone=32, drive=15)),
                     ("Warped Upright", sp(2, release=300, room=20, tone=26, drive=25, tune=-20)),
                     ("Dream Rhodes", sp(3, release=500, char1=30, char2=40, trem=40, tremrate=3, room=45, tone=35))])
    add(K, "Gospel & Church", [("Sunday Morning Organ", sp(5, release=80, char2=40, trem=85, tremrate=6, drive=20, room=30)),
                               ("Shout Organ", sp(7, release=60, char2=50, trem=90, tremrate=7.5, drive=45, room=20)),
                               ("Church Piano", sp(0, release=450, room=45, tone=50)),
                               ("Choir Pipe Organ", sp(9, release=1800, room=70)),
                               ("Gospel Chops Organ", sp(5, release=40, char2=50, trem=80, tremrate=6.5, drive=30, room=15)),
                               ("Praise Rhodes", sp(3, release=350, char1=40, char2=40, trem=20, room=30)),
                               ("Hymn Soft Organ", sp(8, release=200, trem=40, tremrate=2, room=40, tone=42)),
                               ("Gospel Layer", sp(10, release=400, char1=35, room=35))])
    add(K, "Jazz", [("Jazz Trio Piano", sp(0, release=300, room=25, tone=48)), ("Smoky Upright", sp(1, release=300, room=30, tone=38)),
                    ("Jimmy Smith-ish", sp(6, release=60, char2=55, trem=70, tremrate=6, drive=25, room=15)), ("Ballad Rhodes", sp(3, release=450, char1=30, char2=30, trem=30, tremrate=3, room=35)),
                    ("Bebop Comp", sp(0, release=150, room=20, tone=50)), ("Cool Wurli", sp(4, release=300, char1=40, trem=30, tremrate=4, room=25)),
                    ("Late Night Grand", sp(0, release=400, room=35, tone=38, vel=75)), ("Jazz Organ Soft", sp(6, release=100, char2=30, trem=50, tremrate=2, room=25, tone=40))])
    add(K, "Neo-Soul & R&B", [("Neo-Soul Wurli", sp(4, release=300, char1=45, trem=35, tremrate=4, room=25, tone=42)),
                              ("Silky Rhodes", sp(3, release=400, char1=30, char2=25, trem=35, tremrate=3.5, room=30, tone=40)),
                              ("90s R&B Rhodes", sp(3, release=350, char1=40, char2=60, trem=25, room=30, tone=50)),
                              ("Quiet Storm Keys", sp(10, release=450, char1=30, trem=30, tremrate=3, room=35, tone=40)),
                              ("Neo Organ", sp(8, release=150, char2=20, trem=55, tremrate=4, room=25, tone=42)),
                              ("Velvet Grand", sp(0, release=400, room=30, tone=40, vel=75)),
                              ("Chorus Rhodes", sp(3, release=350, char1=35, trem=60, tremrate=1.5, room=30, width=100)),
                              ("Bark & Bell", sp(3, release=300, char1=70, char2=70, trem=20, room=20))])
    add(K, "Trap & Melodic", [("Trap Piano", sp(0, release=400, room=35, tone=50)), ("Dark Trap Keys", sp(1, release=450, room=40, tone=35, octave=1)),
                              ("Plugg Rhodes", sp(3, release=400, char1=30, char2=60, trem=30, room=40, tone=50)),
                              ("Melodic Wurli", sp(4, release=350, char1=35, trem=25, room=35)),
                              ("Drill Piano", sp(0, release=300, room=30, tone=45)),
                              ("Sad Trap Upright", sp(1, release=450, room=45, tone=40, vel=75)),
                              ("Church Trap Organ", sp(9, release=1500, room=60, tone=40)),
                              ("Octave Bell Keys", sp(11, release=400, char2=75, room=45))])
    add(K, "Electric", [("Clean Stage Rhodes", sp(3, release=300, char1=40, char2=30, trem=0, room=10))])
    add(K, "Rock & Pop", [("Pop Grand Bright", sp(0, release=300, room=20, tone=65)), ("Rock Organ", sp(7, release=60, char2=45, trem=70, tremrate=6.5, drive=60, room=15)),
                          ("Honky Upright", sp(2, release=250, room=20, tone=55, tune=12)), ("Ballad Grand", sp(0, release=500, room=40, tone=45)),
                          ("Indie Wurli", sp(4, release=250, char1=55, trem=0, room=15, tone=50)), ("Classic Rock Rhodes", sp(3, release=250, char1=80, trem=0, drive=30, room=15)),
                          ("Stadium Organ", sp(7, release=80, char2=40, trem=80, tremrate=7, drive=40, room=40)), ("Pop Layer", sp(10, release=300, room=25, tone=58))])
