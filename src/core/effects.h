/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The voice effects of the preferences. Each one is two halves: changes to
 * the espeak-ng voice (made by src/engine/voice_params.c) and a small
 * integer filter on the samples that espeak-ng gives (here). Integers only:
 * the filter runs for every sample, on a 68020 without FPU too. */
#ifndef BACKTOSAY_EFFECTS_H
#define BACKTOSAY_EFFECTS_H

enum {
    BTS_EFFECT_NONE,
    BTS_EFFECT_ROBOT, /* also robotic mode, mode 1 (NAR-073) */
    BTS_EFFECT_RETRO,
    BTS_EFFECT_ALIEN,
    BTS_EFFECT_ELVISH,
    BTS_EFFECT_WARRIOR,
    BTS_EFFECT_GRAVE,
    BTS_EFFECT_MONDAY,
    BTS_EFFECT_ROCK,
    BTS_EFFECT_CHILD, /* the boy or girl of NAR-084: made by the request */
    BTS_EFFECTS
};

/* An effect no in-text command chose: that of the request and of the
 * preferences (NAR-088). */
#define BTS_EFFECT_OWN (-1)

/* The words of the preferences file and of the in-text commands, in the
 * order above (effect_names.c). */
extern const char *const bts_effect_names[BTS_EFFECTS];

/* The effect of a word, any case; -1 if it is none. */
int bts_effect_of_name(const char *name);

struct bts_effect {
    /* the voice */
    int pitch_permille;  /* of the pitch the voice speaks at */
    int range_permille;  /* of its intonation; 0: one tone */
    int flutter;         /* added to the random pitch of espeak-ng */
    int stretch_percent; /* above 100: slower */
    int throat_permille; /* of every formant: above 1000 a smaller head */
    int echo_ms;         /* espeak-ng's echo, at most 248 ms */
    int echo_amp;        /* in 256ths, at most 100 */
    int roughness;       /* 0-7; -1: that of the voice */
    /* heavy halves: left out where the measured speed is not enough */
    int klatt;  /* 0, or the voice source of the Klatt synthesizer, 1-5 */
    int breath; /* 0, or how much breath noise, 1-100 */
    /* the filter */
    int ring_hz;       /* ring modulator: the frequency it multiplies by */
    int ring_percent;  /* how much of the sound goes through it */
    int hold;          /* 1, or keep one sample of each hold: a lower rate */
    int bits;          /* 16, or fewer: a coarser sound */
    int drive_percent; /* 0, or gain before a soft clipping */
    int gain_percent;  /* at the end: about as loud as the plain voice */
    int lowpass;       /* 0, or 1-255: less of the high sounds, lower darker */
    int gate;          /* 0, or the level under which the sound is cut short */
};

extern const struct bts_effect bts_effects[BTS_EFFECTS];

/* The effect named by a word of the preferences, any case; NONE if none
 * (effect_names.c). */
int bts_effect_find(const char *name);

/* How much longer the synthesis takes with the heavy halves of an effect,
 * in percent of the plain voice (100: the same). Measured in Phase 0 on
 * the Vampire: breath about 3 times, the Klatt synthesizer about 7. */
int bts_effect_cost(const struct bts_effect *e);

/* Whether a computer that makes 1024 ms of plain speech in cost_ms can
 * still speak in real time with the heavy halves of e. cost_ms < 0: not
 * measured yet, and then no. */
int bts_effect_fits(const struct bts_effect *e, long cost_ms);

struct bts_filter {
    const struct bts_effect *effect; /* NULL: nothing to do */
    unsigned long phase, step;       /* ring modulator: 2^32 is a turn */
    int held, count;
    long low;   /* the last sample of the low pass */
    long level; /* of the gate: the loudest of the last 15 ms, */
    int wait;   /* samples it is still kept, */
    int open;   /* and the gain of the gate, 0-256 */
};

/* rate: samples a second. effect NULL or NONE: the samples stay as they
 * are. */
void bts_filter_start(struct bts_filter *f, const struct bts_effect *effect,
                      long rate);

/* Changes count samples in place, native byte order. */
void bts_filter_run(struct bts_filter *f, short *samples, long count);

#endif
