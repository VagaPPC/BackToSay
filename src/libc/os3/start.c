/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The start of a Shell program that uses our small C library: arguments, a
 * larger stack, exit(). Must be the first object of the link. */
#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <exec/tasks.h>
#include <proto/dos.h>
#include <proto/exec.h>

#include <stdio.h>
#include <stdlib.h>

#include "bts_libc.h"

/* espeak-ng needs about 50 KB in one chain of calls */
#define STACK (128 * 1024)
#define PAINT 0xa5a5a5a5UL
#define ARGUMENTS 32
#define LINE 1024

/* A program starts at its first instruction, and the compiler may put
 * strings before the first function. */
__asm("\t.text\n\t.globl _bts_entry\n_bts_entry:\n\tjra _bts_start\n");

/* long bts_on_stack(struct StackSwapStruct *, long (*function)(void)): calls
 * the function on another stack. exit() comes back here. In assembler since
 * the compiler must not touch the stack in between. */
__asm("_bts_on_stack:\n"
      "\tmovem.l a2-a3/a6,-(sp)\n"
      "\tmove.l 16(sp),a2\n"
      "\tmove.l 20(sp),a3\n"
      "\tmove.l 4.w,a6\n"
      "\tmove.l a2,a0\n"
      "\tjsr -732(a6)\n" /* StackSwap */
      "\tmove.l a2,-(sp)\n"
      "\tmove.l sp,_exit_stack\n"
      "\tjsr (a3)\n"
      "1:\tmove.l (sp)+,a2\n"
      "\tmove.l d0,a3\n"
      "\tmove.l 4.w,a6\n"
      "\tmove.l a2,a0\n"
      "\tjsr -732(a6)\n"
      "\tmove.l a3,d0\n"
      "\tmovem.l (sp)+,a2-a3/a6\n"
      "\trts\n"
      "\t.globl _exit\n"
      "_exit:\n"
      "\tmove.l 4(sp),d0\n"
      "\tmove.l _exit_stack,sp\n"
      "\tjra 1b\n");
long bts_on_stack(struct StackSwapStruct *stack, long (*function)(void));

void bts_set_output(BPTR handle);
int main(int argc, char **argv);

struct ExecBase *SysBase;
APTR exit_stack __attribute__((used));
static ULONG *stack;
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

static long call_main(void)
{
    return main(count, arguments);
}

unsigned long bts_stack_used(void)
{
    const ULONG *p = stack;

    while (p < stack + STACK / 4 && *p == PAINT)
        p++;
    return STACK - (unsigned long)(p - stack) * 4;
}

__attribute__((used)) long bts_start(register char *args __asm("a0"),
                                     register long length __asm("d0"))
{
    struct Process *me;
    struct Message *workbench = NULL;
    struct StackSwapStruct swap;
    long i, result = RETURN_FAIL;

    SysBase = *(struct ExecBase **)4;
    me = (struct Process *)FindTask(NULL);
    if (me->pr_CLI == 0) { /* nothing here to show from an icon */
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
        result = bts_on_stack(&swap, call_main);
        fflush(stdout);
        bts_libc_close();
    }
    if (stack)
        FreeMem(stack, STACK);
    return result;
}
