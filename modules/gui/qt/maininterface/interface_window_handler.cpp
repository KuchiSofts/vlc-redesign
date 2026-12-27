/*****************************************************************************
 * Copyright (C) 2020 VideoLAN and AUTHORS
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
#include "interface_window_handler.hpp"
#include "mainctx.hpp"
#include "compositor.hpp"
#include "macos_titlebar.hpp"
#include <player/player_controller.hpp>
#include <playlist/playlist_controller.hpp>
#include "util/keyhelper.hpp"
#include "dialogs/systray/systray.hpp"
#include "widgets/native/qvlcframe.hpp"
#include "util/screen_fit.hpp"
#include "dialogs/dialogs/dialogmodel.hpp"
#include <QScreen>
#include <QMouseEvent>
#include <QQmlProperty>
#include <QPlatformSurfaceEvent>
#include <algorithm>
#include <cmath>
#include <cstdlib>

#include <vlc_actions.h>

static bool isFullscreenKey(vlc_object_t *obj, int vlcKey);
static bool matchesHotkey(vlc_object_t *obj, const char *action, int vlcKey);

#ifdef _WIN32
#include <windows.h>
#endif

// Whether this application is the one worked in
static bool applicationInFront()
{
#ifdef _WIN32
    // (asked of Windows: a window that asks for the keyboard behind another
    // application gets the focus of its own thread, and Qt says "active")
    DWORD pid = 0;
    if (const HWND front = GetForegroundWindow())
        GetWindowThreadProcessId(front, &pid);
    return pid == GetCurrentProcessId();
#else
    return QApplication::applicationState() == Qt::ApplicationActive;
#endif
}

namespace {

// The borders of the native window that Qt does not count in its frame: the
// resize borders that the client side decoration keeps out of the client
// area (WM_NCCALCSIZE) while Qt sees a frameless window
QMargins extraBorders(QWindow *window)
{
#ifdef _WIN32
    if (!window->handle())
        return {};
    const HWND hwnd = reinterpret_cast<HWND>(window->winId());
    RECT frame, client;
    POINT origin = { 0, 0 };
    if (!GetWindowRect(hwnd, &frame) || !GetClientRect(hwnd, &client) || !ClientToScreen(hwnd, &origin))
        return {};
    const qreal dpr = window->devicePixelRatio();
    const QMargins qt = window->frameMargins();
    const QMargins extra(qRound((origin.x - frame.left) / dpr) - qt.left(),
                         qRound((origin.y - frame.top) / dpr) - qt.top(),
                         qRound((frame.right - origin.x - client.right) / dpr) - qt.right(),
                         qRound((frame.bottom - origin.y - client.bottom) / dpr) - qt.bottom());
    // only borders (none negative, a few pixels)
    if (extra.left() < 0 || extra.top() < 0 || extra.right() < 0 || extra.bottom() < 0
        || extra.left() > 32 || extra.top() > 32 || extra.right() > 32 || extra.bottom() > 32)
        return {};
    return extra;
#else
    Q_UNUSED(window);
    return {};
#endif
}

// Whether the window is shown as itself: neither maximized, in fullscreen
// nor minimized. Its geometry is then the one to come back to.
bool shownNormal(const QWindow *window)
{
    if (!window->isVisible()
        || (window->windowStates() & (Qt::WindowMaximized | Qt::WindowFullScreen | Qt::WindowMinimized)))
        return false;
#ifdef _WIN32
    // (held in fullscreen, as a window restored in fullscreen is from its
    // start: the state may follow a moment later. Windows only: there the
    // program alone ends a fullscreen, while a Mac's green button or a
    // window manager's key leaves the hold behind, and the window's later
    // moves would never be kept)
    if (window->property("__windowFullScreen").toUInt() != 0)
        return false;
    // (Windows is asked too: the native window exists before its saved
    // state is restored, and Qt then calls a window that is shown maximized
    // "normal" for a moment, with the maximized size already in place. That
    // size was kept as the one to come back to: a copy closed maximized
    // twice in a row came back as large as the screen.)
    if (window->handle())
    {
        const HWND hwnd = reinterpret_cast<HWND>(window->winId());
        if (IsZoomed(hwnd) || IsIconic(hwnd))
            return false;
    }
#endif
    return true;
}

}

namespace
{

void setWindowState(QWindow *window, Qt::WindowState state)
{
    // make sure to preserve original state, Qt saves this info
    // in underlying platform window but we need this in top level
    // so that our window handling code works.
    // see issue #28071
    const auto original = window->windowStates();
    window->setWindowStates(original | state);
}

}

const Qt::Key InterfaceWindowHandler::kc[10] =
{
        Qt::Key_Up, Qt::Key_Up,
        Qt::Key_Down, Qt::Key_Down,
        Qt::Key_Left, Qt::Key_Right, Qt::Key_Left, Qt::Key_Right,
        Qt::Key_B, Qt::Key_A
};

/* VLC Redesign: how far a window opened beside the first moves on one axis
 * (New Window, issue #283). `slot` steps toward the far edge while they fit
 * in the room there, else the steps left over toward the near edge when they
 * fit there, else not at all. */
static const int besideStep = 32;

static int besideShift( int slot, int roomAfter, int roomBefore )
{
    const int after = qMax( 0, roomAfter ) / besideStep;
    if( slot <= after )
        return besideStep * slot;
    const int before = qMax( 0, roomBefore ) / besideStep;
    if( slot - after <= before )
        return -besideStep * ( slot - after );
    return 0;
}

namespace {

// (#361) The shortcuts editor waits for a key: the mouse's Back and Forward
// buttons are the Browser Back and Browser Forward keys to it, wherever the
// pointer is (its box is small, and the dimmed window around the box takes
// no click). True: the event is one of these buttons', taken
bool takeCaptureButton(MainCtx* mainCtx, QEvent* event)
{
    switch (event->type())
    {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick:
        break;
    default:
        return false;
    }
    QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
    const Qt::MouseButton button = mouseEvent->button();
    if (!mainCtx->shortcutCaptureOpen() || (button != Qt::BackButton && button != Qt::ForwardButton))
        return false;
    if (event->type() == QEvent::MouseButtonRelease)
        emit mainCtx->mouseKeyCaptured(
            button == Qt::BackButton ? Qt::Key_Back : Qt::Key_Forward,
            (mouseEvent->modifiers() & (Qt::ControlModifier | Qt::AltModifier
                                        | Qt::ShiftModifier | Qt::MetaModifier)).toInt());
    event->accept();
    return true;
}

// The same for the window of the interface's items where it is not the
// interface's own window (watchCaptureButtons)
class CaptureButtonFilter : public QObject
{
public:
    CaptureButtonFilter(MainCtx* mainCtx, QObject* parent) : QObject(parent), m_mainCtx(mainCtx) {}
    bool eventFilter(QObject*, QEvent* event) override { return takeCaptureButton(m_mainCtx, event); }
private:
    MainCtx* const m_mainCtx;
};

}

void InterfaceWindowHandler::watchCaptureButtons(QObject* itemsWindow)
{
    // (a child of this handler: it goes with it, and with it the filter)
    itemsWindow->installEventFilter(new CaptureButtonFilter(m_mainCtx, this));
}

InterfaceWindowHandler::InterfaceWindowHandler(qt_intf_t *_p_intf, MainCtx* mainCtx, QWindow* window, QObject *parent)
    : QObject(parent)
    , p_intf(_p_intf)
    , m_window(window)
    , m_mainCtx(mainCtx)
{
    assert(m_window);
    assert(m_mainCtx);

#ifdef Q_OS_MACOS
    /* macOS: the redesign's title bar is a unified one (the system's frame
     * and traffic lights, the content under its transparent title bar),
     * before the saved geometry is restored below; again once the native
     * window exists if it does not yet (eventFilter) */
    updateCSDWindowSettings();
#else
    if (m_mainCtx->useClientSideDecoration())
        m_window->setFlag(Qt::FramelessWindowHint);
#endif

    m_window->setIcon( QApplication::windowIcon() );
    connect( m_mainCtx, &MainCtx::logoIconChanged, this, [this]()
    {
        if( m_window )
            m_window->setIcon( QApplication::windowIcon() );
    } );
    /* "Window opacity" of the settings, at once */
    m_window->setOpacity( m_mainCtx->windowOpacity() );
    connect( m_mainCtx, &MainCtx::windowOpacityChanged, this, [this]()
    {
        if( m_window )
            m_window->setOpacity( m_mainCtx->windowOpacity() );
    });

    /* First run: a 16:9 window from the screen (never tiny on a large one,
     * never larger than a small one), at the size of the interface found
     * for it ("Interface size": Automatic). A geometry saved wins. */
    m_mainCtx->updateIntfScaleFactor();
    const QRect available = m_window->screen()->availableGeometry();
    const QSize defaultSize = ScreenFit::defaultWindowSize( available.size(),
                                                            m_mainCtx->getIntfUserScaleFactor() );
    /* "Remember window size and position" of the settings */
    QRect restored;
    if( getSettings()->value( "redesign/remember-window-geometry", true ).toBool() )
        restored = QVLCTools::restoreWindowPosition( getSettings(), m_window, defaultSize );
    else
        m_window->setGeometry( QRect( available.center() - QPoint( defaultSize.width() / 2,
                                                                   defaultSize.height() / 2 ),
                                      defaultSize ) );

    /* VLC Redesign: one more window of the program (New Window, issue #283)
     * opens a step down and right of where the first one was saved: exactly
     * over it, nothing would seem to have opened. Its own place is not saved:
     * the first window's is the one to come back to. */
    if( m_mainCtx->otherCopyRuns() )
    {
        m_besideFirstWindow = true;
        if( !( m_window->windowStates() & ( Qt::WindowMaximized | Qt::WindowFullScreen ) ) )
        {
            /* (a step for the second window, two for the third...: toward the
             * bottom right while there is room on the screen, then toward the
             * top left. With room on neither side of an axis, a window as
             * wide or tall as the screen, it stays where it is on that axis.
             * A step is left free above: a system title bar stands there) */
            const int slot = qMax( 1, m_mainCtx->windowSlot() );
            const QRect saved = m_window->geometry();
            const QRect screen = m_window->screen()->availableGeometry();
            const int dx = besideShift( slot, screen.right() - saved.right(), saved.left() - screen.left() );
            const int dy = besideShift( slot, screen.bottom() - saved.bottom(),
                                        saved.top() - screen.top() - besideStep );
            if( dx != 0 || dy != 0 )
                m_window->setGeometry( saved.translated( dx, dy ) );
            msg_Dbg( p_intf, "window beside the first: place %d, moved by %d,%d", slot, dx, dy );
        }
    }

    // The native CSD handler is constructed next and can recalculate the
    // client area before the window is visible. Seed its fullscreen hold
    // from the restored state now: visibility() is still Hidden here.
    WindowStateHolder::holdFullscreen(m_window, WindowStateHolder::INTERFACE,
                                     m_window->windowStates().testFlag(Qt::WindowFullScreen));
    /* The geometry to save when the window is closed maximized (or full
     * screen): the one it had before (not shown yet, the window has the
     * restored one even when it is to show maximized; one restored in
     * fullscreen has the screen's size already on Windows, and a copy
     * closed in fullscreen twice in a row came back as large as the
     * screen) */
    m_normalGeometry = ( restored.isValid() && m_window->windowStates().testFlag( Qt::WindowFullScreen ) )
                           ? restored : m_window->geometry();
    const auto trackNormalGeometry = [this]()
    {
        // later: Windows sends the size of a maximize before the state
        QMetaObject::invokeMethod(this, [this]()
        {
            if (shownNormal(m_window))
            {
                m_normalGeometry = m_window->geometry();
                m_normalFramed = false;
                m_extraBorders = extraBorders(m_window);
            }
        }, Qt::QueuedConnection);
    };
    connect( m_window, &QWindow::xChanged, this, trackNormalGeometry );
    connect( m_window, &QWindow::yChanged, this, trackNormalGeometry );
    connect( m_window, &QWindow::widthChanged, this, trackNormalGeometry );
    connect( m_window, &QWindow::heightChanged, this, trackNormalGeometry );
    // a window started minimized (a shortcut "Run: Minimized") is restored at the same geometry: no
    // size or position change says when its borders can be measured (only them: the geometry of a
    // window between two states is not its normal one)
    const auto trackBorders = [this]()
    {
        QMetaObject::invokeMethod(this, [this]()
        {
            if (shownNormal(m_window))
                m_extraBorders = extraBorders(m_window);
        }, Qt::QueuedConnection);
    };
    connect( m_window, &QWindow::windowStateChanged, this, trackBorders );
    connect( m_window, &QWindow::visibleChanged, this, trackBorders );

    // this needs to be called asynchronously
    // otherwise QQuickWidget won't initialize properly
    QMetaObject::invokeMethod(this, [this]()
    {
        WindowStateHolder::holdOnTop( m_window,  WindowStateHolder::INTERFACE, m_mainCtx->isInterfaceAlwaysOnTop() );

        if (m_mainCtx->isHideAfterCreation())
            m_window->hide();
    }, Qt::QueuedConnection);

    /* "Show the file name in the title bar" of the settings, at once */
    const auto updateTitle = [this]()
    {
        if( !m_window )
            return;
        disconnect( m_titleConnection );
        if( m_mainCtx->nameInTitle() )
        {
            m_window->setTitle( THEMIM->getName() );
            m_titleConnection = connect( THEMIM, &PlayerController::nameChanged,
                                         m_window, &QWindow::setTitle );
        }
        else
            m_window->setTitle( QString() );
    };
    updateTitle();
    connect( m_mainCtx, &MainCtx::nameInTitleChanged, this, updateTitle );

    /* The screen of the window, and that screen's own settings (another
     * resolution, another scale of the system): "Interface size" on
     * Automatic follows them */
    const auto followScreen = [this]()
    {
        disconnect( m_screenConnections[0] );
        disconnect( m_screenConnections[1] );
        disconnect( m_screenConnections[2] );
        if (QScreen *current = m_window ? m_window->screen() : nullptr)
        {
            m_screenConnections[0] = connect( current, &QScreen::geometryChanged,
                                              m_mainCtx, &MainCtx::updateIntfScaleFactor );
            m_screenConnections[1] = connect( current, &QScreen::logicalDotsPerInchChanged,
                                              m_mainCtx, &MainCtx::updateIntfScaleFactor );
            m_screenConnections[2] = connect( current, &QScreen::physicalSizeChanged,
                                              m_mainCtx, &MainCtx::updateIntfScaleFactor );
        }
        m_mainCtx->updateIntfScaleFactor();
    };
    connect( m_window, &QWindow::screenChanged, this, followScreen );
    followScreen();

    const auto updateMinimumSize = [this]()
    {
        if (m_mainCtx->isMinimalView())
        {
            m_window->setMinimumSize({128, 16});
            return;
        }

        int margin = m_mainCtx->windowExtendedMargin() * 2;
        int width = 320 + margin;
        int height = 360 + margin;

        double intfScaleFactor = m_mainCtx->getIntfScaleFactor();
        int scaledWidth = std::ceil( intfScaleFactor * width );
        int scaledHeight = std::ceil( intfScaleFactor * height );

        // (never more than the screen holds: at the largest sizes of the
        // interface on a small screen the window could not be made to fit)
        QSize minimum(scaledWidth, scaledHeight);
        if (const QScreen *current = m_window->screen())
            minimum = minimum.boundedTo( current->availableGeometry().size() );
        m_window->setMinimumSize( minimum );
        // a window made larger by its smallest size (a larger interface)
        // stays on its screen
        if (const QScreen *current = m_window->screen())
        {
            if (!(m_window->windowStates() & (Qt::WindowMaximized | Qt::WindowFullScreen | Qt::WindowMinimized)))
            {
                const QRect now = m_window->geometry();
                const QRect grown( now.topLeft(), now.size().expandedTo( minimum ) );
                if (grown != now)
                    m_window->setGeometry( ScreenFit::fitted( grown, current->availableGeometry(),
                                                              m_window->frameMargins() ) );
            }
        }
    };
    connect( m_mainCtx, &MainCtx::intfScaleFactorChanged, this, updateMinimumSize );
    connect( m_mainCtx, &MainCtx::windowExtendedMarginChanged, this, updateMinimumSize );
    connect( m_mainCtx, &MainCtx::mainInterfaceModesChanged, this, updateMinimumSize );
    m_mainCtx->updateIntfScaleFactor();
    updateMinimumSize();

    m_mainCtx->onWindowVisibilityChanged(m_window->visibility());
    connect( m_window, &QWindow::visibilityChanged,
             m_mainCtx, &MainCtx::onWindowVisibilityChanged);

    connect( m_mainCtx, &MainCtx::askBoss,
             this, &InterfaceWindowHandler::setBoss, Qt::QueuedConnection  );
    connect( m_mainCtx, &MainCtx::askRaise,
             this, &InterfaceWindowHandler::setRaise, Qt::QueuedConnection  );

    connect( m_mainCtx, &MainCtx::interfaceAlwaysOnTopChanged,
             this, &InterfaceWindowHandler::setInterfaceAlwaysOnTop);

    connect( m_mainCtx, &MainCtx::floatingPipChanged,
             this, &InterfaceWindowHandler::setFloatingPip);
    connect( m_mainCtx, &MainCtx::videoSourceSizeChanged,
             this, &InterfaceWindowHandler::fitPipToVideo);
    // The video ended in the small window: the window comes back. Looked at
    // again a moment later: another video track takes the video away and
    // gives it back
    // (counted from the last time the video went)
    m_pipEndTimer.setSingleShot(true);
    m_pipEndTimer.setInterval(500);
    connect( &m_pipEndTimer, &QTimer::timeout, this, [this]()
    {
        if (!m_pip.active || m_mainCtx->hasEmbededVideo())
            return;
        m_pipEnded = true;
        m_mainCtx->setFloatingPip(false);
        m_pipEnded = false;
    });
    connect( m_mainCtx, &MainCtx::hasEmbededVideoChanged, this, [this](bool embed)
    {
        if (embed)
            m_pipEndTimer.stop();
        else if (m_pip.active)
            m_pipEndTimer.start();
    });

    connect( m_mainCtx, &MainCtx::setInterfaceFullScreen,
             this, &InterfaceWindowHandler::setInterfaceFullScreen);

    connect( m_mainCtx, &MainCtx::toggleWindowVisibility,
             this, &InterfaceWindowHandler::toggleWindowVisibility);

    connect( m_mainCtx, &MainCtx::setInterfaceVisibible,
             this, &InterfaceWindowHandler::setInterfaceVisible);

    connect(this, &InterfaceWindowHandler::incrementIntfUserScaleFactor,
            m_mainCtx, &MainCtx::incrementIntfUserScaleFactor);

    connect( m_mainCtx, &MainCtx::useClientSideDecorationChanged,
             this, &InterfaceWindowHandler::updateCSDWindowSettings );

    connect(m_mainCtx, &MainCtx::requestInterfaceMaximized,
            this, &InterfaceWindowHandler::setInterfaceMaximized);

    connect(m_mainCtx, &MainCtx::requestInterfaceNormal,
            this, &InterfaceWindowHandler::setInterfaceNormal);

    connect(m_mainCtx, &MainCtx::requestInterfaceMinimized,
            this, &InterfaceWindowHandler::setInterfaceMinimized);

    connect(this, &InterfaceWindowHandler::kc_pressed,
            m_mainCtx, &MainCtx::kc_pressed);

    const auto dem = DialogErrorModel::getInstance(); // expected to be already created
    assert(dem);
    connect(dem, &DialogErrorModel::rowsInserted, this, [w = QPointer(m_window)]() {
        if (Q_LIKELY(w))
            w->alert(0);
    });

    // a whole step of the wheel taken (see eventFilter): the subtitles'
    // size over the video, the interface's zoom elsewhere (Settings ›
    // Shortcuts: Ctrl+wheel for both by default)
    connect(
        &m_wheelAccumulator, &WheelToVLCConverter::vlcWheelKey,
        this, [this] (int vlcKey) {
            m_mainCtx->wheelKeyAction(vlcKey, m_wheelPosition, true);
    });

    m_player = THEMIM;
    m_spaceHoldTimer.setSingleShot(true);
    m_spaceHoldTimer.setInterval(PlayerController::SpeedHoldDelay);
    connect(&m_spaceHoldTimer, &QTimer::timeout, this, [this]() {
        if (m_spaceTapPending && canTakeSpace()
            && m_player && m_player->beginSpeedHold(PlayerController::KeyboardSpeedHold))
            m_spaceTapPending = false;
    });
    connect(THEMIM, &PlayerController::inputChanged, this, &InterfaceWindowHandler::cancelSpaceHold);
    connect(THEMIM, &PlayerController::playingStateChanged, this, &InterfaceWindowHandler::cancelSpaceHold);
    connect(m_mainCtx, &MainCtx::mainInterfaceModesChanged, this, &InterfaceWindowHandler::cancelSpaceHold);
    connect(m_mainCtx, &MainCtx::useGlobalShortcutsChanged, this, [this](bool enabled) {
        if (!enabled)
            cancelSpaceHold();
    });
    connect(m_window, &QWindow::focusObjectChanged, this, [this]() {
        // Only while Space is held: the window also emits this as it is
        // destroyed (VLC quitting), when the compositor and the focused item
        // are being destroyed and must not be read (a segfault on Linux)
        if ((m_spacePressed || m_spaceTapPending) && focusedItemTakesKeys())
            cancelSpaceHold();
    });
    connect(m_window, &QWindow::activeChanged, this, [this]() {
        if (!m_window->isActive())
        {
            cancelSpaceHold();
            m_spacePressed = false;
        }
    });

    m_window->installEventFilter(this);
}

InterfaceWindowHandler::~InterfaceWindowHandler()
{
    cancelSpaceHold();
    m_window->removeEventFilter(this);
    /* Save this size */
    if (!m_besideFirstWindow && getSettings()->value("redesign/remember-window-geometry", true).toBool())
    {
        // maximized (or full screen, minimized): the geometry it had before,
        // to get back to once restored maximized
        const bool zoomed = m_window->windowStates() & (Qt::WindowMaximized | Qt::WindowFullScreen | Qt::WindowMinimized);
        if (!zoomed && (m_window->isVisible() || m_extraBorders.isNull()))
            m_extraBorders = extraBorders(m_window);
        // (closed as the small window of "Picture in Picture": the window before it)
        const bool kept = zoomed && m_normalGeometry.isValid();
        const QRect geometry = m_pip.active ? m_pip.geometry : kept ? m_normalGeometry : m_window->geometry();
        // (the rectangle given at the start has its borders already)
        const bool framed = m_pip.active ? m_pip.framed : (kept && m_normalFramed);
        const QRect saved = framed ? geometry : geometry.marginsAdded(m_extraBorders);
        const bool maximized = m_pip.active ? m_pip.maximized
                                            : bool(m_window->windowStates() & Qt::WindowMaximized);
        msg_Dbg(p_intf, "window place saved: %d,%d %dx%d%s%s", saved.x(), saved.y(), saved.width(), saved.height(),
                maximized ? ", maximized" : "", framed ? " (as given at the start)" : "");
        QVLCTools::saveWindowPosition(getSettings(), m_window, saved, maximized);
    }
    assert(qApp);
    if (!qApp->property("isDying").toBool())
    {
        // If application is dying, we don't need to adjust the state
        WindowStateHolder::holdOnTop( m_window,  WindowStateHolder::INTERFACE, false );
        WindowStateHolder::holdFullscreen( m_window,  WindowStateHolder::INTERFACE, false );
    }
}

void InterfaceWindowHandler::updateCSDWindowSettings()
{
#ifdef Q_OS_MACOS
    macos_titlebar::apply(m_window, m_mainCtx->useClientSideDecoration());
    updateWindowButtonsInset();
#else
    m_window->setFlag(Qt::FramelessWindowHint, m_mainCtx->useClientSideDecoration());
#endif
}

void InterfaceWindowHandler::updateWindowButtonsInset()
{
    // (after AppKit placed the buttons: later)
    QMetaObject::invokeMethod(this, [this]()
    {
        if (!m_window)
            return;
        const QMargins inset = macos_titlebar::buttonsInset(m_window);
        // (the macOS launch test looks for it: extras/juxtopposed/ci/macos-smoke.sh)
        if (inset != QMargins() && inset != m_mainCtx->windowButtonsInset())
            msg_Dbg(p_intf, "unified title bar: the traffic lights take %d px on the left, %d on the right",
                    inset.left(), inset.right());
        m_mainCtx->setWindowButtonsInset(inset);
    }, Qt::QueuedConnection);
}

bool InterfaceWindowHandler::eventFilter(QObject*, QEvent* event)
{
#ifdef Q_OS_MACOS
    switch ( event->type() )
    {
    // the native window made (or made again), shown, or out of full screen:
    // the unified title bar on it (it does nothing when it already is)
    case QEvent::PlatformSurface:
        if (static_cast<QPlatformSurfaceEvent *>(event)->surfaceEventType()
            != QPlatformSurfaceEvent::SurfaceCreated)
            break;
        Q_FALLTHROUGH();
    case QEvent::Show:
    case QEvent::WindowStateChange:
        QMetaObject::invokeMethod(this, [this]() { updateCSDWindowSettings(); }, Qt::QueuedConnection);
        break;
    default:
        break;
    }
#endif
    switch ( event->type() )
    {
    case QEvent::WindowStateChange:
    {
        QWindowStateChangeEvent *windowStateChangeEvent = static_cast<QWindowStateChangeEvent*>(event);
        Qt::WindowStates newState = m_window->windowStates();
        Qt::WindowStates oldState = windowStateChangeEvent->oldState();

        /* b_maximizedView stores if the window was maximized before entering fullscreen.
         * It is set when entering maximized mode, unset when leaving it to normal mode.
         * Upon leaving full screen, if b_maximizedView is set,
         * the window should be maximized again. */
        if( newState & Qt::WindowMaximized &&
            !( oldState & Qt::WindowMaximized ) )
            m_maximizedView = true;

        if( !( newState & Qt::WindowMaximized ) &&
            oldState & Qt::WindowMaximized ) //FIXME && !b_videoFullScreen )
            m_maximizedView = false;

        if( !( newState & Qt::WindowFullScreen ) &&
            oldState & Qt::WindowFullScreen &&
            m_maximizedView )
        {
            setInterfaceMaximized();
            return false;
        }

        if( newState & Qt::WindowMinimized )
        {
            // (not after the boss key: it paused by itself, and that pause stays when the window is back)
            if( !( oldState & Qt::WindowMinimized ) && m_player && !m_bossPaused &&
                var_InheritBool( p_intf, "qt-pause-minimized" ) )
                m_player->pauseForMinimize();
        }
        else if( oldState & Qt::WindowMinimized && m_player )
        {
            if( !m_bossPaused )
                m_player->resumeFromMinimize();
            m_bossPaused = false;
        }
        break;
    }
    case QEvent::KeyPress:
    {
        QKeyEvent * keyEvent = static_cast<QKeyEvent *> (event);

        // (-vv) what a key from a device or a program came as, and where it
        // went: compared with the hotkey line of MainCtx::sendHotkey. Not
        // which key while a text field or a dialog (its first key goes to
        // its field) has it
        {
            QQuickItem *focus = p_intf->p_compositor->activeFocusItem();
            const bool typing = m_mainCtx->shortcutsHeld()
                || (focus && (focus->inherits("QQuickTextInput") || focus->inherits("QQuickTextEdit")));
            if (typing)
                msg_Dbg(p_intf, "key press in a text field or a dialog");
            else
                msg_Dbg(p_intf, "key press: key 0x%x, modifiers 0x%x, native key 0x%x, scan code 0x%x%s, focus on %s",
                        static_cast<unsigned>(keyEvent->key()), static_cast<unsigned>(keyEvent->modifiers().toInt()),
                        keyEvent->nativeVirtualKey(), keyEvent->nativeScanCode(),
                        keyEvent->isAutoRepeat() ? " (repeat)" : "",
                        focus ? focus->metaObject()->className() : "nothing");
        }

        // a held Enter acts once: its repeats would open or play whatever
        // the page it opened puts the focus on (a text field still takes
        // them: new lines; the windows of their own get theirs as before)
        if ((keyEvent->key() == Qt::Key_Return || keyEvent->key() == Qt::Key_Enter)
            && keyEvent->isAutoRepeat())
        {
            QQuickItem *item = p_intf->p_compositor->activeFocusItem();
            if (item && (item->inherits("QQuickTextInput") || item->inherits("QQuickTextEdit")))
                break;
            event->accept();
            return true;
        }

        if (keyEvent->key() == Qt::Key_Space)
        {
            const bool takeSpace = keyEvent->modifiers() == Qt::NoModifier
                && canTakeSpace()
                && matchesHotkey(VLC_OBJECT(p_intf), "play-pause", qtEventToVLCKey(keyEvent));
            if (keyEvent->isAutoRepeat())
            {
                if (m_spacePressed || takeSpace)
                {
                    // (the hotkeys' key: not the controls in full screen)
                    m_mainCtx->keyHeldForHotkeys();
                    event->accept();
                    return true;
                }
            }
            else
            {
                cancelSpaceHold();
                m_spacePressed = takeSpace;
                if (takeSpace)
                {
                    // played or paused as it is released, a hold speeds up:
                    // the hotkeys' key all the same (PlayerView.qml)
                    m_mainCtx->keyHeldForHotkeys();
                    m_spaceTapPending = true;
                    m_spaceHoldTimer.start();
                    event->accept();
                    return true;
                }
            }
        }

        /* easter eggs sequence handling */
        if ( keyEvent->key() == kc[ i_kc_offset ] )
            i_kc_offset++;
        else
            i_kc_offset = 0;

        if ( i_kc_offset == ARRAY_SIZE( kc ) )
        {
            i_kc_offset = 0;
            emit kc_pressed();
        }

        // The window's own fullscreen (entered without a video: the title
        // bar's button in the library or for music, F11) is not the video's,
        // which the fullscreen keys drive: let them leave it too, from any
        // view (the library gives its keys to its pages, not to the
        // hotkeys). In fullscreen the title bar and its button are hidden,
        // so without this only F11 got out of it. Not while a text field or
        // a focused item takes the keys: "f" or Esc in the search are its own.
        // (The video's: the video holds this window fullscreen, with or
        // without a picture (between two videos; "f" pressed after a video
        // ended), or it is fullscreen in a window of its own. The player's
        // flag alone says neither: it stays on when a fullscreen video ends,
        // and the first Esc of the window's next fullscreen was spent on
        // clearing it.)
        if (m_mainCtx->getUseGlobalShortcuts()
            && m_window && m_window->visibility() == QWindow::FullScreen
            && !WindowStateHolder::holdsFullscreen(m_window, WindowStateHolder::VIDEO)
            && !(p_intf->p_mainPlayerController
                 && p_intf->p_mainPlayerController->hasVideoOutput()
                 && p_intf->p_mainPlayerController->isFullscreen())
            && !focusedItemTakesKeys()
            && isFullscreenKey(VLC_OBJECT(p_intf), qtEventToVLCKey(keyEvent)))
        {
            // (a repeat is taken and does nothing: F or Esc held after its
            // press went elsewhere, to the hotkeys or to a field that closed,
            // left the window's own fullscreen too. F11 is not seen here:
            // its shortcut takes the key, repeats included)
            if (!keyEvent->isAutoRepeat())
                setInterfaceFullScreen(false);
            event->accept();
            return true;
        }

        // Live TV over the video: its keys first, before the hotkeys and the
        // focused item (Page Up and Down change the channel, Backspace goes
        // back to the last one, not to the previous page)
        if (m_mainCtx->getUseGlobalShortcuts() && m_mainCtx->preferHotkeys()
            && !focusedItemTakesKeys()
            && m_mainCtx->keyTakenBeforeHotkeys(keyEvent->key(), keyEvent->modifiers()))
        {
            event->accept();
            return true;
        }

        // "Picture in Picture" of Settings > Shortcuts: from anywhere in the
        // window
        if (m_mainCtx->getUseGlobalShortcuts() && !focusedItemTakesKeys()
            && m_mainCtx->takePipKey(qtEventToVLCKey(keyEvent), keyEvent->isAutoRepeat()))
        {
            event->accept();
            return true;
        }

        // The keys of the subtitles' size (Ctrl+0...) while the hotkeys
        // play the video: done by the interface, which shows the size (VLC's
        // hotkeys would change it unseen); the keys given to the interface's
        // zoom in Settings › Shortcuts: from anywhere, as Ctrl+wheel (not
        // while a text field or a focused item takes the keys)
        if (m_mainCtx->getUseGlobalShortcuts() && !focusedItemTakesKeys()
            && m_mainCtx->takeSizeKey(qtEventToVLCKey(keyEvent), m_mainCtx->preferHotkeys()))
        {
            event->accept();
            return true;
        }

        // The library: Play/Pause (Space) plays and pauses while the item with
        // the keyboard has it from a click. A button keeps it after its menu
        // or dialog closes, and Space opened the menu again (#124). The item
        // of keyboard navigation (its frame shown) and text fields keep it
        if (m_mainCtx->getUseGlobalShortcuts()
            && !m_mainCtx->preferHotkeys() && !m_mainCtx->isMinimalView()
            && keyEvent->modifiers() == Qt::NoModifier
            && !focusedItemTakesKeys() && !focusInPopup()
            && !m_mainCtx->keyGoesBeforeHotkeys(keyEvent->key(), keyEvent->modifiers())
            && matchesHotkey(VLC_OBJECT(p_intf), "play-pause", qtEventToVLCKey(keyEvent)))
        {
            if (!keyEvent->isAutoRepeat())
                m_mainCtx->sendHotkey(static_cast<Qt::Key> (keyEvent->key()), keyEvent->modifiers());
            event->accept();
            return true;
        }

        if (applyKeyEvent(keyEvent) == false)
            return false;

        m_mainCtx->sendHotkey(static_cast<Qt::Key> (keyEvent->key()), keyEvent->modifiers(),
                              keyEvent->isAutoRepeat());

        return true;
    }
    case QEvent::KeyRelease:
    {
        auto *keyEvent = static_cast<QKeyEvent *>(event);
        if (keyEvent->key() == Qt::Key_Space && m_spacePressed)
        {
            if (!keyEvent->isAutoRepeat())
            {
                const bool tap = m_spaceTapPending && canTakeSpace();
                m_spacePressed = false;
                cancelSpaceHold();
                if (tap)
                    m_mainCtx->sendHotkey(Qt::Key_Space, Qt::NoModifier);
            }
            event->accept();
            return true;
        }
        return applyKeyEvent(keyEvent);
    }
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick:
        // (#361) the mouse's side buttons while the shortcuts editor waits for a key
        if (takeCaptureButton(m_mainCtx, event))
            return true;
        break;
    case QEvent::Wheel:
    {
        QWheelEvent* wheelEvent = static_cast<QWheelEvent*>(event);
        // With a modifier, the wheel's key (its direction, up or down) may
        // size the subtitles or zoom the interface: taken here, before the
        // items and the video (a list scrolls with Shift, the hotkeys of
        // VLC have the other keys of the wheel)
        if ((wheelEvent->modifiers() & ~Qt::KeyboardModifiers(Qt::KeypadModifier)) != Qt::NoModifier)
        {
            QPoint delta = wheelEvent->angleDelta();
            if (wheelEvent->inverted())
                delta = -delta;
            const int vertical = qAbs(delta.y()) >= qAbs(delta.x()) ? delta.y() : 0;
            const int vlcKey = vertical == 0 ? 0
                             : qtKeyModifiersToVLC(*wheelEvent)
                               | (vertical > 0 ? KEY_MOUSEWHEELUP : KEY_MOUSEWHEELDOWN);
            if (m_mainCtx->wheelKeyAction(vlcKey, wheelEvent->position(), false))
            {
                m_wheelPosition = wheelEvent->position();
                m_wheelAccumulator.wheelEvent(wheelEvent);
                wheelEvent->accept();
                return true;
            }
        }
        break;
    }
    case QEvent::Close:
    {
#if QT_VERSION < QT_VERSION_CHECK(6, 9, 0)
        // Before Qt 6.9.0, `QWindow`'s `wl_surface` gets deleted when `QWindow::hide()` is called.
        static bool platformIsWayland = []() {
            assert(qGuiApp);
            return qGuiApp->platformName().startsWith(QLatin1String("wayland"));
        }();

        if (!platformIsWayland)
            setInterfaceHiden();
#else
        setInterfaceHiden();
#endif

        if (var_InheritBool(p_intf, "qt-close-to-system-tray"))
        {
            if (const QSystemTrayIcon* const sysTrayIcon = m_mainCtx->getSysTray())
            {
                if (sysTrayIcon->isSystemTrayAvailable() && sysTrayIcon->isVisible())
                {
#if QT_VERSION < QT_VERSION_CHECK(6, 9, 0)
                    if (platformIsWayland)
                        setInterfaceHiden();
#endif
                    event->ignore();
                    return true;
                }
            }
        }

        m_mainCtx->onWindowClose(m_window);
        event->ignore();
        return true;
    }
    case QEvent::DevicePixelRatioChange:
    {
        m_mainCtx->intfDevicePixelRatioChanged();
    }

    default:
        break;
    }

    return false;
}

void InterfaceWindowHandler::onVideoEmbedChanged(bool embed)
{
    if (embed)
    {
        m_interfaceGeometry = m_window->geometry();
    }
    else if (!m_interfaceGeometry.isNull())
    {
        m_window->setGeometry(m_interfaceGeometry);
        m_interfaceGeometry = QRect();
    }
}


void InterfaceWindowHandler::toggleWindowVisibility(bool _requestActivate)
{
    switch ( m_window->visibility() )
    {
    case QWindow::Hidden:
        /* If hidden, show it */
        setInterfaceShown();
        if (_requestActivate)
            requestActivate();
        break;
    case QWindow::Minimized:
        restoreInterfaceFromMinimized();
        if (_requestActivate)
            requestActivate();
        break;
    default:
        setInterfaceHiden();
        break;
    }
}


void InterfaceWindowHandler::setInterfaceVisible(bool visible, bool _requestActivate)
{
    if (visible)
    {
        switch ( m_window->visibility() )
        {
        case QWindow::Hidden:
            setInterfaceShown();
            if (_requestActivate)
                requestActivate();
            break;
        case QWindow::Minimized:
            restoreInterfaceFromMinimized();
            if (_requestActivate)
                requestActivate();
            break;
        default:
            break;
        }
    }
    else
    {
        setInterfaceHiden();
    }
}


void InterfaceWindowHandler::setFullScreen( bool fs )
{
    // fullscreen asked of the small window of "Picture in Picture": of the
    // window it was
    if (fs && m_pip.active)
        m_mainCtx->setFloatingPip(false);
    WindowStateHolder::holdFullscreen(m_window, WindowStateHolder::INTERFACE, fs);
}

void InterfaceWindowHandler::setInterfaceFullScreen( bool fs )
{
    setFullScreen(fs);
    emit interfaceFullScreenChanged( fs );
}

void InterfaceWindowHandler::setRaise()
{
    assert(m_window);

    switch ( m_window->visibility() )
    {
    case QWindow::Hidden:
        /* If hidden, show it */
        setInterfaceShown();
        break;
    case QWindow::Minimized:
        restoreInterfaceFromMinimized();
        break;
    default:
        break;
    }

    requestActivate();
    m_window->raise();
}

void InterfaceWindowHandler::setBoss()
{
    THEMPL->pause();
    if( m_mainCtx->getSysTray() )
    {
        setInterfaceHiden();
    }
    else
    {
        m_bossPaused = true;
        setInterfaceMinimized();
    }
}

void InterfaceWindowHandler::setInterfaceHiden()
{
#if QT_VERSION < QT_VERSION_CHECK(6, 9, 0)
    // `CompositorWayland` depends on the promise that the window resources are not deleted.
    // Window's `wl_surface` gets deleted when the window gets hidden before Qt 6.9.0. So,
    // here we should inhibit hiding the window. Note that intercepting `QEvent::hide` does
    // not make it possible to inhibit hiding the window.
    assert(p_intf);
    assert(p_intf->p_compositor);
    static bool inhibitHide = [intf = p_intf]() {
        assert(qGuiApp);
        // type() == WaylandCompositor is not used because any video embedding methodology may
        // depend on window resources:
        const bool ret = qGuiApp->platformName().startsWith(QLatin1String("wayland")) &&
                         (intf->p_compositor && (intf->p_compositor->type() != vlc::Compositor::DummyCompositor));
        if (ret)
            msg_Warn(intf, "In this configuration, the interface window can not get hidden.");
        return ret;
    }();

    if (inhibitHide)
    {
        // Instead of doing nothing, minimize the window:
        setInterfaceMinimized();
        return;
    }
#endif

    m_window->hide();
}

void InterfaceWindowHandler::setInterfaceShown()
{
    m_window->setVisible(true);
}

void InterfaceWindowHandler::setInterfaceMinimized()
{
    setWindowState(m_window, Qt::WindowMinimized);
}

void InterfaceWindowHandler::restoreInterfaceFromMinimized()
{
    m_window->setWindowStates(m_window->windowStates() & ~Qt::WindowMinimized);
}

void InterfaceWindowHandler::setInterfaceMaximized()
{
    setWindowState(m_window, Qt::WindowMaximized);
}

void InterfaceWindowHandler::setInterfaceNormal()
{
    m_window->showNormal();
}


void InterfaceWindowHandler::requestActivate()
{
    m_window->requestActivate();
}

void InterfaceWindowHandler::setInterfaceAlwaysOnTop( bool on_top )
{
    WindowStateHolder::holdOnTop(m_window, WindowStateHolder::INTERFACE, on_top);
}

// The place of the small window of "Picture in Picture": where it was left
// the last time while that still is on the screen, else the corner at the
// bottom on the right (ScreenFit::pipGeometry), in the shape of this video
QRect InterfaceWindowHandler::pipGeometry() const
{
    const QRect area = m_window->screen()->availableGeometry();
    // (the window's own around what is seen of it: client side shadows)
    const int margin = int(m_mainCtx->windowExtendedMargin());
    const QSize video = m_mainCtx->videoSourceSize();
    const QRect place = ScreenFit::reachable(m_pipGeometry, area)
        ? m_pipGeometry
        : ScreenFit::pipGeometry(area, video).marginsAdded( QMargins(margin, margin, margin, margin) );
    return ScreenFit::fitted( ScreenFit::withVideoShape(place, video, margin), area, m_window->frameMargins() );
}

// Another video in the small window: its shape follows
void InterfaceWindowHandler::fitPipToVideo()
{
    if (!m_pip.placed || (m_window->windowStates() & (Qt::WindowMaximized | Qt::WindowFullScreen)))
        return;
    m_window->setGeometry( ScreenFit::fitted(
        ScreenFit::withVideoShape(m_window->geometry(), m_mainCtx->videoSourceSize(),
                                  int(m_mainCtx->windowExtendedMargin())),
        m_window->screen()->availableGeometry(), m_window->frameMargins() ) );
}

// The small window takes its place once the window is neither fullscreen nor
// maximized: leaving them can take the platform a moment
void InterfaceWindowHandler::placePip()
{
    if (!m_pip.active)
        return;
    const Qt::WindowStates states = m_window->windowStates();
    if (states & (Qt::WindowMaximized | Qt::WindowFullScreen))
    {
        // (connected first, and queued: some platforms change the state at once)
        connect( m_window, &QWindow::windowStateChanged, this, &InterfaceWindowHandler::placePip,
                 static_cast<Qt::ConnectionType>(Qt::QueuedConnection | Qt::SingleShotConnection) );
        if (states & Qt::WindowFullScreen)
            m_mainCtx->exitFullscreen();
        else
            m_window->showNormal();
        return;
    }
    m_window->setGeometry( pipGeometry() );
    m_pip.placed = true;
}

void InterfaceWindowHandler::setFloatingPip( bool on )
{
    const Qt::WindowStates states = m_window->windowStates();
    const bool zoomed = states & (Qt::WindowMaximized | Qt::WindowFullScreen);
    if (on)
    {
        m_pip.active = true;
        m_pip.placed = false;
        m_pip.geometry = (zoomed && m_normalGeometry.isValid()) ? m_normalGeometry : m_window->geometry();
        m_pip.framed = zoomed && m_normalGeometry.isValid() && m_normalFramed;
        m_pip.maximized = states & Qt::WindowMaximized;
        m_pip.minimal = m_mainCtx->isMinimalView();
        m_pip.videoFullScreen = WindowStateHolder::holdsFullscreen(m_window, WindowStateHolder::VIDEO);
        m_pip.interfaceFullScreen = WindowStateHolder::holdsFullscreen(m_window, WindowStateHolder::INTERFACE);
        m_mainCtx->setMinimalView(true);
        WindowStateHolder::holdOnTop(m_window, WindowStateHolder::PIP, true);
        placePip();
        return;
    }

    m_pip.active = false;
    const bool above = WindowStateHolder::holdOnTop(m_window, WindowStateHolder::PIP, false);
    // The video ended while another application is worked in: the window
    // comes back behind the other windows ("no longer above them" leaves it
    // in front of them), and neither maximized nor in fullscreen, which
    // would take the keyboard from that application. (Kept above the others
    // by "Always on top": where that puts it.) Only when the video ended:
    // asked for by a key, a menu, a global hotkey or a remote control, the
    // window comes back as it was, wherever the request came from.
    const bool away = m_pipEnded && !applicationInFront();
    if (away && !above)
        m_window->lower();
    // (the small window's place for the next time, read before the controls
    // come back: they make a window that is too low for them higher)
    if (m_pip.placed && !zoomed)
        m_pipGeometry = m_window->geometry();
    m_mainCtx->setMinimalView(m_pip.minimal);
    // (asked back before the window had left its fullscreen: it never was
    // the small one, and has its place to go back to)
    if (m_pip.placed)
    {
        // (the rectangle given at the start of a session spent maximized:
        // the window's borders are known now, and go out of it)
        if (m_pip.framed)
            m_pip.geometry = m_pip.geometry.marginsRemoved(shownNormal(m_window) ? extraBorders(m_window)
                                                                                 : m_extraBorders);
        // (the small window maximized by hand: a window again first)
        if (zoomed)
            m_window->showNormal();
        msg_Dbg(p_intf, "Picture in Picture left: the window back at %d,%d %dx%d%s", m_pip.geometry.x(),
                m_pip.geometry.y(), m_pip.geometry.width(), m_pip.geometry.height(),
                m_pip.framed ? " (its borders taken out)" : "");
        m_window->setGeometry(m_pip.geometry);
        m_normalGeometry = m_pip.geometry;
        m_normalFramed = false;
    }
    m_pip.placed = false;
    if (away)
        return;
    if (m_pip.maximized && !(m_window->windowStates() & Qt::WindowFullScreen))
        setInterfaceMaximized();
    // (fullscreen again for a video that still plays)
    PlayerController *player = p_intf->p_mainPlayerController;
    if (m_pip.videoFullScreen && player && m_mainCtx->hasEmbededVideo())
        player->setFullscreen(true);
    if (m_pip.interfaceFullScreen)
        setInterfaceFullScreen(true);
}

// Functions private

// Whether vlcKey is a key of "toggle fullscreen" or "leave fullscreen", as
// the user set them
static bool matchesHotkey(vlc_object_t *obj, const char *action, int vlcKey)
{
    uint_fast32_t *keycodes = nullptr;
    const size_t count = vlc_actions_get_keycodes(obj, action, false, &keycodes);
    const bool bound = count && std::find(keycodes, keycodes + count,
                                        static_cast<uint_fast32_t>(vlcKey)) != keycodes + count;
    std::free(keycodes);
    return bound;
}

static bool isFullscreenKey(vlc_object_t *obj, int vlcKey)
{
    return matchesHotkey(obj, "toggle-fullscreen", vlcKey)
        || matchesHotkey(obj, "leave-fullscreen", vlcKey);
}

bool InterfaceWindowHandler::canTakeSpace() const
{
    return m_mainCtx->getUseGlobalShortcuts() && m_mainCtx->hasEmbededVideo()
        && (m_mainCtx->preferHotkeys() || m_mainCtx->isMinimalView())
        && !focusedItemTakesKeys()
        && !m_mainCtx->keyGoesBeforeHotkeys(Qt::Key_Space, Qt::NoModifier)
        && m_player && m_player->canHoldSpeed();
}

void InterfaceWindowHandler::cancelSpaceHold()
{
    m_spaceHoldTimer.stop();
    m_spaceTapPending = false;
    // (from the destructor and the window's signals as VLC quits: the player may be gone)
    if (m_player)
        m_player->endSpeedHold(PlayerController::KeyboardSpeedHold);
}

bool InterfaceWindowHandler::applyKeyEvent(QKeyEvent * event) const
{
    if (!m_mainCtx->getUseGlobalShortcuts())
        return false;

    int key = event->key();

    // NOTE: We have to make sure tab and backtab are never used as hotkeys. When browsing the
    //       MediaLibrary, we let the view handle the navigation keys.
    if (key == Qt::Key_Tab || key == Qt::Key_Backtab
        || (!m_mainCtx->preferHotkeys() && !m_mainCtx->isMinimalView()))
    {
        return false;
    }

    // NOTE: The design (onboarding) teaches Q for the queue and L for the library. Let the
    //       player view handle them as long as no VLC hotkey uses them.
    if ((key == Qt::Key_Q || key == Qt::Key_L) && event->modifiers() == Qt::NoModifier
        && m_mainCtx->isHotkeyFree(static_cast<Qt::Key>(key), event->modifiers()))
    {
        return false;
    }

    if (focusedItemTakesKeys())
        return false;

    // NOTE: Live TV over the video: the keys of its list of channels go to the list
    //       (its own keys were taken in eventFilter); the others stay hotkeys.
    if (m_mainCtx->keyGoesBeforeHotkeys(key, event->modifiers()))
        return false;

    event->accept();

    return true;
}

bool InterfaceWindowHandler::focusInPopup() const
{
    for (QQuickItem *item = p_intf->p_compositor->activeFocusItem(); item; item = item->parentItem())
    {
        if (item->inherits("QQuickPopupItem") || item->inherits("QQuickOverlay"))
            return true;
    }
    return false;
}

bool InterfaceWindowHandler::focusedItemTakesKeys() const
{
    QQuickItem * item = p_intf->p_compositor->activeFocusItem();

    // NOTE: When the item has visual focus we let it handle the key. When the item does not
    //       inherit from QQuickControl we have to declare the 'visualFocus' property ourselves.
    if (item)
    {
        // Mouse focus is enough for text input; visualFocus only covers keyboard navigation.
        if (item->inherits("QQuickTextInput") || item->inherits("QQuickTextEdit"))
            return true;

        QVariant visualFocus = QQmlProperty::read(item, "visualFocus", qmlContext(item));
        if (visualFocus.isValid())
        {
            if (visualFocus.toBool())
                return true;
        }
    }

    return false;
}
