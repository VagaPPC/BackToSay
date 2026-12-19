/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include "speech.h"

#include <exec/memory.h>
#include <proto/exec.h>

#include "../../core/charsets.h"
#include "../../core/languages.h"

/* The name of a language as Devitt's accent files have it (italiano,
 * deutsch...), which his library and ours both know. */
static void accent_of(int language, char name[24])
{
    const char *n = bts_languages[language].names;
    int i;

    for (i = 0; n[i] && n[i] != '|' && i < 23; i++)
        name[i] = n[i];
    name[i] = 0;
}

/* The registers are set right before each call: a function call between
 * would change them. */
static LONG translate(struct Library *translator, CONST_STRPTR in,
                      LONG length, STRPTR out, LONG room)
{
    register struct Library *a6 __asm("a6") = translator;
    register CONST_STRPTR a0 __asm("a0") = in;
    register LONG d0 __asm("d0") = length;
    register STRPTR a1 __asm("a1") = out;
    register LONG d1 __asm("d1") = room;

    __asm volatile("jsr -30(%%a6)" : "+r"(d0), "+a"(a0), "+a"(a1), "+r"(d1)
                   : "a"(a6) : "cc", "memory");
    return d0;
}

static LONG translate_as(struct Library *translator, CONST_STRPTR in,
                         LONG length, STRPTR out, LONG room,
                         CONST_STRPTR accent)
{
    register struct Library *a6 __asm("a6") = translator;
    register CONST_STRPTR a0 __asm("a0") = in;
    register LONG d0 __asm("d0") = length;
    register STRPTR a1 __asm("a1") = out;
    register LONG d1 __asm("d1") = room;
    register CONST_STRPTR a2 __asm("a2") = accent;

    __asm volatile("jsr -36(%%a6)" : "+r"(d0), "+a"(a0), "+a"(a1), "+r"(d1),
                   "+a"(a2) : "a"(a6) : "cc", "memory");
    return d0;
}

static LONG load_accent(struct Library *translator, CONST_STRPTR accent)
{
    register struct Library *a6 __asm("a6") = translator;
    register CONST_STRPTR a0 __asm("a0") = accent;
    register LONG d0 __asm("d0") = 0;

    __asm volatile("jsr -42(%%a6)" : "+r"(d0), "+a"(a0) : "a"(a6)
                   : "d1", "a1", "cc", "memory");
    return d0;
}

LONG bts_speech_translate(struct Library *translator, int language,
                          CONST_STRPTR in, LONG length, STRPTR out,
                          LONG room)
{
    char name[24];

    if (language < 0)
        return translate(translator, in, length, out, room);
    accent_of(language, name);
    return translate_as(translator, in, length, out, room,
                        (CONST_STRPTR)name);
}

LONG bts_speech_installed(struct Library *translator, int language)
{
    char name[24];

    accent_of(language, name);
    return load_accent(translator, (CONST_STRPTR)name);
}

const char *bts_speech_charset(int from, int language, const char *text,
                               LONG *length, char **buffer, LONG *room)
{
    int to;

    if (from < 0)
        from = bts_utf8_likely(text, *length) ? BTS_CHARSET_UTF8 : -1;
    if (from < 0)
        return text;
    to = language >= 0 ? bts_charset_of_language(language)
                       : bts_charset_best(from, text, *length);
    if (from == to)
        return text;
    if (*room < 2 * *length + 1) {
        FreeVec(*buffer);
        *room = 2 * *length + 1;
        *buffer = AllocVec(*room, MEMF_ANY);
        if (*buffer == NULL) {
            *room = 0;
            return text;
        }
    }
    *length = bts_charset_convert(from, text, *length, to, *buffer, *room);
    return *buffer;
}
