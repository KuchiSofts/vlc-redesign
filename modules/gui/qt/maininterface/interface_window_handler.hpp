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
#ifndef INTERFACEWINDOWHANDLER_H
#define INTERFACEWINDOWHANDLER_H

#include "qt.hpp"

#include <QObject>
#include <QWindow>
#include <QPointer>
#include <QTimer>
#include "util/vlchotkeyconverter.hpp"

class MainCtx;
class PlayerController;
class InterfaceWindowHandler : public QObject
{
    Q_OBJECT
public:
    explicit InterfaceWindowHandler(qt_intf_t *_p_intf, MainCtx* mainCtx, QWindow* window, QObject *parent = nullptr);
    virtual ~InterfaceWindowHandler();

    // (#361) The window of the interface's items, where it is not the
    // interface's own window: the capture of the shortcuts editor takes the
    // mouse's side buttons there too. That is the platform compositor (every
    // macOS build, Windows with the software renderer: the items are in a
    // child window, and the mouse goes to it) and the X11 compositor's
    // offscreen window (where the handler on the render window takes the
    // button first, so this one never sees it)
    void watchCaptureButtons(QObject* itemsWindow);

public slots:
    virtual void onVideoEmbedChanged( bool embed );

protected slots:
    virtual void setFullScreen( bool fs );
    virtual void setInterfaceFullScreen( bool fs );
    virtual void setInterfaceAlwaysOnTop( bool on_top );
    // "Picture in Picture" (#410, discussion #280): the window small, above
    // the other applications and without controls, then as it was
    void setFloatingPip( bool on );
    void placePip();
    void fitPipToVideo();
    virtual void toggleWindowVisibility(bool requestActivate = false);
    virtual void setInterfaceVisible(bool, bool requestActivate = false);
    virtual void setInterfaceHiden();
    virtual void setInterfaceShown();
    virtual void setInterfaceMinimized();
    virtual void setInterfaceMaximized();
    virtual void setInterfaceNormal();

    virtual void setRaise();
    virtual void setBoss();

    void requestActivate();

    bool eventFilter(QObject*, QEvent* event) override;

signals:
    void minimalViewToggled( bool );
    void fullscreenInterfaceToggled( bool );
    void interfaceAlwaysOnTopChanged(bool);
    void interfaceFullScreenChanged(bool);
    void incrementIntfUserScaleFactor(bool increment);
    void kc_pressed();

private:
    bool applyKeyEvent(QKeyEvent * event) const;
    bool focusedItemTakesKeys() const;
    // The keyboard in an open popup (a menu, a dialog): its keys are its own
    bool focusInPopup() const;
    bool canTakeSpace() const;
    void cancelSpaceHold();
    // the player, null once it is gone (the window can outlive it as VLC quits)
    QPointer<PlayerController> m_player;
    QTimer m_spaceHoldTimer;
    bool m_spacePressed = false;
    // the boss key minimized the window after pausing: not a pause of "pause when minimized"
    bool m_bossPaused = false;
    bool m_spaceTapPending = false;

protected:
    void restoreInterfaceFromMinimized();
    virtual void updateCSDWindowSettings();
    // the room of the traffic lights in the top bar (macOS), MainCtx's
    void updateWindowButtonsInset();

protected:
    qt_intf_t* p_intf = nullptr;
    QPointer<QWindow> m_window;

    MainCtx* m_mainCtx = nullptr;

    bool m_isWindowTiled = false;

    bool m_maximizedView = false;
    bool m_hideAfterCreation  = false; // --qt-start-minimized

    bool m_hasResizeCursor = false;

    // the name of the media in the title ("qt-name-in-title")
    QMetaObject::Connection m_screenConnections[3];
    QMetaObject::Connection m_titleConnection;

    QRect m_interfaceGeometry;
    // the geometry out of maximized / full screen / minimized: saved instead
    QRect m_normalGeometry;
    // (still the rectangle the window was given at the start, its borders
    // in it: the window was never seen out of maximized since)
    bool m_normalFramed = true;
    // "Picture in Picture": what the window was before, to get back to
    struct {
        bool active = false;
        // (in its place: until then the window still leaves its fullscreen)
        bool placed = false;
        QRect geometry;
        // (geometry is the rectangle given at the start, its borders in it)
        bool framed = false;
        bool maximized = false, minimal = false;
        bool videoFullScreen = false, interfaceFullScreen = false;
    } m_pip;
    // where the small window was left the last time
    QRect m_pipGeometry;
    // the video went: looked at again when this fires; and the mode being
    // left because it did, not because somebody asked
    QTimer m_pipEndTimer;
    bool m_pipEnded = false;
    QRect pipGeometry() const;
    // one more window of the program: placed beside the first, its place not saved
    bool m_besideFirstWindow = false;
    // the borders of the window Qt does not count (the resize borders of the
    // client side decoration on Windows): saved with the geometry, as Qt
    // restores it before the window exists, without them
    QMargins m_extraBorders;

    WheelToVLCConverter m_wheelAccumulator;
    // where the wheel turned (the step it makes: over the video or not)
    QPointF m_wheelPosition;

    static const Qt::Key kc[10]; /* easter eggs */
    int i_kc_offset = 0;
};

#endif // INTERFACEWINDOWHANDLER_H
