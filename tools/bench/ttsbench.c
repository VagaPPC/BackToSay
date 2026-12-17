/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* ttsbench - Phase 0 measuring program, run from the Shell.
 *
 * Speaks a text file with espeak-ng into memory and prints one CSV line per
 * run. The same source runs on Linux, where it checks phonemes and audio
 * length against the 68k builds. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <espeak-ng/espeak_ng.h>
#include <espeak-ng/speak_lib.h>

#ifdef AMIGA
#include <devices/timer.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <exec/tasks.h>
#include <proto/exec.h>
#include <proto/timer.h>

/* espeak-ng needs about 50 KB in one call chain. Read by swapstack.o, which
 * must be linked in: without it the 4 KB of the Shell overflow. */
unsigned long __stack = 128 * 1024;
#define STACK_MIN (100 * 1024)

struct Device *TimerBase;
static struct timerequest timer_req;
static int timer_open;
#else
#include <time.h>
#endif

#define STACK_PAINT 0xA5
#define STACK_MARGIN 1024 /* left alone below the current stack pointer */

static struct {
    unsigned long samples;
    unsigned long first_us; /* time of the first audio buffer */
    int have_first;
    unsigned long free_min;
    short *store; /* NULL while measuring */
    unsigned long store_max;
} run;

static unsigned long start_us;

/* Microseconds from an arbitrary start; wraps after 71 minutes. */
static unsigned long now_us(void)
{
#ifdef AMIGA
    struct EClockVal ev;
    ULONG freq = ReadEClock(&ev);
    /* ticks * 1000000 / freq, with 64 bits because ticks grow quickly */
    unsigned long long t = ((unsigned long long)ev.ev_hi << 32) | ev.ev_lo;
    return (unsigned long)(t * 1000000ULL / freq);
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned long)((unsigned long long)ts.tv_sec * 1000000ULL +
                           ts.tv_nsec / 1000) & 0xffffffffUL;
#endif
}

static unsigned long elapsed_us(unsigned long from)
{
    return (now_us() - from) & 0xffffffffUL;
}

static unsigned long free_mem(void)
{
#ifdef AMIGA
    return AvailMem(MEMF_ANY);
#else
    return 0;
#endif
}

static void note_mem(void)
{
    unsigned long f = free_mem();
    if (f < run.free_min)
        run.free_min = f;
}

#ifdef AMIGA
/* Fill the unused part of the stack, to find later how deep it was used. */
static void stack_paint(void)
{
    struct Task *me = FindTask(NULL);
    unsigned char here;
    unsigned char *p = (unsigned char *)me->tc_SPLower;
    unsigned char *end = &here - STACK_MARGIN;

    if (p == NULL || end <= p || &here > (unsigned char *)me->tc_SPUpper)
        return;
    while (p < end)
        *p++ = STACK_PAINT;
}

static unsigned long stack_used(void)
{
    struct Task *me = FindTask(NULL);
    unsigned char here;
    unsigned char *p = (unsigned char *)me->tc_SPLower;
    unsigned char *top = (unsigned char *)me->tc_SPUpper;

    if (p == NULL || &here < p || &here > top)
        return 0;
    while (p < top && *p == STACK_PAINT)
        p++;
    return (unsigned long)(top - p);
}
#else
static void stack_paint(void) {}
static unsigned long stack_used(void) { return 0; }
#endif

static int on_audio(short *wav, int n, espeak_EVENT *events)
{
    (void)events;
    if (wav == NULL || n <= 0)
        return 0;
    if (!run.have_first) {
        run.first_us = elapsed_us(start_us);
        run.have_first = 1;
    }
    if (run.store != NULL && run.samples + n <= run.store_max)
        memcpy(run.store + run.samples, wav, n * sizeof(short));
    run.samples += n;
    note_mem();
    return 0;
}

static char *read_text(const char *name, size_t *size)
{
    FILE *f = fopen(name, "rb");
    char *buf = NULL;
    long len;

    if (f == NULL)
        return NULL;
    if (fseek(f, 0, SEEK_END) == 0 && (len = ftell(f)) >= 0 &&
        fseek(f, 0, SEEK_SET) == 0 && (buf = malloc(len + 1)) != NULL) {
        if (fread(buf, 1, len, f) == (size_t)len) {
            buf[len] = 0;
            *size = (size_t)len + 1;
        } else {
            free(buf);
            buf = NULL;
        }
    }
    fclose(f);
    return buf;
}

static void put_le(FILE *f, unsigned long v, int bytes)
{
    while (bytes-- > 0) {
        fputc((int)(v & 0xff), f);
        v >>= 8;
    }
}

static int write_wav(const char *name, const short *s, unsigned long n, int rate)
{
    int bad;
    FILE *f = fopen(name, "wb");

    if (f == NULL)
        return 0;
    fputs("RIFF", f);
    put_le(f, 36 + n * 2, 4);
    fputs("WAVEfmt ", f);
    put_le(f, 16, 4);
    put_le(f, 1, 2);
    put_le(f, 1, 2);
    put_le(f, rate, 4);
    put_le(f, (unsigned long)rate * 2, 4);
    put_le(f, 2, 2);
    put_le(f, 16, 2);
    fputs("data", f);
    put_le(f, n * 2, 4);
    /* espeak-ng stores samples low byte first on every CPU, as WAV does */
    bad = fwrite(s, 2, n, f) != n || ferror(f);
    return fclose(f) == 0 && !bad;
}

static int speak(const char *text, size_t size)
{
    run.samples = 0;
    run.have_first = 0;
    run.first_us = 0;
    /* breath noise is seeded from the clock: make every run the same */
    espeak_ng_SetRandSeed(1);
    start_us = now_us();
    return espeak_Synth(text, size, 0, POS_CHARACTER, 0, espeakCHARS_UTF8,
                        NULL, NULL) == EE_OK;
}

static void print_phonemes(const char *text)
{
    const void *p = text;

    while (p != NULL) {
        const char *ph = espeak_TextToPhonemes(&p, espeakCHARS_UTF8, 0);
        if (ph != NULL && *ph != 0)
            printf("%s\n", ph);
    }
}

static int usage(void)
{
    fputs("ttsbench -f TEXTFILE [-d DATADIR] [-v VOICE] [-n RUNS] [-b BUFFER_MS]\n"
          "         [-l LABEL] [-w WAVFILE] [-p]\n"
          "-p prints the phonemes and does not measure.\n"
          "-w speaks once more, not measured, and saves the audio.\n"
          "Columns: label,voice,text,load_ms,voice_ms,latency_ms,total_ms,"
          "audio_ms,rtf_permille,ram_bytes,stack_bytes\n", stderr);
    return 20;
}

static int bench(int argc, char **argv)
{
    const char *file = NULL, *dir = NULL, *voice = "en", *label = "-", *wav = NULL;
    int runs = 1, buffer = 60, phonemes = 0;
    int i, rate, rc = 0;
    unsigned long t, load_us, voice_us, total_us, audio_ms, free_start;
    size_t size = 0;
    char *text;

    for (i = 1; i < argc; i++) {
        const char *a = argv[i];
        if (strcmp(a, "-p") == 0) {
            phonemes = 1;
            continue;
        }
        if (a[0] != '-' || a[1] == 0 || a[2] != 0 || i + 1 >= argc)
            return usage();
        i++;
        switch (a[1]) {
        case 'f': file = argv[i]; break;
        case 'd': dir = argv[i]; break;
        case 'v': voice = argv[i]; break;
        case 'l': label = argv[i]; break;
        case 'w': wav = argv[i]; break;
        case 'n': runs = atoi(argv[i]); break;
        case 'b': buffer = atoi(argv[i]); break;
        default: return usage();
        }
    }
    if (file == NULL || runs < 1)
        return usage();

    text = read_text(file, &size);
    if (text == NULL) {
        fprintf(stderr, "ttsbench: cannot read %s\n", file);
        return 20;
    }

    stack_paint();
    free_start = free_mem();
    run.free_min = free_start;

    t = now_us();
    rate = espeak_Initialize(AUDIO_OUTPUT_SYNCHRONOUS, buffer, dir,
                             espeakINITIALIZE_DONT_EXIT);
    load_us = elapsed_us(t);
    if (rate <= 0) {
        fprintf(stderr, "ttsbench: cannot load the voice data\n");
        free(text);
        return 20;
    }
    espeak_SetSynthCallback(on_audio);

    t = now_us();
    if (espeak_SetVoiceByName(voice) != EE_OK) {
        fprintf(stderr, "ttsbench: cannot load voice %s\n", voice);
        rc = 20;
    }
    voice_us = elapsed_us(t);
    note_mem();

    if (rc == 0 && phonemes) {
        print_phonemes(text);
    } else if (rc == 0) {
        for (i = 0; i < runs && rc == 0; i++) {
            if (!speak(text, size)) {
                rc = 20;
                break;
            }
            total_us = elapsed_us(start_us);
            audio_ms = (unsigned long)((unsigned long long)run.samples * 1000 / rate);
            printf("%s,%s,%s,%lu,%lu,%lu,%lu,%lu,%lu,%lu,%lu\n", label, voice,
                   file, load_us / 1000, voice_us / 1000, run.first_us / 1000,
                   total_us / 1000, audio_ms,
                   audio_ms ? total_us / audio_ms : 0UL,
                   free_start - run.free_min, stack_used());
        }
        if (rc == 0 && wav != NULL) {
            /* the length is known now: one allocation, outside the timing */
            run.store_max = run.samples + rate;
            run.store = malloc(run.store_max * sizeof(short));
            if (run.store == NULL || !speak(text, size) ||
                run.samples > run.store_max ||
                !write_wav(wav, run.store, run.samples, rate)) {
                fprintf(stderr, "ttsbench: cannot write %s\n", wav);
                rc = 10;
            }
            free(run.store);
            run.store = NULL;
        }
    }

    espeak_Terminate();
    free(text);
    return rc;
}

int main(int argc, char **argv)
{
    int rc;

#ifdef AMIGA
    struct Task *me = FindTask(NULL);

    if ((ULONG)me->tc_SPUpper - (ULONG)me->tc_SPLower < STACK_MIN) {
        fputs("ttsbench: the stack is too small\n", stderr);
        return 20;
    }
    if (OpenDevice((CONST_STRPTR)TIMERNAME, UNIT_MICROHZ,
                   (struct IORequest *)&timer_req, 0) != 0) {
        fputs("ttsbench: cannot open timer.device\n", stderr);
        return 20;
    }
    timer_open = 1;
    TimerBase = timer_req.tr_node.io_Device;
#endif
    rc = bench(argc, argv);
#ifdef AMIGA
    if (timer_open)
        CloseDevice((struct IORequest *)&timer_req);
#endif
    return rc;
}
