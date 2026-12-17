/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The small C library of src/libc. This program is an ordinary one: built with
 * the C library of Linux, with ours on Linux and with ours on 68k, it must
 * print the same lines. Each line stands for thousands of results. */
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <wchar.h>
#ifndef NO_FILES
#include <dirent.h>
#include <sys/stat.h>
#endif

#include "check.h"

static void group(const char *name)
{
    printf("%-10s %08lx\n", name, digest);
    digest = 2166136261UL;
}

static int sign(int n)
{
    return n < 0 ? -1 : n > 0;
}

/* A text made of a few letters, so that words are often equal. */
static char *any_text(char *to, int most)
{
    int n = pick(most);

    to[n] = 0;
    while (n-- > 0)
        to[n] = "aAbB ,\xe8"[pick(7)];
    return to;
}

/* A text of numbers, good and bad. */
static char *any_numbers(char *to)
{
    static const char *part[] = { "0", "7", "12", "450", "99999999", " ", "  ",
                                  "\t", "-", "+", "a", "ff", ".", "%", "st",
                                  "_", "Z" };
    int n = pick(9);

    *to = 0;
    while (n-- > 0)
        strcat(to, part[pick(sizeof(part) / sizeof(part[0]))]);
    return to;
}

static void characters(void)
{
    int c;

    for (c = -1; c < 256; c++) {
        digest_number(isalnum(c) != 0);
        digest_number(isalpha(c) != 0);
        digest_number(isdigit(c) != 0);
        digest_number(islower(c) != 0);
        digest_number(isspace(c) != 0);
        digest_number(isupper(c) != 0);
        digest_number(tolower(c));
        digest_number(toupper(c));
    }
    group("ctype");
}

#define WHERE(p, s) digest_number((p) ? (long)((p) - (s)) : -1)

static void strings(void)
{
    static char a[64], b[64], room[200];
    int i;

    for (i = 0; i < 4000; i++) {
        const int n = pick(20), from = pick(8), to = pick(8);
        const char c = "aB ,\0\xe8"[pick(6)];
        char *word, *copy;

        any_text(a, 40);
        any_text(b, 5);
        digest_number((long)strlen(a));
        WHERE(strchr(a, c), a);
        WHERE(strrchr(a, c), a);
        WHERE(strstr(a, b), a);
        WHERE((char *)memchr(a, c, strlen(a)), a);
        digest_number((long)strspn(a, b));
        digest_number((long)strcspn(a, b));
        digest_number(sign(strcmp(a, b)));
        digest_number(sign(strcasecmp(a, b)));
        digest_number(sign(strncmp(a, b, (size_t)pick(4))));
        digest_number(sign(memcmp(a, b, (size_t)pick(5))));
        strcpy(room, a);
        strcat(room, b);
        strncat(room, a, (size_t)n);
        digest_text(room);
        memset(room, c, sizeof(room));
        strncpy(room + from, a, (size_t)n);
        memcpy(room + 40 + to, a + from, (size_t)n);
        memset(room + 100 + from, i, (size_t)n);
        memmove(room + 100 + to, room + 100 + from, (size_t)n);
        room[sizeof(room) - 1] = 0;
        for (word = room; word < room + sizeof(room); word++)
            digest_number(*word);
        copy = strdup(a);
        for (word = strtok(copy, b); word; word = strtok(NULL, b))
            digest_text(word);
        free(copy);
    }
    group("strings");
}

static void numbers(void)
{
    static char text[100], c, s1[100], s2[100];
    int i, a, b, e;
    unsigned x;

    for (i = 0; i < 6000; i++) {
        char *end;
        long n;

        any_numbers(text);
        errno = 0;
        n = strtol(text, &end, 10);
        /* long is shorter on 68k */
        if (errno || n > INT_MAX || n < INT_MIN)
            n = n < 0 ? -1 : -2;
        else
            digest_number(atoi(text));
        digest_number(n);
        WHERE(end, text);
        if (strlen(text) < 8) {
            digest_number(strtol(text, &end, 16));
            WHERE(end, text);
            a = b = e = 0;
            x = 0;
            c = 0;
            *s1 = *s2 = 0;
            digest_number(sscanf(text, "%d %d%d", &a, &b, &e));
            digest_number(sscanf(text, "%x", &x));
            digest_number(a + 3L * b + 5L * e + 7L * x);
            digest_number(sscanf(text, "%3s %11s", s1, s2));
            digest_text(s1);
            digest_text(s2);
            digest_number(sscanf(text, "_%c %99s", &c, s1));
            digest_number(c);
            digest_number(sscanf(text, "%2d%1s", &a, s2));
            digest_number(a);
            digest_text(s1);
            digest_text(s2);
        }
    }
    errno = 0;
    digest_number(strtol("99999999999999999999", NULL, 10) == LONG_MAX);
    digest_number(errno == ERANGE);
    digest_number(strtol("-99999999999999999999", NULL, 10) == LONG_MIN);
    group("numbers");
}

static void formats(void)
{
    static const long values[] = { 0, 1, -1, 7, -45, 1000, 65535, 99999999,
                                   INT_MAX, -INT_MAX, INT_MIN };
    static const char *end[] = { "d>", "ld>", "x>", "lX>", "s>", "c>" };
    static char format[40], out[200], text[40];
    int i;

    for (i = 0; i < 8000; i++) {
        const long n = values[pick(sizeof(values) / sizeof(values[0]))];
        const int kind = pick(6), size = pick(40);
        char *f = format;

        strcpy(f, "<%");
        f += 2;
        if (pick(3) == 0)
            *f++ = '-';
        if (kind < 2 && pick(3) == 0)
            *f++ = "+ "[pick(2)];
        if (kind < 4 && pick(3) == 0 && f[-1] != '-')
            *f++ = '0';
        if (pick(2))
            f += sprintf(f, "%d", 1 + pick(20));
        if (kind < 5 && pick(3) == 0)
            f += sprintf(f, ".%d", pick(12));
        strcpy(f, end[kind]);
        switch (kind) {
        case 0:
            digest_number(snprintf(out, (size_t)size, format, (int)n));
            break;
        case 1:
            digest_number(snprintf(out, (size_t)size, format, n));
            break;
        case 2:
            digest_number(snprintf(out, (size_t)size, format, (unsigned)n));
            break;
        case 3:
            digest_number(snprintf(out, (size_t)size, format,
                                   (unsigned long)n & 0xffffffffUL));
            break;
        case 4:
            digest_number(snprintf(out, (size_t)size, format,
                                   any_text(text, 30)));
            break;
        default:
            digest_number(snprintf(out, (size_t)size, format, 'a' + pick(9)));
            break;
        }
        if (size > 0)
            digest_text(out);
    }
    group("formats");
}

struct pair {
    short key, place;
    char more[3];
};

static int by_key(const void *a, const void *b)
{
    return ((const struct pair *)a)->key - ((const struct pair *)b)->key;
}

static void sorting(void)
{
    static struct pair list[300];
    int i, j, n;

    for (i = 0; i < 60; i++) {
        n = pick(i < 30 ? 6 : 300);
        for (j = 0; j < n; j++) {
            list[j].key = (short)(pick(40) - 20);
            list[j].place = (short)j;
            list[j].more[2] = (char)j;
        }
        qsort(list, (size_t)n, sizeof(list[0]), by_key);
        for (j = 0; j < n; j++)
            digest_number(list[j].key * 1000L + list[j].place +
                          list[j].more[2]);
    }
    group("sorting");
}

static void memory(void)
{
    static char *block[50];
    static int size[50];
    int i, j;

    for (i = 0; i < 3000; i++) {
        const int b = pick(50), old = size[b];
        const int now = pick(20) ? pick(300) : pick(20000);

        if (pick(4) == 0) {
            free(block[b]);
            block[b] = NULL;
            size[b] = 0;
            continue;
        }
        if (block[b] == NULL && pick(2)) {
            block[b] = calloc((size_t)now, 1);
            for (j = 0; j < now; j++)
                if (block[b][j] != 0)
                    digest_number(-1);
        } else {
            block[b] = realloc(block[b], (size_t)now + 1);
            for (j = 0; j < old && j < now; j++)
                if (block[b][j] != (char)(b + j))
                    digest_number(-2);
        }
        for (j = 0; j < now; j++)
            block[b][j] = (char)(b + j);
        size[b] = now;
    }
    for (i = 0; i < 50; i++)
        free(block[i]);
    group("memory");
}

static void wide(void)
{
    static char text[100];
    static wchar_t a[100], b[100], c[100];
    int i, j;

    for (i = 0; i < 4000; i++) {
        wchar_t *end;
        const int n = pick(12);

        any_numbers(text);
        for (j = 0; (a[j] = (unsigned char)text[j]) != 0; j++)
            ;
        digest_number((long)wcslen(a));
        WHERE(wcschr(a, '-'), a);
        WHERE(wcschr(a, 0), a);
        for (j = 0; j < n; j++)
            b[j] = j % 3 ? a[j % (wcslen(a) + 1)] : 0x20ac;
        b[n] = 0;
        digest_number(sign(wcsncmp(a, b, (size_t)n)));
        digest_number(sign(wcsncmp(a, a, (size_t)n)));
        wcsncpy(c, b, (size_t)n + 2);
        for (j = 0; j < n + 2; j++)
            digest_number((long)c[j]);
        if (strlen(text) < 10 && !strchr(text, 'a') && !strchr(text, 'f')) {
            digest_number((long)(wcstod(a, &end) * 2));
            WHERE(end, a);
        }
    }
    group("wide");
}

static void mathematics(void)
{
    int i;

    for (i = 0; i < 5000; i++) {
        /* integers of every size; long is shorter on 68k */
        unsigned bits = (unsigned)pick(32768) << 17;
        int n;

        bits ^= (unsigned)pick(32768) << 2;
        bits ^= (unsigned)pick(4);
        n = (int)bits >> pick(32);
        digest_number((long)(n / 3.0));
        digest_number((long)(n * 1.0));
        digest_number((long)((unsigned)n / 2.0));
        digest_number((long)((unsigned)n * 0.2501));
        digest_number((long)(n / 1e8 * 3));
    }

    for (i = 0; i < 1500; i++) {
        /* in memory: an FPU keeps more digits than a double has */
        volatile double x = i * 0.0137, y = x * 97, z = -x * 5000;

        digest_number((long)(exp(-x) * 1e7));
        digest_number((long)(cos(x) * 1e7));
        digest_number((long)(sin(y) * 1e7));
        digest_number((long)(sin(z) * 1e7));
    }
    for (i = -48; i <= 48; i++) /* half tones, as in ssml.c */
        digest_number((long)(pow(2.0, i / 24.0) * 100));
    digest_number((long)(pow(10.0, 3.5) * 1000));
    digest_number((long)(pow(0.3, -2.5) * 1000));
    digest_number((long)(exp(10.5) * 1000));
    group("math");
}

#ifndef NO_FILES
static void files(void)
{
    static const char texts[] = TESTS_DIR "/texts";
    static const char name[] = TESTS_DIR "/texts/en-long.txt";
    static char block[5000];
    struct stat info;
    struct dirent *entry;
    long size, sum = 0, names = 0;
    FILE *f = fopen(name, "r");
    DIR *dir = opendir(texts);
    int i, c;

    if (f == NULL || dir == NULL) {
        printf("cannot read the test texts\n");
        exit(1);
    }
    while (fgets(block, 50, f))
        digest_text(block);
    digest_number(fgetc(f));
    size = ftell(f);
    digest_number(size);
    for (i = 0; i < 400; i++) {
        const int how = pick(3);
        const long to = pick((int)size);
        const size_t each = (size_t)(1 + pick(9));
        const size_t count = (size_t)pick(i % 9 ? 60 : 500);

        digest_number(fseek(f, how == 0   ? to
                               : how == 1 ? to - ftell(f)
                                          : to - size,
                            how == 0 ? SEEK_SET : how == 1 ? SEEK_CUR
                                                           : SEEK_END));
        for (c = pick(5); c > 0; c--)
            digest_number(fgetc(f));
        memset(block, 0, sizeof(block));
        digest_number((long)fread(block, each, count, f));
        for (c = 0; c < (int)sizeof(block); c += 7)
            digest_number(block[c]);
        digest_number(ftell(f));
    }
    digest_number(ferror(f));
    digest_number(fclose(f));

    digest_number(stat(name, &info));
    digest_number((long)info.st_size);
    digest_number(!!S_ISDIR(info.st_mode));
    digest_number(stat(texts, &info));
    digest_number(!!S_ISDIR(info.st_mode));
    errno = 0;
    digest_number(stat(TESTS_DIR "/nothing", &info));
    digest_number(errno == ENOENT);
    errno = 0;
    digest_number(fopen(TESTS_DIR "/nothing/here", "r") != NULL);
    digest_number(errno == ENOENT);
    digest_number(opendir(TESTS_DIR "/nothing") != NULL);

    /* the order of a drawer is its own business */
    while ((entry = readdir(dir)) != NULL) {
        if (entry->d_name[0] == '.')
            continue;
        names++;
        for (i = 0; entry->d_name[i]; i++)
            sum += (i + 1) * entry->d_name[i];
    }
    closedir(dir);
    digest_number(names);
    digest_number(sum);
    group("files");
}
#endif

int main(void)
{
    characters();
    strings();
    numbers();
    formats();
    sorting();
    memory();
    wide();
    mathematics();
#ifndef NO_FILES
    files();
#endif
    printf("libc: done\n");
    return 0;
}
