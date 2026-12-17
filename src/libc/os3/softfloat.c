/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* Arithmetic in double precision for the build without FPU. The compiler
 * calls these functions by name, and its own library does not have them. The
 * system has the best ones for the machine. */
#ifndef __HAVE_68881__
#include <proto/mathieeedoubbas.h>

double __adddf3(double a, double b) { return IEEEDPAdd(a, b); }
double __subdf3(double a, double b) { return IEEEDPSub(a, b); }
double __muldf3(double a, double b) { return IEEEDPMul(a, b); }
double __divdf3(double a, double b) { return IEEEDPDiv(a, b); }

/* The compiler only looks at the sign. */
long __eqdf2(double a, double b) { return IEEEDPCmp(a, b); }
long __nedf2(double a, double b) { return IEEEDPCmp(a, b); }
long __gtdf2(double a, double b) { return IEEEDPCmp(a, b); }
long __gedf2(double a, double b) { return IEEEDPCmp(a, b); }
long __ltdf2(double a, double b) { return IEEEDPCmp(a, b); }
long __ledf2(double a, double b) { return IEEEDPCmp(a, b); }

/* Conversions are only a matter of moving bits: quicker here than through the
 * library, and the synthesis makes thousands of them every second. */
union bits {
    double value;
    struct {
        unsigned long high, low;
    } word;
};

static double convert(unsigned long sign, unsigned long n)
{
    union bits b;
    int zeros;

    b.word.high = b.word.low = 0;
    if (n != 0) {
        zeros = __builtin_clzl(n);
        n <<= zeros; /* the first 1 is implied: the sum below adds it */
        b.word.high = sign + ((unsigned long)(1023 + 30 - zeros) << 20) +
                      (n >> 11);
        b.word.low = n << 21;
    }
    return b.value;
}

double __floatunsidf(unsigned long n)
{
    return convert(0, n);
}

double __floatsidf(long n)
{
    return n < 0 ? convert(0x80000000UL, 0 - (unsigned long)n)
                 : convert(0, (unsigned long)n);
}

long __fixdfsi(double x)
{
    union bits b;
    int exponent;
    unsigned long n;

    b.value = x;
    exponent = (int)((b.word.high >> 20) & 0x7ff) - 1023;
    if (exponent < 0)
        return 0;
    if (exponent > 30)
        return b.word.high >> 31 ? -0x7fffffffL - 1 : 0x7fffffffL;
    n = 0x80000000UL | b.word.high << 11 | b.word.low >> 21;
    n >>= 31 - exponent;
    return b.word.high >> 31 ? -(long)n : (long)n;
}
#endif
