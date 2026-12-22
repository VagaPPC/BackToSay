/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The Special Boing Thanks, the same people as in VFM (the owner's
 * VagaFileManager), with their reasons from its catalogs. The programs
 * we use are credited in the ReadMe. The reasons are strings of
 * BackToSay.catalog, so that they are translated: a new name needs a new
 * MSG_THANKS_ string in src/prefs/catalogs. */
#ifndef BACKTOSAY_CREDITS_H
#define BACKTOSAY_CREDITS_H

#include "prefs_strings.h"

/* The author and the links of the About window, as in VFM. */
#define BTS_AUTHOR "VagaPPC"
#define BTS_AUTHOR_NAME "(Benedetto Lorello)"
#define BTS_MAIL "vagappc@yahoo.it"
#define BTS_MAIL_URL "mailto:" BTS_MAIL
#define BTS_DONATE_URL "https://ko-fi.com/vagappc"

static const struct {
    const char *nick;
    long reason;
} thanks[] = {
    { "ldg72", MSG_THANKS_LDG72 },
    { "Flash", MSG_THANKS_FLASH },
    { "Kaffeine", MSG_THANKS_KAFFEINE },
    { "ACube", MSG_THANKS_ACUBE },
    { "AlfredONE", MSG_THANKS_ALFREDONE },
    { "emeck", MSG_THANKS_EMECK },
    { "Walkero", MSG_THANKS_WALKERO },
    { "IGP Tech Blog", MSG_THANKS_IGP },
    { "SkIzZoLfs", MSG_THANKS_SKIZZOLFS },
};

/* The programs BackToSay is built on, in the Credits window (and in the
 * ReadMe of the archive). */
static const struct {
    const char *name;
    long what;
} credits[] = {
    { "espeak-ng", MSG_CREDITS_ESPEAK },
    { "MUI", MSG_CREDITS_MUI },
    { "AHI", MSG_CREDITS_AHI },
    { "clib4 (AmigaOS 4), libnix (AmigaOS 3, MorphOS)", MSG_CREDITS_CLIB },
    { "amitools, vamos", MSG_CREDITS_VAMOS },
    { "Amiberry", MSG_CREDITS_AMIBERRY },
    { "AISS (Martin Merz), Ko-fi", MSG_CREDITS_ICONS },
};

#endif
