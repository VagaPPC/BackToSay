/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* For the tests that run on Linux and on 68k: both must print the same lines,
 * and the digest stands for all the results that are not printed. */
#ifndef BACKTOSAY_CHECK_H
#define BACKTOSAY_CHECK_H

/* Where espeak_Initialize finds the voices; the Makefile gives both. */
#ifndef DATA_DIR
#define DATA_DIR "."
#endif

static unsigned long digest = 2166136261UL; /* FNV-1a, 32 bits */

static inline void digest_text(const char *text)
{
    do
        digest = ((digest ^ (unsigned char)*text) * 16777619UL) & 0xffffffffUL;
    while (*text++);
}

static inline void digest_number(long n)
{
    int i;

    for (i = 0; i < 4; i++)
        digest = ((digest ^ ((n >> (i * 8)) & 255)) * 16777619UL) &
                 0xffffffffUL;
}

/* 0 to n - 1. Not rand(), which is another one in every C library. */
static inline int pick(int n)
{
    static unsigned long seed = 1;

    seed = (seed * 1103515245UL + 12345UL) & 0xffffffffUL;
    return (int)((seed >> 16) % (unsigned long)n);
}

#endif
