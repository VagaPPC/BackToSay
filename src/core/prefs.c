/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include "prefs.h"
#include "accents.h"
#include "effects.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void bts_prefs_defaults(struct bts_prefs *p)
{
    int i;

    memset(p, 0, sizeof(*p)); /* so that two of them compare */
    p->voice = bts_voice_index(BTS_SYSTEM, 0);
    for (i = 0; i < BTS_VOICES; i++) {
        p->voices[i].rate = BTS_PREFS_RATE;
        p->voices[i].pitch = BTS_PREFS_NATURAL;
    }
    p->volume = 100;
    p->ahi_unit = 0;
    p->output = BTS_OUTPUT_AHI;
    p->factory = 1;
    p->detect = 1;
    strcpy(p->effect, "none");
}

static char upper(char c)
{
    return c >= 'a' && c <= 'z' ? (char)(c - 'a' + 'A') : c;
}

static int same(const char *a, int length, const char *b)
{
    int i;

    for (i = 0; i < length && b[i]; i++)
        if (upper(a[i]) != b[i])
            return 0;
    return i == length && b[i] == 0;
}

/* -1: not a number from 0 to 9999. */
static int number(const char *s, int length)
{
    int n = 0, i;

    if (length == 0 || length > 4)
        return -1;
    for (i = 0; i < length; i++) {
        if (s[i] < '0' || s[i] > '9')
            return -1;
        n = n * 10 + (s[i] - '0');
    }
    return n;
}

/* A word of letters, digits and '-', short enough for to. */
static int word(const char *s, int length, char *to, int room)
{
    int i;

    if (length == 0 || length >= room)
        return 0;
    for (i = 0; i < length; i++) {
        const char c = s[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-'))
            return 0;
    }
    memcpy(to, s, (size_t)length);
    to[length] = 0;
    return 1;
}

/* RATE or PITCH, for one voice or (voice -1) for all. */
static int take_voice(struct bts_prefs *p, int pitch, int voice,
                      const char *value, int length)
{
    const int n = number(value, length);
    int i;

    if (pitch) {
        if (!same(value, length, "NATURAL") && (n < 65 || n > 320))
            return 0;
    } else if (n < 40 || n > 400) {
        return 0;
    }
    for (i = 0; i < BTS_VOICES; i++) {
        if (voice >= 0 && i != voice)
            continue;
        if (pitch)
            p->voices[i].pitch = n < 0 ? BTS_PREFS_NATURAL : n;
        else
            p->voices[i].rate = n;
    }
    return 1;
}

/* pass 0: the keys for every voice; pass 1: those for one. */
static int take(struct bts_prefs *p, int pass, const char *key, int key_length,
                const char *value, int length)
{
    const int n = number(value, length);
    const char *dot = memchr(key, '.', (size_t)key_length);

    if (dot != NULL) {
        const int head = (int)(dot - key);
        const int voice = bts_voice_find(dot + 1, key_length - head - 1);

        if (pass == 0 || voice < 0)
            return 0;
        if (same(key, head, "RATE"))
            return take_voice(p, 0, voice, value, length);
        if (same(key, head, "PITCH"))
            return take_voice(p, 1, voice, value, length);
        return 0;
    }
    if (pass == 1)
        return 0;
    if (same(key, key_length, "VOICE")) {
        int voice = bts_voice_find(value, length);

        if (same(value, length, "MALE")) /* the files of build 27 */
            voice = bts_voice_index(BTS_SYSTEM, 0);
        else if (same(value, length, "FEMALE"))
            voice = bts_voice_index(BTS_SYSTEM, 1);
        if (voice < 0)
            return 0;
        p->voice = voice;
    } else if (same(key, key_length, "RATE")) {
        return take_voice(p, 0, -1, value, length);
    } else if (same(key, key_length, "PITCH")) {
        return take_voice(p, 1, -1, value, length);
    } else if (same(key, key_length, "VOLUME") && n >= 0 && n <= 100) {
        p->volume = n;
    } else if (same(key, key_length, "AHIUNIT") && n >= 0 &&
               n <= BTS_PREFS_MAX_UNIT) {
        p->ahi_unit = n;
    } else if (same(key, key_length, "OUTPUT") &&
               (same(value, length, "AHI") ||
                same(value, length, "AUDIO.DEVICE"))) {
        p->output = same(value, length, "AHI") ? BTS_OUTPUT_AHI
                                               : BTS_OUTPUT_AUDIO;
    } else if (same(key, key_length, "FACTORY") &&
               (same(value, length, "ON") || same(value, length, "OFF"))) {
        p->factory = same(value, length, "ON");
    } else if (same(key, key_length, "DETECT") &&
               (same(value, length, "ON") || same(value, length, "OFF"))) {
        p->detect = same(value, length, "ON");
    } else if (same(key, key_length, "EFFECT")) {
        return word(value, length, p->effect, sizeof(p->effect));
    } else {
        return 0;
    }
    return 1;
}

static int parse(const char *s, struct bts_prefs *p, int pass)
{
    int taken = 0;

    while (s != NULL && *s) {
        const char *line = s, *key, *value, *end;
        int key_length;

        while (*s && *s != '\n')
            s++;
        end = s;
        if (*s)
            s++;
        while (line < end && (*line == ' ' || *line == '\t'))
            line++;
        if (line == end || *line == '#' || *line == ';')
            continue;
        key = line;
        while (line < end && *line != '=' && *line != ' ' && *line != '\t')
            line++;
        key_length = (int)(line - key);
        while (line < end && (*line == ' ' || *line == '\t'))
            line++;
        if (line == end || *line != '=')
            continue;
        line++;
        while (line < end && (*line == ' ' || *line == '\t'))
            line++;
        value = line;
        while (end > value && (end[-1] == ' ' || end[-1] == '\t' ||
                               end[-1] == '\r'))
            end--;
        taken += take(p, pass, key, key_length, value, (int)(end - value));
    }
    return taken;
}

int bts_prefs_parse(const char *text, struct bts_prefs *p)
{
    const int all = parse(text, p, 0);

    return all + parse(text, p, 1);
}

static int put(char *to, int room, int used, const char *format, ...)
{
    va_list args;
    int n;

    if (used >= room - 1)
        return used;
    va_start(args, format);
    n = vsnprintf(to + used, (size_t)(room - used), format, args);
    va_end(args);
    return n < 0 ? used : used + n < room ? used + n : room - 1;
}

int bts_prefs_format(const struct bts_prefs *p, char *to, int room)
{
    char name[BTS_VOICE_NAME_ROOM];
    int used = 0, i;

    to[0] = 0;
    bts_voice_name(p->voice, name);
    used = put(to, room, used,
               "# BackToSay preferences, written by SYS:Prefs/BackToSay\n"
               "VOICE=%s\nVOLUME=%d\nEFFECT=%s\nAHIUNIT=%d\nOUTPUT=%s\n"
               "FACTORY=%s\nDETECT=%s\n",
               name, p->volume, p->effect, p->ahi_unit,
               p->output == BTS_OUTPUT_AUDIO ? "AUDIO.DEVICE" : "AHI",
               p->factory ? "ON" : "OFF", p->detect ? "ON" : "OFF");
    for (i = 0; i < BTS_VOICES; i++) {
        bts_voice_name(i, name);
        used = put(to, room, used, "RATE.%s=%d\n", name, p->voices[i].rate);
        if (p->voices[i].pitch == BTS_PREFS_NATURAL)
            used = put(to, room, used, "PITCH.%s=NATURAL\n", name);
        else
            used = put(to, room, used, "PITCH.%s=%d\n", name,
                       p->voices[i].pitch);
    }
    return used;
}

int bts_prefs_language(int voice, int system_language)
{
    const int language = bts_voice_language(voice);

    if (language != BTS_SYSTEM)
        return language;
    return system_language >= 0 ? system_language : BTS_ENGLISH;
}

void bts_prefs_convert(const struct bts_prefs *p, const struct bts_request *r,
                       int language, int system_language,
                       struct bts_voice *voice)
{
    bts_prefs_convert_effect(p, r, language, system_language, BTS_EFFECT_OWN,
                             BTS_SEX_OWN,
                             voice);
}

void bts_prefs_convert_effect(const struct bts_prefs *p,
                              const struct bts_request *r, int language,
                              int system_language, int effect, int sex,
                              struct bts_voice *voice)
{
    struct bts_request mine = *r;
    const int factory = p->factory && r->rate == BTS_DEFAULT_RATE &&
                        r->pitch == BTS_DEFAULT_PITCH &&
                        r->sex == BTS_SEX_MALE;
    int entry = p->voice;
    const struct bts_voice_prefs *v;

    if (bts_prefs_language(entry, system_language) != language)
        entry = bts_voice_index(language, sex != BTS_SEX_OWN
                                              ? sex == BTS_SEX_FEMALE
                                              : bts_voice_female(entry));
    else if (sex != BTS_SEX_OWN) /* NAR-091: the other of the same pair, so
                                  * system-male becomes system-female */
        entry = (entry & ~1) | (sex == BTS_SEX_FEMALE ? 1 : 0);
    v = &p->voices[entry];
    if (factory) {
        mine.rate = v->rate;
        mine.pitch = v->pitch == BTS_PREFS_NATURAL ? BTS_DEFAULT_PITCH
                                                   : v->pitch;
        mine.sex = bts_voice_female(entry) ? BTS_SEX_FEMALE : BTS_SEX_MALE;
        /* NAR-088: the Child effect is the boy or girl of NAR-084 */
        if (r->mode != BTS_MODE_ROBOTIC && effect == BTS_EFFECT_OWN &&
            bts_effect_find(p->effect) == BTS_EFFECT_CHILD)
            mine.sex = mine.sex == BTS_SEX_FEMALE ? BTS_SEX_GIRL : BTS_SEX_BOY;
    }
    /* NAR-091: the sex chosen in the text, for any other request; a boy
     * or a girl of NAR-084 stays a child */
    if (!factory && sex != BTS_SEX_OWN) {
        const int child = mine.sex == BTS_SEX_BOY || mine.sex == BTS_SEX_GIRL;

        mine.sex = sex == BTS_SEX_FEMALE ? (child ? BTS_SEX_GIRL : BTS_SEX_FEMALE)
                                         : (child ? BTS_SEX_BOY : BTS_SEX_MALE);
    }
    /* NAR-089: Child chosen in the text, for any request */
    if (effect == BTS_EFFECT_CHILD && mine.sex != BTS_SEX_BOY &&
        mine.sex != BTS_SEX_GIRL)
        mine.sex = mine.sex == BTS_SEX_FEMALE ? BTS_SEX_GIRL : BTS_SEX_BOY;
    bts_convert_request(&mine, voice);
    voice->language = language;
    /* 110 Hz chosen in the preferences, not the factory pitch of NAR-072,
     * which bts_convert_request() took for the voice's own */
    if (factory && v->pitch == BTS_DEFAULT_PITCH) {
        const long hz = (long)BTS_DEFAULT_PITCH * voice->pitch_permille / 1000;
        voice->pitch_hz = (int)(hz < 20 ? 20 : hz > 320 ? 320 : hz);
    }
    voice->volume_percent = (voice->volume_percent * p->volume + 50) / 100;
    /* NAR-088: the effect follows the voice of the preferences, robotic
     * mode keeps the Robot */
    if (factory && !voice->flat)
        voice->effect = bts_effect_find(p->effect);
    /* NAR-089: a command in the text wins, robotic mode too */
    if (effect > BTS_EFFECT_OWN && effect < BTS_EFFECTS)
        voice->effect = effect;
}
