/*
 * cpuspeed - how fast this Amiga really is, in MHz of a 68020
 *
 * Copyright (C) 2026 BackToSay contributors
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * An emulator can run faster than the processor it names, so every benchmark
 * starts with this. The loops fit in the 256 byte cache of the 68020 and
 * their time comes from its manual: a 14 MHz A1200 must give about 14. On
 * other processors the figures are only an index of speed.
 */
#include <stdio.h>

#include <devices/timer.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include <proto/timer.h>

struct Device *TimerBase;

#define LOOPS 100000UL
#define ADD_CYCLES (32 * 2 + 6)  /* 32 add.l Dn,Dn and the loop */
#define MUL_CYCLES (8 * 27 + 6)  /* 8 muls.w Dn,Dn and the loop */
#define BLOCK 65536UL
#define PASSES 16

static unsigned long now_us(void)
{
    struct EClockVal ev;
    ULONG freq = ReadEClock(&ev);
    unsigned long long t = ((unsigned long long)ev.ev_hi << 32) | ev.ev_lo;

    return (unsigned long)(t * 1000000ULL / freq);
}

static unsigned long add_loop(unsigned long n)
{
    unsigned long start = now_us();

    while (n--)
        __asm volatile(".rept 32\n\tadd.l %%d1,%%d0\n\t.endr" : : : "d0", "cc");
    return now_us() - start;
}

static unsigned long mul_loop(unsigned long n)
{
    unsigned long start = now_us();

    while (n--)
        __asm volatile(".rept 8\n\tmuls.w %%d1,%%d0\n\t.endr" : : : "d0", "cc");
    return now_us() - start;
}

static unsigned long read_loop(const unsigned long *block)
{
    unsigned long start = now_us();
    int pass;

    for (pass = 0; pass < PASSES; pass++) {
        const unsigned long *p = block;
        unsigned long n = BLOCK / 32;

        while (n--)
            __asm volatile(".rept 8\n\tmove.l (%0)+,%%d0\n\t.endr"
                           : "+a"(p) : : "d0", "cc", "memory");
    }
    return now_us() - start;
}

/* Cycles per microsecond are MHz; times 10 for one decimal. */
static unsigned long mhz10(unsigned long cycles, unsigned long us)
{
    return (unsigned long)(cycles * 10ULL / (us ? us : 1));
}

/* Not in the NDK: seen set on a Vampire V4, which also says it is a 68040. */
#define AFF_APOLLO (1 << 10)

static const char *cpu_name(UWORD flags)
{
    return flags & AFF_APOLLO ? "68080" : flags & AFF_68060 ? "68060" : flags & AFF_68040 ? "68040" :
           flags & AFF_68030 ? "68030" : flags & AFF_68020 ? "68020" : "68000";
}

/* The 68040 and 68060 set the 68881 bits only when the library that emulates
 * the missing instructions is loaded. */
static const char *fpu_name(UWORD flags)
{
    return flags & AFF_FPU40 ? "internal FPU" : flags & AFF_68882 ? "68882" :
           flags & AFF_68881 ? "68881" : "no FPU";
}

int main(void)
{
    static struct timerequest req;
    unsigned long *block;
    unsigned long add, mul, rd;

    if (OpenDevice((STRPTR)TIMERNAME, UNIT_ECLOCK, (struct IORequest *)&req, 0)) {
        fputs("cpuspeed: no timer.device\n", stderr);
        return 20;
    }
    TimerBase = req.tr_node.io_Device;
    block = AllocMem(BLOCK, MEMF_ANY); /* Fast RAM when there is some */
    if (!block) {
        CloseDevice((struct IORequest *)&req);
        fputs("cpuspeed: no memory\n", stderr);
        return 20;
    }
    add = mhz10(LOOPS * ADD_CYCLES, add_loop(LOOPS));
    mul = mhz10(LOOPS * MUL_CYCLES, mul_loop(LOOPS));
    rd = mhz10(BLOCK * PASSES, read_loop(block));
    printf("# %s, %s (flags 0x%04x), 68020 MHz: add %lu.%lu mul %lu.%lu, "
           "%s RAM read %lu.%lu MB/s\n",
           cpu_name(SysBase->AttnFlags), fpu_name(SysBase->AttnFlags),
           (unsigned)SysBase->AttnFlags, add / 10, add % 10, mul / 10, mul % 10,
           (TypeOfMem(block) & MEMF_CHIP) ? "Chip" : "Fast", rd / 10, rd % 10);
    FreeMem(block, BLOCK);
    CloseDevice((struct IORequest *)&req);
    return 0;
}
