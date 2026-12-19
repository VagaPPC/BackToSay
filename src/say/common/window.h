/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The MUI window of Say (SAY-015). */
#ifndef BACKTOSAY_SAY_WINDOW_H
#define BACKTOSAY_SAY_WINDOW_H

#include <workbench/startup.h>

/* Opens the window and returns when it is closed; wb: the message of
 * Workbench, whose other arguments are files to read, or NULL from the
 * Shell. 0: there is no MUI and nothing was shown, from the Shell; from
 * Workbench a requester says what to install. */
int say_window(struct WBStartup *wb);

#endif
