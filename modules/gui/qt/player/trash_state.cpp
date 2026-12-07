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

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMessageBox>
#include <QThreadPool>
#include <QTimer>

#include <utility>

#include <vlc_media_library.h>

namespace
{
// a try every quarter of a second, for ten seconds
constexpr int retryInterval = 250;
constexpr int maxTries = 40;
// (Windows) tries refused with nothing holding the file, before it is taken
// as a file the Recycle Bin does not take
constexpr int refusedTries = 3;
// (Windows) tries with a program holding the file, before the next item
// plays: a second for it to let go
constexpr int heldTries = 4;

#ifdef _WIN32
constexpr bool windows = true;
#else
constexpr bool windows = false;
#endif

// A file's facts and its removal are read off the interface's thread (a file
// on a share that stopped answering would hold the window for its timeout);
// the answer comes back on the interface's thread.
template <typename Work, typename Done>
void offThread(Work work, Done done)
{
    QThreadPool::globalInstance()->start([work = std::move(work), done = std::move(done)]() {
        const auto result = work();
        if (QCoreApplication *const app = QCoreApplication::instance())
            QMetaObject::invokeMethod(app, [done, result]() { done(result); }, Qt::QueuedConnection);
    });
}

// The question, with the file's whole path under it: two files of one name
// in two folders read alike by their name, and a long name loses its end in
// a title. Return and Escape give Cancel.
bool askDelete(DialogsProvider *dialogs, const QString &question, const QString &path)
{
    RedesignMessage message;
    message.title = QFileInfo(path).fileName();
    message.heading = question;
    // (as it is, no break characters put in: the question is asked from the
    // player's own button, in VLC's dialog, which wraps a long path anywhere)
    message.text = QDir::toNativeSeparators(path);
    message.acceptText = TrashState::tr("Delete");
    message.cancelText = TrashState::tr("Cancel");
    message.defaultAccept = false;
    return dialogs->execRedesignMessage(message) == RedesignMessage::Accepted;
}

bool sameFile(const QUrl &url, const QString &path)
{
    return url.isLocalFile() && !url.hasFragment() && !url.hasQuery()
           && QDir::cleanPath(url.toLocalFile()).compare(QDir::cleanPath(path),
                                                         windows ? Qt::CaseInsensitive : Qt::CaseSensitive) == 0;
}

// The removal of one file, once asked: it lives on with MainCtx (the button
// goes with the player view as the last file stops). The file is tried as it
// is first, the queue untouched: a file in use can be moved everywhere but
// where a program opened it for itself alone (Windows). Then the next item
// plays, the player lets the file go and the move is tried again for a few
// seconds. The item leaves the queue only once its file went: a question
// refused, or a file the system will not remove, leaves the queue as it
// was.
class TrashJob : public QObject
{
public:
    TrashJob(MainCtx *ctx, const QString &path, bool toTrash, const PlaylistItem &item, TrashState *state)
        : QObject(ctx)
        , m_ctx(ctx)
        , m_path(path)
        , m_name(QFileInfo(path).fileName())
        , m_folder(getParentURLFromURL(QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded)))
        , m_item(item)
        , m_toTrash(toTrash)
        , m_state(state)
    {
        m_timer.setInterval(retryInterval);
        m_timer.setSingleShot(true);
        connect(&m_timer, &QTimer::timeout, this, &TrashJob::attempt);
    }

    void start()
    {
        m_tries = 0;
        m_refused = 0;
        attempt();
    }

private:
    struct Try
    {
        // the file is no longer there
        bool gone = false;
        // it is: what stands in the way
        FileTrash::Removal state = FileTrash::Removal::Free;
    };
    enum Outcome
    {
        Removed,
        NoTrash, // not a file the Recycle Bin (the Trash) takes
        Failed,
    };

    void attempt()
    {
        ++m_tries;
        QPointer<TrashJob> self(this);
        offThread([path = m_path, toTrash = m_toTrash]() {
            Try result;
            const bool removed = toTrash ? QFile::moveToTrash(path) : QFile::remove(path);
            // (not found, in a folder that still answers: a share that went
            // away finds nothing either, and its file is still there)
            result.gone = removed || (!QFileInfo::exists(path) && QFileInfo(path).dir().exists());
            if (!result.gone)
                result.state = FileTrash::removalNow(path);
            return result;
        }, [self](const Try &result) {
            if (self)
                self->attempted(result);
        });
    }

    void attempted(const Try &result)
    {
        if (result.gone)
        {
            finish(Removed);
            return;
        }
        // (only Windows keeps a file from being moved while a program has it
        // open: elsewhere a move that fails will not do better later)
        if (!windows)
        {
            finish(m_toTrash ? NoTrash : Failed);
            return;
        }
        if (result.state == FileTrash::Removal::Refused)
        {
            // the system will not have it removed (no right to, a share that
            // is gone): no later try does better, the queue stays as it was
            finish(Failed);
            return;
        }
        if (result.state == FileTrash::Removal::Free)
        {
            // nothing holds it: Windows refused the move itself (the drive's
            // Recycle Bin is off, gone, or smaller than the file; Qt stops a
            // move that would delete the file instead)
            if (++m_refused >= refusedTries)
            {
                finish(m_toTrash ? NoTrash : Failed);
                return;
            }
        }
        else
        {
            // a program has it open for itself alone (VLC's own reading lets
            // a file be moved; a decoder of the system may not): after a
            // second the next item plays, should it be the one holding it
            m_refused = 0;
            if (++m_held >= heldTries)
                moveOn();
        }
        if (m_tries >= maxTries)
            finish(Failed);
        else
            m_timer.start();
    }

    // The next item plays when this one still does (else nothing changes);
    // once
    void moveOn()
    {
        if (m_moved || !m_ctx)
            return;
        m_moved = true;
        vlc::playlist::PlaylistController *const playlist = m_ctx->getIntf()->p_mainPlaylistController;
        if (!playlist || !m_item)
            return;
        const PlaylistItem current = playlist->getCurrentItem();
        if (current && current.raw() == m_item.raw())
        {
            if (playlist->count() > 1 && playlist->hasNext())
                playlist->next();
            else
                playlist->stop();
        }
    }

    // The file went: its item leaves the queue
    void leaveQueue()
    {
        moveOn();
        if (!m_ctx)
            return;
        vlc::playlist::PlaylistController *const playlist = m_ctx->getIntf()->p_mainPlaylistController;
        if (playlist && m_item)
            playlist->remove({ m_item }, -1);
    }

    void finish(Outcome outcome)
    {
        m_timer.stop();
        DialogsProvider *dialogs = DialogsProvider::getInstance();
        if (outcome == Removed)
        {
            leaveQueue();
            // the library sees it go
            if (m_ctx && m_ctx->getMediaLibrary() && m_folder.isValid())
                m_ctx->getMediaLibrary()->runOnMLThread(m_ctx.data(), [folder = m_folder.toString(QUrl::FullyEncoded)](vlc_medialibrary_t *ml) {
                    vlc_ml_reload_folder(ml, qtu(folder));
                });
            report(QString());
        }
        else if (outcome == NoTrash)
        {
            // for good, only with a second yes (a file another program holds
            // is not that case)
            const QString text = windows ? TrashState::tr("This file can't be moved to the Recycle Bin. Delete it permanently?")
                                         : TrashState::tr("This file can't be moved to the Trash. Delete it permanently?");
            QPointer<TrashJob> self(this);
            const bool yes = dialogs && askDelete(dialogs, text, m_path);
            // (the interface closed while the question was open)
            if (!self)
                return;
            if (yes)
            {
                m_toTrash = false;
                start();
                return;
            }
            report(QString());
        }
        else
        {
            const QString error = TrashState::tr("The file could not be deleted.");
            if (dialogs)
            {
                QPointer<TrashJob> self(this);
                dialogs->messageDialog(error, m_name, QMessageBox::Ok, QMessageBox::Ok, QMessageBox::Warning);
                if (!self)
                    return;
            }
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
    const PlaylistItem m_item;
    bool m_toTrash;
    QPointer<TrashState> m_state;
    QTimer m_timer;
    int m_tries = 0;
    int m_refused = 0;
    bool m_moved = false;
    int m_held = 0;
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
    // An entry played from inside an archive ("file:///films.rar#!/one.mkv")
    // is not a file of its own: the address's path is the whole archive's.
    const bool local = m_ctx && m_url.isLocalFile() && !m_url.hasFragment() && !m_url.hasQuery();
    const QString path = local ? m_url.toLocalFile() : QString();
    const quint64 check = ++m_check;
    if (path != m_path)
    {
        // (not known yet for the new file)
        m_path = path;
        m_trash = false;
        if (m_available)
        {
            m_available = false;
            emit stateChanged();
        }
    }
    if (path.isEmpty())
        return;

    struct Facts
    {
        bool deletable = false;
        bool trash = false;
    };
    QPointer<TrashState> self(this);
    offThread([path]() {
        Facts facts;
        facts.deletable = FileTrash::isDeletable(path);
        facts.trash = facts.deletable && FileTrash::hasTrash(path);
        return facts;
    }, [self, check](const Facts &facts) {
        // (another file since: its own answer is on the way)
        if (!self || self->m_check != check)
            return;
        self->m_trash = facts.trash;
        if (self->m_available != facts.deletable)
        {
            self->m_available = facts.deletable;
            emit self->stateChanged();
        }
    });
}

void TrashState::ask()
{
    if (!m_ctx || m_busy || !m_available || m_path.isEmpty())
        return;

    // The file and its item of the queue, taken before the question: the
    // next file may start while it is open, and the question is about this
    // one (named in its title, its whole path under the question)
    const QString path = m_path;
    const bool toTrash = m_trash;
    vlc::playlist::PlaylistController *const playlist = m_ctx->getIntf()->p_mainPlaylistController;
    PlaylistItem item = playlist ? playlist->getCurrentItem() : PlaylistItem();
    // (the queue's current item and the player's file come by separate
    // callbacks: another one, the file only is deleted)
    if (item && !sameFile(item.getUrl(), path))
        item = PlaylistItem();

    DialogsProvider *dialogs = DialogsProvider::getInstance();
    if (!dialogs)
        return;
    const QString text = toTrash ? (windows ? tr("Move this file to the Recycle Bin?") : tr("Move this file to the Trash?"))
                                 : (windows ? tr("This file can't be moved to the Recycle Bin. Delete it permanently?")
                                            : tr("This file can't be moved to the Trash. Delete it permanently?"));
    QPointer<TrashState> self(this);
    QPointer<MainCtx> ctx(m_ctx);
    if (!askDelete(dialogs, text, path))
        return;
    // (the player view may have gone while it was open: the button with it)
    if (!ctx)
        return;

    if (self)
    {
        m_busy = true;
        m_error.clear();
        emit stateChanged();
    }

    auto *job = new TrashJob(ctx, path, toTrash, item, self);
    job->start();
}

void TrashState::jobFinished(const QString &path, const QString &error)
{
    m_busy = false;
    // (said in a message already; kept while that file is the one shown)
    m_error = m_path == path ? error : QString();
    emit stateChanged();
    refresh();
}
