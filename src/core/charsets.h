/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Character sets: what a program writes, and the 8-bit set each language
 * is read in (U1-006). Latin-1, Latin-2, Greek and UTF-8; Cyrillic comes
 * with Russian. Rules: SAY-014, U1-009. */
#ifndef BACKTOSAY_CHARSETS_H
#define BACKTOSAY_CHARSETS_H

enum {
    BTS_CHARSET_LANGUAGE, /* the 8-bit set of the language spoken */
    BTS_CHARSET_UTF8,
    BTS_CHARSET_LATIN1,   /* ISO-8859-1 */
    BTS_CHARSET_LATIN2,   /* ISO-8859-2 */
    BTS_CHARSET_GREEK,    /* ISO-8859-7 */
    BTS_CHARSETS
};

/* utf-8, latin1, iso-8859-2, greek... in any case; -1: none of ours. */
int bts_charset_find(const char *name);

/* The 8-bit set a language of languages.h is read in. */
int bts_charset_of_language(int language);

/* The character at *pos, which goes past it; a byte that is not UTF-8 is
 * taken as Latin-1. charset is not BTS_CHARSET_LANGUAGE. */
long bts_charset_next(int charset, const char *text, long length, long *pos);

/* 1 if the text holds UTF-8 sequences of more than one byte, and no byte
 * above 127 outside them. */
int bts_utf8_likely(const char *text, long length);

long bts_lower(long c);

/* Of Latin-1, Latin-2 and Greek, the set that has the most characters of
 * the text; Latin-1 when two have as many. */
int bts_charset_best(int from, const char *text, long length);

/* The text in another set, ended by a 0 byte; a character that set has not
 * becomes its nearest letters (e with no accent, "ss" for sharp s, quotes
 * and dashes of ASCII) or a space. Returns the length written. */
long bts_charset_convert(int from, const char *in, long length, int to,
                         char *out, long room);

#endif
