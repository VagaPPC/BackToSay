/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Reads the phonemes of a narrator.device request and writes them as text for
 * espeak-ng: its English phonemes inside [[ ]], punctuation outside.
 * Rules: docs/compat-contract.md, section 6. */
#ifndef BACKTOSAY_NARRATOR_PHONEMES_H
#define BACKTOSAY_NARRATOR_PHONEMES_H

struct bts_phonemes {
    const char *text;  /* not ended by a 0 byte */
    long length;
    long pos;          /* next character, or the wrong one after an error */
    long sentence_end; /* internal: checked up to here */
};

/* A smaller buffer could not hold one word. */
#define BTS_PHONEMES_MIN 600

void bts_phonemes_start(struct bts_phonemes *p, const char *text, long length);

/* Writes the next piece to speak in out. 1: there is a piece; 0: the text is
 * over; BTS_ERR_PHONEME: wrong symbol at p->pos, and nothing of its sentence
 * was given. A piece never goes past the end of a sentence, because the
 * sentences before a wrong one are spoken (NAR-062). */
int bts_phonemes_next(struct bts_phonemes *p, char *out, int size);

#endif
