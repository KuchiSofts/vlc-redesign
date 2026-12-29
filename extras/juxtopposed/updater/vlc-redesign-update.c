/*****************************************************************************
 * vlc-redesign-update.c: applies a staged update of VLC Redesign
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/

/*
 * The interface downloads an update and writes the new files under
 * <app>\.update\staged (checked against their SHA-256 there). VLC can't
 * replace its own DLLs while it runs, so it starts this program (a copy,
 * from <app>\.update) and quits:
 *
 *   vlc-redesign-update.exe --pid <VLC> --app <folder> --version <x.y.z>
 *                           [--relaunch [--resume <mrl>] [--time <s>]]
 *
 * It waits for VLC to end, moves every staged file over the old one (the
 * old ones go to <app>\.update\backup), deletes the files listed in
 * removed.txt. Any failure puts every file back as it was and is noted
 * (failed.txt: the version), so that VLC takes the installer for it instead
 * of the same small update again. Then it records
 * the new version for Windows' list of apps (an installed copy), opens VLC
 * again, where it was, and refreshes the plugin cache in the background.
 * What it did is written to <app>\.update\update.log.
 *
 * A copy the user can't write (Program Files) is updated by this program
 * itself, started from that folder with an administrator's rights:
 *
 *   vlc-redesign-update.exe --from <the user's stage> --version <x.y.z> --pid <VLC>
 *
 * (see "An update taken in from the user's folder" below). It never opens
 * VLC, which would then run with those rights too: VLC starts a second one,
 * with the user's own rights, that waits for the first and opens VLC again:
 *
 *   vlc-redesign-update.exe --wait <the first one> --pid <VLC>
 *                           [--resume <mrl>] [--time <s>]
 *
 * With rights that were asked for (redesign_update_rights.h) the only update
 * it does is that one, for a copy under Program Files: none of the first
 * kind, no --wait, and VLC is never opened. A run does one job: --from,
 * --wait and --cache are never taken together, with any rights.
 */

#ifndef UNICODE
# define UNICODE
#endif
#ifndef _UNICODE
# define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <winternl.h>
#include <winver.h>
#include <errno.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#include "logo-icons.h"
/* (modules/gui/qt/util: the release key and its check, as the interface has them) */
#include "redesign_update_key.h"
#include "redesign_update_verify.h"
/* (the rights of a run and the place of a copy, as the interface asks them) */
#include "redesign_update_rights.h"

#define MAX_FILES 4096
#define APP_UNINSTALL_KEY \
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\{8F3C2A61-5B7E-4D9A-9C1E-6A2F0B4D7E15}_is1"

static wchar_t app[MAX_PATH], work[MAX_PATH], staged[MAX_PATH], backup[MAX_PATH];
static FILE *logfile;
/* --from: an update taken in, maybe with an administrator's rights. Nothing
 * of the user's registry is touched then. */
static BOOL taking_in;

/* the files moved so far, to put back on failure (the new ones and the
 * removed ones) */
static wchar_t *done_rel[2 * MAX_FILES];
static int done_had_old[2 * MAX_FILES];
static int done_count;
/* more files than MAX_FILES: not a part of the update only */
static BOOL too_many;
/* a path longer than MAX_PATH: never cut short (another file), the update
 * is not applied */
static BOOL too_long;
/* removed.txt is there and is not a list that can be read: not applied */
static BOOL bad_removed;
/* --from: the user's stage, opened name by name (open_name); not opened
 * because there is none of that name, or because it is not a plain folder */
static HANDLE stage_folder = INVALID_HANDLE_VALUE;
static BOOL stage_absent;

static void logf_(const wchar_t *fmt, ...)
{
    if (!logfile)
        return;
    SYSTEMTIME t;
    GetLocalTime(&t);
    fwprintf(logfile, L"%04d-%02d-%02d %02d:%02d:%02d  ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute,
             t.wSecond);
    va_list ap;
    va_start(ap, fmt);
    vfwprintf(logfile, fmt, ap);
    va_end(ap);
    fputwc(L'\n', logfile);
    fflush(logfile);
}

static BOOL join(wchar_t *out, const wchar_t *a, const wchar_t *b)
{
    const int n = _snwprintf(out, MAX_PATH, L"%ls\\%ls", a, b);
    out[MAX_PATH - 1] = 0;
    if (n < 0 || n >= MAX_PATH) {
        if (!too_long)
            logf_(L"a path is too long: %ls\\%ls", a, b);
        too_long = TRUE;
        return FALSE;
    }
    return TRUE;
}

/* creates the folders of a file's path */
static void make_parents(const wchar_t *path)
{
    wchar_t dir[MAX_PATH];
    wcsncpy(dir, path, MAX_PATH - 1);
    dir[MAX_PATH - 1] = 0;
    for (wchar_t *p = dir + 3; *p; ++p) {
        if (*p == L'\\') {
            *p = 0;
            CreateDirectoryW(dir, NULL);
            *p = L'\\';
        }
    }
}

/* a move that waits a little for a file held by an antivirus or an indexer */
static BOOL move_retry(const wchar_t *from, const wchar_t *to)
{
    make_parents(to);
    for (int i = 0; i < 50; ++i) {
        if (MoveFileExW(from, to, MOVEFILE_REPLACE_EXISTING | MOVEFILE_COPY_ALLOWED | MOVEFILE_WRITE_THROUGH))
            return TRUE;
        Sleep(200);
    }
    return FALSE;
}

static BOOL exists(const wchar_t *path)
{
    return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}

static void remove_tree(const wchar_t *dir)
{
    wchar_t pattern[MAX_PATH], path[MAX_PATH];
    /* a junction or a link is removed itself, never what it points to (a
     * junction in place of the backup folder had its target's files deleted) */
    const DWORD attributes = GetFileAttributesW(dir);
    if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
        RemoveDirectoryW(dir);
        return;
    }
    if (!join(pattern, dir, L"*"))
        return;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pattern, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L".."))
                continue;
            if (!join(path, dir, fd.cFileName))
                continue;
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
                if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                    RemoveDirectoryW(path);
                else
                    DeleteFileW(path);
            } else if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                remove_tree(path);
            else {
                SetFileAttributesW(path, FILE_ATTRIBUTE_NORMAL);
                DeleteFileW(path);
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryW(dir);
}

/* every file under base\rel, as paths relative to base */
static int list_files(const wchar_t *base, const wchar_t *rel, wchar_t **out, int count)
{
    wchar_t dir[MAX_PATH], pattern[MAX_PATH];
    if (*rel) {
        if (!join(dir, base, rel))
            return count;
    } else
        wcsncpy(dir, base, MAX_PATH);
    if (!join(pattern, dir, L"*"))
        return count;
    WIN32_FIND_DATAW fd;
    HANDLE h = FindFirstFileW(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE)
        return count;
    do {
        if (!wcscmp(fd.cFileName, L".") || !wcscmp(fd.cFileName, L".."))
            continue;
        wchar_t sub[MAX_PATH];
        if (*rel) {
            if (!join(sub, rel, fd.cFileName))
                continue;
        } else
            wcsncpy(sub, fd.cFileName, MAX_PATH);
        /* (a junction or a link in a staged update is not followed: only
         * real files of the stage are listed) */
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
            continue;
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            count = list_files(base, sub, out, count);
        else if (count < MAX_FILES)
            out[count++] = _wcsdup(sub);
        else
            too_many = TRUE;
    } while (FindNextFileW(h, &fd));
    FindClose(h);
    return count;
}

/* the old file of rel goes to the backup (if there is one) */
/* The journal of a run (applying.txt): a line for each file before it is
 * moved, "1<tab>path" when an old one goes aside to the backup, "0<tab>path"
 * when the update adds it. Written to the disk at once, so a run cut off in
 * the middle (a power cut, Windows shutting down) can be undone by the next
 * one: VLC never stays half old, half new (recover_journal) */
static FILE *journal;
static const wchar_t runonce_key[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\RunOnce";
static const wchar_t runonce_name[] = L"VLC Redesign update recovery";

static void journal_path(wchar_t *path)
{
    join(path, work, L"applying.txt");
}

static void journal_line(const wchar_t *rel, BOOL had_old)
{
    if (!journal)
        return;
    fwprintf(journal, L"%d\t%ls\n", had_old ? 1 : 0, rel);
    fflush(journal);
    _commit(_fileno(journal));
}

/* the journal and its RunOnce entry gone: the run ended as it should */
static void journal_end(void)
{
    if (journal) {
        fclose(journal);
        journal = NULL;
    }
    wchar_t path[MAX_PATH];
    journal_path(path);
    DeleteFileW(path);
    /* (an update taken in sets no entry) */
    if (taking_in)
        return;
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, runonce_key, 0, KEY_SET_VALUE, &key) == ERROR_SUCCESS) {
        RegDeleteValueW(key, runonce_name);
        RegCloseKey(key);
    }
}

/* A path of the update (staged, removed, journal): inside VLC's folder,
 * never the user's portable data or .update, as safeRelativePath() checks */
static BOOL safe_rel(const wchar_t *rel)
{
    if (!rel || !*rel || rel[0] == L'\\' || rel[0] == L'/' || wcsstr(rel, L"..") || wcschr(rel, L':'))
        return FALSE;
    const size_t len = wcslen(rel);
    if (rel[len - 1] == L'\\' || rel[len - 1] == L'/')
        return FALSE;
    BOOL first = TRUE;
    for (const wchar_t *part = rel; *part; ) {
        const wchar_t *end = part;
        while (*end && *end != L'\\' && *end != L'/')
            ++end;
        const size_t n = (size_t)(end - part);
        if (n == 0 || (n == 1 && part[0] == L'.') || wmemchr(part, L'~', n)
            || part[n - 1] == L'.' || part[n - 1] == L' ')
            return FALSE;
        if (first) {
            if ((n >= 8 && !_wcsnicmp(part, L"portable", 8))
                || (n >= 7 && !_wcsnicmp(part, L".update", 7)))
                return FALSE;
            first = FALSE;
        }
        part = *end ? end + 1 : end;
    }
    return TRUE;
}

/* The journal of a run cut off in the middle: every old file back from the
 * backup, every file the update added gone. VLC is then as it was before
 * the update (which VLC downloads again). False when one couldn't be. */
static BOOL recover_journal(void)
{
    wchar_t path[MAX_PATH];
    journal_path(path);
    FILE *f = _wfopen(path, L"rt, ccs=UTF-8");
    if (!f)
        return TRUE;
    wchar_t line[MAX_PATH + 8];
    BOOL ok = TRUE;
    int count = 0;
    while (fgetws(line, MAX_PATH + 8, f)) {
        line[wcscspn(line, L"\r\n")] = 0;
        if ((line[0] != L'0' && line[0] != L'1') || line[1] != L'\t' || !safe_rel(line + 2))
            continue;
        const wchar_t *rel = line + 2;
        wchar_t target[MAX_PATH], kept[MAX_PATH];
        if (!join(target, app, rel) || !join(kept, backup, rel)) {
            ok = FALSE;
            continue;
        }
        if (line[0] == L'1') {
            /* (not yet aside when the run stopped: the old one is in place) */
            if (exists(kept) && !move_retry(kept, target)) {
                logf_(L"cannot put %ls back (error %lu)", target, GetLastError());
                ok = FALSE;
            }
        } else if (exists(target)) {
            SetFileAttributesW(target, FILE_ATTRIBUTE_NORMAL);
            if (!DeleteFileW(target)) {
                logf_(L"cannot remove %ls (error %lu)", target, GetLastError());
                ok = FALSE;
            }
        }
        ++count;
    }
    fclose(f);
    logf_(ok ? L"an update cut off in the middle: %d files put back as they were"
             : L"an update cut off in the middle: %d files, not all of them put back", count);
    return ok;
}

/* The stage as VLC wrote it (manifest.txt: "size<tab>path" for each of its
 * files): every one there with its size, matched 1-to-1 against files[], and
 * no other. False when manifest.txt is missing or does not match (one taken
 * away since, by an antivirus): nothing is put in place. */
static BOOL stage_whole(wchar_t **files, int listed_count)
{
    wchar_t path[MAX_PATH];
    if (!join(path, work, L"manifest.txt"))
        return FALSE;
    FILE *f = _wfopen(path, L"rt, ccs=UTF-8");
    if (!f) {
        logf_(L"the staged update has no manifest.txt: not applied");
        return FALSE;
    }
    static unsigned char seen[MAX_FILES];
    memset(seen, 0, sizeof(seen));
    wchar_t line[MAX_PATH + 32];
    int count = 0;
    BOOL ok = TRUE;
    while (ok && fgetws(line, MAX_PATH + 32, f)) {
        if (!wcschr(line, L'\n') && !feof(f)) {
            logf_(L"a line of manifest.txt is too long");
            ok = FALSE;
            break;
        }
        line[wcscspn(line, L"\r\n")] = 0;
        if (!*line)
            continue;
        wchar_t *tab = wcschr(line, L'\t');
        if (!tab || tab == line) {
            ok = FALSE;
            break;
        }
        *tab = 0;
        errno = 0;
        wchar_t *end = NULL;
        const unsigned long long size = _wcstoui64(line, &end, 10);
        if (errno == ERANGE || !end || *end != 0) {
            ok = FALSE;
            break;
        }
        const wchar_t *rel = tab + 1;
        wchar_t file[MAX_PATH];
        WIN32_FILE_ATTRIBUTE_DATA data;
        if (!safe_rel(rel) || !join(file, staged, rel)
            || !GetFileAttributesExW(file, GetFileExInfoStandard, &data)
            || (data.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))
            || ((((unsigned long long)data.nFileSizeHigh) << 32) | data.nFileSizeLow) != size) {
            logf_(L"the staged update lacks %ls as it was written", rel);
            ok = FALSE;
            break;
        }
        int match = -1;
        for (int i = 0; i < listed_count; ++i) {
            if (!seen[i] && !_wcsicmp(files[i], rel)) {
                match = i;
                break;
            }
        }
        if (match < 0) {
            logf_(L"the staged update manifest names %ls more than once or outside the stage", rel);
            ok = FALSE;
            break;
        }
        seen[match] = 1;
        ++count;
    }
    fclose(f);
    if (ok && count != listed_count) {
        logf_(L"the staged update has %d files, its list %d", listed_count, count);
        ok = FALSE;
    }
    return ok;
}

static BOOL set_aside(const wchar_t *rel)
{
    wchar_t target[MAX_PATH], kept[MAX_PATH];
    if (!join(target, app, rel) || !join(kept, backup, rel))
        return FALSE;
    if (done_count >= 2 * MAX_FILES)
        return FALSE;
    done_rel[done_count] = _wcsdup(rel);
    done_had_old[done_count] = exists(target);
    journal_line(rel, done_had_old[done_count]);
    if (done_had_old[done_count] && !move_retry(target, kept)) {
        logf_(L"cannot move %ls aside (error %lu)", target, GetLastError());
        free(done_rel[done_count]);
        return FALSE;
    }
    ++done_count;
    return TRUE;
}

/* Written when an old file couldn't be put back: it is still in the backup,
 * which the next run puts back first and never deletes before */
static void restore_mark(wchar_t *path)
{
    join(path, work, L"restore.txt");
}

/* This update can't be put in place: its version, for VLC's next start
 * (RedesignUpdater::findStagedUpdate). Not for one that only waits for VLC to
 * close, nor for one cut off by a power cut */
static void note_failure(const wchar_t *version)
{
    wchar_t path[MAX_PATH];
    if (!*version || !join(path, work, L"failed.txt"))
        return;
    FILE *f = _wfopen(path, L"w");
    if (!f)
        return;
    fwprintf(f, L"%ls", version);
    fclose(f);
}

/* everything back as it was: the new files back to the staged update (so
 * the next try has all of them), the old ones in place. False if an old
 * one stays in the backup. */
static BOOL roll_back(void)
{
    int failed = 0;
    for (int i = done_count - 1; i >= 0; --i) {
        wchar_t target[MAX_PATH], kept[MAX_PATH], again[MAX_PATH];
        if (!join(target, app, done_rel[i]) || !join(kept, backup, done_rel[i])
            || !join(again, staged, done_rel[i])) {
            ++failed;
            continue;
        }
        if (exists(target) && !exists(again))
            move_retry(target, again);
        if (done_had_old[i] && !move_retry(kept, target)) {
            logf_(L"cannot put %ls back (error %lu)", target, GetLastError());
            ++failed;
        }
    }
    if (failed) {
        wchar_t mark[MAX_PATH];
        restore_mark(mark);
        FILE *f = _wfopen(mark, L"w");
        if (f)
            fclose(f);
        logf_(L"rolled back %d files, %d of them are still in %ls", done_count, failed, backup);
        return FALSE;
    }
    logf_(L"rolled back %d files", done_count);
    return TRUE;
}

/* After a roll back that couldn't put everything back: every file of the
 * backup in place again. False if one still can't be. */
static BOOL restore_backup(void)
{
    static wchar_t *kept[MAX_FILES];
    const int count = list_files(backup, L"", kept, 0);
    BOOL ok = !too_many && !too_long;
    for (int i = 0; i < count; ++i) {
        wchar_t from[MAX_PATH], to[MAX_PATH];
        if (!join(from, backup, kept[i]) || !join(to, app, kept[i]) || !move_retry(from, to)) {
            logf_(L"cannot put %ls back (error %lu)", kept[i], GetLastError());
            ok = FALSE;
        }
        free(kept[i]);
    }
    logf_(ok ? L"%d files of the last update's backup put back" : L"the backup is kept: %d files", count);
    return ok;
}

static BOOL wait_process(DWORD pid)
{
    if (!pid)
        return TRUE;
    HANDLE p = OpenProcess(SYNCHRONIZE, FALSE, pid);
    if (!p)
        return TRUE; /* gone already */
    DWORD r = WaitForSingleObject(p, 60000);
    CloseHandle(p);
    return r == WAIT_OBJECT_0;
}

/* Another VLC of this folder still runs (a second window, a copy Explorer
 * opened): the files it uses can't be replaced under it */
static BOOL folder_in_use(BOOL cache_gen)
{
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return FALSE;
    PROCESSENTRY32W pe;
    pe.dwSize = sizeof(pe);
    BOOL found = FALSE;
    const size_t n = wcslen(app);
    for (BOOL more = Process32FirstW(snap, &pe); more && !found; more = Process32NextW(snap, &pe)) {
        /* (cache_gen: vlc-cache-gen too. After an update it can run on for
         * minutes with every plugin open, while an antivirus scans them: an
         * update then set aside files in use, and its cache was overwritten) */
        if (pe.th32ProcessID == GetCurrentProcessId()
            || (_wcsicmp(pe.szExeFile, L"vlc.exe")
                && (!cache_gen || _wcsicmp(pe.szExeFile, L"vlc-cache-gen.exe"))))
            continue;
        HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID);
        if (!p)
            continue;
        wchar_t image[MAX_PATH];
        DWORD length = MAX_PATH;
        if (QueryFullProcessImageNameW(p, 0, image, &length) && length > n
            && !_wcsnicmp(image, app, n) && image[n] == L'\\')
            found = TRUE;
        CloseHandle(p);
    }
    CloseHandle(snap);
    return found;
}

/* every VLC (and vlc-cache-gen) of this folder gone, waited for a minute at most */
static BOOL wait_folder(void)
{
    for (int i = 0; i < 600 && folder_in_use(TRUE); ++i)
        Sleep(100);
    return !folder_in_use(TRUE);
}

static void run_wait(const wchar_t *exe, const wchar_t *cmdline, DWORD ms, DWORD flags, wchar_t *environment)
{
    STARTUPINFOW si;
    ZeroMemory(&si, sizeof si);
    si.cb = sizeof si;
    PROCESS_INFORMATION pi;
    wchar_t *cmd = _wcsdup(cmdline);
    if (!cmd)
        return;
    if (CreateProcessW(exe, cmd, NULL, NULL, FALSE,
                       CREATE_NO_WINDOW | flags | (environment ? CREATE_UNICODE_ENVIRONMENT : 0), environment, app,
                       &si, &pi)) {
        WaitForSingleObject(pi.hProcess, ms);
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
    free(cmd);
}

/* Windows' list of apps shows the new version (an installed copy only) */
static void record_version(const wchar_t *version)
{
    HKEY roots[2] = { HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE };
    /* (an update taken in is one of a copy for everyone) */
    for (int i = taking_in ? 1 : 0; i < 2; ++i) {
        HKEY key;
        if (RegOpenKeyExW(roots[i], APP_UNINSTALL_KEY, 0, KEY_QUERY_VALUE | KEY_SET_VALUE | KEY_WOW64_64KEY,
                          &key) != ERROR_SUCCESS)
            continue;
        wchar_t location[MAX_PATH] = L"";
        DWORD size = sizeof location - sizeof(wchar_t);
        RegQueryValueExW(key, L"InstallLocation", NULL, NULL, (BYTE *)location, &size);
        size_t n = wcslen(location);
        if (n && location[n - 1] == L'\\')
            location[n - 1] = 0;
        if (!_wcsicmp(location, app)) {
            RegSetValueExW(key, L"DisplayVersion", 0, REG_SZ, (const BYTE *)version,
                           (DWORD)((wcslen(version) + 1) * sizeof(wchar_t)));
            logf_(L"version %ls recorded for the list of apps", version);
        }
        RegCloseKey(key);
    }
}

/* VLC's process, to close, or NULL */
static HANDLE relaunch(const wchar_t *resume, const wchar_t *time)
{
    wchar_t exe[MAX_PATH], cmd[4 * MAX_PATH];
    if (!join(exe, app, L"vlc.exe"))
        return NULL;
    /* an encoded URL and a number of seconds, nothing else on the command line */
    if (resume) {
        const size_t rlen = wcslen(resume);
        if (wcschr(resume, L'"') || resume[0] == L'-' || (rlen > 0 && resume[rlen - 1] == L'\\'))
            resume = time = NULL;
    }
    if (time && wcsspn(time, L"0123456789") != wcslen(time))
        time = NULL;
    int n = -1;
    if (resume && *resume) {
        /* not :start-time, which makes the media a clip that starts there */
        if (time && *time)
            n = _snwprintf(cmd, 4 * MAX_PATH, L"\"%ls\" --redesign-resume-time=%ls -- \"%ls\"", exe, time,
                           resume);
        else
            n = _snwprintf(cmd, 4 * MAX_PATH, L"\"%ls\" -- \"%ls\"", exe, resume);
        /* a long URL (a deep path in another script, each letter %XX%XX)
         * would be cut and opened as another file: VLC opens without it */
        if (n < 0 || n >= 4 * MAX_PATH) {
            logf_(L"the media to resume is too long for the command line: VLC Redesign opens without it");
            n = -1;
        }
    } else if (time && *time)
        /* a link: it waits in VLC's settings, other programs read this */
        n = _snwprintf(cmd, 4 * MAX_PATH, L"\"%ls\" --redesign-resume-time=%ls", exe, time);
    if (n < 0)
        _snwprintf(cmd, 4 * MAX_PATH, L"\"%ls\"", exe);
    cmd[4 * MAX_PATH - 1] = 0;
    STARTUPINFOW si;
    ZeroMemory(&si, sizeof si);
    si.cb = sizeof si;
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(exe, cmd, NULL, NULL, FALSE, 0, NULL, app, &si, &pi)) {
        logf_(L"cannot open VLC Redesign again (error %lu)", GetLastError());
        return NULL;
    }
    CloseHandle(pi.hThread);
    logf_(L"VLC Redesign opened again");
    return pi.hProcess;
}

static unsigned char *read_small(const wchar_t *folder, const wchar_t *name, DWORD max, DWORD *size);
static unsigned char *read_staged(const wchar_t *name, DWORD max, DWORD *size, BOOL *absent);

/* The files the update deletes: one path relative to the app per line.
 * folder: this copy's working folder; NULL, the user's stage (--from). */
static int read_removed(const wchar_t *folder, wchar_t **out)
{
    /* (the bytes of a real file, never what a link leads to nor a device,
     * and no more than a whole list can weigh) */
    DWORD size = 0;
    char *text;
    if (folder) {
        wchar_t path[MAX_PATH];
        if (!join(path, folder, L"removed.txt") || !exists(path))
            return 0;
        text = (char *)read_small(folder, L"removed.txt", MAX_FILES * 3 * MAX_PATH, &size);
    } else {
        BOOL absent = FALSE;
        text = (char *)read_staged(L"removed.txt", MAX_FILES * 3 * MAX_PATH, &size, &absent);
        if (absent)
            return 0;
    }
    /* (a 0 in it would end the list early, with nothing said) */
    if (!text || memchr(text, 0, size)) {
        logf_(L"removed.txt can't be read: not applied");
        free(text);
        bad_removed = TRUE;
        return 0;
    }
    int count = 0;
    for (char *at = !strncmp(text, "\xEF\xBB\xBF", 3) ? text + 3 : text; at;) {
        char *next = strchr(at, '\n');
        if (next)
            *next = 0;
        at[strcspn(at, "\r")] = 0;
        wchar_t line[MAX_PATH];
        const char *bytes = at;
        at = next ? next + 1 : NULL;
        if (!*bytes)
            continue;
        if (count >= MAX_FILES) {
            too_many = TRUE;
            break;
        }
        /* (a line longer than a path can be, or not text) */
        if (MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes, -1, line, MAX_PATH) <= 0) {
            if (GetLastError() == ERROR_NO_UNICODE_TRANSLATION) {
                logf_(L"removed.txt is not text: not applied");
                bad_removed = TRUE;
            } else {
                logf_(L"a path of removed.txt is too long");
                too_long = TRUE;
            }
            break;
        }
        for (wchar_t *p = line; *p; ++p)
            if (*p == L'/')
                *p = L'\\';
        /* never outside the app, never the user's data, never the update's
         * own files (as safeRelativePath of the interface), and a file,
         * never a whole folder */
        BOOL parts_ok = safe_rel(line);
        wchar_t target[MAX_PATH];
        if (parts_ok && join(target, app, line)) {
            const DWORD attributes = GetFileAttributesW(target);
            if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY))
                parts_ok = FALSE;
        }
        if (parts_ok)
            out[count++] = _wcsdup(line);
    }
    free(text);
    return count;
}

/* ---- An update taken in from the user's folder (--from) ------------------
 *
 * Nothing of the stage VLC wrote in the user's folder is trusted: any program
 * of the user's could have written it, and this program may run with an
 * administrator's rights. What is put in place is what the release key
 * signs, and nothing else:
 *   SHA256SUMS.txt, .sig   checked with the key this program carries
 *   files.txt              every file of the release ("sha256 size path"),
 *                          named in the checksums as
 *                          vlc-redesign-<version>[-winarm64]-files.txt
 *   staged\                the files that change
 *   removed.txt            the files that go (never one of the list)
 * Each staged file is copied to <app>\.update\staged, and the copy is the
 * one checked. Every other file of the list must be in place already as the
 * list has it. So the folder ends as the release, whole, or is left as it
 * was; a version that isn't newer than this copy is never put in place.
 */

typedef struct {
    wchar_t *rel;
    unsigned long long size;
    unsigned char sha[32];
} listed_file;
static listed_file listed[MAX_FILES];
static int listed_count;

#if defined(__aarch64__) || defined(_M_ARM64)
# define LIST_INFIX "-winarm64"
#else
# define LIST_INFIX ""
#endif

/* SHA-256 of Windows' CNG; bcrypt.dll from System32, as
 * redesign_update_verify.h loads it */
static struct {
    BCRYPT_ALG_HANDLE alg;
    NTSTATUS (WINAPI *create)(BCRYPT_ALG_HANDLE, BCRYPT_HASH_HANDLE *, PUCHAR, ULONG, PUCHAR, ULONG, ULONG);
    NTSTATUS (WINAPI *add)(BCRYPT_HASH_HANDLE, PUCHAR, ULONG, ULONG);
    NTSTATUS (WINAPI *finish)(BCRYPT_HASH_HANDLE, PUCHAR, ULONG, ULONG);
    NTSTATUS (WINAPI *destroy)(BCRYPT_HASH_HANDLE);
} sha;

static BOOL sha_load(void)
{
    typedef NTSTATUS (WINAPI *open_fn)(BCRYPT_ALG_HANDLE *, LPCWSTR, LPCWSTR, ULONG);
    typedef void (*any_fn)(void);
    if (sha.alg)
        return TRUE;
    const HMODULE dll = LoadLibraryExW(L"bcrypt.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!dll)
        return FALSE;
    const open_fn open = (open_fn)(any_fn)GetProcAddress(dll, "BCryptOpenAlgorithmProvider");
    sha.create = (NTSTATUS (WINAPI *)(BCRYPT_ALG_HANDLE, BCRYPT_HASH_HANDLE *, PUCHAR, ULONG, PUCHAR, ULONG,
                                      ULONG))(any_fn)GetProcAddress(dll, "BCryptCreateHash");
    sha.add = (NTSTATUS (WINAPI *)(BCRYPT_HASH_HANDLE, PUCHAR, ULONG, ULONG))(any_fn)
        GetProcAddress(dll, "BCryptHashData");
    sha.finish = (NTSTATUS (WINAPI *)(BCRYPT_HASH_HANDLE, PUCHAR, ULONG, ULONG))(any_fn)
        GetProcAddress(dll, "BCryptFinishHash");
    sha.destroy = (NTSTATUS (WINAPI *)(BCRYPT_HASH_HANDLE))(any_fn)GetProcAddress(dll, "BCryptDestroyHash");
    return open && sha.create && sha.add && sha.finish && sha.destroy
           && BCRYPT_SUCCESS(open(&sha.alg, BCRYPT_SHA256_ALGORITHM, NULL, 0));
}

static BOOL sha_of(const unsigned char *data, DWORD size, unsigned char digest[32])
{
    BCRYPT_HASH_HANDLE hash;
    if (!BCRYPT_SUCCESS(sha.create(sha.alg, &hash, NULL, 0, NULL, 0, 0)))
        return FALSE;
    const BOOL ok = BCRYPT_SUCCESS(sha.add(hash, (PUCHAR)data, size, 0))
                    && BCRYPT_SUCCESS(sha.finish(hash, digest, 32, 0));
    sha.destroy(hash);
    return ok;
}

/* A real file, opened as itself: never a link, never what a link leads to */
static HANDLE open_plain(const wchar_t *path, unsigned long long *size)
{
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING,
                              FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_SEQUENTIAL_SCAN, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return file;
    BY_HANDLE_FILE_INFORMATION info;
    if (GetFileType(file) != FILE_TYPE_DISK || !GetFileInformationByHandle(file, &info)
        || (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))) {
        CloseHandle(file);
        return INVALID_HANDLE_VALUE;
    }
    *size = (((unsigned long long)info.nFileSizeHigh) << 32) | info.nFileSizeLow;
    return file;
}

/* --- The user's stage, read with rights that may be an administrator's ---
 * Nothing of it is opened by its path. A name on the way can be made a link
 * between a check and the opening, Windows follows it, and a link may lead
 * to a share of another computer, which is then opened with the
 * administrator's account. Each name is opened as itself from the handle of
 * the folder before it, starting at the drive (NtCreateFile: Win32 has no
 * call that opens a name inside an open folder). A link is never followed,
 * whenever it is put there. */
typedef NTSTATUS (NTAPI *nt_create_fn)(HANDLE *, ACCESS_MASK, OBJECT_ATTRIBUTES *, IO_STATUS_BLOCK *,
                                       LARGE_INTEGER *, ULONG, ULONG, ULONG, ULONG, void *, ULONG);

/* One name in `folder` (no folder: an NT path), opened as itself: a real
 * folder, or a real file (*size: its bytes). INVALID_HANDLE_VALUE: there is
 * none of that name (*absent), or it is a link, a device, or a folder where
 * a file is meant. */
static HANDLE open_name(HANDLE folder, const wchar_t *name, size_t length, BOOL is_folder,
                        unsigned long long *size, BOOL *absent)
{
    typedef void (*any_fn)(void);
    static nt_create_fn create;
    if (!create)
        create = (nt_create_fn)(any_fn)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtCreateFile");
    *absent = FALSE;
    if (!create || !length || length > 255 || (folder && wmemchr(name, L'\\', length)))
        return INVALID_HANDLE_VALUE;
    UNICODE_STRING text;
    text.Buffer = (wchar_t *)name;
    text.Length = text.MaximumLength = (USHORT)(length * sizeof(wchar_t));
    /* (0x40: OBJ_CASE_INSENSITIVE, as every Win32 name. By name: some headers
     * write the padding of the 64-bit layout out as fields of their own.) */
    OBJECT_ATTRIBUTES object = { .Length = sizeof(OBJECT_ATTRIBUTES), .RootDirectory = folder,
                                 .ObjectName = &text, .Attributes = 0x40 };
    IO_STATUS_BLOCK io;
    HANDLE handle = INVALID_HANDLE_VALUE;
    /* FILE_OPEN (1): never created. Options: FILE_OPEN_REPARSE_POINT
     * (0x200000, a link is opened as the link), FILE_SYNCHRONOUS_IO_NONALERT
     * (0x20), and FILE_DIRECTORY_FILE (1), or FILE_NON_DIRECTORY_FILE (0x40)
     * with FILE_SEQUENTIAL_ONLY (4). A file is shared as open_plain shares
     * it; of a folder nothing is asked but its attributes, which no other
     * program's hold on it and no list of rights without "traverse" refuses. */
    const NTSTATUS status = create(&handle, is_folder ? FILE_READ_ATTRIBUTES | SYNCHRONIZE : FILE_GENERIC_READ,
                                   &object, &io, NULL, 0,
                                   is_folder ? FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE : FILE_SHARE_READ,
                                   1, 0x200000 | 0x20 | (is_folder ? 1 : 0x40 | 4), NULL, 0);
    if (status < 0) {
        /* (STATUS_OBJECT_NAME_NOT_FOUND, STATUS_OBJECT_PATH_NOT_FOUND) */
        *absent = status == (NTSTATUS)0xC0000034L || status == (NTSTATUS)0xC000003AL;
        return INVALID_HANDLE_VALUE;
    }
    BY_HANDLE_FILE_INFORMATION info;
    if (GetFileType(handle) != FILE_TYPE_DISK || !GetFileInformationByHandle(handle, &info)
        || (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
        || !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != !is_folder) {
        CloseHandle(handle);
        return INVALID_HANDLE_VALUE;
    }
    if (size)
        *size = (((unsigned long long)info.nFileSizeHigh) << 32) | info.nFileSizeLow;
    return handle;
}

/* The names of `path`, "\" between them, each opened as itself from the one
 * before; the last one a folder or a file, as asked. From `folder`, or with
 * none a whole path of a drive ("C:\..."), from the drive itself: the PC's
 * own letter (its name under \GLOBAL?? in Windows' own list), never one that
 * only this run's session maps. */
static HANDLE open_names(HANDLE folder, const wchar_t *path, BOOL is_folder, unsigned long long *size, BOOL *absent)
{
    HANDLE at = folder;
    *absent = FALSE;
    if (!folder) {
        wchar_t drive[] = L"\\GLOBAL??\\C:\\";
        if (!path[0] || path[1] != L':' || path[2] != L'\\')
            return INVALID_HANDLE_VALUE;
        drive[10] = path[0];
        at = open_name(NULL, drive, 13, TRUE, NULL, absent);
        if (at == INVALID_HANDLE_VALUE)
            return at;
        path += 3;
    }
    for (;;) {
        const wchar_t *end = wcschr(path, L'\\');
        const size_t length = end ? (size_t)(end - path) : wcslen(path);
        HANDLE next = open_name(at, path, length, end || is_folder, end ? NULL : size, absent);
        if (at != folder)
            CloseHandle(at);
        if (next == INVALID_HANDLE_VALUE || !end)
            return next;
        at = next;
        path = end + 1;
    }
}

/* The SHA-256 of an open file of `real` bytes that is to have `size`, no
 * more of it read than that; the file is closed. With `to`, the bytes that
 * are checked are written there meanwhile, to a new file no other program
 * can open before it is closed. */
static BOOL sha_of_open(HANDLE in, unsigned long long real, const wchar_t *to, unsigned long long size,
                        unsigned char digest[32])
{
    static unsigned char buffer[1 << 20];
    unsigned long long left = size;
    HANDLE out = INVALID_HANDLE_VALUE;
    BCRYPT_HASH_HANDLE hash = NULL;
    BOOL ok = real == size && BCRYPT_SUCCESS(sha.create(sha.alg, &hash, NULL, 0, NULL, 0, 0));
    if (ok && to) {
        out = CreateFileW(to, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
        ok = out != INVALID_HANDLE_VALUE;
    }
    while (ok && left) {
        const DWORD want = left > sizeof(buffer) ? (DWORD)sizeof(buffer) : (DWORD)left;
        DWORD got = 0, put = 0;
        ok = ReadFile(in, buffer, want, &got, NULL) && got > 0 && BCRYPT_SUCCESS(sha.add(hash, buffer, got, 0))
             && (out == INVALID_HANDLE_VALUE || (WriteFile(out, buffer, got, &put, NULL) && put == got));
        left -= got;
    }
    ok = ok && BCRYPT_SUCCESS(sha.finish(hash, digest, 32, 0));
    if (hash)
        sha.destroy(hash);
    CloseHandle(in);
    if (out != INVALID_HANDLE_VALUE) {
        /* (on the disk before the first file is moved, as the ones VLC stages) */
        ok = ok && FlushFileBuffers(out);
        CloseHandle(out);
        if (!ok)
            DeleteFileW(to);
    }
    return ok;
}

/* The same of a file of this copy, by its path */
static BOOL sha_of_file(const wchar_t *from, const wchar_t *to, unsigned long long size, unsigned char digest[32])
{
    unsigned long long real = 0;
    HANDLE in = open_plain(from, &real);
    return in != INVALID_HANDLE_VALUE && sha_of_open(in, real, to, size, digest);
}

/* An open file of `real` bytes as bytes, with a 0 after them; NULL if it has
 * more than `max`. The file is closed. */
static unsigned char *read_whole(HANDLE file, unsigned long long real, DWORD max, DWORD *size)
{
    unsigned char *data = real <= max ? malloc((size_t)real + 1) : NULL;
    DWORD got = 0;
    if (data && ReadFile(file, data, (DWORD)real, &got, NULL) && got == real) {
        data[got] = 0;
        *size = got;
    } else {
        free(data);
        data = NULL;
    }
    CloseHandle(file);
    return data;
}

/* A small file of this copy's working folder; NULL if it is not a real file
 * of `max` bytes at most */
static unsigned char *read_small(const wchar_t *folder, const wchar_t *name, DWORD max, DWORD *size)
{
    wchar_t path[MAX_PATH];
    unsigned long long real = 0;
    if (!join(path, folder, name))
        return NULL;
    HANDLE file = open_plain(path, &real);
    return file == INVALID_HANDLE_VALUE ? NULL : read_whole(file, real, max, size);
}

/* The same of the user's stage (--from), its names opened as themselves */
static unsigned char *read_staged(const wchar_t *name, DWORD max, DWORD *size, BOOL *absent)
{
    unsigned long long real = 0;
    HANDLE file = open_names(stage_folder, name, FALSE, &real, absent);
    return file == INVALID_HANDLE_VALUE ? NULL : read_whole(file, real, max, size);
}

static BOOL hex_digest(const char *text, unsigned char out[32])
{
    for (int i = 0; i < 64; ++i) {
        const char c = text[i];
        const int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10
                      : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (v < 0)
            return FALSE;
        out[i / 2] = (unsigned char)(i % 2 ? out[i / 2] | v : v << 4);
    }
    return TRUE;
}

/* "0.9.21" as numbers; nothing else is a version here (it becomes a file's
 * name, looked for in the signed checksums) */
static BOOL version_numbers(const wchar_t *text, unsigned v[4])
{
    v[0] = v[1] = v[2] = v[3] = 0;
    for (int i = 0; i < 4; ++i) {
        wchar_t *end = NULL;
        if (*text < L'0' || *text > L'9')
            return FALSE;
        const unsigned long part = wcstoul(text, &end, 10);
        if (part > 65535 || end - text > 5)
            return FALSE;
        v[i] = part;
        if (!*end)
            return TRUE;
        if (*end != L'.')
            return FALSE;
        text = end + 1;
    }
    return FALSE;
}

/* The version of this copy: this program's own, from its version resource
 * (it is a file of the copy, replaced with every version) */
static BOOL own_version(unsigned v[4])
{
    HRSRC found = FindResourceW(NULL, MAKEINTRESOURCEW(1), (LPCWSTR)RT_VERSION);
    HGLOBAL loaded = found ? LoadResource(NULL, found) : NULL;
    const unsigned char *data = loaded ? LockResource(loaded) : NULL;
    const DWORD size = found ? SizeofResource(NULL, found) : 0;
    for (DWORD at = 0; data && at + sizeof(VS_FIXEDFILEINFO) <= size; at += 4) {
        VS_FIXEDFILEINFO info;
        memcpy(&info, data + at, sizeof info);
        if (info.dwSignature == 0xFEEF04BD) {
            v[0] = HIWORD(info.dwFileVersionMS);
            v[1] = LOWORD(info.dwFileVersionMS);
            v[2] = HIWORD(info.dwFileVersionLS);
            v[3] = LOWORD(info.dwFileVersionLS);
            return TRUE;
        }
    }
    return FALSE;
}

/* The list of the release's files, once the release key vouches for it */
static BOOL load_list(const wchar_t *version)
{
    DWORD sums_size = 0, signature_size = 0, list_size = 0;
    BOOL absent = FALSE;
    unsigned char *sums = read_staged(L"SHA256SUMS.txt", 256 * 1024, &sums_size, &absent);
    unsigned char *signature = read_staged(L"SHA256SUMS.txt.sig", VLC_REDESIGN_SIGNATURE_SIZE, &signature_size,
                                           &absent);
    unsigned char *list = read_staged(L"files.txt", 4 * 1024 * 1024, &list_size, &absent);
    unsigned char named[32], digest[32];
    char name[96] = "vlc-redesign-";
    BOOL ok = FALSE, in_sums = FALSE;
    if (!sums || !signature || !list) {
        logf_(L"the update has no signed list of its files: not applied");
        goto out;
    }
    if (vlc_redesign_verify_signature(vlc_redesign_update_key, sums, sums_size, signature, signature_size) != 1) {
        logf_(L"the checksums of the update are not signed by the release key: not applied");
        goto out;
    }
    /* the list of this version, for this processor (the version: digits and
     * dots, checked before) */
    size_t at = strlen(name);
    for (const wchar_t *c = version; *c && at < 40; ++c)
        name[at++] = (char)*c;
    strcpy(name + at, LIST_INFIX "-files.txt");
    const size_t name_length = strlen(name);
    for (const char *line = (const char *)sums; line && *line;) {
        const char *next = strchr(line, '\n');
        size_t length = next ? (size_t)(next - line) : strlen(line);
        if (length && line[length - 1] == '\r')
            --length;
        /* "<hash>  <name>", or "<hash> *<name>" */
        if (length == 66 + name_length && line[64] == ' ' && (line[65] == ' ' || line[65] == '*')
            && !memcmp(line + 66, name, name_length) && hex_digest(line, named))
            in_sums = TRUE;
        line = next ? next + 1 : NULL;
    }
    if (!in_sums || !sha_of(list, list_size, digest) || memcmp(digest, named, 32)) {
        logf_(L"the list of the update's files is not the one its release signs: not applied");
        goto out;
    }
    for (char *line = (char *)list; line && *line;) {
        char *next = strchr(line, '\n');
        if (next)
            *next = 0;
        size_t length = strlen(line);
        if (length && line[length - 1] == '\r')
            line[--length] = 0;
        if (length) {
            /* "<sha256> <size> <path>", the path with "/" */
            wchar_t rel[MAX_PATH];
            char *end = NULL;
            if (listed_count >= MAX_FILES || length < 68 || line[64] != ' '
                || !hex_digest(line, listed[listed_count].sha))
                goto damaged;
            errno = 0;
            listed[listed_count].size = _strtoui64(line + 65, &end, 10);
            if (errno == ERANGE || end == line + 65 || *end != ' ' || !end[1]
                || MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, end + 1, -1, rel, MAX_PATH) <= 0)
                goto damaged;
            for (wchar_t *c = rel; *c; ++c)
                if (*c == L'/')
                    *c = L'\\';
            if (!safe_rel(rel))
                goto damaged;
            for (int i = 0; i < listed_count; ++i)
                if (!_wcsicmp(listed[i].rel, rel))
                    goto damaged;
            listed[listed_count].rel = _wcsdup(rel);
            if (!listed[listed_count].rel)
                goto damaged;
            ++listed_count;
        }
        line = next ? next + 1 : NULL;
    }
    ok = listed_count > 0;
damaged:
    if (!ok)
        logf_(L"the list of the update's files can't be read: not applied");
out:
    free(sums);
    free(signature);
    free(list);
    return ok;
}

/* The stage of the user's folder, taken in as the comment above says. False:
 * nothing of it is used. */
static BOOL take_in(const wchar_t *version)
{
    unsigned target[4], own[4];
    int newer = 0, taken = 0;
    BOOL absent = FALSE;
    if (!version_numbers(version, target) || !own_version(own)) {
        logf_(L"\"%ls\" is not a version: not applied", version);
        return FALSE;
    }
    for (int i = 0; i < 4 && !newer; ++i)
        newer = target[i] > own[i] ? 1 : target[i] < own[i] ? -1 : 0;
    if (newer != 1) {
        logf_(L"%ls is not newer than this copy (%u.%u.%u): not applied", version, own[0], own[1], own[2]);
        return FALSE;
    }
    if (!sha_load()) {
        logf_(L"Windows' SHA-256 can't be used: not applied");
        return FALSE;
    }
    if (stage_folder == INVALID_HANDLE_VALUE) {
        if (stage_absent)
            logf_(L"the update is not there any more: not applied");
        else
            logf_(L"the update's folder, or a name on the way to it, is not a plain folder: not applied");
        return FALSE;
    }
    /* (the stage's folder of files, a name of the stage that is held open;
     * an update that only removes files has none) */
    HANDLE user_files = open_names(stage_folder, L"staged", TRUE, NULL, &absent);
    if (user_files == INVALID_HANDLE_VALUE && !absent) {
        logf_(L"the files of the update are not in a plain folder: not applied");
        return FALSE;
    }
    if (!load_list(version))
        goto refused;
    remove_tree(staged);
    const DWORD attributes = CreateDirectoryW(staged, NULL) ? GetFileAttributesW(staged) : INVALID_FILE_ATTRIBUTES;
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
        logf_(L"cannot write in %ls: not applied", staged);
        goto refused;
    }
    for (int i = 0; i < listed_count; ++i) {
        wchar_t copy[MAX_PATH], placed[MAX_PATH];
        unsigned char digest[32];
        unsigned long long real = 0;
        HANDLE source = INVALID_HANDLE_VALUE;
        if (!join(copy, staged, listed[i].rel) || !join(placed, app, listed[i].rel))
            goto refused;
        absent = TRUE;
        if (user_files != INVALID_HANDLE_VALUE)
            source = open_names(user_files, listed[i].rel, FALSE, &real, &absent);
        if (!absent) {
            /* (there, and not a plain file under plain folders: refused too) */
            make_parents(copy);
            if (source == INVALID_HANDLE_VALUE || !sha_of_open(source, real, copy, listed[i].size, digest)
                || memcmp(digest, listed[i].sha, 32)) {
                logf_(L"%ls of the update is not the file of the release: not applied", listed[i].rel);
                goto refused;
            }
            ++taken;
        } else if (!exists(placed)) {
            /* (the Live TV add-on left out in Setup stays out: VLC stages
             * nothing for it) */
            if (_wcsicmp(listed[i].rel, L"plugins\\misc\\libiptv_plugin.dll")) {
                logf_(L"%ls is missing and the update has none: not applied", listed[i].rel);
                goto refused;
            }
        } else if (!sha_of_file(placed, NULL, listed[i].size, digest) || memcmp(digest, listed[i].sha, 32)) {
            logf_(L"%ls is not the file of the release and the update has none: not applied", listed[i].rel);
            goto refused;
        }
    }
    if (user_files != INVALID_HANDLE_VALUE)
        CloseHandle(user_files);
    logf_(L"%d files taken in; the %d others are in place as the release has them", taken, listed_count - taken);
    return TRUE;
refused:
    /* (the stage's folder is let go on every way out) */
    if (user_files != INVALID_HANDLE_VALUE)
        CloseHandle(user_files);
    return FALSE;
}

/* What the user's removed.txt names: never a file of the release, nor the
 * uninstaller Setup left (no release has it) */
static int keep_removable(wchar_t **removed, int count)
{
    int kept = 0;
    for (int i = 0; i < count; ++i) {
        BOOL keep = _wcsnicmp(removed[i], L"unins", 5) != 0;
        for (int j = 0; keep && j < listed_count; ++j)
            keep = _wcsicmp(removed[i], listed[j].rel) != 0;
        if (keep)
            removed[kept++] = removed[i];
    }
    return kept;
}

/* This program's folder */
static BOOL own_folder(wchar_t *out)
{
    const DWORD length = GetModuleFileNameW(NULL, out, MAX_PATH);
    wchar_t *slash = length > 0 && length < MAX_PATH ? wcsrchr(out, L'\\') : NULL;
    if (!slash)
        return FALSE;
    *slash = 0;
    return TRUE;
}

/* Setup installed this folder for everyone (what only an administrator writes) */
static BOOL installed_for_everyone(void)
{
    HKEY key;
    wchar_t location[MAX_PATH] = L"";
    DWORD size = sizeof location - sizeof(wchar_t);
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, APP_UNINSTALL_KEY, 0, KEY_QUERY_VALUE | KEY_WOW64_64KEY, &key)
        != ERROR_SUCCESS)
        return FALSE;
    RegQueryValueExW(key, L"InstallLocation", NULL, NULL, (BYTE *)location, &size);
    RegCloseKey(key);
    size_t n = wcslen(location);
    if (n && location[n - 1] == L'\\')
        location[n - 1] = 0;
    return *location && !_wcsicmp(location, app);
}

/* --wait: until a process ends. One of another account can't be opened: it
 * is then looked for in the list of processes. */
static void wait_gone(DWORD pid, DWORD ms)
{
    HANDLE process = OpenProcess(SYNCHRONIZE, FALSE, pid);
    if (process) {
        WaitForSingleObject(process, ms);
        CloseHandle(process);
        return;
    }
    if (GetLastError() != ERROR_ACCESS_DENIED)
        return; /* gone already */
    for (DWORD waited = 0; waited < ms; waited += 250) {
        BOOL found = FALSE;
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE)
            return;
        PROCESSENTRY32W pe;
        pe.dwSize = sizeof(pe);
        for (BOOL more = Process32FirstW(snap, &pe); more && !found; more = Process32NextW(snap, &pe))
            found = pe.th32ProcessID == pid;
        CloseHandle(snap);
        if (!found)
            return;
        Sleep(250);
    }
}

/* VLC trusts plugins.dat only for plugins of the same time and size, and
 * loads a changed one by itself meanwhile: the cache is made again in the
 * background. vlc-cache-gen loads every plugin, seconds when they aren't in
 * memory. clean: none of the user's environment for it (VLC_LIB_PATH and
 * VLC_PLUGIN_PATH name other folders of plugins, which it would load with
 * this program's rights). */
static void refresh_cache(BOOL clean)
{
    wchar_t cache_gen[MAX_PATH], plugins[MAX_PATH], cmd[3 * MAX_PATH], windows[MAX_PATH];
    static wchar_t environment[2 * MAX_PATH + 64];
    if (!join(cache_gen, app, L"vlc-cache-gen.exe") || !join(plugins, app, L"plugins"))
        return;
    const int cn = _snwprintf(cmd, 3 * MAX_PATH, L"\"%ls\" \"%ls\"", cache_gen, plugins);
    if (cn <= 0 || cn >= 3 * MAX_PATH)
        return;
    cmd[3 * MAX_PATH - 1] = 0;
    if (clean) {
        const UINT length = GetSystemWindowsDirectoryW(windows, MAX_PATH);
        if (!length || length >= MAX_PATH)
            return;
        /* (two strings and the empty one that ends the block) */
        wchar_t *at = environment;
        at += _snwprintf(at, MAX_PATH + 16, L"SystemRoot=%ls", windows) + 1;
        at += _snwprintf(at, MAX_PATH + 32, L"PATH=%ls\\System32", windows) + 1;
        *at = 0;
    }
    run_wait(cache_gen, cmd, 120000, BELOW_NORMAL_PRIORITY_CLASS, clean ? environment : NULL);
}

/* --cache: after an update taken in, which opens nothing itself. The cache
 * once VLC is up again, then what the update set aside and could not remove
 * while it ran (this program's own file, when the update replaced it). */
static int cache_later(const wchar_t *lockpath)
{
    for (int i = 0; i < 300 && !folder_in_use(FALSE); ++i)
        Sleep(100);
    Sleep(8000);
    refresh_cache(TRUE);
    wchar_t journal_file[MAX_PATH], mark[MAX_PATH];
    journal_path(journal_file);
    restore_mark(mark);
    /* (not under an update that runs now, nor one that waits to be undone) */
    HANDLE lock = CreateFileW(lockpath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (lock != INVALID_HANDLE_VALUE) {
        if (!exists(journal_file) && !exists(mark))
            remove_tree(backup);
        CloseHandle(lock);
    }
    return 0;
}

int wmain(int argc, wchar_t **argv)
{
    /* the logo's color in Windows' icons: nothing of an update */
    if (argc > 1 && (!wcscmp(argv[1], L"--icons") || !wcscmp(argv[1], L"--icons-shared")))
        return logo_icons(argv[1][7] != 0, argc > 2 ? argv[2] : NULL,
                          argc > 3 && !wcscmp(argv[3], L"--ask"));
    DWORD pid = 0, wait_pid = 0;
    const wchar_t *version = L"", *resume = NULL, *time = NULL, *from = NULL;
    BOOL again = FALSE, recover_only = FALSE, cache_only = FALSE;
    for (int i = 1; i < argc; ++i) {
        if (!wcscmp(argv[i], L"--pid") && i + 1 < argc)
            pid = wcstoul(argv[++i], NULL, 10);
        else if (!wcscmp(argv[i], L"--recover"))
            recover_only = TRUE; /* (from RunOnce, at the next sign-in) */
        else if (!wcscmp(argv[i], L"--app") && i + 1 < argc)
            wcsncpy(app, argv[++i], MAX_PATH - 1);
        else if (!wcscmp(argv[i], L"--version") && i + 1 < argc)
            version = argv[++i];
        else if (!wcscmp(argv[i], L"--relaunch"))
            again = TRUE;
        else if (!wcscmp(argv[i], L"--resume") && i + 1 < argc)
            resume = argv[++i];
        else if (!wcscmp(argv[i], L"--time") && i + 1 < argc)
            time = argv[++i];
        else if (!wcscmp(argv[i], L"--from") && i + 1 < argc)
            from = argv[++i];
        else if (!wcscmp(argv[i], L"--wait") && i + 1 < argc)
            wait_pid = wcstoul(argv[++i], NULL, 10);
        else if (!wcscmp(argv[i], L"--cache"))
            cache_only = TRUE;
    }
    /* One job a run. A run that waits and opens VLC again takes nothing in
     * and makes no cache: it would pass the rule of asked rights below as
     * the run that takes in, and then open VLC with those rights. */
    if ((from != NULL) + (cache_only != FALSE) + (wait_pid != 0) > 1)
        return 2;
    /* (an update taken in: this program's own folder, never one it is told) */
    if ((from || cache_only || wait_pid) && !own_folder(app))
        return 2;
    size_t n = wcslen(app);
    while (n && app[n - 1] == L'\\')
        app[--n] = 0;
    if (!*app || wcschr(app, L'"'))
        return 2;
    if (from) {
        /* It never opens VLC again, whatever it is told: the run that waits
         * for it does, with the user's own rights. Its version is digits and
         * dots before anything is written with it, and its stage a folder
         * named whole on a disk of this PC. */
        unsigned numbers[4];
        taking_in = TRUE;
        again = FALSE;
        resume = time = NULL;
        if (!version_numbers(version, numbers) || !vlc_redesign_local_path(from))
            return 2;
    }
    /* With rights that were asked for, one thing is done: the signed files of
     * a release are taken into the copy Setup installed for everyone under
     * Program Files (and its plugin cache made again). VLC is never opened
     * by such a run. The update below moves whatever its folder holds, and a
     * folder the user can write holds what any program of theirs put there. */
    if (vlc_redesign_asked_rights()
        && !((from || cache_only) && installed_for_everyone() && vlc_redesign_under_program_files(app)))
        return 5;
    if (from) {
        /* The stage, each name on the way opened as itself, and held from
         * here on: what is read later is read from this folder, whatever is
         * done to its path while this run waits. None there, or a link on
         * the way: nothing of it is read and nothing is taken in (take_in
         * says why), but a run that was cut off is still undone below. */
        stage_folder = open_names(NULL, from, TRUE, NULL, &stage_absent);
    }
    if (wait_pid) {
        /* VLC gone, then the program that updates it; VLC again, as the user */
        wait_process(pid);
        wait_gone(wait_pid, 5 * 60000);
        HANDLE vlc = folder_in_use(FALSE) ? NULL : relaunch(resume, time);
        if (vlc)
            CloseHandle(vlc);
        return 0;
    }
    /* (no name in the working folder is longer than update.lock's) */
    wchar_t lockpath[MAX_PATH];
    if (!join(work, app, L".update") || !join(staged, work, L"staged") || !join(backup, work, L"backup")
        || !join(lockpath, work, L"update.lock"))
        return 2;
    if (cache_only)
        return cache_later(lockpath);
    if (from) {
        /* (a copy the user can't write has no working folder yet) */
        CreateDirectoryW(work, NULL);
        const DWORD attributes = GetFileAttributesW(work);
        if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY)
            || (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
            return 2;
    }

    /* one at a time: VLC may start it twice as it quits */
    HANDLE lock = CreateFileW(lockpath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_FLAG_DELETE_ON_CLOSE, NULL);
    if (lock == INVALID_HANDLE_VALUE)
        return 4;

    wchar_t logpath[MAX_PATH];
    join(logpath, work, L"update.log");
    /* the log of the updates before, unless it grew large */
    WIN32_FILE_ATTRIBUTE_DATA info;
    if (GetFileAttributesExW(logpath, GetFileExInfoStandard, &info)
        && (info.nFileSizeHigh || info.nFileSizeLow > 256 * 1024))
        DeleteFileW(logpath);
    logfile = _wfopen(logpath, L"a, ccs=UTF-8");
    logf_(L"update to %ls of %ls", version, app);

    if (!wait_process(pid) || !wait_folder()) {
        logf_(L"VLC Redesign is still running: the update waits for the next time");
        /* (asked to open VLC again: it does when none of this folder runs
         * any more; after "Restart now", nothing came back) */
        HANDLE vlc = again && !folder_in_use(FALSE) ? relaunch(resume, time) : NULL;
        if (vlc)
            CloseHandle(vlc);
        return 3;
    }

    wchar_t list[MAX_PATH];
    /* a run cut off in the middle: VLC as it was before it, the update's
     * stage gone (VLC downloads it again) */
    wchar_t journal_file[MAX_PATH];
    journal_path(journal_file);
    if (exists(journal_file)) {
        if (recover_journal()) {
            remove_tree(backup);
            remove_tree(staged);
            join(list, work, L"removed.txt");
            DeleteFileW(list);
            join(list, work, L"ready.txt");
            DeleteFileW(list);
            join(list, work, L"manifest.txt");
            DeleteFileW(list);
            join(list, work, L"restore.txt");
            DeleteFileW(list);
            journal_end();
        }
        HANDLE vlc = again ? relaunch(resume, time) : NULL;
        if (vlc)
            CloseHandle(vlc);
        return 1;
    }
    if (recover_only)
        return 0;
    /* the last roll back left old files in the backup: they go back first.
     * The staged update may then lack a new file it couldn't take back, so
     * it goes too (VLC downloads it again). */
    wchar_t mark[MAX_PATH];
    restore_mark(mark);
    if (exists(mark)) {
        if (restore_backup()) {
            remove_tree(backup);
            remove_tree(staged);
            join(list, work, L"removed.txt");
            DeleteFileW(list);
            join(list, work, L"ready.txt");
            DeleteFileW(list);
            join(list, work, L"manifest.txt");
            DeleteFileW(list);
            DeleteFileW(mark);
            logf_(L"VLC Redesign is as it was before the last update, which is downloaded again");
        }
        HANDLE vlc = again ? relaunch(resume, time) : NULL;
        if (vlc)
            CloseHandle(vlc);
        return 1;
    }

    static wchar_t *files[MAX_FILES], *removed[MAX_FILES];
    if (from && !take_in(version)) {
        /* (the installer for this version then, not the same stage again) */
        note_failure(version);
        remove_tree(staged);
        return 1;
    }
    int count = list_files(staged, L"", files, 0);
    int gone = from ? keep_removable(removed, read_removed(NULL, removed)) : read_removed(work, removed);
    if (too_many || too_long || bad_removed) {
        if (too_many)
            logf_(L"the update has more than %d files: not applied", MAX_FILES);
        else if (too_long)
            logf_(L"the update has a path that is too long: not applied");
        note_failure(version);
        if (from)
            remove_tree(staged);
        HANDLE vlc = again ? relaunch(resume, time) : NULL;
        if (vlc)
            CloseHandle(vlc);
        return 1;
    }
    if (!count && !gone) {
        /* (applied already, by another VLC's updater): VLC opens again all
         * the same, and the next exit doesn't run this again */
        logf_(L"nothing to update");
        if (from) {
            /* every file is in place as the release has it: it is that version */
            record_version(version);
            join(list, work, L"failed.txt");
            DeleteFileW(list);
        }
        join(list, work, L"removed.txt");
        DeleteFileW(list);
        join(list, work, L"ready.txt");
        DeleteFileW(list);
        join(list, work, L"manifest.txt");
        DeleteFileW(list);
        HANDLE vlc = again ? relaunch(resume, time) : NULL;
        if (vlc)
            CloseHandle(vlc);
        return 0;
    }
    BOOL files_safe = TRUE;
    for (int i = 0; i < count && files_safe; ++i)
        if (!safe_rel(files[i]))
            files_safe = FALSE;
    /* (taken in: checked file by file against the release's list above;
     * manifest.txt there is the user's) */
    if (!files_safe || (!from && !stage_whole(files, count))) {
        logf_(L"the staged update is not whole: not applied");
        note_failure(version);
        remove_tree(staged);
        join(list, work, L"removed.txt");
        DeleteFileW(list);
        join(list, work, L"manifest.txt");
        DeleteFileW(list);
        join(list, work, L"ready.txt");
        DeleteFileW(list);
        HANDLE vlc = again ? relaunch(resume, time) : NULL;
        if (vlc)
            CloseHandle(vlc);
        return 1;
    }
    remove_tree(backup);
    CreateDirectoryW(backup, NULL);

    /* the journal of this run, and a RunOnce entry that undoes a run cut off
     * in the middle at the next sign-in, even when VLC could not start then
     * (its core moved aside before the new one was in place) */
    journal = _wfopen(journal_file, L"w, ccs=UTF-8");
    if (!journal) {
        logf_(L"cannot write %ls: not applied", journal_file);
        note_failure(version);
        HANDLE vlc = again ? relaunch(resume, time) : NULL;
        if (vlc)
            CloseHandle(vlc);
        return 1;
    }
    wchar_t self[MAX_PATH], recover_cmd[3 * MAX_PATH];
    const DWORD self_length = GetModuleFileNameW(NULL, self, MAX_PATH);
    /* (not for an update taken in: an entry of the user's would run without
     * the rights to undo it. VLC asks for them at its next start, as it finds
     * the journal; Setup repairs a copy that no longer starts) */
    if (!from && self_length > 0 && self_length < MAX_PATH && !wcschr(self, L'"')) {
        const int rn = _snwprintf(recover_cmd, 3 * MAX_PATH, L"\"%ls\" --recover --app \"%ls\"", self, app);
        if (rn > 0 && rn < 3 * MAX_PATH) {
            recover_cmd[3 * MAX_PATH - 1] = 0;
            RegSetKeyValueW(HKEY_CURRENT_USER, runonce_key, runonce_name, REG_SZ, recover_cmd,
                            (DWORD)((wcslen(recover_cmd) + 1) * sizeof(wchar_t)));
        }
    }

    BOOL ok = TRUE;
    for (int i = 0; ok && i < count; ++i) {
        wchar_t from[MAX_PATH], to[MAX_PATH];
        if (!join(from, staged, files[i]) || !join(to, app, files[i]) || !set_aside(files[i])
            || !move_retry(from, to)) {
            logf_(L"cannot put %ls in place (error %lu)", files[i], GetLastError());
            ok = FALSE;
        }
    }
    for (int i = 0; ok && i < gone; ++i) {
        /* a file renamed in its case only (Foo.dll to foo.dll) is the new
         * one on Windows: never removed */
        BOOL renamed = FALSE;
        for (int j = 0; !renamed && j < count; ++j)
            renamed = !_wcsicmp(removed[i], files[j]);
        if (renamed)
            continue;
        wchar_t target[MAX_PATH];
        if (!join(target, app, removed[i]) || (exists(target) && !set_aside(removed[i])))
            ok = FALSE;
    }
    if (!ok) {
        note_failure(version);
        if (roll_back()) {
            journal_end();
            logf_(L"the update failed: VLC Redesign is as it was");
        } else
            logf_(L"the update failed, and VLC Redesign could not be put back as it was: the next run tries again");
        HANDLE vlc = again ? relaunch(resume, time) : NULL;
        if (vlc)
            CloseHandle(vlc);
        return 1;
    }
    /* (the journal ends before the backup goes: a run cut off after this is
     * a whole update, never undone) */
    journal_end();
    logf_(L"%d files updated, %d removed", count, gone);
    join(list, work, L"failed.txt");
    DeleteFileW(list);

    record_version(version);
    remove_tree(backup);
    remove_tree(staged);
    join(list, work, L"removed.txt");
    DeleteFileW(list);
    join(list, work, L"ready.txt");
    DeleteFileW(list);
    join(list, work, L"manifest.txt");
    DeleteFileW(list);
    if (from) {
        /* This run ends here, so that the one that waits for it opens VLC.
         * The cache is left to a run of the new file of this program. */
        wchar_t later[MAX_PATH], cmd[MAX_PATH + 16];
        STARTUPINFOW si;
        ZeroMemory(&si, sizeof si);
        si.cb = sizeof si;
        PROCESS_INFORMATION pi;
        if (join(later, app, L"vlc-redesign-update.exe")
            && _snwprintf(cmd, MAX_PATH + 16, L"\"%ls\" --cache", later) > 0
            && CreateProcessW(later, cmd, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, app, &si, &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
        }
        logf_(L"done");
        return 0;
    }
    HANDLE vlc = again ? relaunch(resume, time) : NULL;

    /* (the cache once VLC has read it: its window is up) */
    if (vlc) {
        WaitForInputIdle(vlc, 20000);
        CloseHandle(vlc);
    }
    refresh_cache(FALSE);
    logf_(L"done");
    if (logfile)
        fclose(logfile);
    logfile = NULL;
    return 0;
}
