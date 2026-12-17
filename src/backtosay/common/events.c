/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */


/* Mouth shapes, words and syllables for the programs that read them. The
 * worker prepares them with the sound and keeps them in the write, with the
 * sample where each belongs; play.c tells when that sample is heard. */
#include <proto/exec.h>

#include <stdlib.h>

#include "internal.h"

#define BLOCK 30
#define KEEP (22050L * 30 / 1000) /* samples: about one frame of the original */

struct event_block {
    struct MinNode node;
    int first, count;
    struct {
        long at;
        UBYTE width, height, sync;
    } event[BLOCK];
};

static void keep(void *user, const struct bts_event *event)
{
    struct job *job = user;
    struct event_block *b = (struct event_block *)job->blocks.mlh_TailPred;

    if (!IS_NODE(FIRST(&job->blocks)) || b->count == BLOCK) {
        b = calloc(1, sizeof(*b));
        if (b == NULL)
            return; /* the voice matters more than the mouth */
        AddTail((struct List *)&job->blocks, (struct Node *)b);
    }
    b->event[b->count].at = event->time * 441 / 20;
    b->event[b->count].width = event->width;
    b->event[b->count].height = event->height;
    b->event[b->count].sync = event->sync;
    b->count++;
}

void events_start(struct job *job)
{
    const struct narrator_rb *io = job->io;

    new_list(&job->blocks);
    if (io->mouths)
        job->wanted |= BTS_SYNC_MOUTH;
    if (io->flags & NDF_WORDSYNC)
        job->wanted |= BTS_SYNC_WORD;
    if (io->flags & NDF_SYLSYNC)
        job->wanted |= BTS_SYNC_SYLLABLE;
    bts_events_start(&job->events, job->wanted, keep, job);
}

static void drop_first(struct job *job)
{
    free(RemHead((struct List *)&job->blocks));
}

void events_free(struct job *job)
{
    while (IS_NODE(FIRST(&job->blocks)))
        drop_first(job);
}

/* So many samples of the write have been heard: the present shape changes and
 * a read may be answered. Returns the sample of the next change, -1 if there
 * is none yet. */
long events_heard(struct job *job, long heard)
{
    struct event_block *b;
    long next = -1;
    int changed = 0, first = job->shape == 0;

    if (!job->wanted || heard < 0)
        return -1;
    Forbid();
    if (job->sync && heard - job->sync_at >= KEEP)
        job->sync = 0; /* nobody was reading: NAR-054 */
    while (IS_NODE(b = FIRST(&job->blocks))) {
        if (b->first == b->count) {
            if (b->count < BLOCK)
                break;
            drop_first(job);
            continue;
        }
        if (b->event[b->first].at > heard) {
            next = b->event[b->first].at;
            break;
        }
        job->shape = b->event[b->first].width << 4 | b->event[b->first].height;
        if (b->event[b->first].sync & ~BTS_SYNC_MOUTH) {
            job->sync |= b->event[b->first].sync & ~BTS_SYNC_MOUTH;
            job->sync_at = b->event[b->first].at;
        }
        b->first++;
        changed = 1;
        if (first) { /* the mouth at rest, even before a vowel: NAR-038 */
            next = heard + 1;
            break;
        }
    }
    if (changed)
        bts_give_event(bts);
    if (job->sync && (next < 0 || next > job->sync_at + KEEP))
        next = job->sync_at + KEEP;
    Permit();
    return next;
}
