/*****************************************************************************
 * item_name.c: test the input item name built from a URI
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
#include <string.h>

#include <vlc_common.h>
#include <vlc_input_item.h>

static void check_name(const char *uri, const char *expected)
{
    input_item_t *item = input_item_New(uri, NULL);
    assert(item != NULL);
    char *name = input_item_GetName(item);
    assert(name != NULL);
    if (strcmp(name, expected) != 0)
    {
        fprintf(stderr, "%s: got '%s', expected '%s'\n", uri, name, expected);
        abort();
    }
    free(name);
    input_item_Release(item);
}

int main(void)
{
    check_name("http://camera/user=a&password=b", "user=a&password=*");
    check_name("http://camera/user=a&password=b&channel=1",
               "user=a&password=*&channel=1");
    check_name("http://example.com?x@y", "example.com");
    check_name("http://example.com#x@y", "example.com");
    check_name("http://example.com?mail=a@b", "example.com");
    check_name("http://example.com", "example.com");
    check_name("http://example.com/a.ts?token=SECRET", "a.ts");
    return 0;
}
