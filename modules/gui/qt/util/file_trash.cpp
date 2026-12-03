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
#include <string>
#endif

namespace FileTrash
{
bool hasTrash(const QString &localPath)
{
#ifdef _WIN32
    const std::wstring path = QDir::toNativeSeparators(localPath).toStdWString();
    wchar_t root[MAX_PATH + 1];
    if (!GetVolumePathNameW(path.c_str(), root, MAX_PATH + 1))
        return false;
    if (GetDriveTypeW(root) == DRIVE_REMOTE)
        return false;
    SHQUERYRBINFO info = {};
    info.cbSize = sizeof(info);
    return SUCCEEDED(SHQueryRecycleBinW(root, &info));
#else
    Q_UNUSED(localPath);
    return true;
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
