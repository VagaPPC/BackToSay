/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* translator.library: opening, closing and Translate(). Rules:
 * docs/compat-contract.md, section 8. */
#include <proto/exec.h>

#include "../../backtosay/common/backtosay.h"
#include "../../version.h"
#include "translator.h"

/* TRN-014: the engine and its process start when the library is opened, so
 * that a program learns at OpenLibrary() if there is not enough memory. */
int translator_open(struct translator_base *base)
{
    int ok = 0;

    ObtainSemaphore(&base->lock);
    if (base->engine == NULL)
        base->engine = OpenLibrary((CONST_STRPTR)BTS_LIBRARY, BTS_VERSION);
    if (base->engine != NULL)
        ok = bts_call(base->engine, BTS_LVO_ATTACH, NULL) == 0;
    ReleaseSemaphore(&base->lock);
    return ok;
}

void translator_close(struct translator_base *base)
{
    ObtainSemaphore(&base->lock);
    if (base->engine != NULL && base->lib.lib_OpenCnt == 0) {
        CloseLibrary(base->engine);
        base->engine = NULL;
    }
    ReleaseSemaphore(&base->lock);
}

LONG translator_translate(struct translator_base *base, CONST_STRPTR in,
                          LONG length, STRPTR out, LONG room)
{
    if (base->engine == NULL) { /* not opened: TRN-015 */
        if (room > 0)
            out[0] = 0;
        return 0;
    }
    return bts_call_translate(base->engine, in, length, out, room);
}
