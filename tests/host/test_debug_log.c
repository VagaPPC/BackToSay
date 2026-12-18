/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The portable part of the debug log: settings, lines, texts and requests. */
#include <stdio.h>
#include <string.h>

#include "debug_log.h"

static int failed;

static void same_text(const char *what, const char *got, const char *expected)
{
    if (strcmp(got, expected) != 0) {
        printf("%s: [%s], expected [%s] FAILED\n", what, got, expected);
        failed = 1;
    }
}

static void same_number(const char *what, long got, long expected)
{
    if (got != expected) {
        printf("%s: %ld, expected %ld FAILED\n", what, got, expected);
        failed = 1;
    }
}

static void settings(void)
{
    struct bts_log_settings s;
    char back[200];

    bts_log_parse(NULL, &s);
    same_text("no settings: file", s.file, BTS_LOG_DEFAULT_FILE);
    same_number("no settings: text", s.text, 0);
    same_number("no settings: size", s.size, BTS_LOG_DEFAULT_SIZE);
    bts_log_parse("FILE=SYS:BackToSay.log\nTEXT", &s);
    same_text("file", s.file, "SYS:BackToSay.log");
    same_number("text", s.text, 1);
    bts_log_parse("  text size=100000 file=\"Work:My Logs/bts.log\" ", &s);
    same_text("quoted file, lower case", s.file, "Work:My Logs/bts.log");
    same_number("lower case text", s.text, 1);
    same_number("size", s.size, 100000);
    bts_log_parse("SIZE=10 FILE= = TEXTS SIZE=12x", &s);
    same_number("size below the least", s.size, BTS_LOG_MIN_SIZE);
    same_text("empty file", s.file, BTS_LOG_DEFAULT_FILE);
    same_number("TEXTS is not TEXT", s.text, 0);
    memset(back, 'x', sizeof(back));
    back[sizeof(back) - 1] = 0;
    bts_log_parse("FILE=", &s);
    same_text("file without value", s.file, BTS_LOG_DEFAULT_FILE);
    {
        char longname[BTS_LOG_FILE_ROOM + 20];
        memset(longname, 'a', sizeof(longname));
        memcpy(longname, "FILE=", 5);
        longname[sizeof(longname) - 1] = 0;
        bts_log_parse(longname, &s);
        same_text("file name too long", s.file, BTS_LOG_DEFAULT_FILE);
    }
    s.text = 1;
    s.size = 65536;
    strcpy(s.file, "RAM:a b.log");
    bts_log_format_settings(&s, back, sizeof(back));
    same_text("written back", back, "FILE=\"RAM:a b.log\" SIZE=65536 TEXT\n");
    bts_log_parse(back, &s);
    same_text("read again: file", s.file, "RAM:a b.log");
    same_number("read again: size", s.size, 65536);
    same_number("read again: text", s.text, 1);
}

static void lines(void)
{
    static struct bts_log log;
    char big[300];
    int i;

    bts_log_clear(&log);
    bts_log_add(&log, "one %d", 1);
    bts_log_add(&log, "%s", "two");
    log.lines[log.used] = 0;
    same_text("two lines", log.lines, "one 1\ntwo\n");
    memset(big, 'b', sizeof(big) - 1);
    big[sizeof(big) - 1] = 0;
    for (i = 0; i < BTS_LOG_BUFFER / 300 + 5; i++)
        bts_log_add(&log, "%s", big);
    same_number("full: never cut", (log.used - 10) % 300, 0);
    if (log.used > BTS_LOG_BUFFER || log.lost == 0) {
        printf("full: used %d, lost %lu FAILED\n", log.used, log.lost);
        failed = 1;
    }
    bts_log_add(&log, "x");
    if (log.used > BTS_LOG_BUFFER) {
        printf("over the end FAILED\n");
        failed = 1;
    }
}

static void texts(void)
{
    char to[400], longtext[300];

    bts_log_text(to, sizeof(to), "Hello", 5, 0);
    same_text("text off", to, "(5 characters, TEXT is off)");
    bts_log_text(to, sizeof(to), NULL, 0, 1);
    same_text("no text", to, "(0 characters, no text)");
    bts_log_text(to, sizeof(to), "Hi \"you\"\n\t\x01\\", 12, 1);
    same_text("escapes", to, "\"Hi \\\"you\\\"\\n\\t\\x01\\\\\"");
    bts_log_text(to, sizeof(to), "abc", 2, 1);
    same_text("only its length", to, "\"ab\"");
    memset(longtext, 'z', sizeof(longtext));
    bts_log_text(to, sizeof(to), longtext, sizeof(longtext), 1);
    same_number("long text", (long)strlen(to), BTS_LOG_TEXT_SHOWN + 5);
    bts_log_text(to, 20, longtext, sizeof(longtext), 1);
    same_number("small room", (long)strlen(to), 15);
    memset(to, 1, sizeof(to));
    bts_log_text(to, 20, "\x01\x01\x01\x01\x01\x01\x01\x01", 8, 1);
    if (strlen(to) >= 20) {
        printf("escapes in a small room FAILED\n");
        failed = 1;
    }
}

static void requests(void)
{
    struct bts_request r = { .rate = 150, .pitch = 110, .volume = 64,
                             .sampfreq = 22200, .nm_masks = 4 };
    char to[300];

    bts_log_request(to, sizeof(to), &r);
    same_text("old request", to,
              "rate 150 pitch 110 mode 0 sex 0 volume 64 sampfreq 22200 "
              "masks 4");
    r.new_fields = 1;
    r.enthusiasm = 32;
    r.formant[1] = -3;
    r.centralize = 50;
    r.centphon = "AH";
    bts_log_request(to, sizeof(to), &r);
    same_text("V37 request", to,
              "rate 150 pitch 110 mode 0 sex 0 volume 64 sampfreq 22200 "
              "masks 4 NEWIORB enthusiasm 32 perturb 0 F 0 -3 0 A 0 0 0 "
              "AV 0 AF 0 centralize 50 centphon AH");
    bts_log_request(to, 30, &r);
    same_number("small room", (long)strlen(to), 29);
}

static void errors(void)
{
    same_text("ok", bts_log_error(0), "ok");
    same_text("-9", bts_log_error(-9), "ND_Expunged");
    same_text("-20", bts_log_error(-20), "ND_PhonErr");
    same_text("-28", bts_log_error(-28), "ND_CentPhonErr");
    same_text("-29", bts_log_error(-29), "phoneme error");
    same_text("-15", bts_log_error(-15), "phoneme error");
    same_text("5", bts_log_error(5), "unknown");
}

int main(void)
{
    errors();
    settings();
    lines();
    texts();
    requests();
    printf("debug log: %s\n", failed ? "FAILED" : "passed");
    return failed;
}
