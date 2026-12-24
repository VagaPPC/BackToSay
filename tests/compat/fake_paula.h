/*
 * fake_paula.h - an audio.device that plays in the time of fake_ahi.h
 *
 * Copyright (C) 2026 BackToSay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 *
 * For tests/vamos/test_paula.c (NAR-090). Four channels; each plays the
 * writes queued to it, one byte a sample, while fake_pass() lets the time
 * pass. Channels may be held by another program, and one may be stolen.
 * What the lowest channel of ours plays is kept. Include it after
 * direct_device.h and call paula_setup().
 */
#ifndef BACKTOSAY_FAKE_PAULA_H
#define BACKTOSAY_FAKE_PAULA_H

#include <devices/audio.h>

#define PAULA_QUEUE 3

/* volatile: the worker changes them, through AbortIO() and SendIO(), while
 * the test reads them; with -O2 gcc kept them in registers across calls. */
static struct IOAudio *volatile paula_queue[4][PAULA_QUEUE]; /* [0] plays */
static volatile long paula_from[4];
static volatile int paula_ours; /* channels allocated to us */
static volatile int paula_others; /* channels held by another program */
static volatile int paula_others_pri; /* at this priority */
static volatile int paula_stopped; /* CMD_STOP until CMD_START */
static volatile int paula_pri, paula_errors, paula_apart;
static volatile UWORD paula_period;
static volatile unsigned long paula_writes;
static BYTE *paula_heard;
static volatile long paula_samples;
static long paula_room;

static int paula_bit(int unit)
{
    return unit == 1 ? 0 : unit == 2 ? 1 : unit == 4 ? 2 : unit == 8 ? 3 : -1;
}

static void paula_end(struct IOAudio *io, LONG error)
{
    io->ioa_Request.io_Error = error;
    ReplyMsg(&io->ioa_Request.io_Message);
}

/* Takes away the first of channel c, and the rest moves up. */
static struct IOAudio *paula_pop(int c)
{
    struct IOAudio *io = paula_queue[c][0];
    int k;

    for (k = 0; k + 1 < PAULA_QUEUE; k++)
        paula_queue[c][k] = paula_queue[c][k + 1];
    paula_queue[c][PAULA_QUEUE - 1] = NULL;
    paula_from[c] = 0;
    return io;
}

static int paula_playing(int c)
{
    return paula_queue[c][0] != NULL;
}

/* 1: the request was ours to answer. */
static int paula_begin(struct IOAudio *io)
{
    struct IORequest *r = &io->ioa_Request;
    const int unit = (int)(ULONG)r->io_Unit;
    ULONG i;
    int c, k;

    r->io_Message.mn_Node.ln_Type = NT_MESSAGE;
    r->io_Error = 0;
    switch (r->io_Command) {
    case ADCMD_ALLOCATE:
        if (!(r->io_Flags & ADIOF_NOWAIT) || paula_ours != 0)
            paula_errors++;
        r->io_Error = ADIOERR_ALLOCFAILED;
        for (i = 0; i < io->ioa_Length; i++) {
            const int m = io->ioa_Data[i] & 15;
            if (m != 0 && (!(m & paula_others) ||
                           r->io_Message.mn_Node.ln_Pri > paula_others_pri)) {
                paula_ours = m;
                paula_others &= ~m;
                paula_pri = r->io_Message.mn_Node.ln_Pri;
                r->io_Unit = (struct Unit *)(ULONG)m;
                io->ioa_AllocKey = 7;
                r->io_Error = 0;
                break;
            }
        }
        break;
    case CMD_STOP:
    case CMD_START:
        if (unit != paula_ours || io->ioa_AllocKey != 7)
            paula_errors++;
        paula_stopped = r->io_Command == CMD_STOP;
        break;
    case CMD_WRITE:
        paula_writes++;
        c = paula_bit(unit);
        if (c < 0 || io->ioa_AllocKey != 7 || io->ioa_Volume != 64 ||
            io->ioa_Cycles != 1 || !(r->io_Flags & ADIOF_PERVOL) ||
            io->ioa_Length == 0 || (io->ioa_Length & 1) ||
            io->ioa_Period < 124) {
            paula_errors++;
            r->io_Error = ADIOERR_NOALLOCATION;
            break;
        }
        if (!(paula_ours & 1 << c)) {
            r->io_Error = ADIOERR_CHANNELSTOLEN;
            break;
        }
        paula_period = io->ioa_Period;
        /* a channel that starts alone, while another of ours plays or not:
         * the two sides would be apart */
        if (!paula_stopped && !paula_playing(c))
            for (k = 0; k < 4; k++)
                if (k != c && (paula_ours & 1 << k) && !paula_playing(k))
                    paula_apart++;
        for (k = 0; k < PAULA_QUEUE && paula_queue[c][k]; k++)
            ;
        if (k == PAULA_QUEUE) {
            paula_errors++;
            break;
        }
        paula_queue[c][k] = io;
        return 1; /* answered when heard */
    default:
        paula_errors++;
        break;
    }
    reply(r);
    return 1;
}

static LONG paula_abort_io(struct IOAudio *io)
{
    int c, k;

    Forbid();
    for (c = 0; c < 4; c++)
        for (k = 0; k < PAULA_QUEUE; k++)
            if (paula_queue[c][k] == io) {
                if (k == 0)
                    paula_pop(c);
                else {
                    for (; k + 1 < PAULA_QUEUE; k++)
                        paula_queue[c][k] = paula_queue[c][k + 1];
                    paula_queue[c][PAULA_QUEUE - 1] = NULL;
                }
                paula_end(io, IOERR_ABORTED);
                Permit();
                return 0;
            }
    Permit();
    return 0;
}

/* CloseDevice(): the channels are free again. */
static void paula_close(void)
{
    int c;

    for (c = 0; c < 4; c++)
        if (paula_playing(c))
            paula_errors++;
    paula_ours = 0;
}

/* Samples until the next write ends; -1 if nothing plays. */
static long paula_left(void)
{
    long n = -1;
    int c;

    if (paula_stopped)
        return -1;
    for (c = 0; c < 4; c++)
        if (paula_playing(c)) {
            const long m = (long)paula_queue[c][0]->ioa_Length - paula_from[c];
            if (n < 0 || m < n)
                n = m;
        }
    return n;
}

static void paula_play(long samples)
{
    int c, lowest = -1;

    if (paula_stopped)
        return;
    for (c = 0; c < 4 && lowest < 0; c++)
        if (paula_ours & 1 << c)
            lowest = c;
    for (c = 0; c < 4; c++) {
        long left = samples;

        while (left > 0 && paula_playing(c)) {
            struct IOAudio *io = paula_queue[c][0];
            long n = (long)io->ioa_Length - paula_from[c], i;

            if (n > left)
                n = left;
            if (c == lowest)
                for (i = 0; i < n; i++, paula_samples++)
                    if (paula_heard && paula_samples < paula_room)
                        paula_heard[paula_samples] =
                            ((BYTE *)io->ioa_Data)[paula_from[c] + i];
            paula_from[c] += n;
            left -= n;
            if (paula_from[c] == (long)io->ioa_Length)
                paula_end(paula_pop(c), 0);
        }
    }
}

/* Another program of a higher priority takes channel c. */
static void paula_steal(int c)
{
    Forbid();
    paula_ours &= ~(1 << c);
    paula_others |= 1 << c;
    while (paula_playing(c))
        paula_end(paula_pop(c), ADIOERR_CHANNELSTOLEN);
    Permit();
}

static void paula_setup(void)
{
    audio_hook = paula_begin;
    audio_abort_hook = paula_abort_io;
    audio_close_hook = paula_close;
    other_left = paula_left;
    other_play = paula_play;
}

#endif
