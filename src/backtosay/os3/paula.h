/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* audio.device for play.c, AmigaOS 3 only (paula.c). */
#ifndef BTS_PAULA_H
#define BTS_PAULA_H

#include <exec/ports.h>
#include <exec/types.h>

#define PAULA_ROOM 5122 /* bytes of a slot: a chunk of play.c, made even */

LONG paula_open(const UBYTE *masks, int count, int priority,
                struct MsgPort *port, ULONG eclock);
void paula_close(void);
void paula_send(int slot, const WORD *samples, int count, int first);
int paula_done(int slot);
LONG paula_wait(int slot);
void paula_abort(int slot);

#endif
