#!/usr/bin/env python3
# BackToSay - free speech stack for Amiga systems
# SPDX-License-Identifier: GPL-3.0-or-later
#
# The data of src/gui/common/ball.h: a checked ball, tilted, 48 x 48, two
# bits a pixel (0 nothing, 1 red, 2 white), four pixels a byte.
import math

N, R, C = 48, 22.5, 23.5
TILT = math.radians(-20)
rows = []
for y in range(N):
    row = []
    for x in range(N):
        dx, dy = (x - C) / R, (y - C) / R
        if dx * dx + dy * dy > 1:
            row.append(0)
            continue
        dz = math.sqrt(1 - dx * dx - dy * dy)
        rx = dx * math.cos(TILT) - dy * math.sin(TILT)
        ry = dx * math.sin(TILT) + dy * math.cos(TILT)
        lat = math.asin(max(-1, min(1, ry)))
        lon = math.atan2(rx, dz) + 0.3
        a, b = math.floor(lat / (math.pi / 8)), math.floor(lon / (math.pi / 8))
        row.append(1 if (a + b) % 2 == 0 else 2)
    rows.append(row)
out = []
for row in rows:
    for i in range(0, N, 4):
        v = 0
        for k in range(4):
            v = v << 2 | row[i + k]
        out.append(v)
for i in range(0, len(out), 12):
    print('    ' + ', '.join('0x%02x' % b for b in out[i:i + 12]) + ',')
