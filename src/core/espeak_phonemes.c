/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include "espeak_phonemes.h"

#include <string.h>

/* A vowel is written as its name, the stress digit and what follows; a
 * consonant has only the last part. The R in some vowels is how the narrator
 * writes the long vowels that end in a British R: narrator_phonemes.c turns
 * them back into the same phoneme. */
static const struct entry {
    char espeak[4];
    char vowel[3];
    char rest[3];
} table[] = {
    { "@", "AX", "" }, { "@2", "AX", "" }, { "@5", "AX", "" },
    { "@-", "AX", "" }, { "@#", "AX", "" }, { "a#", "AX", "" },
    { "a#2", "AX", "" }, { "0#", "AX", "" }, { "E#", "AX", "" },
    { "3", "ER", "" }, { "3:", "ER", "" }, { "IR", "ER", "" },
    { "VR", "ER", "" }, { "@L", "UL", "" }, { "l-", "UL", "" },
    { "m-", "UM", "" }, { "n-", "UN", "" }, { "a", "AE", "" },
    { "a2", "AE", "" }, { "aa", "AE", "" }, { "A", "AA", "" },
    { "A#", "AA", "" }, { "A:", "AA", "R" }, { "A@", "AA", "R" },
    { "A~", "AA", "NX" }, { "0", "AA", "" }, { "02", "AA", "" },
    { "O2", "AA", "" }, { "E", "EH", "" }, { "E2", "EH", "" },
    { "e", "EH", "" }, { "e#", "EH", "" }, { "e@", "EH", "R" },
    { "eI", "EY", "" }, { "I", "IH", "" }, { "I2", "IX", "" },
    { "I#", "IX", "" }, { "I2#", "IX", "" }, { "i", "IY", "" },
    { "i:", "IY", "" }, { "i@", "IH", "R" }, { "i@3", "IH", "R" },
    { "O", "AO", "" }, { "O:", "AO", "" }, { "o", "AO", "" },
    { "O@", "AO", "R" }, { "o@", "AO", "R" }, { "O~", "AO", "NX" },
    { "OI", "OY", "" }, { "oU", "OW", "" }, { "oU#", "OW", "" },
    { "V", "AH", "" }, { "U", "UH", "" }, { "U@", "UH", "R" },
    { "u", "UW", "" }, { "u:", "UW", "" }, { "aI", "AY", "" },
    { "aI@", "AY", "R" }, { "aI3", "AY", "R" }, { "aU", "AW", "" },
    { "aU@", "AW", "R" }, { "y", "IY", "" }, { "Y", "UH", "" },
    { "p", "", "P" }, { "t", "", "T" }, { "t2", "", "T" }, { "t#", "", "T" },
    { "k", "", "K" }, { "b", "", "B" }, { "d", "", "D" }, { "d#", "", "D" },
    { "g", "", "G" }, { "tS", "", "CH" }, { "dZ", "", "J" }, { "f", "", "F" },
    { "v", "", "V" }, { "T", "", "TH" }, { "D", "", "DH" }, { "s", "", "S" },
    { "z", "", "Z" }, { "z#", "", "Z" }, { "z/2", "", "Z" },
    { "S", "", "SH" }, { "Z", "", "ZH" }, { "h", "", "/H" },
    { "x", "", "/C" }, { "C", "", "/C" }, { "X", "", "/C" }, { "m", "", "M" },
    { "n", "", "N" }, { "n^", "", "N" }, { "N", "", "NX" }, { "l", "", "L" },
    { "l/", "", "L" }, { "l/2", "", "L" }, { "l^", "", "L" },
    { "r", "", "R" }, { "r-", "", "R" }, { "r/", "", "R" }, { "R", "", "R" },
    { "w", "", "W" }, { "w#", "", "W" }, { "j", "", "Y" }, { "?", "", "Q" },
    { "c", "", "K" }, { "J", "", "G" }, { "q", "", "K" }, { "B", "", "V" },
    { "Q", "", "G" },
    /* Of the other languages, for Translate() (TRN-019): the tapped and
     * the rolled R, the rounded front vowels and the nasal ones. */
    { "*", "", "R" }, { "**", "", "R" }, { "W", "ER", "" },
    { "W~", "ER", "NX" }, { "E~", "EH", "NX" }, { "OY", "OY", "" },
    { "pF", "", "PF" },
};

/* The longest phoneme that name starts with. NULL: none. espeak-ng leaves out
 * some separators, so the length of the name is not known. */
static const struct entry *find(const char *name)
{
    const struct entry *best = NULL;
    size_t i, best_length = 0;

    for (i = 0; i < sizeof(table) / sizeof(table[0]); i++) {
        size_t length = strlen(table[i].espeak);
        if (length > best_length &&
            strncmp(name, table[i].espeak, length) == 0) {
            best = &table[i];
            best_length = length;
        }
    }
    return best;
}

const char *bts_narrator_phoneme(const char *espeak, int *is_vowel)
{
    const struct entry *entry = find(espeak + strspn(espeak, "',%="));

    if (entry == NULL)
        return NULL;
    *is_vowel = entry->vowel[0] != 0;
    return *is_vowel ? entry->vowel : entry->rest;
}

void bts_writer_start(struct bts_writer *w, char *out, long room)
{
    w->out = out;
    w->room = room;
    w->length = 0;
    w->sound = 0;
    w->pause = 0;
}

int bts_writer_fits(const struct bts_writer *w)
{
    return w->length < w->room;
}

void bts_writer_end(struct bts_writer *w)
{
    if (w->room > 0)
        w->out[w->length < w->room ? w->length : w->room - 1] = 0;
}

static void put(struct bts_writer *w, char c)
{
    if (w->length < w->room)
        w->out[w->length] = c;
    w->length++;
}

static void put_text(struct bts_writer *w, const char *text)
{
    while (*text)
        put(w, *text++);
}

void bts_write_command(struct bts_writer *w, const char *name)
{
    if (w->length > 0)
        put(w, ' ');
    put(w, 0x7f);
    put(w, '\\');
    put_text(w, name);
    put(w, ' ');
}

int bts_write_phonemes(struct bts_writer *w, const char *espeak)
{
    const char *s = espeak;
    int in_word = 0, unknown = 0;
    char stress = 0;

    while (*s) {
        const struct entry *entry;

        if (*s == ' ' || *s == BTS_SEPARATOR) {
            if (*s++ == ' ') {
                if (in_word)
                    put(w, ' ');
                in_word = 0;
                stress = 0;
            }
            continue;
        }
        /* Stress comes before the vowel: \'\' strong, \' normal, , weak. */
        if (*s == '\'') {
            stress = stress == '4' ? '7' : '4';
            s++;
            continue;
        }
        if (*s == ',' || *s == '%' || *s == '=') {
            stress = *s++ == ',' ? '2' : 0;
            continue;
        }
        if (strchr("_:;|!", *s) != NULL) {
            /* Pauses: only the long ones, and never inside a word. */
            if (*s == '_' && s[1] == ':' && !in_word)
                w->pause = 1;
            s++;
            continue;
        }
        if (*s == '(') { /* espeak-ng names a language it switches to */
            while (*s && *s != ')' && *s != ' ' && *s != BTS_SEPARATOR)
                s++;
            if (*s == ')')
                s++;
            continue;
        }
        entry = find(s);
        if (entry == NULL) {
            unknown++;
            s++;
            continue;
        }
        s += strlen(entry->espeak);
        if (!in_word && w->pause && w->sound)
            put_text(w, "- ");
        w->pause = 0;
        in_word = w->sound = 1;
        if (entry->vowel[0]) {
            put_text(w, entry->vowel);
            if (stress)
                put(w, stress);
            stress = 0;
        }
        put_text(w, entry->rest);
    }
    if (in_word)
        put(w, ' ');
    return unknown;
}

void bts_write_mark(struct bts_writer *w, char mark)
{
    if (w->sound && mark) {
        w->length--; /* the space after the last word */
        put(w, mark);
        put(w, ' ');
        w->sound = 0;
        w->pause = 0;
    }
}
