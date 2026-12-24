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
 * so that programs which use the sound chip themselves find it free. On
 * AmigaOS 3 the preferences may choose audio.device instead (NAR-090):
 * paula.c plays the same two slots there. */
#include <devices/ahi.h>
#include <devices/timer.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include <proto/timer.h>

#include <stdlib.h>

#include "internal.h"
#ifdef BTS_PAULA
#include "../os3/paula.h"
static int paula; /* 1: audio.device is open, not AHI */
#else
#define paula 0
#endif

#define RATE 22050       /* of the voice data */
#define CHUNK_SAMPLES 5120 /* 232 ms */
/* Smaller chunks only at the end of a write: AHI plays very short ones
 * badly, and they mean we are already late. */
#define LEAST_SAMPLES 2205 /* 100 ms */

struct chunk {
    struct MinNode node;
    struct job *job;
    long start;   /* place of the first in the sound of the job */
    int from, to; /* samples still to be heard */
    WORD data[CHUNK_SAMPLES];
};

static struct {
    struct AHIRequest *io;
    struct chunk *chunk; /* NULL: free */
} slot[2];

#ifdef __MORPHOS__
struct Library *TimerBase; /* as its header declares it */
#else
struct Device *TimerBase;
#endif
#ifdef __amigaos4__
struct TimerIFace *ITimer;
#endif
static struct timerequest timer; /* the alarm for the next event */
static struct MsgPort *port;
static int timer_open, ahi_open;
static int alarm_set;
static long alarm_for;        /* the sample of the write it rings at */
static int oldest;            /* the slot that is heard now */
static ULONG oldest_start;    /* when it started */
static ULONG ticks_per_s;
static struct MinList ready;
static struct chunk *filling;
static long ahead;
static long need = 2 * CHUNK_SAMPLES;
static struct bts_filter filter; /* of the effect of the voice speaking */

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
    if (OpenDevice((CONST_STRPTR)TIMERNAME, UNIT_MICROHZ,
                   (struct IORequest *)&timer, 0) != 0)
        return 0;
    timer_open = 1;
    TimerBase = (void *)timer.tr_node.io_Device;
#ifdef __amigaos4__
    ITimer = (struct TimerIFace *)GetInterface((struct Library *)TimerBase,
                                               (CONST_STRPTR)"main", 1, NULL);
    if (ITimer == NULL)
        return 0;
    ticks_per_s = ReadEClock(&clock);
    port = AllocSysObjectTags(ASOT_PORT, TAG_DONE);
    if (port == NULL)
        return 0;
    timer.tr_node.io_Message.mn_ReplyPort = port;
    timer.tr_node.io_Message.mn_Length = sizeof(timer);
    slot[0].io = AllocSysObjectTags(ASOT_IOREQUEST, ASOIOR_ReplyPort, port,
                                    ASOIOR_Size, sizeof(struct AHIRequest),
                                    TAG_DONE);
    slot[1].io = AllocSysObjectTags(ASOT_IOREQUEST, ASOIOR_ReplyPort, port,
                                    ASOIOR_Size, sizeof(struct AHIRequest),
                                    TAG_DONE);
#else
    ticks_per_s = ReadEClock(&clock);
    port = CreateMsgPort();
    if (port == NULL)
        return 0;
    timer.tr_node.io_Message.mn_ReplyPort = port;
    timer.tr_node.io_Message.mn_Length = sizeof(timer);
    slot[0].io = CreateIORequest(port, sizeof(struct AHIRequest));
    slot[1].io = CreateIORequest(port, sizeof(struct AHIRequest));
#endif
    return slot[0].io != NULL && slot[1].io != NULL;
}

static void clear_alarm(void)
{
    if (!alarm_set)
        return;
    AbortIO((struct IORequest *)&timer);
    WaitIO((struct IORequest *)&timer);
    alarm_set = 0;
}

/* Rings at one sample of the first write, so many after the present one. */
static void set_alarm(long at, long samples)
{
    /* An alarm cleared wakes us too: never do it without need. */
    if (alarm_set && alarm_for == at && !CheckIO((struct IORequest *)&timer))
        return;
    clear_alarm();
    alarm_for = at;
    timer.tr_node.io_Command = TR_ADDREQUEST;
    timer.tr_time.tv_secs = 0; /* a chunk is shorter */
    timer.tr_time.tv_micro = (samples * 20000 + 440) / 441;
    alarm_set = 1;
    SendIO((struct IORequest *)&timer);
}

void play_end(void)
{
    clear_alarm();
#ifdef __amigaos4__
    FreeSysObject(ASOT_IOREQUEST, slot[0].io);
    FreeSysObject(ASOT_IOREQUEST, slot[1].io);
    FreeSysObject(ASOT_PORT, port);
    if (ITimer != NULL)
        DropInterface((struct Interface *)ITimer);
    ITimer = NULL;
#else
    DeleteIORequest((struct IORequest *)slot[0].io);
    DeleteIORequest((struct IORequest *)slot[1].io);
    DeleteMsgPort(port);
#endif
    if (timer_open)
        CloseDevice((struct IORequest *)&timer);
}

LONG play_open(int unit, int output, const UBYTE *masks, int count,
               int priority)
{
    LONG error;

    if (ahi_open || paula)
        return 0;
#ifdef BTS_PAULA
    if (output == BTS_OUTPUT_AUDIO) {
        error = paula_open(masks, count, priority, port, ticks_per_s);
        paula = error == 0;
        return error;
    }
#else
    (void)output;
    (void)masks;
    (void)count;
    (void)priority;
#endif
    slot[0].io->ahir_Version = 4;
    error = OpenDevice((CONST_STRPTR)AHINAME, (ULONG)unit,
                       (struct IORequest *)slot[0].io, 0);
    if (error != 0) {
        LOG("ahi.device 4 unit %d cannot be opened: error %ld; is AHI "
            "installed and its unit set in the AHI preferences?",
            unit, (long)error);
        return ND_NoAudLib;
    }
    if (log_enabled) {
        const struct Library *d = &slot[0].io->ahir_Std.io_Device->dd_Library;

        LOG("ahi.device %d.%d opened, unit %d, %d Hz", d->lib_Version,
            d->lib_Revision, unit, RATE);
    }
    slot[1].io->ahir_Std.io_Device = slot[0].io->ahir_Std.io_Device;
    slot[1].io->ahir_Std.io_Unit = slot[0].io->ahir_Std.io_Unit;
    slot[1].io->ahir_Version = 4;
    ahi_open = 1;
    return 0;
}

void play_close(void)
{
#ifdef BTS_PAULA
    if (paula)
        paula_close();
    paula = 0;
#endif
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

void play_need(long samples)
{
    need = samples;
}

ULONG play_ticks(void)
{
    return now();
}

long play_ms(ULONG ticks)
{
    return ticks / (ticks_per_s / 1000);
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
        int n = left, copied;
        WORD *to, *first;

        if (filling == NULL) {
            static int short_of_memory; /* logged once until it ends */

            filling = malloc(sizeof(*filling));
            if (filling == NULL) {
                if (!short_of_memory)
                    LOG("write %lu: no memory for the sound, %ld bytes "
                        "free; it waits for what is heard",
                        (unsigned long)job->number,
                        (long)AvailMem(MEMF_ANY));
                short_of_memory = 1;
                break;
            }
            short_of_memory = 0;
            filling->job = job;
            filling->from = filling->to = 0;
            filling->start = job->samples;
            job->chunks++;
        }
        if (n > CHUNK_SAMPLES - filling->to)
            n = CHUNK_SAMPLES - filling->to;
        to = filling->data + filling->to;
        first = to;
        copied = n;
        filling->to += n;
        ahead += n;
        job->samples += n;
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
        bts_filter_run(&filter, first, copied); /* NAR-088 */
        if (filling->to == CHUNK_SAMPLES)
            play_flush();
    }
    return count - left;
}

void play_effect(const struct bts_effect *effect)
{
    bts_filter_start(&filter, effect, RATE);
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
#ifdef BTS_PAULA
    if (paula) {
        slot[i].chunk = c;
        paula_send(i, c->data + c->from, c->to - c->from,
                   slot[!i].chunk == NULL);
        return;
    }
#endif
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

/* The slot has finished, or was aborted. */
static int done(int i)
{
#ifdef BTS_PAULA
    if (paula)
        return paula_done(i);
#endif
    return CheckIO((struct IORequest *)slot[i].io) != NULL;
}

static LONG wait_slot(int i)
{
#ifdef BTS_PAULA
    if (paula)
        return paula_wait(i);
#endif
    return WaitIO((struct IORequest *)slot[i].io);
}

static void abort_slot(int i)
{
#ifdef BTS_PAULA
    if (paula) {
        paula_abort(i);
        return;
    }
#endif
    AbortIO((struct IORequest *)slot[i].io);
}

/* Takes back what AHI has finished. */
static void collect(void)
{
    while (slot[oldest].chunk != NULL && done(oldest)) {
        struct job *job = slot[oldest].chunk->job;
        const LONG error = wait_slot(oldest);

        if (error != 0) {
            /* for example, no free channel and no way to mix; with
             * audio.device, a channel taken by a program of a higher
             * priority */
            job->error = ND_CantAlloc;
            job->actual = 0;
            LOG("write %lu: %s could not play: error %ld",
                (unsigned long)job->number,
                paula ? "audio.device" : "ahi.device", (long)error);
        } else if (slot[!oldest].chunk == NULL && !job->made &&
                   !job->aborted) {
            bts->holes++; /* silence in the middle of the write */
            LOG("write %lu: hole in the sound after %ld ms of it, "
                "%ld ms ready", (unsigned long)job->number,
                (slot[oldest].chunk->start + slot[oldest].chunk->to) * 20 /
                    441, ahead * 20 / 441);
        }
        slot[oldest].chunk->job->heard = slot[oldest].chunk->start +
                                         slot[oldest].chunk->to;
        forget(slot[oldest].chunk);
        slot[oldest].chunk = NULL;
        oldest = !oldest;
        oldest_start = now();
    }
}

/* By the clock, how much of the oldest chunk has been heard. */
static long heard_now(void)
{
    const struct chunk *c = slot[oldest].chunk;
    const ULONG ticks = now() - oldest_start;
    long heard;

    if (ticks > ticks_per_s / 2)
        return c->to - c->from;
    heard = ticks * (RATE / 50) / (ticks_per_s / 50);
    return heard < c->to - c->from ? heard : c->to - c->from;
}

/* Silence at once. What was not heard goes back among the chunks that wait.
 * Not CMD_STOP of AHI: it would stop the other programs too. */
static void halt(void)
{
    struct chunk *c;
    long heard;
    int first, behind;
    LONG error;

    collect();
    if (!play_busy())
        return;
    clear_alarm(); /* the sample it rings at will come later */
    heard = heard_now();
    first = oldest;
    behind = slot[!oldest].chunk != NULL;
    if (behind) /* before the other, or it would start */
        abort_slot(!first);
    abort_slot(first);
    error = wait_slot(first);
    if (behind) {
        wait_slot(!first);
        AddHead((struct List *)&ready, (struct Node *)slot[!oldest].chunk);
        slot[!oldest].chunk = NULL;
    }
    c = slot[oldest].chunk;
    slot[oldest].chunk = NULL;
    /* AHI tells how much was heard only from version 6; audio.device does
     * not, and the clock says it. */
    if (error == 0)
        heard = c->to - c->from;
    else if (!paula &&
             slot[first].io->ahir_Std.io_Device->dd_Library.lib_Version >= 6)
        heard = slot[first].io->ahir_Std.io_Actual / 2;
    c->job->heard = c->start + c->from + heard;
    if (heard >= c->to - c->from) {
        forget(c);
    } else {
        c->from += heard;
        ahead -= heard;
        AddHead((struct List *)&ready, (struct Node *)c);
    }
}

/* A write that has more sound to make, after what is ready. */
static int more_coming(void)
{
    struct job *job;

    for (job = FIRST(&bts->jobs); IS_NODE(job); job = NEXT(job))
        if (!job->made && !job->aborted)
            return 1;
    return 0;
}

/* Gives AHI all it can take. At the start it waits until play_need() samples
 * are ready, unless no more is coming: speak.c knows how fast this computer
 * makes them. When AHI is about to run out, a chunk goes even if not full. */
void play_pump(int making)
{
    struct chunk *c;
    int i;

    collect();
    if (bts->stopped) {
        halt();
        return;
    }
    making |= more_coming();
    if (!play_busy() && making && ahead < need)
        return;
    if (!IS_NODE(FIRST(&ready)) && slot[!oldest].chunk == NULL &&
        (!making || (filling != NULL && filling->to >= LEAST_SAMPLES)))
        play_flush();
    for (i = play_busy() ? !oldest : 0;
         slot[i].chunk == NULL &&
         (c = (struct chunk *)RemHead((struct List *)&ready)) != NULL; i = !i)
        send(i, c);
}

/* The events of the first write, up to the sample that is heard now. An event
 * of the next chunk needs no alarm: AHI wakes us when that one starts. */
void play_tell(void)
{
    struct job *job = FIRST(&bts->jobs);
    const struct chunk *c = slot[oldest].chunk;
    long heard, next;

    if (!IS_NODE(job) || !job->wanted)
        return;
    if (c == NULL || c->job != job) {
        events_heard(job, job->heard);
        return;
    }
    heard = c->start + c->from + heard_now();
    next = events_heard(job, heard);
    if (next >= 0 && next < c->start + c->to)
        set_alarm(next, next - heard);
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
