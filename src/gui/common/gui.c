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

#include <dos/dos.h>
#include <dos/dostags.h>
#include <graphics/gfxbase.h>
#include <intuition/intuition.h>
#include <libraries/iffparse.h>
#include <libraries/locale.h>
#include <libraries/mui.h>

#include <clib/alib_protos.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/locale.h>
/* MUI_NewObject() as a function (libmui): as a macro it cannot hold the
 * End of the objects inside it */
#define NO_INLINE_STDARG
#if __has_include(<proto/muimaster.h>)
#include <proto/muimaster.h>
#else
#include <proto/muimaster_lib.h>
#endif

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "ball.h"
/* OS4 and MorphOS: the animated boing of boing.c, the thanks in another
 * order at each opening (rule gui.md); the 68k keeps the still ball. */
#if defined(__amigaos4__) || defined(__MORPHOS__)
#define GUI_ANIMATED 1
#endif
#include "credits.h"
#include "gui.h"
#include "prefs.h"
#include "prefs_strings.h"
#include "version.h"

static struct Catalog *catalog;

void gui_open_catalog(void)
{
    if (LocaleBase != NULL)
        catalog = OpenCatalog(NULL, (STRPTR)"BackToSay.catalog",
                              OC_BuiltInLanguage, (IPTR)"english", TAG_DONE);
}

void gui_close_catalog(void)
{
    if (catalog != NULL)
        CloseCatalog(catalog);
    catalog = NULL;
}

const char *S(long id)
{
    const char *english = "";
    size_t i;

    for (i = 0; i < sizeof(bts_strings) / sizeof(bts_strings[0]); i++)
        if (bts_strings[i].id == id)
            english = bts_strings[i].text;
    if (catalog != NULL)
        return (const char *)GetCatalogStr(catalog, id, (STRPTR)english);
    return english;
}

IPTR get_value(Object *o, ULONG attribute)
{
    IPTR value = 0;

    get(o, attribute, &value);
    return value;
}

int gui_read_file(const char *name, char *to, int room)
{
    BPTR fh = Open((CONST_STRPTR)name, MODE_OLDFILE);
    LONG got;

    to[0] = 0;
    if (fh == 0)
        return 0;
    got = Read(fh, to, room - 1);
    Close(fh);
    to[got > 0 ? got : 0] = 0;
    return got >= 0;
}

int gui_installed(int language)
{
    char name[48];
    BPTR lock;

    if (language == BTS_ENGLISH)
        return 1;
    if (language < 0 || language >= BTS_LANGUAGES)
        return 0;
    snprintf(name, sizeof(name), BTS_PACKS "%s",
             bts_languages[language].code);
    lock = Lock((CONST_STRPTR)name, SHARED_LOCK);
    if (lock != 0)
        UnLock(lock);
    return lock != 0;
}

/* As the worker does (settings.c): the first Locale language of ours. */
int gui_system_language(void)
{
    static int found = -2;
    struct Locale *locale;
    int i;

    if (found != -2)
        return found;
    found = -1;
    if (LocaleBase == NULL)
        return found;
    locale = OpenLocale(NULL);
    for (i = 0; locale != NULL && i < 10 && found < 0; i++)
        if (locale->loc_PrefLanguages[i] != NULL)
            found = bts_language_of_locale(
                (const char *)locale->loc_PrefLanguages[i]);
    if (locale != NULL)
        CloseLocale(locale);
    return found;
}

void gui_make_voices(struct gui_voices *v)
{
    int language, female;

    v->count = 0;
    for (language = BTS_SYSTEM; language < BTS_LANGUAGES; language++) {
        if (language != BTS_SYSTEM && !gui_installed(language))
            continue;
        for (female = 0; female < 2; female++) {
            const char *name = language == BTS_SYSTEM
                                   ? S(MSG_SYSTEM_LANGUAGE)
                                   : S(MSG_LANG_EN + language);

            snprintf(v->text[v->count], sizeof(v->text[0]),
                     S(female ? MSG_ENTRY_FEMALE : MSG_ENTRY_MALE), name);
            v->entry[v->count] = v->text[v->count];
            v->voice[v->count++] = bts_voice_index(language, female);
        }
    }
    v->entry[v->count] = NULL;
}

void gui_sample(int voice, char *to, int room)
{
    const int language = bts_prefs_language(voice, gui_system_language());
    char name[48], text[600];
    const char *s;

    snprintf(to, (size_t)room, "%s",
             "Hello, I am BackToSay, the new voice of your Amiga.");
    snprintf(name, sizeof(name), BTS_PACKS "%s",
             bts_languages[language].code);
    if (!gui_read_file(name, text, sizeof(text)))
        return;
    for (s = text; *s; s++)
        if ((s == text || s[-1] == '\n') && strncmp(s, "SAMPLE=", 7) == 0) {
            size_t n = strcspn(s + 7, "\n");

            if (n >= (size_t)room)
                n = (size_t)room - 1;
            memcpy(to, s + 7, n);
            to[n] = 0;
            return;
        }
}

/* The boing ball: a small MUI class that draws ball.h, row by row, one
 * RectFill for each run of a colour. Drawn only when MUI asks: it never
 * moves on 68k. */
/* graphics.library's own choice (V39): the nearest colour of the screen,
 * shared, which every palette has. MUI_ObtainPen() of MUI 5 gives a pen
 * with flags in its upper half, and pen 0 when it has none to give. */
LONG gui_pen(Object *obj, ULONG rgb)
{
    struct ColorMap *cm = _screen(obj)->ViewPort.ColorMap;

    if (((struct Library *)GfxBase)->lib_Version < 39 || cm == NULL)
        return -1;
    return ObtainBestPenA(cm, (rgb >> 16 & 0xff) * 0x01010101UL,
                          (rgb >> 8 & 0xff) * 0x01010101UL,
                          (rgb & 0xff) * 0x01010101UL, NULL);
}

void gui_pen_free(Object *obj, LONG pen)
{
    if (pen >= 0)
        ReleasePen(_screen(obj)->ViewPort.ColorMap, (ULONG)pen);
}

#ifndef GUI_ANIMATED /* the still ball, 68k */
struct ball_data {
    LONG red, white; /* pens, -1 if none */
};

static void ball_draw(Object *obj, const struct ball_data *d)
{
    struct RastPort *rp = _rp(obj);
    const int left = _mleft(obj) + (_mwidth(obj) - BALL_SIZE) / 2;
    const int top = _mtop(obj) + (_mheight(obj) - BALL_SIZE) / 2;
    int x, y;

    /* never outside the box: RectFill would write outside the window */
    if (_mwidth(obj) < BALL_SIZE || _mheight(obj) < BALL_SIZE)
        return;
    for (y = 0; y < BALL_SIZE; y++) {
        for (x = 0; x < BALL_SIZE;) {
            const int i = y * BALL_SIZE + x;
            const int c = ball[i / 4] >> (6 - 2 * (i % 4)) & 3;
            int end = x + 1;

            while (end < BALL_SIZE) {
                const int j = y * BALL_SIZE + end;

                if ((ball[j / 4] >> (6 - 2 * (j % 4)) & 3) != c)
                    break;
                end++;
            }
            if (c != 0) {
                const LONG pen = c == 1 ? d->red : d->white;

                /* without a pen of its own: the colours of MUI */
                SetAPen(rp, pen >= 0 ? (ULONG)pen
                                     : _pens(obj)[c == 1 ? MPEN_FILL
                                                         : MPEN_SHINE]);
                RectFill(rp, left + x, top + y, left + end - 1, top + y);
            }
            x = end;
        }
    }
}

#endif

#ifdef __amigaos4__
struct IntuitionIFace *IIntuition;
struct GraphicsIFace *IGraphics;
struct LocaleIFace *ILocale;
struct MUIMasterIFace *IMUIMaster;

static void *main_interface(struct Library *base)
{
    return base != NULL ? GetInterface(base, (CONST_STRPTR)"main", 1, NULL)
                        : NULL;
}

static void drop(void *interface)
{
    if (interface != NULL)
        DropInterface((struct Interface *)interface);
}

/* Each program opens the bases it needs (those it does not stay NULL);
 * utility.library is its own: clib4 opens it for the preferences. */
void gui_interfaces(void)
{
    IIntuition = main_interface(IntuitionBase);
    IGraphics = main_interface(GfxBase);
    ILocale = main_interface(LocaleBase);
    IMUIMaster = main_interface(MUIMasterBase);
}

void gui_drop_interfaces(void)
{
    drop(IMUIMaster);
    drop(ILocale);
    drop(IGraphics);
    drop(IIntuition);
    IIntuition = NULL;
    IGraphics = NULL;
    ILocale = NULL;
    IMUIMaster = NULL;
}
#endif

#ifndef GUI_ANIMATED /* the still ball, 68k */
static GUI_DISPATCHER(ball_dispatch)
{
    struct ball_data *d;
    ULONG result;

    switch (msg->MethodID) {
    case OM_NEW:
        result = DoSuperMethodA(cl, obj, msg);
        if (result != 0) {
            d = INST_DATA(cl, (Object *)result);
            d->red = d->white = -1;
        }
        return result;
    case MUIM_Setup:
        if (!DoSuperMethodA(cl, obj, msg))
            return FALSE;
        d = INST_DATA(cl, obj);
        d->red = gui_pen(obj, 0xff0000);
        d->white = gui_pen(obj, 0xffffff);
        return TRUE;
    case MUIM_Cleanup:
        d = INST_DATA(cl, obj);
        gui_pen_free(obj, d->red);
        gui_pen_free(obj, d->white);
        d->red = d->white = -1;
        return DoSuperMethodA(cl, obj, msg);
    case MUIM_AskMinMax: {
        /* MUI 5 asks a subclass with no MinMaxInfo, and keeps the sizes in
         * the area data instead; MUI 3 and Zune give the pointer */
        struct MUI_MinMax *m = ((struct MUIP_AskMinMax *)msg)->MinMaxInfo;

        DoSuperMethodA(cl, obj, msg);
        if (m == NULL)
            m = &muiAreaData(obj)->mad_MinMax;
        m->MinWidth += BALL_SIZE;
        m->DefWidth += BALL_SIZE;
        m->MaxWidth += BALL_SIZE;
        m->MinHeight += BALL_SIZE;
        m->DefHeight += BALL_SIZE;
        m->MaxHeight += BALL_SIZE;
        return 0;
    }
    case MUIM_Draw:
        DoSuperMethodA(cl, obj, msg);
        if (((struct MUIP_Draw *)msg)->flags & MADF_DRAWOBJECT)
            ball_draw(obj, INST_DATA(cl, obj));
        return 0;
    }
    return DoSuperMethodA(cl, obj, msg);
}

#endif

static struct MUI_CustomClass *ball_class;
static Object *about_window, *thanks_window, *credits_window;
static char about_text[600], thanks_text[800], credits_text[1600];

static Object *close_button(Object *window)
{
    Object *b = MUI_MakeObject(MUIO_Button, (IPTR)S(MSG_CLOSE));

    if (b != NULL)
        DoMethod(b, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)window, 3,
                 MUIM_Set, MUIA_Window_Open, FALSE);
    return b;
}

static void closes(Object *window)
{
    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE,
             (IPTR)window, 3, MUIM_Set, MUIA_Window_Open, FALSE);
}

/* The pictures of the About window, installed with the voice data: the
 * logo of the author and the icons of its links. Datatypes read them
 * (Dtpic: MUI and Zune); without the file, a datatype for it or the
 * class, there is no picture and the window is the same without it. */
#define LOGO_FILE "LIBS:BackToSay/VagaPPC.iff"
#define MAIL_ICON "LIBS:BackToSay/mail.png"
#define DONATE_ICON "LIBS:BackToSay/kofi.png"
#define BOING_ICON "LIBS:BackToSay/emoticon_boing.png"

static Object *picture(const char *file)
{
    BPTR lock = Lock((CONST_STRPTR)file, SHARED_LOCK);

    if (lock == 0)
        return NULL;
    UnLock(lock);
    return MUI_NewObject(MUIC_Dtpic, MUIA_Dtpic_Name, (IPTR)file, TAG_DONE);
}

/* A link of the About window was pressed: its address goes to OpenURL
 * (openurl.library, which hands it to the browser or the mail program of
 * its preferences), else to the URL: device of AmigaOS 4. */
static GUI_HOOK(open_link, IPTR *)
{
    const char *url = (const char *)args[0];
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR window = me->pr_WindowPtr;
    char command[160];
    struct TagItem tags[] = {
        { SYS_Input, 0 },
        { SYS_Output, 0 },
        { TAG_DONE, 0 }
    };
    LONG rc;
    BPTR file;

    (void)hook;
    snprintf(command, sizeof(command), "OpenURL \"%s\"", url);
    tags[0].ti_Data = (ULONG)Open((CONST_STRPTR)"NIL:", MODE_OLDFILE);
    tags[1].ti_Data = (ULONG)Open((CONST_STRPTR)"NIL:", MODE_NEWFILE);
    rc = SystemTagList((CONST_STRPTR)command, tags);
    /* a command that ran to its end leaves its streams to the caller */
    if (tags[0].ti_Data != 0)
        Close((BPTR)tags[0].ti_Data);
    if (tags[1].ti_Data != 0)
        Close((BPTR)tags[1].ti_Data);
    if (rc == 0)
        return 0;
    snprintf(command, sizeof(command), "URL:%s", url);
    me->pr_WindowPtr = (APTR)-1; /* no "insert volume URL:" */
    file = Open((CONST_STRPTR)command, MODE_OLDFILE);
    me->pr_WindowPtr = window;
    if (file != 0) {
        Close(file);
        return 0;
    }
    MUI_Request(_app(obj), NULL, 0, (STRPTR)S(MSG_ABOUT_TITLE),
                (STRPTR)S(MSG_OK), (STRPTR)S(MSG_NO_URL), (IPTR)url);
    return 0;
}

static struct Hook link_hook = { { NULL, NULL },
                                 (ULONG (*)())GUI_ENTRY(open_link), NULL,
                                 NULL };

/* Text that does not grow with the window. */
static Object *label(const char *text)
{
    return MUI_NewObject(MUIC_Text, MUIA_Text_Contents, (IPTR)text,
                         MUIA_Text_SetMax, TRUE, TAG_DONE);
}

/* Underlined text that opens url (a constant) when pressed. */
static Object *link(const char *text, const char *url)
{
    char shown[96];
    Object *o;

    snprintf(shown, sizeof(shown), "\33u%s", text);
    o = MUI_NewObject(MUIC_Text, MUIA_Text_Contents, (IPTR)shown,
                      MUIA_Text_SetMax, TRUE,
                      MUIA_InputMode, MUIV_InputMode_RelVerify, TAG_DONE);
    if (o != NULL)
        DoMethod(o, MUIM_Notify, MUIA_Pressed, FALSE, MUIV_Notify_Self, 3,
                 MUIM_CallHook, (IPTR)&link_hook, (IPTR)url);
    return o;
}

/* A centred row: an icon, then up to two objects; any may be NULL. */
static Object *row(Object *icon, Object *a, Object *b)
{
    return MUI_NewObject(MUIC_Group,
        MUIA_Group_Horiz, TRUE,
        MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Rectangle, TAG_DONE),
        icon != NULL ? MUIA_Group_Child : TAG_IGNORE, (IPTR)icon,
        a != NULL ? MUIA_Group_Child : TAG_IGNORE, (IPTR)a,
        b != NULL ? MUIA_Group_Child : TAG_IGNORE, (IPTR)b,
        MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Rectangle, TAG_DONE),
        TAG_DONE);
}

/* Each line of text centred: MUI keeps the alignment of a line only. */
static size_t centred_lines(char *to, size_t room, const char *text)
{
    size_t n = 0;

    if (room == 0)
        return 0;
    for (;;) {
        if (n + 2 < room) {
            to[n++] = '\33';
            to[n++] = 'c';
        }
        while (*text != 0 && *text != '\n' && n + 1 < room)
            to[n++] = *text++;
        if (*text != '\n' || n + 1 >= room)
            break;
        to[n++] = *text++;
    }
    to[n] = 0;
    return n;
}

/* An object centred in a row of its own. */
static Object *centred(Object *o)
{
    return MUI_NewObject(MUIC_Group,
        MUIA_Group_Horiz, TRUE,
        MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Rectangle, TAG_DONE),
        MUIA_Group_Child, (IPTR)o,
        MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Rectangle, TAG_DONE),
        TAG_DONE);
}

static Object *ball_object(void)
{
    if (ball_class == NULL)
#ifdef GUI_ANIMATED
        ball_class = gui_boing_class();
#else
        ball_class = MUI_CreateCustomClass(
            NULL, (ClassID)MUIC_Area, NULL, sizeof(struct ball_data),
            (APTR)GUI_ENTRY(ball_dispatch));
#endif
    return ball_class != NULL ? NewObject(ball_class->mcc_Class, NULL, TAG_DONE)
                              : NULL;
}

/* Text added at n of to, cut where room ends: the new n, never past the
 * room (snprintf gives the length the whole text would have had). */
static size_t add(char *to, size_t room, size_t n, const char *format, ...)
    __attribute__((format(printf, 4, 5)));
static size_t add(char *to, size_t room, size_t n, const char *format, ...)
{
    va_list args;
    int count;

    if (room == 0 || n >= room - 1)
        return n;
    va_start(args, format);
    count = vsnprintf(to + n, room - n, format, args);
    va_end(args);
    if (count < 0)
        return n;
    n += (size_t)count;
    return n < room ? n : room - 1;
}

/* The nicks and reasons, in thanks_text: in their order, or shuffled. */
static void thanks_fill(int shuffle)
{
    enum { COUNT = sizeof(thanks) / sizeof(thanks[0]) };
    int order[COUNT];
    size_t i, n = 0;

    for (i = 0; i < COUNT; i++)
        order[i] = (int)i;
    if (shuffle) { /* from the clock */
        struct DateStamp now;
        ULONG seed;

        DateStamp(&now);
        seed = (ULONG)now.ds_Tick * 2654435761UL +
               (ULONG)now.ds_Minute * 40503UL + 1;
        for (i = COUNT - 1; i > 0; i--) {
            const size_t k = (size_t)((seed = seed * 1103515245UL + 12345UL)
                                      >> 16) % (i + 1);
            const int t = order[i];

            order[i] = order[k];
            order[k] = t;
        }
    }
    thanks_text[0] = 0;
    for (i = 0; i < COUNT; i++)
        n = add(thanks_text, sizeof(thanks_text), n, "%s\33b%s\33n: %s",
                i > 0 ? "\n" : "", thanks[order[i]].nick,
                S(thanks[order[i]].reason));
}

#ifdef GUI_ANIMATED
static Object *thanks_list;

/* The window opens: the thanks in a new order. */
static GUI_HOOK(thanks_shuffle, IPTR *)
{
    (void)hook;
    (void)obj;
    (void)args;
    thanks_fill(1);
    set(thanks_list, MUIA_Text_Contents, (IPTR)thanks_text);
    return 0;
}

static struct Hook shuffle_hook = { { NULL, NULL },
                                    (ULONG (*)())GUI_ENTRY(thanks_shuffle),
                                    NULL, NULL };
#endif

static void make_thanks(Object *app)
{
    Object *group, *button, *list, *ball = ball_object();

    thanks_fill(0);
    thanks_window = MUI_NewObject(MUIC_Window,
        MUIA_Window_Title, (IPTR)S(MSG_THANKS_TITLE),
        MUIA_Window_ID, MAKE_ID('T', 'H', 'N', 'K'),
        MUIA_Window_RootObject, (IPTR)(group = MUI_NewObject(MUIC_Group,
#ifdef GUI_ANIMATED
            /* the field grows with the window */
            ball != NULL ? MUIA_Group_Child : TAG_IGNORE, (IPTR)ball,
#else
            ball != NULL ? MUIA_Group_Child : TAG_IGNORE,
                (IPTR)(ball != NULL ? centred(ball) : NULL),
#endif
            MUIA_Group_Child, (IPTR)(list = MUI_NewObject(MUIC_Text,
                MUIA_Frame, MUIV_Frame_Text,
                MUIA_Text_Contents, (IPTR)thanks_text, TAG_DONE)),
            TAG_DONE)),
        TAG_DONE);
    if (thanks_window == NULL)
        return;
    button = close_button(thanks_window);
    if (button != NULL)
        DoMethod(group, OM_ADDMEMBER, (IPTR)button);
    closes(thanks_window);
#ifdef GUI_ANIMATED
    thanks_list = list;
    DoMethod(thanks_window, MUIM_Notify, MUIA_Window_Open, TRUE,
             MUIV_Notify_Self, 2, MUIM_CallHook, (IPTR)&shuffle_hook);
#else
    (void)list;
#endif
    DoMethod(app, OM_ADDMEMBER, (IPTR)thanks_window);
}

/* The programs we are built on, and the license. */
static void make_credits(Object *app)
{
    Object *group;
    size_t i, n;

    credits_text[0] = 0;
    n = add(credits_text, sizeof(credits_text), 0, "%s\n",
            S(MSG_CREDITS_BUILT));
    for (i = 0; i < sizeof(credits) / sizeof(credits[0]); i++)
        n = add(credits_text, sizeof(credits_text), n, "\n\33b%s\33n: %s",
                credits[i].name, S(credits[i].what));
    add(credits_text, sizeof(credits_text), n, "\n\n%s\n\n%s",
        S(MSG_ABOUT_LICENSE), S(MSG_ABOUT_CONTACTS));
    credits_window = MUI_NewObject(MUIC_Window,
        MUIA_Window_Title, (IPTR)S(MSG_CREDITS_TITLE),
        MUIA_Window_ID, MAKE_ID('C', 'R', 'E', 'D'),
        MUIA_Window_RootObject, (IPTR)(group = MUI_NewObject(MUIC_Group,
            MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Text,
                MUIA_Frame, MUIV_Frame_Text,
                MUIA_Text_Contents, (IPTR)credits_text, TAG_DONE),
            TAG_DONE)),
        TAG_DONE);
    if (credits_window == NULL)
        return;
    DoMethod(group, OM_ADDMEMBER,
             (IPTR)row(NULL, close_button(credits_window), NULL));
    closes(credits_window);
    DoMethod(app, OM_ADDMEMBER, (IPTR)credits_window);
}

/* As the About window of VFM: all centred, the author, the license and
 * its credits, the mail, the thanks, the donations. */
static void make_about(Object *app)
{
    char languages[200], text[400], by[120];
    Object *group, *thanks_button, *credits_button, *logo;
    size_t n = 0;
    int l;

    languages[0] = 0;
    for (l = 0; l < BTS_LANGUAGES; l++)
        if (gui_installed(l))
            n = add(languages, sizeof(languages), n, "%s%s",
                    n > 0 ? ", " : "", S(MSG_LANG_EN + l));
    snprintf(by, sizeof(by), "%s \33b%s\33n %s", S(MSG_ABOUT_BY),
             BTS_AUTHOR, BTS_AUTHOR_NAME);
    text[0] = 0;
    n = add(text, sizeof(text), 0, "\33bBackToSay\33n\n%s\n%s\n\n%s\n",
            BTS_VERSION_TEXT, by, S(MSG_ABOUT_TEXT));
    n = add(text, sizeof(text), n, S(MSG_ABOUT_LANGUAGES), languages);
    add(text, sizeof(text), n, "\n\nGNU General Public License v3 or later");
    centred_lines(about_text, sizeof(about_text), text);
    logo = picture(LOGO_FILE);
    thanks_button = MUI_MakeObject(MUIO_Button, (IPTR)S(MSG_THANKS_BUTTON));
    credits_button = MUI_MakeObject(MUIO_Button, (IPTR)S(MSG_CREDITS_BUTTON));
    about_window = MUI_NewObject(MUIC_Window,
        MUIA_Window_Title, (IPTR)S(MSG_ABOUT_TITLE),
        MUIA_Window_ID, MAKE_ID('A', 'B', 'O', 'T'),
        MUIA_Window_RootObject, (IPTR)(group = MUI_NewObject(MUIC_Group,
            logo != NULL ? MUIA_Group_Child : TAG_IGNORE,
                (IPTR)(logo != NULL ? centred(logo) : NULL),
            MUIA_Group_Child, (IPTR)MUI_NewObject(MUIC_Text,
                MUIA_Text_Contents, (IPTR)about_text, TAG_DONE),
            /* under the license, which it shows whole */
            MUIA_Group_Child, (IPTR)row(NULL, credits_button, NULL),
            MUIA_Group_Child, (IPTR)row(picture(MAIL_ICON),
                label(S(MSG_ABOUT_MAIL)), link(BTS_MAIL, BTS_MAIL_URL)),
            MUIA_Group_Child, (IPTR)row(picture(BOING_ICON), thanks_button,
                NULL),
            MUIA_Group_Child, (IPTR)row(picture(DONATE_ICON),
                label(S(MSG_ABOUT_DONATE)),
                link(BTS_DONATE_URL, BTS_DONATE_URL)),
            TAG_DONE)),
        TAG_DONE);
    if (about_window == NULL)
        return;
    DoMethod(group, OM_ADDMEMBER,
             (IPTR)row(NULL, close_button(about_window), NULL));
    closes(about_window);
    DoMethod(app, OM_ADDMEMBER, (IPTR)about_window);
    make_thanks(app);
    make_credits(app);
    if (thanks_button != NULL && thanks_window != NULL)
        DoMethod(thanks_button, MUIM_Notify, MUIA_Pressed, FALSE,
                 (IPTR)thanks_window, 3, MUIM_Set, MUIA_Window_Open, TRUE);
    if (credits_button != NULL && credits_window != NULL)
        DoMethod(credits_button, MUIM_Notify, MUIA_Pressed, FALSE,
                 (IPTR)credits_window, 3, MUIM_Set, MUIA_Window_Open, TRUE);
}

/* Whether a file is there, with no "insert volume" requester when HELP:
 * is not assigned. */
static int file_exists(const char *name)
{
    struct Process *me = (struct Process *)FindTask(NULL);
    APTR window = me->pr_WindowPtr;
    BPTR lock;

    me->pr_WindowPtr = (APTR)-1;
    lock = Lock((CONST_STRPTR)name, SHARED_LOCK);
    me->pr_WindowPtr = window;
    if (lock == 0)
        return 0;
    UnLock(lock);
    return 1;
}

/* The guide in place/<language>/, for one language of the Locale: by the
 * name the Locale gives, then by the other names of the same language of
 * ours (languages.c). The drawers of LOCALE:Help have the English names on
 * AmigaOS 4 (italian: X5000, 24.12.2026), the Locale's elsewhere
 * (italiano). 1 if found, with its path in name. */
static int guide_of(char *name, int room, const char *place,
                    const char *language)
{
    const int ours = bts_language_of_locale(language);
    const char *n;

    snprintf(name, (size_t)room, "%s%s/BackToSay.guide", place, language);
    if (file_exists(name))
        return 1;
    if (ours < 0)
        return 0;
    for (n = bts_languages[ours].names; *n != 0;) {
        int k = 0;

        while (n[k] != 0 && n[k] != '|')
            k++;
        snprintf(name, (size_t)room, "%s%.*s/BackToSay.guide", place, k, n);
        if (file_exists(name))
            return 1;
        n += n[k] == '|' ? k + 1 : k;
    }
    return 0;
}

void gui_guide(Object *app, Object *parent)
{
    char name[96], command[128];
    struct Locale *locale = LocaleBase != NULL ? OpenLocale(NULL) : NULL;
    struct TagItem tags[] = {
        { SYS_Input, 0 },
        { SYS_Output, 0 },
        { SYS_Asynch, TRUE },
        { TAG_DONE, 0 }
    };
    /* HELP: is LOCALE:Help on a standard system; the installer uses
     * LOCALE:Help when HELP: is not assigned */
    static const char *const places[] = { "HELP:", "LOCALE:Help/" };
    int i, at, found = 0;

    /* the drawers have the names of the Locale languages, as those of
     * LOCALE:Catalogs, or their English names on AmigaOS 4 */
    for (at = 0; at < 2 && !found; at++) {
        for (i = 0; locale != NULL && i < 10 && !found; i++)
            if (locale->loc_PrefLanguages[i] != NULL)
                found = guide_of(name, (int)sizeof(name), places[at],
                                 (const char *)
                                     locale->loc_PrefLanguages[i]);
        if (!found) {
            snprintf(name, sizeof(name), "%senglish/BackToSay.guide",
                     places[at]);
            found = file_exists(name);
        }
    }
    if (locale != NULL)
        CloseLocale(locale);
    if (!found) {
        MUI_Request(app, parent, 0, (STRPTR)S(MSG_MENU_GUIDE),
                    (STRPTR)S(MSG_OK), (STRPTR)S(MSG_NO_GUIDE), (IPTR)name);
        return;
    }
    snprintf(command, sizeof(command), "SYS:Utilities/MultiView \"%s\"",
             name);
    tags[0].ti_Data = (ULONG)Open((CONST_STRPTR)"NIL:", MODE_OLDFILE);
    tags[1].ti_Data = (ULONG)Open((CONST_STRPTR)"NIL:", MODE_NEWFILE);
    if (SystemTagList((CONST_STRPTR)command, tags) == -1) {
        Close((BPTR)tags[0].ti_Data);
        Close((BPTR)tags[1].ti_Data);
    }
}

void gui_about(Object *app, Object *parent)
{
    if (about_window == NULL)
        make_about(app);
    if (about_window == NULL)
        return;
    set(about_window, MUIA_Window_RefWindow, (IPTR)parent);
    set(about_window, MUIA_Window_Open, TRUE);
}

/* The class goes with the program: called after the application is
 * disposed of, which disposes of the windows. */
void gui_end(void)
{
    if (ball_class != NULL)
        MUI_DeleteCustomClass(ball_class);
    ball_class = NULL;
    about_window = thanks_window = credits_window = NULL;
#ifdef GUI_ANIMATED
    thanks_list = NULL;
#endif
}
