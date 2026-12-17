/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Checks the fields of a narrator.device request and turns them into what our
 * voice needs. Rules: docs/compat-contract.md, sections 4 and 5. */
#ifndef BACKTOSAY_NARRATOR_PARAMS_H
#define BACKTOSAY_NARRATOR_PARAMS_H

/* Same numbers as devices/narrator.h, which this code cannot include. */
enum {
    BTS_ERR_CANT_ALLOC = -6,
    BTS_ERR_PHONEME = -20,
    BTS_ERR_RATE = -21,
    BTS_ERR_PITCH = -22,
    BTS_ERR_SEX = -23,
    BTS_ERR_MODE = -24,
    BTS_ERR_FREQ = -25,
    BTS_ERR_VOLUME = -26,
    BTS_ERR_CENTRALIZE = -27,
    BTS_ERR_CENTPHON = -28
};

enum { BTS_MODE_NATURAL, BTS_MODE_ROBOTIC, BTS_MODE_MANUAL };
enum { BTS_SEX_MALE, BTS_SEX_FEMALE };

#define BTS_DEFAULT_RATE 150
#define BTS_DEFAULT_PITCH 110

/* The fields that matter, copied from the request by the device. */
struct bts_request {
    int rate, pitch, mode, sex, volume, sampfreq;
    int nm_masks;
    int new_fields;       /* NDF_NEWIORB is set: the two below are valid */
    int centralize;
    const char *centphon; /* may be NULL */
};

struct bts_voice {
    int factory;         /* 1: rate, pitch and sex are the factory ones */
    int female;
    int wpm;             /* within the range of espeak-ng */
    int stretch_percent; /* above 100: slower than espeak-ng can go */
    int pitch_hz;        /* 0: the natural pitch of the voice */
    int flat;            /* 1: no intonation */
    int volume_percent;
};

/* 0, or the error of the first wrong field (NAR-051). */
int bts_check_request(const struct bts_request *req);

/* Only for a request that passed the check. */
void bts_convert_request(const struct bts_request *req,
                         struct bts_voice *voice);

#endif
