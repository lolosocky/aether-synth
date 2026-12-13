#!/usr/bin/env python3
"""Builds the LGN Found sample pack from 100 CC0 recordings by Joseph Sardin (BigSoundBank.com).

Every sound is CC0 1.0 (public domain dedication): free for any use including commercial music, no credit required.
Each was downloaded as the site's lossless original, cut to its playable part (one-shots: from just before the
first loud event to where it has died 50 dB down; textures: the steadiest 6 s, made into a seamless loop by
cross-fading its tail into its head), normalised (one-shots to -1 dBFS peak, textures to -18 dBFS RMS) and stored
as Ogg Vorbis.

Pack layout: "LGNFOUND", u32 version, u32 json length, json, then the Ogg files back to back (offsets in the json).
usage: found_samples.py OGG_DIR LIST_PY META_JSON BSB_JSON OUT_DIR
"""
import json, os, struct, sys

ogg_dir, list_py, meta_json, bsb_json, out_dir = sys.argv[1:6]
ns = {}; exec(open(list_py).read(), ns); sounds = ns['SOUNDS']
meta = json.load(open(meta_json)); pages = {}
for q, rs in json.load(open(bsb_json)).items():
    for r in rs: pages[r['id']] = (r['page'], r['title'])
entries, blobs, off = [], [], 0
for s in sounds:
    sid = s['id']; data = open(os.path.join(ogg_dir, sid + '.ogg'), 'rb').read(); m = meta[sid]
    page, title = pages.get(sid, ('', s['name']))
    entries.append(dict(name=s['name'], cat=s['cat'], loop=bool(m['loop']), loopStart=0, loopEnd=int(m['len']) if m['loop'] else 0,
                        credit='Joseph Sardin, BigSoundBank.com ("' + title + '")', license='CC0 1.0',
                        source='https://bigsoundbank.com/' + page, offset=off, size=len(data)))
    blobs.append(data); off += len(data)
js = json.dumps(dict(version=1, sounds=entries), ensure_ascii=False).encode('utf-8')
os.makedirs(out_dir, exist_ok=True)
with open(os.path.join(out_dir, 'LGN Found Samples.bin'), 'wb') as f:
    f.write(b'LGNFOUND'); f.write(struct.pack('<II', 1, len(js))); f.write(js)
    for b in blobs: f.write(b)
with open(os.path.join(out_dir, 'LGN Found Credits.txt'), 'w', encoding='utf-8') as f:
    f.write('LGN Found: 100 real-world sounds, all CC0 1.0 (public domain dedication).\n'
            'Free for any use, including commercial music. No credit is required.\n'
            'All recordings by Joseph Sardin, BigSoundBank.com (license: https://bigsoundbank.com/droit.html).\n\n')
    for i, e in enumerate(entries):
        f.write(f"{i + 1:3d}. {e['name']} ({e['cat']}) - {e['credit']} - {e['source']}\n")
print(len(entries), 'sounds,', off // 1024, 'KB of audio')
