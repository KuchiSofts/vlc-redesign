/*****************************************************************************
 * lua-item-meta.c: the custom meta of an item a Lua script gives
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * Run by extras/juxtopposed/ci/unit-tests.sh with the sanitizers, which cuts
 * file_is_playlist() and vlclua_read_custom_meta_data() out of
 * modules/lua/vlc.c as they stand there (lua-item-meta-fns.c): the rest of
 * that file needs the whole of libvlccore. What they call is stood in for
 * here.
 *
 * Two things are held: a key that is not a string is skipped (read as a
 * string it was changed in place, the walk of the table then raised "invalid
 * key to 'next'" with the item's lock held, and for the result of a playlist
 * script that ended the program), and the meta of an item marked "trusted"
 * have the playlist's priority.
 *****************************************************************************/

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>

typedef struct vlc_object_t vlc_object_t;
typedef int vlc_mutex_t;
typedef struct vlc_meta_t vlc_meta_t;
typedef enum { VLC_META_PRIORITY_BASIC, VLC_META_PRIORITY_PLAYLIST } vlc_meta_priority_t;
typedef struct { vlc_mutex_t lock; vlc_meta_t *p_meta; } input_item_t;

static int locked;
static char got[512];

static void add(const char *fmt, const char *a, const char *b, const char *c)
{
    const size_t len = strlen(got);
    snprintf(got + len, sizeof(got) - len, fmt, a, b, c);
}

static void vlc_mutex_lock(vlc_mutex_t *m) { (void)m; locked++; }
static void vlc_mutex_unlock(vlc_mutex_t *m) { (void)m; locked--; }
static vlc_meta_t *vlc_meta_New(void) { return (vlc_meta_t *)got; }
static void vlc_meta_SetExtraWithPriority(vlc_meta_t *m, const char *key, const char *value,
                                          vlc_meta_priority_t priority)
{
    (void)m;
    add("%s=%s:%s ", key, value, priority == VLC_META_PRIORITY_PLAYLIST ? "PLAYLIST" : "BASIC");
}
#define msg_Err(o, ...) ((void)(o), add("%s%s%s", "ERR ", "", ""))

#include "lua-item-meta-fns.c"

static int call(lua_State *L)
{
    input_item_t item = { 0, NULL };
    vlclua_read_custom_meta_data(NULL, L, &item);
    return 0;
}

static int failed;

/* What the reader did with an item, as words: "key=value:PRIORITY" for each
 * meta it set, "ERR" for each it refused with a message. The order of a
 * table's keys is not fixed, so the words are compared as a set. */
static void one(const char *item, const char *want)
{
    lua_State *L = luaL_newstate();
    if (L == NULL)
        exit(2);
    luaL_openlibs(L);
    char code[400];
    snprintf(code, sizeof(code), "return %s", item);
    got[0] = '\0';
    locked = 0;
    lua_pushcfunction(L, call);
    if (luaL_dostring(L, code))
    {
        printf("the case itself is wrong: %s\n", item);
        exit(2);
    }
    const int top = lua_gettop(L);
    if (lua_pcall(L, 1, 0, 0))
        add("%s%s%s", "LUA-ERROR(", lua_tostring(L, -1), ") ");
    else if (lua_gettop(L) != top - 2)
        add("%s%s%s", "STACK ", "", "");
    if (locked != 0)
        add("%s%s%s", "LOCK-HELD ", "", "");

    bool ok = strlen(got) == strlen(want);
    char words[512];
    snprintf(words, sizeof(words), "%s", want);
    for (char *word = strtok(words, " "); ok && word != NULL; word = strtok(NULL, " "))
    {
        char padded[300];
        snprintf(padded, sizeof(padded), "%s ", word);
        const char *found = strstr(got, padded);
        ok = found != NULL && (found == got || found[-1] == ' ');
    }
    if (!ok)
    {
        failed++;
        printf("FAILED %s\n   got:  %s\n   want: %s\n", item, got, want);
    }
    lua_close(L);
}

int main(void)
{
    /* the priority is the item's */
    one("{ meta = { foo = 'bar' } }", "foo=bar:BASIC ");
    one("{ trusted = false, meta = { foo = 'bar' } }", "foo=bar:BASIC ");
    one("{ trusted = 'yes', meta = { foo = 'bar' } }", "foo=bar:BASIC ");
    one("{ trusted = true, meta = { foo = 'bar' } }", "foo=bar:PLAYLIST ");
    one("{ trusted = true, meta = { foo = 'bar', baz = 'q' } }", "foo=bar:PLAYLIST baz=q:PLAYLIST ");

    /* a key that is not a string: skipped, the others are taken */
    one("{ meta = { 'x', foo = 'bar' } }", "ERR foo=bar:BASIC ");
    one("{ trusted = true, meta = { 'x', 'y', foo = 'bar' } }", "ERR ERR foo=bar:PLAYLIST ");
    one("{ meta = { [1.5] = 'x', foo = 'bar' } }", "ERR foo=bar:BASIC ");
    one("{ meta = { [true] = 'x', foo = 'bar' } }", "ERR foo=bar:BASIC ");

    /* a value: a string or a number */
    one("{ meta = { foo = 5 } }", "foo=5:BASIC ");
    one("{ meta = { foo = true, bar = 'b' } }", "ERR bar=b:BASIC ");

    /* no table of meta */
    one("{ meta = 'text' }", "");
    one("{ meta = {} }", "");
    one("{ }", "");

    if (failed != 0)
    {
        printf("%d of the cases failed\n", failed);
        return 1;
    }
    printf("lua-item-meta: all passed (%s)\n", LUA_RELEASE);
    return 0;
}
