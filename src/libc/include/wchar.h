/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#ifndef BACKTOSAY_LIBC_WCHAR_H
#define BACKTOSAY_LIBC_WCHAR_H

#include <stddef.h>

typedef __WINT_TYPE__ wint_t;

wchar_t *wcschr(const wchar_t *s, wchar_t c);
size_t wcslen(const wchar_t *s);
int wcsncmp(const wchar_t *a, const wchar_t *b, size_t n);
wchar_t *wcsncpy(wchar_t *to, const wchar_t *from, size_t n);
double wcstod(const wchar_t *s, wchar_t **end); /* no exponent, no "inf" */

#endif
