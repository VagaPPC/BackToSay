/*
 * fake_ahi.h - an ahi.device without sound, for tests in vamos
 *
 * Copyright (C) 2026 BackToSay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 *
 * The time passes only when the test calls fake_pass(), so a test decides at
 * which sample something happens. What was heard is kept. A timer.device with
 * the same clock is here too.
 */
#ifndef BACKTOSAY_FAKE_AHI_H
#define BACKTOSAY_FAKE_AHI_H

#include <string.h>

#include <devices/ahi.h>
#include <devices/timer.h>
#include <exec/errors.h>
#include <proto/exec.h>

/* The jump table grows down from the library base: entry 5 is at -6. */
static struct {
    struct { UWORD jmp; APTR function; } __attribute__((packed)) vector[6];
    struct Library lib;
} ahi;
/* The time passes only when the test says so, with ahi_play() or fake_pass().
 * It is counted in samples, and timer.device uses the same clock. */
static ULONG fake_now;
static struct {
    struct { UWORD jmp; APTR function; } __attribute__((packed)) vector[10];
    struct Library lib;
} fake_timer;
static struct timerequest *timer_waits;
static ULONG timer_end;
static int ahi_missing;          /* 1: OpenDevice() fails */
static int ahi_busy;             /* 1: it opens, but plays nothing */
static int ahi_opened;
static int ahi_errors;           /* requests that AHI would not like */
static unsigned long ahi_writes;
static long ahi_first;           /* bytes of the first write after silence */
static struct AHIRequest *ahi_now[3]; /* heard now, linked to it, NULL */
static long ahi_from;            /* bytes of the first already heard */
static WORD *ahi_heard;          /* NULL: not kept */
static long ahi_samples, ahi_room;
/* Another device that plays in the same time (fake_paula.h): samples until
 * its next write ends, -1 if it is silent; and play so many. */
static long (*other_left)(void);
static void (*other_play)(long samples);

static LONG ahi_open(struct IORequest *io)
{
    io->io_Device = (struct Device *)&ahi.lib;
    io->io_Unit = NULL;
    io->io_Error = ahi_missing ? IOERR_OPENFAIL : 0;
    ahi_opened += !ahi_missing;
    return io->io_Error;
}

static void ahi_hear(const struct AHIRequest *io, long from, long bytes)
{
    long i;

    for (i = 0; i < bytes / 2; i++, ahi_samples++)
        if (ahi_heard && ahi_samples < ahi_room)
            ahi_heard[ahi_samples] = ((WORD *)io->ahir_Std.io_Data)[from / 2 + i];
}

static void ahi_end(struct AHIRequest *io, LONG error, long bytes)
{
    io->ahir_Std.io_Error = error;
    io->ahir_Std.io_Actual = bytes;
    ReplyMsg(&io->ahir_Std.io_Message);
}

static void ahi_begin(struct AHIRequest *io __asm("a1"))
{
    const int i = ahi_now[0] ? ahi_now[1] ? 2 : 1 : 0;

    io->ahir_Std.io_Message.mn_Node.ln_Type = NT_MESSAGE;
    ahi_writes++;
    if (io->ahir_Std.io_Command != CMD_WRITE || io->ahir_Type != AHIST_M16S ||
        io->ahir_Frequency != 22050 || io->ahir_Std.io_Length == 0 ||
        (io->ahir_Std.io_Length & 1) || i == 2 || ahi_opened != 1 ||
        (i == 1 && io->ahir_Link != ahi_now[0]))
        ahi_errors++;
    if (ahi_busy) {
        ahi_end(io, IOERR_UNITBUSY, 0);
        return;
    }
    if (i == 0)
        ahi_first = io->ahir_Std.io_Length;
    if (i < 2)
        ahi_now[i] = io;
    else
        ahi_end(io, IOERR_UNITBUSY, 0);
}

static LONG ahi_abort(struct AHIRequest *io __asm("a1"))
{
    long heard = 0;

    Forbid();
    if (ahi_now[0] == io) {
        heard = ahi_from;
        ahi_from = 0;
        ahi_now[0] = ahi_now[1];
        ahi_now[1] = NULL;
        ahi_end(io, IOERR_ABORTED, heard);
    } else if (ahi_now[1] == io) {
        ahi_now[1] = NULL;
        ahi_end(io, IOERR_ABORTED, 0);
    }
    Permit();
    return 0;
}

/* Lets so many samples be heard. Returns how many there were. */
static inline long ahi_play(long samples)
{
    long done = 0;

    while (samples > 0) {
        struct AHIRequest *io;
        long n;

        Forbid();
        io = ahi_now[0];
        if (io != NULL) {
            n = io->ahir_Std.io_Length - ahi_from;
            if (n > samples * 2)
                n = samples * 2;
            ahi_hear(io, ahi_from, n);
            ahi_from += n;
            samples -= n / 2;
            done += n / 2;
            if (ahi_from == (long)io->ahir_Std.io_Length) {
                ahi_now[0] = ahi_now[1];
                ahi_now[1] = NULL;
                ahi_from = 0;
                ahi_end(io, 0, io->ahir_Std.io_Length);
            }
        }
        Permit();
        if (io == NULL)
            break;
    }
    return done;
}

static void timer_begin(struct timerequest *io __asm("a1"))
{
    io->tr_node.io_Message.mn_Node.ln_Type = NT_MESSAGE;
    if (timer_waits || io->tr_node.io_Command != TR_ADDREQUEST ||
        io->tr_time.tv_secs != 0 || io->tr_time.tv_micro > 1000000)
        ahi_errors++;
    timer_end = fake_now + io->tr_time.tv_micro * 441 / 20000;
    timer_waits = io;
}

static void timer_reply(LONG error)
{
    struct timerequest *io = timer_waits;

    timer_waits = NULL;
    io->tr_node.io_Error = error;
    ReplyMsg(&io->tr_node.io_Message);
}

static LONG timer_abort(struct timerequest *io __asm("a1"))
{
    Forbid();
    if (timer_waits == io)
        timer_reply(IOERR_ABORTED);
    Permit();
    return 0;
}

static ULONG timer_clock(struct EClockVal *clock __asm("a0"))
{
    clock->ev_hi = 0;
    clock->ev_lo = fake_now * 32;
    return 22050 * 32; /* 705600, the one of a PAL Amiga is 709379 */
}

/* Lets the time pass until the next sound or alarm ends, or at most so many
 * samples. Returns how many, 0 if nothing is on its way. */
static inline long fake_pass(long most)
{
    long n = most, other;

    Forbid();
    other = other_left ? other_left() : -1;
    if (other >= 0 && other < n)
        n = other;
    if (timer_waits && (long)(timer_end - fake_now) < n)
        n = timer_end - fake_now;
    if (ahi_now[0] &&
        ((long)ahi_now[0]->ahir_Std.io_Length - ahi_from) / 2 < n)
        n = (ahi_now[0]->ahir_Std.io_Length - ahi_from) / 2;
    if (!timer_waits && !ahi_now[0] && other < 0)
        n = 0;
    ahi_play(n);
    if (other_play)
        other_play(n);
    fake_now += n;
    if (timer_waits && (long)(timer_end - fake_now) <= 0) {
        timer_reply(0);
        n += n == 0;
    }
    Permit();
    return n;
}

static ULONG ahi_nothing(void) { return 0; }

static void ahi_setup(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        ahi.vector[i].jmp = 0x4ef9;
        ahi.vector[i].function = (APTR)ahi_nothing;
    }
    ahi.vector[1].function = (APTR)ahi_begin; /* -30 */
    ahi.vector[0].function = (APTR)ahi_abort; /* -36 */
    ahi.lib.lib_Node.ln_Name = (char *)AHINAME;
    ahi.lib.lib_Version = 6; /* tells how much was heard */
    for (i = 0; i < 10; i++) {
        fake_timer.vector[i].jmp = 0x4ef9;
        fake_timer.vector[i].function = (APTR)ahi_nothing;
    }
    fake_timer.vector[5].function = (APTR)timer_begin;
    fake_timer.vector[4].function = (APTR)timer_abort;
    fake_timer.vector[0].function = (APTR)timer_clock; /* -60 */
    CacheClearU();
}

#endif
