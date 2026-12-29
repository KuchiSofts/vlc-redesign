/* logo-look.h: the look of the app's icon, read and drawn (logo-icons.c)
 * Copyright (C) 2026 VLC authors and VideoLAN. GPL version 2 or later.
 *
 * Nothing of Windows in it, so the tests of every system read it:
 * extras/juxtopposed/theme-logo.cpp holds it against the text
 * RedesignPalette::iconLook writes and the icon RedesignPalette::tileImage
 * draws for the window. The two change together.
 *
 *   rrggbb                          the logo's color
 *   rrggbb-rrggbb-<shape><size>     on a background of the second color: a
 *                                   circle (c), a rounded square (r) or a
 *                                   square (s), the logo 40 to 85 percent
 *   then, each once at most and in this order:
 *   -q<2 digits>                    the corners of r, 0 to 50 percent
 *   -g<rrggbb><3 digits>            the background runs to this color, at
 *                                   0 to 359 degrees as CSS counts them
 *   -f<rrggbb><2 digits>            a frame of this color, 1 to 12 percent
 */
#ifndef LOGO_LOOK_H
#define LOGO_LOOK_H

#include <math.h>
#include <stdint.h>
#include <string.h>
#include <wchar.h>

#define LOOK_LENGTH 42     /* rrggbb-rrggbb-r64-q30-grrggbb135-frrggbb04 */
#define OLD_LOOK_LENGTH 17 /* rrggbb-rrggbb-r64: all of it until 0.9.19 */

/* A look, checked: nothing else reaches a file's name or the registry.
 * (colors: 0xrrggbb) */
typedef struct {
    uint32_t logo, back;
    wchar_t shape;   /* c, r or s; 0: the logo alone */
    unsigned size;   /* the logo, in percent of the side */
    unsigned radius; /* the corners of r, in percent of the side */
    int gradient;    /* back runs to the color to, at angle */
    uint32_t to;
    unsigned angle;
    unsigned border; /* the frame, in percent of the side; 0: none */
    uint32_t frame;
} look_t;

static inline int look_color(const wchar_t *text, uint32_t *color)
{
    uint32_t rgb = 0;
    for (int i = 0; i < 6; ++i) {
        const wchar_t c = text[i];
        if (c >= L'0' && c <= L'9')
            rgb = rgb << 4 | (uint32_t)(c - L'0');
        else if (c >= L'a' && c <= L'f')
            rgb = rgb << 4 | (uint32_t)(c - L'a' + 10);
        else /* (the end of the text too) */
            return 0;
    }
    *color = rgb;
    return 1;
}

/* that many digits; -1: something else among them */
static inline int look_number(const wchar_t *text, int digits)
{
    int value = 0;
    for (int i = 0; i < digits; ++i) {
        if (text[i] < L'0' || text[i] > L'9')
            return -1;
        value = value * 10 + (int)(text[i] - L'0');
    }
    return value;
}

static inline int read_look(const wchar_t *text, look_t *look)
{
    const size_t n = wcslen(text);
    memset(look, 0, sizeof(*look));
    look->radius = 22;
    look->angle = 180;
    if (n > LOOK_LENGTH || !look_color(text, &look->logo))
        return 0;
    if (n == 6)
        return 1;
    if (n < OLD_LOOK_LENGTH)
        return 0;
    const wchar_t shape = text[14];
    const int size = look_number(text + 15, 2);
    if (text[6] != L'-' || text[13] != L'-' || !look_color(text + 7, &look->back)
        || (shape != L'c' && shape != L'r' && shape != L's') || size < 40 || size > 85)
        return 0;
    look->shape = shape;
    look->size = (unsigned)size;
    /* (each part is read to its last character before the next one is
     * looked at: nothing past the end of the text) */
    text += OLD_LOOK_LENGTH;
    if (text[0] == L'-' && text[1] == L'q') {
        const int radius = look_number(text + 2, 2);
        if (shape != L'r' || radius < 0 || radius > 50)
            return 0;
        look->radius = (unsigned)radius;
        text += 4;
    }
    if (text[0] == L'-' && text[1] == L'g') {
        const int angle = look_color(text + 2, &look->to) ? look_number(text + 8, 3) : -1;
        if (angle < 0 || angle > 359)
            return 0;
        look->gradient = 1;
        look->angle = (unsigned)angle;
        text += 11;
    }
    if (text[0] == L'-' && text[1] == L'f') {
        const int border = look_color(text + 2, &look->frame) ? look_number(text + 8, 2) : -1;
        if (border < 1 || border > 12)
            return 0;
        look->border = (unsigned)border;
        text += 10;
    }
    return !*text;
}

/* The logo's side in percent of the icon's: what was asked, and inside a
 * frame with some air around it (RedesignPalette::logoPercent) */
static inline unsigned look_logo_percent(const look_t *look)
{
    const unsigned room = 94 - 2 * look->border;
    return look->size < room ? look->size : room;
}

/* How much of a pixel a rounded square covers, 0 to 1 (8 x 8 points of it):
 * the square of the side w less inset on every side, its corners of radius */
static inline double look_covered(uint32_t w, double inset, double radius, uint32_t x, uint32_t y)
{
    const double half = w / 2., reach = half - inset;
    unsigned in = 0;
    if (reach <= 0)
        return 0;
    if (radius > reach)
        radius = reach;
    for (unsigned i = 0; i < 64; ++i) {
        double dx = fabs(x + (i % 8 + .5) / 8 - half) - (reach - radius);
        double dy = fabs(y + (i / 8 + .5) / 8 - half) - (reach - radius);
        if (dx < 0) dx = 0;
        if (dy < 0) dy = 0;
        in += dx * dx + dy * dy <= radius * radius;
    }
    return in / 64.;
}

/* The logo's opacity in the box at x, y (of a side of step), in its largest
 * drawing: the mean over the box */
static inline double look_logo_at(const uint8_t *big, uint32_t side, double x, double y, double step)
{
    double sum = 0;
    const double right = x + step, top = y + step;
    for (int j = (int)floor(y); j < top; ++j)
        for (int i = (int)floor(x); i < right; ++i) {
            if (i < 0 || j < 0 || i >= (int)side || j >= (int)side)
                continue;
            const double wide = fmin(right, i + 1) - fmax(x, i), high = fmin(top, j + 1) - fmax(y, j);
            sum += wide * high * big[((size_t)j * side + i) * 4 + 3];
        }
    return sum / (step * step * 255);
}

/* One size of the icon (w x w of B, G, R, A, the rows bottom up as an icon
 * holds them): the frame, the background inside it, the logo in the middle
 * from its largest drawing (side x side, alike) */
static inline void look_draw(uint8_t *bgra, uint32_t w, const uint8_t *big, uint32_t side, const look_t *look)
{
    const double step = side * 100. / (w * look_logo_percent(look)), from = (side - w * step) / 2;
    const double outer = look->shape == L'c' ? w / 2. : look->shape == L'r' ? w * look->radius / 100. : 0;
    /* (a frame is a pixel at least: thinner, the small sizes lose it) */
    const double frame = look->border ? fmax(1, w * look->border / 100.) : 0;
    const double inner = fmax(0, outer - frame);
    /* the second color: along a line through the middle, as long as the
     * corners need (CSS linear-gradient) */
    const double turn = look->angle * 3.14159265358979323846 / 180, wx = sin(turn), wy = -cos(turn);
    const double length = (fabs(wx) + fabs(wy)) * w;
    for (uint32_t y = 0; y < w; ++y)
        for (uint32_t x = 0; x < w; ++x, bgra += 4) {
            const double a = look_logo_at(big, side, from + x * step, from + y * step, step);
            const double whole = look_covered(w, 0, outer, x, y);
            /* (in a frame: the background over the frame's shape) */
            const double in = frame > 0 ? look_covered(w, frame, inner, x, y) : 1;
            const double alpha = frame > 0 ? in + whole * (1 - in) : whole;
            double t = 0;
            if (look->gradient) {
                t = ((x + .5 - w / 2.) * wx + (w - y - .5 - w / 2.) * wy) / length + .5;
                t = t < 0 ? 0 : t > 1 ? 1 : t;
            }
            for (int k = 0; k < 3; ++k) {
                const double back = (look->back >> 8 * k & 255)
                                    + ((double)(look->to >> 8 * k & 255) - (look->back >> 8 * k & 255)) * t;
                const double ground = frame > 0 && alpha > 0
                    ? (back * in + (look->frame >> 8 * k & 255) * whole * (1 - in)) / alpha : back;
                bgra[k] = (uint8_t)(ground + ((look->logo >> 8 * k & 255) - ground) * a + .5);
            }
            bgra[3] = (uint8_t)(alpha * 255 + .5);
        }
}

#endif
