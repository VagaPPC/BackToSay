/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include "text_pieces.h"

#include <string.h>

/* A piece ends at the first end of a sentence after this many bytes: short
 * sentences go together, and "Mr. Smith" is seldom cut, while a piece
 * stays small enough for the memory of the sound made ahead. */
#define SHORTEST 80

static int space(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' ||
           c == '\v';
}

void bts_text_start(struct bts_text *t, const char *text, long length)
{
    long n = 0;

    while (text != NULL && n < length && text[n] != 0)
        n++;
    t->text = text;
    t->length = n;
    t->pos = 0;
}

int bts_text_more(const struct bts_text *t)
{
    long i;

    for (i = t->pos; i < t->length; i++)
        if (!space(t->text[i]))
            return 1;
    return 0;
}

int bts_text_next(struct bts_text *t, char *out, int size)
{
    const char *s = t->text;
    const long limit = size - 1;
    long start = t->pos, i, end = -1, last_space = -1;
    int phonemes = 0;

    while (start < t->length && space(s[start]))
        start++;
    if (start >= t->length) {
        t->pos = t->length;
        return 0;
    }
    for (i = start; i < t->length && i - start < limit; i++) {
        const char c = s[i];

        if (c == '[' && i + 1 < t->length && s[i + 1] == '[') {
            phonemes = 1;
        } else if (c == ']' && i + 1 < t->length && s[i + 1] == ']') {
            phonemes = 0;
        } else if (!phonemes && space(c)) {
            last_space = i;
        } else if (!phonemes && (c == '.' || c == '!' || c == '?') &&
                   i - start >= SHORTEST &&
                   (i + 1 == t->length || space(s[i + 1]))) {
            end = i + 1;
            break;
        }
    }
    if (end < 0) {
        if (i >= t->length)
            end = t->length;
        else if (last_space > start)
            end = last_space;
        else
            end = i; /* one long word: cut it */
    }
    t->pos = end;
    while (end > start && space(s[end - 1]))
        end--;
    memcpy(out, s + start, (size_t)(end - start));
    out[end - start] = 0;
    return 1;
}
