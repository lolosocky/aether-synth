#!/usr/bin/env python3
"""Converts a desktop sample pack (tools/sample_pack.py: Ogg Vorbis inside) into the MPC pack format: the same
zones, decoded to 16-bit PCM so the MPC loads an instrument straight from the card with no decoding.
Recordings whose two channels are the same are stored once (mono).

    make_pack.py "<desktop pack>.bin" <out.lgnpk>

Format (little endian):
    "LGNMPCPK"  u32 version (1)  u32 nameCount  u32 zoneCount
    names:      nameCount x (u16 length, utf-8 bytes)          instrument and articulation names
    zones:      zoneCount x 48 bytes:
                u16 inst name, u16 art name, i16 note, u8 layer, u8 layers, u8 rr, u8 kind (0 loop 1 hold 2 shot),
                u8 channels, u8 pad, f32 root, f32 sampleRate, i32 loopStart, i32 loopEnd, i32 bodyLen,
                u32 frames, u64 offset (from the start of the file), u32 reserved
    audio:      16-bit PCM, interleaved when stereo
"""
import io, json, struct, sys
import numpy as np
import soundfile as sf

KIND = {'sus': 0, 'hold': 1, 'shot': 2}


def convert(src, dst):
    b = open(src, 'rb').read()
    jl = struct.unpack('<I', b[12:16])[0]
    doc = json.loads(b[16:16 + jl])
    base = 16 + jl
    names, index = [], {}

    def name(s):
        if s not in index:
            index[s] = len(names); names.append(s)
        return index[s]

    zones, audio = [], []
    if 'sounds' in doc:   # LGN Found: one recording per sound, in order (note = its index)
        doc['zones'] = [dict(inst=snd['name'], art='found', note=i, kind='sus' if snd.get('loop') else 'shot',
                             loopStart=snd.get('loopStart', 0), loopEnd=snd.get('loopEnd', 0),
                             offset=snd['offset'], size=snd['size']) for i, snd in enumerate(doc['sounds'])]
    for z in doc['zones']:
        x, sr = sf.read(io.BytesIO(b[base + z['offset']:base + z['offset'] + z['size']]), dtype='float32', always_2d=True)
        if x.shape[1] == 1:
            x = np.repeat(x, 2, axis=1)
        mono = np.max(np.abs(x[:, 0] - x[:, 1])) < 1.0 / 32768
        pcm = np.clip(np.rint((x[:, :1] if mono else x[:, :2]) * 32767.0), -32768, 32767).astype('<i2')
        loop_end = z.get('loopEnd', -1)
        loop_start = z.get('loopStart', -1)
        kind = KIND.get(z.get('kind', 'shot'), 2)
        if loop_end > len(x):   # as the desktop loader does: a loop past the end is no loop
            loop_start = loop_end = -1
            if kind == 0:
                kind = 1
        zones.append(dict(inst=name(z['inst']), art=name(z['art']), note=int(z.get('note', 60)), layer=int(z.get('layer', 0)),
                          layers=int(z.get('layers', 1)), rr=int(z.get('rr', 0)), kind=kind, ch=1 if mono else 2,
                          root=float(z.get('root', 60.0)), sr=float(sr), ls=int(loop_start), le=int(loop_end),
                          body=int(z.get('bodyLen', -1)), frames=len(x)))
        audio.append(pcm.tobytes())
    head = bytearray(b'LGNMPCPK') + struct.pack('<III', 1, len(names), len(zones))
    for n in names:
        e = n.encode('utf-8'); head += struct.pack('<H', len(e)) + e
    off = len(head) + 48 * len(zones)
    table = bytearray()
    for z, a in zip(zones, audio):
        table += struct.pack('<HHhBBBBBBffiiiIQI', z['inst'], z['art'], z['note'], z['layer'], z['layers'], z['rr'], z['kind'],
                             z['ch'], 0, z['root'], z['sr'], z['ls'], z['le'], z['body'], z['frames'], off, 0)
        off += len(a)
    assert len(table) == 48 * len(zones), len(table)
    with open(dst, 'wb') as f:
        f.write(head); f.write(table)
        for a in audio:
            f.write(a)
    mono = sum(1 for z in zones if z['ch'] == 1)
    print(f'{dst}: {len(zones)} zones ({mono} mono), {off / 1e6:.0f} MB')


if __name__ == '__main__':
    convert(sys.argv[1], sys.argv[2])
