/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* backtosay.library for MorphOS: how exec loads, opens and removes it.
 * One table for every caller: each entry is native PowerPC code that takes
 * its arguments from the registers of the 68k emulation (sfdc's gates from
 * backtosay.sfd, amiga-abi skill). The 68k narrator.device and
 * translator.library of AmigaOS 3 reach it through the emulation, native
 * callers jump to the same code directly. The functions are in
 * src/backtosay/common/entries.c. Must be the first object of the link. */
#include <emul/emulregs.h>
#include <exec/memory.h>
#include <exec/resident.h>
#include <proto/exec.h>

#include "internal.h"
#include "version.h"

/* Started by mistake from the Shell: the loader calls the first function. */
int __start(void)
{
    return 20;
}

static const char name[] = "backtosay.library";
static const char id[] = "backtosay.library " BTS_VERSION_TEXT "\r\n";
static const char version[] __attribute__((used)) =
    "$VER: backtosay.library " BTS_VERSION_TEXT;
extern const APTR init_table[];

static const struct Resident resident __attribute__((used)) = {
    RTC_MATCHWORD, (struct Resident *)&resident, (APTR)(&resident + 1),
    RTF_PPC | RTF_EXTENDED | RTF_AUTOINIT, BTS_VERSION, NT_LIBRARY, 0,
    (char *)name, (char *)id, (APTR)init_table, BTS_REVISION, NULL
};

/* The mark of a native MorphOS file: a variable, as the SDK writes it. The
 * symbol that the linker adds by itself (--defsym) has no type, and with
 * that alone MorphOS starts the file as a PowerUp program, through
 * ppc.library: no command line, and a task of another name. */
const ULONG __abox__ __attribute__((used)) = 1;

/* The start of .bss: the first variable without a value of the first object
 * of the link (-fno-toplevel-reorder keeps the order of this file). The
 * __bss_start of the linker script lies 4 bytes before it. */
static ULONG bss_first __attribute__((used, aligned(8)));
struct ExecBase *SysBase;
struct bts_base *bts;

/* From the linker script of MorphOS. The file keeps its sections apart, so
 * each one is named by symbols of its own: the initialised data, and the
 * rest. -G 0 and -fno-common leave no variable outside the two. */
extern UBYTE __data_start[], __data_end[], __bss_end[];

/* Every start of the worker finds the global variables as after loading:
 * espeak-ng was made to be started once. No worker is running. */
void bts_reset_data(struct bts_base *base)
{
    struct ExecBase *const sys = SysBase;
    const UBYTE *from = base->data;
    UBYTE *to;

    for (to = __data_start; to < __data_end; to++)
        *to = *from++;
    for (to = (UBYTE *)&bss_first; to < __bss_end; to++)
        *to = 0;
    __asm volatile("" : : : "memory");
    SysBase = sys;
    bts = base;
}

/* espeak-ng calls it only if it was not told to leave it alone; a process of
 * ours cannot end here. */
void exit(int result)
{
    (void)result;
    for (;;)
        Wait(0);
}

static void free_base(struct bts_base *base)
{
    const ULONG before = base->lib.lib_NegSize;

    FreeMem((UBYTE *)base - before, before + base->lib.lib_PosSize);
}

/* Native: RTF_PPC says so. */
static struct Library *lib_init(struct Library *lib, BPTR segment,
                                struct ExecBase *sys)
{
    struct bts_base *const base = (struct bts_base *)lib;
    const ULONG size = __data_end - __data_start;
    ULONG i;

    SysBase = sys;
    base->segment = segment;
    base->data = AllocVec(size + 1, MEMF_ANY);
    if (base->data == NULL) {
        free_base(base);
        return NULL;
    }
    SysBase = NULL; /* as on disk */
    for (i = 0; i < size; i++)
        base->data[i] = __data_start[i];
    SysBase = sys;
    base->lib.lib_Node.ln_Type = NT_LIBRARY;
    base->lib.lib_Node.ln_Name = (char *)name;
    base->lib.lib_Flags = LIBF_SUMUSED | LIBF_CHANGED;
    base->lib.lib_Version = BTS_VERSION;
    base->lib.lib_Revision = BTS_REVISION;
    base->lib.lib_IdString = (APTR)id;
    base->state = BTS_IDLE;
    InitSemaphore(&base->starting);
    base->speed = -1;
    new_list(&base->writes);
    new_list(&base->jobs);
    new_list(&base->reads);
    new_list(&base->translations);
    return lib;
}

/* The four of exec, called as the others: the base in A6. */
static struct Library *lib_open(void)
{
    struct bts_base *const base = (struct bts_base *)REG_A6;

    base->lib.lib_OpenCnt++;
    base->lib.lib_Flags &= ~LIBF_DELEXP;
    return &base->lib;
}

/* The worker frees the engine, which is most of the memory, and then ends;
 * the next call removes the library too. */
static BPTR expunge(struct bts_base *base)
{
    BPTR segment;

    if (base->lib.lib_OpenCnt != 0) {
        base->lib.lib_Flags |= LIBF_DELEXP;
        return 0;
    }
    if (base->state != BTS_IDLE) {
        if (base->worker != NULL)
            Signal(&base->worker->pr_Task, BTS_QUIT);
        return 0;
    }
    segment = base->segment;
    Remove(&base->lib.lib_Node);
    FreeVec(base->data);
    free_base(base);
    return segment;
}

static BPTR lib_expunge(void)
{
    return expunge((struct bts_base *)REG_A6);
}

static BPTR lib_close(void)
{
    struct bts_base *const base = (struct bts_base *)REG_A6;

    bts_note(base, NOTE_CLOSE, 0, 0, NULL, NULL); /* exec is in Forbid() */
    if (--base->lib.lib_OpenCnt == 0 && (base->lib.lib_Flags & LIBF_DELEXP))
        return expunge(base);
    return 0;
}

static ULONG lib_nothing(void)
{
    return 0;
}

/* The gates from backtosay.sfd: 68k registers to the C functions. */
#include "backtosay_mos_gates.c"

static const CONST_APTR functions[] = {
    (CONST_APTR)FUNCARRAY_32BIT_NATIVE,
    (CONST_APTR)lib_open, (CONST_APTR)lib_close, (CONST_APTR)lib_expunge,
    (CONST_APTR)lib_nothing,
#include "backtosay_table.h"
    (CONST_APTR)-1
};

const APTR init_table[] = {
    (APTR)sizeof(struct bts_base), (APTR)functions, NULL, (APTR)lib_init
};
