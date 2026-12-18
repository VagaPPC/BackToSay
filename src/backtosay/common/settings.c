/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The preferences, on the worker's side: read when it starts, again at most
 * once a second between sentences, and at once when the preferences program
 * says it wrote them (BTS_LVO_RELOAD). A request uses what was read when the
 * worker took it. */
#include <dos/dos.h>
#include <proto/dos.h>
#include <proto/exec.h>

#include <string.h>

#include "internal.h"

#define CHECK_MS 1000

struct bts_prefs prefs;
static ULONG checked;
static char last[BTS_PREFS_ROOM]; /* the file as it was read last */

static void read_prefs(void)
{
    static char text[BTS_PREFS_ROOM];
    BPTR fh = Open((CONST_STRPTR)BTS_PREFS_FILE, MODE_OLDFILE);
    LONG got = 0;

    if (fh != 0) {
        got = Read(fh, text, sizeof(text) - 1);
        Close(fh);
    }
    text[got > 0 ? got : 0] = 0;
    if (strcmp(text, last) == 0)
        return;
    strcpy(last, text);
    bts_prefs_defaults(&prefs);
    bts_prefs_parse(text, &prefs);
    LOG("preferences%s: voice %s, rate %d, pitch %d%s, volume %d%%, AHI unit "
        "%d, factory requests %s", fh == 0 ? " (no file, defaults)" : "",
        prefs.voice == BTS_PREFS_FEMALE ? "female" : "male", prefs.rate,
        prefs.pitch, prefs.pitch == BTS_PREFS_NATURAL ? " (natural)" : "",
        prefs.volume, prefs.ahi_unit,
        prefs.factory ? "use them" : "keep their own values");
}

void settings_start(void)
{
    last[0] = 1; /* never the same as a file: the first read is logged */
    last[1] = 0;
    bts_prefs_defaults(&prefs);
    read_prefs();
    checked = play_ticks();
}

void settings_check(void)
{
    const ULONG now = play_ticks();
    int at_once;

    Forbid();
    at_once = bts->reload;
    bts->reload = 0;
    Permit();
    log_check(at_once);
    if (!at_once && play_ms(now - checked) < CHECK_MS)
        return;
    checked = now;
    read_prefs();
}
