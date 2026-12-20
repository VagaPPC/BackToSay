/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* backtosay.library for AmigaOS 3: how exec loads, opens and removes it. Must
 * be the first object of the link. */
#include <exec/memory.h>
#include <exec/resident.h>
#include <proto/exec.h>

#include <stdlib.h>

#include "internal.h"
#include "version.h"

/* Started by mistake from the Shell. */
__asm("\t.text\n\tmoveq #20,d0\n\trts\n");

static const char name[] = "backtosay.library";
static const char id[] = "backtosay.library " BTS_VERSION_TEXT "\r\n";
static const char version[] __attribute__((used)) =
    "$VER: backtosay.library " BTS_VERSION_TEXT;
extern const APTR init_table[];

static const struct Resident resident __attribute__((used)) = {
    RTC_MATCHWORD, (struct Resident *)&resident, (APTR)(&resident + 1),
    RTF_AUTOINIT, BTS_VERSION, NT_LIBRARY, 0, (char *)name, (char *)id,
    (APTR)init_table
};

struct ExecBase *SysBase;
struct bts_base *bts;

/* From the linker: the initialised data, then the rest. */
extern UBYTE _sdata[], _edata[], _bss_start[], _end[];

/* Every start of the worker finds the global variables as after loading:
 * espeak-ng was made to be started once. No worker is running. */
void bts_reset_data(struct bts_base *base)
{
    struct ExecBase *const sys = *(struct ExecBase **)4;
    const UBYTE *from = base->data;
    UBYTE *to;

    for (to = _sdata; to < _edata; to++)
        *to = *from++;
    for (to = _bss_start; to < _end; to++)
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

static struct bts_base *lib_init(register struct bts_base *base __asm("d0"),
                                 register BPTR segment __asm("a0"),
                                 register struct ExecBase *sys __asm("a6"))
{
    const ULONG size = _edata - _sdata;
    ULONG i;

    SysBase = sys;
#ifdef __HAVE_68881__
    if (!(sys->AttnFlags & (AFF_68881 | AFF_68882 | AFF_FPU40))) {
        free_base(base);
        return NULL;
    }
#endif
    base->segment = segment;
    base->data = AllocVec(size + 1, MEMF_ANY);
    if (base->data == NULL) {
        free_base(base);
        return NULL;
    }
    SysBase = NULL; /* as on disk */
    for (i = 0; i < size; i++)
        base->data[i] = _sdata[i];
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
    return base;
}

static struct bts_base *lib_open(register struct bts_base *base __asm("a6"))
{
    base->lib.lib_OpenCnt++;
    base->lib.lib_Flags &= ~LIBF_DELEXP;
    return base;
}

/* The worker frees the engine, which is most of the memory, and then ends;
 * the next call removes the library too. */
static BPTR lib_expunge(register struct bts_base *base __asm("a6"))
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

static BPTR lib_close(register struct bts_base *base __asm("a6"))
{
    bts_note(base, NOTE_CLOSE, 0, 0, NULL, NULL); /* exec is in Forbid() */
    if (--base->lib.lib_OpenCnt == 0 && (base->lib.lib_Flags & LIBF_DELEXP))
        return lib_expunge(base);
    return 0;
}

static ULONG lib_nothing(void)
{
    return 0;
}

static LONG lib_attach(register struct bts_base *base __asm("a6"))
{
    return bts_attach(base);
}

static void lib_begin(register struct bts_base *base __asm("a6"),
                      register struct IOStdReq *io __asm("a1"))
{
    bts_begin(base, io);
}

static LONG lib_abort(register struct bts_base *base __asm("a6"),
                      register struct IOStdReq *io __asm("a1"))
{
    return bts_abort(base, io);
}

static LONG lib_translate(register struct bts_base *base __asm("a6"),
                          register const char *in __asm("a0"),
                          register LONG length __asm("d0"),
                          register char *out __asm("a1"),
                          register LONG room __asm("d1"),
                          register struct bts_accent_state *accent __asm("a2"))
{
    return bts_translate_call(base, in, length, out, room, accent, -1);
}

static LONG lib_language(register struct bts_base *base __asm("a6"),
                         register LONG language __asm("d0"))
{
    if (language < 0 || language >= BTS_LANGUAGES)
        return 0;
    return bts_translate_call(base, NULL, 0, NULL, 0, NULL, (int)language);
}

/* A line of Say for the debug log; private: a text of the user. */
static void lib_log(register struct bts_base *base __asm("a6"),
                    register const char *line __asm("a0"),
                    register LONG private __asm("d0"))
{
    Forbid();
    bts_note(base, private ? NOTE_SAY_TEXT : NOTE_SAY, 0, 0, NULL, line);
    Permit();
}

static void lib_reload(register struct bts_base *base __asm("a6"))
{
    Forbid();
    base->reload = 1;
    if (base->worker != NULL)
        Signal(&base->worker->pr_Task, BTS_WAKE);
    Permit();
}

static LONG lib_speed(register struct bts_base *base __asm("a6"))
{
    return base->speed;
}

static const APTR functions[] = {
    (APTR)lib_open, (APTR)lib_close, (APTR)lib_expunge, (APTR)lib_nothing,
    (APTR)lib_attach, (APTR)lib_begin, (APTR)lib_abort, (APTR)lib_translate,
    (APTR)lib_log, (APTR)lib_reload, (APTR)lib_language, (APTR)lib_speed,
    (APTR)-1
};

const APTR init_table[] = {
    (APTR)sizeof(struct bts_base), (APTR)functions, NULL, (APTR)lib_init
};
