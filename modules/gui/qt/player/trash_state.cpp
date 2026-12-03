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

#include "dialogs/dialogs_provider.hpp"
#include "maininterface/mainctx.hpp"
#include "medialibrary/medialib.hpp"
#include "medialibrary/mlhelper.hpp"
#include "playlist/playlist_controller.hpp"
#include "util/file_trash.hpp"

#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QTimer>

#include <vlc_media_library.h>

namespace
{
// a try every quarter of a second, for ten seconds
constexpr int retryInterval = 250;
constexpr int maxTries = 40;

#ifdef _WIN32
constexpr bool windows = true;
#else
constexpr bool windows = false;
#endif

// The removal of one file, once asked: it lives on with MainCtx (the button
// goes with the player view as the last file stops), and tries again while
// the player still has the file open (Windows)
class TrashJob : public QObject
{
public:
    TrashJob(MainCtx *ctx, const QString &path, bool toTrash, TrashState *state)
        : QObject(ctx)
        , m_ctx(ctx)
        , m_path(path)
        , m_name(QFileInfo(path).fileName())
        , m_folder(getParentURLFromURL(QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded)))
        , m_toTrash(toTrash)
        , m_state(state)
    {
        m_timer.setInterval(retryInterval);
        connect(&m_timer, &QTimer::timeout, this, &TrashJob::attempt);
    }

    void start()
    {
        m_tries = 0;
        attempt();
        if (!m_finished)
            m_timer.start();
    }

private:
    void attempt()
    {
        ++m_tries;
        // (its drive has a Recycle Bin: asked before the question)
        const bool removed = m_toTrash ? QFile::moveToTrash(m_path) : QFile::remove(m_path);
        if (removed || !QFileInfo::exists(m_path))
            finish(true);
        // (only Windows keeps a file open while the player closes it: elsewhere
        // a move that fails will not do better later)
        else if (m_tries >= maxTries || !windows)
            finish(false);
    }

    void finish(bool removed)
    {
        m_timer.stop();
        m_finished = true;
        DialogsProvider *dialogs = DialogsProvider::getInstance();
        if (removed)
        {
            // the library sees it go
            if (m_ctx && m_ctx->getMediaLibrary() && m_folder.isValid())
                m_ctx->getMediaLibrary()->runOnMLThread(m_ctx.data(), [folder = m_folder.toString(QUrl::FullyEncoded)](vlc_medialibrary_t *ml) {
                    vlc_ml_reload_folder(ml, qtu(folder));
                });
            report(QString());
        }
        else if (m_toTrash && QFileInfo::exists(m_path) && (!windows || !FileTrash::hasTrash(m_path)))
        {
            // no Recycle Bin for it after all (a drive without a Trash; on
            // Windows, the drive's Recycle Bin gone): for good, only with a
            // second yes (a file another program holds is not that case)
            const QString text = windows ? TrashState::tr("This file can't be moved to the Recycle Bin. Delete it permanently?")
                                         : TrashState::tr("This file can't be moved to the Trash. Delete it permanently?");
            if (dialogs && dialogs->questionDialog(text, m_name, true, TrashState::tr("Delete"), TrashState::tr("Cancel")))
            {
                m_toTrash = false;
                m_finished = false;
                start();
                return;
            }
            report(QString());
        }
        else
        {
            const QString error = TrashState::tr("The file could not be deleted.");
            if (dialogs)
                dialogs->messageDialog(error, m_name, QMessageBox::Ok, QMessageBox::Ok, QMessageBox::Warning);
            report(error);
        }
        deleteLater();
    }

    void report(const QString &error)
    {
        if (m_state)
            m_state->jobFinished(m_path, error);
    }

    QPointer<MainCtx> m_ctx;
    const QString m_path;
    const QString m_name;
    const QUrl m_folder;
    bool m_toTrash;
    QPointer<TrashState> m_state;
    QTimer m_timer;
    int m_tries = 0;
    bool m_finished = false;
};
}

TrashState::TrashState(QObject *parent)
    : QObject(parent)
{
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
    // (the error of the file before goes with it)
    if (!m_busy && !m_error.isEmpty())
    {
        m_error.clear();
        emit stateChanged();
    }
    refresh();
}

void TrashState::refresh()
{
    const bool available = m_ctx && m_url.isLocalFile() && FileTrash::isDeletable(m_url.toLocalFile());
    if (available == m_available)
        return;
    m_available = available;
    emit stateChanged();
}

void TrashState::ask()
{
    if (!m_ctx || m_busy || !m_url.isLocalFile())
        return;

    // The file and its item of the queue, taken before the question: the
    // next file may start while it is open, and the question is about this
    // one (named in its title)
    const QString path = m_url.toLocalFile();
    if (!FileTrash::isDeletable(path))
        return;
    vlc::playlist::PlaylistController *playlist = m_ctx->getIntf()->p_mainPlaylistController;
    PlaylistItem item = playlist ? playlist->getCurrentItem() : PlaylistItem();
    // (the queue's current item and the player's file come by separate
    // callbacks: another one, the file only is deleted)
    if (item && QFileInfo(item.getUrl().toLocalFile()) != QFileInfo(path))
        item = PlaylistItem();
    const bool toTrash = FileTrash::hasTrash(path);

    DialogsProvider *dialogs = DialogsProvider::getInstance();
    if (!dialogs)
        return;
    const QString text = toTrash ? (windows ? tr("Move this file to the Recycle Bin?") : tr("Move this file to the Trash?"))
                                 : (windows ? tr("This file can't be moved to the Recycle Bin. Delete it permanently?")
                                            : tr("This file can't be moved to the Trash. Delete it permanently?"));
    QPointer<TrashState> self(this);
    QPointer<MainCtx> ctx(m_ctx);
    if (!dialogs->questionDialog(text, QFileInfo(path).fileName(), true, tr("Delete"), tr("Cancel")))
        return;
    // (the player view may have gone while it was open: the button with it)
    if (!ctx || !QFileInfo::exists(path))
        return;

    if (self)
    {
        m_busy = true;
        m_error.clear();
        emit stateChanged();
    }

    // the next item plays when this one still does (else nothing changes),
    // and it leaves the queue
    playlist = ctx->getIntf()->p_mainPlaylistController;
    if (playlist && item)
    {
        const PlaylistItem current = playlist->getCurrentItem();
        if (current && current.raw() == item.raw())
        {
            if (playlist->count() > 1 && playlist->hasNext())
                playlist->next();
            else
                playlist->stop();
        }
        playlist->remove({ item }, -1);
    }

    auto *job = new TrashJob(ctx, path, toTrash, self);
    job->start();
}

void TrashState::jobFinished(const QString &path, const QString &error)
{
    m_busy = false;
    // (said in a message already; kept while that file is the one shown)
    m_error = m_url.toLocalFile() == path ? error : QString();
    emit stateChanged();
    refresh();
}
