/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include <wchar.h>

wchar_t *wcschr(const wchar_t *s, wchar_t c)
{
    for (; *s != c; s++)
        if (*s == 0)
            return NULL;
    return (wchar_t *)s;
}

size_t wcslen(const wchar_t *s)
{
    const wchar_t *p = s;

    while (*p)
        p++;
    return (size_t)(p - s);
}

int wcsncmp(const wchar_t *a, const wchar_t *b, size_t n)
{
    for (; n > 0 && *a && *a == *b; a++, b++, n--)
        ;
    return n == 0 || *a == *b ? 0 : *a < *b ? -1 : 1;
}

wchar_t *wcsncpy(wchar_t *to, const wchar_t *from, size_t n)
{
    wchar_t *t = to;

    for (; n > 0 && *from; n--)
        *t++ = *from++;
    for (; n > 0; n--)
        *t++ = 0;
    return to;
}

/* For the numbers of SSML, such as "+1.5st". One division at the end, so
 * that a number with few digits is exact. */
double wcstod(const wchar_t *s, wchar_t **end)
{
    const wchar_t *p = s;
    double value = 0, divisor = 1;
    int negative = 0, digits = 0, after_point = 0;

    while (*p == ' ' || (*p >= '\t' && *p <= '\r'))
        p++;
    if (*p == '+' || *p == '-')
        negative = *p++ == '-';
    for (;; p++) {
        if (*p >= '0' && *p <= '9') {
            digits++;
            if (after_point && divisor >= 1e15)
                continue; /* nothing that a double can hold */
            value = value * 10 + (int)(*p - '0');
            if (after_point)
                divisor *= 10;
        } else if (*p == '.' && !after_point) {
            after_point = 1;
        } else {
            break;
        }
    }
    if (end)
        *end = (wchar_t *)(digits ? p : s);
    value /= divisor;
    return negative ? -value : value;
}
