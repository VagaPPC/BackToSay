/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#ifndef BACKTOSAY_LIBC_ERRNO_H
#define BACKTOSAY_LIBC_ERRNO_H

/* Only the worker uses this library, so one variable is enough. */
extern int errno;

#define ENOENT 2
#define EIO 5
#define ENOMEM 12
#define EISDIR 21
#define EINVAL 22
#define ERANGE 34

#endif
