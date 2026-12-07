#!/usr/bin/env python3
"""Builds the LGN Brass sample pack from public-domain (CC0) recordings.

Sources (both CC0 1.0, no attribution required, free for any use):
  - VS Chamber Orchestra 2: Community Edition (Versilian Studios), https://github.com/sgossner/VSCO-2-CE
    trumpet, trombone (1950s Olds Super), French horn, tuba
  - Versilian Community Sample Library, https://github.com/sgossner/VCSL  - tenor saxophone

For every sample: find the onset and trim to it, measure the real pitch, even out the level from note to note
(keeping the difference between soft and loud layers), and for sustains find a seamless loop with a baked
crossfade and keep the recording's own release (the note stopping and the hall ringing out) as a tail.
Everything is encoded as Ogg Vorbis and packed into one file with a JSON index:

    "LGNBRASS" u32 version, u32 jsonLength, json, then the Ogg files back to back (offsets in the json)

usage: brass_samples.py VSCO_DIR VCSL_DIR OUT_FILE
"""
import sys, os, re, glob, json, struct, subprocess, tempfile
import numpy as np
import soundfile as sf
from scipy.signal import resample_poly, lfilter, butter

SR = 44100
NOTES = {'C': 0, 'C#': 1, 'D': 2, 'D#': 3, 'E': 4, 'F': 5, 'F#': 6, 'G': 7, 'G#': 8, 'A': 9, 'A#': 10, 'B': 11}

# instrument -> articulation -> (folder, kind, keep round robins)
#   kind: sus  = loops while held, then the recording's own release
#         hold = plays while held (no loop), fades on release
#         shot = plays through (stabs, falls)
SOURCES = {
    'Trumpet': {
        'Sustain':  ('VSCO/Brass/Trumpet/sus', 'sus', 1),
        'Vibrato':  ('VSCO/Brass/Trumpet/susvib', 'sus', 1),
        'Staccato': ('VSCO/Brass/Trumpet/stac', 'shot', 2),
        'Harmon':   ('VSCO/Brass/Trumpet/harmonM-sus', 'sus', 1),
        'Mute':     ('VSCO/Brass/Trumpet/straightM-sus', 'sus', 1),
    },
    'Trombone': {
        'Sustain':  ('VSCO/Brass/OldTrombone/Sustain', 'sus', 1),
        'Vibrato':  ('VSCO/Brass/OldTrombone/Vibrato', 'sus', 1),
        'Staccato': ('VSCO/Brass/OldTrombone/Short', 'shot', 3),
        'Fall':     ('VSCO/Brass/OldTrombone/Fall', 'shot', 1),
        'Growl':    ('VSCO/Brass/OldTrombone/Buzz', 'hold', 1),
    },
    'Horn': {
        'Sustain':  ('VSCO/Brass/F Horn/sus', 'sus', 1),
        'Staccato': ('VSCO/Brass/F Horn/stac', 'shot', 2),
        'Mute':     ('VSCO/Brass/F Horn/mute', 'sus', 1),
    },
    'Tuba': {
        'Sustain':  ('VSCO/Brass/Tuba/sus', 'sus', 1),
        'Staccato': ('VSCO/Brass/Tuba/stac', 'shot', 2),
    },
    'Sax': {
        'Sustain':  ('VCSL/Aerophones/Reed Aerophones/Tenor Saxophone/Non-Vibrato', 'sus', 1),
        'Vibrato':  ('VCSL/Aerophones/Reed Aerophones/Tenor Saxophone/Vibrato', 'sus', 1),
        'Staccato': ('VCSL/Aerophones/Reed Aerophones/Tenor Saxophone/Staccato', 'shot', 2),
    },
}

NAME = re.compile(r'_([A-G]#?)(-?\d)_?(?:v|vl)?(\d)?')


def parse(name):
    """(midi note from the label, velocity layer, take) — labels use C3 = 60, so a label is an octave low."""
    m = re.search(r'_([A-G]#?)(-?\d)(?:_(?:v|vl)(\d+))?(?:_(?:rr|r|var)?(\d+))?', name)
    if not m:
        return None
    note = NOTES[m.group(1)] + 12 * (int(m.group(2)) + 1) + 12
    layer = int(m.group(3)) if m.group(3) else 1
    take = int(m.group(4)) if m.group(4) else 1
    return note, layer, take


def k_loudness(y, kind):
    """K-weighted level (dB) of a sample: the first 0.4 s of a stab, or 0.2-1.5 s of a held note."""
    m = y.mean(1)
    b, a = butter(2, 38 / (SR / 2), 'high'); m = lfilter(b, a, m)
    b2, a2 = butter(1, 1500 / (SR / 2), 'high'); m = m + (10 ** (4 / 20) - 1) * lfilter(b2, a2, m)
    seg = m[:int(0.4 * SR)] if kind == 'shot' else m[int(0.2 * SR):int(1.5 * SR)]
    return 10 * np.log10(np.mean(seg ** 2) + 1e-12)


# K-weighted loudness of one note at the top layer, so every instrument and articulation sits at the same level
# (stabs a little under held notes, since they hit harder)
TARGET = {'sus': -18.0, 'hold': -19.0, 'shot': -18.5}


def env_db(x, win):
    p = np.convolve(x * x, np.ones(win) / win, mode='same')
    return 10 * np.log10(p + 1e-12)


def yin(seg, sr, fmin=30, fmax=1600):
    W = 2048
    out = []
    for st in range(0, max(1, len(seg) - 2 * W), W // 2):
        fr = seg[st:st + 2 * W]
        if len(fr) < 2 * W or np.sqrt(np.mean(fr ** 2)) < 3e-4:
            continue
        tmax, tmin = int(sr / fmin), int(sr / fmax)
        d = np.array([np.sum((fr[:W] - fr[t:t + W]) ** 2) for t in range(tmax + 2)])
        cm = np.concatenate([[1], d[1:] * np.arange(1, len(d)) / np.maximum(np.cumsum(d[1:]), 1e-12)])
        t = next((k for k in range(tmin, tmax) if cm[k] < 0.15 and cm[k] <= cm[k + 1]), None)
        if t is None:
            continue
        a, b, c = cm[t - 1], cm[t], cm[t + 1]
        out.append(sr / (t + 0.5 * (a - c) / max(a - 2 * b + c, 1e-12)))
        if len(out) > 16:
            break
    return float(np.median(out)) if out else 0.0


def find_loop(m, start, end, period):
    """A loop [ls, le) inside [start, end) whose ends match: returns (ls, le) or None."""
    L = end - start
    if L < int(0.5 * SR):
        return None
    le = end
    want = int(min(1.6 * SR, max(0.45 * SR, 0.7 * L)))
    centre = le - want
    w = int(0.03 * SR)
    ref = m[le - w:le]
    best, best_ls = -2, None
    search = max(int(period * 3), int(0.01 * SR))
    for ls in range(max(start + w, centre - search), min(le - int(0.4 * SR), centre + search)):
        cand = m[ls - w:ls]
        c = np.dot(ref, cand) / (np.linalg.norm(ref) * np.linalg.norm(cand) + 1e-12)
        if c > best:
            best, best_ls = c, ls
    if best_ls is None:
        return None
    return best_ls, le


def process(path, kind):
    x, sr = sf.read(path, always_2d=True, dtype='float64')
    if x.shape[1] == 1:
        x = np.repeat(x, 2, axis=1)
    x = x[:, :2]
    if sr != SR:
        g = np.gcd(SR, sr)
        x = resample_poly(x, SR // g, sr // g, axis=0)
    m = x.mean(1)
    e = env_db(m, int(0.01 * SR))
    peak = e.max()
    on = int(np.argmax(e > peak - 40))
    # walk back to where the sound really starts (just above the noise)
    floor = np.percentile(e[:max(on, 1)], 50) if on > 100 else peak - 70
    k = on
    while k > 0 and e[k] > max(floor + 6, peak - 60):
        k -= 1
    start = max(0, k - int(0.002 * SR))
    x = x[start:]
    m = m[start:]
    e = e[start:]
    n = len(m)
    info = {'kind': kind}
    if kind == 'sus':
        # steady part: from 0.35 s to where the note stops (level falls 9 dB under its sustained level)
        es = env_db(m, int(0.05 * SR))
        a = int(0.35 * SR)
        mid = np.median(es[a:max(a + 1, int(n * 0.6))]) if n > a + 10 else es.max()
        above = np.where(es > mid - 9)[0]
        stop = int(above[-1]) if len(above) else n - 1
        stop = min(stop, n - 1)
        susEnd = max(a, stop - int(0.12 * SR))
        susEnd = min(susEnd, int(4.0 * SR))
        f0 = yin(m[a:max(susEnd, a + 8192)], SR)
        period = SR / f0 if f0 > 0 else SR / 200
        loop = find_loop(m, a, susEnd, period)
        # release: from just before the note stops, until the room has died away
        rs = max(int(0.3 * SR), stop - int(0.08 * SR))
        tail = x[rs:]
        te = env_db(tail.mean(1), int(0.02 * SR))
        quiet = np.where(te < te.max() - 55)[0]
        tl = int(quiet[quiet > int(0.15 * SR)][0]) if np.any(quiet > int(0.15 * SR)) else len(tail)
        tl = min(tl, int(1.6 * SR))
        tail = tail[:tl].copy()
        if loop and len(tail) > int(0.1 * SR):
            ls, le = loop
            body = x[:le].copy()
            xf = min(int(0.25 * SR), (le - ls) // 2, ls)
            w = np.linspace(0, 1, xf)[:, None]
            body[le - xf:le] = body[le - xf:le] * (1 - w) + x[ls - xf:ls] * w
            info.update(loopStart=int(ls), loopEnd=int(le), bodyLen=int(le))
            tail[-int(0.05 * SR):] *= np.linspace(1, 0, int(0.05 * SR))[:, None]
            y = np.concatenate([body, tail])
        else:
            y = x[:min(n, int(6 * SR))].copy()
            y[-int(0.05 * SR):] *= np.linspace(1, 0, int(0.05 * SR))[:, None]
            info.update(kind='hold')
        lvl_region = m[a:susEnd] if susEnd > a + 1000 else m
        info['f0'] = f0
    else:
        # one-shots and holds: keep until the sound has died away (55 dB down), at most 3 s (holds 6 s)
        ee = env_db(m, int(0.02 * SR))
        quiet = np.where(ee < ee.max() - 55)[0]
        after = quiet[quiet > np.argmax(ee)]
        end = int(after[0]) if len(after) else n
        end = min(end, int((6.0 if kind == 'hold' else 3.0) * SR))
        y = x[:end].copy()
        fl = min(int(0.04 * SR), len(y) // 4)
        y[-fl:] *= np.linspace(1, 0, fl)[:, None]
        early = m[int(0.03 * SR):int(0.35 * SR)]
        info['f0'] = yin(early if len(early) > 4096 else m, SR, fmin=30, fmax=1600)
        lvl_region = m[:int(0.25 * SR)]
    fi = min(int(0.002 * SR), len(y))
    y[:fi] *= np.linspace(0, 1, fi)[:, None]
    info['level'] = float(10 * np.log10(np.mean(lvl_region ** 2) + 1e-12))
    return y, info


def main():
    vsco, vcsl, out = sys.argv[1:4]
    roots = {'VSCO': vsco, 'VCSL': vcsl}
    zones = []
    tmp = tempfile.mkdtemp()
    for inst, arts in SOURCES.items():
        for art, (folder, kind, keep) in arts.items():
            top, rest = folder.split('/', 1)
            files = sorted(glob.glob(os.path.join(roots[top], rest, '*.wav')))
            groups = {}
            for f in files:
                p = parse(os.path.basename(f))
                if p:
                    groups.setdefault((p[0], p[1]), []).append((p[2], f))
            items = []
            for (note, layer), takes in sorted(groups.items()):
                takes.sort()
                # sustains: the longest take; shots: the first few
                if kind == 'sus':
                    takes = sorted(takes, key=lambda t: -sf.info(t[1]).duration)[:keep]
                else:
                    takes = takes[:keep]
                for rr, (take, f) in enumerate(takes):
                    y, info = process(f, kind)
                    label = note
                    meas = 69 + 12 * np.log2(info['f0'] / 440) if info['f0'] > 0 else None
                    # trust the measured pitch when it agrees with the label (fine tuning); else the label
                    root = meas if (meas is not None and abs(meas - label) < 0.6 and art not in ('Fall', 'Growl')) else float(label)
                    items.append(dict(inst=inst, art=art, note=label, root=round(float(root), 3), layer=layer, rr=rr,
                                      src=os.path.relpath(f, roots[top]), y=y, **info))
            if not items:
                print('no samples for', inst, art)
                continue
            # rank layers by loudness (layer numbers are not always soft-to-loud)
            layers = sorted({it['layer'] for it in items})
            med = {L: np.median([it['level'] for it in items if it['layer'] == L]) for L in layers}
            order = sorted(layers, key=lambda L: med[L])
            # even out note-to-note level inside each layer (70% of the way to the layer's median, at most 9 dB)
            for it in items:
                corr = np.clip(0.7 * (med[it['layer']] - it['level']), -9, 9)
                it['y'] = it['y'] * 10 ** (corr / 20)
                it['level'] += corr
            # the loudest layer to a common loudness for every articulation; then keep peaks under -1 dBFS
            top = [k_loudness(it['y'], kind) for it in items if it['layer'] == order[-1]]
            g = TARGET[kind] - float(np.median(top))
            for it in items:
                it['y'] = it['y'] * 10 ** (g / 20)
                pk = np.abs(it['y']).max()   # a rare peaky take comes down on its own, not the whole set
                if pk > 0.93:
                    it['y'] *= 0.93 / pk
                it['layer'] = order.index(it['layer'])
                it['layers'] = len(order)
            zones += items
            print(f"{inst:9s} {art:9s} {len(items):3d} samples, {len(order)} layers, gain {g:+.1f} dB, "
                  f"loops {sum(1 for i in items if 'loopStart' in i)}")
    # encode
    blobs = []
    meta = []
    off = 0
    for i, z in enumerate(zones):
        wav = os.path.join(tmp, f'{i}.wav')
        ogg = os.path.join(tmp, f'{i}.ogg')
        sf.write(wav, np.clip(z['y'], -1, 1).astype(np.float32), SR, subtype='FLOAT')
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', wav, '-c:a', 'libvorbis', '-q:a', '6', ogg], check=True)
        b = open(ogg, 'rb').read()
        # check the decoded length matches (loop points are sample positions)
        d, _ = sf.read(ogg)
        if abs(len(d) - len(z['y'])) > 0:
            print('length changed by', len(d) - len(z['y']), z['src'])
        entry = {k: z[k] for k in ('inst', 'art', 'note', 'root', 'layer', 'layers', 'rr', 'kind', 'src')}
        entry['len'] = int(len(z['y']))
        for k in ('loopStart', 'loopEnd', 'bodyLen'):
            if k in z:
                entry[k] = z[k]
        entry['offset'] = off
        entry['size'] = len(b)
        off += len(b)
        blobs.append(b)
        meta.append(entry)
    doc = json.dumps({'sampleRate': SR, 'zones': meta,
                      'credits': 'VS Chamber Orchestra 2 Community Edition and the Versilian Community Sample Library '
                                 '(Versilian Studios), CC0 1.0'}).encode()
    with open(out, 'wb') as f:
        f.write(b'LGNBRASS')
        f.write(struct.pack('<II', 1, len(doc)))
        f.write(doc)
        for b in blobs:
            f.write(b)
    print(f'{len(zones)} samples, {os.path.getsize(out) / 1e6:.1f} MB -> {out}')


if __name__ == '__main__':
    main()
