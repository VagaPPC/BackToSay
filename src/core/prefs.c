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

#include <stdio.h>
#include <string.h>

void bts_prefs_defaults(struct bts_prefs *p)
{
    memset(p, 0, sizeof(*p)); /* so that two of them compare */
    p->voice = BTS_PREFS_MALE;
    p->rate = BTS_DEFAULT_RATE;
    p->pitch = BTS_PREFS_NATURAL;
    p->volume = 100;
    p->ahi_unit = 0;
    p->factory = 1;
    strcpy(p->language, "en");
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

static int take(struct bts_prefs *p, const char *key, int key_length,
                const char *value, int length)
{
    const int n = number(value, length);

    if (same(key, key_length, "VOICE")) {
        if (same(value, length, "MALE"))
            p->voice = BTS_PREFS_MALE;
        else if (same(value, length, "FEMALE"))
            p->voice = BTS_PREFS_FEMALE;
        else
            return 0;
    } else if (same(key, key_length, "RATE") && n >= 40 && n <= 400) {
        p->rate = n;
    } else if (same(key, key_length, "PITCH") &&
               (same(value, length, "NATURAL") || (n >= 65 && n <= 320))) {
        p->pitch = n < 0 ? BTS_PREFS_NATURAL : n;
    } else if (same(key, key_length, "VOLUME") && n >= 0 && n <= 100) {
        p->volume = n;
    } else if (same(key, key_length, "AHIUNIT") && n >= 0 &&
               n <= BTS_PREFS_MAX_UNIT) {
        p->ahi_unit = n;
    } else if (same(key, key_length, "FACTORY") &&
               (same(value, length, "ON") || same(value, length, "OFF"))) {
        p->factory = same(value, length, "ON");
    } else if (same(key, key_length, "LANGUAGE")) {
        return word(value, length, p->language, sizeof(p->language));
    } else if (same(key, key_length, "EFFECT")) {
        return word(value, length, p->effect, sizeof(p->effect));
    } else {
        return 0;
    }
    return 1;
}

int bts_prefs_parse(const char *s, struct bts_prefs *p)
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
        taken += take(p, key, key_length, value, (int)(end - value));
    }
    return taken;
}

int bts_prefs_format(const struct bts_prefs *p, char *to, int room)
{
    char pitch[8];
    int n;

    if (p->pitch == BTS_PREFS_NATURAL)
        strcpy(pitch, "NATURAL");
    else
        snprintf(pitch, sizeof(pitch), "%d", p->pitch);
    n = snprintf(to, (size_t)room,
                 "# BackToSay preferences, written by SYS:Prefs/BackToSay\n"
                 "LANGUAGE=%s\nVOICE=%s\nRATE=%d\nPITCH=%s\nVOLUME=%d\n"
                 "EFFECT=%s\nAHIUNIT=%d\nFACTORY=%s\n",
                 p->language, p->voice == BTS_PREFS_FEMALE ? "FEMALE" : "MALE",
                 p->rate, pitch, p->volume, p->effect, p->ahi_unit,
                 p->factory ? "ON" : "OFF");
    return n < room ? n : room - 1;
}

void bts_prefs_convert(const struct bts_prefs *p, const struct bts_request *r,
                       struct bts_voice *voice)
{
    struct bts_request mine = *r;
    const int factory = p->factory && r->rate == BTS_DEFAULT_RATE &&
                        r->pitch == BTS_DEFAULT_PITCH &&
                        r->sex == BTS_SEX_MALE;

    if (factory) {
        mine.rate = p->rate;
        mine.pitch = p->pitch == BTS_PREFS_NATURAL ? BTS_DEFAULT_PITCH
                                                   : p->pitch;
        mine.sex = p->voice == BTS_PREFS_FEMALE ? BTS_SEX_FEMALE
                                                : BTS_SEX_MALE;
    }
    bts_convert_request(&mine, voice);
    /* 110 Hz chosen in the preferences, not the factory pitch of NAR-072,
     * which bts_convert_request() took for the voice's own */
    if (factory && p->pitch == BTS_DEFAULT_PITCH) {
        const long hz = (long)BTS_DEFAULT_PITCH * voice->pitch_permille / 1000;
        voice->pitch_hz = (int)(hz < 20 ? 20 : hz > 320 ? 320 : hz);
    }
    voice->volume_percent = (voice->volume_percent * p->volume + 50) / 100;
}
