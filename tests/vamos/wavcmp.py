#!/usr/bin/env python3
# BackToSay - compare two 16 bit WAV files written by ttsbench.
# SPDX-License-Identifier: GPL-3.0-or-later
"""wavcmp.py REFERENCE OTHER [MAX]: same length, samples differ by MAX at most.

An FPU keeps more digits than plain double arithmetic, so those builds may
differ from the reference by small amounts; all others must be identical."""
import array
import sys


def samples(path):
    data = array.array("h")
    with open(path, "rb") as f:
        data.frombytes(f.read()[44:])
    if sys.byteorder == "big":
        data.byteswap()
    return data


a, b = samples(sys.argv[1]), samples(sys.argv[2])
limit = int(sys.argv[3]) if len(sys.argv) > 3 else 0
if not a or len(a) != len(b):
    sys.exit(f"{sys.argv[2]}: {len(b)} samples instead of {len(a)}")
worst = max(abs(x - y) for x, y in zip(a, b))
if worst > limit:
    sys.exit(f"{sys.argv[2]}: samples differ by up to {worst}, allowed {limit}")
