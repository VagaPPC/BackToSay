/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The effects (NAR-088): their names, when the heavy halves fit, and the
 * filter. The digests must be the same on 68k (make test-vamos-unit). */
#include <stdio.h>
#include <string.h>

#include "effects.h"

#define N 4410 /* 200 ms */

static int failed;
static short buffer[N];

static void same(const char *what, long got, long expected)
{
    if (got != expected) {
        printf("%s: %ld, expected %ld FAILED\n", what, got, expected);
        failed = 1;
    }
}

static unsigned long fnv(const short *s, long n)
{
    unsigned long h = 2166136261UL;

    for (; n > 0; n--, s++) {
        h = ((h ^ ((unsigned)*s & 255)) * 16777619UL) & 0xffffffffUL;
        h = ((h ^ ((unsigned)*s >> 8 & 255)) * 16777619UL) & 0xffffffffUL;
    }
    return h;
}

/* a loud vowel-like wave: 120 Hz with two harmonics, then a quiet end */
static void vowel(void)
{
    long i;

    for (i = 0; i < N; i++) {
        const long t = i % 184; /* 22050 / 120 */
        long s = t < 92 ? t * 600 - 27600 : (183 - t) * 600 - 27600;

        s += (i * 7 % 61 - 30) * 150;
        buffer[i] = (short)(i < N * 3 / 4 ? s : s / 100);
    }
}

static void names(void)
{
    int i;

    for (i = 0; i < BTS_EFFECTS; i++)
        same(bts_effects[i].name, bts_effect_find(bts_effects[i].name), i);
    same("find: any case", bts_effect_find("RockStar"), BTS_EFFECT_ROCK);
    same("find: unknown", bts_effect_find("laser"), BTS_EFFECT_NONE);
    same("find: only a beginning", bts_effect_find("rock"), BTS_EFFECT_NONE);
    same("find: empty", bts_effect_find(""), BTS_EFFECT_NONE);
}

static void heavy(void)
{
    const struct bts_effect *e = bts_effects;

    same("cost: none", bts_effect_cost(&e[BTS_EFFECT_NONE]), 100);
    same("cost: robot", bts_effect_cost(&e[BTS_EFFECT_ROBOT]), 100);
    same("cost: retro, Klatt", bts_effect_cost(&e[BTS_EFFECT_RETRO]), 700);
    same("cost: elvish, breath", bts_effect_cost(&e[BTS_EFFECT_ELVISH]), 300);
    same("fits: light, not measured", bts_effect_fits(&e[BTS_EFFECT_ROBOT],
                                                      -1), 1);
    same("fits: heavy, not measured", bts_effect_fits(&e[BTS_EFFECT_ELVISH],
                                                      -1), 0);
    same("fits: breath, fast", bts_effect_fits(&e[BTS_EFFECT_ELVISH], 270), 1);
    same("fits: breath, slow", bts_effect_fits(&e[BTS_EFFECT_ELVISH], 280), 0);
    same("fits: Klatt, fast", bts_effect_fits(&e[BTS_EFFECT_RETRO], 110), 1);
    same("fits: Klatt, slow", bts_effect_fits(&e[BTS_EFFECT_RETRO], 120), 0);
}

static void filter(void)
{
    struct bts_filter f;
    unsigned long before;
    int i;
    long k;

    vowel();
    before = fnv(buffer, N);
    bts_filter_start(&f, NULL, 22050);
    bts_filter_run(&f, buffer, N);
    same("no effect: the same samples", fnv(buffer, N) == before, 1);
    bts_filter_start(&f, &bts_effects[BTS_EFFECT_NONE], 22050);
    bts_filter_run(&f, buffer, N);
    same("none: the same samples", fnv(buffer, N) == before, 1);
    bts_filter_start(&f, &bts_effects[BTS_EFFECT_MONDAY], 22050);
    same("an effect with a filter keeps it", f.effect != NULL, 1);
    for (i = 0; i < BTS_EFFECTS; i++) {
        memset(buffer, 0, sizeof(buffer));
        bts_filter_start(&f, &bts_effects[i], 22050);
        bts_filter_run(&f, buffer, N);
        for (k = 0; k < N && buffer[k] == 0; k++)
            ;
        same("silence stays silence", k, N);
        vowel();
        bts_filter_start(&f, &bts_effects[i], 22050);
        bts_filter_run(&f, buffer, N / 3); /* in pieces, as the worker */
        bts_filter_run(&f, buffer + N / 3, N - N / 3);
        printf("%s: %08lx\n", bts_effects[i].name, fnv(buffer, N));
    }
    /* the gate of warrior cuts the quiet end */
    vowel();
    bts_filter_start(&f, &bts_effects[BTS_EFFECT_WARRIOR], 22050);
    bts_filter_run(&f, buffer, N);
    for (k = N - 200; k < N && buffer[k] == 0; k++)
        ;
    same("warrior: the quiet end is cut", k, N);
    same("warrior: the loud part is kept", buffer[N / 2] != 0, 1);
}

int main(void)
{
    names();
    heavy();
    filter();
    printf("effects: %s\n", failed ? "FAILED" : "passed");
    return failed;
}
