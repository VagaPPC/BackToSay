/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The functions of backtosay.library, once for every system: the gates that
 * sfdc makes from backtosay.sfd (68k registers on AmigaOS 3, the interface
 * and the 68k stubs on AmigaOS 4) call these with plain C arguments. Open,
 * close and expunge are in the glue of each system. */
#include <proto/exec.h>

#include "internal.h"
#include "backtosay_proto.h"

#define BASE ((struct bts_base *)_base)

LONG lib_Attach(struct Library *_base)
{
    return bts_attach(BASE);
}

VOID lib_Begin(struct Library *_base, struct IOStdReq *io)
{
    bts_begin(BASE, io);
}

LONG lib_Abort(struct Library *_base, struct IOStdReq *io)
{
    return bts_abort(BASE, io);
}

LONG lib_Translate(struct Library *_base, CONST_STRPTR in, LONG length,
                   STRPTR out, LONG room, struct bts_accent_state *accent)
{
    return bts_translate_call(BASE, (const char *)in, length, (char *)out,
                              room, accent, -1);
}

/* A line of Say for the debug log; text: a text of the user, kept private. */
VOID lib_Log(struct Library *_base, CONST_STRPTR line, LONG text)
{
    Forbid();
    bts_note(BASE, text ? NOTE_SAY_TEXT : NOTE_SAY, 0, 0, NULL,
             (const char *)line);
    Permit();
}

VOID lib_Reload(struct Library *_base)
{
    Forbid();
    BASE->reload = 1;
    if (BASE->worker != NULL)
        Signal(&BASE->worker->pr_Task, BTS_WAKE);
    Permit();
}

LONG lib_Language(struct Library *_base, LONG language)
{
    if (language < 0 || language >= BTS_LANGUAGES)
        return 0;
    return bts_translate_call(BASE, NULL, 0, NULL, 0, NULL, (int)language);
}

LONG lib_Speed(struct Library *_base)
{
    return BASE->speed;
}
