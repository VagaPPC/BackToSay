/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include "debug_log.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static int is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

/* Upper and lower case alike, as AmigaDOS keywords. */
static int keyword(const char *word, int length, const char *name)
{
    int i;

    for (i = 0; i < length && name[i]; i++) {
        char c = word[i];
        if (c >= 'a' && c <= 'z')
            c = (char)(c - 'a' + 'A');
        if (c != name[i])
            return 0;
    }
    return i == length && name[i] == 0;
}

void bts_log_parse(const char *s, struct bts_log_settings *out)
{
    strcpy(out->file, BTS_LOG_DEFAULT_FILE);
    out->text = 0;
    out->size = BTS_LOG_DEFAULT_SIZE;
    while (s != NULL && *s) {
        const char *word, *value = NULL;
        int length, value_length = 0;

        while (is_space(*s))
            s++;
        word = s;
        while (*s && !is_space(*s) && *s != '=')
            s++;
        length = (int)(s - word);
        if (*s == '=') {
            const char end = *++s == '"' ? '"' : 0;

            s += end != 0;
            value = s;
            while (*s && (end ? *s != end : !is_space(*s)))
                s++;
            value_length = (int)(s - value);
            s += end != 0 && *s == end;
        }
        if (length == 0) {
            if (*s)
                s++; /* a lone "=" */
            continue;
        }
        if (keyword(word, length, "TEXT")) {
            out->text = 1;
        } else if (value != NULL && keyword(word, length, "FILE") &&
                   value_length > 0 && value_length < BTS_LOG_FILE_ROOM) {
            memcpy(out->file, value, (size_t)value_length);
            out->file[value_length] = 0;
        } else if (value != NULL && keyword(word, length, "SIZE")) {
            long n = 0;
            int i;

            for (i = 0; i < value_length && value[i] >= '0' &&
                        value[i] <= '9' && n < 100000000L; i++)
                n = n * 10 + (value[i] - '0');
            if (i == value_length && i > 0)
                out->size = n < BTS_LOG_MIN_SIZE ? BTS_LOG_MIN_SIZE : n;
        }
    }
}

void bts_log_format_settings(const struct bts_log_settings *in, char *to,
                             int room)
{
    snprintf(to, (size_t)room, "FILE=\"%s\" SIZE=%ld%s\n", in->file,
             in->size, in->text ? " TEXT" : "");
}

void bts_log_clear(struct bts_log *log)
{
    log->used = 0;
    log->lost = 0;
}

void bts_log_add(struct bts_log *log, const char *format, ...)
{
    const int room = BTS_LOG_BUFFER - log->used;
    va_list args;
    int n;

    if (room < 2) {
        log->lost++;
        return;
    }
    va_start(args, format);
    n = vsnprintf(log->lines + log->used, (size_t)room - 1, format, args);
    va_end(args);
    if (n < 0 || n >= room - 1) { /* the line would be cut */
        log->lost++;
        return;
    }
    log->used += n;
    log->lines[log->used++] = '\n';
}

void bts_log_text(char *to, int room, const char *text, long length,
                  int allowed)
{
    static const char hex[] = "0123456789ABCDEF";
    int at = 0;
    long i;

    if (room <= 0)
        return;
    if (!allowed || text == NULL) {
        snprintf(to, (size_t)room, "(%ld characters%s)", length,
                 text == NULL ? ", no text" : ", TEXT is off");
        return;
    }
    /* the longest piece is an escape and the closing quote, dots and 0 */
    if (room < 12) {
        to[0] = 0;
        return;
    }
    to[at++] = '"';
    for (i = 0; i < length && i < BTS_LOG_TEXT_SHOWN && at < room - 9; i++) {
        const unsigned char c = (unsigned char)text[i];

        if (c == '\n' || c == '\t' || c == '"' || c == '\\') {
            to[at++] = '\\';
            to[at++] = c == '\n' ? 'n' : c == '\t' ? 't' : (char)c;
        } else if (c < 32 || c == 127) {
            to[at++] = '\\';
            to[at++] = 'x';
            to[at++] = hex[c >> 4];
            to[at++] = hex[c & 15];
        } else {
            to[at++] = (char)c;
        }
    }
    to[at++] = '"';
    if (i < length) {
        to[at++] = '.';
        to[at++] = '.';
        to[at++] = '.';
    }
    to[at] = 0;
}

const char *bts_log_error(long code)
{
    static const char *const low[] = {
        "ok", "IOERR_OPENFAIL", "ND_NoMem or IOERR_ABORTED",
        "ND_NoAudLib", "ND_MakeBad", "ND_UnitErr", "ND_CantAlloc",
        "ND_Unimpl", "ND_NoWrite", "ND_Expunged"
    };
    static const char *const fields[] = {
        "ND_PhonErr", "ND_RateErr", "ND_PitchErr", "ND_SexErr",
        "ND_ModeErr", "ND_FreqErr", "ND_VolErr", "ND_DCentErr",
        "ND_CentPhonErr"
    };

    if (code <= 0 && code > -10)
        return low[-code];
    if (code <= -20 && code > -29)
        return fields[-20 - code];
    return code < 0 ? "phoneme error" : "unknown";
}

void bts_log_request(char *to, int room, const struct bts_request *r)
{
    int n;

    if (room <= 0)
        return;
    n = snprintf(to, (size_t)room,
                 "rate %d pitch %d mode %d sex %d volume %d sampfreq %d "
                 "masks %d",
                 r->rate, r->pitch, r->mode, r->sex, r->volume, r->sampfreq,
                 r->nm_masks);
    if (n < 0 || n >= room || !r->new_fields)
        return;
    snprintf(to + n, (size_t)(room - n),
             " NEWIORB enthusiasm %d perturb %d F %d %d %d A %d %d %d "
             "AV %d AF %d centralize %d%s%.2s",
             r->enthusiasm, r->perturb, r->formant[0], r->formant[1],
             r->formant[2], r->amplitude[0], r->amplitude[1],
             r->amplitude[2], r->voicing, r->frication, r->centralize,
             r->centphon ? " centphon " : "",
             r->centphon ? r->centphon : "");
}
