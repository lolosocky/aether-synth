#!/usr/bin/env python3
"""Renders LGN Mallets' music box and celesta by modal synthesis (no free recordings of either allow commercial use).

Music box: a steel comb tooth plucked by a pin. A cantilever beam's modes sit at 1, 6.27 and 17.55 times the
fundamental; the upper two ring briefly. A short scrape as the pin slides off the tooth, a click as it lets go, a
faintly detuned neighbour tooth for the shimmer, and the wooden box's resonances underneath.

Celesta: a felt hammer on a steel plate over a tuned wooden resonator. A free bar's modes are 1, 2.76, 5.40 and 8.93
times the fundamental; the resonator reinforces the fundamental and makes it bloom slightly after the strike. Soft felt
means the upper modes come in with velocity.

usage: synth_mallets.py OUT_DIR    (writes OUT_DIR/MusicBox/*.wav and OUT_DIR/Celesta/*.wav)
"""
import os, sys
import numpy as np
import soundfile as sf
from scipy.signal import butter, lfilter

SR = 44100
NAMES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']
rng = np.random.default_rng(7)


def hz(n): return 440.0 * 2 ** ((n - 69) / 12)


def bp(x, f, q):
    w = f / (SR / 2)
    lo, hi = max(1e-4, w / (1 + 0.5 / q)), min(0.999, w * (1 + 0.5 / q))
    b, a = butter(2, [lo, hi], 'band')
    return lfilter(b, a, x)


def env(t, tau): return np.exp(-t / tau)


def mode(t, f, amp, tau, ph=0.0):
    if f >= SR * 0.45:
        return np.zeros_like(t)
    return amp * np.sin(2 * np.pi * f * t + ph) * env(t, tau)


def music_box(note, vel, dur=4.5):
    n = int(dur * SR)
    t = np.arange(n) / SR
    f = hz(note)
    hi = np.clip((note - 60) / 48, 0, 1)
    tau = 2.4 - 1.7 * hi                      # high teeth are short
    v = 0.45 + 0.55 * vel
    out = np.zeros((n, 2))
    for c, det in enumerate((1.0, 1.0)):
        x = mode(t, f, 1.0, tau, rng.uniform(0, 1))
        x += mode(t, f * 1.0016, 0.22, tau * 0.9, rng.uniform(0, 6))       # neighbour tooth: slow beating
        x += mode(t, f * 6.267, 0.28 * v, 0.09 + 0.05 * (1 - hi))
        x += mode(t, f * 17.55, 0.10 * v * v, 0.025)
        x += mode(t, f * 2.0, 0.04, tau * 0.5)                               # a little second harmonic from the pin
        # pin release click and the scrape just before it
        click = rng.standard_normal(n) * env(t, 0.0018) * (0.5 + 0.8 * vel)
        click = bp(click, min(9000, 3 * f + 2500), 1.2)
        x = x + 0.35 * click
        # the box: wooden resonances carry part of the sound
        box = 0.6 * bp(x, 230, 3) + 0.5 * bp(x, 520, 4) + 0.35 * bp(x, 1150, 5) + 0.25 * bp(x, 2600, 4)
        y = 0.75 * x + 0.5 * box
        out[:, c] = y
    pre = int(0.004 * SR)                                                    # scrape: 4 ms before the click
    scrape = bp(rng.standard_normal(pre + 64), 4500, 2) * np.linspace(0, 1, pre + 64) * 0.05 * vel
    out = np.concatenate([np.zeros((pre, 2)), out])
    out[:pre + 64] += scrape[:, None]
    return out


def celesta(note, vel, dur=4.0):
    n = int(dur * SR)
    t = np.arange(n) / SR
    f = hz(note)
    hi = np.clip((note - 60) / 48, 0, 1)
    tau = 2.2 - 1.5 * hi
    v = vel
    out = np.zeros((n, 2))
    for c in range(2):
        x = mode(t, f, 1.0, tau * 0.55, rng.uniform(0, 6))
        # resonator: a slower, swelling component at the fundamental
        res = np.sin(2 * np.pi * f * t + 0.3) * (1 - env(t, 0.012)) * env(t, tau) * 0.55
        x += res
        x += mode(t, f * 2.756, 0.30 * v + 0.05, 0.18 * (1.3 - hi))
        x += mode(t, f * 5.404, 0.16 * v * v, 0.07)
        x += mode(t, f * 8.933, 0.07 * v * v, 0.03)
        thump = lfilter(*butter(2, min(0.95, (600 + 3000 * v) / (SR / 2))), rng.standard_normal(n) * env(t, 0.004)) * (0.4 + 0.6 * v)
        x += 0.25 * thump
        # the case: a soft wooden body
        x = 0.8 * x + 0.25 * bp(x, 320, 2.5) + 0.12 * bp(x, 900, 3)
        out[:, c] = x
    return out


def main():
    od = sys.argv[1]
    for name, fn, lo, hi in (('MusicBox', music_box, 60, 108), ('Celesta', celesta, 60, 108)):
        d = os.path.join(od, name)
        os.makedirs(d, exist_ok=True)
        for note in range(lo, hi + 1, 3):
            for li, vel in enumerate((0.35, 0.65, 1.0), start=1):
                y = fn(note, vel)
                y = y / (np.abs(y).max() + 1e-9) * (0.25 + 0.6 * vel)
                fl = int(0.2 * SR)
                y[-fl:] *= np.linspace(1, 0, fl)[:, None]
                nm = f"{name}_{NAMES[note % 12]}{note // 12 - 1}_v{li}.wav"
                sf.write(os.path.join(d, nm), y.astype(np.float32), SR, subtype='PCM_24')
        print(name, 'done')


if __name__ == '__main__':
    main()
