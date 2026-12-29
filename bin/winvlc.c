/*****************************************************************************
 * winvlc.c: the Windows VLC media player
 *****************************************************************************
 * Copyright (C) 1998-2011 the VideoLAN team
 *
 * Authors: Vincent Seguin <seguin@via.ecp.fr>
 *          Samuel Hocevar <sam@zoy.org>
 *          Gildas Bazin <gbazin@videolan.org>
 *          Derk-Jan Hartman <hartman at videolan dot org>
 *          Lots of other people, see the libvlc AUTHORS file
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

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#ifndef UNICODE
#define UNICODE
#endif

#include <vlc/vlc.h>
#include <windows.h>
#include <shellapi.h>

#include <fcntl.h>
#include <io.h>
#include <shlobj.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#include "../lib/libvlc_internal.h"
#include "winvlc_message.h"
#include "../src/win32/profile.h"

#ifdef HAVE_BREAKPAD
void CheckCrashDump( const wchar_t* crashdump_path );
void* InstallCrashHandler( const wchar_t* crashdump_path );
void ReleaseCrashHandler( void* handler );
#endif

static char *FromWide (const wchar_t *wide)
{
    size_t len;
    len = WideCharToMultiByte (CP_UTF8, 0, wide, -1, NULL, 0, NULL, NULL);

    char *out = (char *)malloc (len);
    if (out)
        WideCharToMultiByte (CP_UTF8, 0, wide, -1, out, len, NULL, NULL);
    return out;
}

static void PrioritizeSystem32(void)
{
#if _WIN32_WINNT < _WIN32_WINNT_WIN8
    BOOL (WINAPI *SetProcessMitigationPolicy)(PROCESS_MITIGATION_POLICY, PVOID, SIZE_T);
    HINSTANCE h_Kernel32 = GetModuleHandle(TEXT("kernel32.dll"));
    if ( !h_Kernel32 )
        return;
    SetProcessMitigationPolicy = (BOOL (WINAPI *)(PROCESS_MITIGATION_POLICY, PVOID, SIZE_T))
                                   GetProcAddress(h_Kernel32, "SetProcessMitigationPolicy");
    if (SetProcessMitigationPolicy == NULL)
        return;
#endif
    PROCESS_MITIGATION_IMAGE_LOAD_POLICY m = { .Flags = 0 };
    m.PreferSystem32Images = 1;
    SetProcessMitigationPolicy( ProcessImageLoadPolicy, &m, sizeof( m ) );
}

/* (not wcscpy_s and wcscat_s: a path too long for them would end VLC) */
static BOOL CopyPath(wchar_t *path, size_t size, const wchar_t *from)
{
    const size_t len = wcslen(from);
    if (len >= size)
        return FALSE;
    memcpy(path, from, (len + 1) * sizeof(*path));
    return TRUE;
}

static BOOL JoinPath(wchar_t *path, size_t size, const wchar_t *folder, const wchar_t *name)
{
    const size_t folder_len = wcslen(folder), name_len = wcslen(name);
    if (folder_len + 1 + name_len >= size)
        return FALSE;
    memmove(path, folder, folder_len * sizeof(*path));
    path[folder_len] = L'\\';
    memcpy(path + folder_len + 1, name, (name_len + 1) * sizeof(*path));
    return TRUE;
}

/* The profile of a portable copy (the installed copy is one too): the
 * "portable" folder next to vlc.exe, as config_GetAppDir() finds it */
static BOOL PortableProfile(wchar_t *path, DWORD size)
{
    DWORD read = GetModuleFileNameW(NULL, path, size);
    if (read == 0 || read == size)
        return FALSE;
    wchar_t *last = wcsrchr(path, L'\\');
    if (last == NULL)
        return FALSE;
    *last = L'\0';
    wchar_t app[MAX_PATH];
    return CopyPath(app, MAX_PATH, path) && JoinPath(path, size, app, L"portable")
        && IsPortableProfile(app, path);
}

static BOOL ExistsIn(const wchar_t *folder, const wchar_t *name)
{
    wchar_t path[MAX_PATH];
    return JoinPath(path, MAX_PATH, folder, name)
        && GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}

static BOOL HasSettings(const wchar_t *profile)
{
    return ExistsIn(profile, L"vlcrc") || ExistsIn(profile, L"vlc\\vlc-qt-interface.ini");
}

#define PROFILES_KEY L"Software\\VLC Redesign\\Profiles"

/* The portable folder that Setup up to 0.3.1 made for everyone: any user of
 * the PC can write to it */
static BOOL SharedProfile(const wchar_t *profile)
{
    wchar_t folder[MAX_PATH];
    wchar_t *last;
    if (!CopyPath(folder, MAX_PATH, profile) || (last = wcsrchr(folder, L'\\')) == NULL)
        return FALSE;
    *last = L'\0';
    return InstalledForEveryone(folder);
}

/* The profile with settings, this one aside, of the copy this user started
 * last. Only a copy that noted itself counts: settings can name programs and
 * scripts to run, so a folder that is merely there (unpacked next to this
 * one, say) is not asked, nor are the dates of its files. */
static BOOL LastProfile(HKEY key, const wchar_t *self, wchar_t *path, size_t size)
{
    ULONGLONG newest = 0;
    for (DWORD i = 0; ; i++)
    {
        wchar_t name[MAX_PATH];
        DWORD name_len = MAX_PATH, type, time_size = sizeof(ULONGLONG);
        ULONGLONG time;
        LONG ret = RegEnumValueW(key, i, name, &name_len, NULL, &type, (BYTE *)&time, &time_size);
        if (ret == ERROR_NO_MORE_ITEMS)
            break;
        if (ret == ERROR_SUCCESS && type == REG_QWORD && time_size == sizeof(time) && time > newest
         && _wcsicmp(name, self) != 0 && HasSettings(name) && !ExistsIn(name, L"standalone")
         && !SharedProfile(name) && CopyPath(path, size, name))
            newest = time;
    }
    return newest != 0;
}

/* Copies a profile into an empty one, never over a file there; the lock
 * files of a VLC that runs from it, and the caches (the podcasts the library
 * keeps, up to 1 GB: it downloads them again) stay behind, and the library
 * when it is not asked for. FALSE when a file could not be copied (not for
 * what is never copied: links, a path too long for VLC), its error then in
 * GetLastError() */
static BOOL CopyProfile(const wchar_t *from, const wchar_t *to, BOOL library, int depth)
{
    wchar_t pattern[MAX_PATH];
    if (depth > 8 || !JoinPath(pattern, MAX_PATH, from, L"*"))
        return TRUE;
    DWORD error = ERROR_SUCCESS;
    WIN32_FIND_DATAW data;
    HANDLE find = FindFirstFileExW(pattern, FindExInfoBasic, &data, FindExSearchNameMatch,
                                   NULL, FIND_FIRST_EX_LARGE_FETCH);
    if (find == INVALID_HANDLE_VALUE)
        return FALSE;
    do
    {
        if (wcscmp(data.cFileName, L".") == 0 || wcscmp(data.cFileName, L"..") == 0
         || (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
            continue;
        wchar_t source[MAX_PATH], target[MAX_PATH];
        if (!JoinPath(source, MAX_PATH, from, data.cFileName)
         || !JoinPath(target, MAX_PATH, to, data.cFileName))
            continue;
        if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            if ((_wcsicmp(data.cFileName, L"cache") == 0 && wcslen(from) > 10
              && _wcsicmp(from + wcslen(from) - 10, L"\\mlstorage") == 0)
             || (!library && depth == 0 && _wcsicmp(data.cFileName, L"ml") == 0))
                continue;
            CreateDirectoryW(target, NULL);
            if (!CopyProfile(source, target, library, depth + 1))
                error = GetLastError();
            continue;
        }
        const size_t len = wcslen(data.cFileName);
        if (len >= 5 && _wcsicmp(data.cFileName + len - 5, L".lock") == 0)
            continue;
        if (!CopyFileW(source, target, TRUE))
        {
            if (GetLastError() != ERROR_FILE_EXISTS)
                error = GetLastError();
            continue;
        }
        /* (on the disk before a rename calls the copy whole: a power cut) */
        HANDLE copy = CreateFileW(target, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                  NULL, OPEN_EXISTING, 0, NULL);
        if (copy != INVALID_HANDLE_VALUE)
        {
            FlushFileBuffers(copy);
            CloseHandle(copy);
        }
    } while (FindNextFileW(find, &data));
    if (GetLastError() != ERROR_NO_MORE_FILES)
        error = GetLastError();
    FindClose(find);
    SetLastError(error);
    return error == ERROR_SUCCESS;
}

/* Deletes a folder; FALSE when something of it is left */
static BOOL DeleteTree(const wchar_t *folder)
{
    wchar_t pattern[MAX_PATH];
    WIN32_FIND_DATAW data;
    if (!JoinPath(pattern, MAX_PATH, folder, L"*"))
        return FALSE;
    HANDLE find = FindFirstFileW(pattern, &data);
    if (find == INVALID_HANDLE_VALUE)
        return GetFileAttributesW(folder) == INVALID_FILE_ATTRIBUTES;
    do
    {
        wchar_t path[MAX_PATH];
        if (wcscmp(data.cFileName, L".") == 0 || wcscmp(data.cFileName, L"..") == 0
         || !JoinPath(path, MAX_PATH, folder, data.cFileName))
            continue;
        if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
        {
            /* (of a link, the link alone) */
            if (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
                RemoveDirectoryW(path);
            else
                DeleteTree(path);
            continue;
        }
        SetFileAttributesW(path, FILE_ATTRIBUTE_NORMAL);
        DeleteFileW(path);
    } while (FindNextFileW(find, &data));
    FindClose(find);
    return RemoveDirectoryW(folder);
}

/* The library of a profile is open (SQLite shares its files with other
 * readers and writers, never with one that wants them alone) */
static BOOL LibraryInUse(const wchar_t *profile)
{
    wchar_t path[MAX_PATH];
    if (!JoinPath(path, MAX_PATH, profile, L"ml\\ml.db"))
        return FALSE;
    HANDLE file = CreateFileW(path, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return GetLastError() == ERROR_SHARING_VIOLATION;
    CloseHandle(file);
    return FALSE;
}

/* A path as the settings write it (UTF-8): as is, with its \ doubled (the
 * interface's ini), with / */
static char *PathText(const wchar_t *path, int form)
{
    char *utf8 = FromWide(path);
    if (utf8 == NULL || form == 0)
        return utf8;
    char *text = malloc(2 * strlen(utf8) + 1);
    if (text != NULL)
    {
        char *out = text;
        for (const char *in = utf8; *in != '\0'; in++)
        {
            if (*in != '\\')
                *out++ = *in;
            else if (form == 1)
            {
                *out++ = '\\';
                *out++ = '\\';
            }
            else
                *out++ = '/';
        }
        *out = '\0';
    }
    free(utf8);
    return text;
}

/* Replaces a folder's path, where it is a whole folder name, in a text;
 * NULL if it is not in it */
static char *ReplacePath(const char *text, size_t *size, const char *from, const char *to)
{
    const size_t from_len = strlen(from), to_len = strlen(to);
    size_t count = 0;
    for (size_t i = 0; i + from_len <= *size; i++)
        if (_strnicmp(text + i, from, from_len) == 0)
            count++;
    if (count == 0)
        return NULL;
    char *result = malloc(*size + count * (to_len > from_len ? to_len - from_len : 0) + 1);
    if (result == NULL)
        return NULL;
    size_t len = 0, i = 0;
    BOOL replaced = FALSE;
    while (i < *size)
    {
        const char next = i + from_len < *size ? text[i + from_len] : '\0';
        if (i + from_len <= *size && _strnicmp(text + i, from, from_len) == 0
         && strchr("\\/\"\r\n", next) != NULL)
        {
            memcpy(result + len, to, to_len);
            len += to_len;
            i += from_len;
            replaced = TRUE;
        }
        else
            result[len++] = text[i++];
    }
    if (!replaced)
    {
        free(result);
        return NULL;
    }
    *size = len;
    return result;
}

/* Drops the lines that hold a text; FALSE if there is none */
static BOOL DropLines(char *text, size_t *size, const char *what)
{
    const size_t what_len = strlen(what);
    size_t len = 0;
    BOOL dropped = FALSE;
    for (size_t start = 0; start < *size; )
    {
        size_t end = start;
        while (end < *size && text[end] != '\n')
            end++;
        if (end < *size)
            end++;
        BOOL found = FALSE;
        for (size_t i = start; i + what_len <= end && !found; i++)
            found = memcmp(text + i, what, what_len) == 0;
        if (found)
            dropped = TRUE;
        else
        {
            memmove(text + len, text + start, end - start);
            len += end - start;
        }
        start = end;
    }
    *size = len;
    return dropped;
}

/* The settings name files of their own profile (the subtitles downloaded for
 * a video): in the copy, they name the files of the copy. What only the
 * other copy can use (the playlist it would restore after a crash) is
 * dropped. */
static void Repoint(const wchar_t *profile, const wchar_t *name, const wchar_t *from, const wchar_t *to,
                    const char *drop)
{
    wchar_t path[MAX_PATH], temp[MAX_PATH];
    size_t path_len;
    if (!JoinPath(path, MAX_PATH, profile, name) || (path_len = wcslen(path)) + 4 >= MAX_PATH)
        return;
    memcpy(temp, path, path_len * sizeof(*temp));
    memcpy(temp + path_len, L".new", sizeof(L".new"));
    FILE *file = _wfopen(path, L"rb");
    if (file == NULL)
        return;
    char *text = NULL;
    long size = -1;
    if (fseek(file, 0, SEEK_END) == 0)
        size = ftell(file);
    if (size > 0 && size < (32 << 20) && fseek(file, 0, SEEK_SET) == 0
     && (text = malloc(size)) != NULL && fread(text, 1, size, file) != (size_t)size)
    {
        free(text);
        text = NULL;
    }
    fclose(file);
    if (text == NULL)
        return;

    size_t len = size;
    BOOL changed = FALSE;
    for (int form = 0; form < 3; form++)
    {
        char *before = PathText(from, form), *after = PathText(to, form);
        char *result = before && after ? ReplacePath(text, &len, before, after) : NULL;
        if (result != NULL)
        {
            free(text);
            text = result;
            changed = TRUE;
        }
        free(before);
        free(after);
    }
    if (drop != NULL && DropLines(text, &len, drop))
        changed = TRUE;
    if (changed && (file = _wfopen(temp, L"wb")) != NULL)
    {
        const BOOL written = fwrite(text, 1, len, file) == len;
        if (fclose(file) == 0 && written)
            MoveFileExW(temp, path, MOVEFILE_REPLACE_EXISTING);
        else
            DeleteFileW(temp);
    }
    free(text);
}

/* VLC Redesign keeps its settings apart from those of VLC (%APPDATA%\vlc and
 * HKCU\Software\VideoLAN\VLC, which an installed VLC uses): in its portable
 * folder, made when it is missing, else (a place it can't write to) in
 * %APPDATA%\VLC Redesign, as the core does (src/win32/dirs.c) */
static BOOL ProfileDir(wchar_t *path, DWORD size)
{
    if (PortableProfile(path, size))
        return TRUE;
    const DWORD read = GetModuleFileNameW(NULL, path, size);
    wchar_t *last = (read != 0 && read != size) ? wcsrchr(path, L'\\') : NULL;
    if (last != NULL)
    {
        *last = L'\0';
        /* Never for an install for everyone: a VLC run as administrator
         * would make one profile for all its users */
        if (!InstalledForEveryone(path)
         && JoinPath(path, size, path, L"portable") && CreateDirectoryW(path, NULL))
            return TRUE;
    }
    const wchar_t *appdata = _wgetenv(L"APPDATA");
    if (appdata == NULL || !JoinPath(path, size, appdata, L"VLC Redesign"))
        return FALSE;
    CreateDirectoryW(path, NULL);
    return TRUE;
}

/* A folder that is gone from a drive that is there (not a USB stick taken
 * out, not a network share out of reach) */
static BOOL FolderGone(const wchar_t *folder)
{
    if (wcslen(folder) < 3 || folder[1] != L':' || folder[2] != L'\\')
        return FALSE;
    const wchar_t root[] = { folder[0], L':', L'\\', L'\0' };
    if (GetFileAttributesW(root) == INVALID_FILE_ATTRIBUTES)
        return FALSE;
    if (GetFileAttributesW(folder) != INVALID_FILE_ATTRIBUTES)
        return FALSE;
    const DWORD error = GetLastError();
    return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND;
}

/* The portable folder of a copy that is everyone's now, set aside by Setup
 * (vlc-redesign.iss, RetireProfile: portable-shared, then portable-shared-2...):
 * the last one with settings */
static BOOL RetiredProfile(const wchar_t *portable, wchar_t *path)
{
    if (wcslen(portable) + sizeof("-shared-100") > MAX_PATH)
        return FALSE;
    for (unsigned i = 100; i > 0; i--)
    {
        if (i > 1)
            swprintf(path, MAX_PATH, L"%ls-shared-%u", portable, i);
        else
            swprintf(path, MAX_PATH, L"%ls-shared", portable);
        if (HasSettings(path) || ExistsIn(path, L"ml\\ml.db"))
            return TRUE;
    }
    return FALSE;
}

/* This user without an administrator's rights, also when this process has
 * them; or any other ordinary user of the PC: the groups alone. To ask what
 * they may do, not to act as them. */
static HANDLE OrdinaryUser(BOOL other)
{
    HANDLE token = NULL, limited = NULL, asked = NULL;
    union { TOKEN_USER user; BYTE size[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE]; } self;
    DWORD size;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY | TOKEN_DUPLICATE, &token)
     && GetTokenInformation(token, TokenUser, &self, sizeof(self), &size)
     && CreateRestrictedToken(token, LUA_TOKEN, other ? 1 : 0, other ? &self.user.User : NULL,
                              0, NULL, 0, NULL, &limited)
     && !DuplicateToken(limited, SecurityIdentification, &asked))
        asked = NULL;
    if (limited != NULL)
        CloseHandle(limited);
    if (token != NULL)
        CloseHandle(token);
    return asked;
}

/* All that a user may do with a file or folder; FALSE if that can't be told */
static BOOL RightsOf(HANDLE user, const wchar_t *path, ACCESS_MASK *rights)
{
    const SECURITY_INFORMATION what = OWNER_SECURITY_INFORMATION | GROUP_SECURITY_INFORMATION
                                    | DACL_SECURITY_INFORMATION;
    DWORD size = 0;
    GetFileSecurityW(path, what, NULL, 0, &size);
    PSECURITY_DESCRIPTOR security = size > 0 ? malloc(size) : NULL;
    if (security == NULL)
        return FALSE;
    GENERIC_MAPPING mapping = { FILE_GENERIC_READ, FILE_GENERIC_WRITE, FILE_GENERIC_EXECUTE, FILE_ALL_ACCESS };
    PRIVILEGE_SET privileges;
    DWORD privileges_size = sizeof(privileges);
    BOOL any;
    *rights = 0;
    const BOOL told = user != NULL && GetFileSecurityW(path, what, security, size, &size)
                   && AccessCheck(security, user, MAXIMUM_ALLOWED, &mapping, &privileges, &privileges_size,
                                  rights, &any);
    free(security);
    return told;
}

/* Whether no other user can have written what CopyProfile takes from here */
static BOOL OnlyOurs(HANDLE others, const wchar_t *path, BOOL folder, int depth)
{
    ACCESS_MASK rights;
    if (!RightsOf(others, path, &rights)
     || (rights & (FILE_WRITE_DATA | FILE_APPEND_DATA | FILE_DELETE_CHILD | DELETE | WRITE_DAC | WRITE_OWNER)))
        return FALSE;
    wchar_t pattern[MAX_PATH];
    if (!folder || depth > 8 || !JoinPath(pattern, MAX_PATH, path, L"*"))
        return TRUE;
    WIN32_FIND_DATAW data;
    HANDLE find = FindFirstFileW(pattern, &data);
    if (find == INVALID_HANDLE_VALUE)
        return FALSE;
    BOOL ours = TRUE;
    do
    {
        const BOOL is_folder = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        wchar_t name[MAX_PATH];
        if (wcscmp(data.cFileName, L".") != 0 && wcscmp(data.cFileName, L"..") != 0
         && !(data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
         && JoinPath(name, MAX_PATH, path, data.cFileName))
            ours = OnlyOurs(others, name, is_folder, depth + 1);
    } while (ours && FindNextFileW(find, &data));
    ours = ours && GetLastError() == ERROR_NO_MORE_FILES;
    FindClose(find);
    return ours;
}

/* An administrator, also one whose rights UAC holds back */
static BOOL IsAdministrator(void)
{
    BYTE sid[SECURITY_MAX_SID_SIZE];
    DWORD size = sizeof(sid);
    HANDLE token;
    if (!CreateWellKnownSid(WinBuiltinAdministratorsSid, NULL, sid, &size)
     || !OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
        return FALSE;
    BOOL found = FALSE;
    size = 0;
    GetTokenInformation(token, TokenGroups, NULL, 0, &size);
    TOKEN_GROUPS *groups = size > 0 ? malloc(size) : NULL;
    if (groups != NULL && GetTokenInformation(token, TokenGroups, groups, size, &size))
        for (DWORD i = 0; i < groups->GroupCount && !found; i++)
            found = EqualSid(groups->Groups[i].Sid, sid);
    free(groups);
    CloseHandle(token);
    return found;
}

/* Whether the profile set aside may be this user's. Where they can change the
 * program itself, any profile in it is no worse. In a folder that only an
 * administrator can change: not one that every user of the PC could write to,
 * as Setup up to 0.3.1 made it; but the one of an administrator without UAC,
 * whose VLC wrote it there, for an administrator alone. (Its folder was renamed: its rights are the same.) */
static BOOL MayAdopt(const wchar_t *app, const wchar_t *retired)
{
    ACCESS_MASK rights;
    HANDLE self = OrdinaryUser(FALSE), others = OrdinaryUser(TRUE);
    const BOOL may = (RightsOf(self, app, &rights)
                      && (rights & (FILE_GENERIC_WRITE | DELETE)) == (FILE_GENERIC_WRITE | DELETE))
                  || (IsAdministrator() && OnlyOurs(others, retired, TRUE, 0));
    if (self != NULL)
        CloseHandle(self);
    if (others != NULL)
        CloseHandle(others);
    return may;
}

/* The noted copies whose folder is gone (deleted, or a zip unpacked in a
 * temporary folder): their note goes too, but for one that Setup set aside,
 * which this user's first start may still take over */
static void PruneProfiles(HKEY key)
{
    wchar_t (*gone)[MAX_PATH] = malloc(32 * sizeof(*gone));
    if (gone == NULL)
        return;
    DWORD count = 0;
    for (DWORD i = 0; count < 32; i++)
    {
        DWORD name_len = MAX_PATH;
        LONG ret = RegEnumValueW(key, i, gone[count], &name_len, NULL, NULL, NULL, NULL);
        if (ret == ERROR_NO_MORE_ITEMS)
            break;
        wchar_t aside[MAX_PATH];
        if (ret == ERROR_SUCCESS && FolderGone(gone[count]) && !RetiredProfile(gone[count], aside))
            count++;
    }
    for (DWORD i = 0; i < count; i++)
        RegDeleteValueW(key, gone[i]);
    free(gone);
}

/* The copy with this profile starts now */
static void NoteProfile(HKEY key, const wchar_t *profile)
{
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    const ULONGLONG time = ((ULONGLONG)now.dwHighDateTime << 32) | now.dwLowDateTime;
    RegSetValueExW(key, profile, 0, REG_QWORD, (const BYTE *)&time, sizeof(time));
}

/* The folder itself, where a junction leads to it */
static BOOL RealFolder(const wchar_t *folder, wchar_t *path)
{
    wchar_t real[MAX_PATH + 8];
    HANDLE file = CreateFileW(folder, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL,
                              OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, NULL);
    if (file == INVALID_HANDLE_VALUE)
        return FALSE;
    const DWORD len = GetFinalPathNameByHandleW(file, real, MAX_PATH + 8, FILE_NAME_NORMALIZED);
    CloseHandle(file);
    SetLastError(ERROR_FILENAME_EXCED_RANGE); /* (of all that follows) */
    if (len == 0 || len >= MAX_PATH + 8)
        return FALSE;
    /* (\\?\C:\..., \\?\UNC\server\...) */
    if (wcsncmp(real, L"\\\\?\\UNC\\", 8) == 0)
    {
        real[6] = L'\\';
        return CopyPath(path, MAX_PATH, real + 6);
    }
    return CopyPath(path, MAX_PATH, wcsncmp(real, L"\\\\?\\", 4) == 0 ? real + 4 : real);
}

/* A whole profile in the place of one without settings and library, by one
 * rename; what Setup wrote there goes along, and anything else there is kept
 * as "VLC Redesign.old" (-2, -3...). An error leaves everything as it was.
 * shortcut: a power cut between the two steps leaves a junction without its
 * folder, look for .ready at the junction's target if that is ever seen */
static DWORD PutInPlace(const wchar_t *ready, const wchar_t *profile)
{
    static const wchar_t *const answers[] = { L"language", L"setup-choices.ini" };
    wchar_t here[2][MAX_PATH], there[2][MAX_PATH], old[MAX_PATH];
    BOOL moved[2] = { FALSE, FALSE }, aside = FALSE;
    DWORD error = ERROR_SUCCESS;
    swprintf(old, MAX_PATH, L"%ls.old", profile);
    for (int i = 2; i < 100 && GetFileAttributesW(old) != INVALID_FILE_ATTRIBUTES; i++)
        swprintf(old, MAX_PATH, L"%ls.old-%d", profile, i);
    for (int i = 0; i < 2 && error == ERROR_SUCCESS; i++)
    {
        if (!JoinPath(here[i], MAX_PATH, profile, answers[i]) || !JoinPath(there[i], MAX_PATH, ready, answers[i]))
            error = ERROR_FILENAME_EXCED_RANGE;
        else if (GetFileAttributesW(here[i]) != INVALID_FILE_ATTRIBUTES
              && !(moved[i] = MoveFileExW(here[i], there[i], MOVEFILE_REPLACE_EXISTING)))
            error = GetLastError();
    }
    if (error == ERROR_SUCCESS && !RemoveDirectoryW(profile))
    {
        error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND)
            error = ERROR_SUCCESS;
        else if (error == ERROR_DIR_NOT_EMPTY)
        {
            aside = MoveFileW(profile, old);
            error = aside ? ERROR_SUCCESS : GetLastError();
        }
    }
    if (error == ERROR_SUCCESS && !MoveFileW(ready, profile))
        error = GetLastError();
    if (error == ERROR_SUCCESS)
        return error;
    if (aside)
        MoveFileW(old, profile);
    else
        CreateDirectoryW(profile, NULL);
    for (int i = 0; i < 2; i++)
        if (moved[i])
            MoveFileW(there[i], here[i]);
    return error;
}

/* Copies a profile set aside (from; NULL: none to take) into the user's own,
 * which has no settings and no library, all of it or nothing: into "VLC
 * Redesign.new" beside it, named "VLC Redesign.ready" once whole, then put in
 * its place, which a later start does if this one can't. was: its folder when
 * it was written. */
static DWORD AdoptProfile(const wchar_t *from, const wchar_t *was, const wchar_t *profile)
{
    wchar_t real[MAX_PATH], part[MAX_PATH], ready[MAX_PATH];
    if (!RealFolder(profile, real))
        return GetLastError();
    if (wcslen(real) + 16 > MAX_PATH)
        return ERROR_FILENAME_EXCED_RANGE;
    swprintf(part, MAX_PATH, L"%ls.new", real);
    swprintf(ready, MAX_PATH, L"%ls.ready", real);
    DWORD error = ERROR_SUCCESS;
    if (GetFileAttributesW(ready) == INVALID_FILE_ATTRIBUTES)
    {
        if (from == NULL)
            return ERROR_FILE_NOT_FOUND;
        if (!DeleteTree(part) || !CreateDirectoryW(part, NULL))
            return GetLastError();
        /* (an antivirus or an indexer may hold a file for a moment) */
        for (int i = 0; i < 8; i++)
        {
            if (i > 0)
                Sleep(250);
            error = LibraryInUse(from) ? ERROR_SHARING_VIOLATION
                  : CopyProfile(from, part, TRUE, 0) ? ERROR_SUCCESS : GetLastError();
            if (error == ERROR_SUCCESS)
                break;
        }
        Repoint(part, L"vlcrc", was, profile, NULL);
        Repoint(part, L"vlc\\vlc-qt-interface.ini", was, profile, "RecoveryFilePath=");
        if (error == ERROR_SUCCESS && !MoveFileW(part, ready))
            error = GetLastError();
        if (error != ERROR_SUCCESS)
        {
            DeleteTree(part);
            return error;
        }
    }
    for (int i = 0; i < 8; i++)
    {
        if (i > 0)
            Sleep(250);
        error = PutInPlace(ready, real);
        if (error == ERROR_SUCCESS)
            break;
    }
    return error;
}

/* An update keeps the settings. Each portable copy is noted with the time it
 * last started (HKCU\Software\VLC Redesign\Profiles), and one that starts
 * with an empty profile (a new version unpacked into a new folder, an install
 * in another place) begins with a copy of the profile that started last. The
 * profile of VLC itself (%APPDATA%\vlc, VLC 3's too) is never one of them; a
 * copy with a "standalone" file in its profile keeps to itself.
 * The copy installed for everyone takes over its own former profile first,
 * the one Setup set aside, for each user who started it (see MayAdopt).
 * TRUE when this copy has settings then. When it could not take them over:
 * the error, and the folder they are in (else ""). */
static BOOL CarryOverSettings(DWORD *error, wchar_t *kept)
{
    *error = ERROR_SUCCESS;
    kept[0] = L'\0';
    wchar_t profile[MAX_PATH], path[MAX_PATH], app[MAX_PATH] = L"";
    if (!ProfileDir(profile, MAX_PATH) || ExistsIn(profile, L"standalone"))
        return FALSE;
    /* a portable copy's profile, or the user's own of the copy installed
     * for everyone; not that of a copy that can't write next to itself */
    if (!PortableProfile(path, MAX_PATH))
    {
        const DWORD read = GetModuleFileNameW(NULL, path, MAX_PATH);
        wchar_t *last = (read != 0 && read != MAX_PATH) ? wcsrchr(path, L'\\') : NULL;
        if (last == NULL)
            return FALSE;
        *last = L'\0';
        if (!InstalledForEveryone(path))
            return FALSE;
        const DWORD app_len = GetLongPathNameW(path, app, MAX_PATH);
        if (app_len >= MAX_PATH)
            app[0] = L'\0';
    }
    /* (one name for a folder however VLC was started) */
    const DWORD len = GetLongPathNameW(profile, path, MAX_PATH);
    if (len > 0 && len < MAX_PATH)
        CopyPath(profile, MAX_PATH, path);
    HKEY key;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, PROFILES_KEY, 0, NULL, 0, KEY_QUERY_VALUE | KEY_SET_VALUE,
                        NULL, &key, NULL) != ERROR_SUCCESS)
        return FALSE;
    PruneProfiles(key);
    wchar_t from[MAX_PATH], last[MAX_PATH];
    BOOL retired = FALSE;
    if (app[0] != L'\0' && JoinPath(last, MAX_PATH, app, L"portable")
     && RegQueryValueExW(key, last, NULL, NULL, NULL, NULL) == ERROR_SUCCESS)
    {
        /* (one start at a time; one that waited finds it done) */
        HANDLE mutex = CreateMutexW(NULL, FALSE, L"VLC Redesign adopts a profile");
        const DWORD wait = mutex != NULL ? WaitForSingleObject(mutex, INFINITE) : WAIT_FAILED;
        if (wait == WAIT_OBJECT_0 || wait == WAIT_ABANDONED)
        {
            if (!HasSettings(profile) && !ExistsIn(profile, L"ml\\ml.db"))
            {
                const BOOL may = RetiredProfile(last, from) && MayAdopt(app, from);
                *error = AdoptProfile(may ? from : NULL, last, profile);
                if (*error == ERROR_SUCCESS)
                    RegDeleteValueW(key, last);
                else if (may)
                    CopyPath(kept, MAX_PATH, from);
                /* (not the settings of another copy then: this one's come at
                 * a later start) */
                retired = may || *error != ERROR_FILE_NOT_FOUND;
            }
            ReleaseMutex(mutex);
        }
        if (mutex != NULL)
            CloseHandle(mutex);
    }
    if (!retired && !HasSettings(profile) && !ExistsIn(profile, L"ml\\ml.db")
     && LastProfile(key, profile, last, MAX_PATH))
    {
        /* its VLC still runs: a copy of a library being written could be torn
         * (SQLite keeps it in ml.db and ml.db-wal), so this copy makes its
         * own. Everything else now: at its next start it has settings */
        CopyProfile(last, profile, !LibraryInUse(last), 0);
        Repoint(profile, L"vlcrc", last, profile, NULL);
        Repoint(profile, L"vlc\\vlc-qt-interface.ini", last, profile, "RecoveryFilePath=");
    }
    NoteProfile(key, profile);
    RegCloseKey(key);
    return HasSettings(profile) || ExistsIn(profile, L"ml\\ml.db");
}

/* The interface language is kept in the profile (portable\language: an ISO
 * code, "auto" for the system's), not in the registry it would share with an
 * installed VLC. Until one is chosen it is English, whatever the language of
 * Windows. */
static wchar_t *ProfileLanguage(void)
{
    wchar_t path[MAX_PATH];
    const DWORD size = sizeof(path) / sizeof(path[0]);
    if (!ProfileDir(path, size) || !JoinPath(path, size, path, L"language"))
        return _wcsdup(L"en");
    FILE *file = _wfopen(path, L"rb");
    if (file == NULL)
        return _wcsdup(L"en");
    char code[32] = { 0 };
    size_t len = fread(code, 1, sizeof(code) - 1, file);
    fclose(file);
    while (len > 0 && (code[len - 1] == '\n' || code[len - 1] == '\r' || code[len - 1] == ' '))
        code[--len] = '\0';
    if (len == 0)
        return _wcsdup(L"en");
    wchar_t *wide = malloc((len + 1) * sizeof(*wide));
    if (wide == NULL)
        return NULL;
    for (size_t i = 0; i <= len; i++)
        wide[i] = (unsigned char)code[i];
    return wide;
}

/* The interface (Qt 6.8) needs Windows 10 version 1809 (build 17763), as the
 * installer does: older versions get a message instead of an interface that
 * does not load. RtlGetVersion tells the version whatever the manifest
 * says. */
static BOOL WindowsSupported(void)
{
    typedef LONG (WINAPI *RtlGetVersion_t)(OSVERSIONINFOW *);
    HMODULE ntdll = GetModuleHandle(TEXT("ntdll.dll"));
    RtlGetVersion_t get_version = ntdll == NULL ? NULL
        : (RtlGetVersion_t)(void *)GetProcAddress(ntdll, "RtlGetVersion");
    OSVERSIONINFOW info = { .dwOSVersionInfoSize = sizeof(info) };
    if (get_version == NULL || get_version(&info) != 0)
        return TRUE; /* (unknown: let it try) */
    return info.dwMajorVersion > 10
        || (info.dwMajorVersion == 10 && info.dwBuildNumber >= 17763);
}

static void vlc_kill(void *data)
{
    HANDLE *semp = data;

    ReleaseSemaphore(*semp, 1, NULL);
}

int WINAPI WinMain( HINSTANCE hInstance, HINSTANCE hPrevInstance,
                    LPSTR lpCmdLine,
                    int nCmdShow )
{
    int argc;

    /* VLC does not change the thread locale, so gettext/libintil will use the
     * user default locale as reference. */
    /* gettext versions 0.18-0.18.1 will use the Windows Vista locale name
     * if the GETTEXT_MUI environment variable is set. If not set or if running
     * on Windows 2000/XP/2003 an hard-coded language ID list is used. This
     * putenv() call may become redundant with later versions of gettext. */
    putenv("GETTEXT_MUI=1");
#ifdef TOP_BUILDDIR
    putenv("VLC_PLUGIN_PATH=Z:"TOP_BUILDDIR"/modules");
    putenv("VLC_DATA_PATH=Z:"TOP_SRCDIR"/share");
#endif

#ifndef NDEBUG
    /* Disable stderr buffering. Indeed, stderr can be buffered on Windows (if
     * connected to a pipe). */
    setvbuf (stderr, NULL, _IONBF, BUFSIZ);
#endif

    HeapSetInformation(NULL, HeapEnableTerminationOnCorruption, NULL, 0);

    /* Enable DEP */
    SetProcessDEPPolicy(PROCESS_DEP_ENABLE);

    /* Do NOT load any library from cwd. */
    SetDllDirectory(TEXT(""));

    /***
     * The LoadLibrary* calls from the modules and the 3rd party code
     * will search in SYSTEM32 only
     * */
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    /***
     * Load DLLs from system32 before any other folder (when possible)
     */
    PrioritizeSystem32();

    if (!WindowsSupported())
    {
        /* (before libvlc: in English) */
        RedesignMessageBoxUtf8("VLC Redesign",
                               _("VLC Redesign cannot run on this version of Windows"),
                               _("It needs Windows 10 version 1809 or later."),
                               _("Close"), NULL);
        return 1;
    }

    /* Args */
    wchar_t **wargv = CommandLineToArgvW (GetCommandLine (), &argc);
    if (wargv == NULL)
        return 1;

    /* The installer runs it once so that Windows checks the new program then,
     * not when the first file is opened: nothing else to do (--version opens
     * a console and waits for a key) */
    if (argc == 2 && wcscmp (wargv[1], L"--prewarm") == 0)
    {
        LocalFree (wargv);
        return 0;
    }
    /* The installer too, when it set the profile of this copy aside: what a
     * first start does with it, and that one tells an error. 1: this user has
     * no settings after it */
    if (argc == 2 && wcscmp (wargv[1], L"--adopt-profile") == 0)
    {
        DWORD error;
        wchar_t kept[MAX_PATH];
        const BOOL settings = CarryOverSettings (&error, kept);
        LocalFree (wargv);
        return settings ? 0 : 1;
    }

    char *argv[argc + 3];
    BOOL crash_handling = TRUE;
    int j = 0;
    WCHAR *lang = NULL;

    argv[j++] = strdup("--media-library");
    argv[j++] = strdup("--no-ignore-config");
    for (int i = 1; i < argc; i++)
    {
        if(!wcscmp(wargv[i], L"--no-crashdump"))
        {
            crash_handling = FALSE;
            continue; /* don't give argument to libvlc */
        }
        /* (the option alone, its value in the next argument: "--language=fr"
         * matched this too, lost its "=fr", and took the file after it for
         * the language) */
        if (!wcscmp(wargv[i], L"--language"))
        {
            if (i < argc - 1 && wcsncmp( wargv[i + 1], L"--", 2 ))
            {
                /* (an empty value is no choice, as below: taken, not used) */
                if (wargv[++i][0] != L'\0')
                {
                    free(lang);
                    lang = _wcsdup (wargv[i]);
                }
            }
            continue;
        }
        if (!wcsncmp(wargv[i], L"--language=", 11))
        {
            /* (an empty value is no choice: the language of the profile,
             * or one given before, stays) */
            if (wargv[i][11] != L'\0')
            {
                free(lang);
                lang = _wcsdup (wargv[i] + 11);
            }
            continue;
        }

        argv[j++] = FromWide (wargv[i]);
    }

    argc = j;
    argv[argc] = NULL;
    LocalFree (wargv);

    /* Out of memory for one of the arguments */
    for (int i = 0; i < argc; i++)
        if (argv[i] == NULL)
            return 1;

#ifdef HAVE_BREAKPAD
    void* eh = NULL;
    if(crash_handling)
    {
        PWSTR copath;
        if( S_OK != SHGetKnownFolderPath(&FOLDERID_RoamingAppData, KF_FLAG_CREATE, 0, &copath) )
            fprintf( stderr, "Can't open the vlc conf PATH\n" );
        else
        {
            const size_t pathlen = wcslen( copath );
            wchar_t *path = malloc( ( pathlen + wcslen(L"\\vlc\\crashdump") + 1 ) * sizeof(*path) );
            if ( path != NULL)
            {
                memcpy( path, copath, pathlen * sizeof(*path) );
                memcpy( &path[pathlen], L"\\vlc\\crashdump", (wcslen(L"\\vlc\\crashdump") + 1)  * sizeof(*path) );
                CheckCrashDump( path );
                eh = InstallCrashHandler( path );
                free( path );
            }
            CoTaskMemFree( copath );
        }
    }
#else
    (void)crash_handling;
#endif

    _setmode( _fileno( stdin ), _O_BINARY ); /* Needed for pipes */

    /* (before the language: it is one of the settings) */
    DWORD carry_error;
    wchar_t kept[MAX_PATH];
    CarryOverSettings(&carry_error, kept);
    if (kept[0] != L'\0')
    {
        /* (in Windows' own words) */
        wchar_t *message = NULL;
        FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS
                       | FORMAT_MESSAGE_MAX_WIDTH_MASK /* no line breaks */,
                       NULL, carry_error, 0, (wchar_t *)&message, 0, NULL);
        char *heading = message != NULL ? FromWide(message) : NULL;
        char *folder = FromWide(kept);
        RedesignMessageBoxUtf8("VLC Redesign", heading != NULL ? heading : "", folder != NULL ? folder : "",
                               _("Close"), NULL);
        free(folder);
        free(heading);
        LocalFree(message);
    }

    /* */
    if (!lang)
        lang = ProfileLanguage();

    if (lang && wcsncmp( lang, L"auto", 4 ) )
    {
        /* (a name longer than five letters was cut: sr@latin, zh_TW.UTF-8) */
        char tmp[5 + 32];
        snprintf(tmp, sizeof(tmp), "LANG=%ls", lang);
        putenv(tmp);
    }
    free(lang);

    /* Initialize libvlc */
    libvlc_instance_t *vlc;
    vlc = libvlc_new (argc, (const char **)argv);
    if (vlc != NULL)
    {
        HANDLE sem = CreateSemaphore(NULL, 0, 1, NULL);

        libvlc_SetExitHandler(vlc->p_libvlc_int, vlc_kill, &sem);
        libvlc_set_app_id (vlc, "org.VideoLAN.VLC", PACKAGE_VERSION,
                           PACKAGE_NAME);
        libvlc_set_user_agent (vlc, "VLC media player", "VLC/"PACKAGE_VERSION);
        libvlc_InternalAddIntf (vlc->p_libvlc_int, NULL);
        libvlc_InternalPlay (vlc->p_libvlc_int);

        WaitForSingleObject(sem, INFINITE);
        CloseHandle(sem);

        libvlc_release (vlc);
    }
    else
        /* drawn as the dialogs of the interface, which could not start */
        RedesignMessageBoxUtf8("VLC Redesign",
                               _("VLC Redesign could not start"),
                               _("Either the command line options were invalid or no plugins were found."),
                               _("Close"), NULL);


#ifdef HAVE_BREAKPAD
    ReleaseCrashHandler( eh );
#endif
    for (int i = 0; i < argc; i++)
        free (argv[i]);

    (void)hInstance; (void)hPrevInstance; (void)lpCmdLine; (void)nCmdShow;
    return 0;
}
