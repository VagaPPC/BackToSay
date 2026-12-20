/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* backtosay.library for AmigaOS 4: how exec loads, opens and removes it.
 * Two doors to the same functions: the interface "main" for native callers,
 * and the 68k vectors for the narrator.device and translator.library of
 * AmigaOS 3, which run under emulation. Both are made by sfdc from
 * backtosay.sfd (amiga-abi skill); the functions are in
 * src/backtosay/common/entries.c. */
#include <exec/exectags.h>
#include <exec/memory.h>
#include <exec/resident.h>
#include <proto/exec.h>

#include "internal.h"
#include "version.h"


static const char name[] = "backtosay.library";
static const char id[] = "backtosay.library " BTS_VERSION_TEXT "\r\n";
static const char version[] __attribute__((used)) =
    "$VER: backtosay.library " BTS_VERSION_TEXT;

struct Library *SysBase;
struct ExecIFace *IExec;
struct bts_base *bts;

/* From the linker script of OS4: the initialised data, then the rest. */
extern UBYTE _DATA_BASE_[], _edata[], __bss_start[], _end[];

/* Every start of the worker finds the global variables as after loading:
 * espeak-ng was made to be started once. No worker is running. */
void bts_reset_data(struct bts_base *base)
{
    struct ExecIFace *const exec = IExec;
    struct Library *const sys = SysBase;
    const UBYTE *from = base->data;
    UBYTE *to;

    for (to = _DATA_BASE_; to < _edata; to++)
        *to = *from++;
    for (to = __bss_start; to < _end; to++)
        *to = 0;
    __asm volatile("" : : : "memory");
    IExec = exec;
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

static struct Library *lib_init(struct Library *lib, BPTR segment,
                                struct ExecIFace *exec)
{
    struct bts_base *const base = (struct bts_base *)lib;
    const ULONG size = _edata - _DATA_BASE_;
    ULONG i;

    IExec = exec;
    SysBase = exec->Data.LibBase;
    base->segment = segment;
    base->data = AllocVecTags(size + 1, AVT_Type, MEMF_SHARED, TAG_DONE);
    if (base->data == NULL)
        return NULL;
    IExec = NULL; /* as on disk */
    SysBase = NULL;
    for (i = 0; i < size; i++)
        base->data[i] = _DATA_BASE_[i];
    IExec = exec;
    SysBase = exec->Data.LibBase;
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

static ULONG manager_obtain(struct LibraryManagerInterface *self)
{
    return self->Data.RefCount++;
}

static ULONG manager_release(struct LibraryManagerInterface *self)
{
    return self->Data.RefCount--;
}

static struct Library *lib_open(struct LibraryManagerInterface *self,
                                ULONG wanted)
{
    struct bts_base *const base = (struct bts_base *)self->Data.LibBase;

    (void)wanted; /* OpenLibrary() has already compared the versions */
    base->lib.lib_OpenCnt++;
    base->lib.lib_Flags &= ~LIBF_DELEXP;
    return &base->lib;
}

/* The worker frees the engine, which is most of the memory, and then ends;
 * the next call removes the library too. */
static BPTR lib_expunge(struct LibraryManagerInterface *self)
{
    struct bts_base *const base = (struct bts_base *)self->Data.LibBase;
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
    DeleteLibrary(&base->lib);
    return segment;
}

static BPTR lib_close(struct LibraryManagerInterface *self)
{
    struct bts_base *const base = (struct bts_base *)self->Data.LibBase;

    bts_note(base, NOTE_CLOSE, 0, 0, NULL, NULL); /* exec is in Forbid() */
    if (--base->lib.lib_OpenCnt == 0 && (base->lib.lib_Flags & LIBF_DELEXP))
        return lib_expunge(self);
    return 0;
}

#include "manager68k.h"

/* The gates from backtosay.sfd: gate_<name>() for the interface,
 * m68kgate_<name> for the 68k vectors. They turn off __USE_INLINE__ for
 * what they include, so they come after the code above. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcast-function-type"
#include "backtosay_os4_gates.c"
#pragma GCC diagnostic pop

static const CONST_APTR manager_vectors[] = {
    (CONST_APTR)manager_obtain, (CONST_APTR)manager_release, NULL, NULL,
    (CONST_APTR)lib_open, (CONST_APTR)lib_close, (CONST_APTR)lib_expunge,
    NULL, (CONST_APTR)-1
};

static const CONST_APTR main_vectors[] = {
    (CONST_APTR)manager_obtain, (CONST_APTR)manager_release, NULL, NULL,
#include "backtosay_table.h"
    (CONST_APTR)-1
};

#define __SFDC_FUNCTABLE_M68K__
static const CONST_APTR vectors_68k[] = {
    MANAGER68K_VECTORS,
#include "backtosay_table.h"
    (CONST_APTR)-1
};
#undef __SFDC_FUNCTABLE_M68K__

static const struct TagItem manager_tags[] = {
    { MIT_Name, (Tag)"__library" },
    { MIT_VectorTable, (Tag)manager_vectors },
    { MIT_Version, 1 },
    { TAG_END, 0 }
};

static const struct TagItem main_tags[] = {
    { MIT_Name, (Tag)"main" },
    { MIT_VectorTable, (Tag)main_vectors },
    { MIT_Version, 1 },
    { TAG_END, 0 }
};

static const CONST_APTR interfaces[] = { manager_tags, main_tags, NULL };

static const struct TagItem create_tags[] = {
    { CLT_DataSize, sizeof(struct bts_base) },
    { CLT_InitFunc, (Tag)lib_init },
    { CLT_Interfaces, (Tag)interfaces },
    { CLT_Vector68K, (Tag)vectors_68k },
    { TAG_END, 0 }
};

static const struct Resident resident __attribute__((used)) = {
    RTC_MATCHWORD, (struct Resident *)&resident, (APTR)(&resident + 1),
    RTF_NATIVE | RTF_AUTOINIT, BTS_VERSION, NT_LIBRARY, 0, (char *)name,
    (char *)id, (APTR)create_tags
};

/* Started by mistake from the Shell: an ELF program begins at _start. It
 * names the resident tag, which the linker would otherwise drop with the
 * sections nobody calls. */
int _start(void)
{
    __asm volatile("" : : "r"(&resident));
    return 20;
}
