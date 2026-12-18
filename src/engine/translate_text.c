/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The text goes to espeak-ng in pieces, one clause each, because espeak-ng
 * does not say which word of the text a phoneme belongs to. When a piece does
 * not fit, shorter beginnings of it are tried. */
#include "translate_text.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <wctype.h>
#include <espeak-ng/espeak_ng.h>
#include <espeak-ng/speak_lib.h>

#include "espeak_phonemes.h"

#include "phoneme.h"
#include "voice.h"
#include "synthesize.h"
#include "translate.h"

#define PIECE_MAX 400 /* espeak-ng cuts a clause at 800 */

static int is_space(char c)
{
    /* control characters are commands for espeak-ng: never pass them on */
    return (c & 0x7f) <= 32 || c == 127;
}

static int is_mark(char c)
{
    return c != 0 && strchr(".,;:?!", c) != NULL;
}

/* A full stop after these, or after one letter, does not end a sentence. */
static int is_short_form(const char *text, long start, long stop)
{
    static const char *const forms[] = { "Dr", "Mr", "Mrs", "Ms", "Jr", "Sr",
                                         "St", "Prof", "Capt", "vs" };
    long from = stop;
    size_t i;

    while (from > start && !is_space(text[from - 1]))
        from--;
    if (stop - from == 1 && text[from] >= 'A' && text[from] <= 'Z')
        return 1;
    for (i = 0; i < sizeof(forms) / sizeof(forms[0]); i++)
        if ((long)strlen(forms[i]) == stop - from &&
            memcmp(text + from, forms[i], stop - from) == 0)
            return 1;
    return 0;
}

/* End of the piece that starts at start: where its words end, the mark for
 * the narrator, and where the next piece may start. */
static long find_piece(const char *text, long start, long length, char *mark,
                       long *next)
{
    long at, space = 0;

    *mark = 0;
    for (at = start; at < length && at - start < PIECE_MAX; at++) {
        long end = at;
        if (is_space(text[at])) {
            space = at;
            continue;
        }
        if (!is_mark(text[at]))
            continue;
        /* a mark counts only at the end of a word: 3.5 is a number */
        while (end < length && (is_mark(text[end]) || text[end] == '"' ||
                                text[end] == '\'' || text[end] == ')'))
            end++;
        if (end < length && !is_space(text[end])) {
            at = end - 1;
            continue;
        }
        if (end < length && end == at + 1 && text[at] == '.' &&
            is_short_form(text, start, at))
            continue;
        /* as the original: only the comma is a comma */
        *mark = text[at] == ',' ? ',' : '.';
        if (memchr(text + at, '?', end - at) != NULL)
            *mark = '?';
        *next = end;
        return at;
    }
    if (at < length && space > start)
        at = space;
    *next = at;
    return at;
}

/* Adds text[start..end) and its mark to a copy of the writer. */
static struct bts_writer add_piece(struct bts_writer w, const char *text,
                                   long start, long end, char mark)
{
    char piece[PIECE_MAX + 2];
    const void *p = piece;
    long i, n = end - start;
    int calls = 0;

    for (i = 0; i < n; i++) {
        char c = text[start + i];
        /* find_piece left only the full stops of short forms before a space:
         * espeak-ng would pause there */
        if (c == '.' && i + 1 < n && is_space(text[start + i + 1]))
            c = ' ';
        piece[i] = is_space(c) ? ' ' : c;
    }
    piece[n] = 0;
    /* To the last clause: espeak-ng keeps a character for the next call. */
    while (p != NULL && calls++ < PIECE_MAX) {
        const char *phonemes = espeak_TextToPhonemes(&p, espeakCHARS_8BIT,
                                                     BTS_SEPARATOR << 8);
        if (phonemes != NULL)
            bts_write_phonemes(&w, phonemes);
        w.pause = 1; /* it found a pause that find_piece does not know */
    }
    w.pause = 0;
    bts_write_mark(&w, mark);
    return w;
}

/* The longest beginning of the piece that fits, in whole words. Returns where
 * the next word starts. */
static long add_words(struct bts_writer *w, const char *text, long start,
                      long end)
{
    long word[PIECE_MAX / 2 + 2]; /* word[i]: start of word i */
    int count = 0, low = 0, high;
    long at;

    for (at = start; at < end; at++)
        if (!is_space(text[at]) && (at == start || is_space(text[at - 1])))
            word[count++] = at;
    /* low words fit, high words do not */
    high = count;
    while (high - low > 1) {
        int middle = (low + high) / 2;
        struct bts_writer tried = add_piece(*w, text, start, word[middle], 0);
        if (bts_writer_fits(&tried))
            low = middle;
        else
            high = middle;
    }
    if (low == 0)
        return start;
    *w = add_piece(*w, text, start, word[low], 0);
    return word[low];
}

/* Returns the position of the first word that did not fit, or -1. */
static long translate(struct bts_writer *w, const char *text, long length)
{
    long at = 0;

    for (;;) {
        struct bts_writer longer;
        long end, next;
        char mark;

        while (at < length && is_space(text[at]))
            at++;
        if (at >= length) {
            /* TRN-002: no words, but not empty: the originals copy spaces and
             * marks; a space is the same silence */
            if (w->length == 0 && length > 0 && w->room > 1) {
                w->out[0] = ' ';
                w->length = 1;
            }
            return -1;
        }
        end = find_piece(text, at, length, &mark, &next);
        longer = add_piece(*w, text, at, end, mark);
        if (!bts_writer_fits(&longer))
            return add_words(w, text, at, end);
        *w = longer;
        at = next;
    }
}

long bts_translate_more(struct bts_writer *w, const char *text, long length)
{
    long stop;

    /* Left on by the narrator, which speaks [[phonemes]]. */
    option_phoneme_input = 0;
    option_ssml = 0;
    /* "in the" must stay two words, for the word events of the narrator */
    option_separate_words = 1;
    stop = translate(w, text, length);
    option_separate_words = 0;
    return stop;
}

long bts_translate(const char *text, long length, char *out, long room)
{
    struct bts_writer w;
    long i, stop;

    if (room <= 0)
        return 0;
    for (i = 0; i < length && text[i]; i++)
        ;
    bts_writer_start(&w, out, room);
    stop = bts_translate_more(&w, text, i);
    bts_writer_end(&w);
    return stop < 0 ? 0 : -stop;
}
