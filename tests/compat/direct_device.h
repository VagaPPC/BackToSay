/*
 * direct_device.h - calls a narrator.device through exec, or by itself
 *
 * Copyright (C) 2026 BackToSay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 *
 * On a real Amiga the device is opened as every program does. vamos cannot
 * run 68k devices: there load() starts it from its file and its vectors are
 * called directly, with a silent audio.device that ends every sound at once.
 * BackToSay also needs an ahi.device, fake_ahi.h, and its library in LIBS:.
 */
#ifndef BACKTOSAY_DIRECT_DEVICE_H
#define BACKTOSAY_DIRECT_DEVICE_H

#include <string.h>

#include <devices/audio.h>
#include <dos/dos.h>
#include <exec/errors.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <proto/dos.h>
#include <proto/exec.h>

#include "fake_ahi.h"
#include "start_module.h"

#define NAME "narrator.device"

static const char *device_name = NAME;
static struct Device *direct; /* NULL: go through exec */

/* ------------------------------------------------- silent audio.device -- */

/* The jump table grows down from the library base: entry 5 is at -6. */
static struct {
    struct { UWORD jmp; APTR function; } __attribute__((packed)) vector[6];
    struct Library lib;
} audio;
static unsigned long audio_writes;
static unsigned long audio_bytes, audio_period;

static void reply(struct IORequest *io)
{
    if (!(io->io_Flags & IOF_QUICK))
        ReplyMsg(&io->io_Message);
}

static void audio_begin(struct IOAudio *io __asm("a1"))
{
    io->ioa_Request.io_Message.mn_Node.ln_Type = NT_MESSAGE;
    io->ioa_Request.io_Error = 0;
    if (io->ioa_Request.io_Command == ADCMD_ALLOCATE) {
        io->ioa_Request.io_Unit = (struct Unit *)(ULONG)
            (io->ioa_Length ? io->ioa_Data[0] : 0);
        io->ioa_AllocKey = 1;
    } else if (io->ioa_Request.io_Command == CMD_WRITE) {
        audio_writes++;
        audio_bytes += io->ioa_Length;
        audio_period = io->ioa_Period;
        if (io->ioa_Request.io_Flags & ADIOF_WRITEMESSAGE)
            ReplyMsg(&io->ioa_WriteMsg);
    }
    reply(&io->ioa_Request);
}

static LONG audio_abort(void) { return 0; }
static LONG audio_null(void) { return 0; }

static APTR exec_open;

static LONG my_open(STRPTR name __asm("a0"), struct IORequest *io __asm("a1"),
                    ULONG unit __asm("d0"), ULONG flags __asm("d1"))
{
    if (strcmp((char *)name, AHINAME) == 0)
        return ahi_open(io);
    if (strcmp((char *)name, AUDIONAME) != 0) {
        register struct ExecBase *a6 __asm("a6") = SysBase;
        register STRPTR a0 __asm("a0") = name;
        register struct IORequest *a1 __asm("a1") = io;
        register ULONG d0 __asm("d0") = unit;
        register ULONG d1 __asm("d1") = flags;
        register APTR a2 __asm("a2") = exec_open;

        __asm volatile("jsr (%5)" : "+r"(d0), "+r"(d1), "+a"(a0), "+a"(a1)
                       : "r"(a6), "a"(a2) : "cc", "memory");
        return (BYTE)d0;
    }
    io->io_Device = (struct Device *)&audio.lib;
    io->io_Unit = NULL;
    io->io_Error = 0;
    return 0;
}

static void my_close(struct IORequest *io __asm("a1"))
{
    if (io->io_Device == (struct Device *)&ahi.lib)
        ahi_opened--;
    io->io_Device = NULL;
}

static void begin(struct IORequest *io)
{
    register struct Device *a6 __asm("a6") = io->io_Device;
    register struct IORequest *a1 __asm("a1") = io;

    __asm volatile("jsr -30(%1)" : "+a"(a1) : "a"(a6)
                   : "d0", "d1", "a0", "cc", "memory");
}

static LONG my_do(struct IORequest *io __asm("a1"))
{
    io->io_Flags = IOF_QUICK; /* the silent device always ends at once */
    begin(io);
    return io->io_Error;
}

static void my_send(struct IORequest *io __asm("a1"))
{
    io->io_Flags = 0;
    begin(io);
}

static LONG my_abort(struct IORequest *io __asm("a1"))
{
    register struct Device *a6 __asm("a6") = io->io_Device;
    register struct IORequest *a1 __asm("a1") = io;
    register LONG d0 __asm("d0");

    __asm volatile("jsr -36(%2)" : "=r"(d0), "+a"(a1) : "a"(a6)
                   : "d1", "a0", "cc", "memory");
    return d0;
}

static struct IORequest *my_check(struct IORequest *io __asm("a1"))
{
    return (io->io_Flags & IOF_QUICK) ||
           io->io_Message.mn_Node.ln_Type == NT_REPLYMSG ? io : NULL;
}

static LONG my_wait(struct IORequest *io __asm("a1"))
{
    if (io->io_Flags & IOF_QUICK)
        return io->io_Error;
    while (io->io_Message.mn_Node.ln_Type != NT_REPLYMSG)
        Wait(1UL << io->io_Message.mn_ReplyPort->mp_SigBit);
    Forbid();
    Remove(&io->io_Message.mn_Node);
    Permit();
    return io->io_Error;
}

static void audio_setup(void)
{
    int i;

    for (i = 0; i < 6; i++) {
        audio.vector[i].jmp = 0x4ef9;
        audio.vector[i].function = (APTR)audio_null;
    }
    audio.vector[1].function = (APTR)audio_begin; /* -30 */
    audio.vector[0].function = (APTR)audio_abort; /* -36 */
    audio.lib.lib_Node.ln_Name = (char *)AUDIONAME;
    audio.lib.lib_Version = 37;
    CacheClearU();
}

/* ----------------------------------------------------- calling vectors -- */

/* Delay() in vamos stops the task of the device too: there the processor must
 * keep running, and the two tasks share it. */
static inline void pause_ticks(int ticks)
{
    struct DateStamp now;
    long i;

    if (direct)
        for (i = ticks * 2000L; i > 0; i--)
            DateStamp(&now); /* vamos changes task in the calls */
    else
        Delay(ticks);
}

static LONG call_vector(struct Device *device, LONG lvo, struct IORequest *io)
{
    register struct Device *a6 __asm("a6") = device;
    register struct IORequest *a1 __asm("a1") = io;
    register APTR a0 __asm("a0") = (APTR)((char *)a6 + lvo);
    register LONG d0 __asm("d0") = 0;

    __asm volatile("jsr (%1)" : "+r"(d0), "+a"(a0), "+a"(a1)
                   : "r"(a6) : "d1", "cc", "memory");
    return d0;
}

static LONG call_io(LONG lvo, struct IORequest *io)
{
    return call_vector(direct ? direct : io->io_Device, lvo, io);
}

/* BackToSay in vamos, when all is closed: what exec does when memory is short.
 * Before the end of the program too, which takes away the functions above
 * while the worker may still call them. 0: the worker did not end. */
static inline int end_worker(void)
{
    struct Node *library = FindName(&SysBase->LibList,
                                    (STRPTR) "backtosay.library");
    int i;

    if (library == NULL)
        return 1;
    call_vector((struct Device *)library, -18, NULL);
    for (i = 0; i < 1000 && FindTask((STRPTR) "BackToSay"); i++)
        pause_ticks(1);
    return i < 1000;
}

/* exec also leaves the request in a2: when the unit is wrong, the original
 * stores the error through a2, not a1. */
static void call_open(struct IORequest *io, ULONG unit)
{
    register struct Device *a6 __asm("a6") = direct;
    register struct IORequest *a1 __asm("a1") = io;
    register struct IORequest *a2 __asm("a2") = io;
    register ULONG d0 __asm("d0") = unit;
    register ULONG d1 __asm("d1") = 0;

    __asm volatile("jsr -6(%4)" : "+r"(d0), "+r"(d1), "+a"(a1), "+a"(a2)
                   : "a"(a6) : "a0", "cc", "memory");
}

static LONG dev_open(struct IORequest *io, ULONG unit)
{
    if (!direct)
        return OpenDevice((STRPTR)device_name, unit, io, 0);
    io->io_Error = 0;
    io->io_Device = direct;
    call_open(io, unit);
    return io->io_Error;
}

static void dev_close(struct IORequest *io)
{
    if (direct)
        call_io(-12, io);
    else
        CloseDevice(io);
}

static void dev_send(struct IORequest *io)
{
    io->io_Flags = 0;
    io->io_Message.mn_Node.ln_Type = NT_MESSAGE;
    call_io(-30, io);
}

static inline LONG dev_wait(struct IORequest *io)
{
    while (io->io_Message.mn_Node.ln_Type != NT_REPLYMSG)
        Wait(1UL << io->io_Message.mn_ReplyPort->mp_SigBit);
    Forbid();
    GetMsg(io->io_Message.mn_ReplyPort);
    Permit();
    return io->io_Error;
}

/* The same when several requests are out: not the first of the port, this. */
static inline LONG dev_take(struct IORequest *io)
{
    while (io->io_Message.mn_Node.ln_Type != NT_REPLYMSG) {
        SetSignal(0, 1UL << io->io_Message.mn_ReplyPort->mp_SigBit);
        if (io->io_Message.mn_Node.ln_Type != NT_REPLYMSG)
            Wait(1UL << io->io_Message.mn_ReplyPort->mp_SigBit);
    }
    Forbid();
    Remove(&io->io_Message.mn_Node);
    Permit();
    return io->io_Error;
}

static BOOL load(const char *file)
{
    audio_setup();
    ahi_setup();
    exec_open = SetFunction((struct Library *)SysBase, -444,
                            (ULONG (*)())my_open);
    SetFunction((struct Library *)SysBase, -450, (ULONG (*)())my_close);
    SetFunction((struct Library *)SysBase, -456, (ULONG (*)())my_do);
    SetFunction((struct Library *)SysBase, -462, (ULONG (*)())my_send);
    if (!start_module(file))
        return FALSE;
    direct = (struct Device *)FindName(&SysBase->DeviceList, (STRPTR)NAME);
    if (direct && direct->dd_Library.lib_Version >= 45) {
        /* BackToSay needs the real behaviour; the originals were asked with
         * the functions of vamos, which never wait */
        SetFunction((struct Library *)SysBase, -468,
                    (ULONG (*)())my_check);
        SetFunction((struct Library *)SysBase, -474,
                    (ULONG (*)())my_wait);
        SetFunction((struct Library *)SysBase, -480,
                    (ULONG (*)())my_abort);
    }
    Delay(2); /* vamos starts the task of the device only when we wait */
    return direct != NULL;
}

#endif
