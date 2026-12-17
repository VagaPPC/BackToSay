/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Mouth shapes, words and syllables for the programs that read them while the
 * device speaks: docs/compat-contract.md, section 7. Times in milliseconds
 * from the start of the speech. */
#ifndef BACKTOSAY_SPEECH_EVENTS_H
#define BACKTOSAY_SPEECH_EVENTS_H

/* Bits of sync in struct mouth_rb. */
#define BTS_SYNC_MOUTH 1
#define BTS_SYNC_WORD 2
#define BTS_SYNC_SYLLABLE 4

struct bts_event {
    long time;
    unsigned char width, height, sync;
};

struct bts_shape {
    signed char width, height;
};

/* Times must not go back. Every call gives the events up to its time. */
struct bts_events {
    void (*give)(void *user, const struct bts_event *event);
    void *user;
    int wanted;             /* BTS_SYNC_ bits */
    /* internal */
    long frame;             /* when the shape may change again */
    struct bts_shape now, target, glide, given;
    int steps;              /* frames left to reach the target */
    int gliding;
    int new_word;
    int vowel_since_word;   /* see start_word */
    int vowels;             /* in this word */
};

void bts_events_start(struct bts_events *e, int wanted,
                      void (*give)(void *, const struct bts_event *),
                      void *user);
/* Call it before each piece of bts_phonemes_next. */
void bts_events_sentence(struct bts_events *e);
/* A word starts with the next phoneme that is not a pause. */
void bts_events_word(struct bts_events *e);
/* A phoneme starts, with the name that espeak-ng gives it. */
void bts_events_phoneme(struct bts_events *e, long time, const char *name);
/* Nothing new up to this time. */
void bts_events_until(struct bts_events *e, long time);
/* The speech ends here: the mouth closes. */
void bts_events_end(struct bts_events *e, long time);

#endif
