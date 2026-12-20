"""The MPC ports: identity, touch screen pages and short names for each LGN instrument.

A page is (name, [column1, column2, column3, column4]); each column is up to four parameter ids, top to bottom,
and is one Q-Link group (the four knobs of that column). None leaves a slot empty. A dict instead of an id
overrides the widget: {'id': 'cutoff', 'widget': 'knob', 'polarity': 'bipolar'}.
`rename` gives a parameter a shorter screen name (ids never change, so presets and projects stay valid).
"""


def _pad_pages():
    pages = []
    for i in range(1, 17):
        k = lambda s: f'p{i}{s}'
        pages.append((f'PAD {i}', [[k('model'), k('tune'), k('decay'), k('level')],
                                   [k('pitch'), k('pdecay'), k('tone'), k('pan')],
                                   [k('snap'), k('ndecay'), k('color'), k('click')],
                                   [k('drive'), k('dust'), k('vel'), k('send')]]))
    return pages


def _strike_rename():
    r = {}
    short = {'model': 'Model', 'tune': 'Tune', 'decay': 'Decay', 'pitch': 'Sweep', 'pdecay': 'Sweep Time',
             'tone': 'Tone', 'snap': 'Snap', 'ndecay': 'Snap Decay', 'color': 'Colour', 'drive': 'Drive',
             'click': 'Click', 'dust': 'Dust', 'level': 'Level', 'pan': 'Pan', 'vel': 'Velocity',
             'send': 'Reverb Send', 'choke': 'Choke', 'note': 'Note'}
    for i in range(1, 17):
        for s, n in short.items():
            r[f'p{i}{s}'] = f'P{i} {n}'
    return r


def _haze_rename():
    r = {}
    for o in (1, 2):
        r.update({f'o{o}wave': f'Osc{o} Wave', f'o{o}oct': f'Osc{o} Octave', f'o{o}semi': f'Osc{o} Semi',
                  f'o{o}fine': f'Osc{o} Fine', f'o{o}level': f'Osc{o} Level', f'o{o}pw': f'Osc{o} PW',
                  f'o{o}voices': f'Osc{o} Voices', f'o{o}detune': f'Osc{o} Detune', f'o{o}spread': f'Osc{o} Spread'})
    for k in (1, 2):
        r.update({f'l{k}shape': f'LFO{k} Shape', f'l{k}sync': f'LFO{k} Sync', f'l{k}rate': f'LFO{k} Rate',
                  f'l{k}div': f'LFO{k} Div', f'l{k}retrig': f'LFO{k} Retrig'})
    for i in range(1, 9):
        r.update({f'm{i}src': f'Mod{i} Source', f'm{i}dst': f'Mod{i} Dest', f'm{i}amt': f'Mod{i} Amount'})
    for i in range(1, 17):
        r.update({f's{i}on': f'Step{i} On', f's{i}pitch': f'Step{i} Pitch', f's{i}acc': f'Step{i} Accent',
                  f's{i}slide': f'Step{i} Slide'})
    r.update({'sync': 'Osc2 Sync', 'phase': 'Phase Reset', 'subpost': 'Sub Post Filt', 'noisetype': 'Noise Type',
              'fdrive': 'Filter Drive', 'fvel': 'Filter Vel', 'penvtime': 'Pitch Time', 'glidemode': 'Glide Mode',
              'glideshape': 'Glide Shape', 'priority': 'Priority', 'patdiv': 'Pattern Rate', 'arpdir': 'Arp Dir',
              'arpoct': 'Arp Octaves', 'eqlowf': 'Low Freq', 'eqmidf': 'Mid Freq', 'eqhighf': 'High Freq',
              'eqlow': 'EQ Low', 'eqmid': 'EQ Mid', 'eqhigh': 'EQ High', 'chrate': 'Chorus Rate',
              'chdepth': 'Chorus Depth', 'dfb': 'Delay Fdbk', 'ddiv': 'Delay Time', 'vsize': 'Reverb Size',
              'monobelow': 'Mono Below', 'dirttype': 'Dirt Type', 'dirttone': 'Dirt Tone', 'dirtmix': 'Dirt Mix',
              'basskeep': 'Bass Keep', 'lowkeep': 'Low Keep', 'velamp': 'Velocity', 'subboost': 'Sub Boost',
              'boostf': 'Boost Freq', 'harm': 'Harmonics', 'comp': 'Comp', 'fa': 'Filt Attack',
              'fd': 'Filt Decay', 'fs': 'Filt Sustain', 'fr': 'Filt Release'})
    return r


def _haze_steps():
    pages = []
    for a in range(1, 17, 4):
        cols = [[f's{i}on', f's{i}pitch', f's{i}acc', f's{i}slide'] for i in range(a, a + 4)]
        pages.append((f'SEQ {a}-{a + 3}' if a < 13 else 'SEQ13-16', cols))
    return pages


SPECS = {
    'Haze': dict(
        name='LGN Haze', uid='LgHz', category='Synth', kit='lime',
        # function keys: 808 | OSC, UNISON | FILTER, AMP | LFO, MOD x2 | PATTERN, SEQ x4 | TONE, FX
        keys=[0, 1, 1, 2, 2, 3, 3, 3, 4, 4, 4, 4, 4, 5, 5],
        desc='Hard-hitting 808 and bass synth: morphing oscillators, ten filters, bass-keeping dirt, pitch envelope, '
             'glide, arp and 16-step sequencer, sub booster and effects.',
        rename=_haze_rename(),
        pages=[
            ('808', [['ad', 'penv', 'penvtime', 'glide'], ['cutoff', 'res', 'fenv', 'ftype'],
                     ['dirt', 'dirttype', 'basskeep', 'clip'], ['subboost', 'harm', 'glidemode', 'volume']]),
            ('OSC', [['o1wave', 'o1oct', 'o1semi', 'o1level'], ['o2wave', 'o2oct', 'o2semi', 'o2level'],
                     ['o1fine', 'o2fine', 'fm', 'sync'], ['sublevel', 'subwave', 'suboct', 'noise']]),
            ('UNISON', [['o1voices', 'o1detune', 'o1spread', 'o1pw'], ['o2voices', 'o2detune', 'o2spread', 'o2pw'],
                        ['drift', 'phase', 'noisetype', 'subpost']]),
            ('FILTER', [['cutoff', 'res', 'fdrive', 'keytrack'], ['ftype', 'fenv', 'fvel', 'lowkeep'],
                        ['fa', 'fd', 'fs', 'fr'], ['dirttype', 'dirt', 'dirttone', 'dirtmix']]),
            ('AMP', [['aa', 'ad', 'as', 'ar'], ['ma', 'md', 'ms', 'mr'], ['velamp', 'penv', 'penvtime', 'basskeep'],
                     ['glide', 'glidemode', 'glideshape', 'trigger']]),
            ('LFO', [['l1shape', 'l1sync', {'id': 'l1rate', 'visibleWhen': {'id': 'l1sync', 'index': 0}},
                      {'id': 'l1div', 'visibleWhen': {'id': 'l1sync', 'index': 1}}],
                     ['l2shape', 'l2sync', {'id': 'l2rate', 'visibleWhen': {'id': 'l2sync', 'index': 0}},
                      {'id': 'l2div', 'visibleWhen': {'id': 'l2sync', 'index': 1}}],
                     ['l1retrig', 'l2retrig', 'priority', 'bend']]),
            ('MOD 1-4', [[f'm{i}src', f'm{i}dst', {'id': f'm{i}amt', 'polarity': 'bipolar'}] for i in range(1, 5)]),
            ('MOD 5-8', [[f'm{i}src', f'm{i}dst', {'id': f'm{i}amt', 'polarity': 'bipolar'}] for i in range(5, 9)]),
            ('PATTERN', [[{'id': 'patmode', 'widget': 'knob', 'overlay': 'menu'}, 'patdiv', 'arpdir', 'arpoct'], ['seqlen', 'gate', 'swing', 'accent']]),
            *_haze_steps(),
            ('TONE', [['eqlow', 'eqlowf', 'eqmid', 'eqmidf'], ['eqhigh', 'eqhighf', 'subboost', 'boostf'],
                      ['harm', 'comp', 'monobelow', 'width'], ['clip', 'limiter', 'volume']]),
            ('FX', [['chorus', 'chrate', 'chdepth'], ['dmix', 'dfb', 'ddiv', 'pingpong'], ['vmix', 'vsize']]),
        ]),
    'Strike': dict(
        name='LGN Strike', uid='LgSk', category='Drums', kit='amber',
        # function keys: KIT | PADS 1-4 | PADS 5-8 | PADS 9-12 | PADS 13-16 | NOTES (two pages)
        keys=[0] + [1] * 4 + [2] * 4 + [3] * 4 + [4] * 4 + [5, 5],
        defaults={'padmap': 1},   # on the MPC, pads 1-16 play from bank A pads A01-A16
        desc='Synthesized drum machine: sixteen pads on bank A (A01-A16), 25 drum models, vintage machine characters '
             '(MPC60, SP-1200, LinnDrum, cassette, vinyl).',
        rename=_strike_rename() | {'character': 'Machine', 'amount': 'Machine Amt', 'vsize': 'Room Size',
                                   'melodic': 'Melodic Pad', 'padmap': 'Pad Layout'},
        pages=[
            ('KIT', [['character', 'amount', 'glue', 'clip'], ['vmix', 'vsize', 'humanize', 'width'],
                     [{'id': 'padmap', 'widget': 'knob', 'overlay': 'menu'}, {'id': 'melodic', 'widget': 'knob', 'overlay': 'menu'}, 'volume']]),
            *_pad_pages(),
            ('NOTES 1', [[f'p{i}note' for i in range(1, 5)], [f'p{i}note' for i in range(5, 9)],
                         [f'p{i}note' for i in range(9, 13)], [f'p{i}note' for i in range(13, 17)]]),
            ('CHOKES', [[f'p{i}choke' for i in range(1, 5)], [f'p{i}choke' for i in range(5, 9)],
                        [f'p{i}choke' for i in range(9, 13)], [f'p{i}choke' for i in range(13, 17)]]),
        ]),
}


# ---------------------------------------------------------------- the sampled instruments (common/SamplerMpc.h)
def _sampler(name, uid, desc, kit, pack, rename=None, arts=True, extra=None):
    play = [[{'id': 'player', 'widget': 'knob', 'overlay': 'menu'},
             {'id': 'art', 'widget': 'knob', 'overlay': 'menu'} if arts else None, 'octave', 'volume'],
            ['attack', 'release', 'velocity', 'humanize'],
            ['tone', 'drive', 'room', 'width'],
            ['vibrato', 'tremolo', 'tremrate', 'tune']]
    more = [['legato', 'glide', 'scoop', 'fall'], ['char1', 'char2', 'fold', 'keyswitch' if arts else None], ['modwheel']]
    r = {'art': 'Articulation', 'tremrate': 'Trem Rate', 'char1': 'Character', 'char2': 'Colour', 'fold': 'Fold Range',
         'keyswitch': 'Keyswitches', 'modwheel': 'Wheel Dyn'}
    r.update(rename or {})
    spec = dict(name=f'LGN {name}', uid=uid, category='Instrument', kit=kit, desc=desc, rename=r,
                pages=[('PLAY', play), ('MORE', more)], pack=f'../{name.lower()}/samples/LGN {name} Samples.bin',
                sampler=True)
    spec.update(extra or {})
    return spec


SPECS.update({
    'Keys': _sampler('Keys', 'LgKy', 'Pianos, electric pianos and organs: recorded grand, upright, old upright and pipe '
                     'organ; modelled Rhodes, Wurlitzer and tonewheel organs with a rotary speaker.', 'amber', 'keys',
                     rename={'char1': 'Bark', 'char2': 'Bell Click', 'tremolo': 'Trem Leslie', 'tremrate': 'Speed',
                             'release': 'Damper'}, arts=False),
    'Strings': _sampler('Strings', 'LgSr', 'Real recorded strings played like a keyboard: violin, viola and cello '
                        'sections, double bass, solo violin, harp and ensembles.', 'mpc-red', 'strings'),
    'Woodwinds': _sampler('Woodwinds', 'LgWw', 'Real recorded woodwinds: flute, piccolo, clarinet, oboe, bassoon, '
                          'recorder, ocarina, harmonica and sections.', 'cyan', 'woodwinds'),
    'Mallets': _sampler('Mallets', 'LgMa', 'Vibraphone, marimba, glockenspiel, xylophone, tubular bells, kalimba, '
                        'hand chimes, music box and celesta.', 'violet', 'mallets', arts=False),
    'Bass': _sampler('Bass', 'LgBa', 'Real recorded bass: finger and pick electric bass, upright bass plucked or bowed.',
                     'lime', 'bass'),
})


# ---------------------------------------------------------------- Halo, Fret, Pixel
SPECS.update({
    'Halo': dict(
        name='LGN Halo', uid='LgHl', category='Synth', kit='violet',
        desc='Warm analog-style polysynth for pads, chords, stabs and string machines: two oscillators, unison, '
             'ladder and state-variable filters, LFO, chorus I / II, tempo delay and reverb.',
        rename={'wave1': 'Osc1 Shape', 'wave2': 'Osc2 Shape', 'oct2': 'Osc2 Octave', 'semi2': 'Osc2 Semi',
                'detune2': 'Osc2 Detune', 'mix2': 'Osc2 Level', 'velfilter': 'Vel>Filter', 'fdrive': 'Filter Drive',
                'fa': 'Filt Attack', 'fd': 'Filt Decay', 'fs': 'Filt Sustain', 'fr': 'Filt Release',
                'velamp': 'Vel>Level', 'lfofilter': 'LFO>Filter', 'lfopwm': 'LFO>PWM', 'lfoamp': 'LFO>Level',
                'delayfb': 'Delay Fdbk', 'verbsize': 'Reverb Size'},
        pages=[
            ('OSC', [['wave1', 'wave2', 'pw', 'mix2'], ['oct2', 'semi2', 'detune2', 'sub'],
                     ['unison', 'spread', 'drift', 'noise']]),
            ('FILTER', [['cutoff', 'res', 'envamt', 'ftype'], ['keytrack', 'velfilter', 'fdrive'], ['fa', 'fd', 'fs', 'fr']]),
            ('AMP', [['aa', 'ad', 'as', 'ar'], ['velamp', 'mode', 'glide', 'voices']]),
            ('LFO', [['lfoshape', 'lforate', 'lfodelay'], ['vib', 'lfofilter', 'lfopwm', 'lfoamp']]),
            ('FX', [['chorus', 'drive', 'width', 'volume'], ['delaymix', 'delaydiv', 'delayfb'], ['verbmix', 'verbsize']]),
        ]),
    'Fret': dict(
        name='LGN Fret', uid='Fret', category='Instrument', kit='amber',
        desc='Physically modelled guitar played like a keyboard: every key sounds. Acoustic, nylon, 12-string and '
             'electric, with strum, pickups, amp, cabinet and effects.',
        rename={'strumdir': 'Strum Dir', 'vibrate': 'Vib Rate', 'pickpos': 'Pick Pos', 'noise': 'Pick Noise',
                'bodyamt': 'Body Amount', 'pupos': 'Pickup Pos', 'ampvol': 'Amp Volume', 'chrate': 'Chorus Rate',
                'dfb': 'Delay Fdbk', 'vsize': 'Room Size'},
        pages=[
            ('PLAY', [['mode', 'strum', 'strumdir', 'humanize'], ['glide', 'bend', 'vib', 'vibrate'],
                      ['tuning', 'pick', 'hard', 'pickpos'], ['noise', 'vel', 'release', 'volume']]),
            ('STRING', [['bright', 'decay', 'stiff', 'mute'], ['course', 'detune'], ['body', 'bodyamt', 'bodysize'],
                        [{'id': 'pickup', 'widget': 'knob', 'overlay': 'menu'}, 'pupos']]),
            ('AMP', [['amp', 'drive', 'ampvol', 'cab'], ['bass', 'mid', 'treble']]),
            ('FX', [['chorus', 'chrate'], ['dmix', 'ddiv', 'dfb'], ['vmix', 'vsize', 'age', 'width']]),
        ]),
    'Pixel': dict(
        name='LGN Pixel', uid='LgPx', category='Synth', kit='cyan',
        desc='8-bit lead synthesizer: two console channels, duty motion, chip arpeggio, pitch sweep, Chord Lock, '
             'arpeggiator, console crush, twin and chip echo.',
        rename={'awave': 'A Wave', 'aoct': 'A Octave', 'asemi': 'A Semi', 'afine': 'A Fine', 'alevel': 'A Level',
                'aduty': 'A Duty', 'bwave': 'B Wave', 'boct': 'B Octave', 'bsemi': 'B Semi', 'bfine': 'B Fine',
                'blevel': 'B Level', 'bduty': 'B Duty', 'split': 'Split', 'steps': '4-Bit Vol', 'tick': 'Frame Clock',
                'framesteps': 'Frame Steps', 'chipspeed': 'Chip Speed', 'chipdir': 'Chip Dir', 'dutyspeed': 'Duty Speed',
                'sweeptime': 'Sweep Time', 'vibrate': 'Vib Rate', 'vibdelay': 'Vib Delay', 'arpoct': 'Arp Octaves',
                'twindetune': 'Twin Detune', 'echofb': 'Echo Fdbk', 'echodiv': 'Echo Time', 'verbsize': 'Reverb Size',
                'rate': 'Sample Rate', 'velamp': 'Velocity'},
        pages=[
            ('CHANNEL', [['awave', 'aoct', 'asemi', 'afine'], ['bwave', 'boct', 'bsemi', 'bfine'],
                         ['alevel', 'blevel', 'split', 'volume'], ['aduty', 'bduty', 'dutyspeed']]),
            ('SHAPE', [['aa', 'ad', 'as', 'ar'], ['steps', 'velamp', 'tick', 'framesteps'],
                       ['sweep', 'sweeptime', 'mode', 'glide'], ['vibdepth', 'vibrate', 'vibdelay', 'bend']]),
            ('PLAY', [['chord', 'key', 'scale', 'voicing'], ['arp', 'arpdiv', 'arpoct', 'arpgate'],
                      ['arpswing', 'chiparp', 'chipspeed', 'chipdir']]),
            ('CONSOLE', [['console', 'bits', 'rate', 'drive'], ['ftype', 'cutoff', 'res'], ['twin', 'twindetune']]),
            ('FX', [['echo', 'echofb', 'echodiv', 'echocrush'], ['pingpong', 'verb', 'verbsize', 'width'], ['limiter']]),
        ]),
})


SPECS.update({
    'Gagaku': dict(
        name='LGN Gagaku', uid='LgGk', category='Instrument', kit='amber', first='level',
        desc='Japanese court and folk instruments, modelled: sho with aitake chords (notes 36-46), ryuteki, komabue, '
             'hichiriki, shakuhachi, koto, gakuso, biwa, shamisen, court drums, taiko and temple percussion.',
        rename={'pure': 'Pure Tuning', 'turn': 'Turn Breath', 'hall': 'Temple Hall', 'fswell': 'Flute Swell',
                'glide': 'Flute Slide', 'wander': 'Wander', 'embai': 'Embai', 'ring': 'String Ring',
                'ptone': 'Pluck Tone', 'click': 'Pick Click', 'dtone': 'Drum Tone', 'rollspd': 'Roll Speed',
                'roll': 'Chord Roll', 'buzz': 'Reed Buzz'},
        pages=[
            ('PLAY', [[{'id': 'inst', 'widget': 'knob', 'overlay': 'menu'}, 'air', 'buzz', 'speak'],
                      ['roll', 'turn', 'pure', 'tune'], ['hall', 'distance', 'level']]),
            ('VOICE', [['fswell', 'glide', 'wander', 'vib'], ['embai'], ['ring', 'ptone', 'click'], ['dtone', 'rollspd']]),
        ]),
})


SPECS.update({
    'Brass': dict(
        name='LGN Brass', uid='LgBr', category='Instrument', kit='amber', pack='../brass/samples/LGN Brass Samples.bin',
        desc='Real recorded brass: trumpet, trombone, French horn, tuba, tenor sax and sections; seven articulations '
             'with keyswitches C1 to F#1.',
        rename={'art': 'Articulation', 'keyswitch': 'Keyswitches', 'modwheel': 'Wheel Dyn'},
        pages=[
            ('PLAY', [[{'id': 'player', 'widget': 'knob', 'overlay': 'menu'}, {'id': 'art', 'widget': 'knob', 'overlay': 'menu'},
                       'octave', 'volume'], ['attack', 'release', 'velocity', 'humanize'], ['tone', 'width', 'tune', 'vibrato']]),
            ('MORE', [['legato', 'glide', 'scoop', 'fall'], ['keyswitch', 'modwheel']]),
        ]),
    'Found': dict(
        name='LGN Found', uid='LgFd', category='Drums', kit='lime', pack='../found/samples/LGN Found Samples.bin',
        desc='100 real-world recordings, no instruments (all public domain or CC0). Kit: one sound per key from '
             'note 24. Melodic: the chosen sound across the keyboard.',
        rename={'velsens': 'Velocity'},
        pages=[
            ('PLAY', [['mode', {'id': 'sound', 'widget': 'knob'}, 'pitch', 'fine'], ['start', 'length', 'attack', 'release'],
                      ['tone', 'crush', 'reverse', 'gate'], ['velsens', 'volume']]),
        ]),
})


# ---------------------------------------------------------------- the look (skin.py): theme, desktop accent, panel code,
# and a title for each column's panel, page by page (like the desktop's panel headers)
_SAMPLER_TITLES = {'PLAY': ['Player', 'Envelope', 'Tone + Space', 'Motion'], 'MORE': ['Phrasing', 'Character', 'Dynamics']}
LOOK = {
    'Haze': dict(accent=0xff72b31a, code='HZ', titles={
        '808': ['Main', 'Filter', 'Dirt', 'Sub + Output'], 'OSC': ['Oscillator 1', 'Oscillator 2', 'Mod', 'Sub + Noise'],
        'UNISON': ['Osc 1 Unison', 'Osc 2 Unison', 'Character'], 'FILTER': ['Filter', 'Filter Type', 'Filter Env', 'Dirt'],
        'AMP': ['Amp', 'Mod Env', 'Pitch', 'Glide'], 'LFO': ['LFO 1', 'LFO 2', 'Options'],
        'MOD 1-4': [f'Slot {i}' for i in range(1, 5)], 'MOD 5-8': [f'Slot {i}' for i in range(5, 9)],
        'PATTERN': ['Pattern', 'Sequencer'], 'TONE': ['EQ', 'EQ High + Sub', 'Shape', 'Output'],
        'FX': ['Chorus', 'Delay', 'Reverb'],
        **{n: [f'Step {a + i}' for i in range(4)] for n, a in (('SEQ 1-4', 1), ('SEQ 5-8', 5), ('SEQ 9-12', 9), ('SEQ13-16', 13))}}),
    'Strike': dict(accent=0xffe8a10c, code='ST', titles={
        'KIT': ['Machine', 'Room', 'Pads'], 'NOTES 1': ['Notes 1-4', 'Notes 5-8', 'Notes 9-12', 'Notes 13-16'],
        'CHOKES': ['Chokes 1-4', 'Chokes 5-8', 'Chokes 9-12', 'Chokes 13-16'],
        **{f'PAD {i}': [f'Pad {i}', 'Sweep + Tone', 'Snap + Colour', 'Mix'] for i in range(1, 17)}}),
    'Keys': dict(accent=0xffe0a36b, code='KY', titles=_SAMPLER_TITLES),
    'Strings': dict(accent=0xffc9875a, code='SR', titles=_SAMPLER_TITLES),
    'Woodwinds': dict(accent=0xff8fbf8a, code='WW', titles=_SAMPLER_TITLES),
    'Mallets': dict(accent=0xff7fb4d8, code='ML', titles=_SAMPLER_TITLES),
    'Bass': dict(accent=0xffd9b45a, code='BS', titles=_SAMPLER_TITLES),
    'Brass': dict(accent=0xffe8b04a, code='BR', titles={'PLAY': ['Player', 'Envelope', 'Tone'], 'MORE': ['Phrasing', 'Control']}),
    'Found': dict(accent=0xff7fc46a, code='FD', titles={'PLAY': ['Sound', 'Slice', 'Colour', 'Output']}),
    'Halo': dict(accent=0xffb59cf0, code='HL', titles={
        'OSC': ['Oscillators', 'Osc 2', 'Unison'], 'FILTER': ['Filter', 'Filter Mod', 'Filter Env'],
        'AMP': ['Amp Env', 'Voicing'], 'LFO': ['LFO', 'LFO Routing'], 'FX': ['Output', 'Delay', 'Reverb']}),
    'Fret': dict(accent=0xff9b5b34, code='FR', titles={
        'PLAY': ['Playing', 'Expression', 'Pick', 'Output'], 'STRING': ['String', 'Course', 'Body', 'Pickup'],
        'AMP': ['Amp', 'EQ'], 'FX': ['Chorus', 'Delay', 'Room + Age']}),
    'Pixel': dict(accent=0xffff3fae, code='PX', titles={
        'CHANNEL': ['Channel A', 'Channel B', 'Mix', 'Duty'], 'SHAPE': ['Envelope', 'Steps', 'Sweep', 'Vibrato'],
        'PLAY': ['Chord Lock', 'Arpeggiator', 'Chip Arp'], 'CONSOLE': ['Console', 'Filter', 'Twin'],
        'FX': ['Echo', 'Space', 'Limiter']}),
    'Gagaku': dict(theme='gagaku', accent=0xffd0a050, code='GK', titles={
        'PLAY': ['Instrument', 'Breath', 'Hall'], 'VOICE': ['Flutes', 'Hichiriki', 'Strings', 'Drums']}),
}


SPECS['Aether'] = dict(
    name='LGN Aether', uid='Aeth', category='Synth', kit='mono', prebuild='aether_data.py',
    desc='Layered synthesis engine: four layers (analog, wavetable, pluck, modal, formant, noise, granular, sample), '
         'macros, the Orb, Song Sections and Crate Mode, with the whole factory library in 30 categories.',
    rename={},
    pages=[
        ('PLAY', [[{'id': 'cat', 'widget': 'knob', 'overlay': 'menu'}, {'id': 'preset', 'widget': 'knob'}, 'volume'],
                  ['mac1', 'mac2', 'mac3', 'mac4'], ['orbx', 'orby'], ['reverb', 'delay']]),
        ('SHAPE', [['cutoff', 'reso', 'attack', 'release'], ['lvla', 'lvlb', 'lvlc', 'lvld']]),
        ('SECTIONS', [['secon', {'id': 'section', 'widget': 'knob'}, 'follow', {'id': 'morph', 'widget': 'knob', 'overlay': 'menu'}]]),
    ])
LOOK['Aether'] = dict(theme='aether', accent=0xffff5b1a, code='AE', titles={
    'PLAY': ['Library', 'Macros', 'Orb', 'Space'], 'SHAPE': ['Shape', 'Layers'], 'SECTIONS': ['Song Sections']})


# ---------------------------------------------------------------- the display pages (like the desktop's centre screens):
# two columns of the main controls beside a screen that follows one parameter (skin.py draws it)
import skin as _skin  # noqa: E402


def _front(key, page, cols, title, param, frames, draw, key_index=0, keys_insert=True):
    spec = SPECS[key]
    spec['pages'].insert(0, (page, cols))
    if 'keys' in spec:
        spec['keys'] = [key_index] + spec['keys']
    LOOK[key].setdefault('displays', {})[page] = dict(title=title, param=param, frames=frames, draw=draw)
    LOOK[key]['titles'].setdefault(page, [])


_ROLES = ['Kick', 'Snare', 'Clap', 'Hat', 'Open Hat', 'Perc', 'Rim', 'Cymbal', 'Kick 2', 'Snare 2', 'Pedal Hat', 'Tom Low',
          'Tom Mid', 'Tom High', 'Perc 2', 'Ride']
_GM = [36, 38, 39, 42, 46, 45, 37, 49, 35, 40, 44, 41, 47, 50, 54, 51]
_CLASSIC = [37, 36, 42, 82, 40, 38, 46, 44, 48, 47, 45, 43, 49, 55, 51, 53]
_LAYOUTS = [('Pad Notes', [str(n) for n in _GM]), ('MPC Bank A', [str(36 + i) for i in range(16)]), ('MPC Classic', [str(n) for n in _CLASSIC])]


def _choices(key, pid):
    import json as _json, os as _os
    d = _json.load(open(_os.path.join(_os.path.dirname(_os.path.abspath(__file__)), 'dumps', key + '.json')))
    return next(p for p in d['params'] if p['id'] == pid)['choices']


# Haze: the scope follows Osc 1's wave
_front('Haze', 'SCOPE', [['o1wave', 'o2wave', 'o1level', 'o2level'], ['cutoff', 'res', 'ad', 'volume']],
       'Scope', 'o1wave', 13, _skin.draw_wave_scope(_skin.haze_shape))
LOOK['Haze']['titles']['SCOPE'] = ['Oscillators', 'Main']
# Strike: the pad map follows Pad Layout; the kit's machine beside it
SPECS['Strike']['pages'][0] = ('KIT', [['character', 'amount', 'glue', 'clip'], ['vmix', 'vsize', 'width', 'volume']])
SPECS['Strike']['pages'].append(('LAYOUT', [[{'id': 'padmap', 'widget': 'knob', 'overlay': 'menu'}, {'id': 'melodic', 'widget': 'knob', 'overlay': 'menu'}, 'humanize']]))
SPECS['Strike']['keys'] = SPECS['Strike']['keys'] + [5]
LOOK['Strike']['titles']['KIT'] = ['Machine', 'Room']
LOOK['Strike']['titles']['LAYOUT'] = ['Pads']
LOOK['Strike']['displays'] = {'KIT': dict(title='Bank A', param='padmap', frames=3, draw=_skin.draw_pad_map(_ROLES, _LAYOUTS))}
# Halo: the filter curve follows Cutoff
_front('Halo', 'SCREEN', [['wave1', 'cutoff', 'res', 'envamt'], ['aa', 'ar', 'chorus', 'volume']],
       'Filter', 'cutoff', 12, _skin.draw_filter_curve(40, 18000))
LOOK['Halo']['titles']['SCREEN'] = ['Sound', 'Shape']
# Pixel: the console wave follows A Wave
_front('Pixel', 'SCREEN', [['awave', 'aduty', 'chord', 'arp'], ['echo', 'bits', 'cutoff', 'volume']],
       'Channel A', 'awave', 13, _skin.draw_pixel_wave(_choices('Pixel', 'awave')))
LOOK['Pixel']['titles']['SCREEN'] = ['Sound', 'Console']
# Gagaku: the instrument
_front('Gagaku', 'STAGE', [[{'id': 'inst', 'widget': 'knob', 'overlay': 'menu'}, 'air', 'speak', 'tune'], ['hall', 'distance', 'level']],
       'Instrument', 'inst', 12, _skin.draw_named(_choices('Gagaku', 'inst'), 'Now playing'))
LOOK['Gagaku']['titles']['STAGE'] = ['Instrument', 'Hall']
# Fret: the tuning
_front('Fret', 'SCREEN', [['mode', 'tuning', 'pick', 'strum'], ['amp', 'drive', 'dmix', 'volume']],
       'Tuning', 'tuning', 6, _skin.draw_named(_choices('Fret', 'tuning'), 'Tuning', ['E A D G B E', 'D A D G B E', 'Eb Ab Db Gb Bb Eb',
                                                                                     'D A D F# A D', 'D A D G A D', 'D G D G B D']))
LOOK['Fret']['titles']['SCREEN'] = ['Playing', 'Amp + Output']
# the sampled instruments: Now playing follows the player
for _k in ('Keys', 'Strings', 'Woodwinds', 'Mallets', 'Bass'):
    _arts = SPECS[_k]['pages'][0][1][0][1] is not None
    _front(_k, 'PLAYER', [[{'id': 'player', 'widget': 'knob', 'overlay': 'menu'},
                           {'id': 'art', 'widget': 'knob', 'overlay': 'menu'} if _arts else 'octave',
                           'octave' if _arts else 'velocity', 'volume'], ['attack', 'release', 'tone', 'room']],
           'Now playing', 'player', len(_choices(_k, 'player')),
           _skin.draw_named(_choices(_k, 'player'), 'Now playing', keyboard=_k in ('Keys', 'Mallets')))
    LOOK[_k]['titles']['PLAYER'] = ['Player', 'Shape']
_front('Brass', 'PLAYER', [[{'id': 'player', 'widget': 'knob', 'overlay': 'menu'}, {'id': 'art', 'widget': 'knob', 'overlay': 'menu'}, 'octave', 'volume'],
                           ['attack', 'release', 'tone', 'width']],
       'Now playing', 'player', len(_choices('Brass', 'player')), _skin.draw_named(_choices('Brass', 'player'), 'Now playing'))
LOOK['Brass']['titles']['PLAYER'] = ['Player', 'Shape']
# Aether: the category
_front('Aether', 'HOME', [[{'id': 'cat', 'widget': 'knob', 'overlay': 'menu'}, {'id': 'preset', 'widget': 'knob'}, 'volume'], ['mac1', 'mac2', 'mac3', 'mac4']],
       'Library', 'cat', 30, _skin.draw_named(_choices('Aether', 'cat'), 'Category', plain=True))
LOOK['Aether']['displays']['HOME'].update(h=170, static='keyboard')
LOOK['Aether']['titles']['HOME'] = ['Library', 'Macros']


# keep every moving picture under the MPC's 12 MB: scopes in a band across the screen, names in a strip at the top
# with the keyboard or level bars drawn once in the page underneath
LOOK['Haze']['displays']['SCOPE'].update(h=360, center=True, static='grid')
LOOK['Halo']['displays']['SCREEN'].update(h=380, center=True, static='grid')
LOOK['Pixel']['displays']['SCREEN'].update(h=360, center=True, static='grid')
for _k in ('Keys', 'Strings', 'Woodwinds', 'Mallets', 'Bass', 'Brass'):
    _d = LOOK[_k]['displays']['PLAYER']
    _d.update(h=170, static='keyboard' if _k in ('Keys', 'Mallets') else 'bars',
              draw=_skin.draw_named(_choices(_k, 'player'), 'Now playing', plain=True))
LOOK['Gagaku']['displays']['STAGE'].update(h=170, static='bars', draw=_skin.draw_named(_choices('Gagaku', 'inst'), 'Now playing', plain=True))
LOOK['Aether']['displays']['HOME'].update(h=160)
