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
 * backtosay.library reads again between sentences; the debug log is
 * ENV:BackToSay/Debug (src/core/debug_log.h), always in ENV: only.
 * Test writes ENV: as Use does and Cancel puts back what was there. Without
 * MUI the program says where the file is. */
#include <devices/narrator.h>
#include <devices/narrator_bts.h>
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

#include <stdio.h>
#include <string.h>

#include "backtosay.h"
#include "debug_log.h"
#include "exec_calls.h"
#include "effects.h"
#include "gui.h"
#include "languages.h"
#include "prefs.h"
#include "prefs_strings.h"
#include "version.h"

static const char version[] __attribute__((used)) =
    "$VER: BackToSay " BTS_VERSION_TEXT;


/* MUI wants more than the 4 KB a Shell gives (MUI 5 warns below 32000):
 * libnix swaps to __stack, the Shell of AmigaOS 4 reads the cookie */
#ifdef __amigaos4__
static const char stack_cookie[] __attribute__((used)) = "$STACK: 32768";
#else
unsigned long __stack = 32768;
#endif

GUI_BASE(IntuitionBase) *IntuitionBase;
GUI_BASE(LocaleBase) *LocaleBase;
struct Library *MUIMasterBase;
#ifdef __amigaos4__
/* libnix opens it by itself on AmigaOS 3 (and clib4 utility.library) */
struct Library *GfxBase;
#define SYSTEM ((struct ExecBase *)SysBase)
#define DeleteFile Delete /* its name since V50 */
#else
#define SYSTEM SysBase
#endif

#define PREFS_DIR "ENV:BackToSay"
#define SAVED_DIR "ENVARC:BackToSay"
#define TEST_ROOM 400

enum { ID_SAVE = 1, ID_USE, ID_CANCEL, ID_TEST, ID_STOP, ID_EFFECT,
       ID_GUIDE, ID_ABOUT,
       ID_ABOUT_MUI, ID_DEFAULTS, ID_LAST_SAVED, ID_RESTORE, ID_QUIT,
       ID_VOICE, ID_APPLY };

static Object *app, *window, *voice, *rate, *natural, *pitch, *volume, *unit,
    *factory, *detect, *effect, *test_text, *log_on, *log_file, *log_text,
    *speed;
/* NAR-090: AHI or audio.device, on AmigaOS 3 only; NULL elsewhere. */
static Object *output;

/* What ENV: held when the program started, for Cancel after Test. */
static char before[BTS_PREFS_ROOM];
static int had_file, tested;

static struct MsgPort *port;
static struct bts_narrator_rb *speech;
static int speaking, narrator_open;

/* Every voice, as the window shows them: the sliders show one of them,
 * current; the cycle lists the system voices and those of the languages
 * with a pack. */
static struct bts_prefs edit;
static int current;
static struct gui_voices voices; /* the cycle: its entries */
static char sample[TEST_ROOM];

static int write_file(const char *dir, const char *name, const char *text)
{
    BPTR lock = Lock((CONST_STRPTR)dir, SHARED_LOCK);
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
    if (FindName(&SYSTEM->LibList, (CONST_STRPTR)BTS_LIBRARY) != NULL)
        engine = OpenLibrary((CONST_STRPTR)BTS_LIBRARY, 45);
    Permit();
    if (engine != NULL) {
        bts_call_reload(engine);
        CloseLibrary(engine);
    }
}

static void sliders_from(int v)
{
    const struct bts_voice_prefs *p = &edit.voices[v];

    set(rate, MUIA_Numeric_Value, p->rate);
    set(natural, MUIA_Selected, p->pitch == BTS_PREFS_NATURAL);
    set(pitch, MUIA_Numeric_Value,
        p->pitch == BTS_PREFS_NATURAL ? BTS_DEFAULT_PITCH : p->pitch);
    gui_sample(v, sample, sizeof(sample));
    set(test_text, MUIA_String_Contents, (IPTR)sample);
}

static void sliders_to(int v)
{
    struct bts_voice_prefs *p = &edit.voices[v];

    p->rate = (int)get_value(rate, MUIA_Numeric_Value);
    p->pitch = get_value(natural, MUIA_Selected)
                   ? BTS_PREFS_NATURAL
                   : (int)get_value(pitch, MUIA_Numeric_Value);
}

/* Another voice in the cycle: the sliders keep each voice's values. */
static void voice_changed(void)
{
    const int v = voices.voice[get_value(voice, MUIA_Cycle_Active)];

    if (v == current)
        return;
    sliders_to(current);
    current = v;
    sliders_from(v);
}

static void show(const struct bts_prefs *p)
{
    /* a voice with no pack: the system one of the same sex */
    int i, at = bts_voice_female(p->voice);

    edit = *p;
    for (i = 0; i < voices.count; i++)
        if (voices.voice[i] == p->voice)
            at = i;
    current = voices.voice[at];
    set(voice, MUIA_Cycle_Active, at);
    sliders_from(current);
    set(volume, MUIA_Numeric_Value, p->volume);
    set(unit, MUIA_Cycle_Active, p->ahi_unit);
    if (output != NULL) {
        set(output, MUIA_Cycle_Active, p->output);
        set(unit, MUIA_Disabled, p->output == BTS_OUTPUT_AUDIO);
    }
    set(factory, MUIA_Selected, p->factory);
    set(detect, MUIA_Selected, p->detect);
    set(effect, MUIA_Cycle_Active, bts_effect_find(p->effect)); /* NAR-088 */
}

static void shown(struct bts_prefs *p)
{
    int i;

    sliders_to(current);
    *p = edit;
    p->voice = current;
    p->volume = (int)get_value(volume, MUIA_Numeric_Value);
    p->ahi_unit = (int)get_value(unit, MUIA_Cycle_Active);
    if (output != NULL)
        p->output = get_value(output, MUIA_Cycle_Active) != 0
                        ? BTS_OUTPUT_AUDIO : BTS_OUTPUT_AHI;
    p->factory = get_value(factory, MUIA_Selected) != 0;
    p->detect = get_value(detect, MUIA_Selected) != 0;
    i = (int)get_value(effect, MUIA_Cycle_Active);
    strcpy(p->effect, bts_effect_names[i >= 0 && i < BTS_EFFECTS ? i : 0]);
}

static void load(const char *name)
{
    char text[BTS_PREFS_ROOM];
    struct bts_prefs p;

    bts_prefs_defaults(&p);
    if (name != NULL && gui_read_file(name, text, sizeof(text)))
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
    if (gui_read_file(BTS_LOG_VAR, text, sizeof(text)))
        bts_log_parse(text, &s); /* keeps a SIZE written by hand */
    else
        bts_log_parse("", &s);
    if (file != NULL && file[0] != 0 && strlen(file) < sizeof(s.file))
        strcpy(s.file, file);
    s.text = get_value(log_text, MUIA_Selected) != 0;
    bts_log_format_settings(&s, text, sizeof(text));
    if (!write_file(PREFS_DIR, BTS_LOG_VAR, text))
        tell(MSG_CANT_WRITE, (IPTR)BTS_LOG_VAR);
}

/* A warning only when it is needed (decided 2026-12-20): the plain voice
 * takes more than 80% of the processor, as the worker measured it
 * (BTS_LVO_SPEED), so that it may stop now and then as other programs and
 * the disk take their share; or the chosen effect comes plainer here
 * (NAR-088). Nothing before the library has measured: it is not in memory
 * before something speaks. Always two lines, empty or not, so that the
 * window keeps its size when a warning comes after Test. */
static void show_speed(void)
{
    struct Library *engine = NULL;
    LONG ms = -1;
    char line[240] = "\n";
    int chosen;

    Forbid();
    if (FindName(&SYSTEM->LibList, (CONST_STRPTR)BTS_LIBRARY) != NULL)
        engine = OpenLibrary((CONST_STRPTR)BTS_LIBRARY, 45);
    Permit();
    if (engine != NULL) {
        if (bts_has_speed(engine))
            ms = bts_call_speed(engine);
        CloseLibrary(engine);
    }
    if (ms >= 0) {
        const long share = (ms * 100 + 512) / 1024;

        chosen = (int)get_value(effect, MUIA_Cycle_Active);
        if (share > 80)
            snprintf(line, sizeof(line), S(MSG_SPEED_SLOW), share);
        else if (chosen > 0 && chosen < BTS_EFFECTS &&
                 !bts_effect_fits(&bts_effects[chosen], ms))
            snprintf(line, sizeof(line), "%s\n", S(MSG_SPEED_PLAIN));
    }
    set(speed, MUIA_Text_Contents, (IPTR)line);
}

static void show_log(void)
{
    struct bts_log_settings s;
    char text[BTS_LOG_FILE_ROOM + 40];
    const int on = gui_read_file(BTS_LOG_VAR, text, sizeof(text));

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
    const int language = bts_voice_language(current);
    struct bts_prefs p;
    const struct bts_voice_prefs *v;
    LONG error;
    static UBYTE channels[] = { 3, 5, 10, 12 };

    stop();
    if (!store(0))
        return;
    tested = 1;
    reload();
    if (!narrator_open) {
        speech->nr.flags = NDF_BTSIORB;
        error = OpenDevice((CONST_STRPTR)"narrator.device",
                           BTS_NARRATOR_TEXT_UNIT,
                           (struct IORequest *)speech, 0);
        if (error != 0) {
            tell(MSG_NO_NARRATOR, (IPTR)error);
            return;
        }
        narrator_open = 1;
    }
    if (text == NULL || text[0] == 0)
        return;
    shown(&p);
    v = &p.voices[current];
    /* The factory request, as most programs send it: what Test should let
     * you hear. With the switch off those programs keep the factory voice,
     * so Test asks for the chosen one itself. Unit 1 speaks the text in
     * the language of the voice; the system one is the worker's to find. */
    speech->nr.rate = p.factory ? BTS_DEFAULT_RATE : (UWORD)v->rate;
    speech->nr.pitch = p.factory || v->pitch == BTS_PREFS_NATURAL
                           ? BTS_DEFAULT_PITCH : (UWORD)v->pitch;
    speech->nr.sex = p.factory || !bts_voice_female(current) ? MALE : FEMALE;
    speech->nr.mode = NATURALF0;
    speech->nr.volume = 64;
    speech->nr.sampfreq = 22200;
    speech->nr.ch_masks = channels;
    speech->nr.nm_masks = sizeof(channels);
    speech->nr.mouths = 0;
    memset(speech->language, 0, sizeof(speech->language));
    if (language != BTS_SYSTEM)
        strcpy(speech->language, bts_languages[language].code);
    speech->nr.message.io_Command = CMD_WRITE;
    speech->nr.message.io_Data = (APTR)text;
    speech->nr.message.io_Length = strlen(text);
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

static const char *effects[BTS_EFFECTS + 1];
static const char *const units[] = { "0", "1", "2", "3", NULL };
#if !defined(__amigaos4__) && !defined(__MORPHOS__)
static const char *outputs[3]; /* in the order of BTS_OUTPUT_ */
#endif
static struct NewMenu menu[] = {
    { NM_TITLE, NULL, 0, 0, 0, 0 },
    { NM_ITEM, NULL, 0, 0, 0, (APTR)ID_GUIDE },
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
        MSG_MENU_PROJECT, MSG_MENU_GUIDE, MSG_MENU_ABOUT, MSG_MENU_ABOUT_MUI,
        0,
        MSG_MENU_QUIT, MSG_MENU_EDIT, MSG_MENU_DEFAULTS, MSG_MENU_LAST_SAVED,
        MSG_MENU_RESTORE };
    static const long effect_text[BTS_EFFECTS] = {
        MSG_EFFECT_NONE, MSG_EFFECT_ROBOT, MSG_EFFECT_RETRO, MSG_EFFECT_ALIEN,
        MSG_EFFECT_ELVISH, MSG_EFFECT_WARRIOR, MSG_EFFECT_GRAVE,
        MSG_EFFECT_MONDAY, MSG_EFFECT_ROCK, MSG_EFFECT_CHILD };
    Object *test_button, *stop_button, *save, *use, *apply, *quit;
    size_t i;

    for (i = 0; i < sizeof(menu_text) / sizeof(menu_text[0]); i++)
        if (menu_text[i] != 0)
            menu[i].nm_Label = (STRPTR)S(menu_text[i]);
    gui_make_voices(&voices);
    for (i = 0; i < BTS_EFFECTS; i++) /* in the order of effects.h */
        effects[i] = S(effect_text[i]);

    effect = MUI_MakeObject(MUIO_Cycle, (IPTR)S(MSG_EFFECT), (IPTR)effects);
    if (effect != NULL)
        set(effect, MUIA_ShortHelp, (IPTR)S(MSG_HELP_EFFECTS));
    voice = MUI_MakeObject(MUIO_Cycle, (IPTR)S(MSG_VOICE), (IPTR)voices.entry);
    if (voice != NULL)
        set(voice, MUIA_ShortHelp, (IPTR)S(MSG_HELP_VOICE));
    rate = slider(MSG_RATE, 40, 400);
    natural = check(MSG_NATURAL, MSG_HELP_NATURAL);
    pitch = slider(MSG_PITCH, 65, 320);
    volume = slider(MSG_VOLUME, 0, 100);
    unit = MUI_MakeObject(MUIO_Cycle, (IPTR)S(MSG_AHI_UNIT), (IPTR)units);
#if !defined(__amigaos4__) && !defined(__MORPHOS__)
    outputs[BTS_OUTPUT_AHI] = S(MSG_OUTPUT_AHI);
    outputs[BTS_OUTPUT_AUDIO] = S(MSG_OUTPUT_AUDIO);
    output = MUI_MakeObject(MUIO_Cycle, (IPTR)S(MSG_OUTPUT), (IPTR)outputs);
    if (output != NULL)
        set(output, MUIA_ShortHelp, (IPTR)S(MSG_HELP_OUTPUT));
#endif
    factory = check(MSG_FACTORY, MSG_HELP_FACTORY);
    detect = check(MSG_DETECT, MSG_HELP_DETECT);
    test_text = MUI_MakeObject(MUIO_String, (IPTR)S(MSG_TEST_TEXT),
                               TEST_ROOM);
    test_button = button(MSG_TEST);
    speed = MUI_NewObject(MUIC_Text, MUIA_Text_Contents, (IPTR)"\n",
                          TAG_DONE);
    stop_button = button(MSG_STOP);
    log_on = check(MSG_LOG_ON, MSG_HELP_LOG);
    log_file = MUI_MakeObject(MUIO_String, (IPTR)S(MSG_LOG_FILE),
                              BTS_LOG_FILE_ROOM - 1);
    log_text = check(MSG_LOG_TEXT, MSG_HELP_LOG);
    save = button(MSG_SAVE);
    use = button(MSG_USE);
    apply = button(MSG_APPLY);
    quit = button(MSG_CANCEL);
    if (apply != NULL)
        set(apply, MUIA_ShortHelp, (IPTR)S(MSG_HELP_APPLY));
    if (unit != NULL)
        set(unit, MUIA_ShortHelp, (IPTR)S(MSG_HELP_AHI));
    if (volume != NULL)
        set(volume, MUIA_ShortHelp, (IPTR)S(MSG_HELP_VOLUME));
    if (test_button != NULL)
        set(test_button, MUIA_ShortHelp, (IPTR)S(MSG_HELP_TEST));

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
#if !defined(__amigaos4__) && !defined(__MORPHOS__)
                    Child, (IPTR)label(MSG_OUTPUT),
                    Child, (IPTR)HGroup,
                        Child, (IPTR)output,
                        Child, (IPTR)MUI_MakeObject(MUIO_HSpace, 0),
                    End,
#endif
                    Child, (IPTR)label(MSG_AHI_UNIT),
                    Child, (IPTR)HGroup,
                        Child, (IPTR)unit,
                        Child, (IPTR)MUI_MakeObject(MUIO_HSpace, 0),
                    End,
                    Child, (IPTR)factory,
                    Child, (IPTR)left_label(MSG_FACTORY),
                    Child, (IPTR)detect,
                    Child, (IPTR)left_label(MSG_DETECT),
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
                    Child, (IPTR)speed,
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
                    Child, (IPTR)apply,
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
    DoMethod(apply, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2,
             MUIM_Application_ReturnID, ID_APPLY);
    DoMethod(quit, MUIM_Notify, MUIA_Pressed, FALSE, (IPTR)app, 2,
             MUIM_Application_ReturnID, ID_CANCEL);
    if (output != NULL) /* the unit is of AHI only */
        DoMethod(output, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime,
                 (IPTR)unit, 3, MUIM_Set, MUIA_Disabled, MUIV_TriggerValue);
    DoMethod(effect, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime,
             (IPTR)app, 2, MUIM_Application_ReturnID, ID_EFFECT);
    DoMethod(voice, MUIM_Notify, MUIA_Cycle_Active, MUIV_EveryTime,
             (IPTR)app, 2, MUIM_Application_ReturnID, ID_VOICE);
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
        case ID_APPLY:
            /* as Use, with the window open; Cancel goes back to here */
            stop();
            if (!store(0))
                break;
            store_log();
            reload();
            had_file = gui_read_file(BTS_PREFS_FILE, before, sizeof(before));
            tested = 0;
            break;
        case ID_TEST:
            test();
            break;
        case ID_STOP:
            stop();
            show_speed();
            break;
        case ID_EFFECT:
            show_speed();
            break;
        case ID_VOICE:
            voice_changed();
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
        if (speaking && GetMsg(port) != NULL) {
            speaking = 0;
            show_speed(); /* Test has just been measured */
        }
    }
}

static void no_mui(void)
{
    struct EasyStruct es = { 0 }; /* AmigaOS 4 has more fields */

    es.es_StructSize = sizeof(es);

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

    IntuitionBase = (void *)OpenLibrary((CONST_STRPTR)"intuition.library", 37);
    if (IntuitionBase == NULL)
        return result;
    LocaleBase = (void *)OpenLibrary((CONST_STRPTR)"locale.library", 38);
    MUIMasterBase = OpenLibrary((CONST_STRPTR)MUIMASTER_NAME, 19);
#ifdef __amigaos4__
    GfxBase = OpenLibrary((CONST_STRPTR)"graphics.library", 37);
#endif
    gui_interfaces();
    gui_open_catalog();
    port = bts_new_port();
    speech = port ? (struct bts_narrator_rb *)bts_new_io(
                        port, sizeof(struct bts_narrator_rb)) : NULL;
    if (MUIMasterBase == NULL) {
        no_mui();
    } else if (speech != NULL && make_app() != NULL) {
        had_file = gui_read_file(BTS_PREFS_FILE, before, sizeof(before));
        load(had_file ? BTS_PREFS_FILE : NULL);
        show_log();
        set(pitch, MUIA_Disabled, get_value(natural, MUIA_Selected));
        set(log_file, MUIA_Disabled, !get_value(log_on, MUIA_Selected));
        set(log_text, MUIA_Disabled, !get_value(log_on, MUIA_Selected));
        show_speed();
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
        bts_free_io((struct IORequest *)speech);
    if (port != NULL)
        bts_free_port(port);
    gui_end();
    gui_close_catalog();
    gui_drop_interfaces();
    if (MUIMasterBase != NULL)
        CloseLibrary(MUIMasterBase);
#ifdef __amigaos4__
    if (GfxBase != NULL)
        CloseLibrary(GfxBase);
#endif
    if (LocaleBase != NULL)
        CloseLibrary((struct Library *)LocaleBase);
    CloseLibrary((struct Library *)IntuitionBase);
    return result;
}
