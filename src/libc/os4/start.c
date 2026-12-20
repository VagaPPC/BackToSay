/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The start of a Shell program that uses our small C library on AmigaOS 4:
 * the interface of exec, arguments, exit(). The Shell gives the stack the
 * $STACK cookie asks for, so there is no stack to swap as on AmigaOS 3. */
#include <dos/dosextens.h>
#include <exec/exec.h>
#include <proto/dos.h>
#include <proto/exec.h>

#include <stdio.h>
#include <stdlib.h>

#include "bts_libc.h"

/* espeak-ng needs about 50 KB in one chain of calls; PowerPC frames are
 * larger than those of the 68k */
static const char stack_cookie[] __attribute__((used)) = "$STACK: 262144";
#define PAINT 0xa5a5a5a5UL
#define MARGIN 1024 /* below the frame of _start, left alone */
#define ARGUMENTS 32
#define LINE 1024

void bts_set_output(BPTR handle);
int main(int argc, char **argv);

struct ExecIFace *IExec;
static void *back[5]; /* for exit(): __builtin_setjmp */
static int exit_code;
static ULONG *lowest, *highest; /* the part of the stack painted */
static char line[LINE];
static char *arguments[ARGUMENTS + 1];
static int count;

/* Words, or text between quotes. */
static void split(const char *from, long length)
{
    char *to = line, *const end = line + LINE - 1;
    const char *const stop = from + length;

    arguments[count++] = to; /* no name of the program */
    to++;
    for (;;) {
        char quote = 0;
        while (from < stop && (*from == ' ' || *from == '\t' || *from == '\n'))
            from++;
        if (from >= stop || *from == 0 || count == ARGUMENTS || to >= end)
            return;
        arguments[count++] = to;
        if (*from == '"')
            quote = *from++;
        while (from < stop && to < end && *from != '\n' &&
               (quote ? *from != quote : *from != ' ' && *from != '\t'))
            *to++ = *from++;
        if (quote && from < stop)
            from++;
        *to++ = 0;
    }
}

/* The free part of the stack, painted so that bts_stack_used() can see how
 * deep the program went. Not inlined: its frame must lie below that of
 * _start, which keeps running. */
static void __attribute__((noinline)) paint(struct Task *me)
{
    volatile ULONG here;
    ULONG *p;

    lowest = (ULONG *)(((ULONG)me->tc_SPLower + 3) & ~3UL);
    highest = (ULONG *)(((ULONG)&here - MARGIN) & ~3UL);
    for (p = lowest; p < highest; p++)
        *p = PAINT;
}

unsigned long bts_stack_used(void)
{
    const ULONG *p = lowest;

    while (p < highest && *p == PAINT)
        p++;
    return (unsigned long)(highest - p) * 4 + MARGIN;
}

void exit(int code)
{
    exit_code = code;
    __builtin_longjmp(back, 1);
}

int32 _start(STRPTR args, int32 length, struct ExecBase *sysbase)
{
    struct Process *me;
    int32 result = RETURN_FAIL;

    IExec = (struct ExecIFace *)sysbase->MainInterface;
    me = (struct Process *)FindTask(NULL);
    if (me->pr_CLI == 0) { /* nothing here to show from an icon */
        struct Message *workbench;

        WaitPort(&me->pr_MsgPort);
        workbench = GetMsg(&me->pr_MsgPort);
        Forbid(); /* until we are gone: then our code may be unloaded */
        ReplyMsg(workbench);
        return result;
    }
    split((const char *)args, length);
    if (bts_libc_open()) {
        bts_set_output(Output());
        paint(&me->pr_Task);
        if (__builtin_setjmp(back) == 0)
            result = main(count, arguments);
        else
            result = exit_code;
        fflush(stdout);
        bts_libc_close();
    }
    return result;
}
