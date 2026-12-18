/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* translator.library for AmigaOS 3: how exec loads, opens and removes it.
 * Must be the first object of the link. */
#include <exec/memory.h>
#include <exec/resident.h>
#include <proto/exec.h>

#include "../../version.h"
#include "../common/translator.h"

/* Started by mistake from the Shell. */
__asm("\t.text\n\tmoveq #20,d0\n\trts\n");

static const char name[] = "translator.library";
static const char id[] = "translator.library " BTS_VERSION_TEXT "\r\n";
static const char version[] __attribute__((used)) =
    "$VER: translator.library " BTS_VERSION_TEXT;
extern const APTR init_table[];
static const APTR functions[];

static const struct Resident resident __attribute__((used)) = {
    RTC_MATCHWORD, (struct Resident *)&resident, (APTR)(&resident + 1),
    RTF_AUTOINIT, BTS_VERSION, NT_LIBRARY, 0, (char *)name, (char *)id,
    (APTR)init_table
};

struct ExecBase *SysBase;

static struct translator_base *
lib_init(register struct translator_base *base __asm("d0"),
         register BPTR segment __asm("a0"),
         register struct ExecBase *sys __asm("a6"))
{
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
    return base;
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

static BPTR lib_expunge(register struct translator_base *base __asm("a6"))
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

static struct translator_base *
lib_open(register struct translator_base *base __asm("a6"))
{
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

static BPTR lib_close(register struct translator_base *base __asm("a6"))
{
    if (base->parent != NULL) { /* the copy of this opening goes */
        struct translator_base *copy = base;

        base = copy->parent;
        FreeMem((UBYTE *)copy - copy->lib.lib_NegSize,
                copy->lib.lib_NegSize + copy->lib.lib_PosSize);
    }
    base->lib.lib_OpenCnt--;
    translator_close(base);
    if (base->lib.lib_OpenCnt == 0 && (base->lib.lib_Flags & LIBF_DELEXP))
        return lib_expunge(base);
    return 0;
}

static ULONG lib_nothing(void)
{
    return 0;
}

static LONG lib_translate(register struct translator_base *base __asm("a6"),
                          register CONST_STRPTR in __asm("a0"),
                          register LONG length __asm("d0"),
                          register STRPTR out __asm("a1"),
                          register LONG room __asm("d1"))
{
    return translator_translate(base, in, length, out, room);
}

static LONG lib_translate_as(register struct translator_base *base __asm("a6"),
                             register CONST_STRPTR in __asm("a0"),
                             register LONG length __asm("d0"),
                             register STRPTR out __asm("a1"),
                             register LONG room __asm("d1"),
                             register CONST_STRPTR accent __asm("a2"))
{
    return translator_translate_as(base, in, length, out, room, accent);
}

static LONG lib_load_accent(register struct translator_base *base __asm("a6"),
                            register CONST_STRPTR accent __asm("a0"))
{
    return translator_load_accent(base, accent);
}

static LONG lib_set_accent(register struct translator_base *base __asm("a6"),
                           register CONST_STRPTR accent __asm("a0"))
{
    return translator_set_accent(base, accent);
}

/* Devitt's slots after Translate(): TranslateAs -36, LoadAccent -42,
 * SetAccent -48 (his translator.fd). Ours come after them. */
static const APTR functions[] = {
    (APTR)lib_open, (APTR)lib_close, (APTR)lib_expunge, (APTR)lib_nothing,
    (APTR)lib_translate, (APTR)lib_translate_as, (APTR)lib_load_accent,
    (APTR)lib_set_accent, (APTR)-1
};

const APTR init_table[] = {
    (APTR)sizeof(struct translator_base), (APTR)functions, NULL,
    (APTR)lib_init
};
