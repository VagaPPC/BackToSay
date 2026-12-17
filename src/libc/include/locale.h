/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#ifndef BACKTOSAY_LIBC_LOCALE_H
#define BACKTOSAY_LIBC_LOCALE_H

#define LC_ALL 0
#define LC_CTYPE 1

char *setlocale(int category, const char *locale); /* always NULL */

#endif
