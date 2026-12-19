/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* speak-handler: what every system shares. Rules: docs/compat-contract.md,
 * section 9 (SPK-xxx). */
#ifndef BACKTOSAY_SPEAK_HANDLER_H
#define BACKTOSAY_SPEAK_HANDLER_H

#include <dos/dosextens.h>

/* Runs the handler for one Open, from its startup packet to ACTION_END.
 * SysBase must be set. */
void speak_handler(struct Process *me, struct DosPacket *startup);

#endif
