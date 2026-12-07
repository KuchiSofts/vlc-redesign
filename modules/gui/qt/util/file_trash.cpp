/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include "file_trash.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#include <cwchar>
#include <string>
#endif

namespace FileTrash
{
#ifdef _WIN32
namespace
{
// The path as the system's own calls take one of any length
std::wstring nativePath(const QString &localPath)
{
    const QString native = QDir::toNativeSeparators(QFileInfo(localPath).absoluteFilePath());
    if (native.length() < MAX_PATH - 12 || native.startsWith(QLatin1String("\\\\?\\")))
        return native.toStdWString();
    if (native.startsWith(QLatin1String("\\\\")))
        return QString(QStringLiteral("\\\\?\\UNC\\") + native.mid(2)).toStdWString();
    return QString(QStringLiteral("\\\\?\\") + native).toStdWString();
}

bool registryNumber(HKEY root, const wchar_t *key, const wchar_t *name, DWORD &value)
{
    DWORD size = sizeof(value);
    return RegGetValueW(root, key, name, RRF_RT_REG_DWORD, nullptr, &value, &size) == ERROR_SUCCESS;
}
}
#endif

bool hasTrash(const QString &localPath)
{
#ifdef _WIN32
    const std::wstring path = nativePath(localPath);
    wchar_t root[MAX_PATH + 1];
    if (!GetVolumePathNameW(path.c_str(), root, MAX_PATH + 1))
        return false;
    if (GetDriveTypeW(root) == DRIVE_REMOTE)
        return false;

    // The Recycle Bin as the user set it. "Don't move files to the Recycle
    // Bin" (for every drive by a policy, or for this one), or a bin smaller
    // than the file: Windows deletes such a file for good.
    DWORD number = 0;
    static const wchar_t policy[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Policies\\Explorer";
    // (the policy is the user's or the computer's)
    for (const HKEY hive : { HKEY_CURRENT_USER, HKEY_LOCAL_MACHINE })
        if (registryNumber(hive, policy, L"NoRecycleFiles", number) && number != 0)
            return false;
    wchar_t volume[64];
    if (GetVolumeNameForVolumeMountPointW(root, volume, 64))
    {
        // "\\?\Volume{...}\": the drive's settings are kept under its {...}
        const std::wstring name(volume);
        const size_t open = name.find(L'{');
        const size_t close = name.find(L'}');
        if (open != std::wstring::npos && close != std::wstring::npos && close > open)
        {
            const std::wstring key = L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\BitBucket\\Volume\\"
                                     + name.substr(open, close - open + 1);
            if (registryNumber(HKEY_CURRENT_USER, key.c_str(), L"NukeOnDelete", number) && number != 0)
                return false;
            // (in megabytes)
            if (registryNumber(HKEY_CURRENT_USER, key.c_str(), L"MaxCapacity", number)
                && QFileInfo(localPath).size() > qint64(number) * 1024 * 1024)
                return false;
        }
    }

    SHQUERYRBINFO info = {};
    info.cbSize = sizeof(info);
    // (the shell takes a drive's root without the long path's prefix)
    const wchar_t *const shellRoot = wcsncmp(root, L"\\\\?\\", 4) == 0 ? root + 4 : root;
    return SUCCEEDED(SHQueryRecycleBinW(shellRoot, &info));
#else
    Q_UNUSED(localPath);
    // In a Flatpak the program sees its own data folder and the folders it
    // was given, each a place of its own: a file moved "to the Trash" lands
    // in a hidden folder beside it (.Trash-<user>), which the desktop's
    // Trash neither shows nor empties. No Trash there, said as it is.
    static const bool sandboxed = QFile::exists(QStringLiteral("/.flatpak-info"));
    return !sandboxed;
#endif
}

Removal removalNow(const QString &localPath)
{
#ifdef _WIN32
    // (opened as a removal opens it, with every kind of sharing: "in use"
    // while a program has the file open without sharing its removal; any
    // other refusal is the system's own, and waiting changes nothing)
    const HANDLE file = CreateFileW(nativePath(localPath).c_str(), DELETE,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                    FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (file == INVALID_HANDLE_VALUE)
    {
        const DWORD error = GetLastError();
        return error == ERROR_SHARING_VIOLATION || error == ERROR_LOCK_VIOLATION ? Removal::Held : Removal::Refused;
    }
    CloseHandle(file);
    return Removal::Free;
#else
    Q_UNUSED(localPath);
    return Removal::Free;
#endif
}

bool isDeletable(const QString &localPath)
{
    if (localPath.isEmpty())
        return false;
    const QFileInfo file(localPath);
    if (!file.isFile() || !(QFile::permissions(localPath) & QFileDevice::WriteUser))
        return false;
#ifdef _WIN32
    // (Windows marks known folders read-only, Videos, Music, Downloads...,
    // and ignores it for what they hold: the file's own flag only)
    return true;
#else
    const QString folder = file.absolutePath();
    return !folder.isEmpty() && (QFile::permissions(folder) & QFileDevice::WriteUser);
#endif
}
}
