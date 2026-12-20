#!/usr/bin/env python3
"""LGN Aether for the MPC: the preset library and the parameter list.

  Aether/Content/LGN Aether Presets.bin   every factory patch, split so the MPC reads only the one it plays:
      "LGNAETHR" u32 version(1) u32 catCount u32 presetCount
      cats:    catCount x (u16 len, utf-8)
      presets: presetCount x (u16 cat, u16 indexInCat, u16 nameLen, name, u32 offset, u32 length)
      data:    the patches as compact JSON (offsets from the start of the file)
  dumps/Aether.json   the MPC parameters and one MPC preset per library patch (gen.py makes Params.inc, the pages and
                      the .xpl presets from it, as for the other ports)

The desktop plugin's library is resources/presets.json.gz. Usage: aether_data.py
"""
import gzip, json, os, struct

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..'))
SECTIONS = ['Intro', 'Verse', 'Hook', 'Outro']


def main():
    lib = json.load(gzip.open(os.path.join(REPO, 'resources', 'presets.json.gz'), 'rt'))
    cats = list(lib['cats'])
    for p in lib['presets']:
        if p.get('cat', '') not in cats:
            cats.append(p.get('cat', ''))
    per = {c: 0 for c in cats}
    entries, blobs = [], []
    for p in lib['presets']:
        c = p.get('cat', '')
        per[c] += 1
        entries.append((cats.index(c), per[c], p.get('name', 'Preset'), p))
        blobs.append(json.dumps(p, separators=(',', ':')).encode('utf-8'))
    maxn = max(per.values())

    # ---- the library file
    head = bytearray(b'LGNAETHR') + struct.pack('<III', 1, len(cats), len(entries))
    for c in cats:
        e = c.encode('utf-8'); head += struct.pack('<H', len(e)) + e
    table = bytearray()
    names = [n.encode('utf-8') for _, _, n, _ in entries]
    size_table = sum(2 + 2 + 2 + len(nm) + 4 + 4 for nm in names)
    off = len(head) + size_table
    for (ci, idx, _, _), nm, b in zip(entries, names, blobs):
        table += struct.pack('<HHH', ci, idx, len(nm)) + nm + struct.pack('<II', off, len(b))
        off += len(b)
    out = os.path.join(HERE, 'Aether', 'Content', 'LGN Aether Presets.bin')
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with open(out, 'wb') as f:
        f.write(head); f.write(table)
        for b in blobs:
            f.write(b)

    # ---- parameters: Aether's performance controls (percent on the MPC), Song Sections, and the library browser
    P = []
    def F(id, name, lo, hi, d, unit='%'):
        P.append(dict(id=id, name=name, kind='float', min=lo, max=hi, interval=0, **{'def': d}, unit=unit, text=['0']))
    F('volume', 'Volume', 0, 100, 80)
    P.append(dict(id='cat', name='Category', kind='choice', min=0, max=len(cats) - 1, interval=1, **{'def': 0}, unit='', choices=cats))
    P.append(dict(id='preset', name='Preset', kind='int', min=1, max=maxn, interval=1, **{'def': 1}, unit=''))
    for i in range(1, 5):
        F(f'mac{i}', f'Macro {i}', 0, 100, 0)
    F('orbx', 'Orb X', -100, 100, 0); F('orby', 'Orb Y', -100, 100, 0)
    F('cutoff', 'Cutoff', -100, 100, 0); F('reso', 'Resonance', -100, 100, 0)
    F('attack', 'Attack', -100, 100, 0); F('release', 'Release', -100, 100, 0)
    F('reverb', 'Reverb', 0, 100, 22); F('delay', 'Delay', 0, 100, 0)
    for k in 'abcd':
        F(f'lvl{k}', f'Layer {k.upper()}', 0, 150, 100)
    P.append(dict(id='secon', name='Song Sections', kind='bool', min=0, max=1, interval=1, **{'def': 0}, unit=''))
    F('section', 'Section', 0, 3, 2, unit='')
    P.append(dict(id='follow', name='Follow Song', kind='bool', min=0, max=1, interval=1, **{'def': 0}, unit=''))
    P.append(dict(id='morph', name='Section Morph', kind='choice', min=0, max=4, interval=1, **{'def': 2}, unit='',
                  choices=['Instant', '1 beat', '2 beats', '1 bar', '2 bars']))
    ids = [p['id'] for p in P]

    # ---- one MPC preset per patch: its place in the library and the controls the desktop sets when it loads
    presets = [dict(category='', name='Init', values=[p['def'] for p in P])]
    for ci, idx, name, p in entries:
        v = {q['id']: q['def'] for q in P}
        v['cat'] = ci; v['preset'] = idx
        mac = p.get('mac') or []
        for i in range(4):
            m = mac[i] if i < len(mac) else 0
            m = m if isinstance(m, (int, float)) else (m.get('v', 0) if isinstance(m, dict) else 0)
            v[f'mac{i + 1}'] = round(100 * min(1, max(0, m)), 3)
        orb = p.get('orb') or {}
        v['orbx'] = round(100 * orb.get('x', 0), 3); v['orby'] = round(100 * orb.get('y', 0), 3)
        fx = p.get('fx') or {}
        rev, dly = fx.get('rev') or {}, fx.get('dly') or {}
        v['reverb'] = round(100 * rev.get('mix', 0.22), 3) if rev.get('on', 1) else 0
        v['delay'] = round(100 * dly.get('mix', 0.2), 3) if dly.get('on', 0) else 0
        presets.append(dict(category=cats[ci], name=name, values=[v[i] for i in ids]))
    json.dump(dict(name='LGN Aether', params=P, presets=presets), open(os.path.join(HERE, 'dumps', 'Aether.json'), 'w'))
    print(f'{out}: {len(entries)} patches in {len(cats)} categories ({os.path.getsize(out) / 1e6:.1f} MB); most in one category {maxn}')


if __name__ == '__main__':
    main()
