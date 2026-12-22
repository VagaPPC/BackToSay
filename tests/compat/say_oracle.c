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

#include "fake_speech.h"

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
    /* SAY-016, ours only: the effect as an in-text command */
    ask_ours("EFFECT=robot hello", NULL);
    ask_ours("effect=Default hello", NULL);
    ask_ours("EFFECT=opera hello", NULL);
    ask_ours("LANG=pl CHARSET=utf-8 \305\274\303\263\305\202w", NULL);
    ask_ours("LANG=el \316\272\316\261\316\271", NULL);
    ask_ours("\"LANG=it\" ciao", NULL);
    /* SAY-017: \robot typed, without 7F, as a command only with
     * COMMANDS=ON; a \ before anything else stays text */
    ask_ours("COMMANDS=ON \\robot hello \\{ \\italiano ciao \\} \\x", NULL);
    ask_ours("\\robot hello", NULL);
    ask_ours("commands=on hello COMMANDS=off \\robot hello", NULL);
    ask_ours("COMMANDS=maybe hello", NULL);
    file("typed.txt", "\\italiano Ciao. \\robot Hello.\n");
    ask_ours("COMMANDS=ON -x @typed.txt", NULL);
    translator.lib.lib_Version = 37;
    UnLoadSeg(say);
    printf("end\n");
    return 0;
}
