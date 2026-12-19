/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include "effects.h"

#include <stddef.h>

/* The values are a first guess, to be tuned by ear with the WAV files of
 * `make effects` and then on the Vampire. */
const struct bts_effect bts_effects[BTS_EFFECTS] = {
    /*  name  pitch range flut stretch throat echo amp rough klatt breath
     *  ring % hold bits drive gain lowpass gate */
    { "none", 1000, 1000, 0, 100, 1000, 0, 0, -1, 0, 0, 0, 0, 1, 16, 0, 100,
      0, 0 },
    /* one tone, multiplied by a low hum: a machine */
    { "robot", 1000, 0, 0, 105, 1000, 12, 30, 0, 0, 0, 55, 60, 1, 16, 0, 130,
      0, 0 },
    /* the formant synthesizer of the early speech chips, coarse */
    { "retro", 950, 400, 0, 110, 1000, 0, 0, 0, 1, 0, 0, 0, 3, 6, 0, 190, 0,
      0 },
    /* high, small and buzzing */
    { "alien", 1500, 1500, 6, 95, 1250, 30, 25, 0, 0, 0, 170, 45, 1, 16, 0,
      140, 0, 0 },
    /* light and airy, in a hall */
    { "elvish", 1300, 1300, 0, 115, 1100, 90, 45, -1, 0, 35, 0, 0, 1, 16, 0,
      60, 0, 0 },
    /* deep, rough, loud and abrupt: the gate cuts the end of every word, as
     * if each one had an exclamation mark; the low pass takes the metal of
     * the clipping */
    { "warrior", 620, 1700, 0, 85, 860, 0, 0, 5, 0, 0, 0, 0, 1, 16, 190, 60,
      90, 2500 },
    /* very low and slow, breathing, from far away: a dark low pass, a growl
     * and a slow eerie tremble */
    { "grave", 450, 500, 8, 165, 840, 240, 70, 5, 0, 60, 25, 20, 1, 16, 0,
      125, 60, 0 },
    /* slow, flat, sleepy and a little hoarse, muffled */
    { "monday", 760, 180, 0, 160, 960, 0, 0, 2, 0, 15, 0, 0, 1, 16, 150, 60,
      70, 0 },
    /* wide melody, hoarse: rough, driven, some breath; no echo, the
     * owner heard it as reverb */
    { "rockstar", 880, 1700, 0, 95, 980, 0, 0, 7, 0, 25, 0, 0, 1, 16, 260,
      35, 140, 0 },
    /* nothing here: bts_prefs_convert() asks for a boy or a girl (NAR-084) */
    { "child", 1000, 1000, 0, 100, 1000, 0, 0, -1, 0, 0, 0, 0, 1, 16, 0, 100,
      0, 0 },
};

static int lower(int c)
{
    return c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c;
}

int bts_effect_find(const char *name)
{
    int i;

    for (i = 0; i < BTS_EFFECTS; i++) {
        const char *a = name, *b = bts_effects[i].name;

        while (*a != 0 && lower(*a) == *b) {
            a++;
            b++;
        }
        if (*a == 0 && *b == 0)
            return i;
    }
    return BTS_EFFECT_NONE;
}

int bts_effect_cost(const struct bts_effect *e)
{
    int cost = 100;

    if (e->klatt)
        cost = 700;
    if (e->breath)
        cost = cost * 3; /* breath is noise for each formant */
    return cost;
}

int bts_effect_fits(const struct bts_effect *e, long cost_ms)
{
    const int cost = bts_effect_cost(e);

    if (cost == 100)
        return 1;
    /* 80% of real time at most: the rest for the programs and the disk */
    return cost_ms >= 0 && cost_ms * cost / 100 <= 1024L * 80 / 100;
}

/* A quarter of a sine, 32767 at the top. */
static const short quarter[64] = {
    0, 804, 1608, 2410, 3212, 4011, 4808, 5602,
    6393, 7179, 7962, 8739, 9512, 10278, 11039, 11793,
    12539, 13279, 14010, 14732, 15446, 16151, 16846, 17530,
    18204, 18868, 19519, 20159, 20787, 21403, 22005, 22594,
    23170, 23731, 24279, 24811, 25329, 25832, 26319, 26790,
    27245, 27683, 28105, 28510, 28898, 29268, 29621, 29956,
    30273, 30571, 30852, 31113, 31356, 31580, 31785, 31971,
    32137, 32285, 32412, 32521, 32609, 32678, 32728, 32757
};

/* phase: 256 steps a turn */
static long sine(unsigned phase)
{
    const unsigned i = phase & 63;

    switch ((phase >> 6) & 3) {
    case 0: return quarter[i];
    case 1: return i == 0 ? 32767 : quarter[64 - i];
    case 2: return -quarter[i];
    default: return i == 0 ? -32767 : -quarter[64 - i];
    }
}

void bts_filter_start(struct bts_filter *f, const struct bts_effect *effect,
                      long rate)
{
    f->effect = effect;
    if (effect != NULL && effect->ring_percent == 0 && effect->hold <= 1 &&
        effect->bits >= 16 && effect->drive_percent == 0 &&
        effect->gain_percent == 100 && effect->lowpass == 0 &&
        effect->gate == 0)
        f->effect = NULL;
    f->phase = 0;
    /* hz * 2^32 / rate, without 64 bits: hz * 2^16 fits in 32 */
    f->step = 0;
    if (effect != NULL && rate > 0)
        f->step = ((unsigned long)effect->ring_hz << 16) /
                  (unsigned long)rate << 16;
    f->held = 0;
    f->count = 0;
    f->low = 0;
    f->level = 0;
    f->wait = 0;
    f->open = 0;
}

/* x * (3 - x^2) / 2 with x in -1..1: smooth near the top, no corner */
static long soft_clip(long x)
{
    long q;

    if (x > 32767)
        x = 32767;
    else if (x < -32767)
        x = -32767;
    q = x * x >> 15;
    return (x / 2) * (98304 - q) >> 15;
}

void bts_filter_run(struct bts_filter *f, short *samples, long count)
{
    const struct bts_effect *e = f->effect;
    const long ring = e != NULL ? e->ring_percent * 32768L / 100 : 0;
    const long dry = 32768 - ring;
    const int mask = e != NULL && e->bits < 16 ? ~((1 << (16 - e->bits)) - 1)
                                               : ~0;

    if (e == NULL)
        return;
    for (; count > 0; count--, samples++) {
        long s = *samples;

        if (ring) {
            const long wet = s * sine((unsigned)(f->phase >> 24)) >> 15;

            s = (s * dry + wet * ring) >> 15;
            f->phase += f->step;
        }
        if (e->drive_percent)
            s = soft_clip(s * e->drive_percent / 100);
        if (e->lowpass) { /* one pole: low += (s - low) * k / 256 */
            f->low += (s - f->low) * e->lowpass >> 8;
            s = f->low;
        }
        if (e->hold > 1) {
            if (f->count == 0)
                f->held = (int)s;
            f->count = f->count + 1 < e->hold ? f->count + 1 : 0;
            s = f->held;
        }
        if (e->gate) {
            /* the level keeps a peak for 15 ms, longer than a period of the
             * low voice, then falls in about 1.5 ms; the gate opens in 1 ms
             * and closes in 3: a hard end, but no click */
            const long a = s < 0 ? -s : s;

            if (a >= f->level) {
                f->level = a;
                f->wait = 330;
            } else if (f->wait > 0) {
                f->wait--;
            } else {
                f->level -= f->level / 32 + 1;
            }
            if (f->level >= e->gate)
                f->open = f->open + 12 < 256 ? f->open + 12 : 256;
            else
                f->open = f->open > 4 ? f->open - 4 : 0;
            s = s * f->open >> 8;
        }
        s &= mask;
        if (e->gain_percent != 100)
            s = s * e->gain_percent / 100;
        *samples = (short)(s > 32767 ? 32767 : s < -32768 ? -32768 : s);
    }
}
