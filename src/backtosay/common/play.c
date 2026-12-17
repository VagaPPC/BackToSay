/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Sound from memory to ahi.device. The worker makes it faster than it is
 * heard, in chunks: two are always at AHI, one linked to the other, and the
 * rest waits here. The device is open only while there is something to say,
 * so that programs which use the sound chip themselves find it free. */
#include <devices/ahi.h>
#include <devices/timer.h>
#include <proto/exec.h>
#include <proto/timer.h>

#include <stdlib.h>

#include "internal.h"

#define RATE 22050       /* of the voice data */
#define CHUNK_SAMPLES 5120 /* 232 ms */

struct chunk {
    struct MinNode node;
    struct job *job;
    int from, to; /* samples still to be heard */
    WORD data[CHUNK_SAMPLES];
};

static struct {
    struct AHIRequest *io;
    struct chunk *chunk; /* NULL: free */
} slot[2];

struct Device *TimerBase;
static struct timerequest timer;
static struct MsgPort *port;
static int timer_open, ahi_open;
static int oldest;            /* the slot that is heard now */
static ULONG oldest_start;    /* when it started */
static ULONG ticks_per_ms;
static struct MinList ready;
static struct chunk *filling;
static long ahead;

static ULONG now(void)
{
    struct EClockVal clock;

    ReadEClock(&clock);
    return clock.ev_lo;
}

int play_start(void)
{
    struct EClockVal clock;

    new_list(&ready);
    if (OpenDevice((CONST_STRPTR)TIMERNAME, UNIT_VBLANK,
                   (struct IORequest *)&timer, 0) != 0)
        return 0;
    timer_open = 1;
    TimerBase = timer.tr_node.io_Device;
    ticks_per_ms = ReadEClock(&clock) / 1000;
    port = CreateMsgPort();
    if (port == NULL)
        return 0;
    slot[0].io = CreateIORequest(port, sizeof(struct AHIRequest));
    slot[1].io = CreateIORequest(port, sizeof(struct AHIRequest));
    return slot[0].io != NULL && slot[1].io != NULL;
}

void play_end(void)
{
    DeleteIORequest(slot[0].io);
    DeleteIORequest(slot[1].io);
    DeleteMsgPort(port);
    if (timer_open)
        CloseDevice((struct IORequest *)&timer);
}

int play_open(void)
{
    if (ahi_open)
        return 1;
    slot[0].io->ahir_Version = 4;
    if (OpenDevice((CONST_STRPTR)AHINAME, AHI_DEFAULT_UNIT,
                   (struct IORequest *)slot[0].io, 0) != 0)
        return 0;
    slot[1].io->ahir_Std.io_Device = slot[0].io->ahir_Std.io_Device;
    slot[1].io->ahir_Std.io_Unit = slot[0].io->ahir_Std.io_Unit;
    slot[1].io->ahir_Version = 4;
    ahi_open = 1;
    return 1;
}

void play_close(void)
{
    if (ahi_open)
        CloseDevice((struct IORequest *)slot[0].io);
    ahi_open = 0;
}

ULONG play_signal(void)
{
    return 1UL << port->mp_SigBit;
}

long play_ahead(void)
{
    return ahead;
}

int play_busy(void)
{
    return slot[oldest].chunk != NULL;
}

static void forget(struct chunk *c)
{
    ahead -= c->to - c->from;
    c->job->chunks--;
    free(c);
}

/* Samples of espeak-ng: 16 bits, low byte first on every CPU. */
int play_add(struct job *job, const unsigned char *samples, int count)
{
    int left = count;

    while (left > 0) {
        int n = left;
        WORD *to;

        if (filling == NULL) {
            filling = malloc(sizeof(*filling));
            if (filling == NULL)
                break;
            filling->job = job;
            filling->from = filling->to = 0;
            job->chunks++;
        }
        if (n > CHUNK_SAMPLES - filling->to)
            n = CHUNK_SAMPLES - filling->to;
        to = filling->data + filling->to;
        filling->to += n;
        ahead += n;
        left -= n;
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        for (; n > 0; n--, samples += 2) {
            UWORD v = *(const UWORD *)samples;
            *to++ = (WORD)(v << 8 | v >> 8);
        }
#else
        CopyMem((APTR)samples, to, n * 2);
        samples += n * 2;
#endif
        if (filling->to == CHUNK_SAMPLES)
            play_flush();
    }
    return count - left;
}

void play_flush(void)
{
    if (filling != NULL)
        AddTail((struct List *)&ready, (struct Node *)filling);
    filling = NULL;
}

static void send(int i, struct chunk *c)
{
    struct AHIRequest *io = slot[i].io;

    if (slot[!i].chunk == NULL) {
        oldest = i;
        oldest_start = now();
    }
    io->ahir_Std.io_Message.mn_Node.ln_Pri = 75; /* "speech" in the AHI guide */
    io->ahir_Std.io_Command = CMD_WRITE;
    io->ahir_Std.io_Data = c->data + c->from;
    io->ahir_Std.io_Length = (c->to - c->from) * 2;
    io->ahir_Std.io_Offset = 0;
    io->ahir_Type = AHIST_M16S;
    io->ahir_Frequency = RATE;
    io->ahir_Volume = 0x10000;
    io->ahir_Position = 0x8000;
    io->ahir_Link = slot[!i].chunk ? slot[!i].io : NULL;
    slot[i].chunk = c;
    SendIO((struct IORequest *)io);
}

/* Takes back what AHI has finished. */
static void collect(void)
{
    while (slot[oldest].chunk != NULL &&
           CheckIO((struct IORequest *)slot[oldest].io)) {
        if (WaitIO((struct IORequest *)slot[oldest].io) != 0) {
            /* for example, no free channel and no way to mix */
            slot[oldest].chunk->job->error = ND_CantAlloc;
            slot[oldest].chunk->job->actual = 0;
        }
        forget(slot[oldest].chunk);
        slot[oldest].chunk = NULL;
        oldest = !oldest;
        oldest_start = now();
    }
}

/* Silence at once. What was not heard goes back among the chunks that wait.
 * Not CMD_STOP of AHI: it would stop the other programs too. */
static void halt(void)
{
    struct AHIRequest *io, *next;
    struct chunk *c;
    ULONG ms;
    long heard;

    collect();
    if (!play_busy())
        return;
    ms = (now() - oldest_start) / ticks_per_ms;
    io = slot[oldest].io;
    next = slot[!oldest].chunk ? slot[!oldest].io : NULL;
    if (next != NULL) /* before the other, or it would start */
        AbortIO((struct IORequest *)next);
    AbortIO((struct IORequest *)io);
    WaitIO((struct IORequest *)io);
    if (next != NULL) {
        WaitIO((struct IORequest *)next);
        AddHead((struct List *)&ready, (struct Node *)slot[!oldest].chunk);
        slot[!oldest].chunk = NULL;
    }
    c = slot[oldest].chunk;
    slot[oldest].chunk = NULL;
    /* AHI tells how much was heard only from version 6. */
    if (io->ahir_Std.io_Error == 0)
        heard = CHUNK_SAMPLES;
    else if (io->ahir_Std.io_Device->dd_Library.lib_Version >= 6)
        heard = io->ahir_Std.io_Actual / 2;
    else
        heard = ms > 1000 ? CHUNK_SAMPLES : (long)ms * RATE / 1000;
    if (heard >= c->to - c->from) {
        forget(c);
    } else {
        c->from += heard;
        ahead -= heard;
        AddHead((struct List *)&ready, (struct Node *)c);
    }
}

/* Gives AHI all it can take. At the start it waits for two chunks, unless
 * there is no more to come, or a slow computer would leave a hole after the
 * first. */
void play_pump(int making)
{
    struct chunk *c;
    int i;

    collect();
    if (bts->stopped) {
        halt();
        return;
    }
    c = FIRST(&ready);
    if (!IS_NODE(c) || (!play_busy() && making && !IS_NODE(NEXT(c))))
        return;
    for (i = play_busy() ? !oldest : 0;
         slot[i].chunk == NULL &&
         (c = (struct chunk *)RemHead((struct List *)&ready)) != NULL; i = !i)
        send(i, c);
}

/* The write was aborted: none of its sound may be heard any more. */
void play_drop(struct job *job)
{
    struct chunk *c, *next;

    if (filling != NULL && filling->job == job) {
        forget(filling);
        filling = NULL;
    }
    if (job->chunks == 0)
        return;
    if ((slot[0].chunk && slot[0].chunk->job == job) ||
        (slot[1].chunk && slot[1].chunk->job == job))
        halt();
    for (c = FIRST(&ready); (next = NEXT(c)) != NULL; c = next)
        if (c->job == job) {
            Remove((struct Node *)c);
            forget(c);
        }
}
