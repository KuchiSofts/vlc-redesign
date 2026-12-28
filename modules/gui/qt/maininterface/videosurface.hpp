/*****************************************************************************
 * Copyright (C) 2019 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/
#ifndef VIDEOSURFACE_HPP
#define VIDEOSURFACE_HPP

#include "widgets/native/viewblockingrectangle.hpp"
#include <QThreadPool>

#include <atomic>
#include <memory>

#include <QMutex>
#include <QRunnable>
#include <QPointer>
#include <QElapsedTimer>
#include <QTimer>
#include <QQmlEngine>
#include "qt.hpp"
#include "util/vlchotkeyconverter.hpp"

#include <vlc_threads.h>

extern "C" {
    typedef struct vlc_window vlc_window_t;
}

Q_MOC_INCLUDE( "maininterface/mainctx.hpp")
Q_MOC_INCLUDE( "player/player_controller.hpp")

class MainCtx;
class VideoSurface;
class PlayerController;

class VideoSurfaceProvider : public QObject
{
    Q_OBJECT

    QPointer<VideoSurface> m_videoSurface;

public:
    VideoSurfaceProvider(bool threadedSurfaceUpdates = false, QObject* parent = nullptr);
    virtual ~VideoSurfaceProvider() {}

    void enable(vlc_window_t* voutWindow);
    void disable();
    bool isEnabled();

    void setVideoEmbed(bool embed);
    bool hasVideoEmbed() const;

    QPointer<VideoSurface> videoSurface() { return m_videoSurface; }
    void setVideoSurface(QPointer<VideoSurface> videoSurface) { m_videoSurface = videoSurface; }

    bool supportsThreadedSurfaceUpdates() const { return m_threadedSurfaceUpdates; };

signals:
    void ctxChanged(MainCtx*);
    bool videoEnabledChanged(bool);
    bool hasVideoEmbedChanged(bool);
    void surfacePropertiesChanged(const std::optional<QSizeF>& size,
                                  const std::optional<QPointF>& position,
                                  const std::optional<qreal>& scale);

public slots:
    void onWindowClosed();
    void onMousePressed( int vlcButton );
    void onMouseReleased( int vlcButton );
    void onMouseDoubleClick( int vlcButton );
    void onMouseMoved( float x, float y );
    void onMouseWheeled(int vlcButton);
    void onKeyPressed(int key, Qt::KeyboardModifiers modifiers);
    void onSurfacePropertiesChanged(const std::optional<QSizeF>& size,
                                    const std::optional<QPointF>& position,
                                    const std::optional<qreal>& scale);

protected:
    vlc_window_t* m_voutWindow = nullptr;
    bool m_videoEmbed = false;
    bool m_threadedSurfaceUpdates = false;

    /* VLC Redesign (macOS, issue #282): the size of the video is told to the
     * core from a thread of its own. Told from the main thread, the call
     * waits for the video output's display lock; the OpenGL outputs of macOS
     * (macosx, caopengllayer) hold that lock while they open, and wait there
     * for the main thread (dispatch_sync): each waited for the other, and the
     * interface answered nothing any more. The main thread only notes the
     * newest size; the window is shared with the thread under `call`, which
     * enable() and disable() take (no output is opening at those moments).
     * VLC's own macOS interface tells the size the same way (VLCVoutView.m).
     * Only the size is covered: an aspect ratio, crop or zoom chosen in the
     * few milliseconds an OpenGL output opens still waits on the main
     * thread, as in VLC's own interface. */
    struct SizeTarget
    {
        QMutex call;
        vlc_window_t *window = nullptr;
        std::atomic<quint64> newest { 0 };
        std::atomic<bool> waiting { false };
    };
    std::shared_ptr<SizeTarget> m_sizeTarget;
    QThreadPool m_sizeReports;
    void reportSizeFromItsThread(unsigned width, unsigned height);
};


class VideoSurface : public ViewBlockingRectangle
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(VideoSurfaceProvider* videoSurfaceProvider READ videoSurfaceProvider WRITE setVideoSurfaceProvider NOTIFY videoSurfaceProviderChanged FINAL)
    Q_PROPERTY(Qt::CursorShape cursorShape READ getCursorShape WRITE setCursorShape RESET unsetCursor FINAL)
    // "Double click on the video: Nothing" of the settings: a double click
    // is then a second click
    Q_PROPERTY(bool doubleClickEnabled MEMBER m_doubleClickEnabled NOTIFY doubleClickEnabledChanged FINAL)
    Q_PROPERTY(PlayerController* holdSpeedPlayer READ holdSpeedPlayer WRITE setHoldSpeedPlayer NOTIFY holdSpeedPlayerChanged FINAL)
    // "Move the window by dragging the video" of the settings (discussion
    // #285; off: a drag is the video output's). A drag of the left button
    // asks for the window to be moved (windowDragRequested) and the video
    // output sees none of it; a click still reaches it.
    Q_PROPERTY(bool dragMovesWindow MEMBER m_dragMovesWindow NOTIFY dragMovesWindowChanged FINAL)
    // The actions the settings give to a click, a double click and a middle
    // click on the video (#366, #367): MainCtx, which knows and runs them.
    // Without it, and without an action, the mouse is the video output's
    // as it always was.
    Q_PROPERTY(MainCtx* mouseActions READ mouseActions WRITE setMouseActions NOTIFY mouseActionsChanged FINAL)
    Q_PROPERTY(bool hovered READ hovered NOTIFY hoveredChanged FINAL)

public:
    VideoSurface( QQuickItem* parent = nullptr );
    ~VideoSurface() override;

    VideoSurfaceProvider* videoSurfaceProvider() const { return m_provider; };
    void setVideoSurfaceProvider(VideoSurfaceProvider *newVideoSurfaceProvider);
    PlayerController* holdSpeedPlayer() const;
    void setHoldSpeedPlayer(PlayerController *player);
    MainCtx* mouseActions() const;
    void setMouseActions(MainCtx *ctx);

    // Only call during scene graph synchronization.
    void invalidatePosition() { m_oldRenderPosition = {-1., -1.}; }

    bool hovered() const { return m_hovered; }

protected:
    QSGNode *updatePaintNode(QSGNode *, UpdatePaintNodeData *) override;

    int qtMouseButton2VLC( Qt::MouseButton qtButton );

    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void hoverEnterEvent(QHoverEvent *event) override;
    void hoverMoveEvent(QHoverEvent *event) override;
    void hoverLeaveEvent(QHoverEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void mouseUngrabEvent() override;
    void keyPressEvent(QKeyEvent *event) override;
#if QT_CONFIG(wheelevent)
    void wheelEvent(QWheelEvent *event) override;
#endif

    Qt::CursorShape getCursorShape() const;
    void setCursorShape(Qt::CursorShape);

    void itemChange(QQuickItem::ItemChange change, const QQuickItem::ItemChangeData &value) override;
signals:
    void surfacePropertiesChanged(const std::optional<QSizeF>& size,
                                  const std::optional<QPointF>& position,
                                  const std::optional<qreal>& scale);

    void mousePressed( int vlcButton );
    void mouseReleased( int vlcButton );
    void mouseDblClicked( int vlcButton );
    void mouseMoved( float x, float y );
    void keyPressed(int key, Qt::KeyboardModifiers modifier);
    void hoveredChanged(bool);

    void videoSurfaceProviderChanged();
    void doubleClickEnabledChanged();
    void holdSpeedPlayerChanged();
    void dragMovesWindowChanged();
    void mouseActionsChanged();
    void windowDragRequested();

protected slots:
    void synchronize();

private:
    void cancelMouseHold();
    enum class MouseHold { Idle, Pending, Active, Cancelled };
    MouseHold m_mouseHold = MouseHold::Idle;
    bool m_dragMovesWindow = false;
    QPointF m_leftPressPosition;
    QTimer m_mouseHoldTimer;
    QPointer<PlayerController> m_holdSpeedPlayer;
    QMetaObject::Connection m_holdWindowConnection;
    bool m_doubleClickEnabled = true;
    QPointer<MainCtx> m_mouseActions;
    // the middle button is held for its action: the video output saw no press
    bool m_middleTaken = false;
    // the second click of a double click was dropped: its release is too
    bool m_secondClickDropped = false;
    // a double click that has an action: it runs at the release
    bool m_doubleClickPending = false;
    // the pointer moved as in a drag since the left button went down
    bool m_leftDragged = false;
    // since the last press of the left button, and whether that press was
    // the second of a double click
    QElapsedTimer m_leftPressClock;
    bool m_leftPressSecond = false;
    bool middleClickHasAction() const;
    // a left click reached the video output: the action of a single click
    void leftClicked();
    bool m_hovered = false;
    QPointF m_oldHoverPos;

    WheelToVLCConverter m_wheelEventConverter;

    QPointer<VideoSurfaceProvider> m_provider;

    QMetaObject::Connection m_synchConnection;

    // These are updated and read from different threads, but during synchronization stage so explicit synchronization
    // such as atomic boolean or locking is not necessary:
    bool m_dprChanged = false; // itemChange() <-> updatePaintNode() (different threads, but GUI thread is blocked)
    bool m_videoEnabledChanged = false; // we need to enforce a full fledged synchronization in this case (also: shown again)

    // These are updated and read from either the item/GUI thread or the render thread:
    QSizeF m_oldRenderSize;
    QPointF m_oldRenderPosition {-1., -1.};

    // m_dpr, m_dprDirty and m_allDirty are updated in render thread when the GUI thread is blocked (updatePaintNode()).
    // m_dprDirty and m_allDirty may be updated in GUI thread when threaded updates is not possible. Since they can
    // not be updated both in render thread and GUI thread concurrently (as GUI thread is blocked during
    // updatePaintNode() call), data synchronization should not be necessary:
    qreal m_dpr = 1.0;
    bool m_dprDirty = false; // causes synchronizing dpr-related properties
    bool m_allDirty = false; // causes synchronizing everything
};

#endif // VIDEOSURFACE_HPP
