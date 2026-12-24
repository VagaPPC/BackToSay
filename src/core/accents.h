/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Devitt's accents: the names of his .accent files, and the commands that
 * change the language inside a text, in the form of his version 43.1: each
 * after the character 7F, so that e-mail and ASCII art never hold one.
 *
 *   7F \ name   the language named, until the scope ends (or for good,
 *               outside every scope); the name ends at the first character
 *               that is not a letter or a digit, which stays in the text.
 *               Ours: a name of an effect (effects.h) changes the effect
 *               the same way, "male" and "female" the sex of the voice,
 *               "default" brings back the request's own effect and sex
 *   7F {        a scope begins; right after a change it holds that change
 *   7F }        the scope ends: the language from before it comes back
 *
 * Rules: TRN-017, TRN-018, NAR-089, NAR-091. */
#ifndef BACKTOSAY_ACCENTS_H
#define BACKTOSAY_ACCENTS_H

#include "narrator_params.h" /* BTS_SEX_MALE, BTS_SEX_FEMALE */

#define BTS_COMMAND 0x7f
#define BTS_SCOPES 8          /* deeper scopes are counted, not kept */
#define BTS_ACCENT_DEFAULT (-1) /* the language of the preferences */

/* The language of an accent name or file: a path and ".accent" are left
 * out, case does not count; Devitt's names, those of Locale (languages.h)
 * and our codes. -1: none of ours. */
int bts_language_of_accent(const char *name);

/* The word of the in-text command that brings back the effect and the sex
 * of the request and of the preferences (BTS_EFFECT_OWN, BTS_SEX_OWN). */
#define BTS_EFFECT_OWN_NAME "default"

/* NAR-091: the sex chosen in the text, BTS_SEX_MALE or BTS_SEX_FEMALE of
 * narrator_params.h, or none chosen. */
#define BTS_SEX_OWN (-1)
#define BTS_SEX_MALE_NAME "male"
#define BTS_SEX_FEMALE_NAME "female"

/* The sex of a word of the commands, any case; -2 if it is none. */
int bts_sex_of_name(const char *name);

/* What the commands have chosen, kept from one call to the next. */
struct bts_accent_state {
    int language; /* or BTS_ACCENT_DEFAULT */
    int before;   /* the language before the last change */
    int effect;   /* or BTS_EFFECT_OWN (effects.h) */
    int effect_before;
    int sex;      /* or BTS_SEX_OWN */
    int sex_before;
    int changed;  /* 1: no text since that change */
    int depth;
    signed char scope[BTS_SCOPES];
    signed char scope_effect[BTS_SCOPES];
    signed char scope_sex[BTS_SCOPES];
};

void bts_accent_start(struct bts_accent_state *s, int language);

/* A run of text in one language and effect, with no command inside. */
struct bts_segment {
    long start, end;
    int language; /* BTS_ACCENT_DEFAULT turned into fallback */
    int effect;   /* BTS_EFFECT_OWN: none chosen */
    int sex;      /* BTS_SEX_OWN: none chosen */
};

/* The next run from *at, after the commands before it; *at goes past it.
 * Returns 0 when only commands are left. */
int bts_accent_next(struct bts_accent_state *s, const char *text,
                    long length, long *at, int fallback,
                    struct bts_segment *segment);

/* Commands typed where 7F cannot be: \name of a language, of an effect, of
 * a sex or "default", \{ and \}, made into the commands above (SAY-016 for the
 * window of Say, SPK-013 for SPEAK: with c1, SAY-017 for COMMANDS=ON in Say).
 * A \ before anything else stays text. Reads length bytes of in, or up to
 * its 0; out gets at most room - 1 of them and a 0. Returns the length of
 * out. */
long bts_typed_commands(const char *in, long length, char *out, long room);

#endif
