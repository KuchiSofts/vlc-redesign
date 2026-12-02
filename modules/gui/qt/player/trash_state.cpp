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

#include "trash_state.hpp"

#include "maininterface/mainctx.hpp"
#include "medialibrary/medialib.hpp"
#include "medialibrary/mlhelper.hpp"
#include "playlist/playlist_controller.hpp"
#include "util/file_trash.hpp"

#include <QFile>
#include <QFileInfo>

#include <vlc_media_library.h>

namespace
{
// a try every quarter of a second, for ten seconds
constexpr int retryInterval = 250;
constexpr int maxTries = 40;
}

TrashState::TrashState(QObject *parent)
    : QObject(parent)
{
    m_retry.setInterval(retryInterval);
    connect(&m_retry, &QTimer::timeout, this, &TrashState::attempt);
}

MainCtx *TrashState::ctx() const
{
    return m_ctx;
}

void TrashState::setCtx(MainCtx *ctx)
{
    if (m_ctx == ctx)
        return;
    m_ctx = ctx;
    emit ctxChanged();
    refresh();
}

void TrashState::setUrl(const QUrl &url)
{
    if (m_url == url)
        return;
    m_url = url;
    emit urlChanged();
    refresh();
}

void TrashState::refresh()
{
    const bool available = m_ctx && m_url.isLocalFile() && FileTrash::isDeletable(m_url.toLocalFile());
    // (the error of the file before stays until another file plays)
    if (available == m_available)
        return;
    m_available = available;
    emit stateChanged();
}

bool TrashState::canTrash() const
{
    return m_url.isLocalFile() && FileTrash::hasTrash(m_url.toLocalFile());
}

void TrashState::remove(bool toTrash)
{
    if (!m_ctx || m_busy || !m_url.isLocalFile())
        return;
    const QString path = m_url.toLocalFile();
    if (!FileTrash::isDeletable(path))
        return;

    m_path = path;
    m_folder = getParentURLFromURL(m_url.toString(QUrl::FullyEncoded));
    m_toTrash = toTrash;
    m_tries = 0;
    m_busy = true;
    m_error.clear();
    emit stateChanged();

    // the next item plays (or nothing, the last one deleted), and the file
    // leaves the queue
    vlc::playlist::PlaylistController *playlist = m_ctx->getIntf()->p_mainPlaylistController;
    if (playlist)
    {
        const vlc::playlist::PlaylistItem current = playlist->getCurrentItem();
        const int index = playlist->currentIndex();
        if (playlist->count() > 1 && playlist->hasNext())
            playlist->next();
        else
            playlist->stop();
        if (current)
            playlist->remove({ current }, index);
    }
    attempt();
    if (m_busy)
        m_retry.start();
}

void TrashState::attempt()
{
    ++m_tries;
    const bool removed = m_toTrash ? QFile::moveToTrash(m_path) : QFile::remove(m_path);
    if (removed || !QFileInfo::exists(m_path))
    {
        finish(true);
        return;
    }
    // (still open: the player closes it)
    if (m_tries >= maxTries)
        finish(false);
}

void TrashState::finish(bool removed)
{
    m_retry.stop();
    m_busy = false;
    if (removed)
    {
        // the library sees it go
        if (m_ctx && m_ctx->getMediaLibrary() && m_folder.isValid())
            m_ctx->getMediaLibrary()->runOnMLThread(this, [folder = m_folder.toString(QUrl::FullyEncoded)](vlc_medialibrary_t *ml) {
                vlc_ml_reload_folder(ml, qtu(folder));
            });
    }
    else
        m_error = tr("The file could not be deleted.");
    m_path.clear();
    emit stateChanged();
    refresh();
}
