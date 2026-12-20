/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 *
 * default_prefs: writes BackToSay.prefs with the default values, for the
 * installer, so that without MUI there is a file to change by hand.
 * Built and run on Linux at "make dist" with the same code the library
 * reads the file with, so the two never disagree.
 */
#include <stdio.h>

#include "../../src/core/prefs.h"

int main(void)
{
    static char text[4096];
    struct bts_prefs p;
    int length;

    bts_prefs_defaults(&p);
    length = bts_prefs_format(&p, text, (int)sizeof(text));
    if (length <= 0 || length >= (int)sizeof(text) - 1)
        return 1;
    return fwrite(text, 1, (size_t)length, stdout) == (size_t)length ? 0 : 1;
}
