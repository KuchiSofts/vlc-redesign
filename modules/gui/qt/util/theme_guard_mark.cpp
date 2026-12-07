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

#include "theme_guard_mark.hpp"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QStringList>

#ifdef _WIN32
#include <windows.h>
#include <string>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace
{
QString markPrefix() { return QStringLiteral("theme-guard-"); }
QString markSuffix() { return QStringLiteral(".mark"); }

#ifdef _WIN32
std::wstring nativeName(const QString &path)
{
    return QDir::toNativeSeparators(path).toStdWString();
}
#endif
}

int ThemeGuardMark::takeBadEnds(const QString &folder)
{
    int bad = 0;
    const QDir dir(folder);
    const QString pattern = markPrefix() + QLatin1Char('*') + markSuffix();
    const QStringList names = dir.entryList(QStringList(pattern), QDir::Files | QDir::Hidden | QDir::System);
    // (one for each VLC that runs or ended badly: never many. A folder
    // someone filled is not read to its end.)
    int looked = 0;
    for (const QString &name : names)
    {
        if (++looked > 64)
            break;
        const QString path = dir.filePath(name);
#ifdef _WIN32
        // Opened to be removed, its reading alone shared: refused while its
        // VLC holds it (which shares no removal), and while another VLC that
        // starts now looks at it. It goes as it is closed.
        const HANDLE file = CreateFileW(nativeName(path).c_str(), GENERIC_READ | DELETE, FILE_SHARE_READ, nullptr,
                                        OPEN_EXISTING, FILE_FLAG_DELETE_ON_CLOSE, nullptr);
        if (file == INVALID_HANDLE_VALUE)
            continue;
        char state = 0;
        DWORD count = 0;
        if (ReadFile(file, &state, 1, &count, nullptr) && count == 1 && state == '1')
            ++bad;
        CloseHandle(file);
#else
        const QByteArray native = QFile::encodeName(path);
        const int file = open(native.constData(), O_RDWR | O_CLOEXEC | O_NOFOLLOW);
        if (file < 0)
            continue;
        // (its VLC keeps this lock for as long as it runs)
        if (flock(file, LOCK_EX | LOCK_NB) == 0)
        {
            char state = 0;
            if (pread(file, &state, 1, 0) == 1 && state == '1')
                ++bad;
            // (another VLC that starts now may have it open already and gets
            // the lock next: it reads that this one was counted)
            const ssize_t wrote = pwrite(file, "0", 1, 0);
            Q_UNUSED(wrote);
            unlink(native.constData());
        }
        close(file);
#endif
    }
    return bad;
}

ThemeGuardMark::ThemeGuardMark(const QString &folder)
{
    QDir().mkpath(folder);
    // (its own name: the process and the moment)
    const QString name = markPrefix() + QString::number(QCoreApplication::applicationPid()) + QLatin1Char('-')
                         + QString::number(QDateTime::currentMSecsSinceEpoch(), 36) + markSuffix();
    m_path = QDir(folder).filePath(name);
#ifdef _WIN32
    // (its reading is shared; neither its writing nor its removal: that is
    // how a VLC that starts tells this one still runs)
    const HANDLE file = CreateFileW(nativeName(m_path).c_str(), GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ,
                                    nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file != INVALID_HANDLE_VALUE)
        m_file = file;
#else
    const QByteArray native = QFile::encodeName(m_path);
    // (a VLC that starts at this very moment can take the file for one left
    // behind, between its making and its lock, and remove it: made again)
    for (int tries = 0; tries < 3 && m_file < 0; ++tries)
    {
        const int file = open(native.constData(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW, 0600);
        if (file < 0)
            break;
        struct stat info;
        if (flock(file, LOCK_EX | LOCK_NB) == 0 && fstat(file, &info) == 0 && info.st_nlink > 0)
            m_file = file;
        else
            close(file);
    }
    // (a folder that takes no lock: no mark, rather than one every start
    // would count)
    if (m_file < 0)
        unlink(native.constData());
#endif
}

ThemeGuardMark::~ThemeGuardMark()
{
    // (down first: a VLC that starts now and reads it before it is gone
    // counts nothing)
    set(false);
#ifdef _WIN32
    if (m_file)
    {
        CloseHandle(static_cast<HANDLE>(m_file));
        DeleteFileW(nativeName(m_path).c_str());
    }
#else
    if (m_file >= 0)
    {
        unlink(QFile::encodeName(m_path).constData());
        close(m_file);
    }
#endif
}

void ThemeGuardMark::set(bool up)
{
    const char state = up ? '1' : '0';
#ifdef _WIN32
    if (!m_file)
        return;
    // (at the file's start, wherever the last write ended)
    OVERLAPPED start = {};
    DWORD count = 0;
    WriteFile(static_cast<HANDLE>(m_file), &state, 1, &count, &start);
#else
    if (m_file < 0)
        return;
    const ssize_t wrote = pwrite(m_file, &state, 1, 0);
    Q_UNUSED(wrote);
#endif
}
