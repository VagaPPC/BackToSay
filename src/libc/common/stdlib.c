/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <locale.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

int errno;

char *getenv(const char *name)
{
    (void)name;
    return NULL;
}

char *setlocale(int category, const char *locale)
{
    (void)category;
    (void)locale;
    return NULL;
}

time_t time(time_t *to)
{
    if (to)
        *to = 0;
    return 0;
}

int mkstemp(char *name)
{
    (void)name;
    return -1;
}

int close(int file)
{
    (void)file;
    return -1;
}

int abs(int n)
{
    return n < 0 ? -n : n;
}

static int digit(int c)
{
    return isdigit(c) ? c - '0' : isalpha(c) ? tolower(c) - 'a' + 10 : 99;
}

long strtol(const char *text, char **end, int base)
{
    const char *p = text, *first;
    unsigned long value = 0, limit;
    int negative = 0, too_big = 0;

    while (isspace(*p))
        p++;
    if (*p == '+' || *p == '-')
        negative = *p++ == '-';
    if (base == 16 && p[0] == '0' && (p[1] | 32) == 'x' && digit(p[2]) < 16)
        p += 2;
    limit = (unsigned long)LONG_MAX + (unsigned long)negative;
    for (first = p; digit(*p) < base; p++) {
        unsigned long d = (unsigned long)digit(*p);
        if (value > (limit - d) / (unsigned long)base)
            too_big = 1;
        else
            value = value * (unsigned long)base + d;
    }
    if (end)
        *end = (char *)(p == first ? text : p);
    if (too_big) {
        errno = ERANGE;
        return negative ? LONG_MIN : LONG_MAX;
    }
    return negative ? (long)(0 - value) : (long)value;
}

int atoi(const char *text)
{
    return (int)strtol(text, NULL, 10);
}

typedef int compare_function(const void *, const void *);

/* Sorts two halves, then joins them in spare. */
static void merge_sort(char *a, size_t n, size_t size,
                       compare_function *compare, char *spare)
{
    const size_t half = n / 2;
    char *left = a, *right = a + half * size, *to = spare;
    char *const middle = right, *const end = a + n * size;

    if (n < 2)
        return;
    merge_sort(a, half, size, compare, spare);
    merge_sort(middle, n - half, size, compare, spare);
    while (left < middle && right < end) {
        char **from = compare(left, right) <= 0 ? &left : &right;
        memcpy(to, *from, size);
        *from += size;
        to += size;
    }
    memcpy(to, left, (size_t)(middle - left));
    to += middle - left;
    memcpy(a, spare, (size_t)(to - spare)); /* the rest is in its place */
}

void qsort(void *array, size_t count, size_t size, compare_function *compare)
{
    char *spare = malloc(count * size + 1), *a = array;
    size_t i, j, k;

    if (spare) {
        merge_sort(a, count, size, compare, spare);
        free(spare);
        return;
    }
    /* no memory: slower, but it never fails */
    for (i = 1; i < count; i++)
        for (j = i; j > 0 && compare(a + (j - 1) * size, a + j * size) > 0; j--)
            for (k = 0; k < size; k++) {
                char *x = a + j * size + k, c = *x;
                *x = *(x - size);
                *(x - size) = c;
            }
}
