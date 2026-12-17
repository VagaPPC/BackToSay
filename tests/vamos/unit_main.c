/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Runs a test of tests/host on 68k. The Makefile renames its main(), and takes
 * away the last line, which tells how much stack was used, C library included:
 * vamos has one output for stdout and stderr. */
#include <stdio.h>

#include <exec/tasks.h>
#include <proto/exec.h>

#define PAINT 0xa5
#define MARGIN 1024 /* left alone below the current stack pointer */

/* Read by swapstack.o, which gives the program a stack of this size. */
unsigned long __stack = 128 * 1024;

int test_main(int argc, char **argv);

int main(void)
{
    static char *argv[] = { "test", NULL };
    struct Task *me = FindTask(NULL);
    unsigned char here, *p = me->tc_SPLower, *top = me->tc_SPUpper;
    int result;

    if (&here < p || &here > top || top - p < (long)__stack) {
        puts("the stack was not enlarged");
        return 20;
    }
    while (p < &here - MARGIN)
        *p++ = PAINT;
    result = test_main(1, argv);
    for (p = me->tc_SPLower; p < top && *p == PAINT; p++)
        ;
    printf("stack used: %ld\n", (long)(top - p));
    return result ? 20 : 0;
}
