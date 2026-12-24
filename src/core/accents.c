/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include "accents.h"

#include <string.h>

#include "effects.h"
#include "languages.h"

/* Devitt's own names that are not names of a language: the experimental
 * accents of version 43, named after a city, and his American English. */
static const struct {
    const char *name;
    const char *code;
} cities[] = {
    { "berlin", "de" }, { "paris", "fr" }, { "usa", "en" },
    { "chaucer", "en" },
};

static int lower(int c)
{
    c &= 0xff;
    if ((c >= 'A' && c <= 'Z') || (c >= 0xc0 && c <= 0xde && c != 0xd7))
        return c + 32;
    return c;
}

static int is_letter(int c)
{
    c &= 0xff;
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= '0' && c <= '9') || (c >= 0xc0 && c != 0xd7 && c != 0xf7);
}

int bts_language_of_accent(const char *name)
{
    char word[32];
    const char *from;
    size_t length, i;

    if (name == NULL)
        return -1;
    from = name;
    for (i = 0; name[i]; i++)
        if (name[i] == ':' || name[i] == '/')
            from = name + i + 1;
    if (*from == '!') /* Barlow's "!USA.accent" */
        from++;
    length = strlen(from);
    if (length > 7) {
        for (i = 0; i < 7 && lower(from[length - 7 + i]) == ".accent"[i]; i++)
            ;
        if (i == 7)
            length -= 7;
    }
    if (length == 0 || length >= sizeof(word))
        return -1;
    for (i = 0; i < length; i++)
        word[i] = (char)lower(from[i]);
    word[length] = 0;
    for (i = 0; i < sizeof(cities) / sizeof(cities[0]); i++)
        if (strcmp(word, cities[i].name) == 0)
            return bts_language_find(cities[i].code);
    if (bts_language_find(word) >= 0)
        return bts_language_find(word);
    return bts_language_of_locale(word);
}

void bts_accent_start(struct bts_accent_state *s, int language)
{
    memset(s, 0, sizeof(*s));
    s->language = s->before = language;
    s->effect = s->effect_before = BTS_EFFECT_OWN;
    s->sex = s->sex_before = BTS_SEX_OWN;
}

/* 1 if name is word, any case. */
static int accent_word(const char *name, const char *word)
{
    while (*name != 0 && lower(*name) == *word) {
        name++;
        word++;
    }
    return *name == 0 && *word == 0;
}

int bts_sex_of_name(const char *name)
{
    if (name == NULL)
        return -2;
    if (accent_word(name, BTS_SEX_MALE_NAME))
        return BTS_SEX_MALE;
    if (accent_word(name, BTS_SEX_FEMALE_NAME))
        return BTS_SEX_FEMALE;
    return -2;
}

/* One command at text[*at], which is BTS_COMMAND; *at goes past it. */
static void command(struct bts_accent_state *s, const char *text,
                    long length, long *at)
{
    long i = *at + 1;

    if (i < length && text[i] == '\\') {
        char name[32];
        int n = 0, language, effect = -2, sex = -2;

        for (i++; i < length && is_letter(text[i]); i++)
            if (n < (int)sizeof(name) - 1)
                name[n++] = text[i];
        name[n] = 0;
        language = bts_language_of_accent(name);
        if (language < 0) { /* NAR-089: else maybe an effect */
            effect = bts_effect_of_name(name);
            if (effect < 0) /* -1 of no effect is BTS_EFFECT_OWN too */
                effect = accent_word(name, BTS_EFFECT_OWN_NAME)
                             ? BTS_EFFECT_OWN : -2;
            if (effect == -2) /* NAR-091: else maybe a sex */
                sex = bts_sex_of_name(name);
        }
        /* unknown: nothing changes */
        if (language >= 0 || effect != -2 || sex != -2) {
            if (!s->changed) {
                s->before = s->language;
                s->effect_before = s->effect;
                s->sex_before = s->sex;
            }
            if (language >= 0)
                s->language = language;
            else if (sex != -2)
                s->sex = sex;
            else {
                s->effect = effect;
                if (effect == BTS_EFFECT_OWN) /* default: the sex too */
                    s->sex = BTS_SEX_OWN;
            }
            s->changed = 1;
        }
    } else if (i < length && text[i] == '{') {
        if (s->depth < BTS_SCOPES) {
            s->scope[s->depth] =
                (signed char)(s->changed ? s->before : s->language);
            s->scope_effect[s->depth] =
                (signed char)(s->changed ? s->effect_before : s->effect);
            s->scope_sex[s->depth] =
                (signed char)(s->changed ? s->sex_before : s->sex);
        }
        s->depth++;
        s->changed = 0;
        i++;
    } else if (i < length && text[i] == '}') {
        if (s->depth > 0 && --s->depth < BTS_SCOPES) {
            s->language = s->scope[s->depth];
            s->effect = s->scope_effect[s->depth];
            s->sex = s->scope_sex[s->depth];
        }
        s->changed = 0;
        i++;
    } /* else a lone 7F, which is left out */
    *at = i;
}

int bts_accent_next(struct bts_accent_state *s, const char *text,
                    long length, long *at, int fallback,
                    struct bts_segment *segment)
{
    for (;;) {
        long i;
        int spaces = 1;

        while (*at < length && (text[*at] & 0xff) == BTS_COMMAND)
            command(s, text, length, at);
        if (*at >= length)
            return 0;
        for (i = *at; i < length && (text[i] & 0xff) != BTS_COMMAND; i++)
            if ((text[i] & 0xff) > ' ')
                spaces = 0;
        segment->start = *at;
        segment->end = i;
        segment->language =
            s->language == BTS_ACCENT_DEFAULT ? fallback : s->language;
        segment->effect = s->effect;
        segment->sex = s->sex;
        *at = i;
        if (!spaces) {
            s->changed = 0;
            return 1;
        }
        /* only spaces: "\maori {" still opens the scope of maori */
        if (i >= length)
            return 1;
    }
}

long bts_typed_commands(const char *in, long length, char *out, long room)
{
    long i = 0, n = 0;

    if (room <= 0)
        return 0;
    while (i < length && in[i] != 0 && n < room - 1) {
        if (in[i] == '\\' && i + 1 < length &&
            (in[i + 1] == '{' || in[i + 1] == '}')) {
            if (n + 2 >= room)
                break;
            out[n++] = (char)BTS_COMMAND;
            out[n++] = in[i + 1];
            i += 2;
            continue;
        }
        if (in[i] == '\\') {
            char name[32];
            int k = 0;

            while (k < (int)sizeof(name) - 1 && i + 1 + k < length &&
                   ((in[i + 1 + k] >= 'a' && in[i + 1 + k] <= 'z') ||
                    (in[i + 1 + k] >= 'A' && in[i + 1 + k] <= 'Z') ||
                    (in[i + 1 + k] >= '0' && in[i + 1 + k] <= '9') ||
                    (in[i + 1 + k] & 0xff) >= 0xc0)) {
                name[k] = in[i + 1 + k];
                k++;
            }
            name[k] = 0;
            if (k > 0 && n + 1 < room - 1 &&
                (bts_language_of_accent(name) >= 0 ||
                 bts_effect_of_name(name) >= 0 ||
                 bts_sex_of_name(name) != -2 ||
                 strcmp(name, BTS_EFFECT_OWN_NAME) == 0))
                out[n++] = (char)BTS_COMMAND;
        }
        out[n++] = in[i++];
    }
    out[n] = 0;
    return n;
}
