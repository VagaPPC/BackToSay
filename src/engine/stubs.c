/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The run time only needs these functions of the espeak-ng dictionary
 * compiler for debug traces and for an API we do not offer. Stubs keep the
 * compiler out of the programs we measure and ship. */
#include <stdio.h>
#include <espeak-ng/espeak_ng.h>

#include "compiledict.h"

char *DecodeRule(const char *group_chars, int group_length, char *rule,
                 int control, char *output)
{
    (void)group_chars;
    (void)group_length;
    (void)rule;
    (void)control;
    output[0] = 0;
    return output;
}

void print_dictionary_flags(unsigned int *flags, char *buf, int buf_len)
{
    (void)flags;
    if (buf_len > 0)
        buf[0] = 0;
}

espeak_ng_STATUS espeak_ng_CompileDictionary(const char *dsource,
                                             const char *dict_name, FILE *log,
                                             int flags,
                                             espeak_ng_ERROR_CONTEXT *context)
{
    (void)dsource;
    (void)dict_name;
    (void)log;
    (void)flags;
    (void)context;
    return ENS_NOT_SUPPORTED;
}
