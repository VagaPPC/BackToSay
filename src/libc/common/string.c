/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Plain loops: the time goes into the synthesis, not here. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include <ctype.h>

/* Words when both sides are aligned, for the blocks of audio and tables. */
#define WORD sizeof(uint32_t)
#define ALIGNED(a, b) ((((uintptr_t)(a) | (uintptr_t)(b)) & (WORD - 1)) == 0)
typedef uint32_t __attribute__((may_alias)) word;

void *memcpy(void *to, const void *from, size_t n)
{
    unsigned char *t = to;
    const unsigned char *f = from;

    if (ALIGNED(t, f))
        for (; n >= WORD; n -= WORD, t += WORD, f += WORD)
            *(word *)(void *)t = *(const word *)(const void *)f;
    for (; n > 0; n--)
        *t++ = *f++;
    return to;
}

void *memmove(void *to, const void *from, size_t n)
{
    unsigned char *t = to;
    const unsigned char *f = from;

    if (t <= f || t >= f + n)
        return memcpy(to, from, n);
    while (n-- > 0)
        t[n] = f[n];
    return to;
}

void *memset(void *to, int c, size_t n)
{
    unsigned char *t = to;
    const uint32_t four = (unsigned char)c * 0x01010101UL;

    for (; n > 0 && !ALIGNED(t, 0); n--)
        *t++ = (unsigned char)c;
    for (; n >= WORD; n -= WORD, t += WORD)
        *(word *)(void *)t = four;
    for (; n > 0; n--)
        *t++ = (unsigned char)c;
    return to;
}

int memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = a, *y = b;

    for (; n > 0; n--, x++, y++)
        if (*x != *y)
            return *x - *y;
    return 0;
}

void *memchr(const void *s, int c, size_t n)
{
    const unsigned char *p = s;

    for (; n > 0; n--, p++)
        if (*p == (unsigned char)c)
            return (void *)p;
    return NULL;
}

size_t strlen(const char *s)
{
    const char *p = s;

    while (*p)
        p++;
    return (size_t)(p - s);
}

char *strcpy(char *to, const char *from)
{
    char *t = to;

    while ((*t++ = *from++) != 0)
        ;
    return to;
}

char *strncpy(char *to, const char *from, size_t n)
{
    char *t = to;

    for (; n > 0 && *from; n--)
        *t++ = *from++;
    for (; n > 0; n--)
        *t++ = 0;
    return to;
}

char *strcat(char *to, const char *from)
{
    strcpy(to + strlen(to), from);
    return to;
}

char *strncat(char *to, const char *from, size_t n)
{
    char *t = to + strlen(to);

    for (; n > 0 && *from; n--)
        *t++ = *from++;
    *t = 0;
    return to;
}

int strcmp(const char *a, const char *b)
{
    for (; *a && *a == *b; a++, b++)
        ;
    return (unsigned char)*a - (unsigned char)*b;
}

int strncmp(const char *a, const char *b, size_t n)
{
    for (; n > 0 && *a && *a == *b; a++, b++, n--)
        ;
    return n ? (unsigned char)*a - (unsigned char)*b : 0;
}

int strcasecmp(const char *a, const char *b)
{
    for (; *a && tolower((unsigned char)*a) == tolower((unsigned char)*b);
         a++, b++)
        ;
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

char *strchr(const char *s, int c)
{
    for (; *s != (char)c; s++)
        if (*s == 0)
            return NULL;
    return (char *)s;
}

char *strrchr(const char *s, int c)
{
    const char *last = NULL;

    do
        if (*s == (char)c)
            last = s;
    while (*s++);
    return (char *)last;
}

size_t strspn(const char *s, const char *accept)
{
    const char *p = s;

    while (*p && strchr(accept, *p))
        p++;
    return (size_t)(p - s);
}

size_t strcspn(const char *s, const char *stop)
{
    const char *p = s;

    while (*p && !strchr(stop, *p))
        p++;
    return (size_t)(p - s);
}

char *strstr(const char *s, const char *word)
{
    const size_t n = strlen(word);

    for (;; s++) {
        if (strncmp(s, word, n) == 0)
            return (char *)s;
        if (*s == 0)
            return NULL;
    }
}

char *strtok(char *s, const char *separators)
{
    static char *rest = NULL;

    if (s == NULL)
        s = rest;
    if (s == NULL)
        return NULL;
    s += strspn(s, separators);
    if (*s == 0) {
        rest = NULL;
        return NULL;
    }
    rest = s + strcspn(s, separators);
    if (*rest)
        *rest++ = 0;
    else
        rest = NULL;
    return s;
}

char *strdup(const char *s)
{
    const size_t size = strlen(s) + 1;
    char *copy = malloc(size);

    return copy ? memcpy(copy, s, size) : NULL;
}

int strerror_r(int error, char *to, size_t size)
{
    snprintf(to, size, "error %d", error);
    return 0;
}
