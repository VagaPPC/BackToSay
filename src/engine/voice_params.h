/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Gives the speech parameters of a request to espeak-ng. Worker process only:
 * espeak-ng and this file keep their state in globals. */
#ifndef BACKTOSAY_VOICE_PARAMS_H
#define BACKTOSAY_VOICE_PARAMS_H

#include "narrator_params.h"

/* For the English of the narrator: data/voices. */
#define BTS_VOICE_MALE "gmw/en+bts-male"
#define BTS_VOICE_FEMALE "gmw/en+bts-female"

/* Loads a voice, by path such as "gmw/en". 0: not found. */
int bts_load_voice(const char *name);

/* Sets speed, pitch and volume on the loaded voice, for the next text. The
 * voice file is not read again. */
void bts_apply_voice(const struct bts_voice *params);

#endif
