/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Wide character functions that libnix lacks. Only for the Phase 0 programs:
 * the device and the library will use src/libc. */
#include <stddef.h>
#include <stdlib.h>
#include <wchar.h>

wchar_t *wcschr(const wchar_t *s, wchar_t c)
{
    for (;; s++) {
        if (*s == c)
            return (wchar_t *)s;
        if (*s == 0)
            return NULL;
    }
}

int wcsncmp(const wchar_t *a, const wchar_t *b, size_t n)
{
    for (; n > 0; a++, b++, n--) {
        if (*a != *b)
            return (*a < *b) ? -1 : 1;
        if (*a == 0)
            break;
    }
    return 0;
}

/* Numbers in SSML attributes are plain ASCII: convert and use strtod. */
double wcstod(const wchar_t *s, wchar_t **end)
{
    char buf[64];
    char *tail;
    size_t n = 0;
    double value;

    while (n < sizeof(buf) - 1 && s[n] > 0 && s[n] < 0x80) {
        buf[n] = (char)s[n];
        n++;
    }
    buf[n] = 0;
    value = strtod(buf, &tail);
    if (end != NULL)
        *end = (wchar_t *)s + (tail - buf);
    return value;
}
