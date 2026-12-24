/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The preferences file and what it does to a request (NAR-075, NAR-087,
 * NAR-088). */
#include <stdio.h>
#include <string.h>

#include "effects.h"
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
    const int it_female = bts_voice_index(1, 1);
    const int system_male = bts_voice_index(BTS_SYSTEM, 0);
    int i;

    bts_prefs_defaults(&p);
    same("default voice", p.voice, system_male);
    for (i = 0; i < BTS_VOICES; i++) {
        same("default rate", p.voices[i].rate, 140);
        same("default pitch", p.voices[i].pitch, BTS_PREFS_NATURAL);
    }
    same("default volume", p.volume, 100);
    same("default unit", p.ahi_unit, 0);
    same("default factory", p.factory, 1);
    same("default detect", p.detect, 1);
    same_text("default effect", p.effect, "none");
    same("default output", p.output, BTS_OUTPUT_AHI);
    same("nothing", bts_prefs_parse(NULL, &p), 0);
    same("empty", bts_prefs_parse("", &p), 0);

    same("all keys",
         bts_prefs_parse("# comment\n; another\n  voice = it-female \r\n"
                         "RATE.it-female=200\nPITCH.it-female=180\n"
                         "VOLUME=50\nAHIUNIT=2\nfactory=off\nEFFECT=robot\n"
                         "DETECT=OFF\noutput=audio.device\n", &p), 9);
    same("voice", p.voice, it_female);
    same("rate", p.voices[it_female].rate, 200);
    same("pitch", p.voices[it_female].pitch, 180);
    same("other rate", p.voices[it_female - 1].rate, 140);
    same("volume", p.volume, 50);
    same("unit", p.ahi_unit, 2);
    same("factory", p.factory, 0);
    same_text("effect", p.effect, "robot");
    same("detect", p.detect, 0);
    same("output", p.output, BTS_OUTPUT_AUDIO);

    /* for every voice, then one voice, whatever the order */
    bts_prefs_defaults(&p);
    same("every voice", bts_prefs_parse("RATE.de-male=300\nRATE=170\n"
                                        "PITCH=natural\n", &p), 3);
    same("every voice: rate", p.voices[system_male].rate, 170);
    same("one voice after all", p.voices[bts_voice_index(3, 0)].rate, 300);

    /* the files of build 27 */
    same("old female", bts_prefs_parse("VOICE=FEMALE", &p), 1);
    same("old female voice", p.voice, bts_voice_index(BTS_SYSTEM, 1));
    same("old male", bts_prefs_parse("VOICE=male", &p), 1);
    same("old male voice", p.voice, system_male);

    bts_prefs_defaults(&p);
    same("wrong values",
         bts_prefs_parse("VOICE=child\nVOICE=xx-male\nVOICE=it-boy\n"
                         "RATE=39\nRATE=401\nPITCH=64\nPITCH=321\n"
                         "RATE.it-female=39\nRATE.xx-male=200\n"
                         "SPEED.it-male=200\nVOLUME=101\nAHIUNIT=4\n"
                         "FACTORY=yes\nDETECT=maybe\nEFFECT=" "abcdefghijklmnopq\n"
                         "EFFECT=a/b\nRATE=-5\nRATE=1x\nRATE\n=3\n"
                         "UNKNOWN=1\nLANGUAGE=it\nOUTPUT=paula\nOUTPUT=audio\n", &p), 0);
    bts_prefs_defaults(&q);
    same("wrong values change nothing", memcmp(&p, &q, sizeof(p)), 0);
    same("edges", bts_prefs_parse("RATE=40\nPITCH=320\nVOLUME=0", &p), 3);
    same("lowest rate", p.voices[5].rate, 40);
    same("highest pitch", p.voices[5].pitch, 320);
    same("silent", p.volume, 0);

    /* what is written is read back the same */
    p.voice = it_female;
    p.voices[it_female].pitch = BTS_PREFS_NATURAL;
    p.voices[3].rate = 222;
    p.ahi_unit = 3;
    p.factory = 0;
    p.detect = 0;
    p.output = BTS_OUTPUT_AUDIO;
    same("fits", bts_prefs_format(&p, text, sizeof(text)) < (int)sizeof(text) - 1,
         1);
    bts_prefs_defaults(&q);
    same("read back: keys", bts_prefs_parse(text, &q), 7 + 2 * BTS_VOICES);
    same("read back", memcmp(&p, &q, sizeof(p)), 0);
    same("natural written",
         strstr(text, "PITCH.it-female=NATURAL\n") != NULL, 1);
    same("small room", bts_prefs_format(&p, text, 20), 19);
    same("small room ends", (long)strlen(text), 19);
}

static void convert(void)
{
    struct bts_prefs p;
    struct bts_request r = factory();
    struct bts_voice plain, v;
    const int en = 0, it = 1;
    const int it_female = bts_voice_index(it, 1);

    memset(&plain, 0, sizeof(plain));
    memset(&v, 0, sizeof(v));
    /* the defaults: as before there were preferences, but at 140 words per
     * minute (NAR-075) */
    bts_prefs_defaults(&p);
    bts_convert_request(&r, &plain);
    bts_prefs_convert(&p, &r, en, -1, &v);
    {   /* 140 in the narrator's words per minute, as the slider shows it */
        struct bts_request slower = r;
        struct bts_voice expected;

        slower.rate = 140;
        bts_convert_request(&slower, &expected);
        same("defaults: 140 words per minute", v.wpm, expected.wpm);
        same("defaults: 140, stretch", v.stretch_percent,
             expected.stretch_percent);
    }
    v.wpm = plain.wpm;
    v.stretch_percent = plain.stretch_percent;
    v.factory = plain.factory; /* 140 is not the factory rate */
    same("defaults change nothing else", memcmp(&plain, &v, sizeof(v)), 0);

    /* the voice of the preferences, in its own language */
    p.voice = it_female;
    p.voices[it_female].rate = 200;
    p.voices[it_female].pitch = 180;
    bts_prefs_convert(&p, &r, it, -1, &v);
    same("factory: language", v.language, it);
    same("factory: female", v.female, 1);
    same("factory: rate", v.wpm, 200);
    same("factory: pitch", v.pitch_hz, 180);
    /* in another language: its voice of the same sex */
    p.voices[bts_voice_index(en, 1)].rate = 170;
    bts_prefs_convert(&p, &r, en, -1, &v);
    same("other language: language", v.language, en);
    same("other language: female", v.female, 1);
    same("other language: rate", v.wpm, 170);
    same("other language: pitch", v.pitch_hz, 0);
    /* the system voice is that of the Locale's language */
    p.voice = bts_voice_index(BTS_SYSTEM, 1);
    p.voices[p.voice].rate = 250;
    bts_prefs_convert(&p, &r, it, it, &v);
    same("system voice in its language", v.wpm, 250);
    bts_prefs_convert(&p, &r, en, it, &v);
    same("system voice, other language", v.wpm, 170);
    bts_prefs_convert(&p, &r, en, -1, &v);
    same("system voice, no Locale language: English", v.wpm, 250);
    same("language of the system voice", bts_prefs_language(p.voice, -1), en);
    same("language of the system voice, Italian",
         bts_prefs_language(p.voice, it), it);
    same("language of a voice", bts_prefs_language(it_female, 3), it);

    p.voice = it_female;
    p.voices[it_female].pitch = 110; /* chosen, not the factory one */
    bts_prefs_convert(&p, &r, it, -1, &v);
    same("factory: 110 Hz", v.pitch_hz, 110);
    p.voices[it_female].pitch = 200;
    r.sampfreq = 11100; /* NAR-085 still counts */
    bts_prefs_convert(&p, &r, it, -1, &v);
    same("factory at 11100", v.pitch_hz, 100);

    /* not a factory request: the program's own values */
    r = factory();
    r.rate = 151;
    bts_prefs_convert(&p, &r, it, -1, &v);
    same("own rate", v.wpm, 151);
    same("own voice", v.female, 0);
    same("own rate, language", v.language, it);
    r = factory();
    r.sex = BTS_SEX_FEMALE;
    p.voice = bts_voice_index(it, 0);
    bts_prefs_convert(&p, &r, it, -1, &v);
    same("own sex", v.female, 1);
    r = factory();
    r.pitch = 111;
    bts_prefs_convert(&p, &r, it, -1, &v);
    same("own pitch", v.pitch_hz, 111);

    /* the switch off */
    r = factory();
    p.factory = 0;
    p.voice = it_female;
    p.voices[it_female].rate = 300;
    bts_prefs_convert(&p, &r, it, -1, &v);
    same("switch off: voice", v.female, 0);
    same("switch off: rate", v.wpm, 150);

    /* NAR-087: the volume over every request */
    p.volume = 50;
    bts_prefs_convert(&p, &r, it, -1, &v);
    same("half volume", v.volume_percent, 50);
    r.volume = 32;
    r.rate = 200;
    bts_prefs_convert(&p, &r, en, -1, &v);
    same("half of half", v.volume_percent, 25);
    p.volume = 0;
    bts_prefs_convert(&p, &r, en, -1, &v);
    same("silent", v.volume_percent, 0);
}

/* NAR-088: the effect follows the voice of the preferences; robotic mode
 * is always the Robot. */
static void effects(void)
{
    struct bts_prefs p;
    struct bts_request r = factory();
    struct bts_voice v;

    bts_prefs_defaults(&p);
    bts_prefs_convert(&p, &r, 0, -1, &v);
    same("effect: none by default", v.effect, BTS_EFFECT_NONE);
    strcpy(p.effect, "Warrior");
    bts_prefs_convert(&p, &r, 0, -1, &v);
    same("effect: a factory request has it", v.effect, BTS_EFFECT_WARRIOR);
    same("effect: not heavy before the worker says so", v.heavy, 0);
    r.rate = 200;
    bts_prefs_convert(&p, &r, 0, -1, &v);
    same("effect: a request with its own rate keeps its sound", v.effect,
         BTS_EFFECT_NONE);
    r.mode = 1;
    bts_prefs_convert(&p, &r, 0, -1, &v);
    same("effect: robotic mode is the Robot", v.effect, BTS_EFFECT_ROBOT);
    r = factory();
    r.mode = 1;
    bts_prefs_convert(&p, &r, 0, -1, &v);
    same("effect: robotic mode, factory request: the Robot", v.effect,
         BTS_EFFECT_ROBOT);
    r = factory();
    p.factory = 0;
    bts_prefs_convert(&p, &r, 0, -1, &v);
    same("effect: not without the factory trick", v.effect, BTS_EFFECT_NONE);
    p.factory = 1;
    {   /* the Child is the boy or girl of NAR-084 */
        struct bts_request boy = factory();
        struct bts_voice expected;

        strcpy(p.effect, "child");
        bts_prefs_convert(&p, &r, 0, -1, &v);
        boy.sex = BTS_SEX_BOY;
        boy.rate = p.voices[p.voice].rate;
        bts_convert_request(&boy, &expected);
        same("effect: child, a boy's pitch", v.pitch_permille,
             expected.pitch_permille);
        same("effect: child, a boy's throat", v.throat_permille,
             expected.throat_permille);
        same("effect: child, from the female voice", v.female, 1);
        p.voice = bts_voice_index(0, 1);
        bts_prefs_convert(&p, &r, 0, -1, &v);
        same("effect: child, a girl's throat", v.throat_permille, 1180);
        r.mode = 1;
        bts_prefs_convert(&p, &r, 0, -1, &v);
        same("effect: child, robotic mode stays a woman", v.throat_permille,
             1000);
        r = factory();
        p.voice = bts_voice_index(0, 0);
    }
    strcpy(p.effect, "laser");
    bts_prefs_convert(&p, &r, 0, -1, &v);
    same("effect: an unknown word is none", v.effect, BTS_EFFECT_NONE);
}

/* NAR-091: the sex chosen in the text takes the other voice of the same
 * pair of the preferences, the system's too */
static void sexes(void)
{
    struct bts_prefs p;
    struct bts_request r = factory();
    struct bts_voice v;
    const int it = 1;

    bts_prefs_defaults(&p);
    p.voice = bts_voice_index(BTS_SYSTEM, 0);
    p.voices[bts_voice_index(BTS_SYSTEM, 1)].rate = 190;
    p.voices[bts_voice_index(it, 1)].rate = 160;
    bts_prefs_convert_effect(&p, &r, it, it, BTS_EFFECT_OWN, BTS_SEX_FEMALE,
                             &v);
    same("sex: female", v.female, 1);
    same("sex: the system's female voice", v.wpm, 190);
    bts_prefs_convert_effect(&p, &r, 0, it, BTS_EFFECT_OWN, BTS_SEX_FEMALE,
                             &v);
    same("sex: in another language, its female voice", v.female, 1);
    bts_prefs_convert_effect(&p, &r, it, it, BTS_EFFECT_OWN, BTS_SEX_MALE,
                             &v);
    same("sex: male", v.female, 0);
}

int main(void)
{
    parse();
    convert();
    effects();
    sexes();
    printf("prefs: %s\n", failed ? "FAILED" : "passed");
    return failed;
}
