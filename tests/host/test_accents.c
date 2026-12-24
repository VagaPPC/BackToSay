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
#include "effects.h"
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

/* NAR-089: the runs with their effect, "language/effect:text|". */
static void effect_runs(const char *what, struct bts_accent_state *s,
                        const char *text, const char *expected)
{
    char got[400];
    long at = 0, length = (long)strlen(text);
    struct bts_segment g;
    size_t n = 0;

    got[0] = 0;
    while (bts_accent_next(s, text, length, &at, 0, &g))
        n += (size_t)snprintf(got + n, sizeof(got) - n, "%s/%s:%.*s|",
                              bts_languages[g.language].code,
                              g.effect == BTS_EFFECT_OWN
                                  ? "own" : bts_effect_names[g.effect],
                              (int)(g.end - g.start), text + g.start);
    if (strcmp(got, expected) != 0) {
        printf("%s: [%s], expected [%s] FAILED\n", what, got, expected);
        failed = 1;
    }
}

static void effects(void)
{
    struct bts_accent_state s;

    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    effect_runs("no effect", &s, "hello", "en/own:hello|");
    effect_runs("robot for good", &s, "a \177\\robot b",
                "en/own:a |en/robot: b|");
    effect_runs("kept to the next call", &s, "c", "en/robot:c|");
    effect_runs("default", &s, "\177\\Default d", "en/own: d|");
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    effect_runs("effect in a scope", &s, "a \177\\alien\177{b\177} c",
                "en/own:a |en/alien:b|en/own: c|");
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    effect_runs("language and effect, one scope", &s,
                "\177\\italiano\177\\grave\177{x\177} y",
                "it/grave:x|en/own: y|");
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    effect_runs("none is an effect", &s, "\177\\none z", "en/none: z|");
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    effect_runs("unknown name", &s, "\177\\opera z", "en/own: z|");
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    effect_runs("an unknown name is not default", &s,
                "\177\\robot a \177\\opera b", "en/robot: a |en/robot: b|");
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    effect_runs("no 7F, no command", &s, "\\robot z", "en/own:\\robot z|");
}

/* NAR-091: the runs with their sex, "language/effect/sex:text|". */
static void sex_runs(const char *what, struct bts_accent_state *s,
                     const char *text, const char *expected)
{
    char got[400];
    long at = 0, length = (long)strlen(text);
    struct bts_segment g;
    size_t n = 0;

    got[0] = 0;
    while (bts_accent_next(s, text, length, &at, 0, &g))
        n += (size_t)snprintf(got + n, sizeof(got) - n, "%s/%s/%s:%.*s|",
                              bts_languages[g.language].code,
                              g.effect == BTS_EFFECT_OWN
                                  ? "own" : bts_effect_names[g.effect],
                              g.sex == BTS_SEX_OWN      ? "own"
                              : g.sex == BTS_SEX_FEMALE ? "f"
                                                        : "m",
                              (int)(g.end - g.start), text + g.start);
    if (strcmp(got, expected) != 0) {
        printf("%s: [%s], expected [%s] FAILED\n", what, got, expected);
        failed = 1;
    }
}

static void sexes(void)
{
    struct bts_accent_state s;

    same("male", bts_sex_of_name("Male"), BTS_SEX_MALE);
    same("female", bts_sex_of_name("FEMALE"), BTS_SEX_FEMALE);
    same("no sex", bts_sex_of_name("fem"), -2);
    same("no language is named male", bts_language_of_accent("male"), -1);
    same("nor female", bts_language_of_accent("female"), -1);
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    sex_runs("female for good", &s, "a \177\\female b",
             "en/own/own:a |en/own/f: b|");
    sex_runs("kept to the next call", &s, "c", "en/own/f:c|");
    sex_runs("male", &s, "\177\\male d", "en/own/m: d|");
    sex_runs("default brings back the sex too", &s,
             "\177\\robot\177\\female e \177\\default f",
             "en/robot/f: e |en/own/own: f|");
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    sex_runs("sex in a scope", &s,
             "a \177\\female\177{b \177\\italiano c\177} d",
             "en/own/own:a |en/own/f:b |it/own/f: c|en/own/own: d|");
    bts_accent_start(&s, BTS_ACCENT_DEFAULT);
    sex_runs("effect and sex together", &s,
             "\177\\child\177\\female\177{x\177} y",
             "en/child/f:x|en/own/own: y|");
}

/* SAY-016, SPK-013, SAY-017: commands typed without 7F */
static void typed_one(const char *in, const char *expected, long room)
{
    char out[64];
    const long n = bts_typed_commands(in, (long)strlen(in), out, room);

    if (strcmp(out, expected) != 0 || n != (long)strlen(expected)) {
        printf("typed %s: \"%s\" (%ld), expected \"%s\" FAILED\n", in, out,
               n, expected);
        failed = 1;
    }
}

static void typed(void)
{
    char out[8];

    typed_one("\\robot hi", "\177\\robot hi", 64);
    typed_one("\\italiano ciao", "\177\\italiano ciao", 64);
    typed_one("\\{ a \\}", "\177{ a \177}", 64);
    typed_one("\\default", "\177\\default", 64);
    typed_one("\\female hi \\Male", "\177\\female hi \177\\Male", 64);
    typed_one("\\x and \\ and \\", "\\x and \\ and \\", 64);
    typed_one("C:\\path", "C:\\path", 64);
    /* the room ends: never more than room - 1, and no half command */
    typed_one("\\robot", "\177\\rob", 6);
    typed_one("ab\\{", "ab", 4);
    /* length bounds the input, as a piece of SPEAK: */
    same("typed length", bts_typed_commands("\\robot", 3, out, sizeof(out)),
         3);
}

int main(void)
{
    typed();
    names();
    commands();
    effects();
    sexes();
    printf("accents: %s\n", failed ? "FAILED" : "passed");
    return failed;
}
