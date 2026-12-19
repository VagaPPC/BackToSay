/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* speak-handler for AmigaOS 3: how dos.library starts it, a C handler
 * (GlobVec -1 in its mount file): the process starts at the first
 * instruction, and the startup packet waits at its message port. */
#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <proto/exec.h>

#include "../../version.h"
#include "../common/handler.h"

struct ExecBase *SysBase; /* the same value for every handler running */

/* In .text itself: the link drops unused functions (--gc-sections), and the
 * sections of the others come after it. */
__attribute__((section(".text"))) LONG start(void)
{
    struct Process *me;
    struct Message *m;

    SysBase = *(struct ExecBase **)4;
    me = (struct Process *)FindTask(NULL);
    while ((m = GetMsg(&me->pr_MsgPort)) == NULL)
        WaitPort(&me->pr_MsgPort);
    speak_handler(me, (struct DosPacket *)m->mn_Node.ln_Name);
    return 0;
}

static const char version[] __attribute__((used)) =
    "$VER: speak-handler " BTS_VERSION_TEXT;
