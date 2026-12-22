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
#include "exec_calls.h"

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

#ifdef __amigaos4__
#include <exec/emulation.h>
#include <interfaces/translator.h>

/* Our translator.library is native, with a main interface. One for 68k
 * (Devitt's, or a copy of 37.1) has none: then its 68k code runs in the
 * emulator, from the jump table, with the registers of its .sfd. */
static struct TranslatorIFace *interface_of(struct Library *translator)
{
    return (struct TranslatorIFace *)GetInterface(translator,
                                                  (STRPTR)"main", 1, NULL);
}

static LONG translate(struct Library *translator, CONST_STRPTR in,
                      LONG length, STRPTR out, LONG room)
{
    struct TranslatorIFace *t = interface_of(translator);
    LONG n;

    if (t == NULL)
        return (LONG)EmulateTags((UBYTE *)translator - 30,
                                 ET_RegisterA6, translator,
                                 ET_RegisterA0, in, ET_RegisterD0, length,
                                 ET_RegisterA1, out, ET_RegisterD1, room,
                                 TAG_END);
    n = t->Translate(in, length, out, room);
    DropInterface((struct Interface *)t);
    return n;
}

static LONG translate_as(struct Library *translator, CONST_STRPTR in,
                         LONG length, STRPTR out, LONG room,
                         CONST_STRPTR accent)
{
    struct TranslatorIFace *t = interface_of(translator);
    LONG n;

    if (t == NULL)
        return (LONG)EmulateTags((UBYTE *)translator - 36,
                                 ET_RegisterA6, translator,
                                 ET_RegisterA0, in, ET_RegisterD0, length,
                                 ET_RegisterA1, out, ET_RegisterD1, room,
                                 ET_RegisterA2, accent, TAG_END);
    n = t->TranslateAs(in, length, out, room, accent);
    DropInterface((struct Interface *)t);
    return n;
}

static LONG load_accent(struct Library *translator, CONST_STRPTR accent)
{
    struct TranslatorIFace *t = interface_of(translator);
    LONG n;

    if (t == NULL)
        return (LONG)EmulateTags((UBYTE *)translator - 42,
                                 ET_RegisterA6, translator,
                                 ET_RegisterA0, accent, ET_RegisterD0, 0,
                                 TAG_END);
    n = t->LoadAccent(accent);
    DropInterface((struct Interface *)t);
    return n;
}
#elif defined(__MORPHOS__)
#include <emul/emulinterface.h>
#include <emul/emulregs.h>

/* The registers of the 68k emulation, then a jump to the offset, as the
 * inline calls of the SDK do: our native library takes them from there,
 * one for 68k (Devitt's, or a copy of 37.1) runs under emulation. */
static LONG translate(struct Library *translator, CONST_STRPTR in,
                      LONG length, STRPTR out, LONG room)
{
    REG_A0 = (ULONG)in;
    REG_D0 = (ULONG)length;
    REG_A1 = (ULONG)out;
    REG_D1 = (ULONG)room;
    REG_A6 = (ULONG)translator;
    return (LONG)(*MyEmulHandle->EmulCallDirectOS)(-30);
}

static LONG translate_as(struct Library *translator, CONST_STRPTR in,
                         LONG length, STRPTR out, LONG room,
                         CONST_STRPTR accent)
{
    REG_A0 = (ULONG)in;
    REG_D0 = (ULONG)length;
    REG_A1 = (ULONG)out;
    REG_D1 = (ULONG)room;
    REG_A2 = (ULONG)accent;
    REG_A6 = (ULONG)translator;
    return (LONG)(*MyEmulHandle->EmulCallDirectOS)(-36);
}

static LONG load_accent(struct Library *translator, CONST_STRPTR accent)
{
    REG_A0 = (ULONG)accent;
    REG_D0 = 0;
    REG_A6 = (ULONG)translator;
    return (LONG)(*MyEmulHandle->EmulCallDirectOS)(-42);
}
#else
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
#endif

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
        *buffer = bts_alloc(*room, 0);
        if (*buffer == NULL) {
            *room = 0;
            return text;
        }
    }
    *length = bts_charset_convert(from, text, *length, to, *buffer, *room);
    return *buffer;
}
