/*****************************************************************************
 * name_from_uri.c: the name an item takes from its address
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

/* The name is what the window's title shows and what a subtitle search sends:
 * no login, no query and no secret given by name may be in it, and an '@'
 * that is no login must not take the host's place. */

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include <vlc_common.h>
#include <vlc_input_item.h>

#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void named(const char *uri, const char *expected)
{
    input_item_t *item = input_item_New(uri, NULL);
    assert(item != NULL);
    char *name = input_item_GetName(item);
    printf("%s -> %s\n", uri, name != NULL ? name : "(none)");
    assert(name != NULL && strcmp(name, expected) == 0);
    free(name);
    input_item_Release(item);
}

int main(void)
{
    /* the last part of the path, decoded, without the query */
    named("http://example.com/films/A%20film.mkv?token=made-up", "A film.mkv");
    named("file:///tmp/The%20Secret:%20a%20film.mkv", "The Secret: a film.mkv");
    named("http://example.com/films/The%20Secret:%20a%20film.mkv",
          "The Secret: a film.mkv");
    named("file:///tmp/monkey=1.mkv", "monkey=1.mkv");

    /* a host alone: without its login, whatever the password holds */
    named("http://example.com", "example.com");
    named("http://tester:made-up@example.com", "example.com");
    named("http://tester:made@up@example.com", "example.com");
    named("http://tester:1234?uppw@example.com", "example.com");
    named("http://tester:1234#uppw@example.com", "example.com");
    named("http://tester:made-up@example.com?mail=a@b", "example.com");

    /* an '@' of the query or of the fragment is no login */
    named("http://example.com?mail=a@b", "example.com");
    named("http://example.com?x@y", "example.com");
    named("http://example.com#x@y", "example.com");

    /* a secret given by name in the last part of a web address */
    named("http://example.com/live/password=made-up", "password=*");
    named("https://example.com/live/get;token=made-up&n=1", "get;token=*&n=1");

    return 0;
}
