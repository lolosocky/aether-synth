#!/usr/bin/env python3
"""Builds the LGN instruments for standalone MPCs.

    build.py [--sdk DIR] [--native] [Key ...]

For each plugin: generate the project files (gen.py), build natively to read the parameter list, generate the
touch screen skins and group the pages onto the MPC's six function keys (pressing a key again steps through
its sub-pages), draw the Sounds mode tile, then build arm32 + arm64, the presets and validate (the SDK's
build.py). Output: suite/mpc/<Key>/build/LGN - VST - <Name>/.

The SDK (inMusic's MPC Plugin Builder SDK, MIT) is not vendored: pass --sdk or set MPC_SDK (default ~/mpcsdk or
../../../mpcsdk next to the repository).
"""
import argparse, json, os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from specs import SPECS  # noqa: E402
import gen  # noqa: E402


def find_sdk(arg):
    for c in [arg, os.environ.get('MPC_SDK'), os.path.join(HERE, '..', '..', '..', 'mpcsdk'), os.path.expanduser('~/mpcsdk'),
              '/home/claude/mpcsdk']:
        if c and os.path.isfile(os.path.join(c, 'tools', 'build.py')):
            return os.path.abspath(c)
    sys.exit('MPC SDK not found: clone https://github.com/inmusic-software/mpc-plugin-builder-sdk and pass --sdk')


def run(cmd, **kw):
    print('  $', ' '.join(cmd))
    r = subprocess.run(cmd, **kw)
    if r.returncode:
        sys.exit(f'failed: {" ".join(cmd)}')


def fn_keys(spec):
    """Function key (0-based) of every page: the spec's `keys`, or one key per page when there are six or fewer."""
    n = len(spec['pages'])
    if 'keys' in spec:
        keys = spec['keys']
        assert len(keys) == n, (spec['name'], len(keys), n)
        return keys
    assert n <= 6, f"{spec['name']}: {n} pages need a `keys` list (six function keys)"
    return list(range(n))


def group_tabs(skins, keys):
    """Put the generated pages on function keys: pages sharing a key become its sub-pages, in order."""
    tui_p, ql_p = os.path.join(skins, 'TUI.json'), os.path.join(skins, 'Q-Links.json')
    tui, ql = json.load(open(tui_p)), json.load(open(ql_p))
    tabs = tui['pageData']['tabs']
    assert len(tabs) == len(keys), (len(tabs), len(keys))
    sub, where = {}, []
    for t, k in zip(tabs, keys):
        s = sub.get(k, 0); sub[k] = s + 1
        assert s < 8, 'at most 8 sub-pages per key'
        t['fnKeyIndex'], t['fnKeySubIndex'] = k, s
        where.append((k, s))
    # Q-Links: map[i] belongs to tab i (Tab/SubTab are 1-based)
    m = ql['Screen Mode Q-Links']['map']
    assert len(m) == len(tabs), (len(m), len(tabs))
    for e, (k, s) in zip(m, where):
        e['Tab'], e['SubTab'] = k + 1, s + 1
    # the MPC expects the tabs in function key order
    order = sorted(range(len(tabs)), key=lambda i: where[i])
    tui['pageData']['tabs'] = [tabs[i] for i in order]
    ql['Screen Mode Q-Links']['map'] = [m[i] for i in order]
    json.dump(tui, open(tui_p, 'w'), indent=1)
    json.dump(ql, open(ql_p, 'w'), indent=1)


def build(key, sdk, native_only=False):
    spec = SPECS[key]
    proj = os.path.join(HERE, key)
    print(f'== {spec["name"]}')
    py = sys.executable
    if 'prebuild' in spec:   # data the plugin needs (Aether's library, its parameter list)
        run([py, os.path.join(HERE, spec['prebuild'])])
    gen.gen(key)
    if 'pack' in spec:   # the samples, decoded for the MPC (regenerated when the desktop pack changes)
        src = os.path.normpath(os.path.join(HERE, spec['pack']))
        dst = os.path.join(proj, 'Content', spec['name'] + '.lgnpk')
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        if not os.path.exists(dst) or os.path.getmtime(dst) < os.path.getmtime(src):
            run([py, os.path.join(HERE, 'make_pack.py'), src, dst])
    run([py, os.path.join(sdk, 'tools', 'build.py'), proj, '--target', 'native', '--no-presets'])
    if native_only:
        return
    # skins: generate from ui.json, group onto the function keys, keep them in the project (the build copies them)
    tmp = os.path.join(proj, 'build', 'skins_gen')
    shutil.rmtree(tmp, ignore_errors=True)
    run([py, os.path.join(sdk, 'tools', 'gen_ui.py'), '--params', os.path.join(proj, 'build', 'params.json'),
         '--ui', os.path.join(proj, 'ui.json'), '--out', tmp, '--kit-cache', os.path.join(proj, 'build')])
    group_tabs(tmp, fn_keys(spec))
    # the desktop look: page backgrounds and the suite's knobs in place of the SDK kit's
    assets = os.path.join(proj, 'assets')
    if os.path.isdir(assets):
        for f in os.listdir(assets):
            if f.startswith(('lgn_bg_', 'lgn_disp_')):
                shutil.copy(os.path.join(assets, f), os.path.join(tmp, f))
        for name in ('knob_uni', 'knob_bi', 'knob_small_uni', 'knob_small_bi'):
            src = os.path.join(assets, 'lgn_' + name.replace('knob', 'knob') + '.png')
            if os.path.exists(os.path.join(tmp, name + '.png')) and os.path.exists(src):
                shutil.copy(src, os.path.join(tmp, name + '.png'))
    skins = os.path.join(proj, 'skins')
    shutil.rmtree(skins, ignore_errors=True)
    shutil.copytree(tmp, skins)
    run([py, os.path.join(sdk, 'tools', 'make_tile.py'), proj])
    run([py, os.path.join(sdk, 'tools', 'build.py'), proj])


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('--sdk')
    ap.add_argument('--native', action='store_true')
    ap.add_argument('keys', nargs='*')
    a = ap.parse_args()
    sdk = find_sdk(a.sdk)
    for k in (a.keys or list(SPECS)):
        build(k, sdk, a.native)
