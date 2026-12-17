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
 * A sound ends at once or, with ahi_by_hand set, when ahi_play() has been
 * called for all its samples: so a test decides at which sample something
 * happens. It keeps what was heard.
 */
#ifndef BACKTOSAY_FAKE_AHI_H
#define BACKTOSAY_FAKE_AHI_H

#include <string.h>

#include <devices/ahi.h>
#include <exec/errors.h>
#include <proto/exec.h>

/* The jump table grows down from the library base: entry 5 is at -6. */
static struct {
    struct { UWORD jmp; APTR function; } __attribute__((packed)) vector[6];
    struct Library lib;
} ahi;
static int ahi_by_hand;
static int ahi_missing;          /* 1: OpenDevice() fails */
static int ahi_busy;             /* 1: it opens, but plays nothing */
static int ahi_opened;
static int ahi_errors;           /* requests that AHI would not like */
static unsigned long ahi_writes;
static struct AHIRequest *ahi_now[3]; /* heard now, linked to it, NULL */
static long ahi_from;            /* bytes of the first already heard */
static WORD *ahi_heard;          /* NULL: not kept */
static long ahi_samples, ahi_room;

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
    if (ahi_by_hand && i < 2) {
        ahi_now[i] = io;
        return;
    }
    ahi_hear(io, 0, io->ahir_Std.io_Length);
    ahi_end(io, 0, io->ahir_Std.io_Length);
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
    CacheClearU();
}

#endif
