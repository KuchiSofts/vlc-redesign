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
#include "compositor_platform.hpp"

#include <QApplication>
#include <QQuickView>
#include <QOperatingSystemVersion>

#include "maininterface/interface_window_handler.hpp"

#include <vlc_window.h>

#ifdef __APPLE__
#include <objc/runtime.h>
#endif
#ifdef Q_OS_MACOS
#include <QDateTime>
#include <QTimer>
#include "mac_integration.hpp"
#endif

using namespace vlc;


CompositorPlatform::CompositorPlatform(qt_intf_t *p_intf, QObject *parent)
    : CompositorVideo(p_intf, parent)
{

}

bool CompositorPlatform::init()
{
    // TODO: For now only qwindows and qdirect2d
    //       running on Windows 8+, and cocoa
    //       platforms are supported.

    const QString& platformName = qApp->platformName();

#ifdef _WIN32
    if (QOperatingSystemVersion::current() >= QOperatingSystemVersion::Windows8)
    {
        if (platformName == QLatin1String("windows") || platformName == QLatin1String("direct2d"))
        {
            // Video embedding with RHI often does not work, VirtualBox drivers may work, but VMWare
            // and Nvidia drivers (non-VM) don't. So we only allow this in non-RHI modes at the
            // moment. Note that using software rasterizer (such as D3D Warp), that can be requested
            // with `QSG_RHI_PREFER_SOFTWARE_RENDERER`, also does not work.
            if (qEnvironmentVariable("QT_QUICK_BACKEND", QStringLiteral("rhi")) == QLatin1String("rhi"))
                return false;

            return true; // Practically "software" and "openvg" modes (non-RHI).
        }
    }
#endif

#ifdef __APPLE__
    if (platformName == QLatin1String("cocoa") || platformName == QLatin1String("ios"))
        return true;
#endif

    return false;
}

bool CompositorPlatform::makeMainInterface(MainCtx *mainCtx, std::function<void (QQuickWindow *)> aboutToShowQuickWindowCallback)
{
    m_mainCtx = mainCtx;

    m_rootWindow = std::make_unique<QWindow>();

    m_videoWindow = new QWindow(m_rootWindow.get());

    m_quickWindow = new QQuickView(m_rootWindow.get());
    m_quickWindow->setResizeMode(QQuickView::SizeRootObjectToView);

    {
        // Transparency set-up:
        m_quickWindow->setColor(Qt::transparent);

        QSurfaceFormat format = m_quickWindow->format();
        format.setAlphaBufferSize(8);
        m_quickWindow->setFormat(format);
    }

    // Make sure the UI child window has the same size as the root parent window:
    connect(m_rootWindow.get(), &QWindow::widthChanged, m_quickWindow, &QWindow::setWidth);
    connect(m_rootWindow.get(), &QWindow::heightChanged, m_quickWindow, &QWindow::setHeight);

    m_quickWindow->create();

    const bool ret = commonGUICreate(m_rootWindow.get(), m_quickWindow, CompositorVideo::CAN_SHOW_PIP | CompositorVideo::HAS_ACRYLIC);

    m_quickWindow->setFlag(Qt::FramelessWindowHint);
    // Qt QPA Bug (qwindows, qdirect2d(?)): to trigger WS_EX_LAYERED set up.
    m_quickWindow->setOpacity(0.0);
    m_quickWindow->setOpacity(1.0);

    m_rootWindow->installEventFilter(this);

    if (aboutToShowQuickWindowCallback)
        aboutToShowQuickWindowCallback(m_quickWindow);

    m_rootWindow->setVisible(true);
    m_videoWindow->setVisible(true);
    m_quickWindow->setVisible(true);

    m_quickWindow->raise(); // Make sure quick window is above the video window.

    // VLC Redesign (issue #282): the interface takes the mouse
    // (keepInterfaceAnsweringMouse()), looked at when the application comes
    // back from another one, and at a click that reaches the root window
    // (eventFilter(): one the interface let through)
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive)
            keepInterfaceAnsweringMouse();
    });

#ifdef Q_OS_MACOS
    // VLC Redesign: and looked at when the application comes back from
    // another one (issue #282). The application's own signal: the root
    // window is told it is active only while its own view has the
    // keyboard, which ends with the first click in the interface.
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive)
            probeInterfaceDrawing();
    });
    // (the update requests the interface gets are counted: eventFilter)
    m_quickWindow->installEventFilter(this);
    // The lock Qt 6.8 keeps after a display asked outside the main thread is
    // given back, as Qt does from 6.11.3 (mac_integration.hpp; installed by
    // MainCtx for every compositor, asked here for the log)
    const bool lockTest = qEnvironmentVariableIsSet("VLC_REDESIGN_TEST_DISPLAY_LOCK");
    const bool lockFix = qgetenv("VLC_REDESIGN_TEST_DISPLAY_LOCK") != "nofix" && mac_platform::installDisplayLockFix();
    msg_Dbg(m_intf, "display lock of the interface's layer: %s",
            lockFix ? "given back after a display outside the main thread"
                    : "left to Qt (6.11.3 or later, no such view, or the launch test's run without the fix)");
    // (without the wrapper the displays are not counted, and "held with
    // nothing displayed" cannot be told from a long resize: only said then)
    m_lockRelease = lockFix || lockTest;
    // For the launch test: four seconds after the start, and when no probe
    // is under way (one that already saw the lock free would say so and no
    // other would follow), macOS is made to display the interface's layer
    // outside the main thread; then the probe looks (with the fix: the lock
    // free; without it: found held, given back)
    if (lockTest)
    {
        auto *test = new QTimer(this);
        connect(test, &QTimer::timeout, this, [this, test]() {
            if (m_probing || !m_quickWindow)
                return;
            test->stop();
            test->deleteLater();
            const bool made = mac_platform::displayOutsideMainThreadForTest(m_quickWindow.data());
            msg_Dbg(m_intf, "launch test: the interface's layer %s outside the main thread",
                    made ? "was displayed" : "was NOT displayed (no layer, or not within two seconds)");
            probeInterfaceDrawing();
        });
        QTimer::singleShot(4000, test, [test]() { test->start(250); });
    }
    connect(m_rootWindow.get(), &QWindow::visibilityChanged, this, &CompositorPlatform::keepInterfaceAboveVideo);
#endif

    return ret;
}

void CompositorPlatform::destroyMainInterface()
{
    commonIntfDestroy();
}

void CompositorPlatform::unloadGUI()
{
    m_rootWindow->removeEventFilter(this);
#ifdef Q_OS_MACOS
    if (m_quickWindow)
        m_quickWindow->removeEventFilter(this);
    // (the window tells its visibility once more as it is destroyed, after
    // the two windows this object looks at are gone)
    disconnect(m_rootWindow.get(), &QWindow::visibilityChanged, this, &CompositorPlatform::keepInterfaceAboveVideo);
    disconnect(qGuiApp, &QGuiApplication::applicationStateChanged, this, nullptr);
#endif
    m_interfaceWindowHandler.reset();
    m_quickWindow->setSource(QUrl());
    commonGUIDestroy();
}

bool CompositorPlatform::setupVoutWindow(vlc_window_t *p_wnd, VoutDestroyCb destroyCb)
{
    if (m_wnd)
        return false;

    commonSetupVoutWindow(p_wnd, destroyCb);

#ifdef __WIN32
    p_wnd->type = VLC_WINDOW_TYPE_HWND;
    p_wnd->handle.hwnd = reinterpret_cast<void*>(m_videoWindow->winId());

    return true;
#endif

#ifdef __APPLE__
    p_wnd->type = VLC_WINDOW_TYPE_NSOBJECT;
    p_wnd->handle.nsobject = reinterpret_cast<id>(m_videoWindow->winId());

    return true;
#endif

    vlc_assert_unreachable();
}

QWindow *CompositorPlatform::interfaceMainWindow() const
{
    return m_rootWindow.get();
}

QQuickWindow *CompositorPlatform::quickWindow() const
{
    return m_quickWindow.get();
}

Compositor::Type CompositorPlatform::type() const
{
    return Compositor::PlatformCompositor;
}

QQuickItem *CompositorPlatform::activeFocusItem() const
{
    assert(m_quickWindow);
    return m_quickWindow->activeFocusItem();
}

bool CompositorPlatform::eventFilter(QObject *watched, QEvent *event)
{
#ifdef Q_OS_MACOS
    // VLC Redesign (issue #282): the interface's turns to draw are counted
    // (an update request or an expose), and its drawing is probed at every
    // Expose of the root window while it is exposed: the start of a video, a
    // resize, and its return from another Space, from under a window or
    // after the display slept
    if (m_quickWindow && watched == m_quickWindow.data())
    {
        if (event->type() == QEvent::UpdateRequest || event->type() == QEvent::Expose)
            ++m_updateRequests;
        // (a child marked transparent for input still gets Enter, through
        // the root's view, when the pointer comes over it or the application
        // comes back: the mark is off before a click is lost, over the video
        // too, where a click passed on never reaches the root window)
        else if (event->type() == QEvent::Enter)
            keepInterfaceAnsweringMouse();
        return false;
    }
    if (watched == m_rootWindow.get() && event->type() == QEvent::Expose && m_rootWindow->isExposed())
        probeInterfaceDrawing();
#endif
    // Forward drag events to the child quick window,
    // as it is not done automatically by Qt with
    // nested windows:
    if (m_quickWindow && watched == m_rootWindow.get())
    {
        switch (event->type()) {
        case QEvent::DragEnter:
        case QEvent::DragLeave:
        case QEvent::DragMove:
        case QEvent::DragResponse:
        case QEvent::Drop:
            QApplication::sendEvent(m_quickWindow, event);
            return true;
        case QEvent::MouseButtonPress:
            // VLC Redesign (issue #282): the interface covers the root
            // window, so a click that reaches the root is one the interface
            // did not take
            keepInterfaceAnsweringMouse();
            break;
        default:
            break;
        };
    }
    return false;
}

// VLC Redesign (issue #282): here the interface is a child window, and a child
// marked transparent for input gets no click and no move of the mouse (Qt's
// view passes them on) while the keyboard still works: the player "no longer
// answers the mouse". A tool tip drawn inside the interface marked it so until
// 0.9.4 (ToolTipExt.qml); nothing does now. Should anything ever again, the
// mark is taken off, and the log says so.
void CompositorPlatform::keepInterfaceAnsweringMouse()
{
    if (!m_quickWindow || !m_quickWindow->flags().testFlag(Qt::WindowTransparentForInput))
        return;
    m_quickWindow->setFlag(Qt::WindowTransparentForInput, false);
    msg_Warn(m_intf, "the interface's window was marked transparent for input: the mark is taken off");
}

// VLC Redesign: on macOS the video and the interface are two views of the one
// window, the interface the upper one: every click of the mouse goes to the
// view on top. Issue #282 (the player no longer answers the mouse after
// another application was used) is NOT explained: nothing in Qt 6.8 or here
// is known to change the order of the two views. This is a guard that costs
// two look-ups (the order put right and written to the log if it ever is
// wrong), checked when the window is shown, when the video is placed and
// when the application comes back.
void CompositorPlatform::keepInterfaceAboveVideo()
{
#ifdef Q_OS_MACOS
    if (!m_quickWindow || !m_videoWindow)
        return;
    if (mac_platform::keepViewAbove(m_quickWindow.data(), m_videoWindow.data()))
        msg_Info(m_intf, "the interface was under the video: put back above it");
#endif
}

// Whether the interface is on the screen: its window exposed, itself shown
// (not on another Space, covered, minimized or closing)
bool CompositorPlatform::interfaceOnScreen() const
{
    return m_quickWindow && m_videoWindow && m_rootWindow && m_rootWindow->isExposed() && m_quickWindow->isVisible();
}

// A probe of the interface's drawing (issue #282), a second after the
// application or its window came back. The interface is asked to draw once
// (one frame more when all is well), and for a second its display lock is
// looked at from another thread (mac_integration.hpp). The debug log gets
// what was seen each time. The plain log gets a line when
//  - the lock was held for two measured seconds in a row with no display of
//    that layer on the main thread: no display is under way that would give
//    it back, and while it is held the interface gets no update request (no
//    turn to draw with the lock held is the mark of this state). One level
//    is then given back, four times at most (the fix installed at the start
//    gives back the one case known; this is for a path it does not see);
//  - no update request reached the interface, or it is not exposed although
//    its window is (once, until a probe finds it drawing again).
// One probe a time; while the lock is found held, the probe goes on.
void CompositorPlatform::probeInterfaceDrawing()
{
#ifdef Q_OS_MACOS
    if (m_probing || !m_quickWindow || !m_videoWindow || !m_rootWindow)
        return;
    m_probing = true;
    QTimer::singleShot(1000, this, [this]() {
        if (!interfaceOnScreen())
        {
            m_probing = false;
            m_lockHeldSeconds = 0;
            return;
        }
        keepInterfaceAboveVideo();
        m_probeBase = m_updateRequests;
        m_probeStart = QDateTime::currentMSecsSinceEpoch();
        m_quickWindow->requestUpdate();
        // (the layer's own displays are counted from the sampling on)
        const bool sampled = mac_platform::sampleDisplayLock(m_quickWindow.data(), 1000, this,
                                                             [this](bool everFree) { finishProbe(true, everFree); });
        m_probeDisplays = mac_platform::displayCounts().watchedOnMain;
        if (!sampled)
            QTimer::singleShot(1000, this, [this]() { finishProbe(false, true); });
    });
#endif
}

void CompositorPlatform::finishProbe(bool hasLock, bool lockEverFree)
{
#ifdef Q_OS_MACOS
    m_probing = false;
    if (!interfaceOnScreen())
    {
        m_lockHeldSeconds = 0;
        return;
    }
    const mac_platform::DisplayCounts displays = mac_platform::displayCounts();
    const quint64 turns = m_updateRequests - m_probeBase;
    const quint64 displayed = displays.watchedOnMain - m_probeDisplays;
    const bool exposed = m_quickWindow->isExposed();
    msg_Dbg(m_intf, "interface drawing probed for %lld ms: %llu turns to draw, exposed %d, display lock %s, "
                    "displays of its layer on the main thread %llu, displays outside it %llu in all, %s",
            static_cast<long long>(QDateTime::currentMSecsSinceEpoch() - m_probeStart),
            static_cast<unsigned long long>(turns), exposed ? 1 : 0,
            !hasLock ? "none" : lockEverFree ? "free" : "held", static_cast<unsigned long long>(displayed),
            static_cast<unsigned long long>(displays.offMain),
            qtu(mac_platform::describeViews(m_quickWindow.data(), m_videoWindow.data())));

    if (hasLock && !lockEverFree && displayed > 0)
    {
        // (held, and displayed meanwhile: a display may still be on its way
        // to give it back. Looked at again, counted from the start)
        m_lockHeldSeconds = 0;
        probeInterfaceDrawing();
        return;
    }
    if (hasLock && !lockEverFree)
    {
        // (one second could be a display the main thread had no time for yet:
        // this probe ran on it just now, so the next second tells; and a
        // second that came back late was measured while the main thread was
        // busy: looked at again)
        const bool late = QDateTime::currentMSecsSinceEpoch() - m_probeStart > 1500;
        if (late || ++m_lockHeldSeconds < 2)
        {
            probeInterfaceDrawing();
            return;
        }
        if (!m_lockRelease)
        {
            if (!m_probeReported)
            {
                m_probeReported = true;
                msg_Info(m_intf, "the display lock of the interface's layer stayed held for two seconds (displays are "
                                 "not counted here: nothing is given back)");
            }
            return;
        }
        if (m_lockReleases < 4)
        {
            ++m_lockReleases;
            msg_Info(m_intf, "the display lock of the interface's layer stayed held with nothing displayed: one level "
                             "given back (%d of 4 at most; displays outside the main thread so far: %llu)",
                     m_lockReleases, static_cast<unsigned long long>(displays.offMain));
            mac_platform::releaseDisplayLock(m_quickWindow.data());
            // (the next level, if any, after two measured seconds again)
            m_lockHeldSeconds = 0;
            m_quickWindow->requestUpdate();
            probeInterfaceDrawing();
        }
        else if (!m_probeReported)
        {
            m_probeReported = true;
            msg_Info(m_intf, "the display lock of the interface's layer is still held after four levels were given "
                             "back: another thread holds it, or more levels are held");
        }
        return;
    }
    if (m_lockReleases > 0 && lockEverFree)
        msg_Info(m_intf, "the display lock of the interface's layer is free again");
    m_lockHeldSeconds = 0;
    m_lockReleases = 0;

    if (turns > 0 && exposed)
    {
        m_probeReported = false;
        return;
    }
    // (looked at once more before a line is written: a turn may be a moment late)
    const quint64 base = m_probeBase;
    QTimer::singleShot(500, this, [this, base]() {
        if (!interfaceOnScreen())
            return;
        const bool exposedNow = m_quickWindow->isExposed();
        if (m_updateRequests != base && exposedNow)
        {
            m_probeReported = false;
            return;
        }
        if (m_probeReported)
            return;
        m_probeReported = true;
        msg_Info(m_intf, "the interface %s in %lld ms, its window on the screen (%s)",
                 !exposedNow ? "is not exposed" : "was asked to draw and got no turn",
                 static_cast<long long>(QDateTime::currentMSecsSinceEpoch() - m_probeStart),
                 qtu(mac_platform::describeViews(m_quickWindow.data(), m_videoWindow.data())));
    });
#else
    Q_UNUSED(hasLock);
    Q_UNUSED(lockEverFree);
#endif
}

void CompositorPlatform::commitSurface()
{
    if (!m_videoWindow)
        return;

    keepInterfaceAboveVideo();

    if (m_pendingPosition && m_pendingSize)
    {
        m_videoWindow->setGeometry(m_pendingPosition->x(), m_pendingPosition->y(),
                                   m_pendingSize->width(), m_pendingSize->height());
        m_pendingPosition.reset();
        m_pendingSize.reset();
    }
    else
    {
        if (m_pendingSize)
        {
            m_videoWindow->resize(*m_pendingSize);
            m_pendingSize.reset();
        }
        else if (m_pendingPosition)
        {
            m_videoWindow->setPosition(*m_pendingPosition);
            m_pendingPosition.reset();
        }
    }
}

int CompositorPlatform::windowEnable(const vlc_window_cfg_t *)
{
    commonWindowEnable();
    setVideoBackdrop(true);
    return VLC_SUCCESS;
}

void CompositorPlatform::windowDisable()
{
    setVideoBackdrop(false);
    commonWindowDisable();
}

void CompositorPlatform::setVideoBackdrop(bool black)
{
#ifdef __APPLE__
    // Black behind the picture for as long as a video output has the window
    // (#364): elsewhere the output paints its whole window, on macOS only
    // the picture. The window callbacks come from a thread of the video
    // output, the view belongs to the main thread.
    QMetaObject::invokeMethod(this, [this, black]() {
        mac_platform::setVideoBackdrop(m_videoWindow.data(), black);
    }, Qt::QueuedConnection);
#else
    Q_UNUSED(black);
#endif
}

void CompositorPlatform::onSurfacePositionChanged(const QPointF &position)
{
    const QPointF point = position / m_videoWindow->devicePixelRatio();
    m_pendingPosition = QPoint{static_cast<int>(point.x()), static_cast<int>(point.y())};
}

void CompositorPlatform::onSurfaceSizeChanged(const QSizeF &size)
{
    const QSizeF area = (size / m_videoWindow->devicePixelRatio());
    m_pendingSize = QSize{static_cast<int>(std::ceil(area.width())), static_cast<int>(std::ceil(area.height()))};
}
