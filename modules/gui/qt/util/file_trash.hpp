/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
#pragma once

#include <QString>

namespace FileTrash
{
// Whether the file would go to a Recycle Bin: its drive has one (a network
// share has none), the user did not turn it off, and it is not smaller than
// the file. Windows deletes such a file for good, so it is asked first.
// Elsewhere QFile::moveToTrash fails by itself when there is no trash; in a
// Flatpak there is none the desktop shows.
// (reads the disk and the registry: not on the interface's thread for a file
// that may be on a network)
bool hasTrash(const QString &localPath);

// What stands in the way of the file's removal now (Windows; elsewhere a
// file in use can be removed, and nothing is known before it is tried)
enum class Removal
{
    Free,    // nothing: no program holds it
    Held,    // a program has it open for itself alone: later, perhaps
    Refused, // the system refuses (no right to, a share that is gone): never
};
Removal removalNow(const QString &localPath);

// Whether the file can be deleted: it is writable, and its folder (not on
// Windows, where the folders' read-only mark means something else)
bool isDeletable(const QString &localPath);
}
