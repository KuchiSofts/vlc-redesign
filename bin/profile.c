/*****************************************************************************
 * profile.c: the settings and the data of this app, apart from VLC's
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *****************************************************************************/

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <ftw.h>
#include <limits.h>
#include <pwd.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

#include "profile.h"
#include "../modules/gui/qt/util/redesign_version.hpp"

/* A folder being copied, in the one above it */
struct folder
{
    const struct folder *up;
    dev_t dev;
    ino_t ino;
};

/* The locks of a VLC that runs, and its mark that it does
 * (theme_guard_mark.cpp: left behind, it would read as a crash) */
static bool IsRunMark(const char *name)
{
    const char *dot = strrchr(name, '.');
    return dot != NULL && (!strcmp(dot, ".lock") || !strcmp(dot, ".mark"));
}

static bool CopyFile(int in, int to, const char *name, const struct stat *st)
{
    int out = openat(to, name, O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, st->st_mode & 0777);
    if (out == -1)
        return false;

    char buf[65536];
    ssize_t len;
    while ((len = read(in, buf, sizeof (buf))) > 0)
        for (ssize_t done = 0; done < len; )
        {
            ssize_t val = write(out, buf + done, len - done);
            if (val <= 0)
            {
                close(out);
                return false;
            }
            done += val;
        }

    /* (the age of a TV guide is the date of its file) */
    const struct timespec times[2] = { st->st_atim, st->st_mtim };
    futimens(out, times);
    return close(out) == 0 && len == 0;
}

/* Copies what is in a folder (closed here) into an empty one. Links are
 * followed: a copy that kept them would write to the files of the old one. */
static bool CopyFolder(int from, int to, const char *folder, const struct folder *up)
{
    struct stat st;
    DIR *dir = fdopendir(from);
    if (dir == NULL || fstat(from, &st) != 0)
    {
        if (dir != NULL)
            closedir(dir);
        else
            close(from);
        return false;
    }
    const struct folder self = { up, st.st_dev, st.st_ino };

    bool ok = true;
    const struct dirent *ent;
    while (ok && (errno = 0, ent = readdir(dir)) != NULL)
    {
        const char *name = ent->d_name;
        if (!strcmp(name, ".") || !strcmp(name, "..") || IsRunMark(name))
            continue;

        int in = openat(from, name, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (in == -1)
        {
            /* gone meanwhile, a broken link, a socket, or a file that VLC
             * could not read either */
            ok = errno == ENOENT || errno == ELOOP || errno == ENXIO
              || errno == EACCES || errno == EPERM;
            continue;
        }
        if (fstat(in, &st) != 0)
            ok = false;
        else if (S_ISREG(st.st_mode))
            ok = CopyFile(in, to, name, &st);
        else if (S_ISDIR(st.st_mode))
        {
            /* (a link to a folder it is in) */
            const struct folder *f = &self;
            while (f != NULL && (f->dev != st.st_dev || f->ino != st.st_ino))
                f = f->up;
            /* mlstorage/cache: the podcasts of the library, up to 1 GB, that
             * it downloads again (as bin/winvlc.c) */
            if (f == NULL && (strcmp(name, "cache") || strcmp(folder, "mlstorage")))
            {
                int out = -1;
                ok = mkdirat(to, name, 0700) == 0
                  && (out = openat(to, name, O_RDONLY | O_DIRECTORY | O_CLOEXEC)) != -1
                  && CopyFolder(in, out, name, &self);
                if (out != -1)
                {
                    in = -1; /* closed by CopyFolder() */
                    close(out);
                }
            }
        }
        if (in != -1)
            close(in);
    }
    if (ent == NULL && errno != 0)
        ok = false;
    closedir(dir);
    return ok;
}

static int RemoveEntry(const char *path, const struct stat *st, int type, struct FTW *ftw)
{
    (void) st; (void) type; (void) ftw;
    return remove(path);
}

/* Written to the disk before it takes its name: a power cut must not leave
 * empty files in a copy that counts as done */
static bool Sync(int fd)
{
#ifdef __linux__
    return syncfs(fd) == 0;
#else
    (void) fd;
    sync();
    return true;
#endif
}

/* The library of the old data folder is open in a VLC (medialibrary's
 * LockFile); if not, none can open it until the lock returned is closed */
static bool LibraryInUse(const char *data, int *lock)
{
    char path[PATH_MAX + 32];
    snprintf(path, sizeof (path), "%s/ml/mlstorage/ml.lock", data);
    *lock = open(path, O_RDWR | O_CLOEXEC);
    return *lock != -1 && flock(*lock, LOCK_EX | LOCK_NB) != 0 && errno == EWOULDBLOCK;
}

/* Copies the old folder whole, under another name until it is done.
 * shortcut: a copy killed midway leaves that folder behind, never used
 * again; to be removed here if it ever is a nuisance */
static bool CopyProfile(int from, const char *path)
{
    char temp[PATH_MAX];
    if ((size_t)snprintf(temp, sizeof (temp), "%s.XXXXXX", path) >= sizeof (temp)
     || mkdtemp(temp) == NULL)
        return false;

    int in = openat(from, ".", O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    int out = open(temp, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    bool ok = false;
    if (in != -1 && out != -1)
        ok = CopyFolder(in, out, "", NULL) && Sync(out);
    else if (in != -1)
        close(in);
    if (out != -1)
        close(out);

    ok = ok && rename(temp, path) == 0;
    if (!ok)
        nftw(temp, RemoveEntry, 16, FTW_DEPTH | FTW_PHYS);
    return ok;
}

/* The settings or the data: the folder of old, and the one of this app */
struct profile
{
    const char *env; /* names the folder the core uses instead (src/config/dirs.c) */
    char old[PATH_MAX], path[PATH_MAX];
    int from; /* the old one, open, while it is to be copied; else -1 */
};

static void FindFolder(struct profile *p, const char *xdg_name, const char *xdg_default)
{
    char base[PATH_MAX - 32];
    int len;

    p->from = -1;
    p->old[0] = '\0';
    /* (the folders of src/posix/dirs.c) */
    const char *home = getenv(xdg_name);
    if (home != NULL && *home != '\0')
        len = snprintf(base, sizeof (base), "%s", home);
    else
    {
        home = getenv("HOME");
        if (home == NULL)
        {
            const struct passwd *pw = getpwuid(getuid());
            if (pw == NULL)
                return;
            home = pw->pw_dir;
        }
        len = snprintf(base, sizeof (base), "%s/%s", home, xdg_default);
    }
    if (len < 0 || (size_t)len >= sizeof (base))
        return;
    snprintf(p->old, sizeof (p->old), "%s/vlc", base);
    snprintf(p->path, sizeof (p->path), "%s/vlc-redesign", base);

    const char *chosen = getenv(p->env);
    if (chosen != NULL)
    {
        if (strcmp(chosen, p->old))
            return; /* the user's own folder */
        unsetenv(p->env); /* from the VLC that started this one (an update) */
    }

    struct stat st;
    if (lstat(p->path, &st) != 0) /* (an empty one counts: that is how to start from nothing) */
        p->from = open(p->old, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
}

/* Whether a program (/proc/PID/exe) may be this app: a "vlc" that is not the
 * distribution's, nor one of a Snap or a Flatpak, whose profile is elsewhere.
 * Its file may be gone: "/opt/vlc-redesign/bin/vlc (deleted)" after an update.
 * A vlc.AppImage is only what mounts the app, the one of this start too: the
 * app itself is the bin/vlc in it */
static bool IsThisApp(const char *exe)
{
    static const char *const others[] = { "/usr/bin/", "/usr/local/bin/", "/snap/", "/app/" };
    for (size_t i = 0; i < sizeof (others) / sizeof (others[0]); i++)
        if (!strncmp(exe, others[i], strlen(others[i])))
            return false;
    size_t len = strlen(exe);
    if (len > 10 && !strcmp(exe + len - 10, " (deleted)"))
        len -= 10;
    if (len > 9 && !strncasecmp(exe + len - 9, ".AppImage", 9))
        return false;
    const char *name = strrchr(exe, '/');
    return name != NULL && !strncmp(name, "/vlc", 4) && (name[4] == '\0' || strchr(" .;", name[4]));
}

/* Another instance of this app runs: it may have no library open, and still
 * saves its settings in the old folder. Yes when it can't be told. */
static bool AppRuns(void)
{
    DIR *dir = opendir("/proc");
    if (dir == NULL)
        return true;

    bool found = false, self = false;
    const struct dirent *ent;
    while (!found && (ent = readdir(dir)) != NULL)
    {
        char link[64], exe[PATH_MAX];
        struct stat st;
        const long pid = strtol(ent->d_name, NULL, 10);
        if (pid <= 0)
            continue;
        if (pid == (long)getpid())
        {
            self = true;
            continue;
        }
        if (fstatat(dirfd(dir), ent->d_name, &st, 0) != 0 || st.st_uid != getuid())
            continue;
        snprintf(link, sizeof (link), "/proc/%ld/exe", pid);
        const ssize_t len = readlink(link, exe, sizeof (exe) - 1);
        if (len > 0)
        {
            exe[len] = '\0';
            found = IsThisApp(exe);
        }
    }
    closedir(dir);
    return found || !self; /* (no /proc of this system there) */
}

void AdoptProfile(void)
{
    struct profile dirs[2] = { { .env = "VLC_CONFIG_PATH" }, { .env = "VLC_USERDATA_PATH" } };
    FindFolder(&dirs[0], "XDG_CONFIG_HOME", ".config");
    FindFolder(&dirs[1], "XDG_DATA_HOME", ".local/share");
    if (dirs[0].from == -1 && dirs[1].from == -1)
        return;

    /* Several files opened at once start several VLC. One at a time looks and
     * copies: a start that comes during a copy waits for it and uses it. Those
     * that see each other all use the old folders, and a later start, alone,
     * copies them. */
    struct stat st;
    for (int i = 0; i < 2; i++)
        if (dirs[i].from != -1)
        {
            flock(dirs[i].from, LOCK_EX);
            if (lstat(dirs[i].path, &st) == 0)
            {
                close(dirs[i].from);
                dirs[i].from = -1;
            }
        }

    /* This app's own Flatpak has folders no other VLC uses, and can't see
     * its other instances: it keeps the ones it has */
    const char *flatpak = getenv("FLATPAK_ID");
    const bool keep = flatpak != NULL && !strcmp(flatpak, VLC_REDESIGN_FLATPAK_ID);

    /* Decided once for both, the library's lock held until both are copied */
    int lock = -1;
    const bool in_use = !keep && (LibraryInUse(dirs[1].old, &lock) || AppRuns());
    for (int i = 0; i < 2; i++)
    {
        const struct profile *p = &dirs[i];
        if (p->from == -1)
            continue;
        if (keep || in_use || (!CopyProfile(p->from, p->path) && lstat(p->path, &st) != 0))
        {
            if (!keep)
                fprintf(stderr, "%s is not copied to %s now (%s): used as it is.\n",
                        p->old, p->path, in_use ? "in use" : "the copy failed");
            setenv(p->env, p->old, 1);
        }
    }
    if (lock != -1)
        close(lock);
    for (int i = 0; i < 2; i++)
        if (dirs[i].from != -1)
            close(dirs[i].from);
}
