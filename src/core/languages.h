/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The languages BackToSay knows (their 8-bit character sets are in
 * data/languages/<code>.txt), and the voices of the preferences: every
 * language as a male and a female voice, plus the two voices of the system
 * language, which follow the Locale. English is always installed; the
 * others come with their pack (LIBS:BackToSay/Languages/<code>), and a
 * missing one is spoken in English. Rules: U1-004, NAR-075. */
#ifndef BACKTOSAY_LANGUAGES_H
#define BACKTOSAY_LANGUAGES_H

#define BTS_LANGUAGES 7 /* English first */
#define BTS_ENGLISH 0
#define BTS_SYSTEM (-1) /* the language of the Locale */
#define BTS_VOICES (2 * (BTS_LANGUAGES + 1)) /* the system's two first */
#define BTS_VOICE_NAME_ROOM 16 /* "system-female" and its 0 */

#define BTS_PACKS "LIBS:BackToSay/Languages/"

struct bts_language {
    const char *code;   /* ISO 639-1, as in the requests: "it" */
    const char *path;   /* the voice file of espeak-ng: "roa/it" */
    const char *names;  /* Locale language names, separated by '|' */
};

extern const struct bts_language bts_languages[BTS_LANGUAGES];

/* The index of a code, upper or lower case, -1 if unknown. */
int bts_language_find(const char *code);

/* The language of a name of locale.library ("italiano", "deutsch.language",
 * "Polish"), -1 if it is none of ours. */
int bts_language_of_locale(const char *name);

/* Voices: index 0 and 1 are the system language, male and female; then two
 * for each language. */
static inline int bts_voice_index(int language, int female)
{
    return 2 * (language + 1) + (female ? 1 : 0);
}
static inline int bts_voice_language(int index) { return index / 2 - 1; }
static inline int bts_voice_female(int index) { return index & 1; }

/* "it-female", "system-male"; -1 if it is not a voice. */
int bts_voice_find(const char *name, int length);
void bts_voice_name(int index, char *to); /* BTS_VOICE_NAME_ROOM */

#endif
