/*
 * narrator_sound - keeps the sound of a narrator.device for each V37 field
 *
 * Copyright (C) 2026 BackToSay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 *
 * Usage: narrator_sound [-r] FILE DIR
 *   -r: every sentence in robotic mode (NAR-073).
 *   Loads the device FILE, with the silent audio.device of direct_device.h,
 *   and speaks one sentence with NDF_NEWIORB for each value of the list
 *   below. The samples of one channel go to DIR/NAME.raw (signed 8 bit).
 *   One line for each value: name, error, audio period, bytes.
 * This is local only, to measure how much a step of F0perturb, AVbias or
 * AFbias changes the sound (tools/v37_measure.py). The files it writes hold
 * the sound of the original and must never enter the repository.
 */
#include <stdio.h>
#include <string.h>

#include <devices/narrator.h>

#include "direct_device.h"

/* Voiced vowels for pitch and formants, and S, SH, F for frication. */
#define TEXT "DHAX SAH4N SHAY4NZ AAN FAY4V SIH4LVER FIH4SHIHZ " \
             "SWIH4MIHNX IHN DHAX SIY4."

enum field { NONE, ENTHUS, PERTURB, F1, F2, F3, A1, A2, A3, ARTIC, AV, AF,
             SAMP };

static const struct { const char *name; enum field field; int value; } cases[] = {
    { "base", NONE, 0 },
    { "enthus-0", ENTHUS, 0 },     { "enthus-16", ENTHUS, 16 },
    { "enthus-64", ENTHUS, 64 },   { "enthus-128", ENTHUS, 128 },
    { "enthus-255", ENTHUS, 255 },
    { "perturb-32", PERTURB, 32 }, { "perturb-64", PERTURB, 64 },
    { "perturb-128", PERTURB, 128 }, { "perturb-255", PERTURB, 255 },
    { "f1-m6", F1, -6 }, { "f1-p6", F1, 6 },
    { "f2-m6", F2, -6 }, { "f2-p6", F2, 6 },
    { "f3-m6", F3, -6 }, { "f3-p6", F3, 6 },
    { "a1-m10", A1, -10 }, { "a1-p10", A1, 10 },
    { "a2-m10", A2, -10 }, { "a2-p10", A2, 10 },
    { "a3-m10", A3, -10 }, { "a3-p10", A3, 10 },
    { "artic-50", ARTIC, 50 }, { "artic-200", ARTIC, 200 },
    { "av-m20", AV, -20 }, { "av-m10", AV, -10 }, { "av-m5", AV, -5 },
    { "av-p5", AV, 5 }, { "av-p10", AV, 10 }, { "av-p20", AV, 20 },
    { "af-m20", AF, -20 }, { "af-m10", AF, -10 }, { "af-m5", AF, -5 },
    { "af-p5", AF, 5 }, { "af-p10", AF, 10 }, { "af-p20", AF, 20 },
    { "samp-5000", SAMP, 5000 }, { "samp-11100", SAMP, 11100 },
    { "samp-16000", SAMP, 16000 }, { "samp-28000", SAMP, 28000 },
};

static FILE *out;
static struct Unit *channel; /* the first one written: the others repeat it */
static unsigned long bytes;

static void keep(const struct IOAudio *io)
{
    if (!out)
        return;
    if (!channel)
        channel = io->ioa_Request.io_Unit;
    if (io->ioa_Request.io_Unit != channel)
        return;
    fwrite(io->ioa_Data, 1, io->ioa_Length, out);
    bytes += io->ioa_Length;
}

static void set(struct narrator_rb *io, enum field field, int value)
{
    switch (field) {
    case NONE: break;
    case ENTHUS: io->F0enthusiasm = (UBYTE)value; break;
    case PERTURB: io->F0perturb = (UBYTE)value; break;
    case F1: io->F1adj = (BYTE)value; break;
    case F2: io->F2adj = (BYTE)value; break;
    case F3: io->F3adj = (BYTE)value; break;
    case A1: io->A1adj = (BYTE)value; break;
    case A2: io->A2adj = (BYTE)value; break;
    case A3: io->A3adj = (BYTE)value; break;
    case ARTIC: io->articulate = (UBYTE)value; break;
    case AV: io->AVbias = (BYTE)value; break;
    case AF: io->AFbias = (BYTE)value; break;
    case SAMP: io->sampfreq = (UWORD)value; break;
    }
}

int main(int argc, char **argv)
{
    static UBYTE masks[4] = { 3, 5, 10, 12 };
    static struct narrator_rb fresh, io;
    struct MsgPort *port;
    unsigned i;
    int robotic = argc > 1 && strcmp(argv[1], "-r") == 0;

    argv += robotic;
    argc -= robotic;
    if (argc != 3 || !load(argv[1])) {
        fprintf(stderr, "usage: narrator_sound [-r] FILE DIR\n");
        return 20;
    }
    port = CreateMsgPort();
    if (!port)
        return 20;
    memset(&fresh, 0, sizeof(fresh));
    fresh.message.io_Message.mn_ReplyPort = port;
    fresh.message.io_Message.mn_Length = sizeof(fresh);
    fresh.flags = NDF_NEWIORB;
    if (dev_open((struct IORequest *)&fresh, 0) != 0)
        return 20;
    audio_tap = keep;

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        char path[256];

        /* "DIR:" + "/x" would be the parent of DIR: */
        snprintf(path, sizeof(path), "%s%s%s.raw", argv[2],
                 argv[2][strlen(argv[2]) - 1] == ':' ? "" : "/",
                 cases[i].name);
        out = fopen(path, "wb");
        if (!out) {
            fprintf(stderr, "narrator_sound: cannot write %s\n", path);
            return 20;
        }
        channel = NULL;
        bytes = 0;
        io = fresh;
        io.message.io_Command = CMD_WRITE;
        io.message.io_Data = (APTR)TEXT;
        io.message.io_Length = sizeof(TEXT) - 1;
        io.ch_masks = masks;
        io.nm_masks = sizeof(masks);
        if (robotic)
            io.mode = ROBOTICF0;
        set(&io, cases[i].field, cases[i].value);
        dev_send((struct IORequest *)&io);
        dev_wait((struct IORequest *)&io);
        fclose(out);
        out = NULL;
        printf("%s: error %d period %lu bytes %lu\n", cases[i].name,
               io.message.io_Error, audio_period, bytes);
    }
    dev_close((struct IORequest *)&fresh);
    return 0;
}
