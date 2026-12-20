/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* BeginIO and AbortIO of narrator.device, once for every system: the gates
 * that sfdc makes from narrator.sfd call these with plain C arguments.
 * backtosay.library does the work (sections 3 and 4 of the contract). */
#include <dos/dos.h>
#include <exec/devices.h>

#include "../../backtosay/common/backtosay.h"
#include "narrator.h"
#include "narrator_proto.h"

#define BASE ((struct narrator_base *)_base)

VOID lib_BeginIO(struct Library *_base, struct IORequest *io)
{
    bts_call(BASE->engine, BTS_LVO_BEGIN, io);
}

LONG lib_AbortIO(struct Library *_base, struct IORequest *io)
{
    return bts_call(BASE->engine, BTS_LVO_ABORT, io);
}
