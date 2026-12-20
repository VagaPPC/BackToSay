/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* What narrator.device does for an opening, on every system. */
#ifndef BACKTOSAY_NARRATOR_H
#define BACKTOSAY_NARRATOR_H

#include <devices/narrator.h>
#include <dos/dos.h>
#include <exec/libraries.h>
#include <exec/semaphores.h>

struct narrator_base {
    struct Library lib;
    UWORD pad;
    BPTR segment;
    struct SignalSemaphore lock; /* of engine */
    struct Library *engine;      /* open while somebody has us open */
};

/* The caller counts the openings: both with lib_OpenCnt already changed. */
LONG narrator_open(struct narrator_base *base, struct narrator_rb *io,
                   ULONG unit);
void narrator_close(struct narrator_base *base, struct narrator_rb *io);

#endif
