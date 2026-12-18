#!/usr/bin/env python3
# v37_measure - how much each V37 field changes the sound of a narrator
#
# Copyright (C) 2026 BackToSay contributors
# SPDX-License-Identifier: GPL-3.0-or-later
#
# This program is free software: you can redistribute it and/or modify it
# under the terms of the GNU General Public License as published by the Free
# Software Foundation, either version 3 of the License, or (at your option)
# any later version. See COPYING for details.
#
# Usage: v37_measure.py DIR [RATE]
#   DIR holds base and other files of one text: NAME.raw, signed 8 bit, from
#   tests/compat/narrator_sound.c, or NAME.s16, signed 16 bit low byte
#   first, from our engine. RATE is in Hz, 22200 if missing.
#   Every file is compared with base frame by frame: the fields leave the
#   timing alone, so frame n of a file is frame n of base. Frames are
#   classified on base. Used for NAR-079 to NAR-083.
# One line per file, all against base:
#   shift  median pitch change, semitones
#   p95    change of the 95th percentile of the pitch (the accents)
#   wander standard deviation of the pitch from that of base, semitones
#   F1-F3  frequency factor of each formant
#   voice, hiss  level of voiced and of hissing frames, dB
#   b1-b3  level of voiced frames in 100-900, 900-2500, 2500-4000 Hz, dB
import glob
import os
import sys

import numpy as np

HOP = 110
YIN_WINDOW = 400
ENV_FRAME, ENV_HOP = 1024, 220
BANDS = ((100, 900), (900, 2500), (2500, 4000))
FORMANTS = ((200, 1000), (900, 2600), (2200, 3800))


def load(path):
    if path.endswith(".s16"):
        return np.fromfile(path, dtype="<i2").astype(float) / 32768
    return np.fromfile(path, dtype="i1").astype(float) / 128


def pitch_track(x, rate):
    """F0 every HOP samples by YIN, 0 where it is not voiced."""
    lo, hi = int(rate / 300), int(rate / 70)
    out = []
    for s in range(0, len(x) - YIN_WINDOW - hi, HOP):
        f = x[s:s + YIN_WINDOW + hi]
        if np.mean(f[:YIN_WINDOW] ** 2) < 1e-4:
            out.append(0.0)
            continue
        d = np.array([np.sum((f[:YIN_WINDOW] - f[t:t + YIN_WINDOW]) ** 2)
                      for t in range(hi + 1)])
        c = np.append(1, d[1:] * np.arange(1, hi + 1) /
                      np.maximum(np.cumsum(d[1:]), 1e-12))
        t = next((k for k in range(lo, hi) if c[k] < 0.2), None)
        if t is None:
            out.append(0.0)
            continue
        while t + 1 < hi and c[t + 1] < c[t]:
            t += 1
        a, b, e = c[t - 1], c[t], c[t + 1]
        den = a - 2 * b + e
        out.append(rate / (t + (0.5 * (a - e) / den if den else 0)))
    return np.array(out)


def envelopes(x, rate):
    """Log spectral envelope of every loud frame (cepstral lifter)."""
    out = []
    for s in range(0, len(x) - ENV_FRAME, ENV_HOP):
        f = x[s:s + ENV_FRAME]
        if np.mean(f ** 2) < 3e-3:
            out.append(None)
            continue
        f = np.append(f[0], f[1:] - 0.9 * f[:-1])
        ls = np.log(np.abs(np.fft.rfft(f * np.hanning(ENV_FRAME))) + 1e-6)
        c = np.fft.irfft(ls)
        c[30:-30] = 0
        out.append(np.fft.rfft(c).real[:ENV_FRAME // 2 + 1])
    return out


def formant_factors(eb, ex, rate):
    """For each band, the factor that best maps base onto the file."""
    hz = np.fft.rfftfreq(ENV_FRAME, 1 / rate)
    grid = np.linspace(0.6, 1.6, 101)
    result = []
    for lo, hi in FORMANTS:
        sel = (hz >= lo) & (hz <= hi)
        score = np.zeros(len(grid))
        for b, x in zip(eb, ex):
            if b is None or x is None:
                continue
            for i, s in enumerate(grid):
                score[i] += np.corrcoef(np.interp(hz[sel] / s, hz, b),
                                        x[sel])[0, 1]
        result.append(grid[np.argmax(score)])
    return result


def frames(x):
    n = max(0, (len(x) - 512) // HOP)
    return np.stack([x[i * HOP:i * HOP + 512] for i in range(n)])


def band_levels(f, rate):
    spec = np.abs(np.fft.rfft(f * np.hanning(len(f)))) ** 2
    hz = np.fft.rfftfreq(len(f), 1 / rate)
    return [spec[(hz >= a) & (hz < b)].sum() + 1e-12 for a, b in BANDS]


def db(a, b):
    return 10 * np.log10((a + 1e-12) / (b + 1e-12))


def main():
    folder = sys.argv[1]
    rate = float(sys.argv[2]) if len(sys.argv) > 2 else 22200.0
    names = sorted(glob.glob(os.path.join(folder, "*.raw")) +
                   glob.glob(os.path.join(folder, "*.s16")))
    base = [n for n in names if os.path.basename(n).startswith("base.")][0]
    xb = load(base)
    f0b = pitch_track(xb, rate)
    vb = f0b > 0
    sb = 12 * np.log2(np.where(vb, f0b, 1))
    ref = np.median(sb[vb])
    eb = envelopes(xb, rate)
    fb = frames(xb)
    energy = (fb ** 2).mean(axis=1)
    loud = energy > energy.max() * 1e-3
    n = min(len(fb), len(f0b))
    voiced = loud[:n] & vb[:n]
    zcr = (np.diff(np.sign(fb), axis=1) != 0).mean(axis=1)
    hiss = loud[:n] & ~vb[:n] & (zcr[:n] > 0.25)
    bb = [band_levels(f, rate) for f in fb[:n]]

    print(f"{'file':12} {'shift':>6} {'p95':>6} {'wander':>6} {'F1':>5} "
          f"{'F2':>5} {'F3':>5} {'voice':>6} {'hiss':>6} {'b1':>6} {'b2':>6} "
          f"{'b3':>6}")
    for name in names:
        x = load(name)
        f0 = pitch_track(x, rate)[:len(f0b)]
        both = vb[:len(f0)] & (f0 > 0)
        y = 12 * np.log2(f0[both]) - ref
        z = sb[:len(f0)][both] - ref
        fx = formant_factors(eb, envelopes(x, rate), rate)
        frx = frames(x)[:n]
        ex = (frx ** 2).mean(axis=1)
        m = len(frx)
        lv = np.median(db(ex[voiced[:m]], energy[:m][voiced[:m]]))
        lh = np.median(db(ex[hiss[:m]], energy[:m][hiss[:m]])) \
            if hiss[:m].any() else 0.0
        bd = np.median([[db(a, b) for a, b in
                         zip(band_levels(frx[i], rate), bb[i])]
                        for i in range(m) if voiced[i]], axis=0)
        print(f"{os.path.basename(name).rsplit('.', 1)[0]:12} "
              f"{np.mean(y - z):6.2f} "
              f"{np.percentile(y, 95) - np.percentile(z, 95):6.2f} "
              f"{np.std(y - z):6.2f} {fx[0]:5.2f} {fx[1]:5.2f} {fx[2]:5.2f} "
              f"{lv:6.1f} {lh:6.1f} {bd[0]:6.1f} {bd[1]:6.1f} {bd[2]:6.1f}")


if __name__ == "__main__":
    main()
