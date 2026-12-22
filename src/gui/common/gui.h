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

/* What the MUI windows of the preferences and of Say share: the strings of
 * BackToSay.catalog, the list of the voices, the sample of a language and
 * the About window. Only what Zune has too. Each program defines
 * IntuitionBase, LocaleBase and MUIMasterBase. */
#ifndef BACKTOSAY_GUI_H
#define BACKTOSAY_GUI_H

#include <exec/types.h>
#include <intuition/classusr.h>

#include "languages.h"

/* IPTR: what holds a pointer in a tag list; the NDK 3.9 has none */
#ifndef IPTR
typedef ULONG IPTR;
#endif

/* The calls MUI makes to a class and to a hook: in registers on the 68k,
 * plain arguments on AmigaOS 4, through the emulation on MorphOS;
 * GUI_ENTRY() is what MUI and a struct Hook are given. A library base:
 * AmigaOS 4 declares each one as a struct Library, and reaches its
 * functions through interfaces, which gui_interfaces() takes from the
 * bases opened (nothing to do on AmigaOS 3 and MorphOS). */
#ifdef __amigaos4__
#define GUI_DISPATCHER(name) \
    ULONG name(struct IClass *cl, Object *obj, Msg msg)
#define GUI_HOOK(name, type) \
    ULONG name(struct Hook *hook, Object *obj, type args)
#define GUI_BASE(name) struct Library
void gui_interfaces(void);
void gui_drop_interfaces(void);
#define GUI_ENTRY(name) (name)
#elif defined(__MORPHOS__)
/* MorphOS: MUI calls a class or a hook as 68k code, through the
 * emulation; name is the TRAP_LIB entry that takes the registers to the
 * native function name_c, as the classes of the MUI SDK do. */
#include <emul/emulinterface.h>
#include <emul/emulregs.h>
#define GUI_DISPATCHER(name) \
    ULONG name##_c(struct IClass *cl, Object *obj, Msg msg); \
    static ULONG name##_trap(void) \
    { \
        return name##_c((struct IClass *)REG_A0, (Object *)REG_A2, \
                        (Msg)REG_A1); \
    } \
    static const struct EmulLibEntry name = { TRAP_LIB, 0, \
                                              (void (*)(void))name##_trap }; \
    ULONG name##_c(struct IClass *cl, Object *obj, Msg msg)
#define GUI_HOOK(name, type) \
    ULONG name##_c(struct Hook *hook, Object *obj, type args); \
    static ULONG name##_trap(void) \
    { \
        return name##_c((struct Hook *)REG_A0, (Object *)REG_A2, \
                        (type)REG_A1); \
    } \
    static const struct EmulLibEntry name = { TRAP_LIB, 0, \
                                              (void (*)(void))name##_trap }; \
    ULONG name##_c(struct Hook *hook, Object *obj, type args)
/* the bases as the headers of MorphOS declare them */
#define GUI_BASE(name) GUI_BASE_##name
#define GUI_BASE_IntuitionBase struct IntuitionBase
#define GUI_BASE_GfxBase struct GfxBase
#define GUI_BASE_LocaleBase struct Library
#define GUI_BASE_UtilityBase struct Library
#define gui_interfaces() ((void)0)
#define gui_drop_interfaces() ((void)0)
#define GUI_ENTRY(name) (&(name))
#else
#define GUI_DISPATCHER(name) \
    ULONG name(register struct IClass *cl __asm("a0"), \
               register Object *obj __asm("a2"), register Msg msg __asm("a1"))
#define GUI_HOOK(name, type) \
    ULONG name(register struct Hook *hook __asm("a0"), \
               register Object *obj __asm("a2"), register type args __asm("a1"))
#define GUI_BASE(name) struct name
#define gui_interfaces() ((void)0)
#define gui_drop_interfaces() ((void)0)
#define GUI_ENTRY(name) (name)
#endif

/* The catalog of the Locale preferences; English when there is none. */
void gui_open_catalog(void);
void gui_close_catalog(void);
const char *S(long id);

IPTR get_value(Object *o, ULONG attribute);

/* The file whole, at most room - 1 bytes, or 0 if it cannot be read. */
int gui_read_file(const char *name, char *to, int room);

/* Whether the pack of a language is installed; English always is. */
int gui_installed(int language);

/* The first language of the Locale preferences that BackToSay speaks, as
 * the worker finds it; -1 if none. */
int gui_system_language(void);

/* The voices of the preferences that can speak: the system ones, then
 * each installed language, male and female; entry ends with NULL, for a
 * cycle gadget. */
struct gui_voices {
    int count;
    int voice[BTS_VOICES]; /* bts_voice_index() of each entry */
    char text[BTS_VOICES][48];
    const char *entry[BTS_VOICES + 1];
};
void gui_make_voices(struct gui_voices *v);

/* The SAMPLE line of the pack of the voice's language, in its character
 * set; English if there is none. */
void gui_sample(int voice, char *to, int room);

/* Opens the About window of BackToSay over parent; made the first time
 * and kept in app. */
void gui_about(Object *app, Object *parent);

/* Opens the manual, HELP:<language>/BackToSay.guide (or LOCALE:Help/), in
 * MultiView without waiting: the first language of the Locale preferences
 * that has it, else English; a requester over parent if there is none. */
void gui_guide(Object *app, Object *parent);

/* boing.c, OS4 and MorphOS: the class of the animated boing. */
struct MUI_CustomClass *gui_boing_class(void);

/* After the application is disposed of: frees the class of the ball. */
void gui_end(void);

/* A pen near the colour 0xRRGGBB on the screen of obj, between MUIM_Setup
 * and MUIM_Cleanup; -1 if the screen has none to give. Give it back with
 * gui_pen_free(). */
LONG gui_pen(Object *obj, ULONG rgb);
void gui_pen_free(Object *obj, LONG pen);

#endif
