/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Say for MorphOS, native: how the Shell and Workbench start it. The loader
 * calls __start, the first function of the first object of the link, with
 * the line typed and its length, as on AmigaOS 3. */
#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <proto/exec.h>
#include <workbench/startup.h>

#include "../../version.h"
#include "../common/say.h"

/* The mark of a native MorphOS file: a variable, as the SDK writes it. The
 * symbol that the linker adds by itself (--defsym) has no type, and with
 * that alone MorphOS starts the file as a PowerUp program, through
 * ppc.library: no command line, and a task of another name. */
const ULONG __abox__ __attribute__((used)) = 1;

struct ExecBase *SysBase;

/* For the Version command. --gc-sections drops what no code uses, so
 * __start names it below. */
static const char version[] = "$VER: Say " BTS_VERSION_TEXT;

/* In .text itself: with -ffunction-sections the other functions go to
 * sections of their own, after it. */
__attribute__((section(".text"))) int __start(char *line, long length, struct ExecBase *sysbase)
{
    struct Process *me;
    struct Message *wb = NULL;
    int rc;

    (void)sysbase;
    SysBase = *(struct ExecBase **)4;
    __asm__ volatile("" : : "r"(version)); /* keeps it */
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
