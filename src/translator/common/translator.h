/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* translator.library: what every system shares. Rules: docs/compat-contract.md,
 * section 8. The translation itself is done by backtosay.library. */
#ifndef BACKTOSAY_TRANSLATOR_H
#define BACKTOSAY_TRANSLATOR_H

#include <exec/libraries.h>
#include <exec/semaphores.h>

struct translator_base {
    struct Library lib;
    UWORD pad;
    BPTR segment;
    struct SignalSemaphore lock; /* of engine */
    struct Library *engine;      /* open while somebody has us open */
};

/* The caller counts the openings: both with lib_OpenCnt already changed.
 * translator_open returns 0 when the library cannot be used (TRN-014). */
int translator_open(struct translator_base *base);
void translator_close(struct translator_base *base);
LONG translator_translate(struct translator_base *base, CONST_STRPTR in,
                          LONG length, STRPTR out, LONG room);

#endif
