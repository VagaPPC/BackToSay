/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* translator.library for AmigaOS 4: how exec loads, opens and removes it.
 * The interface "main" for native programs and the 68k vectors for the old
 * ones, which run under emulation: both made by sfdc from translator.sfd
 * (amiga-abi skill); the functions are in src/translator/common. */
#include <exec/exectags.h>
#include <exec/resident.h>
#include <proto/exec.h>

#include "../../version.h"
#include "../common/translator.h"


static const char name[] = "translator.library";
static const char id[] = "translator.library " BTS_VERSION_TEXT "\r\n";
static const char version[] __attribute__((used)) =
    "$VER: translator.library " BTS_VERSION_TEXT;

struct Library *SysBase;
struct ExecIFace *IExec;

static const struct TagItem copy_tags[];

static void set_node(struct translator_base *base)
{
    base->lib.lib_Node.ln_Type = NT_LIBRARY;
    base->lib.lib_Node.ln_Name = (char *)name;
    base->lib.lib_Version = BTS_VERSION;
    base->lib.lib_Revision = BTS_REVISION;
    base->lib.lib_IdString = (APTR)id;
}

static struct Library *lib_init(struct Library *lib, BPTR segment,
                                struct ExecIFace *exec)
{
    struct translator_base *const base = (struct translator_base *)lib;

    IExec = exec;
    SysBase = exec->Data.LibBase;
    set_node(base);
    base->lib.lib_Flags = LIBF_SUMUSED | LIBF_CHANGED;
    base->segment = segment;
    InitSemaphore(&base->lock);
    bts_accent_start(&base->accent, BTS_ACCENT_DEFAULT);
    return lib;
}

/* TRN-016: a base of its own for each opening, as Devitt's library makes.
 * On AmigaOS 4 that is a library made with the same vectors and interfaces
 * and not in the list: a 68k program calls it through its 68k vectors, a
 * native one through the interfaces it gets from it. */
static struct translator_base *copy_of(struct translator_base *base)
{
    struct translator_base *copy =
        (struct translator_base *)CreateLibrary(copy_tags);

    if (copy == NULL)
        return NULL;
    set_node(copy);
    copy->lib.lib_OpenCnt = 1;
    copy->engine = base->engine;
    copy->parent = base;
    InitSemaphore(&copy->lock);
    bts_accent_start(&copy->accent, BTS_ACCENT_DEFAULT);
    return copy;
}

static ULONG manager_obtain(struct LibraryManagerInterface *self)
{
    return self->Data.RefCount++;
}

static ULONG manager_release(struct LibraryManagerInterface *self)
{
    return self->Data.RefCount--;
}

static BPTR lib_expunge(struct LibraryManagerInterface *self)
{
    struct translator_base *const base =
        (struct translator_base *)self->Data.LibBase;
    const BPTR segment = base->segment;

    if (base->parent != NULL) /* a copy is never in the list */
        return 0;
    if (base->lib.lib_OpenCnt != 0) {
        base->lib.lib_Flags |= LIBF_DELEXP;
        return 0;
    }
    Remove(&base->lib.lib_Node);
    DeleteLibrary(&base->lib);
    return segment;
}

static struct Library *lib_open(struct LibraryManagerInterface *self,
                                ULONG wanted)
{
    struct translator_base *const base =
        (struct translator_base *)self->Data.LibBase;
    struct translator_base *copy;

    (void)wanted; /* OpenLibrary() has already compared the versions */
    base->lib.lib_OpenCnt++; /* translator_open may wait, and break Forbid() */
    base->lib.lib_Flags &= ~LIBF_DELEXP;
    if (translator_open(base)) {
        copy = copy_of(base);
        if (copy != NULL)
            return &copy->lib;
    }
    base->lib.lib_OpenCnt--;
    translator_close(base);
    return NULL;
}

static BPTR lib_close(struct LibraryManagerInterface *self)
{
    struct translator_base *base =
        (struct translator_base *)self->Data.LibBase;

    if (base->parent != NULL) { /* the copy of this opening goes */
        struct translator_base *copy = base;

        base = copy->parent;
        DeleteLibrary(&copy->lib);
    }
    base->lib.lib_OpenCnt--;
    translator_close(base);
    if (base->lib.lib_OpenCnt == 0 && (base->lib.lib_Flags & LIBF_DELEXP)) {
        struct LibraryManagerInterface *const manager =
            ((struct ExtendedLibrary *)((UBYTE *)base + base->lib.lib_PosSize))
                ->ILibrary;

        return lib_expunge(manager);
    }
    return 0;
}

#include "../../backtosay/os4/manager68k.h"

/* The gates from translator.sfd: gate_<name>() for the interface,
 * m68kgate_<name> for the 68k vectors. They turn off __USE_INLINE__ for
 * what they include, so they come after the code above. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wcast-function-type"
#include "translator_os4_gates.c"
#pragma GCC diagnostic pop

static const CONST_APTR manager_vectors[] = {
    (CONST_APTR)manager_obtain, (CONST_APTR)manager_release, NULL, NULL,
    (CONST_APTR)lib_open, (CONST_APTR)lib_close, (CONST_APTR)lib_expunge,
    NULL, (CONST_APTR)-1
};

static const CONST_APTR main_vectors[] = {
    (CONST_APTR)manager_obtain, (CONST_APTR)manager_release, NULL, NULL,
#include "translator_table.h"
    (CONST_APTR)-1
};

#define __SFDC_FUNCTABLE_M68K__
static const CONST_APTR vectors_68k[] = {
    MANAGER68K_VECTORS,
#include "translator_table.h"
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
    { CLT_DataSize, sizeof(struct translator_base) },
    { CLT_InitFunc, (Tag)lib_init },
    { CLT_Interfaces, (Tag)interfaces },
    { CLT_Vector68K, (Tag)vectors_68k },
    { TAG_END, 0 }
};

/* The base of an opening: the same, without the start of the library. */
static const struct TagItem copy_tags[] = {
    { CLT_DataSize, sizeof(struct translator_base) },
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
