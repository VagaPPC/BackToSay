/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Say for AmigaOS 4, native: how the Shell and Workbench start it. The
 * arguments come as on AmigaOS 3, the line typed and its length. */
#include <dos/dosextens.h>
#include <exec/exec.h>
#include <proto/exec.h>
#include <workbench/startup.h>

#include "../../version.h"
#include "../common/say.h"
#include "../common/window.h"

struct ExecIFace *IExec;

/* For the Version command. --gc-sections drops what no code uses, so
 * _start names it below. */
static const char version[] = "$VER: Say " BTS_VERSION_TEXT;

int32 _start(STRPTR line, int32 length, struct ExecBase *sysbase)
{
    struct Process *me;
    struct Message *wb = NULL;
    int32 rc;

    IExec = (struct ExecIFace *)sysbase->MainInterface;
    __asm__ volatile("" : : "r"(version)); /* keeps it */
    me = (struct Process *)FindTask(NULL);
    if (me->pr_CLI == 0) {
        WaitPort(&me->pr_MsgPort);
        wb = GetMsg(&me->pr_MsgPort);
    }
    rc = say_main(wb ? NULL : (char *)line, length, (struct WBStartup *)wb);
    if (wb != NULL) {
        Forbid(); /* our code stays until Workbench has the reply */
        ReplyMsg(wb);
    }
    return rc;
}

/* The MUI window comes with step 3 of Phase 4 (docs/plan.md). Until then
 * there is none, and Say opens its console window instead (SAY-015). */
int say_window(struct WBStartup *wb)
{
    (void)wb;
    return 0;
}
