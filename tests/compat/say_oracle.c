/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Questions to a Say command: what it asks of narrator.device and of
 * translator.library for each command line, what it prints and its return
 * code. Both are fakes here, which print every call: so the answers do not
 * depend on the phonemes, and the original Say can be compared with ours.
 *
 * Usage: say_oracle SAY DIR
 *   SAY: the command; DIR: where it may write its input files, ending with
 *   ":" or "/". In the arguments "@" stands for DIR.
 * Every line of ours starts with "#", "==" or "  ": Say prints the others.
 */
#include <stdio.h>
#include <string.h>

#include <devices/narrator.h>
#include <dos/dos.h>
#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <proto/dos.h>
#include <proto/exec.h>

#define TRANSLATOR "translator.library"
#define NARRATOR "narrator.device"

static void show(const char *s, long length)
{
    long i;

    putchar('[');
    for (i = 0; i < length && (length >= 0 || s[i]); i++) {
        const unsigned char c = (unsigned char)s[i];
        if (length < 0 && c == 0)
            break;
        if (c < 32 || c > 126)
            printf("\\x%02x", c);
        else
            putchar(c);
    }
    putchar(']');
}

/* ------------------------------------------------ fake translator.library */

/* The jump table grows down from the base: entry 5 is at -6. */
struct vector {
    UWORD jmp;
    APTR function;
} __attribute__((packed));

/* Translate, and Devitt's TranslateAs, LoadAccent and SetAccent, which
 * only questions to ours use, with lib_Version 45. */
static struct {
    struct vector vector[8];
    struct Library lib;
} translator;

/* Copies the text in capitals; when it does not fit, stops after the last
 * whole word and returns minus where the next one starts, as the real one. */
static LONG fake_translate(CONST_STRPTR in __asm("a0"), LONG length __asm("d0"),
                           STRPTR out __asm("a1"), LONG room __asm("d1"))
{
    LONG i, n = 0, cut = 0, from = 0;

    printf("  translate length %ld room %ld ", (long)length, (long)room);
    show((const char *)in, length);
    for (i = 0; i < length && in[i]; i++) {
        if (n + 1 >= room) {
            if (cut == 0)
                cut = n;
            break;
        }
        out[n++] = in[i] >= 'a' && in[i] <= 'z' ? in[i] - 32 : in[i];
        if (in[i] == ' ') {
            cut = n;
            from = i + 1;
        }
    }
    if (i < length && in[i]) {
        if (room > 0)
            out[cut < room ? cut : room - 1] = 0;
        printf(" -> %ld\n", -(long)from);
        return -from;
    }
    if (room > 0)
        out[n] = 0;
    printf(" -> 0\n");
    return 0;
}

static LONG fake_translate_as(CONST_STRPTR in __asm("a0"),
                              LONG length __asm("d0"), STRPTR out __asm("a1"),
                              LONG room __asm("d1"),
                              CONST_STRPTR accent __asm("a2"))
{
    printf("  as %s:", (const char *)accent);
    return fake_translate(in, length, out, room);
}

/* every accent is installed but Polish */
static LONG fake_load_accent(CONST_STRPTR accent __asm("a0"))
{
    const int there = strcmp((const char *)accent, "polski") != 0;

    printf("  loadaccent %s -> %d\n", (const char *)accent, there);
    return there;
}

static struct Library *fake_open(void)
{
    translator.lib.lib_OpenCnt++;
    return &translator.lib;
}

static LONG fake_nothing(void)
{
    return 0;
}

static LONG fake_close(void)
{
    translator.lib.lib_OpenCnt--;
    return 0;
}

/* --------------------------------------------------- fake narrator.device */

static struct {
    struct vector vector[6];
    struct Device dev;
} narrator;

static void fill_in(struct narrator_rb *io)
{
    io->rate = DEFRATE;
    io->pitch = DEFPITCH;
    io->mode = DEFMODE;
    io->sex = DEFSEX;
    io->volume = DEFVOL;
    io->sampfreq = DEFFREQ;
    io->mouths = 0;
}

/* DoIO(), SendIO() or BeginIO(): no program can tell, so not printed. */
static void request(struct narrator_rb *io)
{
    struct IOStdReq *m = &io->message;

    if (m->io_Command != CMD_WRITE)
        printf("  command %d", m->io_Command);
    else {
        printf("  write length %ld rate %d pitch %d mode %d sex %d volume %d "
               "sampfreq %d mouths %d masks %d flags %d size %d ",
               (long)m->io_Length, io->rate, io->pitch, io->mode, io->sex,
               io->volume, io->sampfreq, io->mouths, io->nm_masks,
               io->flags, m->io_Message.mn_Length);
        show((const char *)m->io_Data, (long)m->io_Length);
        m->io_Actual = m->io_Length;
    }
    putchar('\n');
    m->io_Error = m->io_Command == CMD_READ ? ND_NoWrite : 0;
}

static void fake_begin(struct narrator_rb *io __asm("a1"))
{
    request(io);
    if (!(io->message.io_Flags & IOF_QUICK))
        ReplyMsg(&io->message.io_Message);
}

/* ------------------------------------------------- exec, for the fakes */

static APTR exec_open_lib, exec_old_open_lib, exec_close_lib;
static APTR exec_open_dev, exec_close_dev, exec_do, exec_send, exec_check,
    exec_wait_io, exec_abort;

static ULONG call(APTR f, ULONG d0, ULONG d1, APTR a0, APTR a1)
{
    register struct ExecBase *a6 __asm("a6") = SysBase;
    register ULONG rd0 __asm("d0") = d0;
    register ULONG rd1 __asm("d1") = d1;
    register APTR ra0 __asm("a0") = a0;
    register APTR ra1 __asm("a1") = a1;
    register APTR a2 __asm("a2") = f;

    __asm volatile("jsr (%5)" : "+r"(rd0), "+r"(rd1), "+a"(ra0), "+a"(ra1)
                   : "r"(a6), "a"(a2) : "cc", "memory");
    return rd0;
}

static struct Library *my_open_lib(STRPTR name __asm("a1"),
                                   ULONG version __asm("d0"))
{
    if (strcmp((char *)name, TRANSLATOR) == 0) {
        printf("  open %s version %lu\n", TRANSLATOR, (unsigned long)version);
        return fake_open();
    }
    return (struct Library *)call(exec_open_lib, version, 0, NULL, name);
}

static struct Library *my_old_open_lib(STRPTR name __asm("a1"))
{
    if (strcmp((char *)name, TRANSLATOR) == 0) {
        printf("  open %s, old call\n", TRANSLATOR);
        return fake_open();
    }
    return (struct Library *)call(exec_old_open_lib, 0, 0, NULL, name);
}

static APTR my_close_lib(struct Library *lib __asm("a1"))
{
    if (lib == &translator.lib) {
        printf("  close %s\n", TRANSLATOR);
        fake_close();
        return NULL;
    }
    return (APTR)call(exec_close_lib, 0, 0, NULL, lib);
}

static int ours(struct IORequest *io)
{
    return io != NULL && io->io_Device == &narrator.dev;
}

static LONG my_open_dev(STRPTR name __asm("a0"), ULONG unit __asm("d0"),
                        struct IORequest *io __asm("a1"),
                        ULONG flags __asm("d1"))
{
    if (strcmp((char *)name, NARRATOR) != 0)
        return (BYTE)call(exec_open_dev, unit, flags, name, io);
    printf("  open %s unit %lu flags %lu\n", NARRATOR, (unsigned long)unit,
           (unsigned long)flags);
    io->io_Device = &narrator.dev;
    io->io_Unit = (struct Unit *)&narrator; /* anything not NULL */
    io->io_Error = 0;
    fill_in((struct narrator_rb *)io);
    return 0;
}

static void my_close_dev(struct IORequest *io __asm("a1"))
{
    if (!ours(io)) {
        call(exec_close_dev, 0, 0, NULL, io);
        return;
    }
    printf("  close %s\n", NARRATOR);
    io->io_Device = NULL;
}

static LONG my_do(struct IORequest *io __asm("a1"))
{
    if (!ours(io))
        return (BYTE)call(exec_do, 0, 0, NULL, io);
    io->io_Flags = IOF_QUICK;
    request((struct narrator_rb *)io);
    return io->io_Error;
}

static void my_send(struct IORequest *io __asm("a1"))
{
    if (!ours(io)) {
        call(exec_send, 0, 0, NULL, io);
        return;
    }
    io->io_Flags = 0;
    request((struct narrator_rb *)io);
    ReplyMsg(&io->io_Message);
}

static struct IORequest *my_check(struct IORequest *io __asm("a1"))
{
    if (!ours(io))
        return (struct IORequest *)call(exec_check, 0, 0, NULL, io);
    return (io->io_Flags & IOF_QUICK) ||
           io->io_Message.mn_Node.ln_Type == NT_REPLYMSG ? io : NULL;
}

static LONG my_wait_io(struct IORequest *io __asm("a1"))
{
    if (!ours(io))
        return (BYTE)call(exec_wait_io, 0, 0, NULL, io);
    if (io->io_Flags & IOF_QUICK)
        return io->io_Error;
    while (io->io_Message.mn_Node.ln_Type != NT_REPLYMSG)
        Wait(1UL << io->io_Message.mn_ReplyPort->mp_SigBit);
    Forbid();
    Remove(&io->io_Message.mn_Node);
    Permit();
    return io->io_Error;
}

static LONG my_abort(struct IORequest *io __asm("a1"))
{
    if (!ours(io))
        return call(exec_abort, 0, 0, NULL, io);
    printf("  abortio\n");
    return 0;
}

static void jump(struct vector *v, APTR f)
{
    v->jmp = 0x4ef9; /* jmp address */
    v->function = f;
}

static void install(void)
{
    struct Library *exec = (struct Library *)SysBase;

    /* entry i of the table: Open, Close, Expunge, Reserved, the first */
    jump(&translator.vector[7], (APTR)fake_open);
    jump(&translator.vector[6], (APTR)fake_close);
    jump(&translator.vector[5], (APTR)fake_nothing);
    jump(&translator.vector[4], (APTR)fake_nothing);
    jump(&translator.vector[3], (APTR)fake_translate);
    jump(&translator.vector[2], (APTR)fake_translate_as);
    jump(&translator.vector[1], (APTR)fake_load_accent);
    jump(&translator.vector[0], (APTR)fake_nothing);
    translator.lib.lib_Node.ln_Name = (char *)TRANSLATOR;
    translator.lib.lib_Version = 37;
    translator.lib.lib_NegSize = sizeof(translator.vector);
    jump(&narrator.vector[5], (APTR)fake_nothing); /* opened by exec only */
    jump(&narrator.vector[4], (APTR)fake_nothing);
    jump(&narrator.vector[3], (APTR)fake_nothing);
    jump(&narrator.vector[2], (APTR)fake_nothing);
    jump(&narrator.vector[1], (APTR)fake_begin);
    jump(&narrator.vector[0], (APTR)my_abort);
    narrator.dev.dd_Library.lib_Node.ln_Name = (char *)NARRATOR;
    narrator.dev.dd_Library.lib_Version = 37;
    narrator.dev.dd_Library.lib_NegSize = sizeof(narrator.vector);
    CacheClearU();

    exec_old_open_lib = SetFunction(exec, -408, (ULONG (*)())my_old_open_lib);
    exec_close_lib = SetFunction(exec, -414, (ULONG (*)())my_close_lib);
    exec_open_dev = SetFunction(exec, -444, (ULONG (*)())my_open_dev);
    exec_close_dev = SetFunction(exec, -450, (ULONG (*)())my_close_dev);
    exec_do = SetFunction(exec, -456, (ULONG (*)())my_do);
    exec_send = SetFunction(exec, -462, (ULONG (*)())my_send);
    exec_check = SetFunction(exec, -468, (ULONG (*)())my_check);
    exec_wait_io = SetFunction(exec, -474, (ULONG (*)())my_wait_io);
    exec_abort = SetFunction(exec, -480, (ULONG (*)())my_abort);
    exec_open_lib = SetFunction(exec, -552, (ULONG (*)())my_open_lib);
}

/* --------------------------------------------------------- the questions */

static BPTR say;
static char dir[256];

static void file(const char *name, const char *text)
{
    char path[300];
    BPTR fh;

    snprintf(path, sizeof(path), "%s%s", dir, name);
    fh = Open((STRPTR)path, MODE_NEWFILE);
    if (fh) {
        Write(fh, (APTR)text, strlen(text));
        Close(fh);
    }
}

/* Runs Say with these arguments; input, if not NULL, is a file of dir. The
 * questions of ask_ours() have intended differences (docs/compat-contract.md,
 * section 9): their lines start with "==~". */
static const char *mark = "==";

static void ask(const char *args, const char *input)
{
    static char line[2100];
    BPTR in = 0, old = 0;
    LONG rc;
    size_t i;

    snprintf(line, sizeof(line), "%s\n", args);
    /* the drawer of the files */
    for (i = 0; line[i]; i++)
        if (line[i] == '@') {
            char rest[2100];
            snprintf(rest, sizeof(rest), "%s%s", dir, line + i + 1);
            line[i] = 0;
            strncat(line, rest, sizeof(line) - strlen(line) - 1);
            break;
        }
    printf("%s Say %s", mark, args);
    if (input != NULL) {
        char path[300];
        snprintf(path, sizeof(path), "%s%s", dir, input);
        in = Open((STRPTR)path, MODE_OLDFILE);
        printf(" < %s", input);
        if (in)
            old = SelectInput(in);
    }
    printf("\n");
    fflush(stdout);
    rc = RunCommand(say, 16384, (STRPTR)line, strlen(line));
    Flush(Output());
    if (in) {
        SelectInput(old);
        Close(in);
    }
    printf("  rc %ld\n", (long)rc);
    if (translator.lib.lib_OpenCnt != 0)
        printf("  translator.library left open: %d\n",
               translator.lib.lib_OpenCnt);
    translator.lib.lib_OpenCnt = 0;
}

static void ask_ours(const char *args, const char *input)
{
    mark = "==~";
    ask(args, input);
    mark = "==";
}

int main(int argc, char **argv)
{
    static char big[2000];
    int i;

    setvbuf(stdout, NULL, _IOLBF, 0); /* in order with what Say prints */
    if (argc != 3) {
        fprintf(stderr, "usage: say_oracle SAY DIR\n");
        return 20;
    }
    strncpy(dir, argv[2], sizeof(dir) - 1);
    say = LoadSeg((STRPTR)argv[1]);
    if (!say) {
        fprintf(stderr, "say_oracle: cannot load %s\n", argv[1]);
        return 20;
    }
    install();
    file("lines.txt", "one two\nthree\n\nfour.\n");
    file("pipe.txt", "Hello from a pipe.\nSecond line\n");
    file("empty.txt", "");
    for (i = 0; i < (int)sizeof(big) - 1; i++)
        big[i] = i % 100 == 99 ? '\n' : "words "[i % 6];
    big[sizeof(big) - 1] = 0;
    file("long.txt", big);
    file("marks.txt", "Pi is 3.5, ok! Really? Yes. End\n");
    for (i = 0; i < 700; i++)
        big[i] = "words "[i % 6];
    strcpy(big + 700, ". Short one. Two!\n");
    file("sentence.txt", big);

    ask("hello", NULL);
    ask("Hello, how are you?", NULL);
    ask("hello   world", NULL);
    ask("\"hello world\"", NULL);
    ask("well-known 3.5 $10", NULL);
    ask("-m hello", NULL);
    ask("-f hello", NULL);
    ask("-r hello", NULL);
    ask("-n hello", NULL);
    ask("-f -r hello", NULL);
    ask("-m -f hello", NULL);
    ask("-f -m hello", NULL);
    ask("-fr hello", NULL);
    ask("-fm hello", NULL);
    ask("-rf hello", NULL);
    ask("-rm hello", NULL);
    ask("-mr hello", NULL);
    ask("-nr hello", NULL);
    ask("-rn hello", NULL);
    ask("-ff hello", NULL);
    ask("-fx hello", NULL);
    ask("-fs100 hello", NULL);
    ask("-s100f hello", NULL);
    ask("-M hello", NULL);
    ask("-F hello", NULL);
    ask("hello -f", NULL);
    ask("hello -f there", NULL);
    ask("-s100 hello", NULL);
    ask("-s 100 hello", NULL);
    ask("-s40 hello", NULL);
    ask("-s39 hello", NULL);
    ask("-s400 hello", NULL);
    ask("-s401 hello", NULL);
    ask("-s0 hello", NULL);
    ask("-sabc hello", NULL);
    ask("-s-5 hello", NULL);
    ask("-s1x hello", NULL);
    ask("-s", NULL);
    ask("-s150", NULL);
    ask("-p200 hello", NULL);
    ask("-p 200 hello", NULL);
    ask("-p65 hello", NULL);
    ask("-p64 hello", NULL);
    ask("-p320 hello", NULL);
    ask("-p321 hello", NULL);
    ask("-p hello", NULL);
    ask("-s200 -p200 -f -r hello", NULL);
    ask("-s200 hello -s100 there", NULL);
    ask("-f hello -n there", NULL);
    ask("-z hello", NULL);
    ask("- hello", NULL);
    ask("-", NULL);
    ask("? hello", NULL);
    ask("\"it*\"s\" ok", NULL);
    ask("\"a*nb\"", NULL);
    ask("a\"b c\"d", NULL);
    ask("\"\"", NULL);
    ask("hello \"-f\" there", NULL);
    ask("-x @lines.txt", NULL);
    ask("-x@lines.txt", NULL);
    ask("-x @lines.txt hello", NULL);
    ask("hello -x @lines.txt", NULL);
    ask("-f -x @lines.txt", NULL);
    ask("-x @lines.txt -f", NULL);
    ask("-x @missing.txt", NULL);
    ask("-x @empty.txt", NULL);
    ask_ours("-x @long.txt", NULL);
    ask_ours("-x @marks.txt", NULL);
    ask_ours("-x @sentence.txt", NULL);
    ask("-x", NULL);
    ask("hello", "pipe.txt");
    ask_ours("-f", "pipe.txt");
    for (i = 0; i < 600; i++)
        big[i] = "words "[i % 6];
    big[600] = 0;
    {
        static char args[2100];
        snprintf(args, sizeof(args), "%s", big);
        ask_ours(args, NULL);
    }
    /* without text: the original opens its windows, ours reads the pipe */
    ask_ours("", "pipe.txt");

    /* SAY-012 to SAY-014, ours only */
    file("utf8.txt", "Perch\303\251 no? \342\200\234Citt\303\240\342\200\235\n");
    file("latin1.txt", "Perch\351 no?\n");
    ask_ours("LANG=it ciao", NULL);
    translator.lib.lib_Version = 45;
    ask_ours("LANG=it ciao", NULL);
    ask_ours("lang=Italiano ciao LANG= hello", NULL);
    ask_ours("hello LANG=de hallo -f wie geht's", NULL);
    ask_ours("LANG=pl dzie\361 dobry", NULL);
    ask_ours("LANG=klingon hello", NULL);
    ask_ours("VOICE=it-female ciao", NULL);
    ask_ours("VOICE=system-female hello", NULL);
    ask_ours("VOICE=it-child ciao", NULL);
    ask_ours("-x @utf8.txt", NULL);
    ask_ours("-x @latin1.txt", NULL);
    ask_ours("CHARSET=latin1 -x @utf8.txt", NULL);
    ask_ours("CHARSET=UTF-8 -x @latin1.txt", NULL);
    ask_ours("CHARSET=koi8 hello", NULL);
    ask_ours("LANG=pl CHARSET=utf-8 \305\274\303\263\305\202w", NULL);
    ask_ours("LANG=el \316\272\316\261\316\271", NULL);
    ask_ours("\"LANG=it\" ciao", NULL);
    translator.lib.lib_Version = 37;
    UnLoadSeg(say);
    printf("end\n");
    return 0;
}
