/*****************************************************************************
 * Copyright (C) 2024 VLC authors and VideoLAN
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
#ifndef COMPOSITOR_PLATFORM_HPP
#define COMPOSITOR_PLATFORM_HPP

#include "compositor.hpp"

#include <QWindow>
#include <QPointer>

#include <memory>

class QQuickView;

namespace vlc {

class CompositorPlatform : public CompositorVideo
{
    Q_OBJECT

public:
    CompositorPlatform(qt_intf_t *p_intf, QObject* parent = nullptr);

    bool init() override;

    bool makeMainInterface(MainCtx *, std::function<void(QQuickWindow*)> aboutToShowQuickWindowCallback = {}) override;
    void destroyMainInterface() override;
    void unloadGUI() override;
    bool setupVoutWindow(vlc_window_t*, VoutDestroyCb destroyCb) override;
    QWindow* interfaceMainWindow() const override;
    QQuickWindow* quickWindow() const override;
    Type type() const override;
    QQuickItem * activeFocusItem() const override;

    bool eventFilter(QObject *watched, QEvent *event) override;

protected:
    bool canDoCombinedSurfaceUpdates() const override { return true; };
    void commitSurface() override;

    // the interface kept above the video, and looked at when the application
    // comes back (macOS: issue #282)
    void keepInterfaceAboveVideo();
    // and a mark that makes it transparent for the mouse taken off when it
    // is seen (issue #282)
    void keepInterfaceAnsweringMouse();
    void probeInterfaceDrawing();
    void finishProbe(bool hasLock, bool lockEverFree);
    bool interfaceOnScreen() const;

private:
    int windowEnable(const vlc_window_cfg_t *) override;
    void windowDisable() override;

private:
    void setVideoBackdrop(bool black);

private slots:
    void onSurfacePositionChanged(const QPointF& position) override;
    void onSurfaceSizeChanged(const QSizeF& size) override;

private:
    std::unique_ptr<QWindow> m_rootWindow;
    QPointer<QWindow> m_videoWindow;
    QPointer<QQuickView> m_quickWindow;

    // the probe of the interface's drawing (macOS, issue #282): the update
    // requests and exposes the interface's window got, their count and the
    // displays of its layer on the main thread when the probe asked for one,
    // a probe under way; the seconds in a row its display lock was found held
    // with nothing displayed, the levels given back, a line already written
    quint64 m_updateRequests = 0;
    quint64 m_probeBase = 0;
    quint64 m_probeDisplays = 0;
    qint64 m_probeStart = 0;
    bool m_probing = false;
    int m_lockHeldSeconds = 0;
    int m_lockReleases = 0;
    bool m_probeReported = false;
    // whether a level of the lock may be given back: where the displays are
    // counted (the wrapper in place), or in the launch test's run without it
    bool m_lockRelease = false;

    std::optional<QSize> m_pendingSize;
    std::optional<QPoint> m_pendingPosition;
};

}

#endif // COMPOSITOR_PLATFORM_HPP
