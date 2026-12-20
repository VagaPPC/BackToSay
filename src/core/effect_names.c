/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The names of the effects alone, for the programs that only read them
 * (translator.library, SPEAK:, Say): the table of effects.c is larger. */
#include "effects.h"

#include <stddef.h>

const char *const bts_effect_names[BTS_EFFECTS] = {
    "none", "robot", "retro", "alien", "elvish", "warrior", "grave",
    "monday", "rockstar", "child",
};

static int lower(int c)
{
    return c >= 'A' && c <= 'Z' ? c - 'A' + 'a' : c;
}

int bts_effect_of_name(const char *name)
{
    int i;

    if (name == NULL)
        return -1;
    for (i = 0; i < BTS_EFFECTS; i++) {
        const char *a = name, *b = bts_effect_names[i];

        while (*a != 0 && lower(*a) == *b) {
            a++;
            b++;
        }
        if (*a == 0 && *b == 0)
            return i;
    }
    return -1;
}

int bts_effect_find(const char *name)
{
    const int i = bts_effect_of_name(name);

    return i >= 0 ? i : BTS_EFFECT_NONE;
}
