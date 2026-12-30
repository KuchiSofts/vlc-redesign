/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 or later.
 *****************************************************************************/
#pragma once

#include <QCollator>
#include <QString>
#include <QVector>

#include <algorithm>

namespace LocalFolderOrder {
template <typename Entry>
QVector<int> matchingRows(const QVector<Entry>& entries, const QString& pattern)
{
    QVector<int> rows;
    for (int i = 0; i < entries.size(); ++i)
        if (pattern.isEmpty() || entries[i].name.contains(pattern, Qt::CaseInsensitive))
            rows.push_back(i);
    return rows;
}

template <typename Entry>
void sortRows(QVector<int>& rows, const QVector<Entry>& entries, const QString& criteria,
              Qt::SortOrder sortOrder, const QLocale& locale)
{
    // Folders first, then names the way people read them (2 before 10)
    QCollator collator(locale);
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    const bool byDate = criteria == QLatin1String("date");
    const bool byCreated = criteria == QLatin1String("created");
    const bool bySize = criteria == QLatin1String("size");
    const bool byWatched = criteria == QLatin1String("unwatched");
    const bool descending = sortOrder == Qt::DescendingOrder;
    // (A song is played again and again: played, it is not a media watched. With "Unwatched First", the
    // default, a folder of music listed the songs heard after all the others: an album began at its fourth
    // track, and the song playing was at the end of the list.)
    const auto played = [](const Entry& e) { return !e.isAudio && (e.playCount > 0 || e.progress > 0.); };
    std::sort(rows.begin(), rows.end(), [&](int rowA, int rowB) {
        const Entry& a = entries[rowA];
        const Entry& b = entries[rowB];
        if (a.isFolder != b.isFolder)
            return a.isFolder;
        if (byWatched && played(a) != played(b))
            return descending ? played(a) : played(b);
        // A date the disk does not give goes last in both orders; a folder has no size to compare
        if (byCreated && (a.created == 0) != (b.created == 0))
            return b.created == 0;
        const auto compare = [](qint64 x, qint64 y) { return x < y ? -1 : int(x > y); };
        const int order = byDate ? compare(a.modified, b.modified)
                        : byCreated ? compare(a.created, b.created)
                        : bySize && !a.isFolder ? compare(a.size, b.size)
                        : 0;
        if (order != 0)
            return descending ? order > 0 : order < 0;
        // Equal ones by name, A to Z (the folders too, by size)
        const int names = collator.compare(a.name, b.name);
        const bool byName = !byDate && !byCreated && !bySize && !byWatched;
        return (descending && byName) ? names > 0 : names < 0;
    });
}
}
