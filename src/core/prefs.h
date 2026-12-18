/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The preferences of BackToSay: a text file of KEY=value lines, written by
 * the BackToSay preferences program to ENV:BackToSay/ (Use) and to
 * ENVARC:BackToSay/ too (Save), read again by the worker between sentences.
 * The defaults are the voice as it was before there were preferences: a
 * missing or broken file changes nothing. Rules: NAR-075, NAR-087. */
#ifndef BACKTOSAY_PREFS_H
#define BACKTOSAY_PREFS_H

#include "narrator_params.h"

#define BTS_PREFS_FILE "ENV:BackToSay/BackToSay.prefs"
#define BTS_PREFS_SAVED "ENVARC:BackToSay/BackToSay.prefs"
#define BTS_PREFS_ROOM 1024 /* the longest file read */

enum { BTS_PREFS_MALE, BTS_PREFS_FEMALE };
#define BTS_PREFS_NATURAL 0 /* pitch: the voice's own */
#define BTS_PREFS_MAX_UNIT 3 /* AHI units 0 to 3 */

struct bts_prefs {
    int voice;     /* BTS_PREFS_MALE or BTS_PREFS_FEMALE */
    int rate;      /* words per minute, as the narrator: 40 to 400 */
    int pitch;     /* Hz, 65 to 320, or BTS_PREFS_NATURAL */
    int volume;    /* percent of every request's volume, 0 to 100 */
    int ahi_unit;  /* 0 to BTS_PREFS_MAX_UNIT */
    int factory;   /* 1: factory requests use voice, rate and pitch above */
    char language[8]; /* "en": the only one until the language packs */
    char effect[16];  /* "none": the only one until the effects */
};

void bts_prefs_defaults(struct bts_prefs *p);

/* Lines KEY=value, in any order, upper or lower case; '#' or ';' start a
 * comment. A value out of range, or an unknown key, is ignored: the default
 * stays. Returns how many keys were taken. */
int bts_prefs_parse(const char *text, struct bts_prefs *p);

/* The whole file, with a comment line first. Returns its length. */
int bts_prefs_format(const struct bts_prefs *p, char *to, int room);

/* bts_convert_request() with the preferences: NAR-075, a request with the
 * factory rate, pitch and sex speaks with the voice, rate and pitch of the
 * preferences, if their switch is on; NAR-087, the volume of the
 * preferences over every request. Only for a request that passed the
 * check. */
void bts_prefs_convert(const struct bts_prefs *p, const struct bts_request *r,
                       struct bts_voice *voice);

#endif
