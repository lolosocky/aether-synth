#!/usr/bin/env python3
"""Builds the sample packs for LGN's sampled instruments (Strings, Woodwinds, Mallets, Bass, Keys) from public-domain
(CC0) recordings. Every source here is CC0 1.0: free for any use, commercial included, no credit needed.

  - VS Chamber Orchestra 2: Community Edition (Versilian Studios)  https://github.com/sgossner/VSCO-2-CE
  - Versilian Community Sample Library (Versilian Studios)        https://github.com/sgossner/VCSL
  - Growlybass (Karoryfer Lecolds)                                https://github.com/sfzinstruments/karoryfer.growlybass
  - Picked Bass YR (FreePats, Andrea Biasior)                     https://freepats.zenvoid.org
  - Electric Guitar FSBS clean (FreePats)                          https://freepats.zenvoid.org/ElectricGuitar/clean-electric-guitar.html
  - Spanish Classical Guitar (FreePats)                            https://freepats.zenvoid.org/Guitar/acoustic-guitar.html

The processing (trim to the onset, measure the real pitch, even out levels between notes keeping the dynamic layers,
seamless loops for sustains with the player's own release kept as a tail) is LGN Brass's: see brass_samples.py.

Pack: 8-byte magic, u32 version, u32 json length, json {insts, arts, zones}, then Ogg Vorbis files back to back.

usage: sample_pack.py PACK OUT_FILE      (PACK: strings, woodwinds, mallets, bass, keys, fret)
Source folders come from the environment: VSCO, VCSL, GROWLY, PICKBASS (defaults under ~/sgossner and ~/srcs).
"""
import sys, os, re, glob, json, struct, subprocess, tempfile
import numpy as np
import soundfile as sf
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import brass_samples as bs

SR = bs.SR
ROOTS = {
    'vsco': os.environ.get('VSCO', os.path.expanduser('/home/claude/sgossner/vsco-2-ce')),
    'vcsl': os.environ.get('VCSL', os.path.expanduser('/home/claude/sgossner/vcsl')),
    'growly': os.environ.get('GROWLY', '/home/claude/srcs/growly/Growlybass'),
    'synth': os.environ.get('LGNSYNTH', '/home/claude/srcs/synth'),   # rendered by synth_mallets.py
    'pickbass': os.environ.get('PICKBASS', '/home/claude/srcs/freepats/PickedBassYR/PickedBassYR SFZ+FLAC-20190930/samples/pick'),
    # FSBS clean electric guitar, its files renamed NOTE_sSTRING_(soft|loud)_TAKE so the two dynamics read as layers
    'fsbs': os.environ.get('FSBS', '/home/claude/srcs/fsbs/named'),
    'nylon': os.environ.get('NYLON', '/home/claude/srcs/nylon/x/SpanishClassicalGuitar-SFZ+FLAC-20190618/samples'),
}
NOTES = {'C': 0, 'C#': 1, 'DB': 1, 'D': 2, 'D#': 3, 'EB': 3, 'E': 4, 'F': 5, 'F#': 6, 'GB': 6, 'G': 7, 'G#': 8, 'AB': 8,
         'A': 9, 'A#': 10, 'BB': 10, 'B': 11}
DYN = {'ppp': 0, 'pp': 1, 'p': 2, 'mp': 3, 'soft': 2, 'mf': 4, 'med': 4, 'medium': 4, 'f': 5, 'loud': 6, 'ff': 6, 'hard': 6, 'fff': 7}


def S(root, folder, kind, keep=2, inc=None, exc=None, octave=1, maxlen=None, pc_only=True):
    """A source: files under ROOTS[root]/folder. kind: sus, hold, shot. keep: round robins per note and layer.
    octave: added to the label's octave to get MIDI (label C4 + 1 -> 60 when octave=1). Pitch measurement picks the
    octave when it agrees with the label's pitch class."""
    return dict(root=root, folder=folder, kind=kind, keep=keep, inc=inc, exc=exc, octave=octave, maxlen=maxlen, pc_only=pc_only)


def parse(name):
    """(pitch class, label octave, layer id, take) from a file name."""
    base = os.path.splitext(os.path.basename(name))[0]
    ms = list(re.finditer(r'(?:^|[_\- ])([A-Ga-g](?:#|b)?)(-?\d)(?=$|[_\- ])', base))
    upper = [x for x in ms if x.group(1)[0].isupper()]
    m = (upper or ms or [None])[-1] if not upper else upper[0]
    if not m:
        bare = re.fullmatch(r'([A-G](?:#|b)?)', base)   # just a note name (an octave of samples): octave from pitch
        if bare and bare.group(1).upper() in NOTES:
            return NOTES[bare.group(1).upper()], None, 1, 1
        return None
    pcs = m.group(1).upper()
    if pcs.endswith('B') and len(pcs) == 2:
        pcs = pcs[0] + 'B'
    if pcs not in NOTES:
        return None
    pc, octv = NOTES[pcs], int(m.group(2))
    rest = (base[:m.start()] + '_' + base[m.end():]).lower()
    layer = 1
    lm = re.search(r'(?:^|_)(?:v|vl|vel)(\d+)(?=$|_)', rest)
    if lm:
        layer = int(lm.group(1))
    else:
        for tok in re.split(r'[_\- ]', rest):
            if tok in DYN:
                layer = 10 + DYN[tok]
            elif re.fullmatch(r'f\d', tok):
                layer = int(tok[1:])
    tm = re.search(r'(?:rr|r|var)(\d+)(?=$|_)', rest) or re.search(r'_(\d{1,2})(?:_|$)', rest)
    take = int(tm.group(1)) if tm else 1
    return pc, octv, layer, take


def collect(src):
    root = ROOTS[src['root']]
    files = sorted(glob.glob(os.path.join(root, src['folder'], '**', '*.wav'), recursive=True)
                   + glob.glob(os.path.join(root, src['folder'], '**', '*.flac'), recursive=True))
    out = []
    for f in files:
        b = os.path.basename(f)
        if src['inc'] and not re.search(src['inc'], b):
            continue
        if src['exc'] and re.search(src['exc'], b):
            continue
        p = parse(b)
        if p:
            out.append((p, f))
    return out


def build_items(inst, art, src):
    groups = {}
    for (pc, octv, layer, take), f in collect(src):
        groups.setdefault((pc, octv, layer), []).append((take, f))
    items = []
    kind = src['kind']
    for (pc, octv, layer), takes in sorted(groups.items(), key=lambda kv: (kv[0][0], -1 if kv[0][1] is None else kv[0][1], kv[0][2])):
        takes.sort()
        if kind == 'sus':
            takes = sorted(takes, key=lambda t: -sf.info(t[1]).duration)[:src['keep']]
        else:
            takes = takes[:src['keep']]
        label = pc + 12 * ((octv if octv is not None else 0) + src['octave'])
        for rr, (take, f) in enumerate(takes):
            y, info = bs.process(f, kind)
            if src['maxlen'] and len(y) > src['maxlen'] * SR and info['kind'] != 'sus':
                n = int(src['maxlen'] * SR)
                y = y[:n].copy()
                fl = int(0.3 * SR)
                y[-fl:] *= np.linspace(1, 0, fl)[:, None] ** 2
            meas = 69 + 12 * np.log2(info['f0'] / 440) if info['f0'] > 0 else None
            items.append(dict(inst=inst, art=art, label=label, octv=octv, meas=meas, layer=layer, rr=rr,
                              src=os.path.relpath(f, ROOTS[src['root']]), y=y, **info))
    # the label's octave convention differs between libraries: the most common octave offset between label and
    # measured pitch (over notes whose pitch class agrees) corrects every note; the measurement adds fine tuning
    ks = []
    for it in items:
        if it['meas'] is not None:
            d = (it['meas'] - it['label'] + 6) % 12 - 6
            if abs(d) < 0.6:
                ks.append(int(round((it['meas'] - it['label'] - d) / 12)))
    k0 = max(set(ks), key=ks.count) if ks else 0
    for it in items:
        k = k0
        d = 0.0
        if it['meas'] is not None:
            dd = (it['meas'] - it['label'] + 6) % 12 - 6
            if abs(dd) < 0.6:
                d = dd
                if it['octv'] is None:
                    k = int(round((it['meas'] - it['label'] - dd) / 12))
        it['note'] = int(it['label'] + 12 * k)
        it['root'] = round(float(it['note'] + d), 3)
        for x in ('label', 'octv', 'meas'):
            del it[x]
    if items:
        print(f"    {src['folder']}: octave offset {k0:+d} (from {len(ks)}/{len(items)} measured)", flush=True)
    return items


def level_items(items, kind):
    layers = sorted({it['layer'] for it in items})
    med = {L: np.median([it['level'] for it in items if it['layer'] == L]) for L in layers}
    order = sorted(layers, key=lambda L: med[L])
    for it in items:
        corr = np.clip(0.7 * (med[it['layer']] - it['level']), -9, 9)
        it['y'] = it['y'] * 10 ** (corr / 20)
        it['level'] += corr
    top = [bs.k_loudness(it['y'], 'shot' if kind != 'sus' else 'sus') for it in items if it['layer'] == order[-1]]
    g = bs.TARGET.get(kind, -18.5) - float(np.median(top))
    for it in items:
        it['y'] = it['y'] * 10 ** (g / 20)
        pk = np.abs(it['y']).max()
        if pk > 0.93:
            it['y'] *= 0.93 / pk
        it['layer'] = order.index(it['layer'])
        it['layers'] = len(order)
    return g, len(order)


# ------------------------------------------------------------------ the packs
VS, VC = 'vsco', 'vcsl'
PACKS = {
    'strings': dict(
        magic=b'LGNSTRNG',
        credits='VS Chamber Orchestra 2 Community Edition and the Versilian Community Sample Library (Versilian Studios), CC0 1.0',
        arts=['Sustain', 'Tremolo', 'Spiccato', 'Pizzicato'],
        insts={
            'Violins': {'Sustain': [S(VS, 'Strings/Violin Section/susVib', 'sus', 1)],
                        'Tremolo': [S(VS, 'Strings/Violin Section/Trem', 'sus', 1)],
                        'Spiccato': [S(VS, 'Strings/Violin Section/Spic', 'shot', 2)],
                        'Pizzicato': [S(VS, 'Strings/Violin Section/Pizz', 'hold', 2)]},
            'Violas': {'Sustain': [S(VS, 'Strings/Viola Section/susvib', 'sus', 1)],
                       'Tremolo': [S(VS, 'Strings/Viola Section/trem', 'sus', 1)],
                       'Spiccato': [S(VS, 'Strings/Viola Section/spic', 'shot', 2)],
                       'Pizzicato': [S(VS, 'Strings/Viola Section/pizz', 'hold', 2)]},
            'Cellos': {'Sustain': [S(VS, 'Strings/Cello Section/susvib', 'sus', 1)],
                       'Tremolo': [S(VS, 'Strings/Cello Section/trem', 'sus', 1)],
                       'Spiccato': [S(VS, 'Strings/Cello Section/spic', 'shot', 2)],
                       'Pizzicato': [S(VS, 'Strings/Cello Section/pizzT', 'hold', 2)]},
            'Basses': {'Sustain': [S(VS, 'Strings/Solo Contrabass/SusVib', 'sus', 1)],
                       'Tremolo': [S(VS, 'Strings/Solo Contrabass/Trem', 'sus', 1)],
                       'Spiccato': [S(VS, 'Strings/Solo Contrabass/Spic', 'shot', 2)],
                       'Pizzicato': [S(VS, 'Strings/Solo Contrabass/Pizz', 'hold', 2)]},
            'Solo Violin': {'Sustain': [S(VS, 'Strings/Solo Violin/Arco Vib', 'sus', 1)],
                            'Tremolo': [S(VS, 'Strings/Solo Violin/Trem', 'sus', 1)],
                            'Spiccato': [S(VS, 'Strings/Solo Violin/spic', 'shot', 2)],
                            'Pizzicato': [S(VS, 'Strings/Solo Violin/Pizz', 'hold', 2)]},
            'Harp': {'Pizzicato': [S(VC, 'Chordophones/Composite Chordophones/Concert Harp', 'hold', 1, maxlen=6)]},
        }),
    'woodwinds': dict(
        magic=b'LGNWINDS',
        credits='VS Chamber Orchestra 2 Community Edition and the Versilian Community Sample Library (Versilian Studios), CC0 1.0',
        arts=['Sustain', 'Vibrato', 'Staccato'],
        insts={
            'Flute': {'Sustain': [S(VS, 'Woodwinds/Flute/susNV', 'sus', 1)], 'Vibrato': [S(VS, 'Woodwinds/Flute/susvib', 'sus', 1)],
                      'Staccato': [S(VS, 'Woodwinds/Flute/stac', 'shot', 2)]},
            'Piccolo': {'Sustain': [S(VS, 'Woodwinds/Piccolo/Sus', 'sus', 1)], 'Staccato': [S(VS, 'Woodwinds/Piccolo/Stac', 'shot', 2)]},
            'Clarinet': {'Sustain': [S(VS, 'Woodwinds/Clarinet/susLong', 'sus', 1)], 'Staccato': [S(VS, 'Woodwinds/Clarinet/stac', 'shot', 2)]},
            'Oboe': {'Sustain': [S(VS, 'Woodwinds/Oboe/Sus', 'sus', 1)], 'Vibrato': [S(VS, 'Woodwinds/Oboe/Vib', 'sus', 1)],
                     'Staccato': [S(VS, 'Woodwinds/Oboe/Stacc', 'shot', 2)]},
            'Bassoon': {'Sustain': [S(VS, 'Woodwinds/Bassoon/sus', 'sus', 1)], 'Vibrato': [S(VS, 'Woodwinds/Bassoon/vib', 'sus', 1)],
                        'Staccato': [S(VS, 'Woodwinds/Bassoon/stac', 'shot', 2)]},
            'Recorder': {'Sustain': [S(VC, 'Aerophones/Edge-blown Aerophones/Baroque Alto Recorder', 'sus', 1, exc=r'(?i)stac|short')],
                         'Staccato': [S(VC, 'Aerophones/Edge-blown Aerophones/Baroque Alto Recorder', 'shot', 1, inc=r'(?i)stac|short')]},
            'Ocarina': {'Sustain': [S(VC, 'Aerophones/Edge-blown Aerophones/Ocarina, Typical', 'sus', 1)]},
            'Harmonica': {'Sustain': [S(VC, 'Aerophones/Free Aerophones/Harmonica-Hohner-Special20-C', 'sus', 1)]},
        }),
    'mallets': dict(
        magic=b'LGNMALLT',
        credits='Versilian Community Sample Library and VS Chamber Orchestra 2 Community Edition (Versilian Studios), CC0 1.0',
        arts=['Hit'],
        insts={
            'Vibraphone': {'Hit': [S(VC, 'Idiophones/Struck Idiophones/Vibraphone/Hard Mallets', 'hold', 1, maxlen=7)]},
            'Soft Vibes': {'Hit': [S(VC, 'Idiophones/Struck Idiophones/Vibraphone/Soft Mallets', 'hold', 1, maxlen=7)]},
            'Marimba': {'Hit': [S(VC, 'Idiophones/Struck Idiophones/Marimba', 'hold', 1, maxlen=4)]},
            'Glockenspiel': {'Hit': [S(VC, 'Idiophones/Struck Idiophones/Glockenspiel', 'hold', 1, maxlen=5)]},
            'Xylophone': {'Hit': [S(VS, 'Percussion/Xylo', 'hold', 1, maxlen=3)]},
            'Tubular Bells': {'Hit': [S(VC, 'Idiophones/Struck Idiophones/Tubular Bells 1', 'hold', 1, maxlen=8)]},
            'Kalimba': {'Hit': [S(VC, 'Idiophones/Plucked Idiophones/Kalimba, Kenya', 'hold', 1, maxlen=4)]},
            'Hand Chimes': {'Hit': [S(VC, 'Idiophones/Struck Idiophones/Hand Chimes', 'hold', 1, maxlen=7)]},
            'Music Box': {'Hit': [S('synth', 'MusicBox', 'hold', 1, maxlen=4.5)]},
            'Celesta': {'Hit': [S('synth', 'Celesta', 'hold', 1, maxlen=4)]},
        }),
    'bass': dict(
        magic=b'LGNBASS_',
        credits='Growlybass (Karoryfer Lecolds), Picked Bass YR (FreePats), VS Chamber Orchestra 2 CE (Versilian Studios), all CC0 1.0',
        arts=['Sustain', 'Staccato'],
        insts={
            'Finger Bass': {'Sustain': [S('growly', 'sustain', 'hold', 2, maxlen=6)], 'Staccato': [S('growly', 'staccato', 'shot', 3)]},
            'Pick Bass': {'Sustain': [S('pickbass', '.', 'hold', 1, maxlen=6)]},
            'Upright Bass': {'Sustain': [S(VS, 'Strings/Solo Contrabass/Pizz', 'hold', 2, maxlen=5)]},
            'Bowed Bass': {'Sustain': [S(VS, 'Strings/Solo Contrabass/SusNV', 'sus', 1)], 'Staccato': [S(VS, 'Strings/Solo Contrabass/Spic', 'shot', 2)]},
        }),
    'fret': dict(
        magic=b'LGNFRET_',
        credits='Electric Guitar FSBS clean and Spanish Classical Guitar (FreePats), both CC0 1.0',
        arts=['Note'],
        insts={
            'Clean Electric': {'Note': [S('fsbs', '.', 'hold', 2, maxlen=6)]},
            'Nylon': {'Note': [S('nylon', '.', 'hold', 1, maxlen=6)]},
        }),
    'keys': dict(
        magic=b'LGNKEYS_',
        credits='Versilian Community Sample Library and VS Chamber Orchestra 2 Community Edition (Versilian Studios), CC0 1.0',
        arts=['Note'],
        insts={
            'Grand Piano': {'Note': [S(VC, 'Chordophones/Zithers/Grand Piano, Steinway B/NoSus', 'hold', 1, maxlen=9)]},
            'Upright Piano': {'Note': [S(VC, 'Chordophones/Zithers/Upright Piano, Yamaha/Sustains', 'hold', 1, maxlen=8)]},
            'Old Upright': {'Note': [S(VS, 'Keys/Upright Nr1', 'hold', 1, maxlen=8)]},
            'Pipe Organ': {'Note': [S(VC, 'Aerophones/Edge-blown Aerophones/Pipe Organ/Quiet', 'sus', 1)]},
        }),
}


def main():
    pack, out = sys.argv[1], sys.argv[2]
    only = sys.argv[3].split(',') if len(sys.argv) > 3 else None
    P = PACKS[pack]
    zones = []
    tmp = tempfile.mkdtemp()
    for inst, arts in P['insts'].items():
        if only and inst not in only:
            continue
        for art, sources in arts.items():
            items = []
            for src in sources:
                items += build_items(inst, art, src)
            if not items:
                print('NO SAMPLES', inst, art)
                continue
            kind = sources[0]['kind']
            g, nl = level_items(items, kind)
            notes = sorted({it['note'] for it in items})
            print(f"{inst:14s} {art:10s} {len(items):3d} samples, {nl} layers, notes {notes[0]}-{notes[-1]} ({len(notes)}), "
                  f"gain {g:+.1f} dB, loops {sum(1 for i in items if 'loopStart' in i)}", flush=True)
            zones += items
    blobs, meta, off = [], [], 0
    for i, z in enumerate(zones):
        wav = os.path.join(tmp, f'{i}.wav'); ogg = os.path.join(tmp, f'{i}.ogg')
        sf.write(wav, np.clip(z['y'], -1, 1).astype(np.float32), SR, subtype='FLOAT')
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', wav, '-c:a', 'libvorbis', '-q:a', '5', ogg], check=True)
        b = open(ogg, 'rb').read()
        entry = {k: z[k] for k in ('inst', 'art', 'note', 'root', 'layer', 'layers', 'rr', 'kind', 'src')}
        entry['len'] = int(len(z['y']))
        for k in ('loopStart', 'loopEnd', 'bodyLen'):
            if k in z:
                entry[k] = z[k]
        entry['offset'] = off; entry['size'] = len(b)
        off += len(b); blobs.append(b); meta.append(entry)
    doc = json.dumps({'sampleRate': SR, 'insts': list(P['insts'].keys()), 'arts': P['arts'], 'zones': meta, 'credits': P['credits']}).encode()
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(out, 'wb') as f:
        f.write(P['magic']); f.write(struct.pack('<II', 1, len(doc))); f.write(doc)
        for b in blobs:
            f.write(b)
    print(f'{len(zones)} samples, {os.path.getsize(out) / 1e6:.1f} MB -> {out}')


if __name__ == '__main__':
    main()
