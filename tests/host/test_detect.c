/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The character sets and the cautious detection of the language (SAY-014,
 * TRN-022). */
#include <stdio.h>
#include <string.h>

#include "charsets.h"
#include "detect.h"
#include "languages.h"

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

static void convert(const char *what, int from, const char *in, int to,
                    const char *expected)
{
    char out[200];

    bts_charset_convert(from, in, (long)strlen(in), to, out, sizeof(out));
    same_text(what, out, expected);
}

static void charsets(void)
{
    char small[6];

    same("utf-8", bts_charset_find("UTF-8"), BTS_CHARSET_UTF8);
    same("iso-8859-2", bts_charset_find("ISO-8859-2"), BTS_CHARSET_LATIN2);
    same("greek", bts_charset_find("greek"), BTS_CHARSET_GREEK);
    same("koi8-r", bts_charset_find("koi8-r"), -1);
    same("greek of el", bts_charset_of_language(bts_language_find("el")),
         BTS_CHARSET_GREEK);
    same("latin2 of pl", bts_charset_of_language(bts_language_find("pl")),
         BTS_CHARSET_LATIN2);
    same("latin1 of it", bts_charset_of_language(bts_language_find("it")),
         BTS_CHARSET_LATIN1);

    same("utf-8 likely", bts_utf8_likely("perch\303\251", 8), 1);
    same("latin-1 not", bts_utf8_likely("perch\351 s\354", 8), 0);
    same("ascii not", bts_utf8_likely("hello", 5), 0);

    convert("utf-8 to latin-1", BTS_CHARSET_UTF8, "perch\303\251 citt\303\240",
            BTS_CHARSET_LATIN1, "perch\351 citt\340");
    convert("utf-8 to latin-2", BTS_CHARSET_UTF8, "\305\274\303\263\305\202w",
            BTS_CHARSET_LATIN2, "\277\363\263w");
    convert("utf-8 to greek", BTS_CHARSET_UTF8, "\316\272\316\261\316\271",
            BTS_CHARSET_GREEK, "\352\341\351");
    convert("polish in latin-1", BTS_CHARSET_UTF8, "\305\274\303\263\305\202w",
            BTS_CHARSET_LATIN1, "z\363lw");
    convert("quotes and dashes", BTS_CHARSET_UTF8,
            "\342\200\234a\342\200\235 \342\200\223 it\342\200\231s\342\200\246",
            BTS_CHARSET_LATIN1, "\"a\" - it's...");
    convert("sharp s in greek", BTS_CHARSET_LATIN1, "Stra\337e",
            BTS_CHARSET_GREEK, "Strasse");
    convert("greek in latin-1", BTS_CHARSET_GREEK, "a\352b", BTS_CHARSET_LATIN1,
            "a b");
    convert("latin-2 to utf-8", BTS_CHARSET_LATIN2, "\261", BTS_CHARSET_UTF8,
            "\304\205");
    convert("emoji", BTS_CHARSET_UTF8, "a\360\237\230\200b", BTS_CHARSET_LATIN1,
            "a b");
    convert("broken utf-8: latin-1", BTS_CHARSET_UTF8, "caf\351",
            BTS_CHARSET_LATIN1, "caf\351");
    same("small room", bts_charset_convert(BTS_CHARSET_LATIN1, "abcdefgh", 8,
                                           BTS_CHARSET_LATIN1, small,
                                           sizeof(small)), 5);
    same_text("small room", small, "abcde");
    same("best: polish", bts_charset_best(BTS_CHARSET_UTF8,
                                          "\305\274\303\263\305\202w", 7),
         BTS_CHARSET_LATIN2);
    same("best: greek", bts_charset_best(BTS_CHARSET_UTF8,
                                         "\316\272\316\261\316\271", 6),
         BTS_CHARSET_GREEK);
    same("best: french", bts_charset_best(BTS_CHARSET_UTF8,
                                          "\303\252tre \303\240", 8),
         BTS_CHARSET_LATIN1);
    same("best: none", bts_charset_best(BTS_CHARSET_UTF8, "abc", 3),
         BTS_CHARSET_LATIN1);
    same("lower \304", bts_lower(0xc4), 0xe4);
    same("lower \305\201", bts_lower(0x141), 0x142);
    same("lower sigma", bts_lower(0x3a3), 0x3c3);
}

static void detect(const char *what, const char *text, int charset,
                   const char *expected)
{
    const unsigned all = (1u << BTS_LANGUAGES) - 1;
    const int got = bts_detect_language(text, (long)strlen(text), charset,
                                        all);

    same_text(what, got < 0 ? "none" : bts_languages[got].code,
              expected ? expected : "none");
}

static void detection(void)
{
    const int any = BTS_CHARSET_LANGUAGE;

    detect("english", "The game is over and you have lost all of your lives.",
           any, "en");
    detect("italian", "Ciao, sono il nuovo narratore e oggi parlo anche "
           "italiano, perch\350 no?", any, "it");
    detect("french", "Bonjour, je suis la nouvelle voix et nous sommes "
           "dans la maison avec vous.", any, "fr");
    detect("german", "Ich bin die neue Stimme und heute spreche ich auch "
           "mit dir.", any, "de");
    detect("spanish", "Hola, soy la nueva voz y hoy hablo muy bien para "
           "todos.", any, "es");
    detect("greek", "\343\345\351\341 \363\357\365, \345\355\341\351 "
           "\352\341\351 \364\357 \355\345\357 \363\365\363\364\347\354\341 "
           "\352\341\351 \364\341 \350\341 \344\357\365\354\345.", any, "el");
    detect("polish", "Dzie\361 dobry, jestem nowym g\263osem i dzi\266 "
           "m\363wi\352 tak\277e po polsku, nie?", any, "pl");
    detect("greek in utf-8", "\316\272\316\261\316\271 \317\204\316\277 "
           "\316\275\316\261 \316\274\316\265 \316\263\316\271\316\261 "
           "\317\200\316\277\317\205", BTS_CHARSET_UTF8, "el");
    detect("too short", "Game over", any, NULL);
    detect("names only", "Amiga Commodore Workbench Kickstart Paula Denise",
           any, NULL);
    detect("half and half", "the and of to il che di del", any, NULL);
    {
        const char *t = "Ciao, sono il nuovo narratore e oggi parlo anche "
                        "italiano.";
        same("not installed", bts_detect_language(t, (long)strlen(t), any,
                                                  1u << 0), -1);
    }
}

int main(void)
{
    charsets();
    detection();
    printf("detect: %s\n", failed ? "FAILED" : "passed");
    return failed;
}
