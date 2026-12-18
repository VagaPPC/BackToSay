/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The table of the languages, the Locale names and the voice names; the
 * pieces of a text for unit 1 (U1-005). */
#include <stdio.h>
#include <string.h>

#include "languages.h"
#include "text_pieces.h"

static int failed;

static void same(const char *what, long got, long expected)
{
    if (got != expected) {
        printf("%s: %ld, expected %ld FAILED\n", what, got, expected);
        failed = 1;
    }
}

static void same_text(const char *what, const char *got, const char *expected)
{
    if (strcmp(got, expected) != 0) {
        printf("%s: [%s], expected [%s] FAILED\n", what, got, expected);
        failed = 1;
    }
}

static void languages(void)
{
    char name[BTS_VOICE_NAME_ROOM];
    int i;

    same_text("English first", bts_languages[BTS_ENGLISH].code, "en");
    same("it", bts_language_find("it"), 1);
    same("PL", bts_language_find("PL"), 6);
    same("unknown", bts_language_find("xx"), -1);
    same("too long", bts_language_find("ita"), -1);
    same("empty", bts_language_find(""), -1);
    same("none", bts_language_find(NULL), -1);

    same("italiano", bts_language_of_locale("italiano"), 1);
    same("italiano.language", bts_language_of_locale("italiano.language"), 1);
    same("Deutsch", bts_language_of_locale("Deutsch"), 3);
    same("fran\347ais", bts_language_of_locale("fran\347ais"), 2);
    same("FRAN\307AIS", bts_language_of_locale("FRAN\307AIS"), 2);
    same("espa\361ol", bts_language_of_locale("espa\361ol"), 4);
    same("polski", bts_language_of_locale("polski"), 6);
    same("greek", bts_language_of_locale("greek"), 5);
    same("english", bts_language_of_locale("english"), 0);
    same("ital", bts_language_of_locale("ital"), -1);
    same("italianoo", bts_language_of_locale("italianoo"), -1);
    same("dansk", bts_language_of_locale("dansk"), -1);
    same("no name", bts_language_of_locale(NULL), -1);

    for (i = 0; i < BTS_VOICES; i++) {
        bts_voice_name(i, name);
        same("voice name read back", bts_voice_find(name, (int)strlen(name)),
             i);
    }
    bts_voice_name(0, name);
    same_text("system male", name, "system-male");
    bts_voice_name(bts_voice_index(5, 1), name);
    same_text("Greek female", name, "el-female");
    same("it-male", bts_voice_find("it-male", 7), bts_voice_index(1, 0));
    same("unknown language", bts_voice_find("xx-male", 7), -1);
    same("boy", bts_voice_find("it-boy", 6), -1);
    same("no sex", bts_voice_find("it-", 3), -1);
    same("cut", bts_voice_find("it-female", 8), -1);
    same("system-", bts_voice_find("system-", 7), -1);
    same("language of a voice", bts_voice_language(bts_voice_index(4, 1)), 4);
    same("system language", bts_voice_language(1), BTS_SYSTEM);
}

static void pieces(const char *what, const char *text, long length, int size,
                   const char *const *expected)
{
    struct bts_text t;
    char out[1000];
    int n = 0;

    bts_text_start(&t, text, length);
    while (bts_text_next(&t, out, size)) {
        if (expected[n] == NULL) {
            printf("%s: one piece more, [%s] FAILED\n", what, out);
            failed = 1;
            return;
        }
        same_text(what, out, expected[n]);
        same("piece fits", (long)strlen(out) < size, 1);
        n++;
        same("more", bts_text_more(&t), expected[n] != NULL);
    }
    if (expected[n] != NULL) {
        printf("%s: piece [%s] missing FAILED\n", what, expected[n]);
        failed = 1;
    }
}

static void text(void)
{
    static const char *const none[] = { NULL };
    static const char *const one[] = { "Hello there.", NULL };
    static const char *const cut[] = { "Hello", NULL };
    static const char *const long_word[] = { "abcd", "efgh", "ij", NULL };
    static const char *const at_space[] = { "one two", "three", NULL };
    static const char *const phonemes[] = { "say [[h@'loU]]", "now", NULL };
    static const char *const two[] = {
        "This first sentence is long enough to be a piece of its own, "
        "more than eighty bytes.",
        "And here is the second one. Short. Shorter!", NULL };
    char big[400];

    pieces("empty", "", 0, 100, none);
    pieces("only spaces", "  \n\t ", 5, 100, none);
    pieces("no text", NULL, 10, 100, none);
    pieces("one", "  Hello there.  ", -1 + 17, 100, one);
    pieces("0 byte ends it", "Hello\0 there", 12, 100, cut);
    pieces("length cuts it", "Hello there", 5, 100, cut);
    pieces("long word", "abcdefghij", 10, 5, long_word);
    pieces("at a space", "one two three", 13, 10, at_space);
    pieces("phonemes are not cut", "say [[h@'loU]] now", 18, 16, phonemes);
    pieces("sentences", two[0] == NULL ? "" :
           "This first sentence is long enough to be a piece of its own, "
           "more than eighty bytes. And here is the second one. Short. "
           "Shorter!", 147, 200, two);
    /* a full stop inside a number or a name does not end a piece */
    memset(big, 'a', sizeof(big));
    big[100] = '.';
    big[101] = 'b';
    big[sizeof(big) - 1] = 0;
    {
        struct bts_text t;
        char out[1000];

        bts_text_start(&t, big, (long)strlen(big));
        same("no space: one piece", bts_text_next(&t, out, 1000), 1);
        same("no space: all of it", (long)strlen(out), (long)strlen(big));
        same("no space: over", bts_text_next(&t, out, 1000), 0);
    }
}

int main(void)
{
    languages();
    text();
    printf("languages: %s\n", failed ? "FAILED" : "passed");
    return failed;
}
