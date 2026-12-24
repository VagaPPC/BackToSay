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
    return bts_call_translate(base->engine, in, length, out, room,
                              &base->accent);
}

/* TRN-020: Devitt documents only its registers; the accent is the one the
 * text starts in, for this call alone. An accent of none of our languages
 * leaves the one of the opening. */
LONG translator_translate_as(struct translator_base *base, CONST_STRPTR in,
                             LONG length, STRPTR out, LONG room,
                             CONST_STRPTR accent)
{
    struct bts_accent_state state = base->accent;
    const int language = bts_language_of_accent((const char *)accent);

    if (base->engine == NULL) {
        if (room > 0)
            out[0] = 0;
        return 0;
    }
    if (language >= 0) { /* NAR-089, NAR-091: effect and sex chosen stay */
        bts_accent_start(&state, language);
        state.effect = state.effect_before = base->accent.effect;
        state.sex = state.sex_before = base->accent.sex;
    }
    return bts_call_translate(base->engine, in, length, out, room, &state);
}

/* The language of an accent, if it is installed; -1 if not. */
static int installed(struct translator_base *base, CONST_STRPTR accent)
{
    const int language = bts_language_of_accent((const char *)accent);

    if (language < 0 || base->engine == NULL ||
        !bts_call_language(base->engine, language))
        return -1;
    return language;
}

/* TRN-021: espeak-ng loads a language when it speaks it; there is no
 * cache to fill, only the answer. */
LONG translator_load_accent(struct translator_base *base, CONST_STRPTR accent)
{
    return installed(base, accent) >= 0;
}

/* TRN-021: for this opening only; the scopes of in-text commands end. */
LONG translator_set_accent(struct translator_base *base, CONST_STRPTR accent)
{
    const int language = installed(base, accent);
    int effect, sex;

    if (language < 0)
        return 0;
    effect = base->accent.effect; /* NAR-089: the effect chosen stays */
    sex = base->accent.sex;       /* NAR-091: and so the sex */
    bts_accent_start(&base->accent, language);
    base->accent.effect = base->accent.effect_before = effect;
    base->accent.sex = base->accent.sex_before = sex;
    return 1;
}
