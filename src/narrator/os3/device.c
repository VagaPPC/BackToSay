/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* narrator.device for AmigaOS 3: how exec loads, opens and removes it. Must be
 * the first object of the link. */
#include <exec/memory.h>
#include <exec/resident.h>
#include <proto/exec.h>

#include "../../backtosay/common/backtosay.h"
#include "../../version.h"
#include "../common/narrator.h"

/* Started by mistake from the Shell. */
__asm("\t.text\n\tmoveq #20,d0\n\trts\n");

static const char name[] = "narrator.device";
static const char id[] = "narrator.device " BTS_VERSION_TEXT "\r\n";
static const char version[] __attribute__((used)) =
    "$VER: narrator.device " BTS_VERSION_TEXT;
extern const APTR init_table[];

static const struct Resident resident __attribute__((used)) = {
    RTC_MATCHWORD, (struct Resident *)&resident, (APTR)(&resident + 1),
    RTF_AUTOINIT, BTS_VERSION, NT_DEVICE, 0, (char *)name, (char *)id,
    (APTR)init_table
};

struct ExecBase *SysBase;

static struct narrator_base *
dev_init(register struct narrator_base *base __asm("d0"),
         register BPTR segment __asm("a0"),
         register struct ExecBase *sys __asm("a6"))
{
    SysBase = sys;
    base->lib.lib_Node.ln_Type = NT_DEVICE;
    base->lib.lib_Node.ln_Name = (char *)name;
    base->lib.lib_Flags = LIBF_SUMUSED | LIBF_CHANGED;
    base->lib.lib_Version = BTS_VERSION;
    base->lib.lib_Revision = BTS_REVISION;
    base->lib.lib_IdString = (APTR)id;
    base->segment = segment;
    InitSemaphore(&base->lock);
    return base;
}

static BPTR dev_expunge(register struct narrator_base *base __asm("a6"))
{
    const ULONG before = base->lib.lib_NegSize;
    const BPTR segment = base->segment;

    if (base->lib.lib_OpenCnt != 0) {
        base->lib.lib_Flags |= LIBF_DELEXP;
        return 0;
    }
    Remove(&base->lib.lib_Node);
    FreeMem((UBYTE *)base - before, before + base->lib.lib_PosSize);
    return segment;
}

static void dev_open(register struct narrator_base *base __asm("a6"),
                     register struct narrator_rb *io __asm("a1"),
                     register ULONG unit __asm("d0"))
{
    LONG error;

    base->lib.lib_OpenCnt++; /* narrator_open may wait, and break Forbid() */
    base->lib.lib_Flags &= ~LIBF_DELEXP;
    error = narrator_open(base, io, unit);
    if (error != 0) {
        base->lib.lib_OpenCnt--;
        narrator_close(base, NULL);
        io->message.io_Device = (struct Device *)-1;
    } else {
        io->message.io_Message.mn_Node.ln_Type = NT_REPLYMSG;
    }
    io->message.io_Error = error;
}

static BPTR dev_close(register struct narrator_base *base __asm("a6"),
                      register struct narrator_rb *io __asm("a1"))
{
    base->lib.lib_OpenCnt--;
    narrator_close(base, io);
    if (base->lib.lib_OpenCnt == 0 && (base->lib.lib_Flags & LIBF_DELEXP))
        return dev_expunge(base);
    return 0;
}

static ULONG dev_nothing(void)
{
    return 0;
}

static void dev_begin(register struct narrator_base *base __asm("a6"),
                      register struct IORequest *io __asm("a1"))
{
    bts_call(base->engine, BTS_LVO_BEGIN, io);
}

static LONG dev_abort(register struct narrator_base *base __asm("a6"),
                      register struct IORequest *io __asm("a1"))
{
    return bts_call(base->engine, BTS_LVO_ABORT, io);
}

static const APTR functions[] = {
    (APTR)dev_open, (APTR)dev_close, (APTR)dev_expunge, (APTR)dev_nothing,
    (APTR)dev_begin, (APTR)dev_abort, (APTR)-1
};

const APTR init_table[] = {
    (APTR)sizeof(struct narrator_base), (APTR)functions, NULL, (APTR)dev_init
};
