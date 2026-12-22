/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Questions to a speak-handler: what it asks of narrator.device and of
 * translator.library for what is written to SPEAK:, with the fakes of
 * fake_speech.h. dos.library is not used to reach it: this program starts
 * the handler and sends the packets itself, as dos.library does for a
 * handler with no task in its DeviceNode (each Open starts its own), so that
 * the fakes are in place before the handler opens anything.
 *
 * Usage: speak_oracle HANDLER
 * Every line of ours starts with "==" or "  ". The questions with "==~"
 * have intended differences (docs/compat-contract.md, section 9).
 */
#include <stdio.h>
#include <string.h>

#include <dos/dos.h>
#include <dos/dostags.h>
#include <dos/dosextens.h>
#include <dos/filehandler.h>
#include <proto/dos.h>
#include <proto/exec.h>

#include "fake_speech.h"

static BPTR handler;
static const char *mark = "==";
static struct DeviceNode *node;

/* A packet as dos.library sends it. Not DoPkt(): in vamos it does not wake
 * a handler that already waits for its port. */
static LONG do_packet(struct MsgPort *port, LONG action, LONG arg1, LONG arg2,
                      LONG arg3)
{
    static struct StandardPacket sp;
    struct Process *me = (struct Process *)FindTask(NULL);

    memset(&sp, 0, sizeof(sp));
    sp.sp_Msg.mn_Node.ln_Name = (char *)&sp.sp_Pkt;
    sp.sp_Msg.mn_ReplyPort = &me->pr_MsgPort;
    sp.sp_Pkt.dp_Link = &sp.sp_Msg;
    sp.sp_Pkt.dp_Port = &me->pr_MsgPort;
    sp.sp_Pkt.dp_Type = action;
    sp.sp_Pkt.dp_Arg1 = arg1;
    sp.sp_Pkt.dp_Arg2 = arg2;
    sp.sp_Pkt.dp_Arg3 = arg3;
    PutMsg(port, &sp.sp_Msg);
    while (GetMsg(&me->pr_MsgPort) == NULL)
        WaitPort(&me->pr_MsgPort);
    SetIoErr(sp.sp_Pkt.dp_Res2);
    return sp.sp_Pkt.dp_Res1;
}

static BPTR bstr(char *room, const char *text)
{
    const size_t n = strlen(text);

    room[0] = (char)n;
    memcpy(room + 1, text, n);
    return MKBADDR(room);
}

/* It closes the device and the library after its reply to ACTION_END, in
 * its own process, and then ends: what it prints comes before our next
 * line, and the next one starts after it. Delay() of vamos lets no other
 * task run, Wait() does. */
static void handler_done(void)
{
    while (translator.lib.lib_OpenCnt > 0 ||
           narrator.dev.dd_Library.lib_OpenCnt > 0)
        Wait(SIGBREAKF_CTRL_F);
    Wait(SIGF_CHILD);
}

static struct MsgPort *start_handler(void)
{
    struct Process *p = CreateNewProcTags(
        NP_Seglist, (ULONG)handler, NP_FreeSeglist, FALSE,
        NP_StackSize, 6000, NP_Priority, 5,
        NP_Name, (ULONG)"speak_oracle handler", NP_NotifyOnDeath, TRUE,
        TAG_DONE);

    return p != NULL ? &p->pr_MsgPort : NULL;
}

/* Opens NAME as dos.library would, writes each piece, then closes. NULL
 * ends the pieces; a first piece "<" opens to read and reads, "+" opens to
 * update (MODE_READWRITE) and writes nothing. */
static void ask_pieces(const char *name, const char *const *pieces)
{
    static char name_room[260] __attribute__((aligned(4)));
    struct FileHandle *fh;
    struct MsgPort *port;
    LONG res, error;
    int i;

    printf("%s Open %s", mark, name);
    for (i = 0; pieces[i] != NULL; i++) {
        printf(i == 0 ? ", " : " + ");
        show(pieces[i], (long)strlen(pieces[i]));
    }
    printf("\n");
    fflush(stdout);
    SetSignal(0, SIGF_CHILD);
    port = start_handler();
    if (port == NULL) {
        printf("  CreateNewProc failed\n");
        return;
    }
    res = do_packet(port, ACTION_STARTUP, bstr(name_room, name),
                node->dn_Startup, MKBADDR(node));
    if (res == 0)
        handler_done();
    printf("  startup %ld %ld\n", (long)res, (long)IoErr());
    if (res == 0)
        return;
    if (node->dn_Task != NULL)
        port = node->dn_Task;
    fh = AllocVec(sizeof(*fh), MEMF_PUBLIC | MEMF_CLEAR);
    fh->fh_Type = port;
    res = do_packet(port,
                    !pieces[0] ? ACTION_FINDOUTPUT
                    : !strcmp(pieces[0], "<") ? ACTION_FINDINPUT
                    : !strcmp(pieces[0], "+") ? ACTION_FINDUPDATE
                                              : ACTION_FINDOUTPUT,
                    MKBADDR(fh), 0, bstr(name_room, name));
    if (res == 0)
        handler_done();
    printf("  open %ld %ld", (long)res, (long)IoErr());
    if (res != 0) /* not 0: interactive; then who answers its packets */
        printf(" port %s", fh->fh_Port == NULL ? "0"
                           : fh->fh_Port == (struct MsgPort *)DOSTRUE ? "-1"
                           : fh->fh_Port == port ? "handler" : "other");
    printf("\n");
    if (res != 0) {
        for (i = 0; pieces[i] != NULL; i++) {
            static char buffer[100];

            if (!strcmp(pieces[i], "+"))
                continue;
            if (!strcmp(pieces[i], "<")) {
                res = do_packet(port, ACTION_READ, fh->fh_Arg1, (LONG)buffer,
                            sizeof(buffer));
                printf("  read %ld %ld\n", (long)res, (long)IoErr());
                continue;
            }
            res = do_packet(port, ACTION_WRITE, fh->fh_Arg1, (LONG)pieces[i],
                        (LONG)strlen(pieces[i]));
            printf("  wrote %ld %ld\n", (long)res, (long)IoErr());
        }
        res = do_packet(port, ACTION_END, fh->fh_Arg1, 0, 0);
        error = IoErr();
        handler_done();
        printf("  close %ld %ld\n", (long)res, (long)error);
    }
    FreeVec(fh);
    node->dn_Task = NULL;
}

static void ask(const char *name, const char *text)
{
    const char *pieces[2] = { text, NULL };

    ask_pieces(name, pieces);
}

static void ask2(const char *name, const char *one, const char *two)
{
    const char *pieces[3] = { one, two, NULL };

    ask_pieces(name, pieces);
}

static void ask_ours(const char *name, const char *text)
{
    mark = "==~";
    ask(name, text);
    mark = "==";
}

static void ask2_ours(const char *name, const char *one, const char *two)
{
    mark = "==~";
    ask2(name, one, two);
    mark = "==";
}

int main(int argc, char **argv)
{
    static char long_text[2001], node_name[8] __attribute__((aligned(4)));
    int i;

    setvbuf(stdout, NULL, _IOLBF, 0);
    if (argc != 2) {
        fprintf(stderr, "usage: speak_oracle HANDLER\n");
        return 20;
    }
    handler = LoadSeg((STRPTR)argv[1]);
    if (!handler) {
        fprintf(stderr, "speak_oracle: cannot load %s\n", argv[1]);
        return 20;
    }
    node = AllocVec(sizeof(*node), MEMF_PUBLIC | MEMF_CLEAR);
    node->dn_Type = DLT_DEVICE;
    node->dn_StackSize = 6000;
    node->dn_Priority = 5;
    node->dn_GlobalVec = -1;
    node->dn_SegList = handler;
    node->dn_Name = bstr(node_name, "SPEAK");
    install();
    fake_waiter = FindTask(NULL);

    /* when it speaks (SPK-004, SPK-005) */
    ask("SPEAK:", "hello world\n");
    ask_ours("SPEAK:", "hello world");
    ask2_ours("SPEAK:", "hel", "lo world\n");
    ask2("SPEAK:", "one\n", "two\n");
    ask("SPEAK:", "one\ntwo\n");
    ask_ours("SPEAK:", "Hi. How are you? Fine! End\n");
    ask("SPEAK:", "one\rtwo\r\n\n\nthree\n");
    ask("SPEAK:", "");
    ask("SPEAK:", "\n");
    for (i = 0; i < 2000; i++)
        long_text[i] = "words "[i % 6];
    ask_ours("SPEAK:", long_text);
    ask_ours("SPEAK:", "Perch\351 no? \344\366\374\n");
    ask("SPEAK:", "well-known 3.5 $10 \"quoted\"\n");

    /* options in the name (SPK-001 to SPK-003) */
    ask("SPEAK:opt/f", "hello\n");
    ask("SPEAK:opt/r/m", "hello\n");
    ask("SPEAK:opt/s200/p150", "hello\n");
    ask("SPEAK:opt/s1000/p10", "hello\n");
    ask("SPEAK:opt/s39/p321", "hello\n");
    ask_ours("SPEAK:OPT/F/S200", "hello\n");
    ask("SPEAK:opt/fr", "hello\n");
    ask("SPEAK:opt/x/f", "hello\n");
    ask_ours("SPEAK:opt", "hello\n");
    ask_ours("SPEAK:opt/", "hello\n");
    ask("SPEAK:hello", "there\n");
    ask("SPEAK:opt/v32", "hello\n");

    /* options in the text, phonemes, lines (SPK-006 to SPK-008) */
    ask_ours("SPEAK:opt/o1", "opt/f\nhello\n");
    ask("SPEAK:opt/o0", "opt/f\nhello\n");
    ask("SPEAK:", "opt/f\nhello\n");
    ask_ours("SPEAK:opt/o1", "hello opt/f there\nopt/s200\nagain\n");
    ask("SPEAK:opt/o1", "opt/f hello\n");
    ask_ours("SPEAK:opt/o1", "OPT/F\nhello\n");
    ask2_ours("SPEAK:opt/o1", "op", "t/f\nhello\n");
    ask_ours("SPEAK:opt/a1", "/HEH4LOW.\n");
    ask("SPEAK:opt/a1", "hello\n");
    ask("SPEAK:opt/a0", "hello\n");
    ask("SPEAK:opt/d1", "one\ntwo\n");
    ask("SPEAK:opt/d0", "one\ntwo\n");
    ask_ours("SPEAK:opt/d1", "one. two\n");
    ask_ours("SPEAK:opt/o1", "opt/a1\n/HEH4LOW.\nopt/a0\nhello\n");

    /* SPK-009 and SPK-012, ours: the original has no languages */
    ask_ours("SPEAK:opt/lit", "ciao\n");
    translator.lib.lib_Version = 45;
    ask_ours("SPEAK:opt/lit", "ciao\n");
    ask_ours("SPEAK:opt/litaliano/f", "ciao\n");
    ask_ours("SPEAK:opt/lpl", "dzie\361 dobry\n");
    ask_ours("SPEAK:opt/o1", "hello\nopt/lde\nhallo\nopt/l\nhello\n");
    ask_ours("SPEAK:", "Perch\303\251 no? \342\200\234Citt\303\240\342\200\235\n");
    ask_ours("SPEAK:opt/lel", "\316\272\316\261\316\271\n");
    /* SPK-013, ours: \robot typed as a command only with c1 */
    ask_ours("SPEAK:opt/c1", "\\robot hello. \\{ \\italiano ciao \\} \\x\n");
    ask_ours("SPEAK:", "\\robot hello\n");
    ask_ours("SPEAK:opt/c0", "\\robot hello\n");
    ask_ours("SPEAK:opt/o1", "opt/c1\n\\italiano ciao\nopt/c0\n\\robot hi\n");
    translator.lib.lib_Version = 37;

    /* reading and updating (SPK-004): ours opens nothing first (SPK-001) */
    {
        const char *pieces[2] = { "<", NULL };

        mark = "==~";
        ask_pieces("SPEAK:", pieces);
        pieces[0] = "+";
        ask_pieces("SPEAK:", pieces);
        mark = "==";
    }
    printf("end\n");
    return 0;
}
