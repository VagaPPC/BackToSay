/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The cautious detection of the language of a text: the frequent short
 * words of each language, counted; a language only when the text has
 * enough words and one language is far ahead of the others. Rules:
 * TRN-022, U1-010. */
#ifndef BACKTOSAY_DETECT_H
#define BACKTOSAY_DETECT_H

#define BTS_DETECT_WORDS 4 /* fewer words: never sure */

/* installed: bit 1 << language for each language that may be chosen.
 * charset: BTS_CHARSET_LANGUAGE if each language reads the text in its own
 * set (charsets.h). Returns the language, or -1 when not sure. */
int bts_detect_language(const char *text, long length, int charset,
                        unsigned installed);

#endif
