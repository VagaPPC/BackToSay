/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* speak-handler for AmigaOS 4, native: dos.library starts it as a process
 * (GlobVec -1 in its mount file), and the startup packet waits at its
 * message port, as on AmigaOS 3. */
#include <dos/dosextens.h>
#include <exec/exec.h>
#include <proto/exec.h>

#include "../../version.h"
#include "../common/handler.h"

struct ExecIFace *IExec; /* the same value for every handler running */

/* For the Version command. --gc-sections drops what no code uses, so
 * _start names it below. */
static const char version[] = "$VER: speak-handler " BTS_VERSION_TEXT;

int32 _start(STRPTR args, int32 length, struct ExecBase *sysbase)
{
    struct Process *me;
    struct Message *m;

    (void)args;
    (void)length;
    IExec = (struct ExecIFace *)sysbase->MainInterface;
    __asm__ volatile("" : : "r"(version)); /* keeps it */
    me = (struct Process *)FindTask(NULL);
    while ((m = GetMsg(&me->pr_MsgPort)) == NULL)
        WaitPort(&me->pr_MsgPort);
    speak_handler(me, (struct DosPacket *)m->mn_Node.ln_Name);
    return 0;
}
