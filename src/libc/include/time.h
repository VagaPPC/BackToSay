/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#ifndef BACKTOSAY_LIBC_TIME_H
#define BACKTOSAY_LIBC_TIME_H

typedef long time_t;

/* Always 0: espeak-ng only wants a seed for its noise. */
time_t time(time_t *to);

#endif
