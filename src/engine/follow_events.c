/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include "follow_events.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <wctype.h>
#include <espeak-ng/espeak_ng.h>

#include "phoneme.h"
#include "voice.h"
#include "synthesize.h"
#include "translate.h"

void bts_want_events(int wanted)
{
    option_phoneme_events = wanted ? espeakINITIALIZE_PHONEME_EVENTS : 0;
}

void bts_follow_events(struct bts_events *e, const espeak_EVENT *events,
                       long spoken)
{
    for (; events->type != espeakEVENT_LIST_TERMINATED; events++) {
        long time = spoken + events->audio_position;
        if (events->type == espeakEVENT_WORD) {
            bts_events_word(e);
        } else if (events->type == espeakEVENT_PHONEME) {
            char name[sizeof(events->id.string) + 1];
            /* a name of 8 characters has no final 0 */
            memcpy(name, events->id.string, sizeof(events->id.string));
            name[sizeof(events->id.string)] = 0;
            bts_events_phoneme(e, time, name);
        }
    }
}
