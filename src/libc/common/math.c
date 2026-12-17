/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The four functions that espeak-ng calls, only for the filters of breath and
 * Klatt voices and for SSML. Our own because those of the compiler may contain
 * FPU instructions that a 68040 and a 68060 do not have. Plain series on a
 * small interval: the error is a few units in the last place. */
#include <math.h>
#include <stdint.h>

#define LN2 0.69314718055994530942
#define COUNT(a) ((int)(sizeof(a) / sizeof((a)[0])))

union bits {
    double value;
    uint64_t all;
};

static long nearest(double x)
{
    return (long)(x < 0 ? x - 0.5 : x + 0.5);
}

/* value * 2^n, for n of a normal number */
static double scale(double value, long n)
{
    union bits power;

    power.all = (uint64_t)(n + 1023) << 52;
    return value * power.value;
}

/* term[0] + term[1] * x + term[2] * x^2 ... */
static double series(const double *term, int n, double x)
{
    double sum = term[--n];

    while (n-- > 0)
        sum = sum * x + term[n];
    return sum;
}

double exp(double x)
{
    /* ln 2 in two parts: n times the first one is exact */
    const double high = 6.93147180369123816490e-01;
    const double low = 1.90821492927058770002e-10;
    static const double terms[] = {
        1.0, 1.0, 1.0 / 2, 1.0 / 6, 1.0 / 24, 1.0 / 120, 1.0 / 720,
        1.0 / 5040, 1.0 / 40320, 1.0 / 362880, 1.0 / 3628800,
        1.0 / 39916800, 1.0 / 479001600, 1.0 / 6227020800.0
    };
    long n;

    if (x < -708)
        return 0;
    if (x > 709)
        x = 709;
    n = nearest(x * (1 / LN2));
    return scale(series(terms, COUNT(terms), x - n * high - n * low), n);
}

/* sin(x + quarters * pi / 2). The series are those of sin(x) / x and cos(x),
 * which only have even powers. */
static double sine(double x, long quarters)
{
    static const double sines[] = {
        1.0, -1.0 / 6, 1.0 / 120, -1.0 / 5040, 1.0 / 362880, -1.0 / 39916800,
        1.0 / 6227020800.0, -1.0 / 1307674368000.0, 1.0 / 355687428096000.0
    };
    static const double cosines[] = {
        1.0, -1.0 / 2, 1.0 / 24, -1.0 / 720, 1.0 / 40320, -1.0 / 3628800,
        1.0 / 479001600, -1.0 / 87178291200.0, 1.0 / 20922789888000.0,
        -1.0 / 6402373705728000.0
    };
    /* pi / 2 in two parts, as in exp() */
    const double high = 1.57079632673412561417e+00;
    const double low = 6.07710050650619224932e-11;
    const long n = nearest(x * (2 / M_PI));
    double result;

    x = x - n * high - n * low;
    quarters += n;
    if (quarters & 1)
        result = series(cosines, COUNT(cosines), x * x);
    else
        result = x * series(sines, COUNT(sines), x * x);
    return quarters & 2 ? -result : result;
}

double sin(double x)
{
    return sine(x, 0);
}

double cos(double x)
{
    return sine(x, 1);
}

double pow(double x, double y)
{
    union bits b;
    double s, square, sum = 0, whole;
    long e, n;
    int i;

    if (!(x > 0))
        return 0;
    /* x = 2^e * b, with b between 0.7 and 1.4 */
    b.value = x;
    e = (long)(b.all >> 52) - 1023;
    b.all = (b.all & (((uint64_t)1 << 52) - 1)) | ((uint64_t)1023 << 52);
    if (b.value > 1.41421356) {
        b.value /= 2;
        e++;
    }
    /* ln b = 2 * (s + s^3 / 3 + s^5 / 5 ...) */
    s = (b.value - 1) / (b.value + 1);
    square = s * s;
    for (i = 21; i > 0; i -= 2)
        sum = sum * square + 2.0 / i;
    /* the base 2 logarithm of the result; exact when x is a power of 2 */
    whole = y * e;
    if (whole > 1000)
        whole = 1000;
    if (whole < -1000)
        return 0;
    n = nearest(whole);
    return scale(exp((whole - n) * LN2 + y * sum * s), n);
}
