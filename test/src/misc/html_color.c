/*****************************************************************************
 * html_color.c: the color a text names (vlc_html_color)
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/

/* The color of a subtitle's text, as its file writes it: a name, #RRGGBB,
 * #RRGGBBAA, rgb(r,g,b) or rgba(r,g,b,a). A part of rgb() over 255 went into
 * the part beside it: rgb(256,0,0) was black, rgba(0,0,0,256) invisible. */

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include <vlc_common.h>
#include <vlc_text_style.h>

#undef NDEBUG
#include <assert.h>
#include <stdio.h>

static int failed = 0;

/* (ARGB, as the function gives it) */
static void color(const char *text, bool expected_ok, unsigned expected)
{
    bool ok = !expected_ok;
    const unsigned got = vlc_html_color(text, &ok);
    if (ok == expected_ok && got == expected)
        return;
    failed++;
    printf("FAIL \"%s\": %s 0x%08X, wanted %s 0x%08X\n", text,
           ok ? "a color" : "no color", got, expected_ok ? "a color" : "no color", expected);
}

int main(void)
{
    color("#ff0000",    true, 0xFFFF0000);
    color("FF0000",     true, 0xFFFF0000);
    color("#11223344",  true, 0x44112233);
    color("red",        true, 0xFFFF0000);
    color("Yellow",     true, 0xFFFFFF00);

    color("rgb(255,0,0)",        true, 0xFFFF0000);
    color("rgb(0,128,255)",      true, 0xFF0080FF);
    color("rgba(10,20,30,128)",  true, 0x800A141E);
    color("rgba(0,0,0,0)",       true, 0x00000000);
    /* written with spaces, as files have it: read before, read now */
    color("rgb(255, 255, 0)",    true, 0xFFFFFF00);
    color("rgb( 1, 2, 3)",       true, 0xFF010203);

    /* a part out of range is the nearest in range, as CSS reads it */
    color("rgb(256,0,0)",        true, 0xFFFF0000);
    color("rgb(0,300,0)",        true, 0xFF00FF00);
    color("rgb(0,0,999)",        true, 0xFF0000FF);
    color("rgb(999,999,999)",    true, 0xFFFFFFFF);
    color("rgba(0,0,0,256)",     true, 0xFF000000);
    color("rgba(255,255,255,999)", true, 0xFFFFFFFF);
    color("rgb(-1,0,0)",         true, 0xFF000000);
    color("rgba(-9,-9,-9,-9)",   true, 0x00000000);

    /* no color. The value is what a caller that does not ask whether it was
     * one goes on with (most do not): the parts read so far, opaque */
    color("rgb(1,2)",    false, 0xFF010200);
    color("rgba(1,2,3)", false, 0xFF010203);
    color("rgb(a,b,c)",  false, 0xFF000000);
    color("rgb(1000,0,0)", false, 0xFF640000);
    color("rgb",         false, 0xFF000000);
    color("#12345",      false, 0);
    color("nothing",     false, 0);
    color("",            false, 0);

    printf("html colors: %d failed\n", failed);
    return failed ? 1 : 0;
}
