/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
#pragma once

#include <QObject>
#include <QPointer>
#include <QString>
#include <QTimer>
#include <QUrl>

class MainCtx;
Q_MOC_INCLUDE("maininterface/mainctx.hpp")

// The play bar's Delete file button (TrashButton.qml, discussion #288): the
// file playing, stopped (the next item of the queue plays), taken out of the
// queue, then moved to the Recycle Bin (the Trash on macOS and Linux), or
// deleted for good when its drive has none and that was asked for. Windows
// keeps the file open while the player closes it: the move is tried again for
// a few seconds.
class TrashState : public QObject
{
    Q_OBJECT
    Q_PROPERTY(MainCtx *ctx READ ctx WRITE setCtx NOTIFY ctxChanged FINAL)
    Q_PROPERTY(QUrl url READ url WRITE setUrl NOTIFY urlChanged FINAL)
    // a local file that can be deleted
    Q_PROPERTY(bool available READ available NOTIFY stateChanged FINAL)
    Q_PROPERTY(bool busy READ busy NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString error READ error NOTIFY stateChanged FINAL)

public:
    explicit TrashState(QObject *parent = nullptr);

    MainCtx *ctx() const;
    void setCtx(MainCtx *ctx);
    QUrl url() const { return m_url; }
    void setUrl(const QUrl &url);
    bool available() const { return m_available; }
    bool busy() const { return m_busy; }
    QString error() const { return m_error; }

    // whether the file's drive has a Recycle Bin (else it can only be
    // deleted for good)
    Q_INVOKABLE bool canTrash() const;
    Q_INVOKABLE void remove(bool toTrash);
    Q_INVOKABLE void refresh();

signals:
    void ctxChanged();
    void urlChanged();
    void stateChanged();

private:
    void attempt();
    void finish(bool removed);

    QPointer<MainCtx> m_ctx;
    QUrl m_url;
    bool m_available = false;
    bool m_busy = false;
    QString m_error;

    // the file being removed
    QString m_path;
    QUrl m_folder;
    bool m_toTrash = true;
    int m_tries = 0;
    QTimer m_retry;
};
