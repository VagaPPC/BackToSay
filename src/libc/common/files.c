/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Files and drawers over dos.library, for one process at a time. The same
 * on every Amiga system but for seeking, deleting and reading drawers:
 * AmigaOS 4 has other calls for those (__amigaos4__), MorphOS the ones of
 * AmigaOS 3. */
#include <dos/dos.h>
#ifdef __amigaos4__
#include <dos/dostags.h>
#endif
#include <proto/dos.h>

#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define BUFFER 1024

struct bts_file {
    BPTR handle; /* 0: what is written goes nowhere */
    int writing;
    int bad;
    long next, end; /* in buffer: to read, or next = waiting to be written */
    unsigned char buffer[BUFFER];
};

#ifdef __amigaos4__
struct bts_dir {
    APTR context; /* of ObtainDirContext() */
    struct dirent entry;
};
#else
struct bts_dir {
    struct FileInfoBlock info; /* first: it must be at a multiple of 4 */
    BPTR lock;
    struct dirent entry;
};
#endif

static struct bts_file out = { .writing = 1 }, err = { .writing = 1 };
FILE *const bts_stdout = &out, *const bts_stderr = &err;

/* For start.c: where the two streams of a program go. */
void bts_set_output(BPTR handle)
{
    out.handle = err.handle = handle;
}

static void set_errno(void)
{
    switch (IoErr()) {
    case ERROR_NO_FREE_STORE:
        errno = ENOMEM;
        break;
    case ERROR_OBJECT_WRONG_TYPE:
        errno = EISDIR;
        break;
    case ERROR_DIR_NOT_FOUND:
    case ERROR_OBJECT_NOT_FOUND:
    case ERROR_DEVICE_NOT_MOUNTED:
    case ERROR_INVALID_COMPONENT_NAME:
        errno = ENOENT;
        break;
    default:
        errno = EIO;
        break;
    }
}

FILE *fopen(const char *name, const char *mode)
{
    FILE *f = malloc(sizeof(*f));

    if (f == NULL) {
        errno = ENOMEM;
        return NULL;
    }
    f->writing = mode[0] == 'w';
    f->bad = 0;
    f->next = f->end = 0;
    f->handle = Open((CONST_STRPTR)name,
                     f->writing ? MODE_NEWFILE : MODE_OLDFILE);
    if (f->handle == 0) {
        set_errno();
        free(f);
        return NULL;
    }
    return f;
}

int fflush(FILE *f)
{
    if (f->writing && f->next > 0) {
        if (f->handle && Write(f->handle, f->buffer, f->next) != f->next) {
            set_errno();
            f->bad = 1;
        }
        f->next = 0;
    }
    return f->bad ? EOF : 0;
}

int fclose(FILE *f)
{
    int result = fflush(f);

    if (!Close(f->handle))
        result = EOF;
    free(f);
    return result;
}

int ferror(FILE *f)
{
    return f->bad;
}

/* Reads straight from the file or into the buffer. 0 at the end. */
static long read_some(FILE *f, void *to, long size)
{
    long n = f->writing || f->bad ? 0 : Read(f->handle, to, size);

    if (n < 0) {
        set_errno();
        f->bad = 1;
        n = 0;
    }
    return n;
}

int fgetc(FILE *f)
{
    if (f->next >= f->end) {
        f->next = 0;
        f->end = read_some(f, f->buffer, BUFFER);
        if (f->end == 0)
            return EOF;
    }
    return f->buffer[f->next++];
}

size_t fread(void *to, size_t size, size_t count, FILE *f)
{
    unsigned char *t = to;
    long left = (long)(size * count), n;

    if (left <= 0)
        return 0;
    n = f->end - f->next;
    if (n > left)
        n = left;
    memcpy(t, f->buffer + f->next, (size_t)n);
    f->next += n;
    for (t += n, left -= n; left > 0; t += n, left -= n)
        if ((n = read_some(f, t, left)) == 0)
            break;
    return (size_t)(t - (unsigned char *)to) / size;
}

char *fgets(char *to, int size, FILE *f)
{
    char *t = to;
    int c = 0;

    while (size-- > 1 && c != '\n' && (c = fgetc(f)) != EOF)
        *t++ = (char)c;
    if (t == to)
        return NULL;
    *t = 0;
    return to;
}

int fputc(int c, FILE *f)
{
    f->buffer[f->next++] = (unsigned char)c;
    if (f->next == BUFFER && fflush(f) != 0)
        return EOF;
    return (unsigned char)c;
}

size_t fwrite(const void *from, size_t size, size_t count, FILE *f)
{
    const long length = (long)(size * count);

    if (length <= 0)
        return 0;
    if (length < BUFFER) {
        const unsigned char *p = from;
        long i;
        for (i = 0; i < length; i++)
            fputc(p[i], f);
    } else if (fflush(f) == 0 && f->handle &&
               Write(f->handle, (APTR)from, length) != length) {
        set_errno();
        f->bad = 1;
    }
    return f->bad ? 0 : count;
}

int fputs(const char *text, FILE *f)
{
    while (*text)
        fputc(*text++, f);
    return f == &err ? fflush(f) : ferror(f) ? EOF : 0;
}

int puts(const char *text)
{
    fputs(text, stdout);
    return fputc('\n', stdout) == EOF ? EOF : 0;
}

int fseek(FILE *f, long offset, int from)
{
    if (fflush(f) != 0)
        return -1;
    if (from == SEEK_CUR)
        offset -= f->end - f->next;
    f->next = f->end = 0;
#ifdef __amigaos4__
    if (!ChangeFilePosition(f->handle, offset,
                            from == SEEK_SET   ? OFFSET_BEGINNING
                            : from == SEEK_CUR ? OFFSET_CURRENT
                                               : OFFSET_END)) {
#else
    if (Seek(f->handle, offset, from == SEEK_SET   ? OFFSET_BEGINNING
                                : from == SEEK_CUR ? OFFSET_CURRENT
                                                   : OFFSET_END) < 0) {
#endif
        set_errno();
        return -1;
    }
    return 0;
}

long ftell(FILE *f)
{
#ifdef __amigaos4__
    long here = (long)GetFilePosition(f->handle);
#else
    long here = Seek(f->handle, 0, OFFSET_CURRENT);
#endif

    if (here < 0) {
        set_errno();
        return -1;
    }
    return f->writing ? here + f->next : here - (f->end - f->next);
}

int remove(const char *name)
{
#ifdef __amigaos4__
    if (Delete((CONST_STRPTR)name))
#else
    if (DeleteFile((CONST_STRPTR)name))
#endif
        return 0;
    set_errno();
    return -1;
}

static void put_in_file(void *to, char c)
{
    fputc(c, to);
}

int vfprintf(FILE *f, const char *format, va_list args)
{
    int count;

    if (f == &err)
        fflush(&out); /* in the order the program wrote them */
    count = bts_format(put_in_file, f, format, args);
    if (f == &err)
        fflush(f);
    return f->bad ? -1 : count;
}

int fprintf(FILE *f, const char *format, ...)
{
    va_list args;
    int count;

    va_start(args, format);
    count = vfprintf(f, format, args);
    va_end(args);
    return count;
}

int printf(const char *format, ...)
{
    va_list args;
    int count;

    va_start(args, format);
    count = vfprintf(stdout, format, args);
    va_end(args);
    return count;
}

#ifdef __amigaos4__
int stat(const char *name, struct stat *info)
{
    struct ExamineData *data =
        ExamineObjectTags(EX_StringNameInput, (ULONG)name, TAG_END);

    if (data == NULL) {
        set_errno();
        return -1;
    }
    info->st_mode = EXD_IS_DIRECTORY(data) ? S_IFDIR : S_IFREG;
    info->st_size = data->FileSize < 0 ? 0 : (long)data->FileSize;
    FreeDosObject(DOS_EXAMINEDATA, data);
    return 0;
}

DIR *opendir(const char *name)
{
    struct bts_dir *dir = malloc(sizeof(*dir));

    if (dir == NULL)
        return NULL;
    dir->context = ObtainDirContextTags(EX_StringNameInput, (ULONG)name,
                                        EX_DataFields, EXF_NAME | EXF_TYPE,
                                        TAG_END);
    if (dir->context == NULL) {
        set_errno();
        free(dir);
        return NULL;
    }
    return dir;
}

struct dirent *readdir(DIR *dir)
{
    struct ExamineData *data = ExamineDir(dir->context);

    if (data == NULL)
        return NULL;
    snprintf(dir->entry.d_name, sizeof(dir->entry.d_name), "%s",
             (const char *)data->Name);
    return &dir->entry;
}

int closedir(DIR *dir)
{
    ReleaseDirContext(dir->context);
    free(dir);
    return 0;
}
#else
/* A lock and what there is to know about it. */
static int examine(const char *name, struct bts_dir *dir)
{
    dir->lock = Lock((CONST_STRPTR)name, SHARED_LOCK);
    if (dir->lock && Examine(dir->lock, &dir->info))
        return 1;
    set_errno();
    if (dir->lock)
        UnLock(dir->lock);
    return 0;
}

int stat(const char *name, struct stat *info)
{
    struct bts_dir *dir = malloc(sizeof(*dir));

    if (dir == NULL) {
        errno = ENOMEM;
        return -1;
    }
    if (!examine(name, dir)) {
        free(dir);
        return -1;
    }
    info->st_mode = dir->info.fib_DirEntryType > 0 ? S_IFDIR : S_IFREG;
    info->st_size = dir->info.fib_Size;
    UnLock(dir->lock);
    free(dir);
    return 0;
}

DIR *opendir(const char *name)
{
    struct bts_dir *dir = malloc(sizeof(*dir));

    if (dir == NULL)
        return NULL;
    if (!examine(name, dir)) {
        free(dir);
        return NULL;
    }
    if (dir->info.fib_DirEntryType <= 0) {
        closedir(dir);
        return NULL;
    }
    return dir;
}

struct dirent *readdir(DIR *dir)
{
    if (!ExNext(dir->lock, &dir->info))
        return NULL;
    snprintf(dir->entry.d_name, sizeof(dir->entry.d_name), "%s",
             (const char *)dir->info.fib_FileName);
    return &dir->entry;
}

int closedir(DIR *dir)
{
    UnLock(dir->lock);
    free(dir);
    return 0;
}
#endif
