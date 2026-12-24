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

#include "languages.h"
#include "narrator_params.h"

#define BTS_PREFS_FILE "ENV:BackToSay/BackToSay.prefs"
#define BTS_PREFS_SAVED "ENVARC:BackToSay/BackToSay.prefs"
#define BTS_PREFS_ROOM 2048 /* the longest file read */

#define BTS_PREFS_NATURAL 0 /* pitch: the voice's own */
/* The rate of a voice nobody has changed: espeak-ng at 140 words per
 * minute, chosen by listening (plan, "Default voice"). Requests keep their
 * own rate, 150 included: the factory one stays BTS_DEFAULT_RATE. */
#define BTS_PREFS_RATE 140
#define BTS_PREFS_MAX_UNIT 3 /* AHI units 0 to 3 */
/* Where the sound goes (NAR-090): OUTPUT=AHI or OUTPUT=AUDIO.DEVICE. */
#define BTS_OUTPUT_AHI 0
#define BTS_OUTPUT_AUDIO 1

/* What each voice of src/core/languages.h says when a program keeps the
 * factory rate and pitch. */
struct bts_voice_prefs {
    int rate;  /* words per minute, as the narrator: 40 to 400 */
    int pitch; /* Hz, 65 to 320, or BTS_PREFS_NATURAL */
};

struct bts_prefs {
    int voice;     /* bts_voice_index(): of factory requests and of unit 1
                    * when it names no language */
    struct bts_voice_prefs voices[BTS_VOICES];
    int volume;    /* percent of every request's volume, 0 to 100 */
    int ahi_unit;  /* 0 to BTS_PREFS_MAX_UNIT */
    int output;    /* BTS_OUTPUT_AHI, or BTS_OUTPUT_AUDIO on AmigaOS 3 */
    int factory;   /* 1: factory requests use the voice above */
    int detect;    /* 1: the cautious detection of the language (TRN-022) */
    char effect[16]; /* "none": the only one until the effects */
};

void bts_prefs_defaults(struct bts_prefs *p);

/* Lines KEY=value, in any order, upper or lower case; '#' or ';' start a
 * comment. RATE= and PITCH= count for every voice, RATE.it-female= and
 * PITCH.it-female= for one, whatever the order. VOICE=MALE and FEMALE mean
 * the voices of the system language. A value out of range, or an unknown
 * key, is ignored: the default stays. Returns how many keys were taken. */
int bts_prefs_parse(const char *text, struct bts_prefs *p);

/* The whole file, with a comment line first. Returns its length. */
int bts_prefs_format(const struct bts_prefs *p, char *to, int room);

/* The language of a voice: the system one is system_language, English if
 * that is not one of ours (-1). */
int bts_prefs_language(int voice, int system_language);

/* bts_convert_request() with the preferences, for a write in language.
 * NAR-075: a request with the factory rate, pitch and sex speaks with the
 * sex of the voice of the preferences, if their switch is on, and with the
 * rate and pitch of that voice, or of the voice of the same sex in
 * language when the two languages differ. NAR-087: the volume of the
 * preferences over every request. Only for a request that passed the
 * check. */
void bts_prefs_convert(const struct bts_prefs *p, const struct bts_request *r,
                       int language, int system_language,
                       struct bts_voice *voice);

/* The same with the effect an in-text command chose (NAR-089), over that of
 * the request and of the preferences; BTS_EFFECT_OWN: none chosen. Child
 * makes the boy or girl of NAR-084 of any request. sex: BTS_SEX_MALE or
 * BTS_SEX_FEMALE chosen in the text (NAR-091), or BTS_SEX_OWN (accents.h):
 * a factory request takes the voice of that sex of the preferences, any
 * other keeps its rate and pitch and changes only its sex. */
void bts_prefs_convert_effect(const struct bts_prefs *p,
                              const struct bts_request *r, int language,
                              int system_language, int effect, int sex,
                              struct bts_voice *voice);

#endif
