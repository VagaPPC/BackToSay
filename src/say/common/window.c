/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 *
 * Linking BackToSay with MUI is allowed: see COPYING.MUI.
 */

/* The MUI window of Say (SAY-015): a text to speak, the voice, a mouth that
 * moves with the shapes narrator.device sends, the phonemes, a demo, and
 * text files to read. It speaks through unit 1 (text and language), as any
 * program may, and never links espeak-ng. Only what Zune has too. */
#include <devices/narrator.h>
#include <devices/narrator_bts.h>
#include <dos/dos.h>
#include <dos/dostags.h>
#include <exec/memory.h>
#include <intuition/intuition.h>
#include <libraries/gadtools.h>
#include <libraries/iffparse.h>
#include <libraries/mui.h>
#include <workbench/startup.h>
#include <workbench/workbench.h>

#include <clib/alib_protos.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/locale.h>
#include <proto/utility.h>
#define NO_INLINE_STDARG
#if __has_include(<proto/muimaster.h>)
#include <proto/muimaster.h>
#else
#include <proto/muimaster_lib.h>
#endif

#include <stdio.h>
#include <string.h>

#include "../../core/accents.h"
#include "../../core/charsets.h"
#include "../../core/effects.h"
#include "../../core/languages.h"
#include "../../core/prefs.h"
#include "gui.h"
#include "prefs_strings.h"
#include "exec_calls.h"
#include "speech.h"
#include "window.h"

GUI_BASE(IntuitionBase) *IntuitionBase;
GUI_BASE(GfxBase) *GfxBase;
GUI_BASE(LocaleBase) *LocaleBase;
GUI_BASE(UtilityBase) *UtilityBase;
struct Library *MUIMasterBase;
#ifdef __amigaos4__
struct UtilityIFace *IUtility; /* not in gui.c: clib4 has its own */
#endif
extern struct Library *TranslatorBase; /* say.c */

#define STACK 32768
#define PIECE 2000  /* the most text in one write */
#define TEXT 1024   /* the text field */
#define SHOWN 400   /* phonemes shown */
#define FILES 8     /* files waiting to be read */
#define MOUTH_W 96
#define MOUTH_H 64

enum { ID_SPEAK = 1, ID_STOP, ID_HELP, ID_PREFS, ID_GUIDE, ID_ABOUT,
       ID_ABOUT_MUI,
       ID_QUIT, ID_SWITCH, ID_VOICE, ID_PHONEMES, ID_PH_EDITED,
       ID_TEXT_EDITED, ID_ACTIVE,
       ID_EFFECT, ID_HELP_CLOSE };

static Object *app, *window, *text, *voice, *use_prefs, *rate, *pitch,
    *phonemes, *status, *mouth, *as_phonemes;
static Object *typing; /* the field the effect list writes in */
static Object *help_window; /* made the first time it is asked for */
static char *help_text;     /* its text, freed after the application */
static Object *effect;
static const char *effect_entries[BTS_EFFECTS + 3];
/* The command the list wrote last, which its next change replaces while
 * the field and its cursor are as it left them. */
static Object *wrote_in;
static long wrote_at, wrote_length, wrote_cursor;
static char wrote_line[2 * TEXT + 1];
static struct gui_voices voices;
static struct bts_prefs prefs;
static struct MsgPort *port;
static struct bts_narrator_rb *io[2];
static struct mouth_rb *read_io;
static int busy[2], reading, next, opened;
static struct narrator_rb *ph_io;   /* unit 0: the phonemes as written */
static int ph_busy, ph_opened;
static int ph_mine; /* the phonemes field was typed in after the text */
static char shown_text[TEXT + 1]; /* the text field when Say wrote shown */
/* While a file is read, the text field shows the piece spoken; what was
 * there before comes back when the reading ends or stops. */
static char own_text[TEXT + 1];
static int showing_file;
static char ph_text[SHOWN + 1];
static char pieces[2][PIECE + 1];
static char shown[SHOWN + 1];
static char line[200];
static BPTR file;                   /* being read, or 0 */
static char buffer[2 * PIECE];      /* what was read and is not sent yet */
static long buffered;
static int at_end;
static char names[FILES][256];      /* files waiting */
static int waiting;
static char reading_name[256];
static const char *queued;          /* a text being sent, or NULL */
static long queued_left;

static struct MUI_CustomClass *mouth_class;

/* ------------------------------------------------------------ mouth ---- */

/* The mouth of a mouth_rb: width 0-15 (10: closed lips at rest), height
 * 0-15 (0: closed), drawn as lips around a dark opening, a line of
 * RectFill for each row: light enough for a 68020. */
struct mouth_data {
    int width, height;
    LONG lips; /* pen, -1 if none */
    int shown; /* between MUIM_Show and MUIM_Hide: _rp() is valid */
};

#define MA_Width (TAG_USER | 0x42540001)
#define MA_Height (TAG_USER | 0x42540002)

static long root(long n)
{
    long r = 0, bit = 1L << 14;

    while (bit > n)
        bit >>= 2;
    while (bit != 0) {
        if (n >= r + bit) {
            n -= r + bit;
            r = (r >> 1) + bit;
        } else {
            r >>= 1;
        }
        bit >>= 2;
    }
    return r;
}

/* A filled ellipse of half sizes a and b around cx, cy. */
static void ellipse(struct RastPort *rp, int cx, int cy, long a, long b)
{
    long dy;

    if (a <= 0)
        return;
    if (b <= 0) {
        RectFill(rp, cx - a, cy, cx + a, cy);
        return;
    }
    for (dy = -b; dy <= b; dy++) {
        const long half = a * root(b * b - dy * dy) / b;

        RectFill(rp, cx - half, cy + dy, cx + half, cy + dy);
    }
}

static void mouth_draw(Object *obj, const struct mouth_data *d)
{
    struct RastPort *rp = _rp(obj);
    const int w = _mwidth(obj), h = _mheight(obj);
    const int cx = _mleft(obj) + w / 2;
    const int cy = _mtop(obj) + h / 2;
    /* the lips fill the box at most, so nothing is drawn outside it */
    const long a = (w / 2 - 4) / 6 + (long)d->width * ((w / 2 - 4) * 5 / 6) / 15;
    const long b = (long)d->height * (h / 2 - 8) / 15;

    if (w < 16 || h < 16) /* RectFill must never get a box upside down */
        return;
    SetAPen(rp, _pens(obj)[MPEN_BACKGROUND]);
    RectFill(rp, _mleft(obj), _mtop(obj), _mright(obj), _mbottom(obj));
    SetAPen(rp, (ULONG)(d->lips >= 0 ? d->lips : _pens(obj)[MPEN_FILL]));
    ellipse(rp, cx, cy, a + 3, b + 6);
    SetAPen(rp, _pens(obj)[MPEN_SHADOW]);
    if (b > 0)
        ellipse(rp, cx, cy, a - 2, b);
    else
        RectFill(rp, cx - a + 2, cy, cx + a - 2, cy);
}

static GUI_DISPATCHER(mouth_dispatch)
{
    struct mouth_data *d;
    ULONG result;

    switch (msg->MethodID) {
    case OM_NEW:
        result = DoSuperMethodA(cl, obj, msg);
        if (result != 0) {
            d = INST_DATA(cl, (Object *)result);
            d->width = 10;
            d->height = 0;
            d->lips = -1;
            d->shown = 0;
        }
        return result;
    case OM_SET: {
        struct TagItem *list = ((struct opSet *)msg)->ops_AttrList, *tags;
        int changed = 0;

        d = INST_DATA(cl, obj);
        /* NextTagItem(): MUI may chain lists with TAG_MORE */
        while ((tags = NextTagItem(&list)) != NULL) {
            if (tags->ti_Tag == MA_Width) {
                d->width = (int)(tags->ti_Data > 15 ? 15 : tags->ti_Data);
                changed = 1;
            } else if (tags->ti_Tag == MA_Height) {
                d->height = (int)(tags->ti_Data > 15 ? 15 : tags->ti_Data);
                changed = 1;
            }
        }
        if (changed && d->shown) /* a closed window has no RastPort */
            MUI_Redraw(obj, MADF_DRAWUPDATE);
        return DoSuperMethodA(cl, obj, msg);
    }
    case MUIM_Setup:
        if (!DoSuperMethodA(cl, obj, msg))
            return FALSE;
        d = INST_DATA(cl, obj);
        d->lips = gui_pen(obj, 0xc03040);
        return TRUE;
    case MUIM_Cleanup:
        d = INST_DATA(cl, obj);
        gui_pen_free(obj, d->lips);
        d->lips = -1;
        return DoSuperMethodA(cl, obj, msg);
    case MUIM_AskMinMax: {
        /* MUI 5 asks a subclass with no MinMaxInfo, and keeps the sizes in
         * the area data instead; MUI 3 and Zune give the pointer */
        struct MUI_MinMax *m = ((struct MUIP_AskMinMax *)msg)->MinMaxInfo;

        DoSuperMethodA(cl, obj, msg);
        if (m == NULL)
            m = &muiAreaData(obj)->mad_MinMax;
        m->MinWidth += MOUTH_W;
        m->DefWidth += MOUTH_W;
        m->MaxWidth += MOUTH_W;
        m->MinHeight += MOUTH_H;
        m->DefHeight += MOUTH_H;
        m->MaxHeight += MOUTH_H;
        return 0;
    }
    case MUIM_Show:
        if (!DoSuperMethodA(cl, obj, msg))
            return FALSE;
        ((struct mouth_data *)INST_DATA(cl, obj))->shown = 1;
        return TRUE;
    case MUIM_Hide:
        ((struct mouth_data *)INST_DATA(cl, obj))->shown = 0;
        return DoSuperMethodA(cl, obj, msg);
    case MUIM_Draw:
        DoSuperMethodA(cl, obj, msg);
        d = INST_DATA(cl, obj);
        if (d->shown && (((struct MUIP_Draw *)msg)->flags &
                         (MADF_DRAWOBJECT | MADF_DRAWUPDATE)))
            mouth_draw(obj, d);
        return 0;
    }
    return DoSuperMethodA(cl, obj, msg);
}

static void shape(int width, int height)
{
    if (mouth != NULL)
        SetAttrs(mouth, MA_Width, (ULONG)width, MA_Height, (ULONG)height,
                 TAG_DONE);
}

/* ----------------------------------------------------------- speech ---- */

static void tell(long id, const char *value)
{
    snprintf(line, sizeof(line), S(id), value);
    set(status, MUIA_Text_Contents, (IPTR)line);
}

static int speaking(void)
{
    return busy[0] || busy[1] || ph_busy;
}

/* SAY-016: what is typed in the window, \robot, \italiano, \{ and \},
 * becomes the in-text commands of TRN-018 and NAR-089, which start with
 * 7F, a character no field can take. A \ before anything else is text. */
static void to_commands(const char *in, char *out, long room)
{
    long n = 0;

    while (*in != 0 && n < room - 1) {
        if (in[0] == '\\' && (in[1] == '{' || in[1] == '}')) {
            if (n + 2 >= room)
                break;
            out[n++] = BTS_COMMAND;
            out[n++] = in[1];
            in += 2;
            continue;
        }
        if (in[0] == '\\') {
            char name[32];
            int k = 0;

            while (k < (int)sizeof(name) - 1 &&
                   ((in[1 + k] >= 'a' && in[1 + k] <= 'z') ||
                    (in[1 + k] >= 'A' && in[1 + k] <= 'Z') ||
                    (in[1 + k] >= '0' && in[1 + k] <= '9') ||
                    (in[1 + k] & 0xff) >= 0xc0)) {
                name[k] = in[1 + k];
                k++;
            }
            name[k] = 0;
            if (k > 0 && n + 1 < room - 1 &&
                (bts_language_of_accent(name) >= 0 ||
                 bts_effect_of_name(name) >= 0 ||
                 strcmp(name, BTS_EFFECT_OWN_NAME) == 0))
                out[n++] = BTS_COMMAND;
        }
        out[n++] = *in++;
    }
    out[n] = 0;
}

/* The other way, for the phonemes shown: 7F \name as \name, 7F { as \{. */
static void from_commands(char *s)
{
    char *to = s;

    for (; *s != 0; s++) {
        if ((*s & 0xff) == BTS_COMMAND) {
            if (s[1] == '{' || s[1] == '}')
                *to++ = '\\';
            continue;
        }
        *to++ = *s;
    }
    *to = 0;
}

/* The voice of a write: the factory request, so that the voice and effect
 * of the preferences speak (NAR-075, NAR-088), or the one chosen here. */
static void fill(struct bts_narrator_rb *r, const char *data, long length)
{
    const int mine = !get_value(use_prefs, MUIA_Selected);
    const int v = voices.voice[get_value(voice, MUIA_Cycle_Active)];
    const int language = bts_voice_language(v);

    r->nr.rate = mine ? (UWORD)get_value(rate, MUIA_Numeric_Value)
                      : DEFRATE;
    r->nr.pitch = mine ? (UWORD)get_value(pitch, MUIA_Numeric_Value)
                       : DEFPITCH;
    r->nr.sex = mine && bts_voice_female(v) ? FEMALE : MALE;
    r->nr.mode = NATURALF0;
    r->nr.volume = 64;
    r->nr.sampfreq = DEFFREQ;
    r->nr.mouths = 1;
    memset(r->language, 0, sizeof(r->language));
    if (mine && language != BTS_SYSTEM)
        strcpy(r->language, bts_languages[language].code);
    r->charset = bts_utf8_likely(data, length) ? BTS_CHARSET_UTF_8
                                               : BTS_CHARSET_OF_LANGUAGE;
    r->nr.message.io_Command = CMD_WRITE;
    r->nr.message.io_Data = (APTR)data;
    r->nr.message.io_Length = (ULONG)length;
}

/* The phonemes of what is said, from translator.library: in the language
 * of the voice chosen here, English for the preferences. */
static void show_phonemes(const char *data, long length)
{
    const int mine = !get_value(use_prefs, MUIA_Selected);
    const int v = voices.voice[get_value(voice, MUIA_Cycle_Active)];
    const int language = mine ? bts_voice_language(v) : BTS_SYSTEM;

    shown[0] = 0;
    if (TranslatorBase != NULL)
        bts_speech_translate(TranslatorBase,
                             language == BTS_SYSTEM ? -1 : language,
                             (CONST_STRPTR)data, length, (STRPTR)shown,
                             SHOWN);
    shown[SHOWN] = 0;
    from_commands(shown);
    /* no notification: only what is typed there makes them "mine" */
    SetAttrs(phonemes, MUIA_NoNotify, TRUE, MUIA_String_Contents,
             (IPTR)shown, TAG_DONE);
    ph_mine = 0;
    {
        const char *t = (const char *)get_value(text, MUIA_String_Contents);

        strncpy(shown_text, t != NULL ? t : "", TEXT);
        shown_text[TEXT] = 0;
    }
}

static int is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

/* Where a piece of a file ends: after a sentence or a word. */
static long cut(const char *s, long length, int all)
{
    long i, word = 0, sentence = 0;

    for (i = 0; i < length && i < PIECE; i++) {
        if ((s[i] == '.' || s[i] == '!' || s[i] == '?' || s[i] == '\n') &&
            (i + 1 < length ? is_space(s[i + 1]) : all))
            sentence = i + 1;
        if (is_space(s[i]))
            word = i + 1;
    }
    if (length <= PIECE && all)
        return length;
    return sentence > 0 ? sentence : word > 0 ? word : i;
}

static void read_more(void)
{
    while (file != 0 && !at_end && buffered < PIECE) {
        const LONG got = Read(file, buffer + buffered,
                              (LONG)sizeof(buffer) - buffered);

        if (got <= 0)
            at_end = 1;
        else
            buffered += got;
    }
}

static void open_next_file(void)
{
    while (file == 0 && waiting > 0) {
        int i;

        strcpy(reading_name, names[0]);
        for (i = 1; i < waiting; i++)
            strcpy(names[i - 1], names[i]);
        waiting--;
        file = Open((CONST_STRPTR)reading_name, MODE_OLDFILE);
        buffered = 0;
        at_end = 0;
        if (file == 0)
            tell(MSG_CANT_READ, FilePart((CONST_STRPTR)reading_name));
        else
            tell(MSG_READING, FilePart((CONST_STRPTR)reading_name));
    }
}

/* The next piece to say, in pieces[i]; 0 if there is none. */
static long next_piece(int i)
{
    long n;

    if (queued != NULL) {
        n = cut(queued, queued_left, 1);
        memcpy(pieces[i], queued, (size_t)n);
        queued += n;
        queued_left -= n;
        if (queued_left <= 0)
            queued = NULL;
        return n;
    }
    for (;;) {
        open_next_file();
        if (file == 0)
            return 0;
        read_more();
        if (buffered > 0) {
            n = cut(buffer, buffered, at_end);
            memcpy(pieces[i], buffer, (size_t)n);
            memmove(buffer, buffer + n, (size_t)(buffered - n));
            buffered -= n;
            return n;
        }
        Close(file);
        file = 0;
    }
}

static void send_read(void)
{
    if (reading || !speaking())
        return;
    /* the read follows the unit that speaks (NAR-055) */
    CopyMem(ph_busy ? ph_io : &io[0]->nr, &read_io->voice,
            sizeof(struct narrator_rb));
    /* the copy brought the length of the write: DeleteIORequest() frees
     * what mn_Length says, so it must be that of the read again */
    read_io->voice.message.io_Message.mn_Length = sizeof(struct mouth_rb);
    read_io->voice.message.io_Message.mn_ReplyPort = port;
    read_io->voice.message.io_Command = CMD_READ;
    read_io->voice.message.io_Error = 0;
    SendIO((struct IORequest *)read_io);
    reading = 1;
}

/* The piece of a file in the text field, on one line. No notification:
 * Say writes it, not the user. */
static void show_piece(const char *piece, long n)
{
    static char line[TEXT + 1];
    long i, k = 0;

    if (!showing_file) {
        const char *t = (const char *)get_value(text, MUIA_String_Contents);

        snprintf(own_text, sizeof(own_text), "%s", t != NULL ? t : "");
        showing_file = 1;
    }
    for (i = 0; i < n && k < TEXT; i++) {
        const char c = is_space(piece[i]) ? ' ' : piece[i];

        if (c != ' ' || (k > 0 && line[k - 1] != ' '))
            line[k++] = c;
    }
    line[k] = 0;
    SetAttrs(text, MUIA_NoNotify, TRUE, MUIA_String_Contents, (IPTR)line,
             TAG_DONE);
}

static void own_text_back(void)
{
    if (!showing_file)
        return;
    showing_file = 0;
    SetAttrs(text, MUIA_NoNotify, TRUE, MUIA_String_Contents,
             (IPTR)own_text, TAG_DONE);
    snprintf(shown_text, sizeof(shown_text), "%s", own_text);
}

/* Keeps two writes in the device, so that the pieces follow each other
 * with no gap. */
static void feed(void)
{
    while (!busy[next]) {
        const int typed = queued != NULL;
        const long n = next_piece(next);

        if (n <= 0)
            break;
        pieces[next][n] = 0;
        fill(io[next], pieces[next], n);
        if (typed)
            own_text_back();
        else
            show_piece(pieces[next], n); /* before: shown_text takes it */
        show_phonemes(pieces[next], n);
        SendIO((struct IORequest *)io[next]);
        busy[next] = 1;
        next ^= 1;
        set(status, MUIA_Text_Contents, (IPTR)(file != 0 ? line
                                               : S(MSG_SPEAKING)));
    }
    send_read();
}

static void stop(void)
{
    int i;

    queued = NULL;
    waiting = 0;
    if (file != 0)
        Close(file);
    file = 0;
    for (i = 0; i < 2; i++)
        if (busy[i]) {
            AbortIO((struct IORequest *)io[i]);
            WaitIO((struct IORequest *)io[i]);
            busy[i] = 0;
        }
    if (ph_busy) {
        AbortIO((struct IORequest *)ph_io);
        WaitIO((struct IORequest *)ph_io);
        ph_busy = 0;
    }
    if (reading) {
        AbortIO((struct IORequest *)read_io);
        WaitIO((struct IORequest *)read_io);
        reading = 0;
    }
    shape(10, 0);
}

static void speak_text(const char *s)
{
    static char copy[2 * TEXT + 1];

    stop();
    to_commands(s, copy, sizeof(copy));
    queued = copy;
    queued_left = (long)strlen(copy);
    if (queued_left == 0)
        queued = NULL;
    feed();
}

/* The phonemes of the field, as written, through unit 0 (SAY-015). */
static void speak_phonemes(const char *s)
{
    const int mine = !get_value(use_prefs, MUIA_Selected);
    const int v = voices.voice[get_value(voice, MUIA_Cycle_Active)];

    stop();
    if (!ph_opened || s == NULL || s[0] == 0)
        return;
    to_commands(s, ph_text, sizeof(ph_text));
    ph_io->rate = mine ? (UWORD)get_value(rate, MUIA_Numeric_Value) : DEFRATE;
    ph_io->pitch = mine ? (UWORD)get_value(pitch, MUIA_Numeric_Value)
                        : DEFPITCH;
    ph_io->sex = mine && bts_voice_female(v) ? FEMALE : MALE;
    ph_io->mode = NATURALF0;
    ph_io->volume = 64;
    ph_io->sampfreq = DEFFREQ;
    ph_io->mouths = 1;
    ph_io->message.io_Command = CMD_WRITE;
    ph_io->message.io_Data = (APTR)ph_text;
    ph_io->message.io_Length = (ULONG)strlen(ph_text);
    SendIO((struct IORequest *)ph_io);
    ph_busy = 1;
    set(status, MUIA_Text_Contents, (IPTR)S(MSG_SPEAKING));
    send_read();
}

static void add_file(const char *name)
{
    if (waiting < FILES) {
        snprintf(names[waiting], sizeof(names[0]), "%s", name);
        waiting++;
    }
    if (!speaking() && file == 0)
        feed();
}

static void replies(void)
{
    struct Message *m;

    while ((m = GetMsg(port)) != NULL) {
        int i;


        if (m == &read_io->voice.message.io_Message) {
            reading = 0;
            if (read_io->voice.message.io_Error == 0) {
                shape(read_io->width, read_io->height);
                send_read();
            } else {
                shape(10, 0);
            }
            continue;
        }
        for (i = 0; i < 2; i++)
            if (m == &io[i]->nr.message.io_Message)
                busy[i] = 0;
        if (ph_io != NULL && m == &ph_io->message.io_Message)
            ph_busy = 0;
        feed();
        if (!speaking()) {
            own_text_back();
            set(status, MUIA_Text_Contents, (IPTR)S(MSG_READY));
            shape(10, 0);
        }
    }
}

/* ------------------------------------------------------------ window --- */

/* SAY-016: the Effect list writes its command, \robot, where the cursor
 * is in the field last typed in (the text if none), as if it had been
 * typed, so that the field shows what was chosen and typed. Turning the
 * list again replaces that command in place, while the field and its
 * cursor are as it left them; "no command" takes it away. name NULL: no
 * command. */
static void write_command(const char *name)
{
    static char line_of[2 * TEXT + 1];
    Object *field = typing == phonemes ? phonemes : text;
    const long room = field == phonemes ? SHOWN : TEXT;
    const char *now = (const char *)get_value(field, MUIA_String_Contents);
    long length, pos, cut, n;

    if (now == NULL)
        now = "";
    length = (long)strlen(now);
    pos = (long)get_value(field, MUIA_String_BufferPos);
    if (pos < 0 || pos > length)
        pos = length;
    cut = 0;
    if (field == wrote_in && pos == wrote_cursor &&
        strcmp(now, wrote_line) == 0) { /* the last one, in place */
        pos = wrote_at;
        cut = wrote_length;
    } else if (name == NULL) {
        return;
    }
    n = pos;
    memcpy(line_of, now, (size_t)pos);
    if (name != NULL) {
        if (length - cut + (long)strlen(name) + 3 > room)
            return; /* no room in the field */
        if (n > 0 && line_of[n - 1] != ' ')
            line_of[n++] = ' ';
        line_of[n++] = '\\';
        strcpy(line_of + n, name);
        n += (long)strlen(name);
        if (pos + cut == length || now[pos + cut] != ' ')
            line_of[n++] = ' ';
    }
    strcpy(line_of + n, now + pos + cut);
    set(field, MUIA_String_Contents, (IPTR)line_of);
    set(field, MUIA_String_BufferPos, n);
    set(window, MUIA_Window_ActiveObject, (IPTR)field);
    ph_mine = field == phonemes; /* the one typed in last (SAY-015) */
    wrote_in = name != NULL ? field : NULL;
    wrote_at = pos;
    wrote_length = n - pos;
    wrote_cursor = n;
    strcpy(wrote_line, line_of);
}

static void read_prefs(void)
{
    static char text_of[BTS_PREFS_ROOM];

    bts_prefs_defaults(&prefs);
    if (gui_read_file(BTS_PREFS_FILE, text_of, sizeof(text_of)))
        bts_prefs_parse(text_of, &prefs);
}

/* The sliders and the voice of here start from the voice of the
 * preferences. */
static void voice_values(void)
{
    const int v = voices.voice[get_value(voice, MUIA_Cycle_Active)];
    const struct bts_voice_prefs *p = &prefs.voices[v];

    set(rate, MUIA_Numeric_Value, p->rate);
    set(pitch, MUIA_Numeric_Value,
        p->pitch == BTS_PREFS_NATURAL ? DEFPITCH : p->pitch);
}

static void switched(void)
{
    const int on = get_value(use_prefs, MUIA_Selected) != 0;

    set(voice, MUIA_Disabled, on);
    set(rate, MUIA_Disabled, on);
    set(pitch, MUIA_Disabled, on);
    if (!speaking())
        set(status, MUIA_Text_Contents,
            (IPTR)(on ? S(MSG_READY) : S(MSG_OWN_VOICE)));
}

static void open_prefs(void)
{
    struct TagItem tags[] = {
        { SYS_Input, 0 },
        { SYS_Output, 0 },
        { SYS_Asynch, TRUE },
        { NP_StackSize, 32768 }, /* as its icon: MUI 5 wants 32000 */
        { TAG_DONE, 0 }
    };

    tags[0].ti_Data = (ULONG)Open((CONST_STRPTR)"NIL:", MODE_OLDFILE);
    tags[1].ti_Data = (ULONG)Open((CONST_STRPTR)"NIL:", MODE_NEWFILE);
    if (SystemTagList((CONST_STRPTR)"SYS:Prefs/BackToSay", tags) == -1) {
        Close((BPTR)tags[0].ti_Data);
        Close((BPTR)tags[1].ti_Data);
    }
}

/* A lock and a name of Workbench, as a path. */
static void add_wb_file(BPTR lock, const char *name)
{
    char path[256];

    if (lock == 0 || name == NULL || name[0] == 0)
        return;
    if (!NameFromLock(lock, (STRPTR)path, sizeof(path)) ||
        !AddPart((STRPTR)path, (CONST_STRPTR)name, sizeof(path)))
        return;
    add_file(path);
}

/* An icon dropped on the window (AppWindow): the text files are read. */
static GUI_HOOK(dropped, IPTR *)
{
    const struct AppMessage *m = (const struct AppMessage *)args[0];
    LONG i;

    (void)hook;
    (void)obj;
    for (i = 0; m != NULL && i < m->am_NumArgs; i++)
        add_wb_file(m->am_ArgList[i].wa_Lock,
                    (const char *)m->am_ArgList[i].wa_Name);
    return 0;
}

static struct Hook drop_hook = { { NULL, NULL },
                                 (ULONG (*)())GUI_ENTRY(dropped), NULL, NULL };

static struct NewMenu menu[] = {
    { NM_TITLE, NULL, 0, 0, 0, 0 },
    { NM_ITEM, NULL, 0, 0, 0, (APTR)ID_GUIDE },
    { NM_ITEM, NULL, (STRPTR)"?", 0, 0, (APTR)ID_ABOUT },
    { NM_ITEM, NULL, 0, 0, 0, (APTR)ID_ABOUT_MUI },
    { NM_ITEM, NM_BARLABEL, 0, 0, 0, 0 },
    { NM_ITEM, NULL, (STRPTR)"Q", 0, 0, (APTR)ID_QUIT },
    { NM_END, NULL, 0, 0, 0, 0 },
};

static Object *button(long id)
{
    return MUI_MakeObject(MUIO_Button, (IPTR)S(id));
}

static void returns(Object *o, ULONG attribute, ULONG value, ULONG id);

/* SAY-015: the Help window, a summary of the Say part of the AmigaGuide
 * (.claude/rules/help.md): use, commands, the phonemes of the narrator and
 * those of espeak-ng. A fixed font, so that the tables line up. */
static void open_help(void)
{
    static const long parts[] = { MSG_HELPTXT_USE, MSG_HELPTXT_COMMANDS,
                                  MSG_HELPTXT_NARRATOR, MSG_HELPTXT_ESPEAK };
    Object *close_b;
    size_t i, n = 0;

    if (help_window == NULL) {
        for (i = 0; i < sizeof(parts) / sizeof(parts[0]); i++)
            n += strlen(S(parts[i])) + 2;
        if (help_text == NULL)
            help_text = bts_alloc(n + 1, 0);
        if (help_text == NULL)
            return;
        help_text[0] = 0;
        for (i = 0; i < sizeof(parts) / sizeof(parts[0]); i++) {
            strcat(help_text, S(parts[i]));
            strcat(help_text, "\n\n");
        }
        close_b = button(MSG_CLOSE);
        help_window = MUI_NewObject(MUIC_Window,
            MUIA_Window_Title, (IPTR)S(MSG_HELP_WINDOW),
            MUIA_Window_ID, MAKE_ID('S', 'A', 'Y', 'H'),
            MUIA_Window_Height, MUIV_Window_Height_Visible(60),
            MUIA_Window_RootObject, (IPTR)MUI_NewObject(MUIC_Group,
                MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Listview,
                    MUIA_Listview_Input, FALSE,
                    MUIA_Listview_List, (IPTR)MUI_NewObject(MUIC_Floattext,
                        MUIA_Frame, MUIV_Frame_ReadList,
                        MUIA_Font, MUIV_Font_Fixed,
                        MUIA_Floattext_Text, (IPTR)help_text,
                        TAG_DONE),
                    TAG_DONE),
                MUIA_Group_Child, (IPTR)close_b,
                TAG_DONE),
            TAG_DONE);
        if (help_window == NULL)
            return;
        DoMethod(app, OM_ADDMEMBER, (IPTR)help_window);
        DoMethod(help_window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
                 (IPTR)app, 2, MUIM_Application_ReturnID, ID_HELP_CLOSE);
        returns(close_b, MUIA_Pressed, FALSE, ID_HELP_CLOSE);
    }
    set(help_window, MUIA_Window_Open, TRUE);
}

static Object *label(long id)
{
    return MUI_MakeObject(MUIO_Label, (IPTR)S(id), MUIO_Label_DoubleFrame);
}

static void returns(Object *o, ULONG attribute, ULONG value, ULONG id)
{
    if (o != NULL)
        DoMethod(o, MUIM_Notify, attribute, value, (IPTR)app, 2,
                 MUIM_Application_ReturnID, id);
}

/* The mouth in a box of its own, centred. */
static Object *mouth_box(void)
{
    return MUI_NewObject(MUIC_Group,
        MUIA_Frame, MUIV_Frame_Group,
        MUIA_Background, MUII_GroupBack,
        MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Rectangle, TAG_DONE),
        MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Group,
            MUIA_Group_Horiz, TRUE,
            MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Rectangle, TAG_DONE),
            MUIA_Group_Child, (IPTR)mouth,
            MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Rectangle, TAG_DONE),
            TAG_DONE),
        MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Rectangle, TAG_DONE),
        TAG_DONE);
}

static Object *make_app(void)
{
    static const long menu_text[] = { MSG_MENU_PROJECT, MSG_MENU_GUIDE,
                                      MSG_MENU_ABOUT, MSG_MENU_ABOUT_MUI, 0,
                                      MSG_MENU_QUIT };
    Object *speak_b, *stop_b, *help_b, *prefs_b;
    size_t i;
    int at = 0;

    for (i = 0; i < sizeof(menu_text) / sizeof(menu_text[0]); i++)
        if (menu_text[i] != 0)
            menu[i].nm_Label = (STRPTR)S(menu_text[i]);
    gui_make_voices(&voices);
    for (i = 0; i < (size_t)voices.count; i++)
        if (voices.voice[i] == prefs.voice)
            at = (int)i;
    mouth_class = MUI_CreateCustomClass(NULL, (ClassID)MUIC_Area, NULL,
                                        sizeof(struct mouth_data),
                                        (APTR)GUI_ENTRY(mouth_dispatch));
    mouth = mouth_class != NULL
                ? NewObject(mouth_class->mcc_Class, NULL, MUIA_ShortHelp,
                            (IPTR)S(MSG_MOUTH), TAG_DONE)
                : NULL;
    text = MUI_MakeObject(MUIO_String, (IPTR)S(MSG_SAY_TEXT), TEXT);
    phonemes = MUI_MakeObject(MUIO_String, (IPTR)S(MSG_PHONEMES), SHOWN);
    as_phonemes = MUI_MakeObject(MUIO_Checkmark, (IPTR)S(MSG_TEXT_PHONEMES));
    voice = MUI_MakeObject(MUIO_Cycle, (IPTR)S(MSG_VOICE),
                           (IPTR)voices.entry);
    use_prefs = MUI_MakeObject(MUIO_Checkmark, (IPTR)S(MSG_PREFS_VOICE));
    rate = MUI_MakeObject(MUIO_Slider, (IPTR)S(MSG_RATE), MINRATE, MAXRATE);
    pitch = MUI_MakeObject(MUIO_Slider, (IPTR)S(MSG_PITCH), MINPITCH,
                           MAXPITCH);
    {
        static const long effect_text[BTS_EFFECTS + 2] = {
            MSG_SAY_NO_COMMAND, MSG_EFFECT_NONE, MSG_EFFECT_ROBOT,
            MSG_EFFECT_RETRO, MSG_EFFECT_ALIEN, MSG_EFFECT_ELVISH,
            MSG_EFFECT_WARRIOR, MSG_EFFECT_GRAVE, MSG_EFFECT_MONDAY,
            MSG_EFFECT_ROCK, MSG_EFFECT_CHILD, MSG_SAY_OWN_EFFECT };

        /* no command, the effects in the order of effects.h, default */
        for (i = 0; i < BTS_EFFECTS + 2; i++)
            effect_entries[i] = S(effect_text[i]);
        effect_entries[BTS_EFFECTS + 2] = NULL;
    }
    effect = MUI_MakeObject(MUIO_Cycle, (IPTR)S(MSG_SAY_EFFECT),
                            (IPTR)effect_entries);
    speak_b = button(MSG_SPEAK);
    stop_b = button(MSG_STOP);
    help_b = button(MSG_HELP_BUTTON);
    prefs_b = button(MSG_PREFERENCES);
    if (text == NULL || voice == NULL || use_prefs == NULL || rate == NULL ||
        pitch == NULL || phonemes == NULL || as_phonemes == NULL ||
        effect == NULL)
        return NULL;
    set(effect, MUIA_ShortHelp, (IPTR)S(MSG_HELP_SAY_EFFECT));
    set(as_phonemes, MUIA_ShortHelp, (IPTR)S(MSG_HELP_TEXT_PHONEMES));
    set(phonemes, MUIA_ShortHelp, (IPTR)S(MSG_HELP_PHONEMES));
    set(text, MUIA_ShortHelp, (IPTR)S(MSG_HELP_SAY_TEXT));
    set(use_prefs, MUIA_ShortHelp, (IPTR)S(MSG_HELP_PREFS_VOICE));
    set(use_prefs, MUIA_Selected, TRUE);
    set(voice, MUIA_Cycle_Active, at);

    app = MUI_NewObject(MUIC_Application,
        MUIA_Application_Title, (IPTR)"Say",
        MUIA_Application_Base, (IPTR)"BACKTOSAY_SAY",
        MUIA_Application_Description, (IPTR)S(MSG_DESCRIPTION),
        MUIA_Application_Window, (IPTR)(window = MUI_NewObject(MUIC_Window,
            MUIA_Window_Title, (IPTR)S(MSG_SAY_TITLE),
            MUIA_Window_ID, MAKE_ID('S', 'A', 'Y', 'W'),
            MUIA_Window_AppWindow, TRUE,
            MUIA_Window_Menustrip, (IPTR)MUI_MakeObject(MUIO_MenustripNM,
                                                        (IPTR)menu, 0),
            MUIA_Window_RootObject, (IPTR)MUI_NewObject(MUIC_Group,
                MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Group,
                    MUIA_Group_Columns, 2,
                    MUIA_Group_Child, (IPTR)label(MSG_SAY_TEXT),
                    MUIA_Group_Child, (IPTR)text,
                    MUIA_Group_Child, (IPTR)label(MSG_PHONEMES),
                    MUIA_Group_Child, (IPTR)phonemes,
                    MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Rectangle,
                        TAG_DONE),
                    MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Group,
                        MUIA_Group_Horiz, TRUE,
                        MUIA_Group_Child, (IPTR)as_phonemes,
                        MUIA_Group_Child,
                            (IPTR)MUI_MakeObject(MUIO_Label,
                                                 (IPTR)S(MSG_TEXT_PHONEMES),
                                                 MUIO_Label_SingleFrame),
                        MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Rectangle,
                            TAG_DONE),
                        TAG_DONE),
                    /* SAY-016: the effect, written as a command */
                    MUIA_Group_Child, (IPTR)label(MSG_SAY_EFFECT),
                    MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Group,
                        MUIA_Group_Horiz, TRUE,
                        MUIA_Group_Child, (IPTR)effect,
                        MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Rectangle,
                            TAG_DONE),
                        TAG_DONE),
                    TAG_DONE),
                MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Group,
                    MUIA_Group_Horiz, TRUE,
                    MUIA_Group_SameSize, TRUE,
                    MUIA_Group_Child, (IPTR)speak_b,
                    MUIA_Group_Child, (IPTR)stop_b,
                    MUIA_Group_Child, (IPTR)help_b,
                    MUIA_Group_Child, (IPTR)prefs_b, TAG_DONE),
                /* the voice, and the mouth on its right */
                MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Group,
                    MUIA_Group_Horiz, TRUE,
                    MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Group,
                        MUIA_Group_Columns, 2,
                        MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Rectangle,
                            TAG_DONE),
                        MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Group,
                            MUIA_Group_Horiz, TRUE,
                            MUIA_Group_Child, (IPTR)use_prefs,
                            MUIA_Group_Child,
                                (IPTR)MUI_MakeObject(MUIO_Label,
                                                     (IPTR)S(MSG_PREFS_VOICE),
                                                     MUIO_Label_SingleFrame),
                            MUIA_Group_Child, (IPTR)MUI_NewObject(
                                MUIC_Rectangle, TAG_DONE),
                            TAG_DONE),
                        MUIA_Group_Child, (IPTR)label(MSG_VOICE),
                        MUIA_Group_Child, (IPTR)voice,
                        MUIA_Group_Child, (IPTR)label(MSG_RATE),
                        MUIA_Group_Child, (IPTR)rate,
                        MUIA_Group_Child, (IPTR)label(MSG_PITCH),
                        MUIA_Group_Child, (IPTR)pitch,
                        TAG_DONE),
                    mouth != NULL ? MUIA_Group_Child : TAG_IGNORE,
                        (IPTR)(mouth != NULL ? mouth_box() : NULL),
                    TAG_DONE),
                MUIA_Group_Child, (IPTR)(status = MUI_NewObject(MUIC_Text,
                    MUIA_Frame, MUIV_Frame_Text,
                    MUIA_Text_Contents, (IPTR)S(MSG_READY), TAG_DONE)),
                TAG_DONE),
            TAG_DONE)),
        TAG_DONE);
    if (app == NULL)
        return NULL;
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (IPTR)app,
             2, MUIM_Application_ReturnID, MUIV_Application_ReturnID_Quit);
    returns(speak_b, MUIA_Pressed, FALSE, ID_SPEAK);
    returns(text, MUIA_String_Acknowledge, MUIV_EveryTime, ID_SPEAK);
    returns(phonemes, MUIA_String_Acknowledge, MUIV_EveryTime, ID_PHONEMES);
    returns(phonemes, MUIA_String_Contents, MUIV_EveryTime, ID_PH_EDITED);
    returns(text, MUIA_String_Contents, MUIV_EveryTime, ID_TEXT_EDITED);
    returns(stop_b, MUIA_Pressed, FALSE, ID_STOP);
    returns(help_b, MUIA_Pressed, FALSE, ID_HELP);
    set(help_b, MUIA_ShortHelp, (IPTR)S(MSG_HELP_HELP));
    /* the Help key opens the same window */
    DoMethod(window, MUIM_Notify, MUIA_Window_InputEvent, (IPTR)"help",
             (IPTR)app, 2, MUIM_Application_ReturnID, ID_HELP);
    returns(prefs_b, MUIA_Pressed, FALSE, ID_PREFS);
    returns(use_prefs, MUIA_Selected, MUIV_EveryTime, ID_SWITCH);
    returns(voice, MUIA_Cycle_Active, MUIV_EveryTime, ID_VOICE);
    returns(effect, MUIA_Cycle_Active, MUIV_EveryTime, ID_EFFECT);
    returns(window, MUIA_Window_ActiveObject, MUIV_EveryTime, ID_ACTIVE);
    DoMethod(window, MUIM_Notify, MUIA_AppMessage, MUIV_EveryTime,
             (IPTR)app, 3, MUIM_CallHook, (IPTR)&drop_hook,
             MUIV_TriggerValue);
    set(window, MUIA_Window_ActiveObject, (IPTR)text);
    return app;
}

static void run(void)
{
    const ULONG speech = 1UL << port->mp_SigBit;
    ULONG signals = 0;

    for (;;) {
        const LONG id = (LONG)DoMethod(app, MUIM_Application_NewInput,
                                       (IPTR)&signals);

        switch (id) {
        case MUIV_Application_ReturnID_Quit:
        case ID_QUIT:
            return;
        case ID_SPEAK: {
            const char *t, *ph;
            int have_ph, ph_edited, text_edited, no_text;

            /* what the user wrote, not the piece of a file; before the
             * field is read: stop() would change it under t */
            own_text_back();
            t = (const char *)get_value(text, MUIA_String_Contents);
            ph = (const char *)get_value(phonemes, MUIA_String_Contents);
            have_ph = ph != NULL && ph[0] != 0;
            /* by the contents, not by notifications, which MUI 5 does not
             * send while one types: what differs from what Say wrote */
            ph_edited = have_ph && strcmp(ph, shown) != 0;
            text_edited = t != NULL && strcmp(t, shown_text) != 0;
            no_text = t == NULL || t[0] == 0;

            /* SAY-015: the text itself as phonemes, to try them; the
             * phonemes written by hand, or with no text, before the text;
             * when both changed, the one typed in last */
            if (get_value(as_phonemes, MUIA_Selected) && !no_text)
                speak_phonemes(t);
            else if (have_ph &&
                     (no_text || (ph_edited && (!text_edited || ph_mine))))
                speak_phonemes(ph);
            else
                speak_text(t);
            break;
        }
        case ID_PH_EDITED:
            ph_mine = 1;
            break;
        case ID_ACTIVE: { /* the last field typed in */
            const Object *o =
                (const Object *)get_value(window, MUIA_Window_ActiveObject);

            if (o == text || o == phonemes)
                typing = (Object *)o;
            break;
        }
        case ID_TEXT_EDITED:
            ph_mine = 0;
            break;
        case ID_PHONEMES:
            own_text_back();
            speak_phonemes(
                (const char *)get_value(phonemes, MUIA_String_Contents));
            break;
        case ID_STOP:
            stop();
            own_text_back();
            set(status, MUIA_Text_Contents, (IPTR)S(MSG_READY));
            break;
        case ID_HELP:
            open_help();
            break;
        case ID_HELP_CLOSE:
            if (help_window != NULL)
                set(help_window, MUIA_Window_Open, FALSE);
            break;
        case ID_PREFS:
            open_prefs();
            break;
        case ID_SWITCH:
            switched();
            break;
        case ID_VOICE:
            voice_values();
            break;
        case ID_GUIDE:
            gui_guide(app, window);
            break;
        case ID_ABOUT:
            gui_about(app, window);
            break;
        case ID_ABOUT_MUI:
            DoMethod(app, MUIM_Application_AboutMUI, (IPTR)window);
            break;
        case ID_EFFECT: {
            const long e = (long)get_value(effect, MUIA_Cycle_Active) - 1;

            write_command(e < 0 ? NULL
                          : e < BTS_EFFECTS ? bts_effect_names[e]
                                            : BTS_EFFECT_OWN_NAME);
            break;
        }
        }
        if (signals != 0) {
            signals = Wait(signals | speech | SIGBREAKF_CTRL_C);
            if (signals & SIGBREAKF_CTRL_C)
                return;
        }
        replies();
    }
}

static int open_speech(void)
{
    int i;

    port = bts_new_port();
    if (port == NULL)
        return 0;
    for (i = 0; i < 2; i++)
        io[i] = (struct bts_narrator_rb *)bts_new_io(
            port, sizeof(struct bts_narrator_rb));
    read_io = (struct mouth_rb *)bts_new_io(port,
                                                 sizeof(struct mouth_rb));
    if (io[0] == NULL || io[1] == NULL || read_io == NULL)
        return 0;
    io[0]->nr.flags = NDF_BTSIORB;
    if (OpenDevice((CONST_STRPTR)"narrator.device", BTS_NARRATOR_TEXT_UNIT,
                   (struct IORequest *)io[0], 0) != 0)
        return 0;
    opened = 1;
    {
        static UBYTE masks[] = { 3, 5, 10, 12 };

        io[0]->nr.ch_masks = masks;
        io[0]->nr.nm_masks = sizeof(masks);
    }
    CopyMem(io[0], io[1], sizeof(*io[0]));
    /* unit 0 for the phonemes of the field; without it they are only
     * shown */
    ph_io = (struct narrator_rb *)bts_new_io(port,
                                                  sizeof(struct narrator_rb));
    if (ph_io != NULL &&
        OpenDevice((CONST_STRPTR)"narrator.device", 0,
                   (struct IORequest *)ph_io, 0) == 0) {
        static UBYTE masks0[] = { 3, 5, 10, 12 };

        ph_io->ch_masks = masks0;
        ph_io->nm_masks = sizeof(masks0);
        ph_opened = 1;
    }
    return 1;
}

static void close_speech(void)
{
    int i;

    if (opened) {
        stop();
        CloseDevice((struct IORequest *)io[0]);
    }
    opened = 0;
    if (ph_opened)
        CloseDevice((struct IORequest *)ph_io);
    ph_opened = 0;
    if (ph_io != NULL)
        bts_free_io((struct IORequest *)ph_io);
    ph_io = NULL;
    for (i = 0; i < 2; i++)
        if (io[i] != NULL)
            bts_free_io((struct IORequest *)io[i]);
    if (read_io != NULL)
        bts_free_io((struct IORequest *)read_io);
    if (port != NULL)
        bts_free_port(port);
    io[0] = io[1] = NULL;
    read_io = NULL;
    port = NULL;
}

static int libraries_open(void);
static void libraries_close(void);
static struct WBStartup *startup;
static struct Task *parent;

/* In a process of its use_prefs, with the stack MUI wants. */
static void gui_process(void)
{
    LONG i;

    if (!libraries_open()) {
        libraries_close();
        Forbid();
        Signal(parent, SIGF_SINGLE);
        return;
    }
    busy[0] = busy[1] = reading = next = opened = 0;
    ph_busy = ph_opened = ph_mine = 0;
    shown[0] = shown_text[0] = own_text[0] = 0;
    showing_file = 0;
    ph_io = NULL;
    file = 0;
    waiting = 0;
    queued = NULL;
    read_prefs();
    if (!open_speech()) {
        struct EasyStruct es = { 0 }; /* AmigaOS 4 has more fields */

        es.es_StructSize = sizeof(es);

        es.es_Title = (STRPTR)"Say";
        es.es_TextFormat = (STRPTR)S(MSG_NO_SPEECH);
        es.es_GadgetFormat = (STRPTR)S(MSG_OK);
        if (es.es_GadgetFormat[0] == '_')
            es.es_GadgetFormat++;
        EasyRequestArgs(NULL, &es, NULL, NULL);
    } else if (make_app() != NULL) {
        switched();
        voice_values();
        set(window, MUIA_Window_Open, TRUE);
        if (get_value(window, MUIA_Window_Open)) {
            /* SAY-015: the text files given to Say from Workbench */
            for (i = 1; startup != NULL && i < startup->sm_NumArgs; i++)
                add_wb_file(startup->sm_ArgList[i].wa_Lock,
                            (const char *)startup->sm_ArgList[i].wa_Name);
            run();
        }
        set(window, MUIA_Window_Open, FALSE);
        stop();
        MUI_DisposeObject(app);
        /* its objects are gone: stop() and shape() must not touch them */
        window = text = voice = use_prefs = rate = pitch = phonemes =
            status = mouth = as_phonemes = typing = effect = wrote_in =
                help_window = NULL;
        FreeVec(help_text);
        help_text = NULL;
    }
    app = NULL;
    close_speech();
    if (mouth_class != NULL)
        MUI_DeleteCustomClass(mouth_class);
    mouth_class = NULL;
    mouth = NULL;
    gui_end();
    libraries_close();
    Forbid(); /* the code stays until Say has the signal and goes on */
    Signal(parent, SIGF_SINGLE);
}

/* The libraries of the window. MUI keeps what a task opens with that
 * task: the process that uses MUI must be the one that opened it. */
static int libraries_open(void)
{
    IntuitionBase = (void *)OpenLibrary((CONST_STRPTR)"intuition.library", 37);
    GfxBase = (void *)OpenLibrary((CONST_STRPTR)"graphics.library", 37);
    LocaleBase = (void *)OpenLibrary((CONST_STRPTR)"locale.library", 38);
    UtilityBase = (void *)OpenLibrary((CONST_STRPTR)"utility.library", 37);
    MUIMasterBase = OpenLibrary((CONST_STRPTR)MUIMASTER_NAME, 19);
    gui_interfaces();
#ifdef __amigaos4__
    IUtility = UtilityBase != NULL
                   ? (struct UtilityIFace *)GetInterface(
                         UtilityBase, (CONST_STRPTR)"main", 1, NULL)
                   : NULL;
#endif
    gui_open_catalog();
    return IntuitionBase != NULL && GfxBase != NULL && UtilityBase != NULL &&
           MUIMasterBase != NULL;
}

static void libraries_close(void)
{
    gui_close_catalog();
    gui_drop_interfaces();
#ifdef __amigaos4__
    if (IUtility != NULL)
        DropInterface((struct Interface *)IUtility);
    IUtility = NULL;
#endif
    if (MUIMasterBase != NULL)
        CloseLibrary(MUIMasterBase);
    if (LocaleBase != NULL)
        CloseLibrary((struct Library *)LocaleBase);
    if (UtilityBase != NULL)
        CloseLibrary((struct Library *)UtilityBase);
    if (GfxBase != NULL)
        CloseLibrary((struct Library *)GfxBase);
    if (IntuitionBase != NULL)
        CloseLibrary((struct Library *)IntuitionBase);
    MUIMasterBase = NULL;
    LocaleBase = NULL;
    UtilityBase = NULL;
    GfxBase = NULL;
    IntuitionBase = NULL;
}

int say_window(struct WBStartup *wb)
{
    struct Process *child;
    int done = 0;

    if (libraries_open()) {
        struct TagItem tags[] = {
            { NP_Entry, (ULONG)gui_process },
#ifdef __MORPHOS__
            { NP_CodeType, CODETYPE_PPC }, /* native code */
            { NP_PPCStackSize, STACK },
#endif
            { NP_StackSize, STACK },
            { NP_Name, (ULONG)"Say" },
            /* above the worker when it is ahead (0), below it when it is
             * behind (10): the mouth follows the voice, and the voice
             * never waits for the window */
            { NP_Priority, 1 },
            { TAG_DONE, 0 }
        };

        libraries_close(); /* the window opens its own */
        startup = wb;
        parent = FindTask(NULL);
        SetSignal(0, SIGF_SINGLE);
        child = CreateNewProc(tags);
        if (child != NULL) {
            Wait(SIGF_SINGLE);
            done = 1;
        }
        return done;
    }
    if (wb != NULL && IntuitionBase != NULL) {
        /* gui.md: from Workbench without MUI, what to install */
        struct EasyStruct es = { 0 }; /* AmigaOS 4 has more fields */

        es.es_StructSize = sizeof(es);

        es.es_Title = (STRPTR)"Say";
        es.es_TextFormat = (STRPTR)S(MSG_SAY_NO_MUI);
        es.es_GadgetFormat = (STRPTR)S(MSG_OK);
        if (es.es_GadgetFormat[0] == '_')
            es.es_GadgetFormat++;
        EasyRequestArgs(NULL, &es, NULL, NULL);
        done = 1;
    }
    libraries_close();
    return done;
}
