/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include "speech_events.h"

#include <stddef.h>
#include <string.h>

#include "espeak_phonemes.h"

#define FRAME 30 /* ms between two shapes */

static const struct bts_shape rest = { 10, 0 };

/* Our own shapes, drawn from how each sound is made, on the scale of the
 * original: closed lips are 10 wide and 0 high, spread lips go up to 14, round
 * lips down to 4, the widest opening is 15. A second shape is for vowels that
 * move. Sounds made behind the lips are not here: the mouth stays as it is. */
static const struct {
    char name[3];
    struct bts_shape shape, glide;
} shapes[] = {
    { "AA", { 12, 14 }, { 0, 0 } },  { "AE", { 13, 14 }, { 0, 0 } },
    { "AH", { 11, 9 }, { 0, 0 } },   { "AO", { 9, 12 }, { 0, 0 } },
    { "AW", { 12, 13 }, { 6, 5 } },  { "AX", { 11, 7 }, { 0, 0 } },
    { "AY", { 12, 14 }, { 13, 8 } }, { "EH", { 13, 10 }, { 0, 0 } },
    { "ER", { 8, 6 }, { 0, 0 } },    { "EY", { 13, 10 }, { 14, 7 } },
    { "IH", { 13, 8 }, { 0, 0 } },   { "IX", { 12, 7 }, { 0, 0 } },
    { "IY", { 14, 8 }, { 0, 0 } },   { "OW", { 7, 7 }, { 5, 4 } },
    { "OY", { 8, 10 }, { 13, 8 } },  { "UH", { 8, 6 }, { 0, 0 } },
    { "UL", { 11, 6 }, { 0, 0 } },   { "UM", { 11, 6 }, { 10, 0 } },
    { "UN", { 11, 6 }, { 0, 0 } },   { "UW", { 4, 3 }, { 0, 0 } },
    { "B", { 10, 0 }, { 0, 0 } },    { "P", { 10, 0 }, { 0, 0 } },
    { "M", { 10, 0 }, { 0, 0 } },    { "F", { 9, 2 }, { 0, 0 } },
    { "V", { 9, 2 }, { 0, 0 } },     { "W", { 4, 2 }, { 0, 0 } },
    { "R", { 7, 5 }, { 0, 0 } },     { "Y", { 12, 5 }, { 0, 0 } },
    { "L", { 10, 6 }, { 0, 0 } },    { "T", { 10, 5 }, { 0, 0 } },
    { "D", { 10, 5 }, { 0, 0 } },    { "N", { 10, 5 }, { 0, 0 } },
    { "S", { 11, 4 }, { 0, 0 } },    { "Z", { 11, 4 }, { 0, 0 } },
    { "TH", { 10, 5 }, { 0, 0 } },   { "DH", { 10, 5 }, { 0, 0 } },
    { "SH", { 7, 5 }, { 0, 0 } },    { "ZH", { 7, 5 }, { 0, 0 } },
    { "CH", { 7, 5 }, { 0, 0 } },    { "J", { 7, 5 }, { 0, 0 } },
};

static void give(struct bts_events *e, long time, int sync)
{
    struct bts_event event;

    if (e->now.width != e->given.width || e->now.height != e->given.height)
        sync |= BTS_SYNC_MOUTH;
    sync &= e->wanted;
    if (sync == 0)
        return;
    e->given = e->now;
    event.time = time;
    event.width = e->now.width;
    event.height = e->now.height;
    event.sync = sync;
    e->give(e->user, &event);
}

static void go_to(struct bts_events *e, struct bts_shape shape, int steps)
{
    e->target = shape;
    e->steps = steps;
    e->gliding = 0;
}

void bts_events_start(struct bts_events *e, int wanted,
                      void (*give_event)(void *, const struct bts_event *),
                      void *user)
{
    e->give = give_event;
    e->user = user;
    e->wanted = wanted;
    e->frame = 0;
    e->now = e->target = rest;
    e->given.width = -1; /* the first shape is always given */
    e->given.height = -1;
    e->steps = 0;
    e->gliding = 0;
    e->vowels = 0;
    e->new_word = 0;
    bts_events_sentence(e);
}

void bts_events_sentence(struct bts_events *e)
{
    e->vowel_since_word = 1;
}

static void step(struct bts_events *e)
{
    if (e->steps > 0) {
        e->now.width += (e->target.width - e->now.width) / e->steps;
        e->now.height += (e->target.height - e->now.height) / e->steps;
        e->steps--;
    } else if (e->gliding) {
        go_to(e, e->glide, 3);
    }
}

void bts_events_until(struct bts_events *e, long time)
{
    for (; e->frame <= time; e->frame += FRAME) {
        step(e);
        give(e, e->frame, 0);
    }
}

/* As the original does, a word is not announced when no vowel was spoken after
 * the last one: "S AH" is one word and two syllables. */
static void start_word(struct bts_events *e, long time)
{
    give(e, time, e->vowel_since_word ? BTS_SYNC_SYLLABLE | BTS_SYNC_WORD
                                      : BTS_SYNC_SYLLABLE);
    e->new_word = 0;
    e->vowel_since_word = 0;
    e->vowels = 0;
}

void bts_events_word(struct bts_events *e)
{
    e->new_word = 1;
}

void bts_events_phoneme(struct bts_events *e, long time, const char *name)
{
    const char *sound;
    int is_vowel = 0;
    size_t i;

    bts_events_until(e, time);
    sound = bts_narrator_phoneme(name, &is_vowel);
    if (sound == NULL) {
        /* the long pauses; the short ones are part of the sounds */
        if (name[0] == '_' && name[1] == ':')
            go_to(e, rest, 2);
        return;
    }
    for (i = 0; i < sizeof(shapes) / sizeof(shapes[0]); i++) {
        if (strcmp(shapes[i].name, sound) == 0) {
            /* Closed lips at once, a vowel slowly. The first step is now:
             * in fast speech a sound can last less than a frame. */
            go_to(e, shapes[i].shape,
                  shapes[i].shape.height == 0 ? 1 : is_vowel ? 3 : 2);
            e->glide = shapes[i].glide;
            e->gliding = e->glide.width != 0;
            step(e);
            e->frame = time + FRAME;
            break;
        }
    }
    if (e->new_word)
        start_word(e, time);
    if (is_vowel) {
        /* the first syllable came with the word */
        if (e->vowels++ > 0)
            give(e, time, BTS_SYNC_SYLLABLE);
        e->vowel_since_word = 1;
    }
    give(e, time, 0); /* the shape, if nothing gave it yet */
}

void bts_events_end(struct bts_events *e, long time)
{
    bts_events_until(e, time);
    e->now = rest;
    e->steps = 0;
    e->gliding = 0;
    give(e, time, 0);
}
