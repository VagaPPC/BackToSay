/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int bts_format(void (*put)(void *to, char c), void *to, const char *format,
               va_list args)
{
    int count = 0;

#define PUT(c) (put(to, (c)), count++)
    for (; *format; format++) {
        int left = 0, zero = 0, is_long = 0, width = 0, precision = -1;
        int length, zeros = 0;
        char plus = 0, sign = 0, digits[24];
        const char *text = digits;

        if (*format != '%') {
            PUT(*format);
            continue;
        }
        for (format++;; format++) {
            if (*format == '-')
                left = 1;
            else if (*format == '0')
                zero = 1;
            else if (*format == '+' || (*format == ' ' && !plus))
                plus = *format;
            else if (*format != ' ')
                break;
        }
        if (*format == '*') {
            width = va_arg(args, int);
            if (width < 0) {
                left = 1;
                width = -width;
            }
            format++;
        }
        for (; isdigit(*format); format++)
            width = width * 10 + *format - '0';
        if (*format == '.') {
            precision = 0;
            if (*++format == '*') {
                precision = va_arg(args, int);
                format++;
            }
            for (; isdigit(*format); format++)
                precision = precision * 10 + *format - '0';
        }
        for (; *format == 'l' || *format == 'h' || *format == 'z'; format++)
            is_long |= *format != 'h';

        switch (*format) {
        case 'd':
        case 'i':
        case 'u':
        case 'x':
        case 'X': {
            const unsigned base = (*format | 32) == 'x' ? 16 : 10;
            const char *names = *format == 'X' ? "0123456789ABCDEF"
                                               : "0123456789abcdef";
            char *p = digits + sizeof(digits);
            unsigned long n;

            if (*format == 'd' || *format == 'i') {
                long value = is_long ? va_arg(args, long) : va_arg(args, int);
                sign = value < 0 ? '-' : plus;
                n = value < 0 ? 0 - (unsigned long)value
                              : (unsigned long)value;
            } else {
                n = is_long ? va_arg(args, unsigned long)
                            : va_arg(args, unsigned int);
            }
            for (; n > 0; n /= base)
                *--p = names[n % base];
            text = p;
            length = (int)(digits + sizeof(digits) - p);
            if (precision < 0 && zero && !left)
                zeros = width - length - (sign != 0);
            else
                zeros = (precision < 0 ? 1 : precision) - length;
            if (precision < 0 && length == 0 && zeros < 1)
                zeros = 1; /* the number 0 */
            if (zeros < 0)
                zeros = 0;
            break;
        }
        case 's':
            text = va_arg(args, const char *);
            if (text == NULL)
                text = "(null)";
            for (length = 0; (precision < 0 || length < precision) &&
                             text[length]; length++)
                ;
            break;
        case 0:
            return count;
        default: /* %c, %% and what we do not know */
            digits[0] = *format == 'c' ? (char)va_arg(args, int) : *format;
            length = 1;
            break;
        }
        width -= length + zeros + (sign != 0);
        for (; !left && width > 0; width--)
            PUT(' ');
        if (sign)
            PUT(sign);
        for (; zeros > 0; zeros--)
            PUT('0');
        for (; length > 0; length--)
            PUT(*text++);
        for (; width > 0; width--)
            PUT(' ');
    }
#undef PUT
    return count;
}

struct space {
    char *to;
    size_t left; /* the final 0 included */
};

static void put_in_space(void *to, char c)
{
    struct space *space = to;

    if (space->left > 1) {
        *space->to++ = c;
        space->left--;
    }
}

int vsnprintf(char *to, size_t size, const char *format, va_list args)
{
    struct space space = { to, size };
    int count = bts_format(put_in_space, &space, format, args);

    if (size > 0)
        *space.to = 0;
    return count;
}

int snprintf(char *to, size_t size, const char *format, ...)
{
    va_list args;
    int count;

    va_start(args, format);
    count = vsnprintf(to, size, format, args);
    va_end(args);
    return count;
}

int sprintf(char *to, const char *format, ...)
{
    va_list args;
    int count;

    va_start(args, format);
    count = vsnprintf(to, (size_t)-1 >> 1, format, args);
    va_end(args);
    return count;
}

int sscanf(const char *text, const char *format, ...)
{
    const char *p = text;
    va_list args;
    int found = 0;

    va_start(args, format);
    for (; *format; format++) {
        int width = 0, is_long = 0, n;

        if (isspace(*format)) {
            while (isspace(*p))
                p++;
            continue;
        }
        if (*format != '%') {
            if (*p != *format) {
                if (*p == 0 && found == 0)
                    found = EOF;
                break;
            }
            p++;
            continue;
        }
        for (format++; isdigit(*format); format++)
            width = width * 10 + *format - '0';
        for (; *format == 'l'; format++)
            is_long = 1;
        if (*format != 'c')
            while (isspace(*p))
                p++;
        if (*p == 0) {
            if (found == 0)
                found = EOF;
            break;
        }
        if (*format == 'c') {
            *va_arg(args, char *) = *p++;
        } else if (*format == 's') {
            char *to = va_arg(args, char *);
            for (n = 0; *p && !isspace(*p) && (width == 0 || n < width); n++)
                *to++ = *p++;
            *to = 0;
        } else if (strchr("dux", *format) == NULL) {
            break; /* not one of ours */
        } else {
            char number[32], *end;
            long value;
            if (width == 0 || width > (int)sizeof(number) - 1)
                width = sizeof(number) - 1;
            for (n = 0; n < width && p[n]; n++)
                number[n] = p[n];
            number[n] = 0;
            value = strtol(number, &end, *format == 'x' ? 16 : 10);
            if (end == number)
                break;
            p += end - number;
            if (is_long)
                *va_arg(args, long *) = value;
            else
                *va_arg(args, int *) = (int)value;
        }
        found++;
    }
    va_end(args);
    return found;
}
