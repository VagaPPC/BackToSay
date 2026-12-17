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

#include "bts_libc.h"

int test_main(int argc, char **argv);

int main(int argc, char **argv)
{
    int result = test_main(argc, argv);

    printf("stack used: %lu\n", bts_stack_used());
    return result ? 20 : 0;
}
