/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#ifndef BACKTOSAY_LIBC_STDLIB_H
#define BACKTOSAY_LIBC_STDLIB_H

#include <stddef.h>

void *malloc(size_t size);
void *calloc(size_t count, size_t size);
void *realloc(void *old, size_t size);
void free(void *memory);

/* Not here: a program gets it from start.c. Nothing inside a library or a
 * device may call it. */
void exit(int code) __attribute__((noreturn));

int abs(int n);
int atoi(const char *text);
long strtol(const char *text, char **end, int base); /* base 10 or 16 */
char *getenv(const char *name); /* always NULL */
int mkstemp(char *name);        /* always fails */

/* Keeps the order of equal elements. */
void qsort(void *array, size_t count, size_t size,
           int (*compare)(const void *, const void *));

#endif
