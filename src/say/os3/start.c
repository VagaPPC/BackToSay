/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Say for AmigaOS 3: how the Shell and Workbench start it. Must be the first
 * object of the link: the program starts at its first instruction. */
#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <proto/exec.h>
#include <workbench/startup.h>

#include "../../version.h"
#include "../common/say.h"

struct ExecBase *SysBase;

/* In .text itself: the link drops unused functions (--gc-sections), and the
 * sections of the others come after it. */
__attribute__((section(".text"))) LONG
start(register char *line __asm("a0"), register LONG length __asm("d0"))
{
    struct Process *me;
    struct Message *wb = NULL;
    LONG rc;

    SysBase = *(struct ExecBase **)4;
    me = (struct Process *)FindTask(NULL);
    if (me->pr_CLI == 0) {
        WaitPort(&me->pr_MsgPort);
        wb = GetMsg(&me->pr_MsgPort);
    }
    rc = say_main(wb ? NULL : line, length, (struct WBStartup *)wb);
    if (wb != NULL) {
        Forbid(); /* our code stays until Workbench has the reply */
        ReplyMsg(wb);
    }
    return rc;
}

static const char version[] __attribute__((used)) =
    "$VER: Say " BTS_VERSION_TEXT;
