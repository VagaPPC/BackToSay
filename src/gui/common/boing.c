/*
 * BackToSay - free speech stack for Amiga systems
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * This program is free software: you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation, either version 3 of the License, or (at your option)
 * any later version. See COPYING for details.
 */

/* The animated boing of the Special Boing Thanks window, on AmigaOS 4 (and
 * MorphOS in Phase 5; the 68k keeps the still ball of gui.c, rule gui.md).
 * The scene is that of Boing.c of VagaFileManager, by the same author,
 * made into a MUI class: a purple grid on a grey wall, a floor in
 * perspective, the red and white ball turning and bouncing, its shadow on
 * the wall.
 *
 * The ball is worked out once, when the field gets its size (floating
 * point, a pixel at a time, into integer tables); every frame is integers
 * only, and draws again only the box that holds the ball and the shadow,
 * old and new. On a screen of 15 bits or more it is made in ARGB, with
 * light and soft edges, and written with WritePixelArray (of graphics on
 * AmigaOS 4, of cybergraphics on MorphOS); on a screen with a palette the
 * same scene is made with pens in a bitmap off screen and copied with one
 * blit. */
#include <exec/memory.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <intuition/intuition.h>
#include <libraries/mui.h>

#include <clib/alib_protos.h>
#include <proto/exec.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#define NO_INLINE_STDARG
#if __has_include(<proto/muimaster.h>)
#include <proto/muimaster.h>
#else
#include <proto/muimaster_lib.h>
#endif

#include <string.h>

#include "exec_calls.h"
#include "gui.h"

#ifdef __amigaos4__
#define BOING_ARGB 1 /* WritePixelArray of graphics.library V54 */
#elif defined(__MORPHOS__)
#define BOING_ARGB 1 /* WritePixelArray of cybergraphics.library */
#include <cybergraphx/cybergraphics.h>
#include <proto/cybergraphics.h>
struct Library *CyberGfxBase;
static int cyber_users; /* fields set up: the library stays open for them */
#endif

#define TICK 40          /* ms: 25 frames a second */
#define BOING_MIN_W 256
#define BOING_MIN_H 160
#define BOING_DEF_W 320
#define BOING_DEF_H 200
#define BOING_MAX_W 640
#define BOING_MAX_H 400
#define COL_BG 0xff7f8b99UL   /* the grey blue of the original */
#define COL_GRID 0xff9b30c8UL /* purple */
#define MM_BOING_TICK (TAG_USER | 0x2b540001) /* ours, from the timer */

struct boing_scene {
    LONG w, h;          /* the field */
    LONG r, d;          /* radius and diameter of the ball */
    UWORD *lon;         /* each pixel of the ball: longitude 0..65535 */
    UBYTE *lat;         /* its band of latitude */
    UBYTE *shade;       /* its light 0..255 */
    UBYTE *alpha;       /* how much of it the ball covers 0..255 */
    LONG shadow_dx, shadow_dy;
    LONG x, y;          /* top left corner of the ball (16.16) */
    LONG vx, vy, g;     /* speed and gravity (16.16) */
    LONG floor_y;       /* the lowest y of the corner (16.16) */
    UWORD phase;        /* the turn */
    LONG prev_x, prev_y; /* the box drawn last (pixels) */
    int drawn;
#ifdef BOING_ARGB
    ULONG *bg;          /* the wall and floor, w * h ARGB */
    ULONG *tmp;         /* the box being made */
    LONG tmp_size;      /* pixels of tmp */
#endif
};

struct boing_data {
    struct boing_scene s;
    int argb; /* the screen has 15 bits or more */
    /* with pens: the wall and floor, and the box being made */
    struct BitMap *back, *work;
    struct RastPort back_rp, work_rp;
    LONG pen_bg, pen_grid, pen_red, pen_white, pen_shadow;
    struct MUI_InputHandlerNode timer;
    int ticking, moved;
};

/* ---------------------------------------------------------------- ball */

/* Square root with no libm (Newton), for 0 <= v <= about 4. */
static float boing_sqrt(float v)
{
    float s = v > 1.0f ? v : 1.0f;
    int i;

    if (v <= 0.0f)
        return 0.0f;
    for (i = 0; i < 8; i++)
        s = 0.5f * (s + v / s);
    return s;
}

/* atan2, near enough (0.005 rad) for the edges of the checks. */
static float boing_atan2(float y, float x)
{
    const float pi = 3.14159265f;
    const float ax = x < 0 ? -x : x, ay = y < 0 ? -y : y;
    float a, z;

    if (ax < 1e-6f && ay < 1e-6f)
        return 0.0f;
    if (ax >= ay) {
        z = ay / ax;
        a = (pi / 4.0f) * z - z * (z - 1.0f) * (0.2447f + 0.0663f * z);
    } else {
        z = ax / ay;
        a = pi / 2.0f -
            ((pi / 4.0f) * z - z * (z - 1.0f) * (0.2447f + 0.0663f * z));
    }
    if (x < 0)
        a = pi - a;
    if (y < 0)
        a = -a;
    return a;
}

/* The tables of each pixel of the ball, tilted as the original. */
static int build_ball(struct boing_scene *s)
{
    const float ct = 0.93969f, st = 0.34202f;         /* 20 degrees */
    const float lx = -0.45f, ly = -0.55f, lz = 0.70f; /* light, top left */
    const float pi = 3.14159265f;
    const LONG d = s->d, r = s->r;
    LONG px, py;

    s->lon = bts_alloc((ULONG)(d * d) * sizeof(UWORD), 0);
    s->lat = bts_alloc((ULONG)(d * d), 0);
    s->shade = bts_alloc((ULONG)(d * d), 0);
    s->alpha = bts_alloc((ULONG)(d * d), 1);
    if (s->lon == NULL || s->lat == NULL || s->shade == NULL ||
        s->alpha == NULL)
        return 0;
    for (py = 0; py < d; py++) {
        for (px = 0; px < d; px++) {
            const LONG k = py * d + px;
            float fx = ((float)px + 0.5f - (float)r) / (float)r;
            float fy = ((float)py + 0.5f - (float)r) / (float)r;
            float dist2 = fx * fx + fy * fy;
            const float dist = boing_sqrt(dist2);
            float cover = ((float)r - dist * (float)r) + 0.5f;
            float nz, tx, ty, l, a;
            int band;

            if (cover <= 0.0f) {
                s->alpha[k] = 0;
                continue;
            }
            if (cover > 1.0f)
                cover = 1.0f;
            if (dist2 > 1.0f) {
                fx /= dist;
                fy /= dist;
                dist2 = 1.0f;
            }
            nz = boing_sqrt(1.0f - dist2);
            s->alpha[k] = (UBYTE)(cover * 255.0f);
            l = fx * lx + fy * ly + nz * lz; /* diffuse light */
            if (l < 0.0f)
                l = 0.0f;
            s->shade[k] = (UBYTE)(255.0f * (0.30f + 0.70f * l));
            tx = fx * ct - fy * st;
            ty = fx * st + fy * ct;
            /* latitude: 8 bands of pi/8 (sin = ty) */
            band = (ty > -0.92388f) + (ty > -0.70711f) + (ty > -0.38268f) +
                   (ty > 0.0f) + (ty > 0.38268f) + (ty > 0.70711f) +
                   (ty > 0.92388f);
            s->lat[k] = (UBYTE)band;
            /* longitude: 16 slices of pi/8 */
            a = boing_atan2(tx, nz);
            s->lon[k] = (UWORD)(LONG)((a + pi) * (65536.0f / (2.0f * pi)));
        }
    }
    return 1;
}

/* Red (1) or white (2) at pixel k of the ball, in this turn. */
static int check_of(const struct boing_scene *s, LONG k)
{
    return (((UWORD)(s->lon[k] + s->phase) >> 12) + s->lat[k]) & 1 ? 1 : 2;
}

/* ----------------------------------------------------------- the field */

/* The wall with its grid and the floor in perspective, through line();
 * also where the ball touches the floor, half way into it. */
static void scene_lines(struct boing_data *b,
                        void (*line)(struct boing_data *, LONG, LONG, LONG,
                                     LONG))
{
    struct boing_scene *s = &b->s;
    const LONG w = s->w, h = s->h, cells = 14;
    const LONG left = w * 16 / 100, top = h * 12 / 100;
    const LONG bottom = h * 80 / 100, floor_b = h * 95 / 100;
    const LONG fl = w * 6 / 100, fr = w * 94 / 100;
    LONG right = w * 84 / 100, step, i, n;

    step = (right - left) / cells;
    if (step < 4)
        step = 4;
    right = left + step * cells;
    for (i = 0; i <= cells; i++) /* the wall */
        line(b, left + i * step, top, left + i * step, bottom);
    for (n = bottom; n >= top; n -= step)
        line(b, left, n, right, n);
    line(b, left, top, right, top);
    for (i = 0; i <= cells; i++) /* the floor: lines that open downwards */
        line(b, left + i * step, bottom, fl + (fr - fl) * i / cells,
             floor_b);
    for (n = 1; n <= 3; n++) {
        const LONG y = bottom + (floor_b - bottom) * n * n / 9;
        const LONG xl = left + (fl - left) * n * n / 9;
        const LONG xr = right + (fr - right) * n * n / 9;

        line(b, xl, y, xr, y);
    }
    s->floor_y = ((bottom + floor_b) / 2 - s->d) << 16;
}

#ifdef BOING_ARGB
static void argb_line(struct boing_data *b, LONG x0, LONG y0, LONG x1,
                      LONG y1)
{
    struct boing_scene *s = &b->s;
    const LONG dx = x1 > x0 ? x1 - x0 : x0 - x1, sx = x0 < x1 ? 1 : -1;
    const LONG dy = y1 > y0 ? y0 - y1 : y1 - y0, sy = y0 < y1 ? 1 : -1;
    LONG err = dx + dy, e2;

    for (;;) {
        if (x0 >= 0 && y0 >= 0 && x0 < s->w && y0 < s->h)
            s->bg[y0 * s->w + x0] = COL_GRID;
        if (x0 == x1 && y0 == y1)
            break;
        e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}
#endif

static void pen_line(struct boing_data *b, LONG x0, LONG y0, LONG x1,
                     LONG y1)
{
    Move(&b->back_rp, x0, y0);
    Draw(&b->back_rp, x1, y1);
}

static void free_scene(struct boing_data *b)
{
    struct boing_scene *s = &b->s;

    FreeVec(s->lon);
    FreeVec(s->lat);
    FreeVec(s->shade);
    FreeVec(s->alpha);
#ifdef BOING_ARGB
    FreeVec(s->bg);
    FreeVec(s->tmp);
#endif
    if (b->back != NULL || b->work != NULL)
        WaitBlit(); /* the last copy may still be going */
    if (b->back != NULL)
        FreeBitMap(b->back);
    if (b->work != NULL)
        FreeBitMap(b->work);
    b->back = b->work = NULL;
    memset(s, 0, sizeof(*s));
}

/* A pen of ours, or that of MUI when the screen gave none. */
static LONG pen_or(Object *obj, LONG pen, int mui)
{
    return pen >= 0 ? pen : (LONG)_pens(obj)[mui];
}

static int setup_scene(Object *obj, struct boing_data *b, LONG w, LONG h)
{
    struct boing_scene *s = &b->s;
    LONG fall;

    free_scene(b);
    s->w = w;
    s->h = h;
    s->r = h / 5; /* large, as the original */
    if (s->r < 14)
        s->r = 14;
    if (s->r > 56)
        s->r = 56;
    s->d = s->r * 2;
    s->shadow_dx = s->r / 2;
    s->shadow_dy = -s->r / 8;
    if (!build_ball(s)) {
        free_scene(b);
        return 0;
    }
#ifdef BOING_ARGB
    if (b->argb) {
        /* the largest box: ball, shadow and the move of one frame */
        const LONG span = s->d + s->r + 16;
        LONG i;

        s->bg = bts_alloc((ULONG)(w * h) * 4, 0);
        s->tmp_size = span * span;
        s->tmp = bts_alloc((ULONG)s->tmp_size * 4, 0);
        if (s->bg == NULL || s->tmp == NULL) {
            free_scene(b);
            return 0;
        }
        for (i = 0; i < w * h; i++)
            s->bg[i] = COL_BG;
        scene_lines(b, argb_line);
    }
#endif
    if (!b->argb) {
        struct BitMap *screen = _screen(obj)->RastPort.BitMap;
        const ULONG depth = GetBitMapAttr(screen, BMA_DEPTH);

        b->back = AllocBitMap((ULONG)w, (ULONG)h, depth, BMF_MINPLANES,
                              screen);
        b->work = AllocBitMap((ULONG)w, (ULONG)h, depth, BMF_MINPLANES,
                              screen);
        if (b->back == NULL || b->work == NULL) {
            free_scene(b);
            return 0;
        }
        InitRastPort(&b->back_rp);
        b->back_rp.BitMap = b->back;
        InitRastPort(&b->work_rp);
        b->work_rp.BitMap = b->work;
        SetAPen(&b->back_rp, (ULONG)pen_or(obj, b->pen_bg, MPEN_HALFSHINE));
        RectFill(&b->back_rp, 0, 0, w - 1, h - 1);
        SetAPen(&b->back_rp,
                (ULONG)pen_or(obj, b->pen_grid, MPEN_HALFSHADOW));
        scene_lines(b, pen_line);
    }
    /* the bounce: from the top of the field to the floor in 15 frames */
    s->x = ((w - s->d) / 3) << 16;
    s->y = (h / 12) << 16;
    fall = s->floor_y - s->y;
    if (fall < (8 << 16))
        fall = 8 << 16;
    s->g = (LONG)(((long long)fall * 2) / (15 * 15));
    if (s->g < 1)
        s->g = 1;
    s->vy = 0;
    s->vx = w >= 400 ? 3 << 16 : 2 << 16;
    s->phase = 0;
    s->drawn = 0;
    return 1;
}

static void step_scene(struct boing_scene *s)
{
    const LONG max_x = (s->w - s->d - s->shadow_dx - 1) << 16;

    s->x += s->vx;
    if (s->x < 0) {
        s->x = -s->x;
        s->vx = -s->vx;
    }
    if (s->x > max_x) {
        s->x = 2 * max_x - s->x;
        s->vx = -s->vx;
    }
    s->vy += s->g;
    s->y += s->vy;
    if (s->y > s->floor_y) {
        s->y = s->floor_y;
        s->vy = -(s->g * 15); /* the same height at every bounce */
    }
    if (s->y < 0)
        s->y = 0;
    s->phase += s->vx > 0 ? 1100 : (UWORD)-1100; /* turns the way it goes */
}

#ifdef BOING_ARGB
static ULONG blend(ULONG dst, ULONG src, ULONG a)
{
    const ULONG ia = 255 - a;
    const ULONG r = (((src >> 16) & 0xff) * a + ((dst >> 16) & 0xff) * ia) /
                    255;
    const ULONG g = (((src >> 8) & 0xff) * a + ((dst >> 8) & 0xff) * ia) / 255;
    const ULONG bl = ((src & 0xff) * a + (dst & 0xff) * ia) / 255;

    return 0xff000000UL | (r << 16) | (g << 8) | bl;
}

/* The box rx, ry, rw, rh of the field into out (ow wide): wall and floor,
 * shadow, ball. */
static void compose(const struct boing_scene *s, ULONG *out, LONG ow,
                    LONG rx, LONG ry, LONG rw, LONG rh)
{
    const LONG bx = s->x >> 16, by = s->y >> 16, d = s->d;
    LONG x, y;

    for (y = 0; y < rh; y++)
        memcpy(out + y * ow, s->bg + (ry + y) * s->w + rx, (size_t)rw * 4);
    for (y = 0; y < d; y++) { /* the shadow: dark, see-through */
        const LONG oy = by + s->shadow_dy + y - ry;

        if (oy < 0 || oy >= rh)
            continue;
        for (x = 0; x < d; x++) {
            const LONG ox = bx + s->shadow_dx + x - rx;
            const ULONG a = s->alpha[y * d + x];

            if (a == 0 || ox < 0 || ox >= rw)
                continue;
            out[oy * ow + ox] = blend(out[oy * ow + ox], 0xff000000UL,
                                      (a * 90) >> 8);
        }
    }
    for (y = 0; y < d; y++) { /* the ball */
        const LONG oy = by + y - ry;

        if (oy < 0 || oy >= rh)
            continue;
        for (x = 0; x < d; x++) {
            const LONG k = y * d + x, ox = bx + x - rx;
            const ULONG a = s->alpha[k];
            ULONG c, sh;

            if (a == 0 || ox < 0 || ox >= rw)
                continue;
            sh = s->shade[k];
            if (check_of(s, k) == 1) {
                c = 0xff000000UL | (((220 * sh) >> 8) << 16);
            } else {
                const ULONG v = (255 * sh) >> 8;

                c = 0xff000000UL | (v << 16) | (v << 8) | v;
            }
            out[oy * ow + ox] = blend(out[oy * ow + ox], c, a);
        }
    }
}

static void argb_box(const struct boing_scene *s, ULONG *out,
                     struct RastPort *rp, LONG left, LONG top, LONG x0,
                     LONG y0, LONG w, LONG h)
{
    compose(s, out, w, x0, y0, w, h);
#ifdef __MORPHOS__
    WritePixelArray((APTR)out, 0, 0, (UWORD)(w * 4), rp, (UWORD)(left + x0),
                    (UWORD)(top + y0), (UWORD)w, (UWORD)h, RECTFMT_ARGB);
#else
    WritePixelArray((APTR)out, 0, 0, (UWORD)(w * 4), PIXF_A8R8G8B8, rp,
                    (UWORD)(left + x0), (UWORD)(top + y0), (UWORD)w,
                    (UWORD)h);
#endif
}
#endif

/* With pens: the ball (shadow 0) or its shadow (1) in the work bitmap, one
 * RectFill for each run of a colour, inside the field. */
static void pen_ball(Object *obj, struct boing_data *b, int shadow)
{
    const struct boing_scene *s = &b->s;
    const LONG bx = (s->x >> 16) + (shadow ? s->shadow_dx : 0);
    const LONG by = (s->y >> 16) + (shadow ? s->shadow_dy : 0);
    const LONG red = pen_or(obj, b->pen_red, MPEN_FILL);
    const LONG white = pen_or(obj, b->pen_white, MPEN_SHINE);
    const LONG dark = pen_or(obj, b->pen_shadow, MPEN_SHADOW);
    LONG x, y;

    for (y = 0; y < s->d; y++) {
        const LONG fy = by + y;

        if (fy < 0 || fy >= s->h)
            continue;
        for (x = 0; x < s->d;) {
            const LONG k = y * s->d + x;
            const int c = s->alpha[k] < 128 ? 0
                          : shadow          ? 3
                                            : check_of(s, k);
            LONG end = x + 1;

            while (end < s->d) {
                const LONG j = y * s->d + end;
                const int e = s->alpha[j] < 128 ? 0
                              : shadow          ? 3
                                                : check_of(s, j);

                if (e != c)
                    break;
                end++;
            }
            if (c != 0) {
                LONG x0 = bx + x, x1 = bx + end - 1;

                if (x0 < 0)
                    x0 = 0;
                if (x1 > s->w - 1)
                    x1 = s->w - 1;
                if (x0 <= x1) {
                    SetAPen(&b->work_rp,
                            (ULONG)(c == 1 ? red : c == 2 ? white : dark));
                    RectFill(&b->work_rp, x0, fy, x1, fy);
                }
            }
            x = end;
        }
    }
}

static void pen_box(Object *obj, struct boing_data *b, LONG left, LONG top,
                    LONG x0, LONG y0, LONG w, LONG h)
{
    BltBitMap(b->back, x0, y0, b->work, x0, y0, w, h, 0xc0, 0xff, NULL);
    pen_ball(obj, b, 1);
    pen_ball(obj, b, 0);
    BltBitMapRastPort(b->work, x0, y0, _rp(obj), left + x0, top + y0, w, h,
                      0xc0);
}

/* The whole field, or the box of the ball and shadow, before and now. */
static void draw_scene(Object *obj, struct boing_data *b, int full)
{
    struct boing_scene *s = &b->s;
    const LONG left = _mleft(obj), top = _mtop(obj);
    const LONG bx = s->x >> 16, by = s->y >> 16;

    if (full || !s->drawn) {
#ifdef BOING_ARGB
        if (b->argb) {
            /* a strip at a time, in the small buffer */
            LONG span = s->tmp_size / s->w, y;

            if (span < 1)
                span = 1;
            for (y = 0; y < s->h; y += span)
                argb_box(s, s->tmp, _rp(obj), left, top, 0, y, s->w,
                         y + span > s->h ? s->h - y : span);
        }
#endif
        if (!b->argb)
            pen_box(obj, b, left, top, 0, 0, s->w, s->h);
        s->drawn = 1;
    } else {
        LONG x0 = bx < s->prev_x ? bx : s->prev_x;
        LONG y0 = (by < s->prev_y ? by : s->prev_y) +
                  (s->shadow_dy < 0 ? s->shadow_dy : 0);
        LONG x1 = (bx > s->prev_x ? bx : s->prev_x) + s->d + s->shadow_dx;
        LONG y1 = (by > s->prev_y ? by : s->prev_y) + s->d;

        if (x0 < 0)
            x0 = 0;
        if (y0 < 0)
            y0 = 0;
        if (x1 > s->w)
            x1 = s->w;
        if (y1 > s->h)
            y1 = s->h;
        if (x1 > x0 && y1 > y0) {
#ifdef BOING_ARGB
            if (b->argb) {
                if ((x1 - x0) * (y1 - y0) <= s->tmp_size)
                    argb_box(s, s->tmp, _rp(obj), left, top, x0, y0,
                             x1 - x0, y1 - y0);
                else
                    s->drawn = 0; /* too large: all of it next time */
            }
#endif
            if (!b->argb)
                pen_box(obj, b, left, top, x0, y0, x1 - x0, y1 - y0);
        }
    }
    s->prev_x = bx;
    s->prev_y = by;
}

/* ----------------------------------------------------------- the class */

static GUI_DISPATCHER(boing_dispatch)
{
    struct boing_data *b;
    ULONG result;

    switch (msg->MethodID) {
    case OM_NEW:
        result = DoSuperMethodA(cl, obj, msg);
        if (result != 0) {
            b = INST_DATA(cl, (Object *)result);
            memset(b, 0, sizeof(*b));
            b->pen_bg = b->pen_grid = b->pen_red = b->pen_white =
                b->pen_shadow = -1;
        }
        return result;
    case MUIM_Setup:
        if (!DoSuperMethodA(cl, obj, msg))
            return FALSE;
        b = INST_DATA(cl, obj);
#ifdef __MORPHOS__
        if (cyber_users++ == 0)
            CyberGfxBase = OpenLibrary((CONST_STRPTR)"cybergraphics.library",
                                       41);
        if (CyberGfxBase == NULL)
            b->argb = 0;
        else
#endif
#ifdef BOING_ARGB
        b->argb = GetBitMapAttr(_screen(obj)->RastPort.BitMap, BMA_DEPTH) >
                  8;
#endif
        if (!b->argb) {
            b->pen_bg = gui_pen(obj, COL_BG & 0xffffff);
            b->pen_grid = gui_pen(obj, COL_GRID & 0xffffff);
            b->pen_red = gui_pen(obj, 0xdc0000);
            b->pen_white = gui_pen(obj, 0xffffff);
            b->pen_shadow = gui_pen(obj, 0x404850);
        }
        return TRUE;
    case MUIM_Cleanup:
        b = INST_DATA(cl, obj);
        free_scene(b); /* its bitmaps are friends of this screen */
        gui_pen_free(obj, b->pen_bg);
        gui_pen_free(obj, b->pen_grid);
        gui_pen_free(obj, b->pen_red);
        gui_pen_free(obj, b->pen_white);
        gui_pen_free(obj, b->pen_shadow);
        b->pen_bg = b->pen_grid = b->pen_red = b->pen_white =
            b->pen_shadow = -1;
#ifdef __MORPHOS__
        if (--cyber_users == 0 && CyberGfxBase != NULL) {
            CloseLibrary(CyberGfxBase);
            CyberGfxBase = NULL;
        }
#endif
        return DoSuperMethodA(cl, obj, msg);
    case MUIM_Show:
        if (!DoSuperMethodA(cl, obj, msg))
            return FALSE;
        b = INST_DATA(cl, obj);
        if (!b->ticking) {
            b->timer.ihn_Object = obj;
            b->timer.ihn_Millis = TICK;
            b->timer.ihn_Flags = MUIIHNF_TIMER;
            b->timer.ihn_Method = MM_BOING_TICK;
            DoMethod(_app(obj), MUIM_Application_AddInputHandler,
                     (IPTR)&b->timer);
            b->ticking = 1;
        }
        return TRUE;
    case MUIM_Hide:
        b = INST_DATA(cl, obj);
        if (b->ticking) { /* the window closes: no frames while hidden */
            DoMethod(_app(obj), MUIM_Application_RemInputHandler,
                     (IPTR)&b->timer);
            b->ticking = 0;
        }
        return DoSuperMethodA(cl, obj, msg);
    case MM_BOING_TICK:
        b = INST_DATA(cl, obj);
        if (b->s.w != 0) {
            b->moved = 1;
            MUI_Redraw(obj, MADF_DRAWUPDATE);
        }
        return 0;
    case MUIM_AskMinMax: {
        /* MUI 5 asks a subclass with no MinMaxInfo, and keeps the sizes in
         * the area data instead; MUI 3 and Zune give the pointer */
        struct MUI_MinMax *m = ((struct MUIP_AskMinMax *)msg)->MinMaxInfo;

        DoSuperMethodA(cl, obj, msg);
        if (m == NULL)
            m = &muiAreaData(obj)->mad_MinMax;
        m->MinWidth += BOING_MIN_W;
        m->DefWidth += BOING_DEF_W;
        m->MaxWidth += BOING_MAX_W;
        m->MinHeight += BOING_MIN_H;
        m->DefHeight += BOING_DEF_H;
        m->MaxHeight += BOING_MAX_H;
        return 0;
    }
    case MUIM_Draw: {
        ULONG flags = ((struct MUIP_Draw *)msg)->flags;

        DoSuperMethodA(cl, obj, msg);
        b = INST_DATA(cl, obj);
        /* The MUI of MorphOS gives flags 0, in the message and in the
         * area (Mac mini, 22.12.2026): then a frame of the timer is an
         * update and any other call a whole drawing. */
        if (!(flags & (MADF_DRAWOBJECT | MADF_DRAWUPDATE)))
            flags = b->moved && b->s.w != 0 ? MADF_DRAWUPDATE
                                            : MADF_DRAWOBJECT;
        /* a new size (the window was made larger): a new scene */
        if (b->s.w != _mwidth(obj) || b->s.h != _mheight(obj)) {
            if (!setup_scene(obj, b, _mwidth(obj), _mheight(obj)))
                return 0;
        }
        if (flags & MADF_DRAWOBJECT) {
            draw_scene(obj, b, 1);
        } else if ((flags & MADF_DRAWUPDATE) && b->moved) {
            b->moved = 0;
            step_scene(&b->s);
            draw_scene(obj, b, 0);
        }
        return 0;
    }
    }
    return DoSuperMethodA(cl, obj, msg);
}

struct MUI_CustomClass *gui_boing_class(void)
{
    return MUI_CreateCustomClass(NULL, (ClassID)MUIC_Area, NULL,
                                 sizeof(struct boing_data),
                                 (APTR)GUI_ENTRY(boing_dispatch));
}
