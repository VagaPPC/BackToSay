/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* speak-handler for MorphOS, native: how dos.library starts it, a C
 * handler (GlobVec -1 in its mount file). The loader calls __start, the
 * first function of the first object of the link; the startup packet
 * waits at the message port of the process. */
#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <proto/exec.h>

#include "../../version.h"
#include "../common/handler.h"

/* The mark of a native MorphOS file: a variable, as the SDK writes it. The
 * symbol that the linker adds by itself (--defsym) has no type, and with
 * that alone MorphOS starts the file as a PowerUp program, through
 * ppc.library: no command line, and a task of another name. */
const ULONG __abox__ __attribute__((used)) = 1;

struct ExecBase *SysBase; /* the same value for every handler running */

/* For the Version command. --gc-sections drops what no code uses, so
 * __start names it below. */
static const char version[] = "$VER: speak-handler " BTS_VERSION_TEXT;

/* In .text itself: with -ffunction-sections the other functions go to
 * sections of their own, after it. */
__attribute__((section(".text"))) int __start(void)
{
    struct Process *me;
    struct Message *m;

    SysBase = *(struct ExecBase **)4;
    __asm__ volatile("" : : "r"(version)); /* keeps it */
    me = (struct Process *)FindTask(NULL);
    while ((m = GetMsg(&me->pr_MsgPort)) == NULL)
        WaitPort(&me->pr_MsgPort);
    speak_handler(me, (struct DosPacket *)m->mn_Node.ln_Name);
    return 0;
}
