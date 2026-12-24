/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The worker: the one process that calls espeak-ng. It prepares the writes in
 * their order, up to a few seconds ahead of the sound, and answers each when
 * its last sample was heard (NAR-010). */
#include <exec/errors.h>
#include <exec/memory.h>
#include <proto/dos.h>
#include <proto/exec.h>

#include <stdlib.h>
#include <string.h>

#include <devices/narrator_bts.h>
#include <espeak-ng/espeak_ng.h>
#include <espeak-ng/speak_lib.h>
#include <stdio.h>

#include "bts_libc.h"
#include "charsets.h"
#include "debug_log.h"
#include "detect.h"
#include "follow_events.h"
#include "internal.h"
#include "languages.h"
#include "translate_text.h"
#include "voice_params.h"

#define DATA "LIBS:BackToSay"
/* How often on_audio() is called, so how soon we hear of AbortIO (NAR-022).
 * Below 60 ms only with our espeak-ng; it costs 0.06% more cycles. */
#define BUFFER_MS 20
#define AHEAD (3 * 22050L)    /* no new piece while there is so much sound */
#define PIECE 800             /* the text of a piece, for espeak-ng */

static struct job *making; /* during espeak_Synth() */
static long spoken;        /* ms of its sound before this espeak_Synth() */

/* How fast this computer is, measured: ms to make 1024 ms of sound, and the
 * time before the first sound of a piece. Slow until measured. */
#define UNKNOWN (-1)
#define SURE 50          /* ms more than the longest wait seen, at least */
#define HOLE 100         /* ms more for every hole in the sound, up to MOST */
#define LOWEST 100       /* ms ready before the sound starts, at least */
#define MOST 1000        /* ms of the longest wait that counts */
#define KNOWN 1000       /* ms of sound measured before we trust the cost: the
                          * silence at the start is made almost for free */
static long cost = UNKNOWN, burst, sure = SURE, measured;
/* The same for the plain voice, without the heavy halves of an effect, and
 * how much they cost now in percent (effects.h, NAR-088). */
static long plain_cost = UNKNOWN;
static int heavy_percent = 100;
static ULONG holes_seen;
static ULONG since;      /* the last call of on_audio, or the piece started */
static int first_call;   /* of this piece */
#define LOW_WATER (22050L * 3 / 4)
#define HIGH_WATER (22050L * 3 / 2)

static void learn(int count)
{
    const ULONG t = play_ticks();
    const long ms = play_ms(t - since), sound_ms = (long)count * 20 / 441;
    long need;

    since = t;
    if (first_call) {
        /* The longest wait counts at once and is forgotten in about eight
         * sentences: a disk or a busy program weighs little and not long. */
        const long wait = ms < MOST ? ms : MOST;
        burst = wait > burst ? wait : burst - burst / 4 + wait / 4;
        sure -= (sure - SURE) / 32; /* a hole is worse than a late start */
        first_call = 0;
    } else if (sound_ms > 10 && ms < 10000) {
        const long now_cost = ms * 1024 / sound_ms;
        measured += measured < KNOWN ? sound_ms : 0;
        const long now_plain = now_cost * 100 / heavy_percent;

        cost = cost == UNKNOWN ? now_cost
               : now_cost > cost ? (cost + now_cost) / 2
                                 : cost - cost / 4 + now_cost / 4;
        plain_cost = plain_cost == UNKNOWN ? now_plain
                     : now_plain > plain_cost
                         ? (plain_cost + now_plain) / 2
                         : plain_cost - plain_cost / 4 + now_plain / 4;
        bts->speed = measured >= KNOWN ? plain_cost : -1;
    }
    if (bts->holes != holes_seen) { /* we were wrong: more margin */
        holes_seen = bts->holes;
        sure = sure + HOLE < MOST ? sure + HOLE : MOST;
    }
    if (cost == UNKNOWN || measured < KNOWN || cost > 1024 * 95 / 100)
        need = 2 * 5120; /* it cannot keep up: two chunks, as always */
    else
        need = (burst + sure > LOWEST ? burst + sure : LOWEST) * 441 / 20;
    play_need(need);
}

/* The programs have the processor when we are well ahead. */
static void priority(int waiting)
{
    struct Task *me = FindTask(NULL);
    int want = me->tc_Node.ln_Pri;

    if (waiting || play_ahead() < LOW_WATER)
        want = BTS_HIGH;
    else if (play_ahead() >= HIGH_WATER)
        want = BTS_LOW;
    if (want != me->tc_Node.ln_Pri)
        SetTaskPri(me, want);
}

static void finish_jobs(void);
static ULONG jobs_taken;

/* What the worker learnt of this computer, when it changes. */
static void log_speed(void)
{
    static long logged_cost = UNKNOWN - 1;
    static ULONG logged_holes;

    if (!log_enabled || (cost == logged_cost && bts->holes == logged_holes))
        return;
    if (cost != UNKNOWN && logged_cost != UNKNOWN - 1 &&
        bts->holes == logged_holes && cost > logged_cost - logged_cost / 10 &&
        cost < logged_cost + logged_cost / 10)
        return; /* about the same */
    logged_cost = cost;
    logged_holes = bts->holes;
    LOG("speed: %ld ms to make 1024 ms of sound%s, longest wait %ld ms, "
        "margin %ld ms, holes %lu", cost, cost == UNKNOWN ? " (unknown)" : "",
        burst, sure, (unsigned long)bts->holes);
}

/* What cannot wait until the next piece is made. */
static void attend(int more)
{
    play_pump(more);
    finish_jobs();
    play_tell();
}

static long ms(long samples)
{
    return samples / 441 * 20 + samples % 441 * 20 / 441;
}

static int on_audio(short *samples, int count, espeak_EVENT *events)
{
    if (samples != NULL)
        learn(count);
    if (samples != NULL && making->wanted)
        bts_follow_events(&making->events, events, spoken);
    while (samples != NULL && count > 0 && !making->aborted) {
        const int n = play_add(making, (const unsigned char *)samples, count);

        samples += n;
        count -= n;
        if (count == 0)
            break;
        /* No memory. Sound gives some back when it has been heard. */
        attend(0);
        if (!play_busy() && !bts->stopped) {
            making->error = ND_NoMem;
            return 1;
        }
        priority(1);
        Wait(play_signal() | BTS_WAKE);
        since = play_ticks(); /* the time asleep is not making */
    }
    if (samples != NULL && making->wanted) /* no sound changes before here */
        bts_events_until(&making->events, ms(making->samples) - 1);
    attend(1);
    priority(0);
    return making->aborted;
}

static unsigned installed(void);

/* The language of a write: English for phonemes; for text the one it
 * names, or that of the voice of the preferences (U1-003, U1-004). */
static int language_of(const struct job *job)
{
    const struct narrator_rb *io = job->io;
    const struct bts_narrator_rb *ext = (const struct bts_narrator_rb *)io;
    char code[BTS_LANGUAGE_ROOM];
    int language;

    if (!job->text || job->kept) /* a text kept has its own (TRN-019) */
        return BTS_ENGLISH;
    if (!(io->flags & NDF_BTSIORB) ||
        io->message.io_Message.mn_Length < sizeof(*ext) ||
        ext->language[0] == 0) {
        if (prefs.detect) { /* U1-010 */
            language = bts_detect_language(
                job->source, job->source_length,
                job->utf8 ? BTS_CHARSET_UTF8 : BTS_CHARSET_LANGUAGE,
                installed());
            if (language >= 0) {
                LOG("write %lu: the text is in %s", (unsigned long)job->number,
                    bts_languages[language].code);
                return language;
            }
        }
        return bts_prefs_language(prefs.voice, system_language);
    }
    memcpy(code, ext->language, sizeof(code));
    code[sizeof(code) - 1] = 0;
    language = bts_language_find(code);
    if (language < 0) {
        LOG("write %lu: language \"%s\" unknown, English",
            (unsigned long)job->number, code);
        return BTS_ENGLISH;
    }
    return language;
}

/* The fields of the request: an old one is shorter than the structure. */
static LONG read_request(struct job *job)
{
    const struct narrator_rb *io = job->io;
    struct bts_request r;
    LONG error;

    memset(&r, 0, sizeof(r));
    r.rate = io->rate;
    r.pitch = io->pitch;
    r.mode = io->mode;
    r.sex = io->sex;
    r.volume = io->volume;
    r.sampfreq = io->sampfreq;
    r.nm_masks = io->nm_masks;
    r.new_fields = (io->flags & NDF_NEWIORB) != 0;
    if (r.new_fields) {
        r.centralize = io->centralize;
        r.centphon = io->centphon;
        r.enthusiasm = io->F0enthusiasm;
        r.perturb = io->F0perturb;
        r.formant[0] = io->F1adj;
        r.formant[1] = io->F2adj;
        r.formant[2] = io->F3adj;
        r.amplitude[0] = io->A1adj;
        r.amplitude[1] = io->A2adj;
        r.amplitude[2] = io->A3adj;
        r.voicing = io->AVbias;
        r.frication = io->AFbias;
    }
    error = bts_check_request(&r);
    job->request = r;
    if (error == 0) /* NAR-075, NAR-087 */
        bts_prefs_convert(&prefs, &r, language_of(job), system_language,
                          &job->voice);
    if (log_enabled) {
        char fields[300];

        bts_log_request(fields, sizeof(fields), &r);
        LOG("write %lu: %s mouths %d flags %02x%s%s%s",
            (unsigned long)job->number, fields, io->mouths, io->flags,
            io->message.io_Message.mn_Length < sizeof(*io) ? " old size" : "",
            job->text ? ", text in " : "",
            job->text ? bts_languages[job->voice.language].code : "");
        if (error != 0)
            LOG("write %lu refused: %ld %s", (unsigned long)job->number,
                (long)error, bts_log_error(error));
    }
    return error;
}

/* Up to the first 0 byte, at most length bytes. */
static long text_length(const char *text, long length)
{
    const char *end = memchr(text, 0, (size_t)length);

    return end != NULL ? end - text : length;
}

/* The text of the last translations that are not all English, so that
 * unit 0 speaks it with the voice of its language when exactly those
 * phonemes come back (TRN-019). Worker memory: gone with the worker. */
#define KEPT 4
#define KEPT_TEXT 4096
static struct kept {
    char *phonemes; /* NULL: free */
    long phonemes_length;
    char *text;
    long text_length;
    struct bts_accent_state start;
    int fallback;
} kept[KEPT];
static int kept_next;

static void keep_text(const char *phonemes, const char *text, long length,
                      const struct bts_accent_state *start, int fallback)
{
    struct kept *k = &kept[kept_next];
    const long n = (long)strlen(phonemes);

    if (length > KEPT_TEXT || n == 0)
        return;
    free(k->phonemes);
    free(k->text);
    k->phonemes = malloc(n + 1);
    k->text = malloc(length + 1);
    if (k->phonemes == NULL || k->text == NULL) {
        free(k->phonemes);
        free(k->text);
        k->phonemes = k->text = NULL;
        return;
    }
    memcpy(k->phonemes, phonemes, n + 1);
    k->phonemes_length = n;
    memcpy(k->text, text, length);
    k->text[length] = 0;
    k->text_length = length;
    k->start = *start;
    k->fallback = fallback;
    kept_next = (kept_next + 1) % KEPT;
}

/* A write of phonemes that Translate() made from a text it kept: the write
 * becomes that text. The newest first, if two are the same. */
static void kept_text(struct job *job, const char *data, long length)
{
    const long n = data != NULL ? text_length(data, length) : 0;
    int i;

    for (i = 1; i <= KEPT; i++) {
        const struct kept *k = &kept[(kept_next + KEPT - i) % KEPT];

        if (k->phonemes == NULL || k->phonemes_length != n ||
            memcmp(k->phonemes, data, n) != 0)
            continue;
        job->own = malloc(k->text_length + 1);
        if (job->own == NULL) /* then the phonemes */
            return;
        memcpy(job->own, k->text, k->text_length + 1);
        job->source = job->own;
        job->source_length = k->text_length;
        job->accent = k->start;
        job->fallback = k->fallback;
        job->text = 1;
        job->kept = 1;
        LOG("write %lu: the text of a Translate()", (unsigned long)job->number);
        return;
    }
}

/* U1-009: a text in UTF-8 goes to espeak-ng as it is; in another set
 * than that of its language, it becomes UTF-8 first. */
static void in_charset(struct job *job)
{
    const struct bts_narrator_rb *ext = (const struct bts_narrator_rb *)job->io;
    ULONG charset;
    long room;

    if (!(job->io->flags & NDF_BTSIORB) ||
        job->io->message.io_Message.mn_Length < sizeof(*ext))
        return;
    charset = ext->charset;
    if (charset == BTS_CHARSET_UTF8) {
        job->utf8 = 1;
        return;
    }
    if (charset == BTS_CHARSET_LANGUAGE)
        return;
    if (charset >= BTS_CHARSETS) {
        LOG("write %lu: character set %lu unknown, that of the language",
            (unsigned long)job->number, (unsigned long)charset);
        return;
    }
    room = job->source_length * 3 + 1;
    job->own = malloc(room);
    if (job->own == NULL) { /* then as if in the set of the language */
        LOG("write %lu: no memory for its character set",
            (unsigned long)job->number);
        return;
    }
    job->source_length = bts_charset_convert((int)charset, job->source,
                                             job->source_length,
                                             BTS_CHARSET_UTF8, job->own, room);
    job->source = job->own;
    job->utf8 = 1;
}

/* For the log: the sex an in-text command chose (NAR-091). */
static const char *sex_name(int sex)
{
    return sex == BTS_SEX_OWN      ? BTS_EFFECT_OWN_NAME
           : sex == BTS_SEX_FEMALE ? BTS_SEX_FEMALE_NAME
                                   : BTS_SEX_MALE_NAME;
}

/* The next run of the text of a write, with the voice of its language.
 * 0: none is left. */
static int next_run(struct job *job)
{
    struct bts_segment run;

    if (!bts_accent_next(&job->accent, job->source, job->source_length,
                         &job->at, job->fallback, &run))
        return 0;
    bts_text_start(&job->reader, job->source + run.start,
                   run.end - run.start);
    if (run.language != job->voice.language || run.effect != job->effect ||
        run.sex != job->sex) {
        bts_prefs_convert_effect(&prefs, &job->request, run.language,
                                 system_language, run.effect, run.sex,
                                 &job->voice);
        LOG("write %lu: now in %s, effect %s, sex %s",
            (unsigned long)job->number, bts_languages[run.language].code,
            run.effect == BTS_EFFECT_OWN ? BTS_EFFECT_OWN_NAME
                                         : bts_effect_names[run.effect],
            sex_name(run.sex));
        job->effect = run.effect;
        job->sex = run.sex;
    }
    return 1;
}

/* NAR-089: the next run of the phonemes of a write, between in-text
 * commands, with the effect they chose; 0: none is left. Without a 7F the
 * whole write is one run, as it always was. */
static int next_phoneme_run(struct job *job)
{
    struct bts_segment run;

    if (!bts_accent_next(&job->accent, job->source, job->source_length,
                         &job->at, BTS_ENGLISH, &run))
        return 0;
    bts_phonemes_start(&job->phonemes, job->source + run.start,
                       run.end - run.start);
    job->run_start = run.start;
    if (run.effect != job->effect || run.sex != job->sex) {
        bts_prefs_convert_effect(&prefs, &job->request, job->voice.language,
                                 system_language, run.effect, run.sex,
                                 &job->voice);
        LOG("write %lu: effect %s, sex %s", (unsigned long)job->number,
            run.effect == BTS_EFFECT_OWN ? BTS_EFFECT_OWN_NAME
                                         : bts_effect_names[run.effect],
            sex_name(run.sex));
        job->effect = run.effect;
        job->sex = run.sex;
    }
    return 1;
}

/* 1 if a later run of the text holds more than spaces. */
static int runs_left(const struct job *job)
{
    struct bts_accent_state accent = job->accent;
    long at = job->at, i;
    struct bts_segment run;

    while (bts_accent_next(&accent, job->source, job->source_length, &at,
                           job->fallback, &run))
        for (i = run.start; i < run.end; i++)
            if ((job->source[i] & 0xff) > ' ')
                return 1;
    return 0;
}

/* Takes one more write, if there is one. */
static struct job *next_job(void)
{
    struct job *job;
    struct IOStdReq *io;
    long length;

    if (!IS_NODE(FIRST(&bts->writes)))
        return NULL;
    job = calloc(1, sizeof(*job));
    if (job == NULL && IS_NODE(FIRST(&bts->jobs)))
        return NULL; /* tried again when some sound has been heard */
    if (job == NULL)
        LOG("no memory for a write: ND_NoMem");
    Forbid();
    io = (struct IOStdReq *)RemHead((struct List *)&bts->writes);
    if (io != NULL && job == NULL) {
        bts_reply(io, ND_NoMem);
        bts_answer_reads(bts);
        io = NULL;
    }
    if (io != NULL) {
        job->io = (struct narrator_rb *)io;
        events_start(job);
        AddTail((struct List *)&bts->jobs, (struct Node *)job);
    }
    Permit();
    if (io == NULL) { /* or aborted in the meantime */
        free(job);
        return NULL;
    }
    length = (LONG)io->io_Length;
    if (length < 0) /* NAR-012 */
        length = io->io_Data ? (long)strlen(io->io_Data) : 0;
    job->actual = (LONG)io->io_Length;
    job->text = io->io_Unit != NULL &&
                ((struct bts_unit *)io->io_Unit)->number == BTS_NARRATOR_TEXT_UNIT;
    job->heard = -1;
    job->effect = BTS_EFFECT_OWN;
    job->sex = BTS_SEX_OWN;
    job->number = ++jobs_taken;
    job->started = play_ticks();
    if (log_enabled) {
        char text[BTS_LOG_TEXT_SHOWN * 4 + 8];

        bts_log_text(text, sizeof(text), io->io_Data, length, log_text);
        LOG("write %lu from \"%s\" unit %08lx, %ld bytes: %s",
            (unsigned long)job->number, log_task_of(io),
            (unsigned long)io->io_Unit, length, text);
    }
    if (!job->text)
        kept_text(job, io->io_Data, length);
    if (!job->text) { /* NAR-089: runs between commands, read below */
        job->source = io->io_Data;
        job->source_length = io->io_Data != NULL ? length : 0;
        bts_accent_start(&job->accent, BTS_ENGLISH);
        bts_phonemes_start(&job->phonemes, "", 0);
    } else if (!job->kept) { /* U1-005 */
        job->source = io->io_Data;
        job->source_length =
            io->io_Data != NULL ? text_length(io->io_Data, length) : 0;
        in_charset(job);
    }
    job->error = read_request(job);
    if (job->error != 0) { /* NAR-052 */
        job->actual = 0;
        job->made = 1;
    } else if (job->text) {
        if (!job->kept) { /* U1-003: commands start from it */
            bts_accent_start(&job->accent, job->voice.language);
            job->fallback = job->voice.language;
        }
        bts_text_start(&job->reader, "", 0);
        next_run(job);
    } else {
        next_phoneme_run(job);
    }
    return job;
}

#define NOTHING (-1)
static int loaded = NOTHING; /* bts_voice_index() of the voice in espeak-ng */

/* espeak-ng loads a voice even without its dictionary, and then says
 * almost nothing: the file must be there. */
static int has_dictionary(int language)
{
    char name[64];
    BPTR lock;

    snprintf(name, sizeof(name), DATA "/espeak-ng-data/%s_dict",
             bts_languages[language].code);
    lock = Lock((CONST_STRPTR)name, SHARED_LOCK);
    if (lock == 0)
        return 0;
    UnLock(lock);
    return 1;
}

int languages_stale = 1;

/* The languages whose dictionary is there, as bits 1 << language. */
static unsigned installed(void)
{
    static unsigned mask;
    int language;

    if (languages_stale) {
        mask = 1u << BTS_ENGLISH;
        for (language = 0; language < BTS_LANGUAGES; language++)
            if (language != BTS_ENGLISH && has_dictionary(language))
                mask |= 1u << language;
        languages_stale = 0;
    }
    return mask;
}

static int load(int language, int female)
{
    char name[40];
    const int want = bts_voice_index(language, female);

    if (loaded == want)
        return 1;
    if (language != BTS_ENGLISH && !has_dictionary(language)) {
        LOG("no dictionary for %s: is its language pack installed?",
            bts_languages[language].code);
        return 0;
    }
    snprintf(name, sizeof(name), "%s+%s", bts_languages[language].path,
             female ? "bts-female" : "bts-male");
    loaded = NOTHING;
    if (!bts_load_voice(name)) {
        LOG("voice %s cannot be loaded: no memory or no data in %s", name,
            DATA);
        return 0;
    }
    LOG("voice %s loaded, %lu bytes of memory free", name,
        (unsigned long)AvailMem(MEMF_ANY));
    loaded = want;
    return 1;
}

/* NAR-088: the heavy halves of an effect only where the measured speed is
 * enough for them; none before it is measured. */
static void heavy(struct bts_voice *v)
{
    static int said = -1; /* the effect last logged as too heavy */
    const struct bts_effect *e = &bts_effects[v->effect];

    v->heavy = bts_effect_fits(e, measured < KNOWN ? UNKNOWN : plain_cost);
    heavy_percent = v->heavy ? bts_effect_cost(e) : 100;
    if (!v->heavy && bts_effect_cost(e) > 100 && said != v->effect) {
        LOG("effect %s without its heavy part: %ld ms to make 1024 ms of "
            "sound%s", bts_effect_names[v->effect], plain_cost,
            measured < KNOWN ? ", not measured yet" : "");
        said = v->effect;
    } else if (v->heavy) {
        said = -1;
    }
}

/* U1-004: a language with no pack, or no memory for it, speaks English. */
static int use_voice(struct bts_voice *v)
{
    if (!load(v->language, v->female)) {
        if (v->language == BTS_ENGLISH ||
            !load(BTS_ENGLISH, v->female))
            return 0;
        LOG("  so in English");
        v->language = BTS_ENGLISH;
    }
    heavy(v);
    bts_apply_voice(v);
    play_effect(&bts_effects[v->effect]);
    return 1;
}

/* TRN-023: the language of the last Translate() with letters, -1 if none. */
static int last_language = -1;

/* A letter: ASCII, or a byte from A0 up, where the 8-bit sets (Greek too)
 * and UTF-8 have theirs; a sign there counts as one, which is harmless. */
static int has_letters(const char *s, long length)
{
    long i;

    for (i = 0; i < length; i++) {
        const unsigned char c = (unsigned char)s[i];
        if ((c | 32) >= 'a' && (c | 32) <= 'z')
            return 1;
        if (c >= 0xA0)
            return 1;
    }
    return 0;
}

/* One Translate(): each run of text with the voice of its language, the
 * language of the voice of the preferences where no command chose one
 * (TRN-016 to TRN-019). *failed: no memory for any voice (TRN-015). */
static LONG translate_runs(struct translation *t, int *failed)
{
    struct bts_accent_state accent, start;
    struct bts_writer w;
    struct bts_segment run;
    int fallback = bts_prefs_language(prefs.voice, system_language);
    long at = 0, stop = -1, length;
    int other = 0, effect = BTS_EFFECT_OWN, sex = BTS_SEX_OWN;

    *failed = 0;
    if (t->room <= 0)
        return 0;
    length = t->in != NULL && t->length > 0 ? text_length(t->in, t->length)
                                            : 0;
    if (prefs.detect) { /* TRN-022: for the runs no command chose */
        const int found = bts_detect_language(t->in, length,
                                              BTS_CHARSET_LANGUAGE,
                                              installed());
        if (found >= 0) {
            fallback = found;
            LOG("Translate: the text is in %s", bts_languages[found].code);
        }
    }
    /* TRN-023: a text without letters, such as the line feed that ends a
     * file, keeps the language of the last one: loading another voice for
     * it would stop the one that speaks */
    if (t->in != NULL && !has_letters(t->in, length) && last_language >= 0)
        fallback = last_language;
    else if (t->in != NULL && has_letters(t->in, length))
        last_language = fallback;
    if (t->accent != NULL)
        accent = *t->accent;
    else
        bts_accent_start(&accent, BTS_ACCENT_DEFAULT);
    start = accent;
    bts_writer_start(&w, t->out, t->room);
    while (stop < 0 &&
           bts_accent_next(&accent, t->in, length, &at, fallback, &run)) {
        int language = run.language;

        if (!load(language, 0)) { /* as U1-004 */
            language = BTS_ENGLISH;
            if (!load(BTS_ENGLISH, 0)) {
                *failed = 1;
                t->out[0] = 0;
                return 0;
            }
        }
        other |= language != BTS_ENGLISH;
        /* NAR-089, NAR-091: the phonemes keep the effect and the sex, for
         * unit 0; default brings back both, so a sex follows it */
        if (run.sex != sex && run.sex == BTS_SEX_OWN) {
            bts_write_command(&w, BTS_EFFECT_OWN_NAME);
            effect = BTS_EFFECT_OWN;
            sex = BTS_SEX_OWN;
        }
        if (run.effect != effect) {
            bts_write_command(&w, run.effect == BTS_EFFECT_OWN
                                      ? BTS_EFFECT_OWN_NAME
                                      : bts_effect_names[run.effect]);
            if (run.effect == BTS_EFFECT_OWN)
                sex = BTS_SEX_OWN;
            effect = run.effect;
        }
        if (run.sex != sex) {
            bts_write_command(&w, run.sex == BTS_SEX_FEMALE
                                      ? BTS_SEX_FEMALE_NAME
                                      : BTS_SEX_MALE_NAME);
            sex = run.sex;
        }
        stop = bts_translate_more(&w, t->in + run.start, run.end - run.start);
        if (stop >= 0)
            stop += run.start;
    }
    bts_writer_end(&w);
    if (t->accent != NULL)
        *t->accent = accent;
    if (other)
        keep_text(t->out, t->in, stop >= 0 ? stop : length, &start, fallback);
    return stop > 0 ? -stop : 0;
}

/* Translate() of the programs, between two sentences (TRN-014). */
static void translate_all(void)
{
    struct translation *t;

    for (;;) {
        struct Task *caller;
        LONG result = 0;
        int failed = 0;

        settings_check(); /* a BTS_LVO_RELOAD between two of them counts */
        Forbid();
        t = (struct translation *)RemHead((struct List *)&bts->translations);
        Permit();
        if (t == NULL)
            return;
        if (t->check >= 0) { /* LoadAccent(), SetAccent() */
            result = t->check == BTS_ENGLISH || has_dictionary(t->check);
            LOG("is %s installed? %s", bts_languages[t->check].code,
                result ? "yes" : "no");
        } else {
            result = translate_runs(t, &failed);
        }
        if (log_enabled && t->check < 0) {
            static char text[BTS_LOG_TEXT_SHOWN * 4 + 8];
            static char out[BTS_LOG_TEXT_SHOWN * 4 + 8];

            bts_log_text(text, sizeof(text), t->in, t->length, log_text);
            bts_log_text(out, sizeof(out), t->out,
                         t->room > 0 ? (long)strlen(t->out) : 0, log_text);
            LOG("Translate from \"%s\", %ld characters, room %ld: %ld%s",
                t->caller->tc_Node.ln_Name
                    ? (const char *)t->caller->tc_Node.ln_Name : "?",
                (long)t->length, (long)t->room, (long)result,
                failed ? ", no memory for the voice" : "");
            LOG("  in %s", text);
            LOG("  out %s", out);
        }
        Forbid(); /* the caller may go once done is set: its t goes too */
        caller = t->caller;
        t->result = result;
        t->done = 1;
        Signal(caller, SIGF_SINGLE);
        Permit();
    }
}

/* After a sentence there is a pause only if the write goes on: the original is
 * silent for about 50 ms at the end, and many programs send word after word. */
static int wants_pause(const struct job *job)
{
    static char unused[PIECE];
    struct bts_phonemes rest = job->phonemes;

    int more;

    if (job->text)
        return bts_text_more(&job->reader) || runs_left(job);
    if (rest.pos < rest.sentence_end)
        return 0;
    more = bts_phonemes_next(&rest, unused, sizeof(unused));
    return more == 1 || (more == 0 && runs_left(job));
}

/* Makes the sound of one sentence, or less if it is long. */
static void make_piece(struct job *job)
{
    static char text[PIECE];
    int more = job->text ? bts_text_next(&job->reader, text, sizeof(text))
                         : bts_phonemes_next(&job->phonemes, text,
                                             sizeof(text));

    while (job->text && more != 1 && next_run(job))
        more = bts_text_next(&job->reader, text, sizeof(text));
    while (!job->text && more == 0 && next_phoneme_run(job))
        more = bts_phonemes_next(&job->phonemes, text, sizeof(text));

    if (more != 1) {
        job->made = 1;
        if (job->samples > 0)
            bts_events_end(&job->events, ms(job->samples));
        if (more < 0) { /* what came before the error is spoken (NAR-062) */
            job->error = more;
            job->actual = -(job->run_start + job->phonemes.pos);
            LOG("write %lu: %ld %s at byte %ld", (unsigned long)job->number,
                (long)more, bts_log_error(more), -(long)job->actual);
        }
        return;
    }
    job->error = play_open(prefs.ahi_unit, prefs.output, job->io->ch_masks,
                           job->io->nm_masks,
                           job->io->message.io_Message.mn_Node.ln_Pri);
    if (job->error == 0 && !use_voice(&job->voice))
        job->error = ND_NoMem;
    if (job->error == 0) {
        making = job;
        first_call = 1;
        since = play_ticks();
        spoken = ms(job->samples);
        bts_events_sentence(&job->events);
        bts_want_events(job->wanted);
        /* U1-006: the 8-bit set of the language; [[ ]] for phonemes */
        espeak_Synth(text, strlen(text) + 1, 0, POS_CHARACTER, 0,
                     (job->text && !job->utf8 ? espeakCHARS_8BIT
                                              : espeakCHARS_UTF8) |
                         espeakPHONEMES |
                         (wants_pause(job) ? espeakENDPAUSE : 0),
                     NULL, NULL);
        making = NULL;
        play_flush();
    }
    if (job->error != 0) {
        job->actual = 0;
        job->made = 1;
    }
}

static void finish(struct job *job, LONG error, LONG actual)
{
    struct IOStdReq *io = &job->io->message;

    Forbid();
    if (job->aborted) {
        error = IOERR_ABORTED;
        actual = 0;
    }
    Remove((struct Node *)job);
    io->io_Actual = (ULONG)actual;
    bts_reply(io, error);
    bts_answer_reads(bts);
    Permit();
    LOG("write %lu done: %ld %s, actual %ld, %ld ms of sound in %ld ms",
        (unsigned long)job->number, (long)error,
        error == IOERR_ABORTED && job->aborted ? "IOERR_ABORTED"
                                               : bts_log_error(error),
        (long)actual, ms(job->samples), play_ms(play_ticks() - job->started));
    events_free(job);
    free(job->own);
    free(job);
}

/* Answers what is over: aborted, or first in the row and heard. */
static void finish_jobs(void)
{
    struct job *job, *next;

    for (job = FIRST(&bts->jobs); (next = NEXT(job)) != NULL; job = next)
        if (job->aborted && job != making) {
            play_drop(job);
            finish(job, IOERR_ABORTED, 0);
        }
    while (!bts->stopped && IS_NODE(job = FIRST(&bts->jobs)) && job->made &&
           job->chunks == 0) {
        events_heard(job, job->heard);
        finish(job, job->error, job->actual);
    }
}

/* The write to work on, NULL if there is none or enough sound is ready. */
static struct job *work(void)
{
    struct job *job;

    if (play_ahead() >= AHEAD)
        return NULL;
    for (job = FIRST(&bts->jobs); IS_NODE(job); job = NEXT(job))
        if (!job->made)
            return job;
    return next_job();
}

static LONG prepare(void)
{
    memset(kept, 0, sizeof(kept)); /* the memory of the last worker is gone */
    languages_stale = 1;
    kept_next = 0;
    last_language = -1;
    loaded = NOTHING; /* and its voice, with espeak_Terminate() */
    if (!bts_libc_open() || !play_start())
        return ND_NoMem;
    log_start();
    settings_start();
    if (espeak_Initialize(AUDIO_OUTPUT_SYNCHRONOUS, BUFFER_MS, DATA,
                          espeakINITIALIZE_DONT_EXIT) <= 0) {
        LOG("espeak-ng cannot start: no data in " DATA " or no memory");
        return IOERR_OPENFAIL;
    }
    espeak_SetSynthCallback(on_audio);
    return 0;
}

/* Nobody has the library open and the system wants its memory back. Leaves
 * with the semaphore, so nobody can start another worker before the end. */
static int may_quit(void)
{
    if (!AttemptSemaphore(&bts->starting))
        return 0;
    if (bts->lib.lib_OpenCnt == 0)
        return 1;
    ReleaseSemaphore(&bts->starting);
    return 0;
}

static void serve(void)
{
    const ULONG signals = BTS_WAKE | BTS_QUIT | play_signal();
    ULONG got = 0;

    for (;;) {
        struct job *job;

        got |= SetSignal(0, signals);
        settings_check();
        translate_all();
        attend(0);
        job = work();
        if (job != NULL) {
            if (!job->made)
                make_piece(job);
            continue;
        }
        if (!IS_NODE(FIRST(&bts->jobs)) && !IS_NODE(FIRST(&bts->writes)))
            play_close();
        if ((got & BTS_QUIT) && may_quit())
            return;
        log_speed();
        log_flush(); /* enough sound is ready, or nothing to say */
        priority(1);
        got = Wait(signals);
    }
}

void bts_worker(void)
{
    struct bts_base *base = bts;
    const LONG error = prepare();

    if (error == 0) {
        Forbid();
        base->state = BTS_READY;
        Signal(base->starter, SIGF_SINGLE);
        Permit();
        serve();
        espeak_Terminate();
    }
    log_end();
    play_end();
    bts_libc_close();
    Forbid(); /* until we are gone: then the library may be unloaded */
    base->worker = NULL;
    base->state = BTS_IDLE;
    if (error != 0) {
        base->start_error = error;
        Signal(base->starter, SIGF_SINGLE);
    } else {
        ReleaseSemaphore(&base->starting);
    }
}
