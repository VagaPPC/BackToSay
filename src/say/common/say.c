/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Say: the original options, a file with -x, or the text of a pipe, spoken by
 * narrator.device after translator.library. Rules: docs/compat-contract.md,
 * section 9 (SAY-xxx). No C library: exec and dos only. */
#include <devices/narrator.h>
#include <dos/dos.h>
#include <exec/memory.h>
#include <proto/dos.h>
#include <proto/exec.h>

#include "../../backtosay/common/backtosay.h"
#include "../../core/accents.h"
#include "../../core/charsets.h"
#include "../../core/effects.h"
#include "../../core/languages.h"
#include "../../version.h"
#include "say.h"
#include "exec_calls.h"
#include "speech.h"
#include "window.h"

#define ROOM 512    /* for the phonemes, as the original (SAY-008) */
#define PIECE 512   /* text of a file spoken at once, at most (SAY-005) */
#define BREAK 5     /* SAY-007 */
#define WARN 5      /* SAY-012 to SAY-014 */
#define FAIL 20

#ifdef __amigaos4__
struct Library *DOSBase; /* so the headers of OS4 name it */
struct DOSIFace *IDOS;
#else
struct DosLibrary *DOSBase;
#endif
struct Library *TranslatorBase;
static struct Library *engine; /* ours, for the debug log; may be missing */
static char log_line[80];
static int log_used;

static struct MsgPort *port;
static struct narrator_rb io[2]; /* one speaks, one waits behind it */
static int busy[2], next, stopped;
static char phonemes[2][ROOM];
static UBYTE masks[] = { 3, 5, 10, 12 };

/* What the options set (SAY-003, SAY-004). */
static UWORD rate, pitch, mode, sex;
/* What the keywords set (SAY-012 to SAY-014): -1 for none. */
static int language, charset;
static int commands; /* SAY-017: COMMANDS=ON, \robot typed as a command */
static int warned;
static char *converted; /* the text in the set of its language */
static LONG converted_room;

/* To the debug log of backtosay.library, if it is there: nothing happens
 * when the log is off or the narrator is another one. */
static void to_log(const char *line, LONG private)
{
    if (engine != NULL)
        bts_call_log(engine, (CONST_STRPTR)line, private);
}

/* Our messages go to the log too, a line at a time. */
static void say_text(const char *text)
{
    const char *c;

    if (Output() != 0) /* none from Workbench */
        PutStr((STRPTR)text);
    for (c = text; *c; c++) {
        if (*c != '\n' && log_used < (int)sizeof(log_line) - 1)
            log_line[log_used++] = *c;
        if (*c == '\n' || log_used == (int)sizeof(log_line) - 1) {
            log_line[log_used] = 0;
            to_log(log_line, 0);
            log_used = 0;
        }
    }
}

static void number_text(char *to, LONG n)
{
    char digits[12];
    int i = 0;

    if (n < 0) {
        *to++ = '-';
        n = -n;
    }
    do
        digits[i++] = (char)('0' + n % 10);
    while ((n /= 10) > 0 && i < 11);
    while (i > 0)
        *to++ = digits[--i];
    *to = 0;
}

static LONG length_of(const char *s)
{
    LONG n = 0;

    while (s[n])
        n++;
    return n;
}

/* Ctrl-C: what is queued is dropped. */
static int broken(void)
{
    int i;

    if (!stopped && (SetSignal(0, SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C)) {
        stopped = 1;
        for (i = 0; i < 2; i++)
            if (busy[i])
                AbortIO((struct IORequest *)&io[i]);
        PutStr((STRPTR)"***Break\n");
    }
    return stopped;
}

static void finish(int i)
{
    if (busy[i]) {
        WaitIO((struct IORequest *)&io[i]);
        busy[i] = 0;
    }
}

static LONG translate(CONST_STRPTR in, LONG length, STRPTR out, LONG room)
{
    return bts_speech_translate(TranslatorBase, language, in, length, out,
                                room);
}

/* SAY-014: the text in the 8-bit set of its language, if it is written in
 * another one; the same text if not. */
static const char *in_charset(const char *text, LONG *length)
{
    return bts_speech_charset(charset, language, text, length, &converted,
                              &converted_room);
}

/* SAY-008, SAY-009: the whole text, in as many writes as its phonemes need;
 * the next one is queued while the last one speaks. */
static void speak(const char *text, LONG length)
{
    LONG done = 0;
    char *typed = NULL;

    if (commands && length > 0) { /* SAY-017 */
        typed = bts_alloc((ULONG)length * 2 + 1, 0);
        if (typed != NULL) {
            length = bts_typed_commands(text, length, typed, length * 2 + 1);
            text = typed;
        }
    }
    text = in_charset(text, &length);

    while (done < length && !broken()) {
        struct narrator_rb *r = &io[next];
        LONG code;

        finish(next);
        if (broken())
            break;
        code = translate((CONST_STRPTR)text + done, length - done,
                         (STRPTR)phonemes[next], ROOM);
        if (phonemes[next][0] != 0) {
            r->rate = rate;
            r->pitch = pitch;
            r->mode = mode;
            r->sex = sex;
            r->message.io_Command = CMD_WRITE;
            r->message.io_Data = phonemes[next];
            r->message.io_Length = length_of(phonemes[next]);
            SendIO((struct IORequest *)r);
            busy[next] = 1;
            next ^= 1;
        }
        if (code >= 0 || -code <= 0)
            break;
        done += -code;
    }
    FreeVec(typed);
}

static int is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f';
}

/* SAY-005: where the piece that starts the buffer ends; more is coming unless
 * at_end. In lines, typed in a window, every line is a piece. 0: read more
 * first. */
static LONG cut(const char *text, LONG length, int at_end, int lines)
{
    LONG i, space = 0;

    for (i = 0; i < length && i < PIECE; i++) {
        const char c = text[i];
        if (lines && c == '\n')
            return i + 1;
        if ((c == '.' || c == '!' || c == '?') &&
            (i + 1 < length ? is_space(text[i + 1]) : at_end))
            return i + 1;
        if (is_space(c))
            space = i + 1;
    }
    if (length < PIECE)
        return at_end ? length : 0;
    return space > 0 ? space : PIECE;
}

static void speak_stream(BPTR fh, int lines)
{
    static char text[2 * PIECE];
    LONG length = 0;
    int at_end = 0;

    while (!broken()) {
        LONG piece, i;

        while (!at_end && length < (LONG)sizeof(text)) {
            const LONG got = Read(fh, text + length, sizeof(text) - length);
            if (got <= 0)
                at_end = 1;
            else
                length += got;
            if (got > 0 && cut(text, length, 0, lines) > 0)
                break; /* a pipe: speak what has come */
        }
        if (length == 0)
            return;
        piece = cut(text, length, at_end, lines);
        speak(text, piece);
        for (i = piece; i < length; i++)
            text[i - piece] = text[i];
        length -= piece;
    }
}

static void speak_file(const char *name)
{
    BPTR fh = Open((STRPTR)name, MODE_OLDFILE);

    if (fh == 0) {
        say_text("Say: cannot read the file ");
        say_text(name);
        say_text("\n");
        return;
    }
    speak_stream(fh, 0);
    Close(fh);
}

/* SAY-004: the digits right after the letter. */
static LONG number(const char *s)
{
    LONG n = 0;

    while (*s >= '0' && *s <= '9' && n < 100000)
        n = n * 10 + (*s++ - '0');
    return n;
}

/* SAY-002: splits line into arguments, in place; quoted arguments may hold
 * spaces and the escapes of the Shell. Returns how many. */
static int split(char *line, LONG length, char **arg, int most)
{
    char *from = line, *end = line + length, *to;
    int count = 0;

    while (count < most) {
        while (from < end && (*from == ' ' || *from == '\t'))
            from++;
        if (from >= end || *from == '\n' || *from == 0)
            break;
        arg[count++] = to = from;
        if (*from == '"') {
            from++;
            while (from < end && *from != '"' && *from != '\n') {
                if (*from == '*' && from + 1 < end) {
                    from++;
                    *to++ = *from == 'n' || *from == 'N' ? '\n'
                            : *from == 'e' || *from == 'E' ? 0x1b : *from;
                    from++;
                } else {
                    *to++ = *from++;
                }
            }
            if (from < end && *from == '"')
                from++;
        } else {
            while (from < end && *from != ' ' && *from != '\t' &&
                   *from != '\n')
                *to++ = *from++;
        }
        if (from < end && *from != '\n')
            from++;
        else if (from < end)
            *from = 0; /* the end of the line: to may be there */
        *to = 0;
    }
    return count;
}

static void warn(const char *what, const char *value)
{
    say_text("Say: ");
    say_text(what);
    say_text(value);
    say_text("\n");
    warned = 1;
}

/* LANG=, VOICE=, CHARSET=, EFFECT=, COMMANDS=: the length of the keyword,
 * 0 if a is none. */
static int keyword(const char *a)
{
    static const char *const keys[] = { "LANG=", "VOICE=", "CHARSET=",
                                        "EFFECT=", "COMMANDS=" };
    int k, i;

    for (k = 0; k < 5; k++) {
        for (i = 0; keys[k][i] && (a[i] & ~32) == (keys[k][i] & ~32); i++)
            ;
        if (keys[k][i] == 0)
            return i;
    }
    return 0;
}

/* SAY-012: a language of ours, installed, with Devitt's functions. */
static void choose_language(int chosen, const char *name)
{
    if (chosen < 0) {
        language = -1;
        return;
    }
    if (TranslatorBase->lib_Version < 42) {
        warn("this translator.library has no languages: ", name);
        return;
    }
    if (!bts_speech_installed(TranslatorBase, chosen)) {
        warn("this language is not installed, so English: ", name);
        chosen = BTS_ENGLISH;
    }
    language = chosen;
}

/* SAY-016: EFFECT=name, an in-text command (NAR-089) given once to our
 * translator.library, which keeps it for the texts after it and puts it in
 * their phonemes. */
static void choose_effect(const char *value)
{
    char command[40], out[8];
    const LONG n = length_of(value);
    int i;

    if (bts_effect_of_name(value) < 0) {
        const char *d = BTS_EFFECT_OWN_NAME;

        for (i = 0; d[i] != 0 && (value[i] | 32) == d[i]; i++)
            ;
        if (d[i] != 0 || value[i] != 0) {
            warn("unknown effect ", value);
            return;
        }
    }
    if (TranslatorBase->lib_Version < BTS_VERSION) {
        warn("this translator.library has no effects: ", value);
        return;
    }
    if (n > (LONG)sizeof(command) - 3)
        return;
    command[0] = BTS_COMMAND;
    command[1] = '\\';
    for (i = 0; i < n; i++)
        command[2 + i] = value[i];
    command[2 + n] = 0;
    bts_speech_translate(TranslatorBase, -1, (CONST_STRPTR)command, n + 2,
                         (STRPTR)out, sizeof(out));
}

static void use_keyword(const char *a)
{
    const char *value = a + keyword(a);

    if ((a[0] | 32) == 'e') {
        choose_effect(value);
        return;
    }
    if ((a[0] | 32) == 'c' && (a[1] | 32) == 'o') { /* SAY-017 */
        if ((value[0] | 32) == 'o' && (value[1] | 32) == 'n' && !value[2])
            commands = 1;
        else if ((value[0] | 32) == 'o' && (value[1] | 32) == 'f' &&
                 (value[2] | 32) == 'f' && !value[3])
            commands = 0;
        else
            warn("COMMANDS= takes ON or OFF, not ", value);
        return;
    }
    if ((a[0] | 32) == 'l') {
        const int chosen = bts_language_of_accent(value);

        if (chosen < 0 && value[0] != 0)
            warn("unknown language ", value);
        else
            choose_language(chosen, value);
    } else if ((a[0] | 32) == 'v') {
        LONG n = length_of(value);
        const int voice = bts_voice_find(value, (int)n);

        if (voice < 0) {
            warn("unknown voice ", value);
            return;
        }
        sex = bts_voice_female(voice) ? FEMALE : MALE;
        choose_language(bts_voice_language(voice) == BTS_SYSTEM
                            ? -1 : bts_voice_language(voice), value);
    } else {
        const int set = bts_charset_find(value);

        if (value[0] == 0 || (value[0] | 32) == 'a') /* AUTO */
            charset = -1;
        else if (set < 0)
            warn("unknown character set ", value);
        else
            charset = set;
    }
}

/* SAY-001: text between options is one piece, each word followed by a space.
 * Returns 1 when there was text or a file to speak. */
static int run(char **arg, int count, char *text)
{
    LONG length = 0;
    int i, spoke = 0;

    for (i = 0; i <= count && !broken(); i++) {
        const char *a = i < count ? arg[i] : NULL;
        LONG value;

        if (a != NULL && a[0] != '-' && !keyword(a)) {
            while (*a)
                text[length++] = *a++;
            text[length++] = ' ';
            continue;
        }
        if (length > 0) {
            speak(text, length);
            length = 0;
            spoke = 1;
        }
        if (a == NULL)
            break;
        if (keyword(a)) {
            use_keyword(a);
            continue;
        }
        switch (a[1]) { /* SAY-003: only the first letter */
        case 'm':
            sex = MALE;
            break;
        case 'f':
            sex = FEMALE;
            break;
        case 'r':
            mode = ROBOTICF0;
            break;
        case 'n':
            mode = NATURALF0;
            break;
        case 's':
            value = number(a + 2);
            if (value >= MINRATE && value <= MAXRATE)
                rate = value;
            else
                say_text("Say: the speed of -s goes from 40 to 400\n");
            break;
        case 'p':
            value = number(a + 2);
            if (value >= MINPITCH && value <= MAXPITCH)
                pitch = value;
            else
                say_text("Say: the pitch of -p goes from 65 to 320\n");
            break;
        case 'x':
            spoke = 1;
            if (i + 1 < count)
                speak_file(arg[++i]);
            break;
        default:
            say_text("Say: unknown option ");
            say_text(a);
            say_text("\n");
            break;
        }
    }
    return spoke;
}

/* SAY-010, from Workbench: every line typed is spoken. */
static void window(void)
{
    BPTR fh = Open((STRPTR)"CON:20/20/480/120/Say/CLOSE/AUTO", MODE_NEWFILE);

    if (fh == 0)
        return;
    FPuts(fh, (STRPTR)"Type a text and press Return. "
                      "Close the window to end.\n");
    speak_stream(fh, 1);
    Close(fh);
}

static int open_all(void)
{
    port = bts_new_port();
    if (port == NULL)
        return 0;
    io[0].message.io_Message.mn_ReplyPort = port;
    io[0].message.io_Message.mn_Length = sizeof(io[0]);
    if (OpenDevice((STRPTR)"narrator.device", 0, (struct IORequest *)&io[0],
                   0) != 0) {
        say_text("Say: cannot open narrator.device\n");
        return 0;
    }
    io[0].ch_masks = masks;
    io[0].nm_masks = sizeof(masks);
    CopyMem(&io[0], &io[1], sizeof(io[0])); /* no memcpy() without a libc */
    engine = OpenLibrary((STRPTR)BTS_LIBRARY, 45);
    TranslatorBase = OpenLibrary((STRPTR)"translator.library", 0);
    if (TranslatorBase == NULL) {
        say_text("Say: cannot open translator.library\n");
        return 0;
    }
    return 1;
}

static void close_all(void)
{
    finish(next);
    finish(next ^ 1);
    if (io[0].message.io_Device != NULL)
        CloseDevice((struct IORequest *)&io[0]);
    if (TranslatorBase != NULL)
        CloseLibrary(TranslatorBase);
    if (engine != NULL)
        CloseLibrary(engine);
    engine = NULL;
    if (port != NULL)
        bts_free_port(port);
}

LONG say_main(char *line, LONG length, struct WBStartup *wb)
{
    char **arg = NULL, *text = NULL;
    int count = 0;
    LONG rc = 0;

    /* every start from the beginning: the code may be resident */
    rate = DEFRATE;
    pitch = DEFPITCH;
    mode = DEFMODE;
    sex = DEFSEX;
    language = charset = -1;
    commands = 0;
    warned = 0;
    converted = NULL;
    converted_room = 0;
    port = NULL;
    TranslatorBase = NULL;
    engine = NULL;
    log_used = 0;
    io[0].message.io_Device = NULL;
    busy[0] = busy[1] = next = stopped = 0;
    DOSBase = (void *)OpenLibrary((STRPTR)"dos.library", 37);
    if (DOSBase == NULL)
        return FAIL;
#ifdef __amigaos4__
    IDOS = (struct DOSIFace *)GetInterface((struct Library *)DOSBase,
                                           (STRPTR)"main", 1, NULL);
    if (IDOS == NULL) {
        CloseLibrary((struct Library *)DOSBase);
        return FAIL;
    }
#endif
    if (line != NULL) {
        arg = bts_alloc((length / 2 + 2) * sizeof(char *), 0);
        text = bts_alloc(length + 2, 0);
    }
    if (line != NULL && (arg == NULL || text == NULL))
        rc = FAIL;
    else if (!open_all())
        rc = FAIL;
    else if (line == NULL) {
        to_log("started from Workbench", 0);
        if (!say_window(wb)) /* SAY-015 */
            window();
    } else {
        /* the line, as typed: it holds the text to speak */
        LONG i;

        for (i = 0; i < length && i < (LONG)sizeof(log_line) - 1 &&
                    line[i] != '\n' && line[i] != 0; i++)
            log_line[i] = line[i];
        log_line[i] = 0;
        to_log("started from the Shell, with:", 0);
        to_log(log_line, 1);
        count = split(line, length, arg, length / 2 + 2);
        if (!run(arg, count, text)) {
            if (!IsInteractive(Input()))
                speak_stream(Input(), 0);
            else if (count == 0 && say_window(NULL)) /* SAY-015 */
                ;
            else if (count == 0)
                say_text("Usage: Say [-m|-f] [-r|-n] [-s<speed>] "
                         "[-p<pitch>] [LANG=<language>] [VOICE=<voice>] "
                         "[CHARSET=<set>] [EFFECT=<effect>] [COMMANDS=ON] "
                         "[-x <file>] "
                         "[text]\n");
        }
    }
    if (rc == 0 && stopped)
        rc = BREAK;
    if (rc == 0 && warned)
        rc = WARN;
    {
        char end[24] = "ends, return code ";

        number_text(end + 18, rc);
        to_log(end, 0);
    }
    close_all();
    FreeVec(arg);
    FreeVec(text);
    FreeVec(converted);
#ifdef __amigaos4__
    DropInterface((struct Interface *)IDOS);
#endif
    CloseLibrary((struct Library *)DOSBase);
    return rc;
}
