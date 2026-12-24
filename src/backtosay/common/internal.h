/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Shared by the parts of backtosay.library.
 *
 * Two sides. The callers' side (queue.c) runs in the programs that use the
 * device, at any time: it only moves requests between the lists of the base,
 * inside Forbid(). The worker's side (speak.c, play.c, events.c) is one process: only
 * there espeak-ng, the small C library and global variables may be used. */
#ifndef BACKTOSAY_INTERNAL_H
#define BACKTOSAY_INTERNAL_H

#include <devices/narrator.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <exec/libraries.h>
#include <exec/lists.h>
#include <exec/semaphores.h>

#include <stddef.h>

/* AmigaOS 3 may play through audio.device too (NAR-090, os3/paula.c). */
#if !defined(__amigaos4__) && !defined(__MORPHOS__)
#define BTS_PAULA
#endif

#include "backtosay.h"

#include "effects.h"
#include "narrator_params.h"
#include "narrator_phonemes.h"
#include "speech_events.h"
#include "text_pieces.h"

enum { BTS_IDLE, BTS_STARTING, BTS_READY };

/* What the callers' side tells the debug log: it cannot write there itself,
 * only the worker may use dos.library and the C library. */
enum { NOTE_OPEN, NOTE_CLOSE, NOTE_COMMAND, NOTE_ABORT, NOTE_READ, NOTE_SAY,
       NOTE_SAY_TEXT };
#define BTS_NOTES 16
struct bts_note {
    UBYTE kind;
    UBYTE pad;
    UWORD command;
    LONG error;
    APTR unit;
    char task[24]; /* who called */
    char text[80]; /* NOTE_SAY: a line of Say */
};

struct bts_base {
    struct Library lib;
    UWORD pad;
    ULONG holes;  /* struct bts_counters */
    BPTR segment;
    UBYTE *data; /* the initialised data as it was on disk */

    struct SignalSemaphore starting; /* starting or ending the worker */
    struct Process *worker;
    struct Task *starter;
    LONG start_error;
    volatile int state;

    /* Protected by Forbid(). */
    struct MinList writes; /* requests that the worker has not seen */
    struct MinList jobs;   /* those it is working on; only it removes them */
    struct MinList reads;
    struct MinList translations;
    volatile int stopped;  /* CMD_STOP */

    /* The debug log: log_on is set by the worker. The notes are protected
     * by Forbid(); the worker takes them. */
    volatile int log_on;
    volatile int reload; /* the preferences wrote new settings */
    /* BTS_LVO_SPEED: written by the worker only, read by anyone; one
     * aligned long, so no lock */
    volatile LONG speed;
    struct bts_note notes[BTS_NOTES];
    UWORD note_in, note_out;
    ULONG notes_lost;
};

/* Priorities of the worker: above the programs while it waits or has little
 * sound ready, the same as them while it makes sound well ahead. */
#define BTS_HIGH 10
#define BTS_LOW 0

_Static_assert(offsetof(struct bts_base, holes) ==
               offsetof(struct bts_counters, holes), "see backtosay.h");

/* Signals of the worker. Fixed, so they are valid before it runs. */
#define BTS_WAKE SIGBREAKF_CTRL_F /* the lists or stopped have changed */
#define BTS_QUIT SIGBREAKF_CTRL_C /* free the memory, if nobody uses us */

/* A write that the worker speaks, or prepares while another speaks. */
struct job {
    struct MinNode node;
    struct narrator_rb *io;
    ULONG number;         /* for the debug log */
    ULONG started;        /* play_ticks() when it was taken */
    volatile int aborted; /* set by the callers' side */
    int made;             /* all its sound is in the chunks */
    int chunks;           /* still to be heard */
    LONG error, actual;   /* for the reply */
    int text;             /* 1: unit 1, or the text kept by Translate() */
    struct bts_phonemes phonemes;
    struct bts_text reader;  /* of the run of text being spoken */
    /* Text: runs of one language between in-text commands (accents.h). */
    struct bts_request request; /* to choose the voice of each run */
    const char *source;
    long source_length;
    long at;                    /* where the next run starts */
    struct bts_accent_state accent;
    int fallback;               /* the language of BTS_ACCENT_DEFAULT */
    int effect;                 /* chosen by a command, or BTS_EFFECT_OWN */
    int sex;                    /* chosen by a command, or BTS_SEX_OWN */
    long run_start;             /* of the run of phonemes being read */
    char *own;                  /* the copy of a text kept, or NULL */
    int utf8;                   /* 1: the text is in UTF-8 (U1-009) */
    int kept;                   /* 1: the text of a Translate() */
    struct bts_voice voice;
    long samples; /* made */
    long heard;   /* up to the last chunk that AHI gave back; -1: nothing */

    /* For the reads. */
    int wanted;             /* BTS_SYNC_ bits */
    struct bts_events events;
    struct MinList blocks;  /* events still to come */
    /* The present ones, protected by Forbid(). */
    UBYTE shape;            /* width * 16 + height; 0: not speaking yet */
    UBYTE sync;             /* a word or a syllable that no read has seen */
    long sync_at;
};

/* A call of Translate(), on the stack of its caller, who waits for it; or,
 * with check 0 or more, the question whether that language is installed. */
struct translation {
    struct MinNode node;
    struct Task *caller;
    const char *in;
    long length;
    char *out;
    long room;
    struct bts_accent_state *accent; /* NULL: the preferences */
    int check;
    LONG result;
    volatile int done;
};

#define FIRST(list) ((void *)((struct MinList *)(list))->mlh_Head)
#define NEXT(node) ((void *)((struct Node *)(node))->ln_Succ)
#define IS_NODE(node) (((struct Node *)(node))->ln_Succ != NULL)

static inline void new_list(struct MinList *list)
{
    list->mlh_Head = (struct MinNode *)&list->mlh_Tail;
    list->mlh_Tail = NULL;
    list->mlh_TailPred = (struct MinNode *)&list->mlh_Head;
}

/* library.c: for the whole library; the worker sets nothing there */
extern struct bts_base *bts;
void bts_reset_data(struct bts_base *base);

/* queue.c */
void bts_note(struct bts_base *base, int kind, UWORD command, LONG error,
              APTR unit, const char *text); /* in Forbid() */
LONG bts_attach(struct bts_base *base);
void bts_begin(struct bts_base *base, struct IOStdReq *io);
LONG bts_abort(struct bts_base *base, struct IOStdReq *io);
/* check: -1 to translate, or the language to ask about. */
LONG bts_translate_call(struct bts_base *base, const char *in, LONG length,
                        char *out, LONG room, struct bts_accent_state *accent,
                        int check);
void bts_reply(struct IOStdReq *io, LONG error);
void bts_answer_reads(struct bts_base *base);
void bts_give_event(struct bts_base *base);

/* speak.c */
void bts_worker(void);

/* settings.c: the preferences, read again when they may have changed */
#include "prefs.h"
extern struct bts_prefs prefs;
extern int system_language; /* of the Locale, -1 if none of ours */
extern int languages_stale; /* 1: which languages are installed is asked
                             * again (speak.c) */
void settings_start(void);
void settings_check(void); /* also the debug log's */

/* log.c: the debug log, on the worker's side */
extern int log_enabled, log_text;
void log_start(void);
void log_check(int now); /* now: read its settings again at once */
void log_flush(void);   /* writes the file: only when it may take time */
void log_end(void);
void log_line(const char *format, ...) __attribute__((format(printf, 1, 2)));
#define LOG(...) do { if (log_enabled) log_line(__VA_ARGS__); } while (0)
const char *log_task_of(const struct IOStdReq *io);

/* events.c */
void events_start(struct job *job);
void events_free(struct job *job);
long events_heard(struct job *job, long heard);

/* play.c: sound, in chunks, from memory to ahi.device */
int play_start(void);        /* once. 0: no timer or no memory */
void play_end(void);
/* 0, or the error of the write: ND_NoAudLib (no ahi.device), and with
 * audio.device ND_CantAlloc or ND_NoMem. The unit and output of the prefs;
 * masks, count and priority of the first request, for audio.device. */
LONG play_open(int unit, int output, const UBYTE *masks, int count,
               int priority);
void play_close(void);       /* nothing may be playing */
ULONG play_signal(void);     /* when to call play_pump() and play_tell() */
/* Returns how many samples it took: fewer when memory is short. */
int play_add(struct job *job, const unsigned char *samples, int count);
void play_flush(void);       /* what was added is a whole piece */
void play_pump(int making);  /* 1: more sound is on its way */
void play_tell(void);        /* events of what is heard now, and an alarm */
void play_drop(struct job *job);
long play_ahead(void);       /* samples not heard yet */
void play_need(long samples); /* ready before the sound starts */
ULONG play_ticks(void);      /* E-clock */
long play_ms(ULONG ticks);   /* of a difference of play_ticks() */
int play_busy(void);
/* The filter of an effect for the samples added from now; NULL: none. */
void play_effect(const struct bts_effect *effect);

#endif
