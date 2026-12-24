/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Sound to audio.device, the Paula chip, for an Amiga without AHI or by
 * choice (NAR-090). play.c keeps the chunks and the timing; here each of its
 * two slots becomes one write per channel, 8 bits, from Chip RAM. The
 * channels are those the request asks in its masks, at the priority of the
 * request, as the original narrator allocates them: a program that plays on
 * the other ones keeps them. audio.device queues the writes of a channel
 * and plays them one after the other, so the slot behind needs no link.
 * Each slot has its own buffer: a write comes back only when it has been
 * heard, so its buffer is free again then.
 * Every request goes through BeginIO(), never SendIO() or DoIO(): exec
 * clears io_Flags in those, and audio.device needs ADIOF_PERVOL (without it
 * no volume and no period are loaded: the voice was silent on the Vampire)
 * and ADIOF_NOWAIT (without it ADCMD_ALLOCATE may wait for ever). */
#include <devices/audio.h>
#include <exec/memory.h>
#include <proto/exec.h>

#include "internal.h"
#include "paula.h"

#define CHANNELS 4

static struct IOAudio control; /* the allocation, CMD_STOP and CMD_START */
static struct {
    struct IOAudio io[CHANNELS];
    int used;
} slot[2];
static BYTE *buffer[2]; /* one a slot, in Chip RAM: Paula reads only there */
static int opened, channels; /* channels: bits of the allocation */
static UWORD period;

/* BeginIO() of the device, as amiga.lib's: the flags stay as they are. */
static void begin_io(struct IOAudio *io)
{
    register struct IORequest *a1 __asm("a1") = &io->ioa_Request;
    register struct Device *a6 __asm("a6") = io->ioa_Request.io_Device;

    __asm volatile("jsr -30(%%a6)" : "+r"(a1) : "r"(a6)
                   : "d0", "d1", "a0", "cc", "memory");
}

/* A request that ends at once, with its own flags. */
static LONG do_io(struct IOAudio *io, UBYTE flags)
{
    io->ioa_Request.io_Flags = IOF_QUICK | flags;
    begin_io(io);
    if (!(io->ioa_Request.io_Flags & IOF_QUICK))
        WaitIO((struct IORequest *)io);
    return io->ioa_Request.io_Error;
}

/* 0, ND_NoAudLib or ND_CantAlloc. The channels stay ours until
 * paula_close(): a request with other masks uses them too. */
LONG paula_open(const UBYTE *masks, int count, int priority,
                struct MsgPort *port, ULONG eclock)
{
    int i;

    if (opened)
        return 0;
    if (masks == NULL || count <= 0)
        return ND_CantAlloc;
    control.ioa_Request.io_Message.mn_ReplyPort = port;
    control.ioa_Request.io_Message.mn_Length = sizeof(control);
    control.ioa_Request.io_Message.mn_Node.ln_Pri = (BYTE)priority;
    control.ioa_Length = 0; /* no allocation in the open: it would wait */
    if (OpenDevice((CONST_STRPTR)AUDIONAME, 0,
                   (struct IORequest *)&control, 0) != 0) {
        LOG("audio.device cannot be opened");
        return ND_NoAudLib;
    }
    opened = 1;
    control.ioa_Request.io_Command = ADCMD_ALLOCATE;
    control.ioa_Data = (UBYTE *)masks;
    control.ioa_Length = (ULONG)count;
    if (do_io(&control, ADIOF_NOWAIT) != 0) {
        LOG("audio.device: no channels free for the %d masks of the write, "
            "priority %d", count, priority);
        paula_close();
        return ND_CantAlloc;
    }
    channels = (int)(ULONG)control.ioa_Request.io_Unit & 15;
    for (i = 0; i < 2; i++) {
        buffer[i] = AllocMem(PAULA_ROOM, MEMF_CHIP);
        if (buffer[i] == NULL) {
            LOG("audio.device: no Chip RAM for the sound");
            paula_close();
            return ND_NoMem;
        }
    }
    /* the clock of Paula is five times the E clock, PAL or NTSC */
    period = (UWORD)((eclock * 5 + 11025) / 22050);
    LOG("audio.device %d.%d opened, channels %d, period %d, priority %d",
        control.ioa_Request.io_Device->dd_Library.lib_Version,
        control.ioa_Request.io_Device->dd_Library.lib_Revision, channels,
        period, priority);
    return 0;
}

void paula_close(void)
{
    int i;

    for (i = 0; i < 2; i++) {
        if (buffer[i] != NULL)
            FreeMem(buffer[i], PAULA_ROOM);
        buffer[i] = NULL;
    }
    slot[0].used = slot[1].used = 0;
    if (opened)
        CloseDevice((struct IORequest *)&control); /* frees the channels */
    opened = channels = 0;
}

/* The control request on all our channels, waited for. */
static void command(UWORD what)
{
    control.ioa_Request.io_Command = what;
    control.ioa_Request.io_Unit = (struct Unit *)(ULONG)channels;
    do_io(&control, 0);
}

/* count samples of 16 bits, at most PAULA_ROOM - 1. first: nothing plays,
 * so the channels start together. */
void paula_send(int i, const WORD *samples, int count, int first)
{
    BYTE *to = buffer[i];
    int k, c;

    for (k = 0; k < count; k++)
        to[k] = (BYTE)(samples[k] >> 8);
    if (count & 1) /* Paula reads words */
        to[count++] = 0;
    if (first)
        command(CMD_STOP);
    slot[i].used = 0;
    for (c = 0; c < CHANNELS; c++) {
        struct IOAudio *io = &slot[i].io[slot[i].used];

        if (!(channels & 1 << c))
            continue;
        *io = control; /* the device and the key of the allocation */
        io->ioa_Request.io_Command = CMD_WRITE;
        io->ioa_Request.io_Flags = ADIOF_PERVOL;
        io->ioa_Request.io_Unit = (struct Unit *)(ULONG)(1 << c);
        io->ioa_Data = (UBYTE *)to;
        io->ioa_Length = (ULONG)count;
        io->ioa_Period = period;
        io->ioa_Volume = 64;
        io->ioa_Cycles = 1;
        begin_io(io);
        slot[i].used++;
    }
    if (first)
        command(CMD_START);
}

int paula_done(int i)
{
    int k;

    for (k = 0; k < slot[i].used; k++)
        if (!CheckIO((struct IORequest *)&slot[i].io[k]))
            return 0;
    return 1;
}

/* The first error of the slot's writes, for example ADIOERR_CHANNELSTOLEN. */
LONG paula_wait(int i)
{
    LONG error = 0;
    int k;

    for (k = 0; k < slot[i].used; k++) {
        const LONG e = WaitIO((struct IORequest *)&slot[i].io[k]);
        if (error == 0)
            error = e;
    }
    slot[i].used = 0;
    return error;
}

void paula_abort(int i)
{
    int k;

    for (k = 0; k < slot[i].used; k++)
        AbortIO((struct IORequest *)&slot[i].io[k]);
}
