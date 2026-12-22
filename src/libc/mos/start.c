/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The start of a Shell program that uses our small C library on MorphOS:
 * arguments, a larger stack, exit(). The loader calls __start, which must
 * be the first function of the first object of the link
 * (-fno-toplevel-reorder), and runs the file as native PowerPC code only
 * if it has __abox__. */
#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <exec/tasks.h>
#include <proto/dos.h>
#include <proto/exec.h>

#include <stdio.h>
#include <stdlib.h>

#include "bts_libc.h"

/* espeak-ng needs about 50 KB in one chain of calls; PowerPC frames are
 * larger than those of the 68k: as much as on AmigaOS 4 */
#define STACK (256 * 1024)
#define PAINT 0xa5a5a5a5UL
#define ARGUMENTS 32
#define LINE 1024

void bts_set_output(BPTR handle);
int main(int argc, char **argv);
static void split(const char *from, long length);
static long run(void);

/* The mark of a native MorphOS file: a variable, as the SDK writes it
 * (see src/say/mos/start.c). */
const ULONG __abox__ __attribute__((used)) = 1;
struct ExecBase *SysBase;
static void *back[5]; /* for exit(): __builtin_setjmp */
static int exit_code;
static ULONG *stack;
static char line[LINE];
static char *arguments[ARGUMENTS + 1];
static int count;

int __start(char *args, long length, struct ExecBase *sysbase);

/* Before everything else in this file: see above. */
int __start(char *args, long length, struct ExecBase *sysbase)
{
    struct Process *me;
    struct StackSwapStruct swap;
    struct PPCStackSwapArgs none = { { 0 } };
    long i, result = RETURN_FAIL;

    (void)sysbase;
    SysBase = *(struct ExecBase **)4;
    me = (struct Process *)FindTask(NULL);
    if (me->pr_CLI == 0) { /* nothing here to show from an icon */
        struct Message *workbench;

        WaitPort(&me->pr_MsgPort);
        workbench = GetMsg(&me->pr_MsgPort);
        Forbid(); /* until we are gone: then our code may be unloaded */
        ReplyMsg(workbench);
        return result;
    }
    split(args, length);
    stack = AllocMem(STACK, MEMF_ANY);
    if (stack && bts_libc_open()) {
        for (i = 0; i < STACK / 4; i++)
            stack[i] = PAINT;
        bts_set_output(Output());
        swap.stk_Lower = stack;
        swap.stk_Upper = (ULONG)stack + STACK;
        swap.stk_Pointer = (APTR)swap.stk_Upper;
        result = NewPPCStackSwap(&swap, (APTR)run, &none);
        fflush(stdout);
        bts_libc_close();
    }
    if (stack)
        FreeMem(stack, STACK);
    return result;
}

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

/* On the new stack: exit() comes back here, never across the swap. */
static long run(void)
{
    if (__builtin_setjmp(back) == 0)
        return main(count, arguments);
    return exit_code;
}

void exit(int code)
{
    exit_code = code;
    __builtin_longjmp(back, 1);
}

unsigned long bts_stack_used(void)
{
    const ULONG *p = stack;

    while (p < stack + STACK / 4 && *p == PAINT)
        p++;
    return STACK - (unsigned long)(p - stack) * 4;
}
