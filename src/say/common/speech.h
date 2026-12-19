/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* What Say and SPEAK: share: translator.library with a language, and the
 * text turned into the 8-bit set of its language. No globals: the handler
 * of SPEAK: runs once for each Open, maybe at the same time, and our
 * translator.library gives each opener its own base. */
#ifndef BACKTOSAY_SPEECH_H
#define BACKTOSAY_SPEECH_H

#include <exec/libraries.h>
#include <exec/types.h>

/* Translate(), or Devitt's TranslateAs() with the accent name of language
 * (TRN-020) when language is not -1. */
LONG bts_speech_translate(struct Library *translator, int language,
                          CONST_STRPTR in, LONG length, STRPTR out,
                          LONG room);

/* Devitt's LoadAccent() (TRN-021): 1 if the language is installed. Only
 * for a translator.library of version 42 or later. */
LONG bts_speech_installed(struct Library *translator, int language);

/* The text in the 8-bit set of language (or, for -1, the set of Latin-1,
 * Latin-2 and Greek that holds most of it), if it is in another one: from
 * is a set of charsets.h, or -1 for UTF-8 if it looks like UTF-8 and the
 * text as it is if not. The result is text itself or *buffer, which grows
 * with AllocVec(); FreeVec() it at the end. */
const char *bts_speech_charset(int from, int language, const char *text,
                               LONG *length, char **buffer, LONG *room);

#endif
