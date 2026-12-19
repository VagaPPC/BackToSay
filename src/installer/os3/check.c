/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* BTSCheck, for Install-BackToSay, answers with a return code that the
 * Installer reads with (run).
 *   BTSCheck           what this processor has. 20: no 68020, BackToSay
 *                      cannot run; 5: an FPU, install the FPU build; 0: no
 *                      FPU.
 *   BTSCheck LANGUAGE  the language of the Locale preferences, as its index
 *                      in bts_languages (src/core/languages.c); 0, English,
 *                      if it is none of ours. The Installer cannot tell: our
 *                      icon starts it in English.
 * start() must be the only function here and this the first object of the
 * link: the program starts at its first instruction. */
#include <exec/execbase.h>
#include <libraries/locale.h>

#include <proto/exec.h>
#include <proto/locale.h>

#include "../../core/languages.h"
#include "../../version.h"

struct ExecBase *SysBase;
struct LocaleBase *LocaleBase;
/* in .data: a literal would go in .text, before start() */
static char locale_name[] = "locale.library";

/* In .text itself: with --gc-sections the others' sections come after it. */
__attribute__((section(".text")))
LONG start(register const char *args __asm("a0"),
           register LONG length __asm("d0"))
{
    struct Locale *locale;
    LONG found = -1;
    int i;

    SysBase = *(struct ExecBase **)4;
    while (length > 0 && (*args == ' ' || *args == '\t')) {
        args++;
        length--;
    }
    if (length == 0 || (*args | 32) != 'l') {
        const UWORD flags = SysBase->AttnFlags;

        if (!(flags & AFF_68020))
            return 20;
        return flags & (AFF_68881 | AFF_68882 | AFF_FPU40) ? 5 : 0;
    }
    LocaleBase = (struct LocaleBase *)OpenLibrary(
        (CONST_STRPTR)locale_name, 38);
    if (LocaleBase == NULL)
        return BTS_ENGLISH;
    locale = OpenLocale(NULL);
    for (i = 0; locale != NULL && i < 10 && found < 0; i++)
        if (locale->loc_PrefLanguages[i] != NULL)
            found = bts_language_of_locale(
                (const char *)locale->loc_PrefLanguages[i]);
    if (locale != NULL)
        CloseLocale(locale);
    CloseLibrary((struct Library *)LocaleBase);
    return found < 0 ? BTS_ENGLISH : found;
}

static const char version[] __attribute__((used)) =
    "$VER: BTSCheck " BTS_VERSION_TEXT;
