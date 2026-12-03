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
#include <QUrl>

class MainCtx;
Q_MOC_INCLUDE("maininterface/mainctx.hpp")

// The play bar's Delete file button (TrashButton.qml, discussion #288). ask()
// takes the file playing and its item of the queue, asks (the file named),
// then the next item plays (when that file still does), the item leaves the
// queue and the file goes to the Recycle Bin (the Trash on macOS and Linux);
// a drive without one deletes it for good only after a second yes. The move
// is tried again for a few seconds while the player still has the file open
// (Windows), by a job that outlives the button (it goes with the player view).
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

    Q_INVOKABLE void ask();
    Q_INVOKABLE void refresh();

    // the job's end: its file, an error or none
    void jobFinished(const QString &path, const QString &error);

signals:
    void ctxChanged();
    void urlChanged();
    void stateChanged();

private:
    QPointer<MainCtx> m_ctx;
    QUrl m_url;
    bool m_available = false;
    bool m_busy = false;
    QString m_error;
};
