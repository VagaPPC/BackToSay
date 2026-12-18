/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The debug log, the part that runs on Linux too: its settings, its lines in
 * memory and how a request or a text is written in them. Writing the file
 * is the worker's job (src/backtosay/common/log.c). Turned on and off by
 * BackToSay-Debug, which writes the settings to ENV:BackToSay/Debug. */
#ifndef BACKTOSAY_DEBUG_LOG_H
#define BACKTOSAY_DEBUG_LOG_H

#include "narrator_params.h"

#define BTS_LOG_VAR "ENV:BackToSay/Debug"
#define BTS_LOG_DEFAULT_FILE "RAM:BackToSay.log"
#define BTS_LOG_DEFAULT_SIZE (256 * 1024L) /* then the file becomes .old */
#define BTS_LOG_MIN_SIZE (16 * 1024L)
#define BTS_LOG_FILE_ROOM 120
#define BTS_LOG_BUFFER 8192 /* lines waiting for a pause in the speech */
#define BTS_LOG_TEXT_SHOWN 160 /* characters of a text, at most */

struct bts_log_settings {
    char file[BTS_LOG_FILE_ROOM];
    int text; /* 1: the spoken texts go in the log too (TEXT) */
    long size;
};

/* "FILE=name TEXT SIZE=bytes", words in any order, separated by spaces or
 * new lines; a name with spaces between double quotes. Unknown words are
 * ignored, missing ones keep the defaults. */
void bts_log_parse(const char *settings, struct bts_log_settings *out);

/* The same settings written back, for BackToSay-Debug. */
void bts_log_format_settings(const struct bts_log_settings *in, char *to,
                             int room);

struct bts_log {
    char lines[BTS_LOG_BUFFER];
    int used;
    unsigned long lost; /* lines that found no room */
};

void bts_log_clear(struct bts_log *log);

/* One line; the new line is added. A line that does not fit is counted in
 * lost, never cut. */
void bts_log_add(struct bts_log *log, const char *format, ...)
    __attribute__((format(printf, 2, 3)));

/* A text between double quotes, the characters below 32 as \n, \t or \xHH,
 * at most BTS_LOG_TEXT_SHOWN of them. Without TEXT only its length: the
 * texts are the users' own. Always ends with 0. */
void bts_log_text(char *to, int room, const char *text, long length,
                  int allowed);

/* "ND_RateErr" and the others of devices/narrator.h and exec/errors.h. */
const char *bts_log_error(long code);

/* The fields of a request, as words "rate 150 pitch 110 ...". */
void bts_log_request(char *to, int room, const struct bts_request *r);

#endif
