/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Writes the English phonemes of espeak-ng as narrator phonemes, the way back
 * of narrator_phonemes.h. For Translate(): section 8 of the contract. */
#ifndef BACKTOSAY_ESPEAK_PHONEMES_H
#define BACKTOSAY_ESPEAK_PHONEMES_H

/* Between phonemes in the text of espeak-ng; a space is between words. */
#define BTS_SEPARATOR 0x1f

/* Text in a buffer of any size: what does not fit is counted, not written. */
struct bts_writer {
    char *out;
    long room;
    long length;   /* without the final 0; from room up, it did not fit */
    int sound;     /* something was said since the last punctuation */
    int pause;     /* a pause comes before the next word */
};

void bts_writer_start(struct bts_writer *w, char *out, long room);
int bts_writer_fits(const struct bts_writer *w);
/* Puts the final 0, if there is room for it. */
void bts_writer_end(struct bts_writer *w);

/* Adds words. Returns how many characters were not known and were dropped. */
int bts_write_phonemes(struct bts_writer *w, const char *espeak);

/* The narrator phoneme nearest to one of espeak-ng, with or without stress
 * marks; NULL for a pause or an unknown name. */
const char *bts_narrator_phoneme(const char *espeak, int *is_vowel);

/* An in-text command, 7F \name, between spaces: the effect of the text
 * goes on in its phonemes (NAR-089). */
void bts_write_command(struct bts_writer *w, const char *name);

/* Closes a clause with . , or ?; 0 for none. Nothing, if nothing was said. */
void bts_write_mark(struct bts_writer *w, char mark);

#endif
