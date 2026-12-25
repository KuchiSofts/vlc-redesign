/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
#ifndef VLC_REDESIGN_UPDATE_RIGHTS_H
#define VLC_REDESIGN_UPDATE_RIGHTS_H

/* Which update a copy on Windows may take, by the rights of the run and the
 * place of the copy. The interface (redesign_updater.cpp) and the update
 * helper (extras/juxtopposed/updater/vlc-redesign-update.c) both ask here:
 * they must agree, or the interface prepares an update, the user answers
 * Windows' question for it, and the helper refuses it.
 * C and C++. wtsapi32.dll is loaded here, from System32: the build links
 * nothing more. */

#ifdef _WIN32
# include <wchar.h>
# include <windows.h>

/* The account of this run is not the one signed in to the session it runs in
 * (it was named at Windows' question, or to "run as"). Not known (a service's
 * session, a name Windows can't look up): no. */
static inline BOOL vlc_redesign_other_account(HANDLE token)
{
    /* (WTSQuerySessionInformationW, its WTS_INFO_CLASS as the number it is:
     * WTSUserName 5, WTSDomainName 7; this server, this session) */
    typedef BOOL (WINAPI *query_fn)(HANDLE, DWORD, int, LPWSTR *, DWORD *);
    typedef void (WINAPI *free_fn)(PVOID);
    typedef void (*any_fn)(void);
    HMODULE dll = LoadLibraryExW(L"wtsapi32.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    query_fn query = dll ? (query_fn)(any_fn)GetProcAddress(dll, "WTSQuerySessionInformationW") : NULL;
    free_fn release = dll ? (free_fn)(any_fn)GetProcAddress(dll, "WTSFreeMemory") : NULL;
    wchar_t *user = NULL, *domain = NULL;
    DWORD bytes = 0;
    BOOL other = FALSE;
    if (query && release && query(NULL, (DWORD)-1, 5, &user, &bytes) && user && *user
        && query(NULL, (DWORD)-1, 7, &domain, &bytes) && domain
        && wcslen(domain) + wcslen(user) + 2 <= 600) {
        union {
            TOKEN_USER user;
            unsigned char room[sizeof(TOKEN_USER) + SECURITY_MAX_SID_SIZE];
        } mine;
        unsigned char signed_in[SECURITY_MAX_SID_SIZE];
        wchar_t account[600], found[256];
        DWORD sid_size = sizeof(signed_in), found_size = 256, size = 0;
        SID_NAME_USE use;
        wcscpy(account, domain);
        wcscat(account, L"\\");
        wcscat(account, user);
        /* (the same person too when the name is looked up as a SID this
         * run holds as a group, not as its user: Windows may do so for a
         * Microsoft account) */
        BOOL held = FALSE;
        if (LookupAccountNameW(NULL, account, signed_in, &sid_size, found, &found_size, &use)
            && GetTokenInformation(token, TokenUser, &mine, sizeof(mine), &size))
            other = !EqualSid(signed_in, mine.user.User.Sid)
                    && !(CheckTokenMembership(NULL, signed_in, &held) && held);
    }
    if (release && user)
        release(user);
    if (release && domain)
        release(domain);
    return other;
}

/* The rights of this run were asked for: Windows' question (the consent
 * prompt), or the name and password of another account. Not a session whose
 * every program has them: Windows without the question, the built-in
 * Administrator signed in. */
static inline BOOL vlc_redesign_asked_rights(void)
{
    HANDLE token;
    TOKEN_ELEVATION_TYPE type = TokenElevationTypeDefault;
    TOKEN_ELEVATION elevation = { 0 };
    DWORD size = 0;
    BOOL asked = FALSE;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
        return FALSE;
    if (!GetTokenInformation(token, TokenElevationType, &type, sizeof(type), &size))
        type = TokenElevationTypeDefault;
    if (type == TokenElevationTypeFull)
        asked = TRUE;
    /* (an administrator with one token only: asked for when it is not the
     * person at this session) */
    else if (type == TokenElevationTypeDefault
             && GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &size)
             && elevation.TokenIsElevated)
        asked = vlc_redesign_other_account(token);
    CloseHandle(token);
    return asked;
}

/* The user of this run is an administrator without the rights of one for
 * now: Windows' question for them is one the user answers alone ("Yes").
 * Any other account is asked for an administrator's name and password. */
static inline BOOL vlc_redesign_rights_one_click(void)
{
    HANDLE token;
    TOKEN_ELEVATION_TYPE type = TokenElevationTypeDefault;
    DWORD size = 0;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
        return FALSE;
    if (!GetTokenInformation(token, TokenElevationType, &type, sizeof(type), &size))
        type = TokenElevationTypeDefault;
    CloseHandle(token);
    return type == TokenElevationTypeLimited;
}

/* Under Program Files, which only administrators write: where Setup installs
 * for everyone unless it is given another folder (one elsewhere may be open
 * to every user of the PC, whatever the registry says of it). The folder as
 * Windows names it, with no \ at its end. */
static inline BOOL vlc_redesign_under_program_files(const wchar_t *folder)
{
    static const wchar_t *const names[] = { L"ProgramFilesDir", L"ProgramW6432Dir", L"ProgramFilesDir (x86)" };
    for (int i = 0; i < 3; ++i) {
        wchar_t root[MAX_PATH] = L"";
        DWORD size = sizeof(root) - sizeof(wchar_t);
        size_t n;
        if (RegGetValueW(HKEY_LOCAL_MACHINE, L"Software\\Microsoft\\Windows\\CurrentVersion", names[i],
                         RRF_RT_REG_SZ, NULL, root, &size) != ERROR_SUCCESS)
            continue;
        n = wcslen(root);
        while (n && root[n - 1] == L'\\')
            root[--n] = 0;
        if (n > 2 && !_wcsnicmp(folder, root, n) && folder[n] == L'\\' && folder[n + 1])
            return TRUE;
    }
    return FALSE;
}

/* A folder named whole (X:\...) on a disk of this PC: never a share, which
 * would be asked for it in the name of the account that takes the update in. */
static inline BOOL vlc_redesign_local_path(const wchar_t *path)
{
    wchar_t drive[4];
    const size_t length = wcslen(path);
    if (length < 4 || length >= MAX_PATH || path[1] != L':' || path[2] != L'\\' || wcschr(path, L'/')
        || !((path[0] >= L'A' && path[0] <= L'Z') || (path[0] >= L'a' && path[0] <= L'z')))
        return FALSE;
    wmemcpy(drive, path, 3);
    drive[3] = 0;
    return GetDriveTypeW(drive) == DRIVE_FIXED;
}

/* Such a folder with no link on the way to it, as far as it exists: a link
 * may lead to a share. The interface's rule, looked at by path. The helper,
 * which may have an administrator's rights, asks nothing by path: it opens
 * each name as itself (open_name of vlc-redesign-update.c), which refuses
 * the same folders, and a link put there after this look too. */
static inline BOOL vlc_redesign_local_folder(const wchar_t *path)
{
    wchar_t part[MAX_PATH];
    const size_t length = wcslen(path);
    if (!vlc_redesign_local_path(path))
        return FALSE;
    for (size_t i = 3; i <= length; ++i) {
        DWORD attributes;
        if (path[i] && path[i] != L'\\')
            continue;
        wmemcpy(part, path, i);
        part[i] = 0;
        attributes = GetFileAttributesW(part);
        /* (not made yet: nothing more of it to look at) */
        if (attributes == INVALID_FILE_ATTRIBUTES)
            return GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND;
        if (!(attributes & FILE_ATTRIBUTE_DIRECTORY) || (attributes & FILE_ATTRIBUTE_REPARSE_POINT))
            return FALSE;
    }
    return TRUE;
}

#endif /* _WIN32 */
#endif
