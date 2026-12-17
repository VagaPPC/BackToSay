/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Words, syllables and mouth shapes against the answers of narrator.device
 * 37.7, and what programs need from them: order, range, a closed mouth at the
 * end. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <espeak-ng/espeak_ng.h>
#include <espeak-ng/speak_lib.h>

#include "check.h"
#include "follow_events.h"
#include "narrator_phonemes.h"
#include "voice_params.h"

#define RECORDED TESTS_DIR "/compat/expected/narrator-37.7.txt"
#define ALL (BTS_SYNC_MOUTH | BTS_SYNC_WORD | BTS_SYNC_SYLLABLE)

static int failed, asked, rate, showing;
static struct bts_events state;
static long samples, spoken; /* in this piece; ms before it */

/* What came out of the last text. */
static char pattern[4000];
static struct bts_event last, widest;
static int count, shapes, closings;

static void fail(const char *what, const char *text)
{
    printf("%s [%.60s] FAILED\n", what, text);
    if (++failed > 20)
        exit(1);
}

static void on_event(void *user, const struct bts_event *event)
{
    const char *text = user;

    digest_number(event->time);
    digest_number(event->width << 16 | event->height << 8 | event->sync);
    if (count++ > 0 && event->time < last.time)
        fail("time goes back", text);
    if (event->sync == 0 || (event->sync & ~state.wanted))
        fail("event that nobody asked for", text);
    if (event->width < 4 || event->width > 14 || event->height > 15)
        fail("shape out of range", text);
    if (showing)
        printf("%ld:%d/%d/%d ", event->time, event->width, event->height,
               event->sync);
    if (event->sync & BTS_SYNC_MOUTH) {
        if (shapes++ > 0 && event->width == last.width &&
            event->height == last.height)
            fail("the same shape again", text);
        if (shapes > 1 && event->height == 0 && last.height > 0)
            closings++;
        if (shapes == 1 || event->height > widest.height)
            widest = *event;
    }
    if (event->sync & (BTS_SYNC_WORD | BTS_SYNC_SYLLABLE))
        if (strlen(pattern) < sizeof(pattern) - 4)
            strcat(strcat(strcat(pattern, " "),
                          event->sync & BTS_SYNC_WORD ? "W" : ""),
                   event->sync & BTS_SYNC_SYLLABLE ? "S" : "");
    last = *event;
}

static int on_audio(short *wav, int n, espeak_EVENT *events)
{
    if (wav != NULL) {
        bts_follow_events(&state, events, spoken);
        samples += n;
    }
    return 0;
}

static void speak(const char *text, int wanted)
{
    static char out[BTS_PHONEMES_MIN * 3];
    struct bts_phonemes p;

    pattern[0] = 0;
    count = shapes = closings = 0;
    spoken = 0;
    bts_events_start(&state, wanted, on_event, (void *)text);
    bts_want_events(wanted);
    bts_phonemes_start(&p, text, strlen(text));
    while (bts_phonemes_next(&p, out, sizeof(out)) == 1) {
        samples = 0;
        bts_events_sentence(&state);
        if (espeak_Synth(out, strlen(out) + 1, 0, POS_CHARACTER, 0,
                         espeakCHARS_UTF8 | espeakPHONEMES | espeakENDPAUSE,
                         NULL, NULL) != EE_OK)
            fail("cannot speak", text);
        spoken += samples * 1000 / rate;
    }
    bts_events_end(&state, spoken);
    if (count > 0 && last.time > spoken)
        fail("event after the end", text);
    if ((wanted & BTS_SYNC_MOUTH) && (last.width != 10 || last.height != 0))
        fail("the mouth stays open", text);
}

static void replay(void)
{
    static char line[4000];
    FILE *f = fopen(RECORDED, "r");

    while (f && fgets(line, sizeof(line), f)) {
        char *text = strchr(line, '[') + 1, *end = strstr(line, "]:");
        int width, height;

        if (strncmp(line, "events [", 8) == 0 && end != NULL) {
            char *expected = end + 2;
            expected[strcspn(expected, "\n")] = 0;
            *end = 0;
            speak(text, BTS_SYNC_WORD | BTS_SYNC_SYLLABLE);
            if (strcmp(pattern, expected) != 0) {
                printf("[%s] gives%s, the original%s\n", text, pattern,
                       expected);
                failed++;
            }
            speak(text, ALL);
            if (strcmp(pattern, expected) != 0)
                fail("mouths change the words", text);
            asked++;
        } else if (strncmp(line, "mouth [", 7) == 0 && end != NULL &&
                   sscanf(end, "]: %d/%d", &width, &height) == 2) {
            *end = 0;
            speak(text, BTS_SYNC_MOUTH);
            /* the shapes are ours: they must only look like the same sound */
            if (abs(widest.width - width) > 2 ||
                abs(widest.height - height) > 4) {
                printf("[%s] opens %d/%d, the original %d/%d\n", text,
                       widest.width, widest.height, width, height);
                failed++;
            }
            asked++;
        }
    }
    if (f)
        fclose(f);
    if (asked < 50)
        fail("too few answers in", RECORDED);
}

/* Closed lips between two open vowels, at every speed. */
static void lips(void)
{
    static const int rates[] = { 80, 140, 300, 450 };
    unsigned i;

    for (i = 0; i < sizeof(rates) / sizeof(rates[0]); i++) {
        espeak_SetParameter(espeakRATE, rates[i], 0);
        speak("AA4PAA4MAA4BAA4.", ALL);
        if (strcmp(pattern, " WS S S S") != 0)
            fail("syllables", pattern);
        /* open, closed, open, closed, open, closed, open, closed */
        if (closings < 4)
            fail("the lips do not close", "AA4PAA4MAA4BAA4.");
    }
    espeak_SetParameter(espeakRATE, 140, 0);
}

static void random_text(void)
{
    static const char *const part[] = { "AA", "IY4", "AX", "S", "T", "R", "M",
        "UL", "/H", "DH", "Q", "QX", " ", " ", ", ", ". ", "? ", "-", "(",
        "#" };
    char text[1000];
    int i, n;

    for (i = 0; i < 150; i++) {
        text[0] = 0;
        for (n = pick(150); n > 0; n--)
            strcat(text, part[pick(sizeof(part) / sizeof(part[0]))]);
        speak(text, 1 + pick(ALL));
    }
}

int main(int argc, char **argv)
{
    rate = espeak_Initialize(AUDIO_OUTPUT_SYNCHRONOUS, 0, DATA_DIR,
                             espeakINITIALIZE_DONT_EXIT);
    if (rate <= 0 || !bts_load_voice(BTS_VOICE_MALE)) {
        printf("cannot load the voice\n");
        return 1;
    }
    espeak_SetSynthCallback(on_audio);
    if (argc > 1) {
        showing = 1;
        speak(argv[1], ALL);
        printf("%s: %d events, %d shapes in %ld ms\n", pattern, count, shapes,
               spoken);
        return 0;
    }
    replay();
    lips();
    random_text();
    speak("AA4 IY4", 0);
    if (count != 0)
        fail("events without asking", "AA4 IY4");
    espeak_Terminate();
    printf("speech events: %d questions, digest %08lx, %s\n", asked, digest,
           failed ? "FAILED" : "passed");
    return failed != 0;
}
