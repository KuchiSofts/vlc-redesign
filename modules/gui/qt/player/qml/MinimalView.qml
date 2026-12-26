/*****************************************************************************
 * Copyright (C) 2022 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * ( at your option ) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/
import QtQuick

import VLC.MainInterface
import VLC.Widgets as Widgets
import VLC.Player
import VLC.Style
import VLC.Util
import VLC.Menus

FocusScope {
    id: root

    property bool _showCSD: MainCtx.clientSideDecoration
                            && (MainCtx.intfMainWindow.visibility !== Window.FullScreen)
                            && (!MainCtx.hasEmbededVideo || _csdOnVideo)
    property bool _csdOnVideo: true

    Theme.palette: (MainCtx.hasEmbededVideo && MainCtx.pinVideoControls === false)
                 ? VLCStyle.darkPalette
                 : VLCStyle.palette
    Theme.colorSet: Theme.Window

    // In a window, the video keeps the border of the player (Figma "Player -
    // hide UI"). Its width is the player's setting (discussion #285: Border
    // around the video, 0 for none), and it goes when the setting says the
    // border hides with the controls: there are none here. Fullscreen fills
    // the screen.
    readonly property bool _framed: MainCtx.intfMainWindow.visibility !== Window.FullScreen
    // (never more than a quarter of the window: a wide border in a tiny
    // window would leave the video no size)
    readonly property real _frameWidth: (_framed && !MainCtx.videoFrameAutoHide)
                                        ? Math.min(VLCStyle.dp(MainCtx.videoFrame, VLCStyle.scale),
                                                   Math.floor(Math.min(width, height) / 4))
                                        : 0

    VideoSurface {
        id: videoSurface

        focus: visible

        videoSurfaceProvider: MainCtx.videoSurfaceProvider
        doubleClickEnabled: MainCtx.doubleClickAction !== 0
        // the actions of a click, a double click and a middle click (#366, #367)
        mouseActions: MainCtx
        holdSpeedPlayer: MainCtx.useGlobalShortcuts ? Player : null

        // "Move the window by dragging the video" of the settings
        // (discussion #285), as a drag of the title bar
        // (the small window of "Picture in Picture" has no other handle)
        dragMovesWindow: (MainCtx.videoDragWindow || MainCtx.floatingPip) && root._framed
        onWindowDragRequested: MainCtx.intfMainWindow.startSystemMove()

        visible: MainCtx.hasEmbededVideo

        anchors.fill: parent
        anchors.margins: root._frameWidth

        onMouseMoved: {
            mouseAutoHide.restart()
            videoSurface.cursorShape = Qt.ArrowCursor
            root._csdOnVideo = true
        }

        onVisibleChanged: {
            mouseAutoHide.restart()
            videoSurface.cursorShape = Qt.ArrowCursor
            root._csdOnVideo = true
        }

        Timer {
            // toggleControlBarButton's visibility depends on this timer
            id: mouseAutoHide
            running: true
            repeat: false
            interval: MainCtx.mouseHideTimeout

            onTriggered: {
                // Cursor hides when toggleControlBarButton is not visible
                videoSurface.cursorShape = Qt.BlankCursor
                root._csdOnVideo = false
            }
        }
    }

    // The mouse's Back and Forward buttons with an action of the user's
    // choice, as in the player (PlayerView.qml, #361). Without one they do
    // nothing here, as before
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.BackButton | Qt.ForwardButton
        cursorShape: undefined
        onClicked: (mouse) => MainCtx.takeMouseKey(mouse.button === Qt.BackButton ? Qt.Key_Back : Qt.Key_Forward,
                                                   mouse.modifiers)
    }

    // the player's own border (VideoBorder), on every side: no bars here.
    // After the video: VideoSurface clears its own rectangle, and the corners
    // are drawn over the video's.
    VideoBorder {
        video: videoSurface
        visible: MainCtx.hasEmbededVideo && root._frameWidth > 0
        sideWidth: root._frameWidth

        // (the pointer on the border: the window's buttons show as they do
        // for a move on the video. A move is a new place: the buttons hiding
        // redraw the window, which tells the pointer's place again without
        // it having moved.)
        property point last: Qt.point(-1, -1)
        onPointerMoved: (p) => {
            if (Math.abs(p.x - last.x) < 0.5 && Math.abs(p.y - last.y) < 0.5)
                return
            last = Qt.point(p.x, p.y)
            mouseAutoHide.restart()
            videoSurface.cursorShape = Qt.ArrowCursor
            root._csdOnVideo = true
        }
    }

    // TODO: `ViewBlockingRectangle` (`AcrylicBackground`) is not necessary
    //       here, this should ideally be a translucent rectangle. It is
    //       is only used to provide the tint color and animations.
    Widgets.AcrylicBackground {
        tintColor: root.Theme.bg.primary

        anchors.fill: parent

        visible: !MainCtx.hasEmbededVideo
        focus: visible

        Widgets.BannerCone {
            id: logo

            // a size of its own, at most half the view: the size was read
            // from the image's, itself the size shown (a loop that stayed at
            // 0: an empty window in compact mode)
            readonly property real side: Math.min(parent.width / 2, parent.height / 2, VLCStyle.dp(256, VLCStyle.scale))
            // drawn at the size shown (an SVG: sharp at any scale and zoom)
            sourceSize: Qt.size(side, side)

            source: MainCtx.useXmasCone()
                    ? "qrc:///logo/vlc48-xmas.png"
                    : logoSource

            anchors.centerIn: parent
            width: side
            height: side
            fillMode: Image.PreserveAspectFit
            smooth: true
            visible: MainCtx.bgCone
        }

        QmlAudioContextMenu {
            id: audioContextMenu
            ctx: MainCtx
        }

        TapHandler {
            acceptedButtons: Qt.RightButton
            onTapped: (eventPoint, button) => {
                audioContextMenu.popup(eventPoint.globalPosition)
            }
        }
    }

    Item {
        id: csd

        anchors {
            top: parent.top
            left: parent.left
            right: parent.right
        }

        height: VLCStyle.globalToolbar_height

        //drag and dbl click the titlebar in CSD mode
        Loader {
            id: tapNDrag

            anchors.fill: parent
            active: root._showCSD
            source: "qrc:///qt/qml/VLC/Widgets/CSDTitlebarTapNDrapHandler.qml"
        }

        Loader {
            id: csdDecorations

            anchors {
                top: parent.top
                right: parent.right
                bottom: parent.bottom
            }

            focus: false
            active:  root._showCSD
            enabled: root._showCSD
            visible: root._showCSD
            source:  VLCStyle.palette.hasCSDImage
                     ? "qrc:///qt/qml/VLC/Widgets/CSDThemeButtonSet.qml"
                     : "qrc:///qt/qml/VLC/Widgets/CSDWindowButtonSet.qml"
            // no fullscreen button next to Close (see LocalTopbar)
            onLoaded: if (item.hasOwnProperty("fullscreenHidden")) item.fullscreenHidden = true
        }
    }

    PlayerToast {
        anchors.horizontalCenter: parent.horizontalCenter
        y: VLCStyle.dp(24, VLCStyle.scale)
        heldText: Player.holdSpeedActive && Player.rate === 2 ? qsTr("2× speed") : ""
    }

    Widgets.FloatingNotification {
        anchors {
            bottom: parent.bottom
            left: parent.left
            right: parent.right
            margins: VLCStyle.margin_large
        }
    }

}
