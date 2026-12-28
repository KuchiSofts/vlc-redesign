/*****************************************************************************
 * text_style.c: test vlc_html_color()
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2.1 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#include <vlc_common.h>
#include <vlc_text_style.h>

static void check(const char *value, bool expected_ok, unsigned expected_color)
{
    bool ok = !expected_ok;
    const unsigned color = vlc_html_color(value, &ok);
    if (ok != expected_ok || (expected_ok && color != expected_color))
    {
        fprintf(stderr, "%s: ok=%d color=%08X (expected ok=%d color=%08X)\n",
                value, ok, color, expected_ok, expected_color);
        abort();
    }
}

int main(void)
{
    check("rgb(1,2,3)", true, 0xFF010203);
    check("rgba(1,2,3,4)", true, 0x04010203);
    check("rgb(001,002,003)", true, 0xFF010203);
    check("rgb(255,255,255)", true, 0xFFFFFFFF);
    check("rgba(255,255,255,255)", true, 0xFFFFFFFF);
    check("#010203", true, 0xFF010203);
    check("red", true, 0xFFFF0000);

    check("rgb(999,0,0)", false, 0);
    check("rgb(256,0,0)", false, 0);
    check("rgb(0,256,0)", false, 0);
    check("rgb(0,0,256)", false, 0);
    check("rgba(0,0,0,256)", false, 0);
    check("rgb(-1,2,3)", false, 0);
    check("rgb(1000,2,3)", false, 0);
    check("rgb(1,2,3", false, 0);
    check("rgb(1,2,3)junk", false, 0);
    check("rgb(1,2,3))", false, 0);
    check("rgb(1,2,3,4)", false, 0);
    check("rgb(1,2,3 )", false, 0);
    check("rgb( 1,2,3)", false, 0);
    check("rgb(1, 2, 3)", false, 0);
    check("rgba(1,2,3)", false, 0);
    check("RGB(1,2,3)", false, 0);

    // missing parts stay 0 for callers that ignore ok
    bool ok = true;
    assert(vlc_html_color("rgb(1,2)", &ok) == 0xFF010200 && !ok);
    return 0;
}
