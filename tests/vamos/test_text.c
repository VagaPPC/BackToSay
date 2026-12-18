/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* test_text DEVICE CODE... - unit 1 says the SAMPLE of the pack of each
 * language, LIBS:BackToSay/Languages/CODE, in that language (U1-003,
 * U1-004). Only in vamos, with the AHI of fake_ahi.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <devices/narrator.h>
#include <devices/narrator_bts.h>

#include "../compat/direct_device.h"

#define ROOM (60 * 22050L)

static struct bts_narrator_rb opened, io;

/* test_text DEVICE -wDIR CODE...: the sound of each language goes to
 * DIR/CODE.wav too, to listen to what the device made. */
static void put32(FILE *f, unsigned long n)
{
    fputc((int)(n & 255), f);
    fputc((int)(n >> 8 & 255), f);
    fputc((int)(n >> 16 & 255), f);
    fputc((int)(n >> 24 & 255), f);
}

static void save(const char *dir, const char *code, const WORD *s, long n)
{
    char name[100];
    FILE *f;
    long i;

    snprintf(name, sizeof(name), "%s%s.wav", dir, code);
    f = fopen(name, "wb");
    if (f == NULL)
        return;
    fwrite("RIFF", 1, 4, f);
    put32(f, 36 + n * 2);
    fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16);
    put32(f, 1 | 1UL << 16); /* PCM, mono */
    put32(f, 22050);
    put32(f, 44100);
    put32(f, 2 | 16UL << 16);
    fwrite("data", 1, 4, f);
    put32(f, n * 2);
    for (i = 0; i < n; i++) { /* low byte first */
        fputc(s[i] & 255, f);
        fputc(s[i] >> 8 & 255, f);
    }
    fclose(f);
}

static int sample(const char *code, char *to, int room)
{
    char name[64], line[400];
    FILE *f;
    int found = 0;

    snprintf(name, sizeof(name), "LIBS:BackToSay/Languages/%s", code);
    f = fopen(name, "r");
    if (f == NULL)
        return 0;
    while (!found && fgets(line, sizeof(line), f) != NULL)
        if (strncmp(line, "SAMPLE=", 7) == 0) {
            line[strcspn(line, "\n")] = 0;
            snprintf(to, room, "%s", line + 7);
            found = 1;
        }
    fclose(f);
    return found;
}

int main(int argc, char **argv)
{
    static UBYTE masks[4] = { 3, 5, 10, 12 };
    static char text[400];
    struct MsgPort *port = CreateMsgPort();
    int i, failed = 0;
    const char *wav = NULL;

    ahi_heard = malloc(ROOM * sizeof(WORD));
    ahi_room = ROOM;
    if (argc < 3 || port == NULL || ahi_heard == NULL || !load(argv[1])) {
        printf("cannot load the device\n");
        return 20;
    }
    opened.nr.message.io_Message.mn_ReplyPort = port;
    opened.nr.message.io_Message.mn_Length = sizeof(opened);
    opened.nr.flags = NDF_BTSIORB;
    if (dev_open((struct IORequest *)&opened, BTS_NARRATOR_TEXT_UNIT) != 0) {
        printf("cannot open unit 1\n");
        return 20;
    }
    for (i = 2; i < argc; i++) {
        long before;

        if (strncmp(argv[i], "-w", 2) == 0) {
            wav = argv[i] + 2;
            continue;
        }
        if (!sample(argv[i], text, sizeof(text))) {
            printf("%s: no pack\n", argv[i]);
            failed = 1;
            continue;
        }
        io = opened;
        strncpy(io.language, argv[i], sizeof(io.language) - 1);
        io.nr.message.io_Command = CMD_WRITE;
        io.nr.message.io_Data = text;
        io.nr.message.io_Length = (ULONG)-1; /* ended by its 0 byte */
        io.nr.ch_masks = masks;
        io.nr.nm_masks = sizeof(masks);
        ahi_samples = 0;
        dev_send((struct IORequest *)&io);
        before = ahi_samples;
        settle();
        while (io.nr.message.io_Message.mn_Node.ln_Type != NT_REPLYMSG &&
               fake_pass(22050))
            settle();
        dev_take((struct IORequest *)&io);
        printf("%s: error %d, %ld ms of sound, %lu bytes free\n", argv[i],
               io.nr.message.io_Error, (ahi_samples - before) * 20 / 441,
               (unsigned long)AvailMem(MEMF_ANY));
        if (wav != NULL)
            save(wav, argv[i], ahi_heard, ahi_samples - before);
        if (io.nr.message.io_Error != 0 || ahi_samples - before < 22050)
            failed = 1;
    }
    dev_close((struct IORequest *)&opened);
    if (!end_worker()) { /* or vamos waits for it at the end */
        printf("the worker did not end\n");
        failed = 1;
    }
    printf("test_text: %s\n", failed ? "FAILED" : "passed");
    return failed ? 20 : 0;
}
