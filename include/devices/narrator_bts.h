/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 *
 * As a special exception, this header may be included in programs under any
 * license: it only describes an interface.
 */

/* The extensions of narrator.device in BackToSay (45 and later), for new
 * programs. Rules: docs/compat-contract.md, section 10.
 *
 * Unit 1 speaks text: io_Data is the text, io_Length its length (or -1 if
 * it ends with a 0 byte), in the usual 8-bit character set of its language
 * (ISO-8859-1, ISO-8859-2 for Polish, ISO-8859-7 for Greek) or in the set
 * of the charset field. The other
 * fields mean what they mean at unit 0. Opening unit 1 fails with
 * ND_UnitErr on any other narrator.device: that is how a program knows.
 *
 * The language of a write is in the extended request: allocate a
 * struct bts_narrator_rb (CreateIORequest() with its size) and set
 * NDF_BTSIORB in flags before OpenDevice(), which then clears the language.
 * With no language the text is recognised, if the preferences allow it
 * and the text is clear, otherwise the voice of the BackToSay preferences
 * chooses it; a language that is not installed is spoken in English. */
#ifndef DEVICES_NARRATOR_BTS_H
#define DEVICES_NARRATOR_BTS_H

#include <devices/narrator.h>

#define BTS_NARRATOR_TEXT_UNIT 1

#define NDB_BTSIORB 7
#define NDF_BTSIORB (1 << NDB_BTSIORB)

#define BTS_LANGUAGE_ROOM 8

/* charset */
#define BTS_CHARSET_OF_LANGUAGE 0 /* the 8-bit set of the language */
#define BTS_CHARSET_UTF_8 1
#define BTS_CHARSET_ISO_8859_1 2
#define BTS_CHARSET_ISO_8859_2 3
#define BTS_CHARSET_ISO_8859_7 4

struct bts_narrator_rb {
    struct narrator_rb nr;
    char language[BTS_LANGUAGE_ROOM]; /* "it", ended by a 0 byte; "": the
                                       * preferences */
    ULONG charset;                    /* BTS_CHARSET_ (since 45.0) */
    ULONG reserved[3];                /* 0 */
};

#endif
