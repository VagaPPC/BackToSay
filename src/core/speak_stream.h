/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* SPEAK:, the part that runs on Linux too: the options of its name and of
 * its text, and the text cut into the pieces it speaks (docs/compat-contract.md,
 * SPK-001 to SPK-012). The handler gives it what is written and speaks each
 * piece it gets back. */
#ifndef BACKTOSAY_SPEAK_STREAM_H
#define BACKTOSAY_SPEAK_STREAM_H

#define BTS_SPEAK_ROOM 1024 /* text kept for one sentence, at most */

struct bts_speak_options {
    int rate, pitch;   /* words per minute, Hz */
    int robot, female;
    int in_text;       /* o1: option lines in the text */
    int phonemes;      /* a1: the text is phonemes */
    int lines;         /* d1: a line feed ends a sentence */
    int commands;      /* c1: \robot, \italiano... typed as commands */
    int language;      /* l<name>: languages.h; -1 none */
};

void bts_speak_defaults(struct bts_speak_options *o);

/* The options after "opt" in the name of SPEAK: or in a line of the text:
 * letters, each with its number (s200), "/" between them or not. */
void bts_speak_options(struct bts_speak_options *o, const char *text,
                       long length);

/* The name opened, "SPEAK:opt/f/s200": its options, if it has any. */
void bts_speak_name(struct bts_speak_options *o, const char *name,
                    long length);

struct bts_speak_stream {
    struct bts_speak_options options;
    char text[BTS_SPEAK_ROOM];
    long used;      /* bytes in text */
    long spoken;    /* bytes of text given back last time, to drop now */
    int line_start; /* text[0] starts a line */
};

void bts_speak_start(struct bts_speak_stream *s,
                     const struct bts_speak_options *o);

/* Keeps as much of data as fits; returns how much. */
long bts_speak_add(struct bts_speak_stream *s, const char *data, long length);

/* The next piece to speak, with the options it is spoken with: 1 and the
 * piece, or 0 when more text is needed (all: none comes, as at Close).
 * The piece stays valid until the next call. */
int bts_speak_next(struct bts_speak_stream *s, int all, const char **piece,
                   long *length);

#endif
