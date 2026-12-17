/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* From the events of espeak-ng to those of the narrator. Worker process
 * only. */
#ifndef BACKTOSAY_FOLLOW_EVENTS_H
#define BACKTOSAY_FOLLOW_EVENTS_H

#include <espeak-ng/speak_lib.h>

#include "speech_events.h"

/* Before espeak_Synth. Phonemes cost a little time: only if needed. */
void bts_want_events(int wanted);

/* For the callback of espeak_Synth: the events of one buffer. spoken is the
 * length in ms of what was said before this call of espeak_Synth. */
void bts_follow_events(struct bts_events *e, const espeak_EVENT *events,
                       long spoken);

#endif
