/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* narrator.device for AmigaOS 4: how exec loads, opens and removes it. A
 * device has no interface "main": exec reaches BeginIO and AbortIO through
 * the manager interface "__device", old 68k programs through the 68k
 * vectors, in the order of narrator.sfd. sfdc's gates for AmigaOS 4 look
 * for a main interface, so the doors of this file are written here; the
 * work is in src/narrator/common/entries.c, as on AmigaOS 3. */
#include <exec/emulation.h>
#include <exec/exectags.h>
#include <exec/resident.h>
#include <proto/exec.h>

#include "../../backtosay/common/backtosay.h"
#include "../../version.h"
#include "../common/narrator.h"
#include "narrator_proto.h"


static const char name[] = "narrator.device";
static const char id[] = "narrator.device " BTS_VERSION_TEXT "\r\n";
static const char version[] __attribute__((used)) =
    "$VER: narrator.device " BTS_VERSION_TEXT;

struct Library *SysBase;
struct ExecIFace *IExec;

static struct Library *dev_init(struct Library *lib, BPTR segment,
                                struct ExecIFace *exec)
{
    struct narrator_base *const base = (struct narrator_base *)lib;

    IExec = exec;
    SysBase = exec->Data.LibBase;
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

static struct narrator_base *base_of(struct DeviceManagerInterface *self)
{
    return (struct narrator_base *)self->Data.LibBase;
}

static ULONG manager_obtain(struct DeviceManagerInterface *self)
{
    return self->Data.RefCount++;
}

static ULONG manager_release(struct DeviceManagerInterface *self)
{
    return self->Data.RefCount--;
}

static APTR dev_expunge(struct DeviceManagerInterface *self)
{
    struct narrator_base *const base = base_of(self);
    const BPTR segment = base->segment;

    if (base->lib.lib_OpenCnt != 0) {
        base->lib.lib_Flags |= LIBF_DELEXP;
        return 0;
    }
    Remove(&base->lib.lib_Node);
    DeleteLibrary(&base->lib);
    return (APTR)segment;
}

static VOID dev_open(struct DeviceManagerInterface *self,
                     struct IORequest *request, ULONG unit, ULONG flags)
{
    struct narrator_base *const base = base_of(self);
    struct narrator_rb *const io = (struct narrator_rb *)request;
    LONG error;

    (void)flags;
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

static APTR dev_close(struct DeviceManagerInterface *self,
                      struct IORequest *request)
{
    struct narrator_base *const base = base_of(self);

    base->lib.lib_OpenCnt--;
    narrator_close(base, (struct narrator_rb *)request);
    if (base->lib.lib_OpenCnt == 0 && (base->lib.lib_Flags & LIBF_DELEXP))
        return dev_expunge(self);
    return 0;
}

static VOID dev_begin(struct DeviceManagerInterface *self,
                      struct IORequest *io)
{
    lib_BeginIO(self->Data.LibBase, io);
}

/* exec's AbortIO() of AmigaOS 4 passes on what this answers. */
static LONG dev_abort(struct DeviceManagerInterface *self,
                      struct IORequest *io)
{
    return lib_AbortIO(self->Data.LibBase, io);
}

/* The 68k vectors: the library base in A6, the request in A1. A device
 * keeps its manager interface in IDevice; ILibrary is NULL. */
static struct DeviceManagerInterface *manager_of(ULONG *regs)
{
    struct Library *const lib = (struct Library *)regs[REG68K_A6 / 4];

    return ((struct ExtendedLibrary *)((UBYTE *)lib + lib->lib_PosSize))
        ->IDevice;
}

static ULONG m68k_open_ppc(ULONG *regs)
{
    dev_open(manager_of(regs), (struct IORequest *)regs[REG68K_A1 / 4],
             regs[REG68K_D0 / 4], regs[REG68K_D1 / 4]);
    return 0;
}

static ULONG m68k_close_ppc(ULONG *regs)
{
    return (ULONG)dev_close(manager_of(regs),
                            (struct IORequest *)regs[REG68K_A1 / 4]);
}

static ULONG m68k_expunge_ppc(ULONG *regs)
{
    return (ULONG)dev_expunge(manager_of(regs));
}

static ULONG m68k_nothing_ppc(ULONG *regs)
{
    (void)regs;
    return 0;
}

static ULONG m68k_begin_ppc(ULONG *regs)
{
    dev_begin(manager_of(regs), (struct IORequest *)regs[REG68K_A1 / 4]);
    return 0;
}

static ULONG m68k_abort_ppc(ULONG *regs)
{
    return (ULONG)dev_abort(manager_of(regs),
                            (struct IORequest *)regs[REG68K_A1 / 4]);
}

static const struct EmuTrap m68k_open = { TRAPINST, TRAPTYPE, m68k_open_ppc };
static const struct EmuTrap m68k_close = { TRAPINST, TRAPTYPE,
                                           m68k_close_ppc };
static const struct EmuTrap m68k_expunge = { TRAPINST, TRAPTYPE,
                                             m68k_expunge_ppc };
static const struct EmuTrap m68k_nothing = { TRAPINST, TRAPTYPE,
                                             m68k_nothing_ppc };
static const struct EmuTrap m68k_begin = { TRAPINST, TRAPTYPE,
                                           m68k_begin_ppc };
static const struct EmuTrap m68k_abort = { TRAPINST, TRAPTYPE,
                                           m68k_abort_ppc };

static const CONST_APTR manager_vectors[] = {
    (CONST_APTR)manager_obtain, (CONST_APTR)manager_release, NULL, NULL,
    (CONST_APTR)dev_open, (CONST_APTR)dev_close, (CONST_APTR)dev_expunge,
    NULL, (CONST_APTR)dev_begin, (CONST_APTR)dev_abort, (CONST_APTR)-1
};

/* In the order of narrator.sfd, after the four of every device. */
static const CONST_APTR vectors_68k[] = {
    (CONST_APTR)&m68k_open, (CONST_APTR)&m68k_close,
    (CONST_APTR)&m68k_expunge, (CONST_APTR)&m68k_nothing,
    (CONST_APTR)&m68k_begin, (CONST_APTR)&m68k_abort, (CONST_APTR)-1
};

static const struct TagItem manager_tags[] = {
    { MIT_Name, (Tag)"__device" },
    { MIT_VectorTable, (Tag)manager_vectors },
    { MIT_Version, 1 },
    { TAG_END, 0 }
};

static const CONST_APTR interfaces[] = { manager_tags, NULL };

static const struct TagItem create_tags[] = {
    { CLT_DataSize, sizeof(struct narrator_base) },
    { CLT_InitFunc, (Tag)dev_init },
    { CLT_Interfaces, (Tag)interfaces },
    { CLT_Vector68K, (Tag)vectors_68k },
    { TAG_END, 0 }
};

static const struct Resident resident __attribute__((used)) = {
    RTC_MATCHWORD, (struct Resident *)&resident, (APTR)(&resident + 1),
    RTF_NATIVE | RTF_AUTOINIT, BTS_VERSION, NT_DEVICE, 0, (char *)name,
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
