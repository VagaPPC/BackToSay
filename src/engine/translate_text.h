/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Translate() of translator.library: English text into narrator phonemes.
 * Rules: docs/compat-contract.md, section 8. Worker process only. */
#ifndef BACKTOSAY_TRANSLATE_TEXT_H
#define BACKTOSAY_TRANSLATE_TEXT_H

/* The voice must be English. Text in Latin-1. Returns 0, or minus the
 * position of the first word that did not fit in out. */
long bts_translate(const char *text, long length, char *out, long room);

#endif
