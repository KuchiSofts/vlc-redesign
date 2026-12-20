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
#include "videosurface.hpp"

#include <QSGRectangleNode>
#include <QStyleHints>
#include <QThreadPool>
#include <vlc_window.h>

#include <QQuickRenderControl>

#include "maininterface/mainctx.hpp"
#include "player/player_controller.hpp"

VideoSurfaceProvider::VideoSurfaceProvider(bool threadedSurfaceUpdates, QObject* parent)
    : QObject(parent)
    , m_threadedSurfaceUpdates(threadedSurfaceUpdates)
    , m_sizeTarget(std::make_shared<SizeTarget>())
{
    // (one thread: the sizes reach the core in their order)
    m_sizeReports.setMaxThreadCount(1);
}

bool VideoSurfaceProvider::isEnabled()
{
    return m_voutWindow != nullptr;
}

bool VideoSurfaceProvider::hasVideoEmbed() const
{
    return m_videoEmbed;
}

void VideoSurfaceProvider::enable(vlc_window_t* voutWindow)
{
    assert(voutWindow);
    m_voutWindow = voutWindow;
    {
        QMutexLocker locker(&m_sizeTarget->call);
        m_sizeTarget->window = voutWindow;
    }
    emit videoEnabledChanged(true);
}

void VideoSurfaceProvider::disable()
{
    setVideoEmbed(false);
    m_voutWindow = nullptr;
    {
        // (a size on its way is told first: the window is no longer used
        // once this returns)
        QMutexLocker locker(&m_sizeTarget->call);
        m_sizeTarget->window = nullptr;
    }
    emit videoEnabledChanged(false);
}

void VideoSurfaceProvider::setVideoEmbed(bool embed)
{
    m_videoEmbed = embed;
    emit hasVideoEmbedChanged(embed);
}

void VideoSurfaceProvider::onWindowClosed()
{
    if (m_voutWindow)
        vlc_window_ReportClose(m_voutWindow);
}

void VideoSurfaceProvider::onMousePressed(int vlcButton)
{
    if (m_voutWindow)
        vlc_window_ReportMousePressed(m_voutWindow, vlcButton);
}

void VideoSurfaceProvider::onMouseReleased(int vlcButton)
{
    if (m_voutWindow)
        vlc_window_ReportMouseReleased(m_voutWindow, vlcButton);
}

void VideoSurfaceProvider::onMouseDoubleClick(int vlcButton)
{
    if (m_voutWindow)
        vlc_window_ReportMouseDoubleClick(m_voutWindow, vlcButton);
}

void VideoSurfaceProvider::onMouseMoved(float x, float y)
{
    if (m_voutWindow)
        vlc_window_ReportMouseMoved(m_voutWindow, x, y);
}

void VideoSurfaceProvider::onMouseWheeled(int vlcButton)
{
    if (m_voutWindow)
        vlc_window_ReportKeyPress(m_voutWindow, vlcButton);
}

void VideoSurfaceProvider::onKeyPressed(int key, Qt::KeyboardModifiers modifiers)
{
    QKeyEvent event(QEvent::KeyPress, key, modifiers);
    int vlckey = qtEventToVLCKey(&event);
    if (m_voutWindow)
        vlc_window_ReportKeyPress(m_voutWindow, vlckey);
}

void VideoSurfaceProvider::onSurfacePropertiesChanged(const std::optional<QSizeF>& size,
                                                      const std::optional<QPointF>& position,
                                                      const std::optional<qreal>& scale)
{
    emit surfacePropertiesChanged(size, position, scale);
    if (m_voutWindow && size)
    {
#ifdef Q_OS_MACOS
        reportSizeFromItsThread(std::ceil(size->width()), std::ceil(size->height()));
#else
        vlc_window_ReportSize(m_voutWindow, std::ceil(size->width()), std::ceil(size->height()));
#endif
    }
}

// The newest size noted, and the thread asked to tell it unless it is
// already asked (a report that waits takes the newest size when its turn
// comes). Nothing here waits: this is the main thread (see the header).
void VideoSurfaceProvider::reportSizeFromItsThread(unsigned width, unsigned height)
{
    const std::shared_ptr<SizeTarget> target = m_sizeTarget;
    target->newest.store((quint64(width) << 32) | quint64(height));
    if (target->waiting.exchange(true))
        return;
    m_sizeReports.start([target]() {
        target->waiting.store(false);
        const quint64 size = target->newest.load();
        QMutexLocker locker(&target->call);
        if (target->window)
            vlc_window_ReportSize(target->window, unsigned(size >> 32), unsigned(size & 0xffffffffu));
    });
}


VideoSurface::VideoSurface(QQuickItem* parent)
    : ViewBlockingRectangle(parent)
{
    setAcceptHoverEvents(true);
    setAcceptedMouseButtons(Qt::AllButtons);
    setFlag(ItemAcceptsInputMethod, true);

    m_mouseHoldTimer.setSingleShot(true);
    m_mouseHoldTimer.setInterval(PlayerController::SpeedHoldDelay);
    connect(&m_mouseHoldTimer, &QTimer::timeout, this, [this]() {
        m_mouseHold = m_holdSpeedPlayer && m_holdSpeedPlayer->beginSpeedHold(PlayerController::MouseSpeedHold)
                    ? MouseHold::Active : MouseHold::Cancelled;
    });
    connect(this, &QQuickItem::windowChanged, this, [this](QQuickWindow *window) {
        cancelMouseHold();
        disconnect(m_holdWindowConnection);
        if (window)
            m_holdWindowConnection = connect(window, &QWindow::activeChanged, this, [this, window]() {
                if (!window->isActive())
                    cancelMouseHold();
            });
    });

    {
        // NOTE: Update render position even if render loop is not threaded, since
        //       calling `QQuickItem::mapToScene()` is expensive whereas the Qt
        //       renderer can provide the scene position/matrix to the nodes by
        //       reusing parent item's matrix. Using the inherited value can be
        //       considered cheaper than having an additional render node, since
        //       `::mapToScene()` requires traversing through all parent items.
        //       Disadvantage of this is mainly some bytes of extra memory usage.
        setUpdateRenderPosition(true);
        setFlag(ItemHasContents, false); // `setUpdateRenderPosition(true)` sets `ItemHasContents`
    }
}

VideoSurface::~VideoSurface()
{
    cancelMouseHold();
}

PlayerController* VideoSurface::holdSpeedPlayer() const
{
    return m_holdSpeedPlayer;
}

void VideoSurface::setHoldSpeedPlayer(PlayerController *player)
{
    if (m_holdSpeedPlayer == player)
        return;
    cancelMouseHold();
    if (m_holdSpeedPlayer)
        disconnect(m_holdSpeedPlayer, nullptr, this, nullptr);
    m_holdSpeedPlayer = player;
    if (player)
    {
        connect(player, &PlayerController::inputChanged, this, &VideoSurface::cancelMouseHold);
        connect(player, &PlayerController::playingStateChanged, this, &VideoSurface::cancelMouseHold);
    }
    emit holdSpeedPlayerChanged();
}

MainCtx* VideoSurface::mouseActions() const
{
    return m_mouseActions;
}

void VideoSurface::setMouseActions(MainCtx *ctx)
{
    if (m_mouseActions == ctx)
        return;
    m_mouseActions = ctx;
    emit mouseActionsChanged();
}

bool VideoSurface::middleClickHasAction() const
{
    return m_mouseActions && !m_mouseActions->mouseMiddleClickAction().isEmpty();
}

void VideoSurface::leftClicked()
{
    // where VLC pauses on a click (es_out.c: the release of the left
    // button), the action chosen for a single click runs. Not after a drag:
    // that is no click (looking around in a 360 degrees video, a filter's
    // own use of the mouse)
    if (m_mouseActions && !m_leftDragged)
        m_mouseActions->runMouseAction(MainCtx::MouseClick);
}

void VideoSurface::cancelMouseHold()
{
    m_mouseHoldTimer.stop();
    if (m_mouseHold == MouseHold::Active && m_holdSpeedPlayer)
        m_holdSpeedPlayer->endSpeedHold(PlayerController::MouseSpeedHold);
    if (m_mouseHold != MouseHold::Idle)
        m_mouseHold = MouseHold::Cancelled;
}

int VideoSurface::qtMouseButton2VLC( Qt::MouseButton qtButton )
{
    switch( qtButton )
    {
        case Qt::LeftButton:
            return 0;
        case Qt::RightButton:
            return 2;
        case Qt::MiddleButton:
            return 1;
        default:
            return -1;
    }
}

void VideoSurface::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::MiddleButton && middleClickHasAction())
    {
        // "Middle click on the video" has an action (#367): the button is
        // the action's, and the video output sees none of it (it would show
        // the controls for it, hotkeys.c)
        m_middleTaken = true;
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton && event->type() == QEvent::MouseButtonPress)
    {
        // The second press of a double click: Qt marks it, but the mark is
        // lost where the press is made again on its way here (the X11
        // compositor's window, a touch): the time and the place since the
        // press before, as Qt measures a double click, say it too
        const QStyleHints *const hints = QGuiApplication::styleHints();
        const QPointF moved = event->position() - m_leftPressPosition;
        // (a finger lands less exactly than a mouse)
        const int distance = event->source() == Qt::MouseEventNotSynthesized
                           ? hints->mouseDoubleClickDistance() : hints->touchDoubleTapDistance();
        const bool nearby = qAbs(moved.x()) < distance && qAbs(moved.y()) < distance;
        const bool second = (event->flags() & Qt::MouseEventCreatedDoubleClick)
            || (!m_leftPressSecond && m_leftPressClock.isValid() && nearby
                && m_leftPressClock.elapsed() < hints->mouseDoubleClickInterval());
        m_leftPressSecond = second;
        m_leftPressClock.start();
        m_leftDragged = false;
        m_leftPressPosition = event->position();
        // "Double click on the video" has the action of a single click
        // (#366: both play or pause). The first click ran it: the second
        // goes nowhere, from this press to its release, and the pair has
        // run it once
        if (second && m_mouseActions && m_mouseActions->secondClickDropped())
        {
            cancelMouseHold();
            m_mouseHold = MouseHold::Idle;
            m_secondClickDropped = true;
            event->accept();
            return;
        }
    }

    const bool plainLeft = event->button() == Qt::LeftButton && event->source() == Qt::MouseEventNotSynthesized
        && event->modifiers() == Qt::NoModifier && window();
    const bool canHold = plainLeft && window()->isActive()
        && m_holdSpeedPlayer && m_holdSpeedPlayer->getPlayingState() == PlayerController::PLAYING_STATE_PLAYING
        && m_holdSpeedPlayer->canHoldSpeed();
    if (canHold || (plainLeft && m_dragMovesWindow))
    {
        // A hold, or a drag that moves the window, must not also send a left
        // click to the video output: the press is kept until it is known
        // what it is, and sent with its release when it was a click.
        cancelMouseHold();
        m_mouseHold = MouseHold::Pending;
        m_leftPressPosition = event->position();
        if (canHold)
            m_mouseHoldTimer.start();
        event->accept();
        return;
    }

    int vlc_button = qtMouseButton2VLC( event->button() );
    if( vlc_button >= 0 )
    {
        emit mousePressed(vlc_button);
        event->accept();
    }
    else
        event->ignore();
}

void VideoSurface::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::MiddleButton && m_middleTaken)
    {
        // a click: released over the video
        m_middleTaken = false;
        if (m_mouseActions && contains(event->position()))
            m_mouseActions->runMouseAction(MainCtx::MouseMiddleClick);
        event->accept();
        return;
    }
    if (event->button() == Qt::LeftButton && m_secondClickDropped)
    {
        m_secondClickDropped = false;
        event->accept();
        return;
    }
    // the action of a double click, after its second click (below)
    const bool doubleClicked = event->button() == Qt::LeftButton && m_doubleClickPending;
    if (event->button() == Qt::LeftButton)
        m_doubleClickPending = false;

    if (event->button() == Qt::LeftButton && m_mouseHold != MouseHold::Idle)
    {
        const bool click = m_mouseHold == MouseHold::Pending;
        cancelMouseHold();
        m_mouseHold = MouseHold::Idle;
        if (click)
        {
            emit mousePressed(0);
            emit mouseReleased(0);
            leftClicked();
        }
        if (doubleClicked && m_mouseActions)
            m_mouseActions->runMouseAction(MainCtx::MouseDoubleClick);
        event->accept();
        return;
    }

    int vlc_button = qtMouseButton2VLC( event->button() );
    if( vlc_button >= 0 )
    {
        emit mouseReleased(vlc_button);
        if (event->button() == Qt::LeftButton)
            leftClicked();
        if (doubleClicked && m_mouseActions)
            m_mouseActions->runMouseAction(MainCtx::MouseDoubleClick);
        event->accept();
    }
    else
        event->ignore();
}

void VideoSurface::mouseMoveEvent(QMouseEvent* event)
{
    QPointF current_pos = event->position();
    if ((event->buttons() & Qt::LeftButton) && !m_leftDragged
        && (current_pos - m_leftPressPosition).manhattanLength() >= QGuiApplication::styleHints()->startDragDistance())
        m_leftDragged = true;
    // (a press kept back from the video output, in any of its states: waiting, holding for 2x, or its hold
    // refused or ended)
    const bool held = m_mouseHold != MouseHold::Idle;
    const bool dragged = held
        && (current_pos - m_leftPressPosition).manhattanLength() >= QGuiApplication::styleHints()->startDragDistance();
    if (dragged && m_dragMovesWindow)
    {
        // The drag moves the window (a hold for 2x that turned into a drag
        // ends here): the video output saw no press and sees no move.
        // Nothing is waited for: the system takes the mouse from here on and
        // the release may never come (macOS), so the press is given up now,
        // and the moves that follow are the video output's again.
        cancelMouseHold();
        m_mouseHold = MouseHold::Idle;
        ungrabMouse();
        emit windowDragRequested();
        event->accept();
        return;
    }
    if (dragged && m_mouseHold == MouseHold::Pending)
    {
        // Give a drag back to the video output with its original press.
        m_mouseHoldTimer.stop();
        m_mouseHold = MouseHold::Idle;
        emit mousePressed(0);
    }
    QQuickWindow* window = this->window();
    if (!window)
        return;
    qreal dpr = window->effectiveDevicePixelRatio();
    emit mouseMoved(current_pos.x() * dpr, current_pos.y() * dpr);
    event->accept();
}

void VideoSurface::hoverEnterEvent(QHoverEvent *event)
{
    if (!m_hovered)
    {
        m_hovered = true;
        emit hoveredChanged(true);
    }

    event->accept();
}

void VideoSurface::hoverMoveEvent(QHoverEvent* event)
{
    QPointF current_pos = event->position();
    if (current_pos != m_oldHoverPos)
    {
        QQuickWindow* window = this->window();
        if (!window)
            return;
        qreal dpr = window->effectiveDevicePixelRatio();
        emit mouseMoved(current_pos.x() * dpr, current_pos.y()  * dpr);
        m_oldHoverPos = current_pos;
    }
    event->accept();
}

void VideoSurface::hoverLeaveEvent(QHoverEvent *event)
{
    if (m_hovered)
    {
        m_hovered = false;
        emit hoveredChanged(false);
    }

    event->accept();
}

void VideoSurface::mouseDoubleClickEvent(QMouseEvent* event)
{
    // a middle button that has an action: a second click of it
    if (event->button() == Qt::MiddleButton && middleClickHasAction())
        return mousePressEvent(event);
    if (event->button() == Qt::LeftButton && m_mouseActions)
    {
        // the second click was dropped at its press (mousePressEvent)
        if (m_secondClickDropped)
        {
            event->accept();
            return;
        }
        // Its own action, when it has one. The second click stays a click
        // (double clicks are then not enabled, below), as it is when a
        // double click toggles fullscreen: the action of a single click
        // runs for each of the two clicks. The double click's action runs
        // after the second of them, at its release: run here, an action
        // that pauses or plays would cancel that click while it is held
        // back (cancelMouseHold), and the single click's action would have
        // run once, not twice
        m_doubleClickPending = !m_mouseActions->mouseDoubleClickAction().isEmpty();
    }

    int vlc_button = qtMouseButton2VLC( event->button() );
    if( vlc_button >= 0 )
    {
        if( m_doubleClickEnabled )
            emit mouseDblClicked(vlc_button);
        else
            return mousePressEvent(event);
        event->accept();
    }
    else
        event->ignore();
}

void VideoSurface::mouseUngrabEvent()
{
    cancelMouseHold();
    m_mouseHold = MouseHold::Idle;
    m_middleTaken = false;
    m_secondClickDropped = false;
    m_doubleClickPending = false;
    ViewBlockingRectangle::mouseUngrabEvent();
}

void VideoSurface::keyPressEvent(QKeyEvent* event)
{
    emit keyPressed(event->key(), event->modifiers());
    event->ignore();
}

#if QT_CONFIG(wheelevent)
void VideoSurface::wheelEvent(QWheelEvent *event)
{
    m_wheelEventConverter.wheelEvent(event);
    event->accept();
}
#endif

Qt::CursorShape VideoSurface::getCursorShape() const
{
    return cursor().shape();
}

void VideoSurface::setCursorShape(Qt::CursorShape shape)
{
    setCursor(shape);
}

void VideoSurface::synchronize()
{
    // This may be called from the rendering thread, not necessarily
    // during synchronization (GUI thread is not blocked). Try to
    // be very careful.

    const QSizeF size = renderSize();
    const QPointF position = renderPosition();

    // VLC Redesign: the video on whole pixels, over every pixel the item
    // touches (its corner down, its far corner up). The player's 10 px
    // around the video are 12.5 or 17.5 pixels at a scale of 125 % or 175 %:
    // once the system moved the video to a hardware plane (a maximized
    // window), the half pixel was rounded away and a 1 px line of the window
    // showed at its left, never in a screenshot (issue #277).
    // (render position is relative to scene/viewport)
    const QRect pixels = QRectF(position * m_dpr, size * m_dpr).toAlignedRect();

    std::optional<QSizeF> newSize;
    std::optional<QPointF> newPosition;
    std::optional<qreal> newScale;

    if (m_allDirty || m_dprDirty || m_oldRenderSize != QSizeF(pixels.size()))
    {
        if (!size.isEmpty())
        {
            newSize = QSizeF(pixels.size());
            m_oldRenderSize = QSizeF(pixels.size());
        }
    }

    if (m_allDirty || m_dprDirty || m_oldRenderPosition != QPointF(pixels.topLeft()))
    {
        if (position.x() >= 0.0 && position.y() >= 0.0)
        {
            newPosition = QPointF(pixels.topLeft());
            m_oldRenderPosition = QPointF(pixels.topLeft());
        }
    }

    if (m_allDirty || m_dprDirty)
    {
        newScale = m_dpr;
        m_dprDirty = false;
    }

    if (newPosition || newSize || newScale)
        emit surfacePropertiesChanged(newSize, newPosition, newScale);

    m_allDirty = false;
}

void VideoSurface::itemChange(ItemChange change, const ItemChangeData &value)
{
    switch (change)
    {
        case ItemSceneChange:
        {
            // It is intentional that window connection is made in `::updatePaintNode()`, and not here, because we don't
            // want to explicitly connect whenever `ItemHasContents`, `isVisible()`, `window()` are all satisfied, which
            // is implicitly the case except `isVisible()` in `::updatePaintNode()`. We can check only for `isVisible()`
            // there and establish the connection. This is strictly for maintenance reasons.

            disconnect(m_synchConnection);

            // if window changed but is valid, we can signal dpr change just to be sure, It is not clear if Qt signals
            // ItemDevicePixelRatioHasChanged when item's window/scene changes to a new window that has different DPR:
            if (value.window)
                [[fallthrough]];
            else
                break;
        }
        case ItemDevicePixelRatioHasChanged:
        {
            m_dprChanged = true;
            // Request update, so that `updatePaintNode()` gets called which updates the DPR for `::synchronize()`:
            if (flags().testFlag(ItemHasContents)) // "Only items which specify QQuickItem::ItemHasContents are allowed to call QQuickItem::update()."
                update();
            break;
        }
        case ItemVisibleHasChanged:
        {
            if (!value.boolValue)
            {
                cancelMouseHold();
                // Connection is made in `::updatePaintNode()`:
                disconnect(m_synchConnection);
            }
            else
            {
                // VLC Redesign: shown again, the connection is made again in
                // `::updatePaintNode()`, which Qt does not call for a change of
                // visibility alone (Visible is not in ContentUpdateMask). A size
                // the window took while this was hidden never reached the video:
                // Hide UI started with --qt-minimal-view kept the video at the
                // size of the window it first had. Everything told again.
                m_videoEnabledChanged = true;
                if (flags().testFlag(ItemHasContents)) // "Only items which specify QQuickItem::ItemHasContents are allowed to call QQuickItem::update()."
                    update();
            }
            break;
        }
        default: break;
    }

    QQuickItem::itemChange(change, value);
}

void VideoSurface::setVideoSurfaceProvider(VideoSurfaceProvider *newVideoSurfaceProvider)
{
    if (m_provider == newVideoSurfaceProvider)
        return;

    cancelMouseHold();
    if (m_provider)
    {
        disconnect(this, nullptr, m_provider, nullptr);
        disconnect(&m_wheelEventConverter, nullptr, m_provider, nullptr);
        disconnect(m_provider, nullptr, this, nullptr);

        assert(m_provider->videoSurface() == this);
        m_provider->setVideoSurface({});
    }

    m_provider = newVideoSurfaceProvider;

    if (m_provider)
    {
        if (const auto current = m_provider->videoSurface())
            current->setVideoSurfaceProvider(nullptr); // it is probably not a good idea to break the QML binding here

        connect(this, &VideoSurface::mouseMoved, m_provider, &VideoSurfaceProvider::onMouseMoved);
        connect(this, &VideoSurface::mousePressed, m_provider, &VideoSurfaceProvider::onMousePressed);
        connect(this, &VideoSurface::mouseDblClicked, m_provider, &VideoSurfaceProvider::onMouseDoubleClick);
        connect(this, &VideoSurface::mouseReleased, m_provider, &VideoSurfaceProvider::onMouseReleased);
        connect(this, &VideoSurface::keyPressed, m_provider, &VideoSurfaceProvider::onKeyPressed);
        connect(this, &VideoSurface::surfacePropertiesChanged, m_provider, &VideoSurfaceProvider::onSurfacePropertiesChanged, Qt::DirectConnection);

        // With auto connection, this should be queued if the signal was emitted from vout thread,
        // so that the slot is executed in item's thread:
        connect(m_provider, &VideoSurfaceProvider::videoEnabledChanged, this, [this](bool enabled) {
            if (enabled)
            {
                m_videoEnabledChanged = true;
                if (flags().testFlag(ItemHasContents)) // "Only items which specify QQuickItem::ItemHasContents are allowed to call QQuickItem::update()."
                    update();
            }
        });

        connect(&m_wheelEventConverter, &WheelToVLCConverter::vlcWheelKey, m_provider, [this](int vlcKey) {
            // The plain wheel given to the subtitles' size in the shortcuts
            // editor: done and shown by the interface, as with its keys (a
            // wheel with a key held is taken by the window before the video)
            if (m_mouseActions && m_mouseActions->takeSizeKey(vlcKey, true))
                return;
            if (m_provider)
                m_provider->onMouseWheeled(vlcKey);
        });

        assert(!m_provider->videoSurface());
        m_provider->setVideoSurface(this);

        setFlag(ItemHasContents, true);
        update(); // this should not be necessary right after setting `ItemHasContents`, but just in case
    }
    else
    {
        setFlag(ItemHasContents, false);
        // Connection is made in `::updatePaintNode()`:
        disconnect(m_synchConnection);
    }

    emit videoSurfaceProviderChanged();
}

QSGNode *VideoSurface::updatePaintNode(QSGNode *node, UpdatePaintNodeData *data)
{
    // This is called from the render thread, but during synchronization.
    // So the GUI thread is blocked here. This makes it safer to access the window
    // to get the effective DPR, rather than doing it outside the synchronization
    // stage.

    const auto w = window();
    assert (w);

    if (Q_UNLIKELY(!m_provider))
        return node;

    if (!m_synchConnection && isVisible())
    {
        // Disconnection is made in `::itemChange()`'s `ItemSceneChange` handler.

        // This is constant:
        if (m_provider->supportsThreadedSurfaceUpdates())
        {
            // Synchronize just before swapping the frame for better synchronization:
            m_synchConnection = connect(w, &QQuickWindow::afterRendering, this, &VideoSurface::synchronize, Qt::DirectConnection);
        }
        else
        {
            m_synchConnection = connect(w, &QQuickWindow::afterAnimating, this, &VideoSurface::synchronize);
        }
    }

    if (m_dprChanged)
    {
        m_dpr = w->effectiveDevicePixelRatio();
        m_dprDirty = true;
        m_dprChanged = false;
    }

    if (m_videoEnabledChanged)
    {
        m_allDirty = true;
        m_videoEnabledChanged = false;
    }

    return ViewBlockingRectangle::updatePaintNode(node, data);
}
