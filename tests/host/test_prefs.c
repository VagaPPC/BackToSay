/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The preferences file and what it does to a request (NAR-075, NAR-087). */
#include <stdio.h>
#include <string.h>

#include "prefs.h"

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

static struct bts_request factory(void)
{
    struct bts_request r = { .rate = 150, .pitch = 110, .volume = 64,
                             .sampfreq = 22200, .nm_masks = 4 };
    return r;
}

static void parse(void)
{
    struct bts_prefs p, q;
    char text[BTS_PREFS_ROOM];

    bts_prefs_defaults(&p);
    same("default voice", p.voice, BTS_PREFS_MALE);
    same("default rate", p.rate, 150);
    same("default pitch", p.pitch, BTS_PREFS_NATURAL);
    same("default volume", p.volume, 100);
    same("default unit", p.ahi_unit, 0);
    same("default factory", p.factory, 1);
    same_text("default language", p.language, "en");
    same_text("default effect", p.effect, "none");
    same("nothing", bts_prefs_parse(NULL, &p), 0);
    same("empty", bts_prefs_parse("", &p), 0);

    same("all keys",
         bts_prefs_parse("# comment\n; another\n  voice = female \r\n"
                         "RATE=200\nPITCH=180\nVOLUME=50\nAHIUNIT=2\n"
                         "factory=off\nLANGUAGE=it\nEFFECT=robot\n", &p), 8);
    same("voice", p.voice, BTS_PREFS_FEMALE);
    same("rate", p.rate, 200);
    same("pitch", p.pitch, 180);
    same("volume", p.volume, 50);
    same("unit", p.ahi_unit, 2);
    same("factory", p.factory, 0);
    same_text("language", p.language, "it");
    same_text("effect", p.effect, "robot");

    bts_prefs_defaults(&p);
    same("wrong values",
         bts_prefs_parse("VOICE=child\nRATE=39\nRATE=401\nPITCH=64\n"
                         "PITCH=321\nVOLUME=101\nAHIUNIT=4\nFACTORY=yes\n"
                         "LANGUAGE=a/b\nEFFECT=" "abcdefghijklmnopq\n"
                         "RATE=-5\nRATE=1x\nRATE\n=3\nUNKNOWN=1\n", &p), 0);
    bts_prefs_defaults(&q);
    same("wrong values change nothing", memcmp(&p, &q, sizeof(p)), 0);
    same("natural", bts_prefs_parse("PITCH=natural", &p), 1);
    same("natural pitch", p.pitch, BTS_PREFS_NATURAL);
    same("edges", bts_prefs_parse("RATE=40\nPITCH=320\nVOLUME=0", &p), 3);
    same("lowest rate", p.rate, 40);
    same("highest pitch", p.pitch, 320);
    same("silent", p.volume, 0);

    /* what is written is read back the same */
    p.voice = BTS_PREFS_FEMALE;
    p.ahi_unit = 3;
    p.factory = 0;
    bts_prefs_format(&p, text, sizeof(text));
    bts_prefs_defaults(&q);
    same("read back: keys", bts_prefs_parse(text, &q), 8);
    same("read back", memcmp(&p, &q, sizeof(p)), 0);
    p.pitch = BTS_PREFS_NATURAL;
    bts_prefs_format(&p, text, sizeof(text));
    same("natural written", strstr(text, "PITCH=NATURAL\n") != NULL, 1);
    same("small room", bts_prefs_format(&p, text, 20), 19);
    same("small room ends", (long)strlen(text), 19);
}

static void convert(void)
{
    struct bts_prefs p;
    struct bts_request r = factory();
    struct bts_voice plain, v;

    memset(&plain, 0, sizeof(plain));
    memset(&v, 0, sizeof(v));

    /* the defaults: as before there were preferences */
    bts_prefs_defaults(&p);
    bts_convert_request(&r, &plain);
    bts_prefs_convert(&p, &r, &v);
    same("defaults change nothing", memcmp(&plain, &v, sizeof(v)), 0);

    p.voice = BTS_PREFS_FEMALE;
    p.rate = 200;
    p.pitch = 180;
    bts_prefs_convert(&p, &r, &v);
    same("factory: female", v.female, 1);
    same("factory: rate", v.wpm, 200);
    same("factory: pitch", v.pitch_hz, 180);
    p.pitch = 110; /* chosen, not the factory one */
    bts_prefs_convert(&p, &r, &v);
    same("factory: 110 Hz", v.pitch_hz, 110);
    p.pitch = BTS_PREFS_NATURAL;
    bts_prefs_convert(&p, &r, &v);
    same("factory: natural pitch", v.pitch_hz, 0);
    r.sampfreq = 11100; /* NAR-085 still counts */
    p.pitch = 200;
    bts_prefs_convert(&p, &r, &v);
    same("factory at 11100", v.pitch_hz, 100);
    p.pitch = 110;
    bts_prefs_convert(&p, &r, &v);
    same("factory 110 Hz at 11100", v.pitch_hz, 55);

    /* not a factory request: the program's own values */
    r = factory();
    r.rate = 151;
    bts_prefs_convert(&p, &r, &v);
    same("own rate", v.wpm, 151);
    same("own voice", v.female, 0);
    r = factory();
    r.sex = BTS_SEX_FEMALE;
    p.voice = BTS_PREFS_MALE;
    bts_prefs_convert(&p, &r, &v);
    same("own sex", v.female, 1);
    r = factory();
    r.pitch = 111;
    bts_prefs_convert(&p, &r, &v);
    same("own pitch", v.pitch_hz, 111);

    /* the switch off */
    r = factory();
    p.factory = 0;
    p.voice = BTS_PREFS_FEMALE;
    p.rate = 300;
    bts_prefs_convert(&p, &r, &v);
    same("switch off: voice", v.female, 0);
    same("switch off: rate", v.wpm, 150);

    /* NAR-087: the volume over every request */
    p.volume = 50;
    bts_prefs_convert(&p, &r, &v);
    same("half volume", v.volume_percent, 50);
    r.volume = 32;
    r.rate = 200;
    bts_prefs_convert(&p, &r, &v);
    same("half of half", v.volume_percent, 25);
    p.volume = 0;
    bts_prefs_convert(&p, &r, &v);
    same("silent", v.volume_percent, 0);
}

int main(void)
{
    parse();
    convert();
    printf("prefs: %s\n", failed ? "FAILED" : "passed");
    return failed;
}
