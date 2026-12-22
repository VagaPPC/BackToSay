/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include "speak_stream.h"

#include <string.h>

#include "accents.h"

#define DEFAULT_RATE 150 /* those of narrator.device (devices/narrator.h) */
#define DEFAULT_PITCH 110

static int lower(int c)
{
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

static int blank(int c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

void bts_speak_defaults(struct bts_speak_options *o)
{
    o->rate = DEFAULT_RATE;
    o->pitch = DEFAULT_PITCH;
    o->robot = o->female = 0;
    o->in_text = o->phonemes = o->lines = o->commands = 0;
    o->language = -1;
}

/* SPK-002, SPK-003: a number out of range changes nothing, as in 37.4. */
static long number(const char *text, long length, long *at, int *found)
{
    long value = 0;

    *found = 0;
    while (*at < length && text[*at] >= '0' && text[*at] <= '9') {
        if (value < 100000)
            value = value * 10 + (text[*at] - '0');
        (*at)++;
        *found = 1;
    }
    return value;
}

void bts_speak_options(struct bts_speak_options *o, const char *text,
                       long length)
{
    long i = 0;

    while (i < length && !blank((unsigned char)text[i])) {
        const int c = lower((unsigned char)text[i++]);
        int found;
        long n;

        switch (c) {
        case 'm': o->female = 0; break;
        case 'f': o->female = 1; break;
        case 'r': o->robot = 1; break;
        case 'n': o->robot = 0; break;
        case 's':
            n = number(text, length, &i, &found);
            if (found && n >= 40 && n <= 400)
                o->rate = (int)n;
            break;
        case 'p':
            n = number(text, length, &i, &found);
            if (found && n >= 65 && n <= 320)
                o->pitch = (int)n;
            break;
        case 'o': case 'a': case 'd': case 'c':
            if (i < length && (text[i] == '0' || text[i] == '1')) {
                const int on = text[i++] == '1';

                if (c == 'o')
                    o->in_text = on;
                else if (c == 'a')
                    o->phonemes = on;
                else if (c == 'c') /* SPK-013 */
                    o->commands = on;
                else
                    o->lines = on;
            }
            break;
        case 'l': { /* SPK-009: up to the next "/" */
            char name[32];
            long k = 0;
            int language;

            while (i < length && text[i] != '/' &&
                   !blank((unsigned char)text[i])) {
                if (k < (long)sizeof(name) - 1)
                    name[k++] = text[i];
                i++;
            }
            name[k] = 0;
            language = k == 0 ? -1 : bts_language_of_accent(name);
            if (k == 0 || language >= 0)
                o->language = language;
            break;
        }
        default: /* "/" and letters of no option */
            break;
        }
    }
}

/* "opt" and then the end or "/", in any case. */
static int is_opt(const char *text, long length)
{
    return length >= 3 && lower((unsigned char)text[0]) == 'o' &&
           lower((unsigned char)text[1]) == 'p' &&
           lower((unsigned char)text[2]) == 't' &&
           (length == 3 || text[3] == '/');
}

void bts_speak_name(struct bts_speak_options *o, const char *name,
                    long length)
{
    long i;

    for (i = 0; i < length && name[i] != ':'; i++)
        ;
    i = i < length ? i + 1 : 0;
    if (is_opt(name + i, length - i))
        bts_speak_options(o, name + i + 3, length - i - 3);
}

void bts_speak_start(struct bts_speak_stream *s,
                     const struct bts_speak_options *o)
{
    s->options = *o;
    s->used = s->spoken = 0;
    s->line_start = 1;
}

long bts_speak_add(struct bts_speak_stream *s, const char *data, long length)
{
    long n = BTS_SPEAK_ROOM - s->used;

    if (length < n)
        n = length;
    if (n > 0) {
        memcpy(s->text + s->used, data, (size_t)n);
        s->used += n;
    }
    return n > 0 ? n : 0;
}

static void drop(struct bts_speak_stream *s, long n)
{
    memmove(s->text, s->text + n, (size_t)(s->used - n));
    s->used -= n;
}

/* SPK-007: at the start of a line, "opt/": 1 an option line, 0 not one,
 * -1 too little text to know. */
static int option_line(const struct bts_speak_stream *s, long at, int all)
{
    static const char opt[] = "opt/";
    long i;

    for (i = 0; i < 4; i++) {
        if (at + i >= s->used)
            return all ? 0 : -1;
        if (lower((unsigned char)s->text[at + i]) != opt[i])
            return 0;
    }
    return 1;
}

int bts_speak_next(struct bts_speak_stream *s, int all, const char **piece,
                   long *length)
{
    drop(s, s->spoken);
    s->spoken = 0;
    for (;;) {
        long i = 0, end = -1;

        /* blanks between pieces; a line feed starts a line */
        while (i < s->used && blank((unsigned char)s->text[i])) {
            if (s->text[i] == '\n')
                s->line_start = 1;
            i++;
        }
        drop(s, i);
        if (s->used == 0)
            return 0;
        if (s->options.in_text && s->line_start) {
            const int line = option_line(s, 0, all);

            if (line < 0)
                return 0;
            if (line > 0) {
                for (i = 4; i < s->used && s->text[i] != '\n'; i++)
                    ;
                if (i == s->used && !all && s->used < BTS_SPEAK_ROOM)
                    return 0; /* the rest of the line is still to come */
                bts_speak_options(&s->options, s->text + 3, i - 3);
                drop(s, i);
                continue;
            }
        }
        /* SPK-005, SPK-006: up to the end of a sentence */
        for (i = 0; i < s->used && end < 0; i++) {
            const char c = s->text[i];

            if (c == '\n' || c == '\r') {
                if (s->options.lines)
                    end = i;
                else if (c == '\n' && s->options.in_text) {
                    /* a full room gets no more text: what is not seen of
                     * an "opt/" there is not one */
                    const int line = option_line(
                        s, i + 1, all || s->used >= BTS_SPEAK_ROOM);

                    if (line < 0)
                        return 0;
                    if (line > 0)
                        end = i;
                }
            } else if (c == '.' || c == '!' || c == '?') {
                if (i + 1 < s->used && blank((unsigned char)s->text[i + 1]))
                    end = i + 1;
                else if (i + 1 == s->used && !all &&
                         s->used < BTS_SPEAK_ROOM)
                    return 0; /* "3." may go on with "5" */
            }
        }
        if (end < 0) {
            if (all)
                end = s->used;
            else if (s->used < BTS_SPEAK_ROOM)
                return 0;
            else { /* SPK-005: a sentence too long, cut after a word */
                for (end = s->used; end > 0 &&
                                    !blank((unsigned char)s->text[end - 1]);
                     end--)
                    ;
                if (end == 0)
                    end = s->used;
            }
        }
        /* lines inside a sentence are spaces (SPK-006) */
        for (i = 0; i < end; i++)
            if (s->text[i] == '\n' || s->text[i] == '\r')
                s->text[i] = ' ';
        s->line_start = 0;
        s->spoken = end;
        while (end > 0 && blank((unsigned char)s->text[end - 1]))
            end--;
        *piece = s->text;
        *length = end;
        return 1;
    }
}
