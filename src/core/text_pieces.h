/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The text of a write at unit 1, cut into pieces for espeak-ng: whole
 * sentences, about one line or more, so that the worker never makes much
 * more sound than it needs; a very long sentence at a space. Phonemes between [[ ]] are never
 * cut. Rules: U1-005. */
#ifndef BACKTOSAY_TEXT_PIECES_H
#define BACKTOSAY_TEXT_PIECES_H

struct bts_text {
    const char *text;
    long length; /* up to the first 0 byte */
    long pos;
};

void bts_text_start(struct bts_text *t, const char *text, long length);

/* Writes the next piece in out, ended by a 0 byte. 1: there is one; 0: the
 * rest is only spaces. size is at least 2. */
int bts_text_next(struct bts_text *t, char *out, int size);

/* 1 if something but spaces is left. */
int bts_text_more(const struct bts_text *t);

#endif
