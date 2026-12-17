/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#ifndef BACKTOSAY_LIBC_ASSERT_H
#define BACKTOSAY_LIBC_ASSERT_H

/* Nothing stops a device: a failed check is not even compiled. */
#define assert(x) ((void)0)

#endif
