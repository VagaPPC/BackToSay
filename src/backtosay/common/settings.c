/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The preferences, on the worker's side: read when it starts, again at most
 * once a second between sentences, and at once when the preferences program
 * says it wrote them (BTS_LVO_RELOAD). A request uses what was read when the
 * worker took it. */
#include <dos/dos.h>
#include <libraries/locale.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/locale.h>

#include <string.h>

#include "internal.h"

#define CHECK_MS 1000

struct bts_prefs prefs;
int system_language = -1;
#ifdef __amigaos4__
struct Library *LocaleBase;
struct LocaleIFace *ILocale;
#elif defined(__MORPHOS__)
struct Library *LocaleBase; /* as its header declares it */
#else
struct LocaleBase *LocaleBase;
#endif
static ULONG checked;
static char last[BTS_PREFS_ROOM]; /* the file as it was read last */

/* The first language of the Locale preferences that is one of ours: that
 * of the system voices. Read with the preferences, not more often. */
static void read_locale(void)
{
    struct Locale *locale;
    int i, found = -1;

    LocaleBase = (void *)OpenLibrary((CONST_STRPTR)"locale.library", 38);
    if (LocaleBase == NULL)
        return;
#ifdef __amigaos4__
    ILocale = (struct LocaleIFace *)GetInterface(LocaleBase,
                                                 (CONST_STRPTR)"main", 1, NULL);
    locale = ILocale != NULL ? OpenLocale(NULL) : NULL;
#else
    locale = OpenLocale(NULL);
#endif
    for (i = 0; locale != NULL && i < 10 && found < 0; i++)
        if (locale->loc_PrefLanguages[i] != NULL)
            found = bts_language_of_locale(
                (const char *)locale->loc_PrefLanguages[i]);
    if (locale != NULL)
        CloseLocale(locale);
#ifdef __amigaos4__
    if (ILocale != NULL)
        DropInterface((struct Interface *)ILocale);
    ILocale = NULL;
#endif
    CloseLibrary((struct Library *)LocaleBase);
    LocaleBase = NULL;
    if (found != system_language)
        LOG("system language: %s", found < 0 ? "none of ours, so English"
                                             : bts_languages[found].code);
    system_language = found;
}

static void read_prefs(void)
{
    static char text[BTS_PREFS_ROOM];
    BPTR fh = Open((CONST_STRPTR)BTS_PREFS_FILE, MODE_OLDFILE);
    LONG got = 0;

    if (fh != 0) {
        got = Read(fh, text, sizeof(text) - 1);
        Close(fh);
    }
    text[got > 0 ? got : 0] = 0;
    if (strcmp(text, last) == 0)
        return;
    strcpy(last, text);
    bts_prefs_defaults(&prefs);
    bts_prefs_parse(text, &prefs);
    read_locale();
    languages_stale = 1; /* the packs may have changed too */
    {
        char name[BTS_VOICE_NAME_ROOM];
        const struct bts_voice_prefs *v = &prefs.voices[prefs.voice];

        bts_voice_name(prefs.voice, name);
        LOG("preferences%s: voice %s, rate %d, pitch %d%s, volume %d%%, AHI "
            "unit %d, factory requests %s, detection %s%s",
            fh == 0 ? " (no file, defaults)" : "", name, v->rate, v->pitch,
            v->pitch == BTS_PREFS_NATURAL ? " (natural)" : "", prefs.volume,
            prefs.ahi_unit, prefs.factory ? "use it" : "keep their own values",
            prefs.detect ? "on" : "off",
            prefs.output == BTS_OUTPUT_AUDIO ? ", output audio.device" : "");
    }
}

void settings_start(void)
{
    last[0] = 1; /* never the same as a file: the first read is logged */
    last[1] = 0;
    bts_prefs_defaults(&prefs);
    read_prefs();
    checked = play_ticks();
}

void settings_check(void)
{
    const ULONG now = play_ticks();
    int at_once;

    Forbid();
    at_once = bts->reload;
    bts->reload = 0;
    Permit();
    log_check(at_once);
    if (!at_once && play_ms(now - checked) < CHECK_MS)
        return;
    checked = now;
    read_prefs();
}
