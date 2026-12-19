/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Who is named in the About window. The reasons are strings of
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
    { "espeak-ng", MSG_THANKS_ESPEAK },
    { "MUI", MSG_THANKS_MUI },
    { "AHI", MSG_THANKS_AHI },
    { "amitools, vamos", MSG_THANKS_VAMOS },
    { "Amiberry", MSG_THANKS_AMIBERRY },
};

#endif
