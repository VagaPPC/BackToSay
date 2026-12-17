/*
 * start_module.h - loads a 68k library or device from a file and starts it
 *
 * Copyright (C) 2026 BackToSay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Needed in vamos, which opens neither 68k devices nor libraries older than
 * AmigaOS 2. The module stays loaded until the program ends, so this is for
 * vamos only: never on a real Amiga.
 */
#ifndef BACKTOSAY_START_MODULE_H
#define BACKTOSAY_START_MODULE_H

#include <dos/dos.h>
#include <exec/execbase.h>
#include <exec/resident.h>
#include <proto/dos.h>
#include <proto/exec.h>

static BOOL start_module(const char *file)
{
    BPTR seg = LoadSeg((STRPTR)file);
    UWORD *code, *end;
    APTR init;

    if (!seg)
        return FALSE;
    code = (UWORD *)((ULONG *)BADDR(seg) + 1);
    end = (UWORD *)((char *)code + ((ULONG *)BADDR(seg))[-1] - 8 -
                    sizeof(struct Resident));
    init = code; /* before V36 a module started at its first instruction */
    for (; code < end; code++) {
        struct Resident *res = (struct Resident *)code;
        if (*code == RTC_MATCHWORD && res->rt_MatchTag == res) {
            if ((res->rt_Flags & RTF_AUTOINIT) && res->rt_Type == NT_DEVICE) {
                /* vamos does this only for libraries */
                APTR *t = (APTR *)res->rt_Init;
                struct Library *dev = MakeLibrary(t[1], t[2], (ULONG (*)())t[3],
                                                  (ULONG)t[0], seg);
                if (dev)
                    AddTail(&SysBase->DeviceList, &dev->lib_Node);
                return dev != NULL;
            }
            if (res->rt_Flags & RTF_AUTOINIT)
                return InitResident(res, seg) != NULL;
            init = res->rt_Init;
            break;
        }
    }
    {
        register APTR a1 __asm("a1") = init;
        register BPTR a0 __asm("a0") = seg;
        register struct ExecBase *a6 __asm("a6") = SysBase;
        register ULONG d0 __asm("d0") = 0;

        __asm volatile("movem.l d2-d7/a2-a5,-(sp)\n\tjsr (%1)\n\t"
                       "movem.l (sp)+,d2-d7/a2-a5"
                       : "+r"(d0), "+a"(a1), "+a"(a0) : "r"(a6)
                       : "d1", "cc", "memory");
    }
    return TRUE;
}

#endif
