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
/* The two children are ours (NAR-084): 37.7 refuses them. */
enum { BTS_SEX_MALE, BTS_SEX_FEMALE, BTS_SEX_BOY, BTS_SEX_GIRL };

#define BTS_DEFAULT_RATE 150
#define BTS_DEFAULT_PITCH 110
#define BTS_DEFAULT_SAMPFREQ 22200

/* The fields that matter, copied from the request by the device. */
struct bts_request {
    int rate, pitch, mode, sex, volume, sampfreq;
    int nm_masks;
    int new_fields;       /* NDF_NEWIORB is set: the fields below are valid */
    int centralize;
    const char *centphon; /* may be NULL */
    int enthusiasm;       /* F0enthusiasm, in 32nds */
    int perturb;          /* F0perturb */
    int formant[3];       /* F1adj-F3adj, in steps of 5% */
    int amplitude[3];     /* A1adj-A3adj, in dB */
    int voicing;          /* AVbias, in dB */
    int frication;        /* AFbias, in dB */
};

struct bts_voice {
    int factory;         /* 1: rate, pitch and sex are the factory ones */
    int language;        /* of src/core/languages.h; English for unit 0 */
    int female;
    int wpm;             /* within the range of espeak-ng */
    int stretch_percent; /* above 100: slower than espeak-ng can go */
    int pitch_hz;        /* 0: the natural pitch of the voice */
    int pitch_permille;  /* of the natural pitch, when pitch_hz is 0 */
    int throat_permille; /* of every formant: a child (NAR-084), sampfreq
                          * (NAR-085) */
    int flat;            /* 1: no intonation */
    int volume_percent;
    /* The V37 fields (NAR-079 to NAR-083); without NDF_NEWIORB all leave the
     * voice as it is. Gains: 256 is unchanged. */
    int range_permille;      /* of the intonation range of the voice */
    int robotic_permille;    /* the same, in robotic mode: 0 is one tone */
    int perturb_cents;       /* random pitch, standard deviation */
    int formant_permille[3]; /* of the frequencies of F1-F3 */
    int amplitude_gain[3];   /* of the heights of F1-F3 */
    int voicing_gain;
    int frication_gain;
    int effect; /* of effects.h: from the preferences, or Robot (NAR-088) */
    int heavy;  /* 1: with the heavy halves of the effect (Klatt, breath) */
};

/* 10^(dB/20) * 256, for dB from BTS_GAIN_MIN_DB to BTS_GAIN_MAX_DB; the
 * values outside give the nearest end. */
#define BTS_GAIN_MIN_DB (-40)
#define BTS_GAIN_MAX_DB 10
int bts_db_gain(int db);

/* 0, or the error of the first wrong field (NAR-051). */
int bts_check_request(const struct bts_request *req);

/* Only for a request that passed the check. */
void bts_convert_request(const struct bts_request *req,
                         struct bts_voice *voice);

#endif
