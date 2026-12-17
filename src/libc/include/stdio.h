/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#ifndef BACKTOSAY_LIBC_STDIO_H
#define BACKTOSAY_LIBC_STDIO_H

#include <stdarg.h>
#include <stddef.h>

typedef struct bts_file FILE;

#define EOF (-1)
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

/* Both write nowhere, unless start.c gave them the output of the Shell. */
extern FILE *const bts_stdout, *const bts_stderr;
#define stdout bts_stdout
#define stderr bts_stderr

FILE *fopen(const char *name, const char *mode); /* "r" or "w", and "b" */
int fclose(FILE *f);
int ferror(FILE *f);
int fflush(FILE *f);
size_t fread(void *to, size_t size, size_t count, FILE *f);
size_t fwrite(const void *from, size_t size, size_t count, FILE *f);
int fseek(FILE *f, long offset, int from);
long ftell(FILE *f);
char *fgets(char *to, int size, FILE *f);
int fgetc(FILE *f);
int fputc(int c, FILE *f);
int fputs(const char *text, FILE *f);
int puts(const char *text);
#define getc(f) fgetc(f)
#define putc(c, f) fputc(c, f)
int remove(const char *name);

/* %d %i %u %x %X %c %s %%, with flags "-+ 0", width, precision, h and l. No
 * floating point. */
int printf(const char *format, ...) __attribute__((format(printf, 1, 2)));
int fprintf(FILE *f, const char *format, ...)
    __attribute__((format(printf, 2, 3)));
int vfprintf(FILE *f, const char *format, va_list args);
int sprintf(char *to, const char *format, ...)
    __attribute__((format(printf, 2, 3)));
int snprintf(char *to, size_t size, const char *format, ...)
    __attribute__((format(printf, 3, 4)));
int vsnprintf(char *to, size_t size, const char *format, va_list args);

/* %d %u %x %c %s, with width and l. */
int sscanf(const char *text, const char *format, ...)
    __attribute__((format(scanf, 2, 3)));

/* For format.c: gives every character to put(). Returns how many. */
int bts_format(void (*put)(void *to, char c), void *to, const char *format,
               va_list args);

#endif
