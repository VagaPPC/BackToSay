/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The functions of translator.library, once for every system: the gates
 * that sfdc makes from translator.sfd call these with plain C arguments.
 * _base is the base of the opening (TRN-016). */
#include "translator.h"
#include "translator_proto.h"

#define BASE ((struct translator_base *)_base)

LONG lib_Translate(struct Library *_base, CONST_STRPTR in, LONG length,
                   STRPTR out, LONG room)
{
    return translator_translate(BASE, in, length, out, room);
}

LONG lib_TranslateAs(struct Library *_base, CONST_STRPTR in, LONG length,
                     STRPTR out, LONG room, CONST_STRPTR accent)
{
    return translator_translate_as(BASE, in, length, out, room, accent);
}

LONG lib_LoadAccent(struct Library *_base, CONST_STRPTR accent)
{
    return translator_load_accent(BASE, accent);
}

LONG lib_SetAccent(struct Library *_base, CONST_STRPTR accent)
{
    return translator_set_accent(BASE, accent);
}
