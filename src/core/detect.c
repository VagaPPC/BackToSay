/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include "detect.h"

#include <string.h>

#include "charsets.h"
#include "languages.h"

/* Short words that are frequent in one language and rare in the others of
 * ours, in UTF-8, between |. Chosen for BackToSay; words that two of our
 * languages share (la, un, una, es, en...) are left out. */
static const struct {
    const char *code;
    const char *words;
} lists[] = {
    { "en",
      "|the|and|of|to|is|that|it|you|was|for|are|with|this|have|not|be|on|what|he|she|they|there|from|by|at|an|will|can|would|" },
    { "it",
      "|il|gli|che|di|del|della|sono|mi|anche|questo|questa|come|ho|\303\250|sei|nel|per|ci|ma|pi\303\271|perch\303\251|cosa|molto|grazie|oggi|" },
    { "fr",
      "|les|des|est|une|qui|dans|pour|pas|sur|avec|mais|vous|nous|ce|sont|au|je|elle|ils|cette|\303\252tre|tr\303\250s|aussi|bonjour|oui|merci|" },
    { "de",
      "|der|die|das|und|ist|nicht|ein|eine|ich|sie|mit|auf|den|dem|zu|sich|auch|wir|ihr|f\303\274r|von|nein|sind|wie|aber|heute|danke|bin|" },
    { "es",
      "|el|los|las|por|para|pero|muy|como|hay|tiene|tambi\303\251n|qu\303\251|s\303\255|m\303\241s|ellos|todo|est\303\241|estoy|yo|esto|hola|gracias|hoy|soy|eres|nosotros|cuando|" },
    { "el",
      "|\316\272\316\261\316\271|\317\204\316\277|\316\275\316\261|\316\267|\316\277|\317\204\316\267\317\202|\317\204\316\277\317\205|\317\204\316\267\316\275|\317\204\316\261|\317\203\316\265|\316\274\316\265|\316\263\316\271\316\261|\317\200\316\277\317\205|\316\265\316\257\316\275\316\261\316\271|\316\264\316\265\316\275|\316\270\316\261|\316\261\317\200\317\214|\317\203\317\204\316\277|\317\203\317\204\316\267|\317\203\317\204\316\267\316\275|\316\277\316\271|\317\204\316\271|\317\200\317\216\317\202|\316\263\316\265\316\271\316\261|\316\265\317\205\317\207\316\261\317\201\316\271\317\203\317\204\317\216|\317\203\316\256\316\274\316\265\317\201\316\261|\316\265\316\257\316\274\316\261\316\271|" },
    { "pl",
      "|nie|si\304\231|jest|\305\274e|jak|ale|co|tak|czy|jestem|mam|tylko|ju\305\274|by\304\207|bardzo|dzie\305\204|dobry|dzi\304\231kuj\304\231|mnie|jej|s\304\205|ja|ty|wy|dla|przez|" },
};

#define WORD_ROOM 64

static int is_letter(long c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
           (c >= 0xc0 && c < 0x250 && c != 0xd7 && c != 0xf7) ||
           (c >= 0x386 && c < 0x400);
}

/* c in UTF-8 at w[n]; the new n, or WORD_ROOM when it does not fit. */
static int put(char *w, int n, long c)
{
    if (c < 0x80 && n + 1 < WORD_ROOM) {
        w[n++] = (char)c;
    } else if (c < 0x800 && n + 2 < WORD_ROOM) {
        w[n++] = (char)(0xc0 | c >> 6);
        w[n++] = (char)(0x80 | (c & 0x3f));
    } else if (n + 3 < WORD_ROOM) {
        w[n++] = (char)(0xe0 | c >> 12);
        w[n++] = (char)(0x80 | (c >> 6 & 0x3f));
        w[n++] = (char)(0x80 | (c & 0x3f));
    } else {
        return WORD_ROOM;
    }
    return n;
}

/* Words of the text read in one set, and how many are in a list. */
static void count(const char *text, long length, int charset,
                  const char *list, int *words, int *hits)
{
    char w[WORD_ROOM + 2];
    long pos = 0;

    *words = *hits = 0;
    while (pos < length) {
        int n = 1;

        w[0] = '|';
        while (pos < length) {
            const long c = bts_charset_next(charset, text, length, &pos);

            if (!is_letter(c)) {
                if (n > 1)
                    break;
                continue;
            }
            n = n < WORD_ROOM ? put(w, n, bts_lower(c)) : n;
        }
        if (n <= 1 || n >= WORD_ROOM)
            continue;
        w[n] = '|';
        w[n + 1] = 0;
        (*words)++;
        if (strstr(list, w) != NULL)
            (*hits)++;
    }
}

int bts_detect_language(const char *text, long length, int charset,
                        unsigned installed)
{
    int best = -1, best_hits = 0, second_hits = 0, words = 0;
    size_t i;

    for (i = 0; i < sizeof(lists) / sizeof(lists[0]); i++) {
        const int language = bts_language_find(lists[i].code);
        int w, h;

        if (language < 0 || !(installed & 1u << language))
            continue;
        count(text, length,
              charset == BTS_CHARSET_LANGUAGE
                  ? bts_charset_of_language(language) : charset,
              lists[i].words, &w, &h);
        if (w > words)
            words = w;
        if (h > best_hits) {
            second_hits = best_hits;
            best_hits = h;
            best = language;
        } else if (h > second_hits) {
            second_hits = h;
        }
    }
    /* sure: enough words, two of them in the list at least, and twice as
     * many as in any other list */
    if (words < BTS_DETECT_WORDS || best_hits < 2 ||
        best_hits < 2 * second_hits + (second_hits == 0 ? 0 : 1))
        return -1;
    return best;
}
