/*****************************************************************************
 * profile.h: the portable folder as the profile of VLC Redesign
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2.1 of the License, or
 * (at your option) any later version.
 *****************************************************************************/

#ifndef VLC_REDESIGN_PROFILE_H
#define VLC_REDESIGN_PROFILE_H

/* vlc.exe (bin/winvlc.c) and the core (dirs.c) must pick the same folder */

#include <windows.h>
#include <string.h>
#include <wchar.h>

/* (the AppId of the installer, extras/juxtopposed/installer/vlc-redesign.iss) */
#define VLC_REDESIGN_UNINSTALL_KEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\" \
                                   L"{8F3C2A61-5B7E-4D9A-9C1E-6A2F0B4D7E15}_is1"

/* The folder of the copy installed for all users (HKLM), whose users each
 * keep their own profile in %APPDATA% */
static inline BOOL InstalledForEveryone(const wchar_t *folder)
{
    wchar_t installed[MAX_PATH];
    DWORD installed_size = sizeof(installed);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, VLC_REDESIGN_UNINSTALL_KEY, L"InstallLocation", RRF_RT_REG_SZ,
                     NULL, installed, &installed_size) != ERROR_SUCCESS)
        return FALSE;
    size_t len = wcslen(installed);
    while (len > 3 && installed[len - 1] == L'\\')
        installed[--len] = L'\0';
    return _wcsicmp(installed, folder) == 0;
}

static inline BOOL ProfileFileExists(const wchar_t *profile, const wchar_t *name)
{
    wchar_t path[MAX_PATH];
    const size_t len = wcslen(profile), name_len = wcslen(name);
    if (len + 1 + name_len >= MAX_PATH)
        return FALSE;
    memcpy(path, profile, len * sizeof(*path));
    path[len] = L'\\';
    memcpy(path + len + 1, name, (name_len + 1) * sizeof(*path));
    return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
}

/* Whether <app>\portable is the profile. Not when it has no settings and this
 * copy is installed for everyone: the setup of 0.9.18 left an empty one there,
 * and it hid the settings each user has in %APPDATA% */
static inline BOOL IsPortableProfile(const wchar_t *app, const wchar_t *portable)
{
    const DWORD attributes = GetFileAttributesW(portable);
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY)
        && (ProfileFileExists(portable, L"vlcrc")
         || ProfileFileExists(portable, L"vlc\\vlc-qt-interface.ini")
         || !InstalledForEveryone(app));
}

#endif
