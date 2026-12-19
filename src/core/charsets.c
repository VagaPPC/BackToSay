/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include "charsets.h"

#include <string.h>

#include "languages.h"

/* 0xa0 to 0xff, from the mappings of the Unicode Consortium. */
static const unsigned short latin2[96] = {
    0x00a0, 0x0104, 0x02d8, 0x0141, 0x00a4, 0x013d, 0x015a, 0x00a7,
    0x00a8, 0x0160, 0x015e, 0x0164, 0x0179, 0x00ad, 0x017d, 0x017b,
    0x00b0, 0x0105, 0x02db, 0x0142, 0x00b4, 0x013e, 0x015b, 0x02c7,
    0x00b8, 0x0161, 0x015f, 0x0165, 0x017a, 0x02dd, 0x017e, 0x017c,
    0x0154, 0x00c1, 0x00c2, 0x0102, 0x00c4, 0x0139, 0x0106, 0x00c7,
    0x010c, 0x00c9, 0x0118, 0x00cb, 0x011a, 0x00cd, 0x00ce, 0x010e,
    0x0110, 0x0143, 0x0147, 0x00d3, 0x00d4, 0x0150, 0x00d6, 0x00d7,
    0x0158, 0x016e, 0x00da, 0x0170, 0x00dc, 0x00dd, 0x0162, 0x00df,
    0x0155, 0x00e1, 0x00e2, 0x0103, 0x00e4, 0x013a, 0x0107, 0x00e7,
    0x010d, 0x00e9, 0x0119, 0x00eb, 0x011b, 0x00ed, 0x00ee, 0x010f,
    0x0111, 0x0144, 0x0148, 0x00f3, 0x00f4, 0x0151, 0x00f6, 0x00f7,
    0x0159, 0x016f, 0x00fa, 0x0171, 0x00fc, 0x00fd, 0x0163, 0x02d9,
};

static const unsigned short greek[96] = {
    0x00a0, 0x2018, 0x2019, 0x00a3, 0x20ac, 0x20af, 0x00a6, 0x00a7,
    0x00a8, 0x00a9, 0x037a, 0x00ab, 0x00ac, 0x00ad, 0x0000, 0x2015,
    0x00b0, 0x00b1, 0x00b2, 0x00b3, 0x0384, 0x0385, 0x0386, 0x00b7,
    0x0388, 0x0389, 0x038a, 0x00bb, 0x038c, 0x00bd, 0x038e, 0x038f,
    0x0390, 0x0391, 0x0392, 0x0393, 0x0394, 0x0395, 0x0396, 0x0397,
    0x0398, 0x0399, 0x039a, 0x039b, 0x039c, 0x039d, 0x039e, 0x039f,
    0x03a0, 0x03a1, 0x0000, 0x03a3, 0x03a4, 0x03a5, 0x03a6, 0x03a7,
    0x03a8, 0x03a9, 0x03aa, 0x03ab, 0x03ac, 0x03ad, 0x03ae, 0x03af,
    0x03b0, 0x03b1, 0x03b2, 0x03b3, 0x03b4, 0x03b5, 0x03b6, 0x03b7,
    0x03b8, 0x03b9, 0x03ba, 0x03bb, 0x03bc, 0x03bd, 0x03be, 0x03bf,
    0x03c0, 0x03c1, 0x03c2, 0x03c3, 0x03c4, 0x03c5, 0x03c6, 0x03c7,
    0x03c8, 0x03c9, 0x03ca, 0x03cb, 0x03cc, 0x03cd, 0x03ce, 0x0000,
};

/* U+00C0 to U+017F with no accent: the letters of English. */
static const char *const bases[192] = {
    "A", "A", "A", "A", "A", "A", "AE", "C", "E", "E", "E", "E", "I", "I",
    "I", "I", "D", "N", "O", "O", "O", "O", "O", "", "O", "U", "U", "U", "U",
    "Y", "TH", "ss", "a", "a", "a", "a", "a", "a", "ae", "c", "e", "e", "e",
    "e", "i", "i", "i", "i", "d", "n", "o", "o", "o", "o", "o", "", "o", "u",
    "u", "u", "u", "y", "th", "y", "A", "a", "A", "a", "A", "a", "C", "c",
    "C", "c", "C", "c", "C", "c", "D", "d", "D", "d", "E", "e", "E", "e",
    "E", "e", "E", "e", "E", "e", "G", "g", "G", "g", "G", "g", "G", "g",
    "H", "h", "H", "h", "I", "i", "I", "i", "I", "i", "I", "i", "I", "i",
    "IJ", "ij", "J", "j", "K", "k", "k", "L", "l", "L", "l", "L", "l", "L",
    "l", "L", "l", "N", "n", "N", "n", "N", "n", "n", "N", "n", "O", "o",
    "O", "o", "O", "o", "OE", "oe", "R", "r", "R", "r", "R", "r", "S", "s",
    "S", "s", "S", "s", "S", "s", "T", "t", "T", "t", "T", "t", "U", "u",
    "U", "u", "U", "u", "U", "u", "U", "u", "U", "u", "W", "w", "Y", "y",
    "Y", "Z", "z", "Z", "z", "Z", "z", "s",
};

static const struct {
    const char *name;
    int charset;
} names[] = {
    { "utf-8", BTS_CHARSET_UTF8 }, { "utf8", BTS_CHARSET_UTF8 },
    { "latin1", BTS_CHARSET_LATIN1 }, { "latin-1", BTS_CHARSET_LATIN1 },
    { "iso-8859-1", BTS_CHARSET_LATIN1 }, { "latin2", BTS_CHARSET_LATIN2 },
    { "latin-2", BTS_CHARSET_LATIN2 }, { "iso-8859-2", BTS_CHARSET_LATIN2 },
    { "greek", BTS_CHARSET_GREEK }, { "iso-8859-7", BTS_CHARSET_GREEK },
};

int bts_charset_find(const char *name)
{
    size_t i, k;

    if (name == NULL)
        return -1;
    for (i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        for (k = 0; names[i].name[k] && name[k] &&
                    (name[k] | (name[k] >= 'A' && name[k] <= 'Z' ? 32 : 0)) ==
                        names[i].name[k];
             k++)
            ;
        if (names[i].name[k] == 0 && name[k] == 0)
            return names[i].charset;
    }
    return -1;
}

int bts_charset_of_language(int language)
{
    if (language == bts_language_find("el"))
        return BTS_CHARSET_GREEK;
    if (language == bts_language_find("pl"))
        return BTS_CHARSET_LATIN2;
    return BTS_CHARSET_LATIN1;
}

/* The length of the UTF-8 sequence at text[pos] and its character; 0 if
 * there is none. */
static int utf8_at(const unsigned char *s, long length, long pos, long *c)
{
    int n, i;
    long v;

    if (s[pos] < 0xc2 || s[pos] > 0xf4)
        return 0;
    n = s[pos] >= 0xf0 ? 4 : s[pos] >= 0xe0 ? 3 : 2;
    if (pos + n > length)
        return 0;
    v = s[pos] & (0x7f >> n);
    for (i = 1; i < n; i++) {
        if ((s[pos + i] & 0xc0) != 0x80)
            return 0;
        v = v << 6 | (s[pos + i] & 0x3f);
    }
    if ((n == 3 && v < 0x800) || (n == 4 && (v < 0x10000 || v > 0x10ffff)) ||
        (v >= 0xd800 && v <= 0xdfff))
        return 0;
    *c = v;
    return n;
}

long bts_charset_next(int charset, const char *text, long length, long *pos)
{
    const unsigned char *s = (const unsigned char *)text;
    const unsigned char b = s[*pos];
    long c;
    int n;

    if (b < 0xa0 || charset == BTS_CHARSET_LATIN1) {
        if (charset == BTS_CHARSET_UTF8 && b >= 0x80 &&
            (n = utf8_at(s, length, *pos, &c)) > 0) {
            *pos += n;
            return c;
        }
        (*pos)++;
        return b;
    }
    (*pos)++;
    switch (charset) {
    case BTS_CHARSET_UTF8:
        if ((n = utf8_at(s, length, *pos - 1, &c)) > 0) {
            *pos += n - 1;
            return c;
        }
        return b;
    case BTS_CHARSET_LATIN2:
        return latin2[b - 0xa0];
    case BTS_CHARSET_GREEK:
        return greek[b - 0xa0];
    default:
        return b;
    }
}

int bts_utf8_likely(const char *text, long length)
{
    const unsigned char *s = (const unsigned char *)text;
    long pos = 0, c;
    int found = 0;

    while (pos < length) {
        int n;

        if (s[pos] < 0x80) {
            pos++;
            continue;
        }
        n = utf8_at(s, length, pos, &c);
        if (n == 0)
            return 0;
        found = 1;
        pos += n;
    }
    return found;
}

long bts_lower(long c)
{
    if ((c >= 'A' && c <= 'Z') || (c >= 0xc0 && c <= 0xde && c != 0xd7))
        return c + 32;
    if ((c >= 0x100 && c <= 0x137) || (c >= 0x14a && c <= 0x177))
        return c | 1;
    if (((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17e)) && (c & 1))
        return c + 1;
    if (c == 0x178)
        return 0xff;
    if (c >= 0x391 && c <= 0x3ab && c != 0x3a2)
        return c + 32;
    if (c == 0x386)
        return 0x3ac;
    if (c >= 0x388 && c <= 0x38a)
        return c + 37;
    if (c == 0x38c)
        return 0x3cc;
    if (c == 0x38e || c == 0x38f)
        return c + 63;
    return c;
}

/* The byte of c in an 8-bit set; 0: it has none. */
static int byte_of(long c, int charset)
{
    int i;

    if (c < 0xa0)
        return c >= 0x80 ? 0 : (int)c;
    if (charset == BTS_CHARSET_LATIN1)
        return c <= 0xff ? (int)c : 0;
    for (i = 0; i < 96; i++)
        if ((charset == BTS_CHARSET_LATIN2 ? latin2[i] : greek[i]) == c)
            return 0xa0 + i;
    return 0;
}

/* What to write for a character that the set has not. */
static const char *nearest(long c)
{
    switch (c) {
    case 0x2018: case 0x2019: case 0x201a: case 0x2032: case 0x00b4:
        return "'";
    case 0x201c: case 0x201d: case 0x201e: case 0x2033: case 0x00ab:
    case 0x00bb:
        return "\"";
    case 0x2010: case 0x2011: case 0x2012: case 0x2013: case 0x2014:
    case 0x2015: case 0x2212:
        return "-";
    case 0x2026:
        return "...";
    case 0x20ac:
        return "EUR";
    case 0x00a0: case 0x2002: case 0x2003: case 0x2009: case 0x202f:
        return " ";
    }
    if (c >= 0xc0 && c < 0x180 && bases[c - 0xc0][0])
        return bases[c - 0xc0];
    return " ";
}

int bts_charset_best(int from, const char *text, long length)
{
    static const int sets[3] = { BTS_CHARSET_LATIN1, BTS_CHARSET_LATIN2,
                                 BTS_CHARSET_GREEK };
    long count[3] = { 0, 0, 0 }, pos = 0;
    int i, best = 0;

    while (pos < length) {
        const long c = bts_charset_next(from, text, length, &pos);

        if (c >= 0x80)
            for (i = 0; i < 3; i++)
                count[i] += byte_of(c, sets[i]) != 0;
    }
    for (i = 1; i < 3; i++)
        if (count[i] > count[best])
            best = i;
    return sets[best];
}

static long put(char *out, long room, long at, int byte)
{
    if (at < room - 1)
        out[at] = (char)byte;
    return at + 1;
}

long bts_charset_convert(int from, const char *in, long length, int to,
                         char *out, long room)
{
    long pos = 0, at = 0;

    if (room <= 0)
        return 0;
    while (pos < length && at < room - 1) {
        long c = bts_charset_next(from, in, length, &pos);
        int b;

        if (c >= 0x10000) /* emoji and such: not for a voice */
            c = ' ';

        if (to == BTS_CHARSET_UTF8) {
            if (c < 0x80) {
                at = put(out, room, at, (int)c);
            } else if (c < 0x800) {
                if (at + 2 >= room)
                    break;
                at = put(out, room, at, 0xc0 | (int)(c >> 6));
                at = put(out, room, at, 0x80 | (int)(c & 0x3f));
            } else {
                if (at + 3 >= room)
                    break;
                at = put(out, room, at, 0xe0 | (int)(c >> 12));
                at = put(out, room, at, 0x80 | (int)(c >> 6 & 0x3f));
                at = put(out, room, at, 0x80 | (int)(c & 0x3f));
            }
            continue;
        }
        b = byte_of(c, to);
        if (b != 0 || c == 0) {
            at = put(out, room, at, b);
        } else {
            const char *n = nearest(c);

            if (at + (long)strlen(n) >= room)
                break;
            while (*n)
                at = put(out, room, at, *n++);
        }
    }
    out[at < room ? at : room - 1] = 0;
    return at < room ? at : room - 1;
}
