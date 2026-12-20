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

#include <dos/dos.h>
#include <exec/libraries.h>
#include <exec/semaphores.h>

#include "../../core/accents.h"

/* As in Devitt's library, every OpenLibrary() gets a base of its own, with
 * its accent (TRN-016): parent is the one in the library list. */
struct translator_base {
    struct Library lib;
    UWORD pad;
    BPTR segment;
    struct SignalSemaphore lock; /* of engine */
    struct Library *engine;      /* open while somebody has us open */
    struct translator_base *parent; /* NULL in the one of the list */
    struct bts_accent_state accent;
};

/* The caller counts the openings: both with lib_OpenCnt already changed.
 * translator_open returns 0 when the library cannot be used (TRN-014). */
int translator_open(struct translator_base *base);
void translator_close(struct translator_base *base);
LONG translator_translate(struct translator_base *base, CONST_STRPTR in,
                          LONG length, STRPTR out, LONG room);
LONG translator_translate_as(struct translator_base *base, CONST_STRPTR in,
                             LONG length, STRPTR out, LONG room,
                             CONST_STRPTR accent);
LONG translator_load_accent(struct translator_base *base, CONST_STRPTR accent);
LONG translator_set_accent(struct translator_base *base, CONST_STRPTR accent);

#endif
