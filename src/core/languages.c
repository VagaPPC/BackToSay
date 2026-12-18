/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include "languages.h"

#include <string.h>

/* The names are those of the .language files of AmigaOS, MorphOS and AROS,
 * in Latin-1, and the English ones. */
const struct bts_language bts_languages[BTS_LANGUAGES] = {
    { "en", "gmw/en", "english|american|british" },
    { "it", "roa/it", "italiano|italian" },
    { "fr", "roa/fr", "fran\347ais|francais|french" },
    { "de", "gmw/de", "deutsch|german" },
    { "es", "roa/es", "espa\361ol|espanol|spanish" },
    { "el", "grk/el", "greek|ellinika|hellenic" },
    { "pl", "zlw/pl", "polski|polish" },
};

static int lower(int c)
{
    c &= 0xff;
    if ((c >= 'A' && c <= 'Z') || (c >= 0xc0 && c <= 0xde && c != 0xd7))
        return c + 32;
    return c;
}

int bts_language_find(const char *code)
{
    int i;

    if (code == NULL)
        return -1;
    for (i = 0; i < BTS_LANGUAGES; i++)
        if (lower(code[0]) == bts_languages[i].code[0] &&
            lower(code[1]) == bts_languages[i].code[1] && code[2] == 0)
            return i;
    return -1;
}

int bts_language_of_locale(const char *name)
{
    size_t length;
    int i;

    if (name == NULL)
        return -1;
    length = strlen(name);
    if (length > 9 && strcmp(name + length - 9, ".language") == 0)
        length -= 9;
    for (i = 0; i < BTS_LANGUAGES; i++) {
        const char *n = bts_languages[i].names;

        while (*n) {
            size_t k = 0;

            while (k < length && n[k] && n[k] != '|' &&
                   lower(name[k]) == (n[k] & 0xff))
                k++;
            if (k == length && (n[k] == 0 || n[k] == '|'))
                return i;
            while (*n && *n != '|')
                n++;
            if (*n == '|')
                n++;
        }
    }
    return -1;
}

int bts_voice_find(const char *name, int length)
{
    int language, female;
    const char *sex;

    if (length >= 7 && memcmp(name, "system-", 7) == 0) {
        language = BTS_SYSTEM;
        sex = name + 7;
        length -= 7;
    } else if (length >= 3 && name[2] == '-') {
        char code[3];

        code[0] = name[0];
        code[1] = name[1];
        code[2] = 0;
        language = bts_language_find(code);
        if (language < 0)
            return -1;
        sex = name + 3;
        length -= 3;
    } else {
        return -1;
    }
    if (length == 4 && memcmp(sex, "male", 4) == 0)
        female = 0;
    else if (length == 6 && memcmp(sex, "female", 6) == 0)
        female = 1;
    else
        return -1;
    return bts_voice_index(language, female);
}

void bts_voice_name(int index, char *to)
{
    const int language = bts_voice_language(index);

    if (language == BTS_SYSTEM) {
        strcpy(to, "system-");
    } else {
        to[0] = bts_languages[language].code[0];
        to[1] = bts_languages[language].code[1];
        to[2] = '-';
        to[3] = 0;
    }
    strcat(to, bts_voice_female(index) ? "female" : "male");
}
