/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 *
 * As a special exception, this program may be linked with MUI: see
 * COPYING.MUI.
 */

/* SYS:Prefs/BackToSay: the preferences of BackToSay, in MUI with only what
 * Zune has too. They are a text file (src/core/prefs.h) that the worker of
 * backtosay.library reads again between sentences; the debug log is the
 * file of BackToSay-Debug (src/core/debug_log.h), always in ENV: only.
 * Test writes ENV: as Use does and Cancel puts back what was there. Without
 * MUI the program says where the file is. */
#include <devices/narrator.h>
#include <dos/dos.h>
#include <exec/execbase.h>
#include <intuition/intuition.h>
#include <libraries/gadtools.h>
#include <libraries/iffparse.h>
#include <libraries/locale.h>
#include <libraries/mui.h>
#include <workbench/startup.h>

#include <clib/alib_protos.h>
#include <proto/dos.h>
#include <proto/exec.h>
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
#include <proto/translator.h>

#include <stdio.h>
#include <string.h>

#include "backtosay.h"
#include "debug_log.h"
#include "prefs.h"
#include "prefs_strings.h"
#include "version.h"

static const char version[] __attribute__((used)) =
    "$VER: BackToSay " BTS_VERSION_TEXT;

/* IPTR: what holds a pointer in a tag list; the NDK 3.9 has none */
#ifndef IPTR
typedef ULONG IPTR;
#endif

/* MUI wants more than the 4 KB a Shell gives: libnix swaps to this */
unsigned long __stack = 16384;

struct IntuitionBase *IntuitionBase;
struct LocaleBase *LocaleBase;
struct Library *MUIMasterBase, *TranslatorBase;

#define PREFS_DIR "ENV:BackToSay"
#define SAVED_DIR "ENVARC:BackToSay"
#define TEST_ROOM 200
#define PHONEMES_ROOM 2000

enum { ID_SAVE = 1, ID_USE, ID_CANCEL, ID_TEST, ID_STOP, ID_ABOUT,
       ID_ABOUT_MUI, ID_DEFAULTS, ID_LAST_SAVED, ID_RESTORE, ID_QUIT };

static struct Catalog *catalog;
static Object *app, *window, *voice, *rate, *natural, *pitch, *volume, *unit,
    *factory, *test_text, *log_on, *log_file, *log_text;

/* What ENV: held when the program started, for Cancel after Test. */
static char before[BTS_PREFS_ROOM];
static int had_file, tested;

static struct MsgPort *port;
static struct narrator_rb *speech;
static int speaking, narrator_open;
static char phonemes[PHONEMES_ROOM];

static const char *S(long id)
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

static IPTR get_value(Object *o, ULONG attribute)
{
    IPTR value = 0;

    get(o, attribute, &value);
    return value;
}

/* The file whole, or 0 if it cannot be read. */
static int read_file(const char *name, char *to, int room)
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

static int write_file(const char *dir, const char *name, const char *text)
{
    BPTR lock = Lock((CONST_STRPTR)dir, ACCESS_READ);
    BPTR fh;
    LONG length = (LONG)strlen(text);
    int done;

    if (lock == 0)
        lock = CreateDir((CONST_STRPTR)dir);
    if (lock != 0)
        UnLock(lock);
    fh = Open((CONST_STRPTR)name, MODE_NEWFILE);
    if (fh == 0)
        return 0;
    done = Write(fh, (APTR)text, length) == length;
    Close(fh);
    return done;
}

static void tell(long format, IPTR value)
{
    MUI_Request(app, window, 0, (STRPTR)S(MSG_WINDOW_TITLE),
                (STRPTR)S(MSG_OK), (STRPTR)S(format), value);
}

/* So that the worker reads the files before its next sentence. Only if
 * the library is in memory already: it reads them when it starts. */
static void reload(void)
{
    struct Library *engine = NULL;

    Forbid();
    if (FindName(&SysBase->LibList, (CONST_STRPTR)BTS_LIBRARY) != NULL)
        engine = OpenLibrary((CONST_STRPTR)BTS_LIBRARY, 45);
    Permit();
    if (engine != NULL) {
        bts_call_reload(engine);
        CloseLibrary(engine);
    }
}

static void show(const struct bts_prefs *p)
{
    set(voice, MUIA_Cycle_Active, p->voice == BTS_PREFS_FEMALE);
    set(rate, MUIA_Numeric_Value, p->rate);
    set(natural, MUIA_Selected, p->pitch == BTS_PREFS_NATURAL);
    set(pitch, MUIA_Numeric_Value,
        p->pitch == BTS_PREFS_NATURAL ? BTS_DEFAULT_PITCH : p->pitch);
    set(volume, MUIA_Numeric_Value, p->volume);
    set(unit, MUIA_Cycle_Active, p->ahi_unit);
    set(factory, MUIA_Selected, p->factory);
}

static void shown(struct bts_prefs *p)
{
    bts_prefs_defaults(p);
    p->voice = get_value(voice, MUIA_Cycle_Active) ? BTS_PREFS_FEMALE
                                                   : BTS_PREFS_MALE;
    p->rate = (int)get_value(rate, MUIA_Numeric_Value);
    p->pitch = get_value(natural, MUIA_Selected)
                   ? BTS_PREFS_NATURAL
                   : (int)get_value(pitch, MUIA_Numeric_Value);
    p->volume = (int)get_value(volume, MUIA_Numeric_Value);
    p->ahi_unit = (int)get_value(unit, MUIA_Cycle_Active);
    p->factory = get_value(factory, MUIA_Selected) != 0;
}

static void load(const char *name)
{
    char text[BTS_PREFS_ROOM];
    struct bts_prefs p;

    bts_prefs_defaults(&p);
    if (name != NULL && read_file(name, text, sizeof(text)))
        bts_prefs_parse(text, &p);
    show(&p);
}

static int store(int saved)
{
    char text[BTS_PREFS_ROOM];
    struct bts_prefs p;

    shown(&p);
    bts_prefs_format(&p, text, sizeof(text));
    if (!write_file(PREFS_DIR, BTS_PREFS_FILE, text)) {
        tell(MSG_CANT_WRITE, (IPTR)BTS_PREFS_FILE);
        return 0;
    }
    if (saved && !write_file(SAVED_DIR, BTS_PREFS_SAVED, text)) {
        tell(MSG_CANT_WRITE, (IPTR)BTS_PREFS_SAVED);
        return 0;
    }
    return 1;
}

/* The debug log: ENV: only, whatever the button (NAR-086). */
static void store_log(void)
{
    struct bts_log_settings s;
    char text[BTS_LOG_FILE_ROOM + 40];
    const char *file = (const char *)get_value(log_file, MUIA_String_Contents);

    if (!get_value(log_on, MUIA_Selected)) {
        DeleteFile((CONST_STRPTR)BTS_LOG_VAR);
        return;
    }
    if (read_file(BTS_LOG_VAR, text, sizeof(text)))
        bts_log_parse(text, &s); /* keeps the SIZE of BackToSay-Debug */
    else
        bts_log_parse("", &s);
    if (file != NULL && file[0] != 0 && strlen(file) < sizeof(s.file))
        strcpy(s.file, file);
    s.text = get_value(log_text, MUIA_Selected) != 0;
    bts_log_format_settings(&s, text, sizeof(text));
    if (!write_file(PREFS_DIR, BTS_LOG_VAR, text))
        tell(MSG_CANT_WRITE, (IPTR)BTS_LOG_VAR);
}

static void show_log(void)
{
    struct bts_log_settings s;
    char text[BTS_LOG_FILE_ROOM + 40];
    const int on = read_file(BTS_LOG_VAR, text, sizeof(text));

    bts_log_parse(on ? text : "", &s);
    set(log_on, MUIA_Selected, on);
    set(log_file, MUIA_String_Contents, (IPTR)s.file);
    set(log_text, MUIA_Selected, s.text);
}

static void stop(void)
{
    if (!speaking)
        return;
    AbortIO((struct IORequest *)speech);
    WaitIO((struct IORequest *)speech);
    speaking = 0;
}

static void test(void)
{
    const char *text = (const char *)get_value(test_text, MUIA_String_Contents);
    struct bts_prefs p;
    LONG error;
    static UBYTE channels[] = { 3, 5, 10, 12 };

    stop();
    if (!store(0))
        return;
    tested = 1;
    reload();
    if (TranslatorBase == NULL)
        TranslatorBase = OpenLibrary((CONST_STRPTR)"translator.library", 0);
    if (TranslatorBase == NULL) {
        tell(MSG_NO_TRANSLATOR, 0);
        return;
    }
    if (!narrator_open) {
        error = OpenDevice((CONST_STRPTR)"narrator.device", 0,
                           (struct IORequest *)speech, 0);
        if (error != 0) {
            tell(MSG_NO_NARRATOR, (IPTR)error);
            return;
        }
        narrator_open = 1;
    }
    if (text == NULL || text[0] == 0)
        return;
    error = Translate((STRPTR)text, (LONG)strlen(text), (STRPTR)phonemes,
                      sizeof(phonemes));
    if (error != 0) {
        tell(MSG_CANT_SAY, (IPTR)error);
        return;
    }
    shown(&p);
    /* The factory request, as most programs send it: what Test should let
     * you hear. With the switch off those programs keep the factory voice,
     * so Test asks for the chosen one itself. */
    speech->rate = p.factory ? BTS_DEFAULT_RATE : (UWORD)p.rate;
    speech->pitch = p.factory || p.pitch == BTS_PREFS_NATURAL
                        ? BTS_DEFAULT_PITCH : (UWORD)p.pitch;
    speech->sex = p.factory || p.voice == BTS_PREFS_MALE ? MALE : FEMALE;
    speech->mode = NATURALF0;
    speech->volume = 64;
    speech->sampfreq = 22200;
    speech->ch_masks = channels;
    speech->nm_masks = sizeof(channels);
    speech->mouths = 0;
    speech->message.io_Command = CMD_WRITE;
    speech->message.io_Data = phonemes;
    speech->message.io_Length = strlen(phonemes);
    SendIO((struct IORequest *)speech);
    speaking = 1;
}

static void cancel(void)
{
    stop();
    if (!tested)
        return;
    if (had_file)
        write_file(PREFS_DIR, BTS_PREFS_FILE, before);
    else
        DeleteFile((CONST_STRPTR)BTS_PREFS_FILE);
    reload();
}

/* A label, and its key for the control it names. */
static Object *label(long id)
{
    return MUI_MakeObject(MUIO_Label, (IPTR)S(id), MUIO_Label_DoubleFrame);
}

static Object *left_label(long id)
{
    return MUI_MakeObject(MUIO_Label, (IPTR)S(id), MUIO_Label_LeftAligned);
}

static Object *check(long id, long help)
{
    Object *o = MUI_MakeObject(MUIO_Checkmark, (IPTR)S(id));

    if (o != NULL && help != 0)
        set(o, MUIA_ShortHelp, (IPTR)S(help));
    return o;
}

static Object *slider(long id, int low, int high)
{
    return MUI_MakeObject(MUIO_Slider, (IPTR)S(id), low, high);
}

static Object *button(long id)
{
    return MUI_MakeObject(MUIO_Button, (IPTR)S(id));
}

static Object *ghost(Object *o, long help)
{
    if (o != NULL) {
        set(o, MUIA_Disabled, TRUE);
        set(o, MUIA_ShortHelp, (IPTR)S(help));
    }
    return o;
}

static const char *voices[3], *languages[2], *effects[2];
static const char *const units[] = { "0", "1", "2", "3", NULL };
static struct NewMenu menu[] = {
    { NM_TITLE, NULL, 0, 0, 0, 0 },
    { NM_ITEM, NULL, (STRPTR)"?", 0, 0, (APTR)ID_ABOUT },
    { NM_ITEM, NULL, 0, 0, 0, (APTR)ID_ABOUT_MUI },
    { NM_ITEM, NM_BARLABEL, 0, 0, 0, 0 },
    { NM_ITEM, NULL, (STRPTR)"Q", 0, 0, (APTR)ID_QUIT },
    { NM_TITLE, NULL, 0, 0, 0, 0 },
    { NM_ITEM, NULL, (STRPTR)"D", 0, 0, (APTR)ID_DEFAULTS },
    { NM_ITEM, NULL, (STRPTR)"L", 0, 0, (APTR)ID_LAST_SAVED },
    { NM_ITEM, NULL, (STRPTR)"R", 0, 0, (APTR)ID_RESTORE },
    { NM_END, NULL, 0, 0, 0, 0 },
};

static Object *make_app(void)
{
    static const long menu_text[] = {
        MSG_MENU_PROJECT, MSG_MENU_ABOUT, MSG_MENU_ABOUT_MUI, 0,
        MSG_MENU_QUIT, MSG_MENU_EDIT, MSG_MENU_DEFAULTS, MSG_MENU_LAST_SAVED,
        MSG_MENU_RESTORE };
    Object *test_button, *stop_button, *save, *use, *quit, *language, *effect;
    size_t i;

    for (i = 0; i < sizeof(menu_text) / sizeof(menu_text[0]); i++)
        if (menu_text[i] != 0)
            menu[i].nm_Label = (STRPTR)S(menu_text[i]);
    voices[0] = S(MSG_MALE);
    voices[1] = S(MSG_FEMALE);
    languages[0] = S(MSG_LANGUAGE_ENGLISH);
    effects[0] = S(MSG_EFFECT_NONE);

    language = ghost(MUI_MakeObject(MUIO_Cycle, (IPTR)S(MSG_LANGUAGE),
                                    (IPTR)languages), MSG_HELP_LANGUAGE);
    effect = ghost(MUI_MakeObject(MUIO_Cycle, (IPTR)S(MSG_EFFECT),
                                  (IPTR)effects), MSG_HELP_EFFECT);
    voice = MUI_MakeObject(MUIO_Cycle, (IPTR)S(MSG_VOICE), (IPTR)voices);
    rate = slider(MSG_RATE, 40, 400);
    natural = check(MSG_NATURAL, MSG_HELP_NATURAL);
    pitch = slider(MSG_PITCH, 65, 320);
    volume = slider(MSG_VOLUME, 0, 100);
    unit = MUI_MakeObject(MUIO_Cycle, (IPTR)S(MSG_AHI_UNIT), (IPTR)units);
    factory = check(MSG_FACTORY, MSG_HELP_FACTORY);
    test_text = MUI_MakeObject(MUIO_String, (IPTR)S(MSG_TEST_TEXT),
                               TEST_ROOM);
    test_button = button(MSG_TEST);
    stop_button = button(MSG_STOP);
    log_on = check(MSG_LOG_ON, MSG_HELP_LOG);
    log_file = MUI_MakeObject(MUIO_String, (IPTR)S(MSG_LOG_FILE),
                              BTS_LOG_FILE_ROOM - 1);
    log_text = check(MSG_LOG_TEXT, MSG_HELP_LOG);
    save = button(MSG_SAVE);
    use = button(MSG_USE);
    quit = button(MSG_CANCEL);
    if (unit != NULL)
        set(unit, MUIA_ShortHelp, (IPTR)S(MSG_HELP_AHI));
    if (volume != NULL)
        set(volume, MUIA_ShortHelp, (IPTR)S(MSG_HELP_VOLUME));
    if (test_button != NULL)
        set(test_button, MUIA_ShortHelp, (IPTR)S(MSG_HELP_TEST));
    if (test_text != NULL)
        set(test_text, MUIA_String_Contents,
            /* the voice speaks English for now: not translated */
            (IPTR)"This is BackToSay, the voice of your Amiga.");

    app = ApplicationObject,
        MUIA_Application_Title, (IPTR)"BackToSay",
        MUIA_Application_Version, (IPTR)version,
        MUIA_Application_Copyright, (IPTR)"GPL-3.0-or-later",
        MUIA_Application_Description, (IPTR)S(MSG_DESCRIPTION),
        MUIA_Application_Base, (IPTR)"BACKTOSAYPREFS",
        MUIA_Application_Menustrip,
            (IPTR)MUI_MakeObject(MUIO_MenustripNM, (IPTR)menu, 0),
        SubWindow, (IPTR)(window = WindowObject,
            MUIA_Window_Title, (IPTR)S(MSG_WINDOW_TITLE),
            MUIA_Window_ID, MAKE_ID('B', 'T', 'S', 'P'),
            WindowContents, (IPTR)VGroup,
                Child, (IPTR)ColGroup(2), GroupFrameT((IPTR)S(MSG_VOICE_GROUP)),
                    Child, (IPTR)label(MSG_LANGUAGE), Child, (IPTR)language,
                    Child, (IPTR)label(MSG_VOICE), Child, (IPTR)voice,
                    Child, (IPTR)label(MSG_RATE), Child, (IPTR)rate,
                    Child, (IPTR)label(MSG_PITCH),
                    Child, (IPTR)HGroup,
                        Child, (IPTR)natural,
                        Child, (IPTR)left_label(MSG_NATURAL),
                        Child, (IPTR)pitch,
                    End,
                    Child, (IPTR)label(MSG_VOLUME), Child, (IPTR)volume,
                    Child, (IPTR)label(MSG_EFFECT), Child, (IPTR)effect,
                End,
                Child, (IPTR)ColGroup(2), GroupFrameT((IPTR)S(MSG_SOUND_GROUP)),
                    Child, (IPTR)label(MSG_AHI_UNIT),
                    Child, (IPTR)HGroup,
                        Child, (IPTR)unit,
                        Child, (IPTR)MUI_MakeObject(MUIO_HSpace, 0),
                    End,
                    Child, (IPTR)factory,
                    Child, (IPTR)left_label(MSG_FACTORY),
                End,
                Child, (IPTR)VGroup, GroupFrameT((IPTR)S(MSG_TEST_GROUP)),
                    Child, (IPTR)HGroup,
                        Child, (IPTR)label(MSG_TEST_TEXT),
                        Child, (IPTR)test_text,
                    End,
                    Child, (IPTR)HGroup,
                        Child, (IPTR)test_button,
                        Child, (IPTR)stop_button,
                    End,
                End,
                Child, (IPTR)ColGroup(2), GroupFrameT((IPTR)S(MSG_LOG_GROUP)),
                    Child, (IPTR)log_on,
                    Child, (IPTR)left_label(MSG_LOG_ON),
                    Child, (IPTR)label(MSG_LOG_FILE), Child, (IPTR)log_file,
                    Child, (IPTR)log_text,
                    Child, (IPTR)left_label(MSG_LOG_TEXT),
                End,
                Child, (IPTR)HGroup,
                    Child, (IPTR)save,
                    Child, (IPTR)MUI_MakeObject(MUIO_HSpace, 0),
                    Child, (IPTR)use,
                    Child, (IPTR)MUI_MakeObject(MUIO_HSpace, 0),
                    Child, (IPTR)quit,
                End,
            End,
        End),
    End;
    if (app == NULL)
        return NULL;

    DoMethod(window, MUIM_Notify, MUIA_Window_CloseRequest, TRUE, (IPTR)app,
             2, MUIM_Application_ReturnID, ID_CANCEL);
    DoMethod(save, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2,
             MUIM_Application_ReturnID, ID_SAVE);
    DoMethod(use, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2,
             MUIM_Application_ReturnID, ID_USE);
    DoMethod(quit, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2,
             MUIM_Application_ReturnID, ID_CANCEL);
    DoMethod(test_button, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2,
             MUIM_Application_ReturnID, ID_TEST);
    DoMethod(stop_button, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2,
             MUIM_Application_ReturnID, ID_STOP);
    /* the pitch slider means nothing while the voice keeps its own */
    DoMethod(natural, MUIM_Notify, MUIA_Selected, MUIV_EveryTime,
             (IPTR)pitch, 3, MUIM_Set, MUIA_Disabled, MUIV_TriggerValue);
    DoMethod(log_on, MUIM_Notify, MUIA_Selected, MUIV_EveryTime,
             (IPTR)log_file, 3, MUIM_Set, MUIA_Disabled, MUIV_NotTriggerValue);
    DoMethod(log_on, MUIM_Notify, MUIA_Selected, MUIV_EveryTime,
             (IPTR)log_text, 3, MUIM_Set, MUIA_Disabled, MUIV_NotTriggerValue);
    return app;
}

static void run(void)
{
    ULONG signals = 0;
    const ULONG speech_signal = 1UL << port->mp_SigBit;

    for (;;) {
        const LONG id = (LONG)DoMethod(app, MUIM_Application_NewInput,
                                       (IPTR)&signals);

        switch (id) {
        case MUIV_Application_ReturnID_Quit:
        case ID_QUIT:
        case ID_CANCEL:
            cancel();
            return;
        case ID_USE:
        case ID_SAVE:
            stop();
            if (!store(id == ID_SAVE))
                break;
            store_log();
            reload();
            return;
        case ID_TEST:
            test();
            break;
        case ID_STOP:
            stop();
            break;
        case ID_ABOUT:
            tell(MSG_ABOUT, (IPTR)BTS_VERSION_TEXT);
            break;
        case ID_ABOUT_MUI:
            DoMethod(app, MUIM_Application_AboutMUI, (IPTR)window);
            break;
        case ID_DEFAULTS:
            load(NULL);
            set(log_on, MUIA_Selected, FALSE);
            set(log_file, MUIA_String_Contents, (IPTR)BTS_LOG_DEFAULT_FILE);
            set(log_text, MUIA_Selected, FALSE);
            break;
        case ID_LAST_SAVED:
            load(BTS_PREFS_SAVED);
            break;
        case ID_RESTORE: {
            /* what ENV: held at the start: Test may have changed it since */
            struct bts_prefs p;

            bts_prefs_defaults(&p);
            if (had_file)
                bts_prefs_parse(before, &p);
            show(&p);
            show_log();
            break;
        }
        }
        if (signals != 0) {
            signals = Wait(signals | speech_signal | SIGBREAKF_CTRL_C);
            if (signals & SIGBREAKF_CTRL_C) {
                cancel();
                return;
            }
        }
        if (speaking && GetMsg(port) != NULL)
            speaking = 0;
    }
}

static void no_mui(void)
{
    struct EasyStruct es = { sizeof(struct EasyStruct), 0, NULL, NULL, NULL };

    es.es_Title = (STRPTR)S(MSG_WINDOW_TITLE);
    es.es_TextFormat = (STRPTR)S(MSG_NO_MUI);
    es.es_GadgetFormat = (STRPTR)S(MSG_OK);
    /* the key mark of MUI is not for EasyRequest */
    if (es.es_GadgetFormat[0] == '_')
        es.es_GadgetFormat++;
    EasyRequestArgs(NULL, &es, NULL, NULL);
}

int main(void)
{
    int result = RETURN_FAIL;

    IntuitionBase = (struct IntuitionBase *)OpenLibrary(
        (CONST_STRPTR)"intuition.library", 37);
    if (IntuitionBase == NULL)
        return result;
    LocaleBase = (struct LocaleBase *)OpenLibrary(
        (CONST_STRPTR)"locale.library", 38);
    if (LocaleBase != NULL)
        catalog = OpenCatalog(NULL, (STRPTR)"BackToSay.catalog",
                              OC_BuiltInLanguage, (IPTR)"english", TAG_DONE);
    MUIMasterBase = OpenLibrary((CONST_STRPTR)MUIMASTER_NAME, 19);
    port = CreateMsgPort();
    speech = port ? (struct narrator_rb *)CreateIORequest(
                        port, sizeof(struct narrator_rb)) : NULL;
    if (MUIMasterBase == NULL) {
        no_mui();
    } else if (speech != NULL && make_app() != NULL) {
        had_file = read_file(BTS_PREFS_FILE, before, sizeof(before));
        load(had_file ? BTS_PREFS_FILE : NULL);
        show_log();
        set(pitch, MUIA_Disabled, get_value(natural, MUIA_Selected));
        set(log_file, MUIA_Disabled, !get_value(log_on, MUIA_Selected));
        set(log_text, MUIA_Disabled, !get_value(log_on, MUIA_Selected));
        set(window, MUIA_Window_Open, TRUE);
        if (get_value(window, MUIA_Window_Open)) {
            run();
            result = RETURN_OK;
        }
        set(window, MUIA_Window_Open, FALSE);
        stop();
        MUI_DisposeObject(app);
    }
    if (narrator_open)
        CloseDevice((struct IORequest *)speech);
    if (speech != NULL)
        DeleteIORequest((struct IORequest *)speech);
    if (port != NULL)
        DeleteMsgPort(port);
    if (TranslatorBase != NULL)
        CloseLibrary(TranslatorBase);
    if (MUIMasterBase != NULL)
        CloseLibrary(MUIMasterBase);
    if (catalog != NULL)
        CloseCatalog(catalog);
    if (LocaleBase != NULL)
        CloseLibrary((struct Library *)LocaleBase);
    CloseLibrary((struct Library *)IntuitionBase);
    return result;
}
