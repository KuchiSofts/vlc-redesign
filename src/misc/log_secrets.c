/*****************************************************************************
 * log_secrets.c: logins and tokens stay out of the log
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * Everything here reads text a server or a file may have made: one pass over
 * each line, no allocation, never a byte past the text. Tested, with the
 * sanitizers, by extras/juxtopposed/log-secrets.c.
 *****************************************************************************/

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "log_secrets.h"

/* A secret is first crossed out where it stands, so that no pass moves the
 * text; a run of these becomes one "*" at the end */
#define CROSSED '\x01'

static void CrossOut(char *from, const char *to)
{
    if (from < to)
        memset(from, CROSSED, to - from);
}

static bool IsDigit(char c)
{
    return c >= '0' && c <= '9';
}

static bool IsLetter(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static char Small(char c)
{
    return c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c;
}

/* A text starts with a name, capitals or not. The English letters only:
 * strncasecmp() follows the system's language, and in Turkish its "I" is not
 * "i", which left "COOKIE:" in the log */
static bool StartsWith(const char *text, const char *name)
{
    for (; *name != '\0'; text++, name++)
        if (Small(*text) != Small(*name))
            return false; /* (at the text's end too: it is not read past) */
    return true;
}

static bool IsOneOf(char c, const char *set)
{
    return c != '\0' && strchr(set, c) != NULL;
}

/* What an address in a text ends at */
static bool IsEnd(char c)
{
    return ((unsigned char)c <= ' ' && c != CROSSED) || c == '\x7f' || IsOneOf(c, "\"<>`");
}

static char *Find(char *from, const char *to, const char *what)
{
    const size_t length = strlen(what);
    for (; from + length <= to; from++)
        if (memcmp(from, what, length) == 0)
            return from;
    return NULL;
}

/* After a host's colon: a port, or nothing that a password would start with */
static bool IsPort(const char *text, const char *end)
{
    while (text < end && IsDigit(*text))
        text++;
    return text == end || IsOneOf(*text, "\\',.:;)]");
}

/* A name with a dot, then a path or a port ("1920x1080@60" has none) */
static bool IsDottedHost(const char *text, const char *end)
{
    bool dot = false;
    for (; text < end && (IsLetter(*text) || IsDigit(*text) || IsOneOf(*text, ".-")); text++)
        dot |= *text == '.';
    return dot && text < end && IsOneOf(*text, "/\\:");
}

/* Where the login before the host ends: the last '@' of the authority. Text
 * after a colon that is no port is a password with a character an address
 * can't hold, typed as it is or decoded: the last '@' of the line then.
 * NULL when there is no login. */
static const char *LoginEnd(const char *host, const char *end, const char *last_at,
                            bool scheme, bool unc)
{
    const char *at = NULL, *colon = NULL;
    const char *p = host;
    /* C:\ */
    if (!scheme && !unc && end - p > 2 && IsLetter(*p) && p[1] == ':' && p[2] == '\\')
        return NULL;
    if (p < end && *p == '[')
    {
        while (p < end && !IsOneOf(*p, "]@/?#"))
            p++;
        if (p == end || *p != ']')
            p = host;
    }
    for (; p < end && !IsOneOf(*p, "/?#"); p++)
    {
        if (*p == '@')
            at = p;
        else if (*p == ':' && colon == NULL)
            colon = p;
    }
    /* digits here can be a port: a "?a=" is a query, any other '?' or '#' with
     * an '@' behind it is part of a password */
    const bool port = p == end || *p == '/'
        || (*p == '?' && last_at != NULL && last_at > p
            && memchr(p, '=', (last_at < end ? last_at : end) - p) != NULL);
    if (at != NULL && (scheme || (colon != NULL && colon < at) || IsDottedHost(at + 1, end)))
        ;
    else if (colon != NULL && last_at != NULL && last_at > colon
          && (unc || !port || !IsPort(colon + 1, p)))
        at = last_at;
    else
        return NULL;
    return at;
}

/* Crosses the login out. Returns where the host starts, which may be past the
 * end of the word. */
static char *HideLogin(char *host, char *end, char *last_at, bool scheme, bool unc)
{
    const char *at = LoginEnd(host, end, last_at, scheme, unc);
    if (at == NULL)
        return host;
    CrossOut(host, at);
    return host + (at - host) + 1;
}

const char *vlc_UriLoginEnd(const char *host)
{
    return LoginEnd(host, host + strlen(host), strrchr(host, '@'), true, false);
}

/* A part of a path that looks made by a program, its file extension aside
 * (the files of a stream are only counted: segment_00012.ts) */
static void HideToken(char *from, char *to)
{
    bool file = false;
    while (to > from && IsOneOf(to[-1], "'),;:"))
        to--;
    for (char *p = to; p > from && to - p <= 6; p--)
        if (p[-1] == '.')
        {
            to = p - 1;
            file = true;
            break;
        }
    bool digit = false, letter = false, mixed = false, secret = false;
    const char *word = from; /* The.Show.S01E02.mkv is a name, whatever its length */
    for (const char *p = from; ; p++)
    {
        if (p == to || (file && *p == '.'))
        {
            secret |= digit && letter && (mixed || !file) && p - word >= 8;
            if (p == to)
                break;
            word = p + 1;
            digit = letter = mixed = false;
            continue;
        }
        if (IsDigit(*p))
        {
            digit = true;
            continue;
        }
        mixed |= digit;
        if (IsLetter(*p))
            letter = true;
        else if (!IsOneOf(*p, "_-=+%~."))
            return;
    }
    if (secret)
        CrossOut(from, to);
}

/* The folders of a Live TV server whose addresses go on with a login */
static bool IsLiveTvFolder(const char *from, const char *to)
{
    static const char *const names[] = { "live", "movie", "series", "timeshift", "hls", "hlsr", "play" };
    for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++)
        if (strlen(names[i]) == (size_t)(to - from) && StartsWith(from, names[i]))
            return true;
    return false;
}

/* path: at the first separator, or at end */
static void HideInFolders(char *path, char *end)
{
    char *starts[3], *ends[3];
    size_t count = 0;
    bool login = false;
    for (char *p = path; p < end; count++)
    {
        char *from = ++p;
        while (p < end && !IsOneOf(*p, "/\\"))
            p++;
        if (login && p < end)
            CrossOut(from, p);
        else if (p < end && IsLiveTvFolder(from, p))
            login = true;
        else
            HideToken(from, p);
        if (count < 3)
        {
            starts[count] = from;
            ends[count] = p;
        }
    }
    /* user/password/123.ts */
    if (count == 3 && starts[2] < ends[2] && IsDigit(*starts[2]) && IsPort(starts[2], ends[2]))
    {
        CrossOut(starts[0], ends[0]);
        CrossOut(starts[1], ends[1]);
    }
}

/* The values of a query, or all of a part that has no name */
static void HideInQuery(char *query, char *end)
{
    while (query < end)
    {
        char *value = query, *p = query;
        for (; p < end && *p != '&'; p++)
            if (*p == '=' && value == query)
                value = p + 1;
        CrossOut(value, p);
        query = p + 1;
    }
}

/* location: the line is a redirection. Returns where to go on reading */
static char *HideInWord(bool location, char *word, char *end, char *last_at)
{
    char *host = Find(word, end, "://");
    const bool scheme = host != NULL;
    const bool unc = !scheme && end - word > 2 && word[0] == '\\' && word[1] == '\\';
    /* a word that starts with '/': the path of a request or of a redirection,
     * not a file of this computer */
    const bool request = *word == '/'
        && (location || strncmp(end, " HTTP/", 6) == 0 || strncmp(end, " RTSP/", 6) == 0);
    if (scheme)
        host += 3;
    else
        for (host = word; host < end && IsOneOf(*host, "'(\\"); host++)
            ;
    for (;;)
    {
        char *rest = HideLogin(host, end, last_at, scheme, unc);
        if (rest >= end)
            return rest;
        char *next = Find(rest, end, "://");
        char *stop = next != NULL ? next : end;

        char *path = rest;
        bool named = false; /* a dot or a port: "h:8080", not "C:" or "films" */
        for (; path < stop && !IsOneOf(*path, "/\\?#"); path++)
            named |= *path == '.' || (*path == ':' && path + 1 < stop && IsDigit(path[1]));
        const bool network = rest > host || (scheme && path > rest)
                          || (named && *rest != '.')
                          || (path == word && request);
        char *folders = path;
        while (path < stop && !IsOneOf(*path, "?#"))
            path++;
        if (network)
            HideInFolders(folders, path);
        while (path < stop && *path != '?')
            path++;
        if (path < stop)
        {
            if (network || memchr(path, '=', end - path) != NULL)
                HideInQuery(path + 1, end);
            return end;
        }
        if (next == NULL)
            return end;
        host = next + 3;
    }
}

/* "Authorization: ..." to the end of the line, "pwd=..." to the end of the
 * value; a longer name counts too (X-Emby-Token, Set-Cookie, access_token).
 * decoded: the text was percent-decoded, and a space or a '&' after the '='
 * can be the value's own: it runs to the end of the text */
static void HideNamed(char *line, char *end, bool decoded)
{
    static const char *const names[] = {
        "password", "passwd", "passphrase", "pwd", "token", "secret", "authorization", "cookie",
        "apikey", "api-key", "api_key", "rtp-key", "rtp-salt", "csa-ck", "csa2-ck",
        "key=", "salt=",
    };
    for (char *p = line; p < end; )
    {
        size_t length = 0;
        if (IsOneOf(*p, "pPtTsSaAcCrRkK"))
            for (size_t i = 0; i < sizeof(names) / sizeof(names[0]) && length == 0; i++)
                if (StartsWith(p, names[i]))
                    length = strlen(names[i]);
        if (length == 0)
        {
            p++;
            continue;
        }
        p += length;
        if (p[-1] == '=')
            p--;
        while (p < end && (IsLetter(*p) || IsDigit(*p) || IsOneOf(*p, "_-")))
            p++;
        char *value = p;
        if (value < end && IsOneOf(*value, "\"'"))
            value++;
        while (value < end && *value == ' ')
            value++;
        if (value == end || !IsOneOf(*value, ":="))
            continue;
        if (*value++ == ':')
        {
            CrossOut(value, end);
            return;
        }
        while (value < end && *value == ' ')
            value++;
        const char quote = value < end && IsOneOf(*value, "\"'") ? *value++ : '\0';
        if (decoded)
        {
            /* (hidden before the decoding, where its end was sure: left) */
            if (quote == '\0' && value < end && *value == '*'
             && (value + 1 == end || IsEnd(value[1]) || IsOneOf(value[1], ",&;})'")))
            {
                p = value + 1;
                continue;
            }
            CrossOut(value, end);
            return;
        }
        for (p = value; p < end; p++)
            if (quote != '\0' ? *p == quote : (IsEnd(*p) || IsOneOf(*p, ",&;})'")))
                break;
        CrossOut(value, p);
    }
}

/* The end of both */
static void Shorten(char *msg)
{
    char *to = msg;
    for (const char *from = msg; *from != '\0'; from++)
        if (*from != CROSSED)
            *to++ = *from;
        else if (from[1] != CROSSED)
            *to++ = '*';
    *to = '\0';
}

void vlc_HideNamedSecrets(char *text, bool decoded)
{
    HideNamed(text, text + strlen(text), decoded);
    Shorten(text);
}

void vlc_LogHideSecrets(char *msg)
{
    for (char *line = msg; *line != '\0'; )
    {
        char *end = line + strcspn(line, "\r\n");
        char *last_at = NULL;
        const bool location = StartsWith(line + strspn(line, " "), "location:");
        for (char *p = line; p < end; p++)
            if (*p == '@')
                last_at = p;
        for (char *p = line; p < end; )
        {
            if (IsEnd(*p))
            {
                p++;
                continue;
            }
            char *word = p;
            while (p < end && !IsEnd(*p))
                p++;
            p = HideInWord(location, word, p, last_at);
        }
        HideNamed(line, end, false);
        line = end + strspn(end, "\r\n");
    }
    Shorten(msg);
}
