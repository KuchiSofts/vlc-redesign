/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
#ifndef VLC_QT_THEME_GUARD_MARK_HPP
#define VLC_QT_THEME_GUARD_MARK_HPP

#include <QString>

// The mark of one running VLC whose theme's rules were just given to
// elements (MainCtx, the theme guard): a small file of its own in the
// settings' folder, held open for as long as this VLC runs, with one
// character in it: "1" while the rules were just given, "0" otherwise.
//
// Raising and lowering it writes that character: no file is made and nothing
// is flushed, so it is done on the interface's thread, before the rules are
// given. Closed properly, the file goes. A VLC that ends badly (killed,
// crashed, the computer turned off) leaves its file behind, held by nobody:
// the next VLC to start counts it when it reads "1" (takeBadEnds). A copy
// still running holds its file and is not counted: two VLC open at once do
// not take each other for a bad end.
class ThemeGuardMark
{
public:
    // The VLCs that ended badly with their mark up; the marks left behind
    // are removed, those that were down too
    static int takeBadEnds(const QString &folder);

    explicit ThemeGuardMark(const QString &folder);
    ~ThemeGuardMark();
    ThemeGuardMark(const ThemeGuardMark &) = delete;
    ThemeGuardMark &operator=(const ThemeGuardMark &) = delete;

    void set(bool up);

private:
    QString m_path;
#ifdef _WIN32
    void *m_file = nullptr; // (a HANDLE)
#else
    int m_file = -1;
#endif
};

#endif
