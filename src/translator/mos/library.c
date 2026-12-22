/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* translator.library for MorphOS: how exec loads, opens and removes it. One
 * table for every caller, native code taking its arguments from the
 * registers of the 68k emulation (sfdc's gates from translator.sfd): old
 * 68k programs reach it through the emulation, native ones directly. Must
 * be the first object of the link. */
#include <emul/emulregs.h>
#include <exec/memory.h>
#include <exec/resident.h>
#include <proto/exec.h>

#include "../../version.h"
#include "../common/translator.h"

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

static const char name[] = "translator.library";
static const char id[] = "translator.library " BTS_VERSION_TEXT "\r\n";
static const char version[] __attribute__((used)) =
    "$VER: translator.library " BTS_VERSION_TEXT;
extern const APTR init_table[];
static const CONST_APTR functions[];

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

struct ExecBase *SysBase;

/* Native: RTF_PPC says so. */
static struct Library *lib_init(struct Library *lib, BPTR segment,
                                struct ExecBase *sys)
{
    struct translator_base *const base = (struct translator_base *)lib;

    SysBase = sys;
    base->lib.lib_Node.ln_Type = NT_LIBRARY;
    base->lib.lib_Node.ln_Name = (char *)name;
    base->lib.lib_Flags = LIBF_SUMUSED | LIBF_CHANGED;
    base->lib.lib_Version = BTS_VERSION;
    base->lib.lib_Revision = BTS_REVISION;
    base->lib.lib_IdString = (APTR)id;
    base->segment = segment;
    InitSemaphore(&base->lock);
    bts_accent_start(&base->accent, BTS_ACCENT_DEFAULT);
    return lib;
}

/* TRN-016: a base of its own for each opening, as Devitt's library makes;
 * MakeLibrary() builds its jump table and clears the caches. */
static struct translator_base *copy_of(struct translator_base *base)
{
    struct translator_base *copy = (struct translator_base *)MakeLibrary(
        (CONST APTR)functions, NULL, NULL, sizeof(*copy), 0);

    if (copy == NULL)
        return NULL;
    copy->lib.lib_Node.ln_Type = NT_LIBRARY;
    copy->lib.lib_Node.ln_Name = (char *)name;
    copy->lib.lib_Version = BTS_VERSION;
    copy->lib.lib_Revision = BTS_REVISION;
    copy->lib.lib_IdString = (APTR)id;
    copy->lib.lib_OpenCnt = 1;
    copy->engine = base->engine;
    copy->parent = base;
    InitSemaphore(&copy->lock);
    bts_accent_start(&copy->accent, BTS_ACCENT_DEFAULT);
    return copy;
}

static BPTR expunge(struct translator_base *base)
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
static BPTR lib_expunge(void)
{
    return expunge((struct translator_base *)REG_A6);
}

static struct translator_base *lib_open(void)
{
    struct translator_base *const base = (struct translator_base *)REG_A6;
    struct translator_base *copy;

    base->lib.lib_OpenCnt++; /* translator_open may wait, and break Forbid() */
    base->lib.lib_Flags &= ~LIBF_DELEXP;
    if (translator_open(base)) {
        copy = copy_of(base);
        if (copy != NULL)
            return copy;
    }
    base->lib.lib_OpenCnt--;
    translator_close(base);
    return NULL;
}

static BPTR lib_close(void)
{
    struct translator_base *base = (struct translator_base *)REG_A6;

    if (base->parent != NULL) { /* the copy of this opening goes */
        struct translator_base *copy = base;

        base = copy->parent;
        FreeMem((UBYTE *)copy - copy->lib.lib_NegSize,
                copy->lib.lib_NegSize + copy->lib.lib_PosSize);
    }
    base->lib.lib_OpenCnt--;
    translator_close(base);
    if (base->lib.lib_OpenCnt == 0 && (base->lib.lib_Flags & LIBF_DELEXP))
        return expunge(base);
    return 0;
}

static ULONG lib_nothing(void)
{
    return 0;
}

/* The gates from translator.sfd: 68k registers to the C functions of
 * src/translator/common/entries.c. */
#include "translator_mos_gates.c"

static const CONST_APTR functions[] = {
    (CONST_APTR)FUNCARRAY_32BIT_NATIVE,
    (CONST_APTR)lib_open, (CONST_APTR)lib_close, (CONST_APTR)lib_expunge,
    (CONST_APTR)lib_nothing,
#include "translator_table.h"
    (CONST_APTR)-1
};

const APTR init_table[] = {
    (APTR)sizeof(struct translator_base), (APTR)functions, NULL,
    (APTR)lib_init
};
