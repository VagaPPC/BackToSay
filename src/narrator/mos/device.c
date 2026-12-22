/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* narrator.device for MorphOS: how exec loads, opens and removes it. One
 * table for every caller, native code taking its arguments from the
 * registers of the 68k emulation: old 68k programs reach it through the
 * emulation, native ones directly. BeginIO and AbortIO are sfdc's gates
 * from narrator.sfd; the work is in src/narrator/common/entries.c, as on
 * AmigaOS 3. Must be the first object of the link. */
#include <emul/emulregs.h>
#include <exec/memory.h>
#include <exec/resident.h>
#include <proto/exec.h>

#include "../../backtosay/common/backtosay.h"
#include "../../version.h"
#include "../common/narrator.h"

static const struct Resident resident;

/* Started by mistake from the Shell: the loader calls the first function.
 * It names the resident tag, which --gc-sections would otherwise drop with
 * the sections nobody calls. */
/* In .text itself: with -ffunction-sections the other functions go to
 * sections of their own, after it. */
__attribute__((section(".text"))) int __start(void)
{
    __asm volatile("" : : "r"(&resident));
    return 20;
}

static const char name[] = "narrator.device";
static const char id[] = "narrator.device " BTS_VERSION_TEXT "\r\n";
static const char version[] __attribute__((used)) =
    "$VER: narrator.device " BTS_VERSION_TEXT;
extern const APTR init_table[];

static const struct Resident resident __attribute__((used)) = {
    RTC_MATCHWORD, (struct Resident *)&resident, (APTR)(&resident + 1),
    RTF_PPC | RTF_EXTENDED | RTF_AUTOINIT, BTS_VERSION, NT_DEVICE, 0,
    (char *)name, (char *)id, (APTR)init_table, BTS_REVISION, NULL
};

/* The mark of a native MorphOS file: a variable, as the SDK writes it. The
 * symbol that the linker adds by itself (--defsym) has no type, and with
 * that alone MorphOS starts the file as a PowerUp program, through
 * ppc.library: no command line, and a task of another name. */
const ULONG __abox__ __attribute__((used)) = 1;

struct ExecBase *SysBase;

/* Native: RTF_PPC says so. */
static struct Library *dev_init(struct Library *lib, BPTR segment,
                                struct ExecBase *sys)
{
    struct narrator_base *const base = (struct narrator_base *)lib;

    SysBase = sys;
    base->lib.lib_Node.ln_Type = NT_DEVICE;
    base->lib.lib_Node.ln_Name = (char *)name;
    base->lib.lib_Flags = LIBF_SUMUSED | LIBF_CHANGED;
    base->lib.lib_Version = BTS_VERSION;
    base->lib.lib_Revision = BTS_REVISION;
    base->lib.lib_IdString = (APTR)id;
    base->segment = segment;
    InitSemaphore(&base->lock);
    return lib;
}

static BPTR expunge(struct narrator_base *base)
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

/* The four of exec, called as the others: the base in A6. */
static BPTR dev_expunge(void)
{
    return expunge((struct narrator_base *)REG_A6);
}

static void dev_open(void)
{
    struct narrator_base *const base = (struct narrator_base *)REG_A6;
    struct narrator_rb *const io = (struct narrator_rb *)REG_A1;
    const ULONG unit = REG_D0;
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

static BPTR dev_close(void)
{
    struct narrator_base *const base = (struct narrator_base *)REG_A6;

    base->lib.lib_OpenCnt--;
    narrator_close(base, (struct narrator_rb *)REG_A1);
    if (base->lib.lib_OpenCnt == 0 && (base->lib.lib_Flags & LIBF_DELEXP))
        return expunge(base);
    return 0;
}

static ULONG dev_nothing(void)
{
    return 0;
}

/* The gates from narrator.sfd: 68k registers to the C functions. */
#include "narrator_mos_gates.c"

static const CONST_APTR functions[] = {
    (CONST_APTR)FUNCARRAY_32BIT_NATIVE,
    (CONST_APTR)dev_open, (CONST_APTR)dev_close, (CONST_APTR)dev_expunge,
    (CONST_APTR)dev_nothing,
#include "narrator_table.h"
    (CONST_APTR)-1
};

const APTR init_table[] = {
    (APTR)sizeof(struct narrator_base), (APTR)functions, NULL, (APTR)dev_init
};
