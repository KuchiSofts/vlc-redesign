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
// Whether the file's drive has a Recycle Bin. A network share has none, and
// Windows would then delete the file for good without a word, so it is asked
// first. Elsewhere QFile::moveToTrash fails by itself when there is no trash.
bool hasTrash(const QString &localPath);

// Whether the file can be deleted: it and its folder are writable
bool isDeletable(const QString &localPath);
}
