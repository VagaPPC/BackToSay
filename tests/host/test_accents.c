/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Devitt's accent names and the in-text commands of 43.1 (TRN-017,
 * TRN-018). */
#include <stdio.h>
#include <string.h>

#include "accents.h"
#include "languages.h"

static int failed;

static void same(const char *what, long got, long expected)
{
    if (got != expected) {
        printf("%s: %ld, expected %ld FAILED\n", what, got, expected);
        failed = 1;
    }
}

static int code(const char *c)
{
    return bts_language_find(c);
}

static void names(void)
{
    same("italiano", bts_language_of_accent("italiano"), code("it"));
    same("path", bts_language_of_accent("LOCALE:Accents/Italiano.accent"),
         code("it"));
    same("deutsch", bts_language_of_accent("Deutsch.Accent"), code("de"));
    same("berlin", bts_language_of_accent("berlin"), code("de"));
    same("paris", bts_language_of_accent("Paris.accent"), code("fr"));
    same("usa", bts_language_of_accent("SYS:Locale/Accents/!USA.accent"),
         code("en"));
    same("american", bts_language_of_accent("american"), code("en"));
    same("english", bts_language_of_accent("ENGLISH"), code("en"));
    same("polski", bts_language_of_accent("polski"), code("pl"));
    same("code", bts_language_of_accent("el"), code("el"));
    same("espa\361ol", bts_language_of_accent("Espa\321ol"), code("es"));
    same("maori", bts_language_of_accent("maori"), -1);
    same("klingon", bts_language_of_accent("klingon.accent"), -1);
    same("empty", bts_language_of_accent(""), -1);
    same("only .accent", bts_language_of_accent(".accent"), -1);
    same("null", bts_language_of_accent(NULL), -1);
}

/* The runs of a text: "language:text|" for each. */
static void runs(const char *what, struct bts_accent_state *s,
                 const char *text, const char *expected)
{
    char got[400];
    long at = 0, length = (long)strlen(text);
    struct bts_segment g;
    size_t n = 0;

    got[0] = 0;
    while (bts_accent_next(s, text, length, &at, 0, &g))
        n += (size_t)snprintf(got + n, sizeof(got) - n, "%s:%.*s|",
                              bts_languages[g.language].code,
                              (int)(g.end - g.start), text + g.start);
    if (strcmp(got, expected) != 0) {
        printf("%s: [%s], expected [%s] FAILED\n", what, got, expected);
        failed = 1;
    }
}

static void commands(void)
{
    struct bts_accent_state s;

    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    runs("no command", &s, "hello there", "en:hello there|");
    runs("only 7F counts", &s, "a \\italiano {b}", "en:a \\italiano {b}|");
    runs("change for good", &s, "a \177\\italiano b", "en:a |it: b|");
    runs("kept to the next call", &s, "c", "it:c|");
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    runs("scope", &s, "a \177{\177\\deutsch b\177} c",
         "en:a |de: b|en: c|");
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    runs("change then scope", &s, "a \177\\polski\177{b\177} c",
         "en:a |pl:b|en: c|");
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    runs("change, space, scope", &s, "a \177\\polski \177{b\177} c",
         "en:a |pl:b|en: c|");
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    runs("text before the scope", &s, "\177\\polski x\177{b\177} c",
         "pl: x|pl:b|pl: c|");
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    runs("unknown name", &s, "a \177\\maori b", "en:a |en: b|");
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    runs("lone 7F, close too many", &s, "a\177b\177}c", "en:a|en:b|en:c|");
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    runs("deep scopes", &s,
         "\177{\177{\177{\177{\177{\177{\177{\177{\177{\177{"
         "\177\\italiano x\177}\177}\177}\177}\177}\177}\177}\177}\177}"
         "\177} y",
         "it: x|en: y|");
    same("depth back to 0", s.depth, 0);
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    runs("only commands", &s, "\177\\italiano", "");
    same("still chosen", s.language, code("it"));
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    runs("spaces at the end", &s, "a\177\\italiano  ", "en:a|it:  |");
}

int main(void)
{
    names();
    commands();
    printf("accents: %s\n", failed ? "FAILED" : "passed");
    return failed;
}
