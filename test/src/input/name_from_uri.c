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

    /* a host alone: without its login. An '@' can end the login, belong to a
     * password that holds a '?' or a '#', or to the query: read by the rule
     * the log is cleaned with (misc/log_secrets.c) */
    named("http://example.com", "example.com");
    named("http://tester:made-up@example.com", "example.com");
    named("http://tester:made@up@example.com", "example.com");
    named("http://tester:1234?uppw@example.com", "example.com");
    named("http://tester:1234#uppw@example.com", "example.com");
    named("http://tester:made-up@example.com?mail=a@b", "example.com");
    named("http://tester:made-up@example.com?x@y", "example.com");
    named("http://tester:pw?a=b@example.com", "example.com");
    named("http://tester:1234#a=b@example.com", "example.com");

    /* an '@' of the query or of the fragment is no login */
    named("http://example.com?mail=a@b", "example.com");
    named("http://example.com?x@y", "example.com");
    named("http://example.com#x@y", "example.com");
    named("http://[::1]?x@y", "[::1]");
    named("http://example.com:8080?mail=a@b", "example.com:8080");
    /* (digits, then a '?' with an '@' behind it and no '=' between: a port
     * or the start of a password. Read as a password: none is ever shown) */
    named("http://example.com:8080?x@y", "y");

    /* a secret given by name in the last part of a web address: its value
     * with encoded characters or without, its '=' encoded or not */
    named("http://example.com/live/password=made-up", "password=*");
    named("https://example.com/live/get;token=made-up&n=1", "get;token=*&n=1");
    named("http://example.com/live/passphrase=made%20up%20words", "passphrase=*");
    named("http://example.com/live/password=made%26up", "password=*");
    named("http://example.com/live/password%3Dmade-up", "password=*");
    /* (seen only once the name is decoded, where the value's end is not
     * known any more: it runs to the end of the name) */
    named("http://example.com/live/password%3Dmade%20up%20words", "password=*");
    named("http://example.com/live/pass%77ord=made%20up", "password=*");
    named("http://example.com/live/password%3Dmade%26up", "password=*");
    /* (and a value hidden before the decoding keeps what follows it) */
    named("http://example.com/live/token=made-up&channel=5", "token=*&channel=5");
    /* (known limit, in a web address only: a word of the list at the end of
     * another word is hidden as well) */
    named("http://example.com/films/monkey=1.mkv", "monkey=*");

    return 0;
}
