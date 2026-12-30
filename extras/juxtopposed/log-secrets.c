/*****************************************************************************
 * log-secrets.c: what the log leaves out (src/misc/log_secrets.c)
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *
 * Run by extras/juxtopposed/ci/unit-tests.sh with the sanitizers. Every login
 * and token here is made up.
 *****************************************************************************/

#include <locale.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "../../src/misc/log_secrets.h"

static int failed;

static char *Hidden(const char *text)
{
    /* (the exact size: the sanitizer sees one byte past it) */
    const size_t size = strlen(text) + 1;
    char *copy = malloc(size);
    if (copy == NULL)
        abort();
    memcpy(copy, text, size);
    vlc_LogHideSecrets(copy);
    return copy;
}

static void Check(const char *text, const char *wanted)
{
    char *got = Hidden(text);
    if (strcmp(got, wanted) != 0)
    {
        failed++;
        printf("FAIL: %s\n  got:  %s\n  want: %s\n", text, got, wanted);
    }
    char *again = Hidden(got);
    if (strcmp(again, got) != 0)
    {
        failed++;
        printf("FAIL: not the same the second time: %s\n  then: %s\n", got, again);
    }
    free(again);
    free(got);
}

/* Whatever else becomes of the line, none of these words is left in it */
static void Gone(const char *text, const char *secret)
{
    char *got = Hidden(text);
    if (strstr(text, secret) == NULL || strstr(got, secret) != NULL)
    {
        failed++;
        printf("FAIL: \"%s\" is still in: %s\n", secret, got);
    }
    free(got);
}

static void Same(const char *text)
{
    Check(text, text);
}

static void Logins(void)
{
    Check("creating access: http://tester:made-up-pw@127.0.0.1:8093/clip.wav",
          "creating access: http://*@127.0.0.1:8093/clip.wav");
    Check("`http://tester:made-up-pw@127.0.0.1:8093/clip.wav' gives access `http' demux `any' "
          "path `tester:made-up-pw@127.0.0.1:8093/clip.wav'",
          "`http://*@127.0.0.1:8093/clip.wav' gives access `http' demux `any' path `*@127.0.0.1:8093/clip.wav'");
    Check(" (path: \\\\tester:made-up-pw@127.0.0.1:8093\\clip.wav)", " (path: \\\\*@127.0.0.1:8093\\clip.wav)");
    Check("Successfully opened smb://WORK\\tester:made-up-pw@nas/films/a.mkv",
          "Successfully opened smb://*@nas/films/a.mkv");
    Check("proxy: http://tester:made-up-pw@proxy.example:3128", "proxy: http://*@proxy.example:3128");
    Gone("proxy: tester:made-up-pw@proxy.example:3128", "made-up-pw");
    Check("try https://made-up-token@example.com/list.m3u", "try https://*@example.com/list.m3u");
    Check("path `made-up-token@example.com/list.m3u'", "path `*@example.com/list.m3u'");
    Check("proxy: http://tester:pw@[::1]:3128/ and ftp://a:b@h", "proxy: http://*@[::1]:3128/ and ftp://*@h");
    Check("{\"url\":\"http://a:b@h/x\",\"title\":\"One\"}", "{\"url\":\"http://*@h/x\",\"title\":\"One\"}");
    Check("http://archive.example/http://a:b@h/x", "http://archive.example/http://*@h/x");
    /* a password typed as it is, with a character an address cannot hold */
    static const char odd[] = "/?#@:'\"` \\&=%<>";
    for (const char *c = odd; *c != '\0'; c++)
    {
        char text[160];
        snprintf(text, sizeof(text), "cannot open http://tester:made%cuppw@example.com:80/a.ts", *c);
        Gone(text, "made");
        Gone(text, "uppw");
        snprintf(text, sizeof(text), "path `tester:made%cuppw@example.com:80/a.ts'", *c);
        Gone(text, "made");
        Gone(text, "uppw");
        /* the same decoded, as Windows' path of the address; the digits are no port */
        snprintf(text, sizeof(text), " (path: \\\\tester:1234%cuppw@example.com\\a.ts)", *c);
        Gone(text, "1234");
        Gone(text, "uppw");
    }
    Gone("cannot open http://tester:1234#uppw@example.com/a.ts", "uppw");
    Gone("cannot open http://tester:1234?uppw@example.com/a.ts", "uppw");
    Gone("cannot open http://[tester:uppw@example.com/a.ts", "uppw");
}

static void Headers(void)
{
    Check("outgoing request:\nGET /a.ts HTTP/1.1\r\nHost: h\r\nAuthorization: Basic bWFkZTp1cA==\r\n"
          "Proxy-Authorization: Bearer abc.def\r\nUser-Agent: VLC/4\r\n\r\n",
          "outgoing request:\nGET /a.ts HTTP/1.1\r\nHost: h\r\nAuthorization:*\r\n"
          "Proxy-Authorization:*\r\nUser-Agent: VLC/4\r\n\r\n");
    Check("incoming response:\nHTTP/1.1 200 OK\r\nSet-Cookie: sid=abc; Path=/\r\nContent-Length: 5\r\n",
          "incoming response:\nHTTP/1.1 200 OK\r\nSet-Cookie:*\r\nContent-Length: 5\r\n");
    Check(" set-cookie: \"sid=abc; HttpOnly\"", " set-cookie:*");
    Check("COOKIE: a=b", "COOKIE:*");
    Gone("X-Emby-Token: 0123abc", "0123abc");
    Gone("X-Api-Key: 0123abc", "0123abc");
    Gone("Authorization: MediaBrowser Client=\"VLC\", Token=\"0123abc\"", "0123abc");
    Gone("{\"User\":{\"Name\":\"x\"},\"AccessToken\":\"0123abc\"}", "0123abc");
    Gone("{ \"password\" : \"made up\" }", "made up");
    Check("stream=`standard{access=ftp,user=x,pwd=abc,mux=ts}'", "stream=`standard{access=ftp,user=x,pwd=*,mux=ts}'");
    Check("set config option: sout-http-pwd: made up&pw", "set config option: sout-http-pwd:*");
    Check("set config option: sout-rist-secret: abc", "set config option: sout-rist-secret:*");
    Check("set config option: sout-rtp-key: 0123abc", "set config option: sout-rtp-key:*");
    Check("set config option: sout-ts-csa-ck: 0123456789abcdef", "set config option: sout-ts-csa-ck:*");
    Check("set config option: sout-rtp-salt: 0123abc", "set config option: sout-rtp-salt:*");
    Check(" * adding `rtp{dst=h,key=0011aa,salt=22}'", " * adding `rtp{dst=h,key=*,salt=*}'");
    Check("option --ftp-pwd=\"made up\" --verbose=2", "option --ftp-pwd=\"*\" --verbose=2");
}

static void Links(void)
{
    Check("Retrieving http://h:8080/player_api.php?username=u1&password=p1&action=x @0-9",
          "Retrieving http://h:8080/player_api.php?username=*&password=*&action=* @0-9");
    Check("GET /get.php?username=u1&password=p1 HTTP/1.1", "GET /get.php?username=*&password=* HTTP/1.1");
    Gone("creating access: srt://h:9000?streamid=me@x&pass=SECRET1", "SECRET1");
    Check("Retrieving http://h.example:8080?x=1 @0-9", "Retrieving http://h.example:8080?x=* @0-9");
    Check("https://cdn.example/a.m3u8?abcdef", "https://cdn.example/a.m3u8?*");
    Check("https://cdn.example/a.m3u8?hdnts=exp=1~hmac=ff&e=5#t", "https://cdn.example/a.m3u8?hdnts=*&e=*");
    /* a login in the path of a Live TV address */
    Check("http://h:8080/live/user1/pass1/123.ts", "http://h:8080/live/*/*/123.ts");
    Check("path `h:8080/movie/user1/pass1/9.mkv'", "path `h:8080/movie/*/*/9.mkv'");
    Check("http://h:8080/user1/pass1/123", "http://h:8080/*/*/123");
    Check("path `h.example/user1/pass1/123.ts'", "path `h.example/*/*/123.ts'");
    Check(" (path: \\\\h:8080\\user1\\pass1\\123.ts)", " (path: \\\\h:8080\\*\\*\\123.ts)");
    Check("GET /series/user1/pass1/5.mp4 HTTP/1.1\r\n", "GET /series/*/*/5.mp4 HTTP/1.1\r\n");
    Check("sending request: GET /live/user1/pass1/1.ts HTTP/1.0", "sending request: GET /live/*/*/1.ts HTTP/1.0");
    Check("Location: /hlsr/tok/user1/pass1/7/0/7_1.ts\r\n", "Location: /hlsr/*/*/*/*/*/7_1.ts\r\n");
    Check("http://h/timeshift/user1/pass1/60/2026-01-02:03-04/5.ts", "http://h/timeshift/*/*/*/*/5.ts");
    /* a private playlist link */
    Check("https://tv.example/pl/3/a1b2c3d4e5f6/list.m3u8", "https://tv.example/pl/3/*/list.m3u8");
    Check("http://h/eyJhbGciOiJIUzI1NiJ9.eyJzdWIi.c2lnbmF0dXJl/a.ts", "http://h/*/a.ts");
    Check("http://h/playlist/john.doe1985/x.m3u", "http://h/playlist/*/x.m3u");
    Check("http://h/s/x7k9q2m.p4r8t1v/a.ts", "http://h/s/*/a.ts");
    Check("https://tv.example/a1b2c3d4e5f6.m3u8", "https://tv.example/*.m3u8");
}

/* What a log is read for stays */
static void Kept(void)
{
    Same("");
    Same("creating access: http://127.0.0.1:8093/clip.wav");
    Same("connected to [::1]:80 from 192.168.1.5:51000");
    Same("https://example.com/video/intro.mp4");
    Same("resolving example.com ...");
    Same("Retrieving http://example.com:8080/a/b.ts @100-200");
    Same("creating demux \"any\", URL: file:///C:/Users/USER/Videos/a%20b.mkv, path: C:\\Users\\USER\\Videos\\a b.mkv");
    Same(" (path: C:\\Users\\USER\\Videos\\me@home.mkv)");
    Same("Retrieving https://cdn.example/v/segment_00012.ts @0-9");
    Same("cannot open smb://nas/films/The.Show.S01E02.1080p.x264.mkv");
    Same("loading /usr/lib/x86_64-linux-gnu/vlc/plugins/access/libhttp_plugin.so");
    Same("opened /home/user/tv/show/12.mkv");
    Same("C:\\Music\\Abba\\01.mp3");
    Same("keystore: 3 entries, keyframe: 12");
    Same("display 1920x1080@60, video 25/1 fps");
    Same("display 1920x1080@60000/1001");
    Same("12:34:56.789 clock: 48000 Hz");
    Same("qrc:///qt/qml/VLC/Main.qml:12:5: TypeError: null has no property");
    Same("WWW-Authenticate: Basic realm=\"films\"");
    Same("Was that all? No: 3 left");
    Same("revision 4.0.0-dev-123-gabcdef0123");
    Same("configured with ./configure '--host=x86_64-w64-mingw32' '--disable-secret'");
    Same("\xd7\xa9\xd7\x9c\xd7\x95\xd7\x9d a.mkv");
}

/* The name of an address is shown: only the values that are named go */
static void Names(void)
{
    char camera[] = "rtsp://192.168.1.10:554/user=admin&password=made-up&channel=1";
    vlc_HideNamedSecrets(camera, false);
    char stream[] = "rtsp://192.168.1.10:554/h264Preview_01_main";
    vlc_HideNamedSecrets(stream, false);
    if (strcmp(camera, "rtsp://192.168.1.10:554/user=admin&password=*&channel=1") != 0
     || strcmp(stream, "rtsp://192.168.1.10:554/h264Preview_01_main") != 0)
    {
        failed++;
        printf("FAIL: names: %s, %s\n", camera, stream);
    }
    /* a decoded name: the value runs to its end, one hidden before is left */
    char words[] = "password=made up words";
    vlc_HideNamedSecrets(words, true);
    char both[] = "token=*&n=1&password=made&up";
    vlc_HideNamedSecrets(both, true);
    char none[] = "channel=5 news";
    vlc_HideNamedSecrets(none, true);
    char star[] = "token=*";
    vlc_HideNamedSecrets(star, true);
    if (strcmp(words, "password=*") != 0 || strcmp(both, "token=*&n=1&password=*") != 0
     || strcmp(none, "channel=5 news") != 0 || strcmp(star, "token=*") != 0)
    {
        failed++;
        printf("FAIL: decoded names: %s, %s, %s, %s\n", words, both, none, star);
    }
}

/* Lines made of the pieces the reader looks for, in any order: it stays
 * inside the line and never makes it longer */
static void Mixed(void)
{
    static const char *const pieces[] = {
        "http://", "://", "@", ":", "/", "\\", "?", "&", "=", "#", " ", "\n", "\r\n", "'", "`", "\"", "a", "7", ".",
        "live", "/live/", "HTTP/1.1", " HTTP/", "Location:", "Cookie:", "token=", "password", "[", "]", "*", "\x01",
        "\xff", "abcdefgh12", "%", "file:///", "C:\\", "<", ">", "-", "example.com", "8080",
    };
    uint32_t seed = 1222;
    for (int round = 0; round < 200000; round++)
    {
        char text[256] = "";
        size_t length = 0;
        seed = seed * 1664525u + 1013904223u;
        for (unsigned n = (seed >> 16) % 24; n > 0; n--)
        {
            seed = seed * 1664525u + 1013904223u;
            const char *piece = pieces[(seed >> 16) % (sizeof(pieces) / sizeof(pieces[0]))];
            memcpy(text + length, piece, strlen(piece) + 1);
            length += strlen(piece);
        }
        char *once = Hidden(text);
        if (strlen(once) > length)
        {
            failed++;
            printf("FAIL: longer than it was: %s\n", text);
        }
        free(once);
    }
}

/* A long line a server made to be slow to read */
static void Long(void)
{
    static const char *const pieces[] = { "a:b ", "://", "@", "http://a:b@", "/live/", "?a=", "token", "&", "\\", "a:b@", "a:1? ",
                                          "://[", "://a:1#", "/ " };
    for (size_t i = 0; i < sizeof(pieces) / sizeof(pieces[0]); i++)
    {
        const size_t each = strlen(pieces[i]), size = 1 << 20;
        char *text = malloc(size + 1);
        if (text == NULL)
            abort();
        for (size_t at = 0; at < size; at++)
            text[at] = pieces[i][at % each];
        if (strcmp(pieces[i], "/ ") == 0)
            memset(text, ' ', size / 2);
        text[size] = '\0';
        const clock_t start = clock();
        vlc_LogHideSecrets(text);
        const double seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
        if (seconds > 2.)
        {
            failed++;
            printf("FAIL: 1 MB of \"%s\" took %.1f s\n", pieces[i], seconds);
        }
        free(text);
    }
}

/* Names written in capitals: the same in every system language */
static void Capitals(void)
{
    Check("AUTHORIZATION: Basic bWFkZTp1cA==", "AUTHORIZATION:*");
    Check("SET-COOKIE: sid=abc", "SET-COOKIE:*");
    Gone("http://h/a?APIKEY=0123abc", "0123abc");
    Gone("X-API-KEY: 0123abc", "0123abc");
    Gone("http://tv.example:8080/LIVE/bob/hunter22/5.ts", "hunter22");
    Gone("http://tv.example:8080/TIMESHIFT/bob/hunter22/60/2026-01-01:10-00/5.ts", "hunter22");
    Gone("LOCATION: http://h/next?sig=0123abc", "0123abc");
    /* (short, plain words that only their place gives away) */
    Check("http://h:8080/LIVE/user1/pass1/123.ts", "http://h:8080/LIVE/*/*/123.ts");
    Check("LOCATION: /hlsr/tok/user1/pass1/7/0/7_1.ts\r\n", "LOCATION: /hlsr/*/*/*/*/*/7_1.ts\r\n");
}

static void All(void)
{
    Logins();
    Headers();
    Links();
    Kept();
    Names();
    Mixed();
    Long();
    Capitals();
}

int main(void)
{
    All();
    /* Again in Turkish, where the C library's "I" is not "i": the names of
     * the secrets are English whatever the system's language is */
    const int before = failed;
    if (setlocale(LC_ALL, "tr_TR.UTF-8") != NULL)
    {
        All();
        if (failed != before)
            fprintf(stderr, "(%d of them in the Turkish round)\n", failed - before);
    }
    else if (getenv("GITHUB_ACTIONS") != NULL)
    {
        fprintf(stderr, "FAIL: no tr_TR.UTF-8 locale on the CI\n");
        failed++;
    }
    else
        printf("(no tr_TR.UTF-8 locale here: the Turkish round was skipped)\n");
    printf("log secrets: %d failed\n", failed);
    return failed != 0;
}
