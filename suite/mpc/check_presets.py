#!/usr/bin/env python3
"""Plays every factory preset of an MPC port in the SDK's host simulator and reports its level, so a preset that
comes out silent, clipped or far from the others (a broken mapping) shows up before it reaches the MPC.

    check_presets.py [--sdk DIR] Key [...]
"""
import json, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from specs import SPECS  # noqa: E402
import gen  # noqa: E402

NOTES = {   # what each plugin plays for the check: t:note:velocity:duration
    'Strike': '0:36:110:0.3,0.5:38:110:0.3,1:42:100:0.2,1.25:42:90:0.2,1.5:39:110:0.3,2:46:100:0.4,2.5:45:100:0.3',
    'Haze': '0:36:110:1.2,1.5:43:110:0.8',
    'Bass': '0:36:110:0.8,1:43:100:0.8,2:41:100:0.8',
    'Found': '0:24:110:0.6,0.7:30:110:0.6,1.4:40:110:0.6,2.1:60:110:0.8',
}
CHORD = '0:48:100:2.5,0:55:100:2.5,0:60:100:2.5,0:64:100:2.5'


def main():
    args = sys.argv[1:]
    sdk = '/home/claude/mpcsdk'
    if args and args[0] == '--sdk':
        sdk = args[1]; args = args[2:]
    host = os.path.join(sdk, '.sdk-tools', 'host_sim')
    env = dict(os.environ, LGN_SAMPLER_SYNC='1')
    for key in args:
        spec = SPECS[key]
        dump = json.load(open(os.path.join(HERE, 'dumps', key + '.json')))
        defs = {d['id']: d for d in gen.param_defs(dump, spec)}
        presets = json.load(open(os.path.join(HERE, key, 'presets', 'presets.json')))['presets']
        lib = os.path.join(HERE, key, 'build', 'native', spec['name'].lower().replace(' ', '-') + '.so')
        rows = []
        for pr in presets:
            cmd = [host, lib, 'render', '--out', '/tmp/check.wav', '--seconds', '3.5', '--notes', NOTES.get(key, CHORD)]
            for pid, v in pr.get('values', {}).items():
                d = defs[pid]
                if d['k'] == 'c':
                    val = d['choices'][int(v)]
                elif d['k'] == 'b':
                    val = 'On' if v else 'Off'
                else:
                    val = repr(float(v))
                cmd += ['--set', f"{d['name']}={val}"]
            r = subprocess.run(cmd, capture_output=True, text=True, env=env)
            m = re.search(r'peak (-?[\d.]+|-inf) dBFS, RMS (-?[\d.]+|-inf) dBFS', r.stdout + r.stderr)
            if not m:
                rows.append((pr.get('folder', ''), pr['name'], None, None, (r.stdout + r.stderr).strip().splitlines()[-1:]))
                continue
            pk = float(m.group(1)) if m.group(1) != '-inf' else -200.0
            rms = float(m.group(2)) if m.group(2) != '-inf' else -200.0
            rows.append((pr.get('folder', ''), pr['name'], pk, rms, None))
        good = [r for r in rows if r[2] is not None]
        bad = [r for r in rows if r[2] is None or r[3] < -45 or r[2] > -0.05]
        rms = sorted(r[3] for r in good)
        print(f"{spec['name']}: {len(rows)} presets, RMS median {rms[len(rms) // 2]:.1f} dBFS, range {rms[0]:.1f} .. {rms[-1]:.1f}")
        for f, n, pk, r, err in bad:
            print(f"   CHECK {f} / {n}: " + (f"peak {pk:.1f} RMS {r:.1f}" if pk is not None else f"error {err}"))


if __name__ == '__main__':
    main()
