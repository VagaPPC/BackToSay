/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include "narrator_phonemes.h"

#include <stddef.h>
#include <string.h>

#include "narrator_params.h"

enum kind { CONSONANT, VOWEL, BREAK, PAUSE, COMMA, SENTENCE_END };

struct symbol {
    char name[3];
    unsigned char kind;
    unsigned char digit; /* may be followed by a stress digit */
    char stressed[5];    /* phoneme of espeak-ng, table "en" */
    char weak[5];        /* the same with no stress; empty: no difference */
    char before_r[5];    /* with the R after it, when no vowel follows */
};

/* Names of two letters come first: they win over names of one letter. The
 * list is what narrator.device 37.7 accepts. */
static const struct symbol symbols[] = {
    { "AA", VOWEL, 1, "0", "", "A@" },    { "AE", VOWEL, 1, "a", "", "" },
    { "AH", VOWEL, 1, "V", "@", "3:" },   { "AO", VOWEL, 1, "O:", "", "O@" },
    { "AW", VOWEL, 1, "aU", "", "aU@" },  { "AX", VOWEL, 1, "@", "", "3" },
    { "AY", VOWEL, 1, "aI", "", "aI@" },  { "EH", VOWEL, 1, "E", "", "e@" },
    { "ER", VOWEL, 1, "3:", "3", "3:" },  { "EY", VOWEL, 1, "eI", "", "e@" },
    { "IH", VOWEL, 1, "I", "", "i@3" },   { "IL", VOWEL, 1, "@L", "", "" },
    { "IM", VOWEL, 1, "@m", "", "" },     { "IN", VOWEL, 1, "@n", "", "" },
    { "IX", VOWEL, 1, "I2", "", "i@3" },  { "IY", VOWEL, 1, "i:", "i", "i@3" },
    { "OH", VOWEL, 1, "O:", "", "O@" },   { "OW", VOWEL, 1, "oU", "", "O@" },
    { "OY", VOWEL, 1, "OI", "", "" },     { "UH", VOWEL, 1, "U", "", "U@" },
    { "UL", VOWEL, 1, "@L", "", "" },     { "UM", VOWEL, 1, "@m", "", "" },
    { "UN", VOWEL, 1, "@n", "", "" },     { "UW", VOWEL, 1, "u:", "", "U@" },
    { "/C", CONSONANT, 0, "x", "", "" },  { "/H", CONSONANT, 0, "h", "", "" },
    { "CH", CONSONANT, 0, "tS", "", "" }, { "DH", CONSONANT, 0, "D", "", "" },
    { "DX", CONSONANT, 0, "t", "", "" },  { "LX", CONSONANT, 1, "l", "", "" },
    { "NX", CONSONANT, 0, "N", "", "" },  { "QX", CONSONANT, 0, "_", "", "" },
    { "RX", CONSONANT, 1, "r", "", "" },  { "SH", CONSONANT, 0, "S", "", "" },
    { "TH", CONSONANT, 0, "T", "", "" },  { "WH", CONSONANT, 0, "w", "", "" },
    { "ZH", CONSONANT, 0, "Z", "", "" },
    { "B", CONSONANT, 0, "b", "", "" },   { "D", CONSONANT, 0, "d", "", "" },
    { "F", CONSONANT, 0, "f", "", "" },   { "G", CONSONANT, 0, "g", "", "" },
    { "J", CONSONANT, 0, "dZ", "", "" },  { "K", CONSONANT, 0, "k", "", "" },
    { "L", CONSONANT, 0, "l", "", "" },   { "M", CONSONANT, 0, "m", "", "" },
    { "N", CONSONANT, 0, "n", "", "" },   { "P", CONSONANT, 0, "p", "", "" },
    { "Q", CONSONANT, 0, "?", "", "" },   { "R", CONSONANT, 0, "r", "", "" },
    { "S", CONSONANT, 0, "s", "", "" },   { "T", CONSONANT, 0, "t", "", "" },
    { "V", CONSONANT, 0, "v", "", "" },   { "W", CONSONANT, 0, "w", "", "" },
    { "Y", CONSONANT, 0, "j", "", "" },   { "Z", CONSONANT, 0, "z", "", "" },
    { " ", BREAK, 0, "", "", "" },        { "(", BREAK, 0, "", "", "" },
    { ")", BREAK, 0, "", "", "" },        { "-", PAUSE, 0, "", "", "" },
    { ",", COMMA, 0, "", "", "" },        { ".", SENTENCE_END, 0, "", "", "" },
    { "?", SENTENCE_END, 0, "", "", "" }, { "#", SENTENCE_END, 0, "", "", "" },
};

/* A 0 byte ends a sentence too, and the text goes on after it. */
static const struct symbol zero = { "", SENTENCE_END, 0, "", "", "" };

/* A symbol with its stress: 0 none, 1 weak, 2 normal, 3 strong. */
struct token {
    const struct symbol *symbol;
    int stress;
};

/* Reads one symbol and its digits. 0: wrong symbol at *pos, which stays. */
static int read_token(const char *text, long end, long *pos,
                      struct token *token)
{
    const struct symbol *s = NULL;
    long at = *pos;
    size_t i;

    if (text[at] == 0) {
        s = &zero;
        at++;
    } else {
        for (i = 0; i < sizeof(symbols) / sizeof(symbols[0]); i++) {
            const char *name = symbols[i].name;
            if (name[0] != text[at])
                continue;
            if (name[1] == 0 || (at + 1 < end && name[1] == text[at + 1])) {
                s = &symbols[i];
                at += name[1] ? 2 : 1;
                break;
            }
        }
        if (s == NULL)
            return 0;
    }
    token->symbol = s;
    token->stress = 0;
    while (s->digit && at < end && text[at] >= '0' && text[at] <= '9') {
        int digit = text[at++] - '0';
        token->stress = digit == 0 ? 0 : digit < 3 ? 1 : digit < 7 ? 2 : 3;
    }
    *pos = at;
    return 1;
}

static int in_word(const struct token *t)
{
    return t->symbol->kind == VOWEL || t->symbol->kind == CONSONANT;
}

static int is_r(const struct token *t)
{
    return strcmp(t->symbol->name, "R") == 0 ||
           strcmp(t->symbol->name, "RX") == 0;
}

/* Checks from p->pos to the end of the sentence. */
static int check_sentence(struct bts_phonemes *p)
{
    long at = p->pos;
    struct token token;

    while (at < p->length) {
        if (!read_token(p->text, p->length, &at, &token)) {
            p->pos = at;
            return BTS_ERR_PHONEME;
        }
        if (token.symbol->kind == SENTENCE_END)
            break;
    }
    p->sentence_end = at;
    return 0;
}

void bts_phonemes_start(struct bts_phonemes *p, const char *text, long length)
{
    p->text = text;
    p->length = length > 0 ? length : 0;
    p->pos = 0;
    p->sentence_end = 0;
}

/* espeak-ng keeps a word in a buffer of 200 phonemes that it does not check:
 * longer words are cut here. The longest text of a phoneme is 6 characters,
 * stress and separator included. */
#define WORD_MAX 48
#define WORD_TEXT (WORD_MAX * 6)

/* Converts the word at *pos, up to WORD_MAX symbols. Returns the number of
 * characters written in out, which holds WORD_TEXT + 1. */
static int convert_word(const struct bts_phonemes *p, long *pos, char *out)
{
    struct token word[WORD_MAX + 2];
    int n = 0, i, stressed = 0, length = 0;
    long at = *pos, after[WORD_MAX + 2];

    while (at < p->sentence_end && n < WORD_MAX + 2) {
        read_token(p->text, p->sentence_end, &at, &word[n]);
        if (!in_word(&word[n]))
            break;
        stressed |= word[n].stress;
        after[n++] = at;
    }
    for (i = 0; i < n && i < WORD_MAX; i++) {
        static const char *const marks[] = { "", ",", "'", "''" };
        const struct symbol *s = word[i].symbol;
        const char *name = s->stressed;

        if (s->kind == VOWEL) {
            /* Weak only next to a stressed vowel: in text written with no
             * digits at all, every vowel keeps its full sound. */
            if (word[i].stress == 0 && s->weak[0] && (stressed || n == 1))
                name = s->weak;
            /* The voice is British: R is heard only before a vowel. */
            if (s->before_r[0] && i + 1 < n && is_r(&word[i + 1]) &&
                (i + 2 >= n || word[i + 2].symbol->kind != VOWEL)) {
                name = s->before_r;
                if (i + 1 < WORD_MAX)
                    i++;
            }
            length += (int)strlen(strcpy(out + length,
                                         marks[word[i].symbol == s
                                               ? word[i].stress
                                               : word[i - 1].stress]));
        }
        length += (int)strlen(strcpy(out + length, name));
        out[length++] = '|'; /* or "t" and "S" would become "tS" */
    }
    *pos = after[i - 1];
    out[length] = 0;
    return length;
}

static char *put(char *end, const char *text)
{
    size_t n = strlen(text);

    memcpy(end, text, n + 1);
    return end + n;
}

int bts_phonemes_next(struct bts_phonemes *p, char *out, int size)
{
    char word[WORD_TEXT + 1];
    char *end = out;
    int open = 0, sound = 0;

    out[0] = 0;
    if (size < BTS_PHONEMES_MIN)
        return 0;
    while (p->pos < p->length) {
        struct token token;
        long at;

        if (p->pos >= p->sentence_end && check_sentence(p) != 0)
            return BTS_ERR_PHONEME;
        at = p->pos;
        read_token(p->text, p->sentence_end, &at, &token);
        if (in_word(&token)) {
            int n;
            at = p->pos;
            n = convert_word(p, &at, word);
            /* 16: brackets, pause, punctuation and the final 0 */
            if (sound && (end - out) + n + 16 > size)
                break;
            end = put(end, open ? " " : "[[");
            end = put(end, word);
            open = sound = 1;
        } else if (token.symbol->kind == PAUSE && open) {
            if ((end - out) + 20 > size)
                break;
            end = put(end, " _:|");
        } else if (token.symbol->kind == COMMA && open) {
            end = put(end, "]], ");
            open = 0;
        }
        p->pos = at;
        if (token.symbol->kind == SENTENCE_END && sound) {
            if (open)
                end = put(end, "]]");
            put(end, token.symbol->name[0] == '?' ? "?" : ".");
            return 1;
        }
    }
    if (!sound)
        return 0;
    if (open)
        end = put(end, "]]");
    if (p->pos >= p->length)
        put(end, ".");
    return 1;
}
