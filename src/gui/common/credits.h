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

/* "Nick (Name Surname)": the owner gives the name before the beta */
#define BTS_AUTHOR "vagappc"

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
};

#endif
