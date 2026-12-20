/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* narrator.device: opening and closing. Rules: docs/compat-contract.md,
 * section 2. Requests go to backtosay.library. */
#include <exec/errors.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include <stddef.h> /* offsetof: a header of the compiler, no library */

#include <devices/narrator_bts.h>

#include "../../backtosay/common/backtosay.h"
#include "../../version.h"
#include "narrator.h"

static LONG open_engine(struct narrator_base *base)
{
    LONG error = IOERR_OPENFAIL;

    ObtainSemaphore(&base->lock);
    if (base->engine == NULL)
        base->engine = OpenLibrary((CONST_STRPTR)BTS_LIBRARY, BTS_VERSION);
    if (base->engine != NULL)
        error = bts_call(base->engine, BTS_LVO_ATTACH, NULL);
    ReleaseSemaphore(&base->lock);
    return error;
}

static void close_engine(struct narrator_base *base)
{
    ObtainSemaphore(&base->lock);
    if (base->engine != NULL && base->lib.lib_OpenCnt == 0) {
        CloseLibrary(base->engine);
        base->engine = NULL;
    }
    ReleaseSemaphore(&base->lock);
}

/* NAR-003, NAR-004, NAR-005 */
static void fill_in(struct narrator_rb *io)
{
    io->rate = DEFRATE;
    io->pitch = DEFPITCH;
    io->mode = DEFMODE;
    io->sex = DEFSEX;
    io->volume = DEFVOL;
    io->sampfreq = DEFFREQ;
    io->mouths = 0;
    if (io->flags & NDF_NEWIORB) {
        io->F0enthusiasm = DEFF0ENTHUS;
        io->F0perturb = DEFF0PERT;
        io->F1adj = io->F2adj = io->F3adj = 0;
        io->A1adj = io->A2adj = io->A3adj = 0;
        io->articulate = DEFARTIC;
        io->centralize = 0;
        io->centphon = NULL;
        io->AVbias = io->AFbias = 0;
        io->priority = DEFPRIORITY;
    }
    /* U1-002, U1-009: only inside the request. An old program may leave
     * the bit set by chance in a request of the size of V37: never write
     * past what mn_Length says is there. */
    if ((io->flags & NDF_BTSIORB) &&
        io->message.io_Message.mn_Length >=
            offsetof(struct bts_narrator_rb, language) + BTS_LANGUAGE_ROOM) {
        ((struct bts_narrator_rb *)io)->language[0] = 0;
        if (io->message.io_Message.mn_Length >= sizeof(struct bts_narrator_rb))
            ((struct bts_narrator_rb *)io)->charset = BTS_CHARSET_OF_LANGUAGE;
    }
}

static void free_unit(struct bts_unit *own)
{
#ifdef __amigaos4__
    FreeVec(own);
#else
    FreeMem(own, sizeof(*own));
#endif
}

LONG narrator_open(struct narrator_base *base, struct narrator_rb *io,
                   ULONG unit)
{
    struct bts_unit *own;
    LONG error;

    if (unit != 0 && unit != BTS_NARRATOR_TEXT_UNIT) /* NAR-002, U1-001 */
        return ND_UnitErr;
    /* The worker of backtosay.library reads it too: shared memory. */
#ifdef __amigaos4__
    own = AllocVecTags(sizeof(*own), AVT_Type, MEMF_SHARED,
                       AVT_ClearWithValue, 0, TAG_DONE);
#else
    own = AllocMem(sizeof(*own), MEMF_PUBLIC | MEMF_CLEAR);
#endif
    if (own == NULL)
        return ND_NoMem;
    error = open_engine(base);
    if (error != 0) {
        free_unit(own);
        return error;
    }
    own->number = (UWORD)unit;
    io->message.io_Unit = &own->unit; /* NAR-001 */
    fill_in(io);
    return 0;
}

void narrator_close(struct narrator_base *base, struct narrator_rb *io)
{
    if (io != NULL) {
        free_unit((struct bts_unit *)io->message.io_Unit);
        io->message.io_Unit = NULL;
    }
    if (base->lib.lib_OpenCnt == 0)
        close_engine(base);
}
