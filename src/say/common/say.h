/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Say: what every system shares. Rules: docs/compat-contract.md, section 9. */
#ifndef BACKTOSAY_SAY_H
#define BACKTOSAY_SAY_H

#include <exec/types.h>

/* The argument line as the Shell gives it, or NULL from Workbench. Returns
 * the return code. SysBase must be set. */
LONG say_main(char *line, LONG length);

#endif
