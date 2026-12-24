/*****************************************************************************
 * profile-copy.c: the profile taken over from VLC's folders (bin/profile.c)
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * Run by extras/juxtopposed/ci/unit-tests.sh with the sanitizers, in a
 * temporary folder.
 *****************************************************************************/

/* (the folders of the core: the ones the copy must fill) */
#define LIBDIR "/usr/lib"
#define PKGDATADIR "/usr/share/vlc"
#define PKGLIBDIR "/usr/lib/vlc"
#define PKGLIBEXECDIR "/usr/lib/vlc"
#define SYSDATADIR "/usr/share"
#define LIBEXECDIR "/usr/lib"
#define LOCALEDIR "/usr/share/locale"
#include "../../src/posix/dirs.c"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <signal.h>

#include "../../bin/profile.h"

static int failed;
#define CHECK(cond) \
    do { if (!(cond)) { failed++; printf("FAIL line %d: %s\n", __LINE__, #cond); } } while (0)

static void Run(const char *command)
{
    if (system(command) != 0)
    {
        printf("FAIL: %s\n", command);
        exit(1);
    }
}

static bool Is(const char *command)
{
    return system(command) == 0;
}

/* The old profile, and what it is, to compare */
static void Reset(void)
{
    unsetenv("VLC_CONFIG_PATH");
    unsetenv("VLC_USERDATA_PATH");
    Run("chmod -R u+rwx . && rm -rf .config .local dotfiles sum* && mkdir -p .config/vlc dotfiles"
        " .local/share/vlc/ml/mlstorage/cache .local/share/vlc/lua/extensions .local/share/vlc/iptv");
    Run("echo volume=1 > dotfiles/vlcrc && ln -s ../../dotfiles/vlcrc .config/vlc/vlcrc"
        " && echo accent=2 > .config/vlc/vlc-qt-interface.conf && chmod 600 .config/vlc/vlc-qt-interface.conf"
        " && touch .config/vlc/vlc-qt-interface.conf.lock .config/vlc/theme-guard-1-a.mark"
        " && ln -s nowhere .config/vlc/broken && mkfifo .config/vlc/pipe");
    Run("cd .local/share/vlc && head -c 300000 /dev/urandom > ml/ml.db && echo wal > ml/ml.db-wal"
        " && touch ml/mlstorage/ml.lock ml/mlstorage/cache/podcast && echo x > lua/extensions/x.lua"
        " && ln -s .. lua/loop && echo guide > iptv/guide && touch -d 2020-01-02 iptv/guide");
    Run("tar cf - .config/vlc .local/share/vlc dotfiles | sha256sum > sum1");
}

static bool OldUnchanged(void)
{
    return Is("tar cf - .config/vlc .local/share/vlc dotfiles | sha256sum | cmp -s - sum1");
}

static bool NothingLeft(void)
{
    return Is("test -z \"$(ls -d .config/vlc-redesign.* .local/share/vlc-redesign.* 2>/dev/null)\"");
}

#define DATA ".local/share/vlc-redesign/"

int main(void)
{
    char root[] = "/tmp/profile-copy-XXXXXX";
    if (mkdtemp(root) == NULL || chdir(root) != 0)
        return 1;
    setenv("HOME", root, 1);
    unsetenv("XDG_CONFIG_HOME");
    setenv("XDG_DATA_HOME", "", 1); /* (empty is not set) */

    /* the first start */
    Reset();
    AdoptProfile();
    CHECK(OldUnchanged());
    CHECK(NothingLeft());
    CHECK(Is("cmp -s .config/vlc/vlcrc .config/vlc-redesign/vlcrc"));
    CHECK(Is("test ! -L .config/vlc-redesign/vlcrc"));
    CHECK(Is("cmp -s .config/vlc/vlc-qt-interface.conf .config/vlc-redesign/vlc-qt-interface.conf"));
    CHECK(Is("test \"$(stat -c %a .config/vlc-redesign/vlc-qt-interface.conf)\" = 600"));
    CHECK(Is("test \"$(ls -A .config/vlc-redesign | wc -l)\" = 2"));
    CHECK(Is("cmp -s .local/share/vlc/ml/ml.db " DATA "ml/ml.db && cmp -s .local/share/vlc/ml/ml.db-wal " DATA "ml/ml.db-wal"));
    CHECK(Is("test ! -e " DATA "ml/mlstorage/cache && test ! -e " DATA "lua/loop && test -f " DATA "lua/extensions/x.lua"));
    CHECK(Is("test \"$(date -r " DATA "iptv/guide +%F)\" = 2020-01-02"));
    CHECK(getenv("VLC_CONFIG_PATH") == NULL && getenv("VLC_USERDATA_PATH") == NULL);

    /* the core looks where the copy is */
    char *config = platform_GetUserDir(VLC_CONFIG_DIR), *data = platform_GetUserDir(VLC_USERDATA_DIR);
    struct stat a, b;
    CHECK(config && stat(config, &a) == 0 && stat(".config/vlc-redesign", &b) == 0 && a.st_ino == b.st_ino);
    CHECK(data && stat(data, &a) == 0 && stat(DATA, &b) == 0 && a.st_ino == b.st_ino);
    free(config);
    free(data);

    /* once: a later start leaves the new profile as it is, an emptied one too */
    Run("echo volume=9 > .config/vlc-redesign/vlcrc && rm -rf " DATA "*");
    AdoptProfile();
    CHECK(Is("grep -q 9 .config/vlc-redesign/vlcrc && test -z \"$(ls -A " DATA ")\""));
    CHECK(OldUnchanged());

    /* the library is open in another VLC: the settings are copied, the data
     * used where it is, and copied by the next start */
    Reset();
    int lock = open(".local/share/vlc/ml/mlstorage/ml.lock", O_RDWR);
    CHECK(flock(lock, LOCK_EX | LOCK_NB) == 0);
    AdoptProfile();
    CHECK(Is("test -f .config/vlc-redesign/vlcrc && test ! -e .local/share/vlc-redesign"));
    CHECK(getenv("VLC_USERDATA_PATH") && strstr(getenv("VLC_USERDATA_PATH"), "/.local/share/vlc"));
    close(lock);
    AdoptProfile();
    CHECK(getenv("VLC_USERDATA_PATH") == NULL);
    CHECK(Is("cmp -s .local/share/vlc/ml/ml.db " DATA "ml/ml.db"));
    CHECK(OldUnchanged());

    /* a copy cut short (no room: files of 100,000 bytes at most) is not
     * one: nothing of it is left, the old folder is used, then copied */
    Reset();
    signal(SIGXFSZ, SIG_IGN);
    struct rlimit all, few;
    getrlimit(RLIMIT_FSIZE, &all);
    few = all;
    few.rlim_cur = 100000;
    setrlimit(RLIMIT_FSIZE, &few);
    AdoptProfile();
    setrlimit(RLIMIT_FSIZE, &all);
    CHECK(Is("test ! -e .local/share/vlc-redesign"));
    CHECK(NothingLeft());
    CHECK(getenv("VLC_USERDATA_PATH") != NULL);
    AdoptProfile();
    CHECK(Is("cmp -s .local/share/vlc/ml/ml.db " DATA "ml/ml.db"));
    CHECK(OldUnchanged());

    /* several starts at once: one copy, whole, for all of them */
    Reset();
    for (int i = 0; i < 8; i++)
        if (fork() == 0)
        {
            AdoptProfile();
            _exit(getenv("VLC_USERDATA_PATH") != NULL
                  || !Is("cmp -s .local/share/vlc/ml/ml.db " DATA "ml/ml.db"));
        }
    for (int i = 0, status; i < 8; i++)
        CHECK(wait(&status) > 0 && status == 0);
    CHECK(NothingLeft());
    CHECK(OldUnchanged());

    /* a folder the user chose, and a user with no VLC before */
    Reset();
    setenv("VLC_USERDATA_PATH", "/elsewhere", 1);
    AdoptProfile();
    CHECK(Is("test ! -e .local/share/vlc-redesign") && !strcmp(getenv("VLC_USERDATA_PATH"), "/elsewhere"));
    Reset();
    Run("rm -rf .config/vlc .local/share/vlc");
    AdoptProfile();
    CHECK(Is("test -z \"$(ls -A .config .local/share | grep vlc)\""));

    if (chdir("/") == 0)
    {
        char command[64];
        snprintf(command, sizeof (command), "rm -rf %s", root);
        Run(command);
    }
    if (failed == 0)
        puts("profile copy: ok");
    return failed != 0;
}
