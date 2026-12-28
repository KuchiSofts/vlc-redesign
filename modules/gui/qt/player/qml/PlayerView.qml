/*****************************************************************************
 * Copyright (C) 2024 VLC authors and VideoLAN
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
import QtQuick.Controls.impl as Impl
import QtQuick.Layouts
import QtQml.Models
import QtQuick.Window
import QtQuick.Templates as T

import VLC.MainInterface
import VLC.Style
import VLC.Widgets as Widgets
import VLC.Playlist
import VLC.Player
import VLC.PlayerControls
import VLC.Dialogs
import VLC.Util

FocusScope {
    id: rootPlayer

    // Properties

    //behave like a Page
    property var pagePrefix: []

    readonly property int positionSliderY: controlBar.y + controlBar.sliderY

    // "Show cover art in the window when playing audio" (qt-bgcone): the
    // picture of a media without artwork when off
    readonly property string coverSource: {
        if (MainCtx.bgCone && Player.artwork &&
            Player.artwork.toString())
            return Player.artwork
        else if (Player.hasVideoOutput)
            return VLCStyle.noArtVideoCover
        else
            return VLCStyle.noArtAlbumCover
    }

    // Only applicable in video mode:
    property bool displayFadeRectangles: !VLCStyle.redesign.highContrast
                                         && !_controlsUnderVideo && (height > (implicitFadeRectangleHeight * 3))
    property real implicitFadeRectangleHeight: VLCStyle.dp(206, VLCStyle.scale)

    // Private

    // Nothing plays, for a while (not between two media): the picture of an
    // empty player (IdleScene, Figma's cat) where a video would be
    property bool _nothingPlays: false
    readonly property bool _showsPicture: MainCtx.hasEmbededVideo || _nothingPlays

    Timer {
        interval: 400
        running: !Player.isStarted
        onTriggered: rootPlayer._nothingPlays = true
    }

    Connections {
        target: Player
        function onPlayingStateChanged() {
            if (Player.isStarted)
                rootPlayer._nothingPlays = false
        }
    }

    // Library next to the video (Figma "Player" with the sidebar open)
    property bool libraryVisible: false
    // Created on first use, then kept with its history. Made in the
    // background (its Loader is asynchronous), not in this handler: the
    // player could be unloaded while the panel is made (a media stopping,
    // the interface closing), and an object destroyed in one of its own
    // handlers is an error of QML
    property bool _libraryCreated: false
    // the folder of the media asked before the panel was made
    property bool _folderPending: false
    onLibraryVisibleChanged: {
        if (libraryVisible)
            _libraryCreated = true
    }

    property bool _controlsUnderVideo: (MainCtx.pinVideoControls
                                        &&
                                        (MainCtx.intfMainWindow.visibility !== Window.FullScreen))

    property bool _keyPressed: false

    // The video is framed between the bars (Figma "Player", Frame 312: a
    // 20 px border of the bar color centred on its edges, radius 19): 10 px
    // of the bar color on its sides (none next to the compact library), 1 px
    // under the top bar, corners of 9 px (19 less half the border)
    // Without the bars (Figma "Player - hide UI") the frame is 10 px on
    // every side, unless it hides with them (below)
    // In fullscreen the video fills the screen: no frame, no corners
    // Its width is a setting (discussion #285), in pixels: 1 unless changed,
    // 0 for none, the design's 10; the corners follow it. It stays when the
    // controls hide over the video (the picture keeps its size), unless a
    // second setting says it goes with them: the video fills the window then
    readonly property bool _fullscreen: MainCtx.intfMainWindow.visibility === Window.FullScreen

    // Discussion #388, an option (off): in fullscreen the mouse shows the top
    // bar near the top of the screen, the controls near its bottom, and
    // neither in between. The bar it asked for, "" for both: a key, a panel
    readonly property bool _edgeBars: MainCtx.fullscreenEdgeBars && _fullscreen && MainCtx.hasEmbededVideo
                                      && !_controlsUnderVideo
    property string _edgeBar: ""
    on_EdgeBarsChanged: _edgeBar = ""
    readonly property string _onlyBar: (_edgeBars && !libraryVisible && !playlistVisibility.isPlaylistVisible
                                        && !resumeDialog.visible) ? _edgeBar : ""

    // the edge the pointer is near: as far as the bar there reaches (at the
    // bottom with Live TV's banner, which sits on the controls)
    function _edgeAtPointer() {
        if (tvOverlay.item?.bannerPointed)
            return "bottom"
        const y = rootPlayer.mapFromItem(null, _pointerPlace.x, _pointerPlace.y).y
        return (_pointerPlace.y < 0) ? "" : (y < topBar.height) ? "top" : (y >= height - controlBar.height) ? "bottom" : ""
    }
    readonly property real _frameWidth: VLCStyle.dp(MainCtx.videoFrame, VLCStyle.scale)
    // Where the pointer last moved in the window, on the video or on its
    // border: one place for both, so the border coming or going under a
    // still pointer (it changes which of the two is under it) is no move
    property point _pointerPlace: Qt.point(-1, -1)
    readonly property bool _frameHidden: MainCtx.videoFrameAutoHide && !_controlsUnderVideo
                                         && playerToolbarVisibilityFSM.started && !playerToolbarVisibilityFSM.isVisible
    readonly property real _videoInset: (MainCtx.hasEmbededVideo && !_fullscreen && !_frameHidden) ? _frameWidth : 0
    readonly property real _videoTopInset: (!MainCtx.hasEmbededVideo || _fullscreen) ? 0
                                           : _controlsUnderVideo ? VLCStyle.dp(1, VLCStyle.scale)
                                                                 : _videoInset
    readonly property real _videoBottomInset: (MainCtx.hasEmbededVideo && !_controlsUnderVideo) ? _videoInset : 0
    // casting does not work: the card says why, with the picture here too
    readonly property bool _castTrouble: Player.rendererManager.useRenderer
                                         && (Player.rendererManager.castStatus === RendererManager.CastFailed
                                             || Player.rendererManager.firewallBlocked)

    // Right to left (Hebrew, Arabic...): the player mirrored, the library
    // and the queue on the other sides; the bar keeps its order (ControlBar)
    readonly property bool _mirrored: LayoutMirroring.enabled

    // Settings

    Accessible.role: Accessible.Client
    Accessible.name: qsTr("Player")
    AccessibleCompat.id: "playerView"

    // Events

    // (VLC Redesign: set for as long as the player is shown, as before.
    // VideoLAN binds it to "no menu of the control bar is open" since
    // 2026-12, for the keyboard to walk their small menus. The redesign's
    // panels (Effects, Settings, HDR, Languages and tracks) turn the
    // shortcuts off themselves while they are open, with
    // MainCtx.useGlobalShortcuts; the binding would only reach the two small
    // popups left, of the speed and the teletext buttons)
    Component.onCompleted: MainCtx.preferHotkeys = true
    Component.onDestruction: MainCtx.preferHotkeys = false

    Keys.priority: Keys.AfterItem
    Keys.onPressed: (event) => {
        if (event.accepted)
            return

        _keyPressed = true

        // Live TV: the channels up and down, their numbers, the list
        if (tvOverlay.item && tvOverlay.item.handleKey(event)) {
            event.accepted = true
            return
        }

        // the keys of the design (onboarding): Q the queue, L the library
        if (event.modifiers === Qt.NoModifier
                && (event.key === Qt.Key_Q || event.key === Qt.Key_L)
                && MainCtx.isHotkeyFree(event.key, event.modifiers)) {
            if (!event.isAutoRepeat) {
                if (event.key === Qt.Key_Q)
                    playlistVisibility.togglePlaylistVisibility()
                else
                    rootPlayer.libraryVisible = !rootPlayer.libraryVisible
            }
            event.accepted = true
            return
        }

        rootPlayer.Navigation.defaultKeyAction(event)

        //unhandled keys are forwarded as hotkeys
        if (!event.accepted || toolbarVisibility.state !== "visible")
            MainCtx.sendHotkey(event.key, event.modifiers, event.isAutoRepeat);
    }

    Keys.onReleased: (event) => {
        if (event.accepted || _keyPressed === false)
            return

        _keyPressed = false

        rootPlayer.Navigation.defaultKeyReleaseAction(event)
    }

    // Functions

    function lockUnlockAutoHide(lock) {
        if (lock) {
            playerToolbarVisibilityFSM.lock()
        } else {
            playerToolbarVisibilityFSM.unlock()
        }
    }

    // Private

    function _onNavigationCancel() {
        if (MainCtx.hasEmbededVideo && !MainCtx.canShowVideoPIP) {
            MainPlaylistController.stop()
        }

        History.previous()
    }

    //we draw both the view and the window here
    // NOTE: We force the night theme when playing a video.
    Theme.palette: (MainCtx.hasEmbededVideo && MainCtx.pinVideoControls === false)
                 ? VLCStyle.darkPalette
                 : VLCStyle.palette
    Theme.colorSet: Theme.Window

    PlayerToolbarVisibilityFSM {
        id: playerToolbarVisibilityFSM

        // (not for controls pinned under the video: they stay through the control bar's state, and the
        // pointer still hides over the video in a window)
        locked: rootPlayer.libraryVisible
                || playlistVisibility.isPlaylistVisible
                || resumeDialog.visible
                || controlBar.hovered

        // a key shows both bars; so does the next one to show them once they hid
        onKeyboardMove: rootPlayer._edgeBar = ""
        onAskShow: rootPlayer._edgeBar = ""
        onIsVisibleChanged: if (!isVisible) rootPlayer._edgeBar = ""

        onForceUnlock:{
            controlBar.forceUnlock()

            topBar.forceUnlock()
        }
    }

    PlayerPlaylistVisibilityFSM {
        id: playlistVisibility
    }

    Connections {
        target: MainCtx

        //playlist
        function onHasEmbededVideoChanged() {
            playlistVisibility.updateVideoEmbed()
            playerToolbarVisibilityFSM.updateVideoEmbed()
        }
        function onAskShow() {
            playerToolbarVisibilityFSM.askShow()
        }
    }


    Connections {
        target: MainCtx.playqueuePanel

        //playlist
        function onDockedChanged() {
            playlistVisibility.updatePlaylistDocked()
        }
        function onVisibleChanged() {
            playlistVisibility.updatePlaylistVisible()
        }
    }


    // The border around the video (VideoBorder: the same in Hide UI)
    VideoBorder {
        video: playerSpecializationLoader
        visible: rootPlayer._videoInset > 0 || rootPlayer._videoTopInset > 0
        sideWidth: rootPlayer._videoInset
        topWidth: rootPlayer._videoTopInset
        bottomWidth: rootPlayer._videoBottomInset
        // none on the side of the library (the right one in a right to left
        // layout)
        leftBand: !(compactLibrary.visible && !rootPlayer._mirrored)
        rightBand: !(compactLibrary.visible && rootPlayer._mirrored)

        // The border is part of the player for the pointer: a move on it
        // shows the controls that float over the video, as a move on the
        // video does. A move is a new place in the window: the border
        // coming back under a still pointer is none.
        onPointerMoved: (p) => {
            if (Math.abs(p.x - rootPlayer._pointerPlace.x) < 0.5 && Math.abs(p.y - rootPlayer._pointerPlace.y) < 0.5)
                return
            rootPlayer._pointerPlace = Qt.point(p.x, p.y)
            // (the controls under the video are always there)
            if (!rootPlayer._controlsUnderVideo)
                playerToolbarVisibilityFSM.mouseMove()
        }
    }

    Loader {
        id: playerSpecializationLoader

        objectName: "playerSpecializationLoader"

        // Figma 187:328: the library opens over the video, which keeps its
        // place and size (the music moves beside it)
        readonly property bool besideLibrary: compactLibrary.visible && !rootPlayer._showsPicture

        anchors {
            left: besideLibrary ? compactLibrary.right : parent.left
            right: parent.right
            top: (rootPlayer._showsPicture && rootPlayer._controlsUnderVideo) ? topBar.bottom : parent.top
            bottom: (rootPlayer._showsPicture && rootPlayer._controlsUnderVideo) ? controlBar.top : parent.bottom
            leftMargin: besideLibrary ? 0 : rootPlayer._videoInset
            rightMargin: rootPlayer._videoInset
            topMargin: rootPlayer._videoTopInset
            bottomMargin: rootPlayer._videoBottomInset
        }

        // casting: the card (castingCard) instead of the cover
        sourceComponent: MainCtx.hasEmbededVideo ? videoComponent
                       : (Player.rendererManager.useRenderer && !Player.rendererManager.displayHere)
                         ? castingComponent
                         : rootPlayer._nothingPlays ? idleComponent : audioComponent

        property int cursorShape

        // Have padding here, so that the content (unlike background) does not go behind the top bar or the control bar:
        property real topPadding: (anchors.top === parent.top) ? topBar.height : 0
        property real bottomPadding: (anchors.bottom === parent.bottom) ? controlBar.height : 0


        Component {
            id: videoComponent

            FocusScope {
                // Video

                focus: true

                // Ctrl+wheel over it sizes the subtitles (interface_window_handler.cpp)
                Binding {
                    target: MainCtx
                    property: "subtitleWheelArea"
                    value: videoSurface
                }

                VideoSurface {
                    id: videoSurface

                    anchors.fill: parent

                    // With regard to `ViewBlockingRectangle`, we
                    // do not need to prevent painting anything
                    // behind because there is already nothing
                    // behind (unlike pip player):
                    renderingEnabled: false

                    videoSurfaceProvider: MainCtx.videoSurfaceProvider

                    visible: MainCtx.hasEmbededVideo

                    focus: true

                    cursorShape: playerSpecializationLoader.cursorShape

                    doubleClickEnabled: MainCtx.doubleClickAction !== 0
                    // the actions the settings give to a click, a double
                    // click and a middle click on the video (#366, #367)
                    mouseActions: MainCtx
                    holdSpeedPlayer: MainCtx.useGlobalShortcuts ? Player : null

                    // "Move the window by dragging the video" of the settings
                    // (discussion #285), as a drag of the title bar
                    dragMovesWindow: MainCtx.videoDragWindow && !rootPlayer._fullscreen
                    onWindowDragRequested: MainCtx.intfMainWindow.startSystemMove()

                    // A visualization of a music file: the audio output made
                    // its picture, the core gives it no menu: the player's
                    TapHandler {
                        acceptedButtons: Qt.RightButton
                        enabled: Player.videoTracks.count === 0
                        onTapped: (eventPoint) => rootPlayer.showAudioContextMenu(eventPoint.globalPosition)
                    }

                    // a finger is nowhere before it presses: its place, for
                    // the bar it asks for
                    PointHandler {
                        enabled: rootPlayer._edgeBars
                        acceptedDevices: PointerDevice.TouchScreen
                        onActiveChanged: if (active) rootPlayer._pointerPlace = point.scenePosition
                    }

                    // "Fullscreen controls sensitivity": in fullscreen, the
                    // controls show once the mouse moved that many pixels
                    property point lastMove: Qt.point(-1, -1)
                    // where the pointer was in the window: the video moved
                    // under a still pointer (its frame hidden or shown with
                    // the controls) is no move of the mouse, which would show
                    // the controls again as they hide
                    function onMouseMove(x, y) {
                        // (the window's ratio, as VideoSurface multiplied by it:
                        // the screen's differs with fractional scaling on Wayland)
                        const dpr = MainCtx.effectiveDevicePixelRatio(Window.window) || 1
                        const inWindow = mapToItem(null, x / dpr, y / dpr)
                        const last = rootPlayer._pointerPlace
                        const still = last.x >= 0 && Math.abs(inWindow.x - last.x) < 0.01
                                      && Math.abs(inWindow.y - last.y) < 0.01
                        if (still)
                            return
                        rootPlayer._pointerPlace = Qt.point(inWindow.x, inWindow.y)
                        const threshold = MainCtx.fsSensitivity
                        if (MainCtx.intfMainWindow.visibility === Window.FullScreen && threshold > 1
                                && lastMove.x >= 0
                                && Math.max(Math.abs(x - lastMove.x), Math.abs(y - lastMove.y)) < threshold)
                            return
                        lastMove = Qt.point(x, y)
                        onMouseEvent()
                    }

                    function onMouseEvent() {
                        //short interval for mouse events
                        if (Player.isInteractive)
                            interactiveAutoHideTimer.restart()
                        // "Show controls in fullscreen" off: the mouse shows
                        // its pointer only (the keyboard still shows them)
                        else if (rootPlayer._fullscreen && !MainCtx.fullscreenControls)
                            fullscreenCursorTimer.restart()
                        else if (rootPlayer._edgeBars && !rootPlayer._edgeAtPointer())
                            fullscreenCursorTimer.restart()
                        else {
                            // (not while a menu of the other bar is open)
                            if (rootPlayer._edgeBars && playerToolbarVisibilityFSM.lockCount === 0)
                                rootPlayer._edgeBar = rootPlayer._edgeAtPointer()
                            playerToolbarVisibilityFSM.mouseMove();
                        }
                    }

                    Component.onCompleted: {
                        mouseMoved.connect(videoSurface, videoSurface.onMouseMove)
                        mousePressed.connect(videoSurface, videoSurface.onMouseEvent)
                        mouseReleased.connect(videoSurface, videoSurface.onMouseEvent)
                        mouseDblClicked.connect(videoSurface, videoSurface.onMouseEvent)
                    }

                    Binding on cursorShape {
                        when: playerToolbarVisibilityFSM.started
                            && !playerToolbarVisibilityFSM.isVisible
                            && !interactiveAutoHideTimer.running
                            && !fullscreenCursorTimer.running
                        value: Qt.BlankCursor
                    }

                    Timer {
                        id: fullscreenCursorTimer
                        interval: MainCtx.mouseHideTimeout
                        repeat: false
                    }

                    TouchWheelHandler {

                    }
                }

                component FadeRectangle : Rectangle {
                    implicitHeight: rootPlayer.implicitFadeRectangleHeight

                    SGManipulator {
                        // The rectangle is the bottom-most item in the interface,
                        // it does not need blending even though it is not opaque.
                        // Since `Rectangle` does not provide explicit control over
                        // blending, we are using `SGManipulator`:
                        blending: false
                    }
                }

                FadeRectangle {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.right: parent.right

                    opacity: topBar.opacity
                    visible: rootPlayer.displayFadeRectangles && !topBarAcrylicBg.visible

                    gradient: Gradient {
                        GradientStop { position: 0; color: Qt.rgba(0, 0, 0, .8) }
                        GradientStop { position: 1; color: "transparent" }
                    }
                }

                FadeRectangle {
                    anchors.bottom: parent.bottom
                    anchors.left: parent.left
                    anchors.right: parent.right

                    opacity: controlBar.opacity

                    gradient: Gradient {
                        GradientStop { position: 0; color: "transparent" }
                        GradientStop { position: .64; color: Qt.rgba(0, 0, 0, .8) }
                        GradientStop { position: 1; color: "black" }
                    }

                    visible: rootPlayer.displayFadeRectangles && !(controlBar.background && controlBar.background.visible)
                }
            }
        }

        Component {
            id: castingComponent
            // The picture is on the TV: here a click plays or pauses it, a
            // double click, a middle click and the wheel do what they do
            // over a video, with the actions the settings give them (the
            // single click waits to be no double click). On the window's own
            // background (the card over it), not the grey of no picture
            MouseArea {
                acceptedButtons: Qt.LeftButton | Qt.RightButton | Qt.MiddleButton
                Rectangle {
                    anchors.fill: parent
                    color: VLCStyle.redesign.color(VLCStyle.redesign.windowBackground)
                }
                onClicked: (mouse) => {
                    if (mouse.button === Qt.RightButton)
                        rootPlayer.showAudioContextMenu(mapToGlobal(mouse.x, mouse.y))
                    else if (mouse.button === Qt.MiddleButton)
                        MainCtx.runMouseAction(MainCtx.MouseMiddleClick)
                    else if (MainCtx.clickPauses || MainCtx.mouseClickAction.length > 0)
                        castClick.restart()
                }
                onDoubleClicked: (mouse) => {
                    if (mouse.button === Qt.MiddleButton) {
                        // a second click of it, as over a video
                        MainCtx.runMouseAction(MainCtx.MouseMiddleClick)
                        return
                    }
                    castClick.stop()
                    if (mouse.button !== Qt.LeftButton)
                        return
                    if (MainCtx.doubleClickAction !== 0)
                        MainCtx.toggleInterfaceFullScreen()
                    else
                        MainCtx.runMouseAction(MainCtx.MouseDoubleClick)
                }
                onWheel: (wheel) => {
                    wheel.accepted = true
                    castWheel.qmlWheelEvent(wheel)
                }
                Timer {
                    id: castClick
                    interval: (MainCtx.doubleClickAction !== 0 || MainCtx.mouseDoubleClickAction.length > 0)
                              ? Qt.styleHints.mouseDoubleClickInterval : 0
                    onTriggered: {
                        if (!MainCtx.runMouseAction(MainCtx.MouseClick) && MainCtx.clickPauses)
                            MainPlaylistController.togglePlayPause()
                    }
                }
                WheelToVLCConverter {
                    id: castWheel
                    onVlcWheelKey: (key) => MainCtx.sendVLCHotkey(key)
                }
            }
        }

        Component {
            id: idleComponent
            IdleScene {}
        }

        Component {
            id: audioComponent

            MusicView {
                playerRoot: rootPlayer
                topBarItem: topBar
                toggleControlBarItem: toggleControlBarButton
                controlBarItem: controlBar
                topPadding: playerSpecializationLoader.topPadding
                bottomPadding: playerSpecializationLoader.bottomPadding
                coverSource: rootPlayer.coverSource
            }
        }
    }

    // the bars show and hide together (each alone with _edgeBars)
    FadeControllerStateGroup {
        id: topBarVisibility
        Binding on state {
            when: playerToolbarVisibilityFSM.started
            value: ((playerToolbarVisibilityFSM.isVisible && rootPlayer._onlyBar !== "bottom") || rootPlayer._controlsUnderVideo)
                   ? "visible" : "hidden"
        }
    }

    FadeControllerStateGroup {
        id: toolbarVisibility
        //initial state value is "", using a binding avoid animation on startup
        Binding on state {
            when: playerToolbarVisibilityFSM.started
            value: ((playerToolbarVisibilityFSM.isVisible && rootPlayer._onlyBar !== "top") || rootPlayer._controlsUnderVideo)
                   ? "visible" : "hidden"
        }

        onStateChanged: {
            if (state === "visible")
                controlBar.showChapterMarks()
        }
    }

    TopBar {
        id: topBar

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right

        z: 1

        topMargin: VLCStyle.applicationVerticalMargin
        sideMargin: VLCStyle.applicationHorizontalMargin

        textWidth: playlistVisibility.isPlaylistVisible
                 ? rootPlayer.width - playlistpopup.width
                 : rootPlayer.width

        // In fullscreen both bars show on mouse moves and hide again, the
        // title stays reachable (pinned or not).
        visible: topBarVisibility.fadeVisible
        opacity: topBarVisibility.fadeOpacity

        focus: true
        readonly property bool _located: MainCtx.titleLocation && Player.location !== ""
        title: _located ? Player.location : Player.title
        titleElide: _located ? Text.ElideMiddle : Text.ElideRight
        barIdentifier: controlBar.identifier

        pinControls: MainCtx.pinVideoControls

        showCSD: MainCtx.clientSideDecoration && (MainCtx.intfMainWindow.visibility !== Window.FullScreen)
        // minimize, exit fullscreen and close in fullscreen too (no dragging there)
        showWindowButtons: MainCtx.clientSideDecoration
        showToolbar: MainCtx.hasToolbarMenu && (MainCtx.intfMainWindow.visibility !== Window.FullScreen)
        playlistVisible: playlistVisibility.isPlaylistVisible

        plListView: {
            if (playlistpopup.active)
                return playlistpopup.item?.queue ?? null
            else if (playlistWindowLoader?.status === Loader.Ready)
                return playlistWindowLoader.item.playlistView
            else
                return null
        }

        Navigation.parentItem: rootPlayer
        Navigation.downItem: {
            if (playlistVisibility.isPlaylistVisible)
                return playlistpopup
            if (MainCtx.hasEmbededVideo)
                return playerSpecializationLoader
            if (Player.isInteractive)
                return toggleControlBarButton
            return controlBar
        }

        onTogglePlaylistVisibility: playlistVisibility.togglePlaylistVisibility()

        libraryVisible: rootPlayer.libraryVisible
        libraryActive: rootPlayer.libraryVisible && compactLibrary.item?.location?.section !== "folder"
        onLibraryToggled: rootPlayer.libraryVisible = !rootPlayer.libraryVisible
        onFolderRequested: {
            rootPlayer.libraryVisible = true
            if (compactLibrary.item)
                compactLibrary.item.showFolder(compactLibrary.item.folderOf(Player.url))
            else
                rootPlayer._folderPending = true
        }

        onRequestLockUnlockAutoHide: (lock) => {
            rootPlayer.lockUnlockAutoHide(lock)
        }

        onBackRequested: {
            if (MainCtx.hasEmbededVideo && !MainCtx.canShowVideoPIP) {
               MainPlaylistController.stop()
            }
            MainCtx.playerView = false
        }

        // TODO: Make TopBar a Control and use background
        Widgets.AcrylicBackground {
            id: topBarAcrylicBg

            z: -1

            anchors.fill: parent

            opacity: {
                if (VLCStyle.redesign.highContrast)
                    return 1.0
                if (MainCtx.hasEmbededVideo && !MainCtx.pinVideoControls && !rootPlayer.displayFadeRectangles) {
                    return 0.6
                } else if (MainCtx.intfMainWindow.visibility === Window.FullScreen && MainCtx.hasEmbededVideo) {
                    return MainCtx.pinOpacity
                } else {
                    return 1.0
                }
            }

            tintColor: rootPlayer.Theme.bg.primary

            visible: MainCtx.pinVideoControls || (MainCtx.hasEmbededVideo && !rootPlayer.displayFadeRectangles)
        }
    }

    // Ctrl+wheel over the library beside the video zooms the interface
    // (not the subtitles: the video goes on behind it)
    Binding {
        target: MainCtx
        property: "subtitleWheelExclusion"
        value: compactLibrary
    }

    Loader {
        id: compactLibrary

        anchors {
            left: parent.left
            top: rootPlayer._controlsUnderVideo ? topBar.bottom : parent.top
            bottom: rootPlayer._controlsUnderVideo ? controlBar.top : parent.bottom
        }

        active: rootPlayer._libraryCreated
        asynchronous: true
        visible: rootPlayer.libraryVisible
        onLoaded: {
            if (rootPlayer._folderPending) {
                rootPlayer._folderPending = false
                item.showFolder(item.folderOf(Player.url))
            }
        }
        // (no wider than the window: a small one cut its right side)
        width: item ? Math.min(item.implicitWidth, parent.width) : 0

        sourceComponent: CompactLibrary {
            onOpenLibraryRequested: (section, properties) => {
                // (the places of the panel in a section: the section's page;
                // its Network, the services of Discover)
                const uris = {
                    home: ["home"], homeall: ["home"], videos: ["video", "all"],
                    music: ["music"], songs: ["music"],
                    albums: ["music", "albums"], album: ["music", "albums"],
                    artists: ["music", "artists"], artist: ["music", "artists"],
                    genres: ["music", "genres"], genre: ["music", "genres"],
                    network: ["discover", "services"], service: ["discover", "services"],
                    netfolder: ["discover", "services"],
                    playlists: ["video", "playlists"], playlist: ["video", "playlists"],
                    recent: ["home", "recent"], folder: ["network"], folders: ["folders"], tv: ["tv"]
                }
                const radio = compactLibrary.item.radioShown
                rootPlayer.libraryVisible = false
                MainCtx.playerView = false
                if (radio)
                    History.push(["radio"])
                // A folder opens in the folder page of the library
                else if (section === "folder" && compactLibrary.item.location.folder)
                    History.push(["folder"], { folderUrl: compactLibrary.item.location.folder })
                else if (properties)
                    History.push(uris[section] ?? ["home"], properties)
                else
                    History.push(uris[section] ?? ["home"])
            }
        }
    }

    Loader {
        id: playlistpopup

        anchors {
            // NOTE: When the controls are pinned we display the playqueue under the topBar.
            top: (rootPlayer._controlsUnderVideo) ? topBar.bottom
                                                  : parent.top

            right: parent.right
            bottom: parent.bottom

            bottomMargin: parent.height - rootPlayer.positionSliderY
        }

        focus: false

        active: MainCtx.playqueuePanel.docked

        //initial state value is "", using a binding avoid animation on startup
        Binding on state {
            when: playlistVisibility.started
            value: (status === Loader.Ready && playlistVisibility.isPlaylistVisible) ? "expanded" : "retracted"
        }

        Component.onCompleted: {
            Qt.callLater(() => { if (playlistTransition) playlistTransition.enabled = true })
        }

        states: [
            State {
                name: "expanded"
                PropertyChanges {
                    playlistpopup.width: playlistpopup.implicitWidth
                    playlistpopup.visible: true
                }
           }, State {
                name: "retracted"
                PropertyChanges {
                    playlistpopup.width: 0
                    playlistpopup.visible: false
                }
           }
        ]

        transitions: Transition {
            id: playlistTransition
            enabled: false

            from: "retracted"; to: "expanded";
            reversible: true

            SequentialAnimation {
                PropertyAction { property: "visible" }

                NumberAnimation {
                    property: "width"
                    duration: VLCStyle.duration_short
                    easing.type: Easing.InOutSine
                }
            }
        }

        // The card of the design (Figma "Controls / queue"); it keeps its
        // width while the loader grows, anchored to the right edge
        sourceComponent: Item {
            id: queueCardItem

            // The play queue page, for the top bar
            readonly property alias queue: queueCard.queue

            implicitWidth: queueCard.implicitWidth + VLCStyle.dp(20, VLCStyle.scale)
            height: playlistpopup.height
            focus: true

            QueueCard {
                id: queueCard

                anchors {
                    right: parent.right
                    top: parent.top
                    bottom: parent.bottom

                    rightMargin: VLCStyle.dp(20, VLCStyle.scale)
                    topMargin: (rootPlayer._controlsUnderVideo ? 0 : topBar.reservedHeight)
                               + VLCStyle.dp(20, VLCStyle.scale)
                    // The loader ends at the slider, within the control bar
                    bottomMargin: (rootPlayer.positionSliderY - controlBar.y) + VLCStyle.dp(20, VLCStyle.scale)
                }
                width: implicitWidth
                focus: true

                Navigation.parentItem: rootPlayer
                Navigation.upItem: topBar
                Navigation.downItem: Player.isInteractive ? toggleControlBarButton : controlBar
                // towards the video: the right key in a right to left
                // layout, where the queue is on the left
                Navigation.leftAction: rootPlayer._mirrored ? null : closeQueue
                Navigation.rightAction: rootPlayer._mirrored ? closeQueue : null
                Navigation.cancelAction: closeQueue

                function closeQueue() {
                    playlistVisibility.togglePlaylistVisibility()
                    // the buttons of the music view (none with a video)
                    const audioControls = playerSpecializationLoader.item?.audioControls ?? null
                    if (audioControls && audioControls.visible)
                        audioControls.forceActiveFocus()
                    else
                        controlBar.forceActiveFocus()
                }
            }
        }
    }

    Dialogs {
        z: 10
        bgContent: rootPlayer

        anchors {
            bottom: controlBar.visible ? controlBar.top : rootPlayer.bottom
            left: parent.left
            right: parent.right

            bottomMargin: (rootPlayer._controlsUnderVideo || !controlBar.visible)
                          ? 0 : - VLCStyle.margin_large
        }
    }

    Timer {
        // NavigationBox's visibility depends on this timer
        id: interactiveAutoHideTimer
        running: false
        repeat: false
        interval: 3000
    }

    NavigationBox {
        id: navBox
        visible: Player.isInteractive && navBox.show
                    && (interactiveAutoHideTimer.running
                    || navBox.hovered || !MainCtx.hasEmbededVideo)

        x: rootPlayer.x + VLCStyle.margin_normal + VLCStyle.applicationHorizontalMargin
        y: controlBar.y - navBox.height - VLCStyle.margin_normal

        dragXMin: 0
        dragXMax: rootPlayer.width - navBox.width
        dragYMin: 0
        dragYMax: rootPlayer.height - navBox.height

        // (there is no "drag" here: the box keeps where it is dragged to,
        // its bindings to the bar given up)
        Drag.onDragStarted: {
            navBox.x = navBox.x
            navBox.y = navBox.y
        }
    }

    Connections {
        target: MainCtx
        function onNavBoxToggled() { interactiveAutoHideTimer.restart() }
    }

    Connections {
        target: rootPlayer
        function onWidthChanged() {
            if (navBox.x > navBox.dragXMax)
                navBox.x = navBox.dragXMax
        }
        function onHeightChanged() {
            if (navBox.y > navBox.dragYMax)
                navBox.y = navBox.dragYMax
        }
    }

    Widgets.ButtonExt {
        id: toggleControlBarButton
        visible: Player.isInteractive
                 && MainCtx.hasEmbededVideo
                 && !(MainCtx.pinVideoControls && !Player.fullscreen)
                 && (interactiveAutoHideTimer.running === true
                     || toolbarVisibility.state !== "hidden" || toggleControlBarButton.hovered)
        focus: true
        anchors {
            bottom: toolbarVisibility.state === "hidden" ? parent.bottom : controlBar.top
            horizontalCenter: parent.horizontalCenter
        }
        iconSize: VLCStyle.icon_large
        iconTxt: toolbarVisibility.state === "hidden" ? VLCIcons.expand_inverted : VLCIcons.expand

        Navigation.parentItem: rootPlayer
        Navigation.upItem: playlistVisibility.isPlaylistVisible ? playlistpopup : (MainCtx.hasEmbededVideo ? playerSpecializationLoader : topBar)
        Navigation.downItem: controlBar

        onClicked:{
            playerToolbarVisibilityFSM.askShow();
        }
    }

    // A visualization of a music file plays in the video layout, without the
    // music view's buttons: its own button stays, to change it or turn it off
    Widgets.IconToolButton {
        id: visualizerButton
        visible: MainCtx.hasEmbededVideo && Player.videoTracks.count === 0
                 && toolbarVisibility.state !== "hidden" && !toggleControlBarButton.visible
        anchors {
            bottom: controlBar.top
            bottomMargin: VLCStyle.margin_small
            horizontalCenter: parent.horizontalCenter
        }
        text: VLCIcons.visualization
        font.pixelSize: VLCStyle.icon_audioPlayerButton
        description: qsTr("Visualizer")
        onClicked: DialogsProvider.audioVisualizationDialog()

        AccessibleCompat.id: "videoVisualizationButton"
    }

    // its keys win over the hotkeys (interface_window_handler.cpp)
    Binding {
        target: MainCtx
        property: "keysBeforeHotkeys"
        value: tvOverlay.item
    }
    // Live TV over the video while a channel plays: made only then, and
    // only when its add-on is there and on
    Loader {
        id: tvOverlay
        anchors.fill: parent
        active: Iptv.enabled && Iptv.playing
        source: "qrc:///qt/qml/VLC/Network/TvPlayerOverlay.qml"
        onLoaded: {
            item.restoreFocus = rootPlayer
            item.bottomInset = Qt.binding(() => toolbarVisibility.state === "visible" ? rootPlayer.height - controlBar.y : 0)
            // (its banner and list beside the library next to the video, not
            // over its channels)
            item.startInset = Qt.binding(() => compactLibrary.visible ? compactLibrary.width : 0)
            item.idle = Qt.binding(() => rootPlayer._nothingPlays)
        }
    }

    // The subtitles' size Ctrl+wheel over the video (or its keys) made, a
    // moment, under the top bar
    PlayerToast {
        id: subtitleSizeToast
        objectName: "subtitleSizeToast"
        heldText: Player.holdSpeedActive && Player.rate === 2 ? qsTr("2× speed") : ""
        anchors.horizontalCenter: parent.horizontalCenter
        y: VLCStyle.dp(24, VLCStyle.scale) + (topBar.opacity > 0.5 ? Math.max(0, topBar.y + topBar.height) : 0)
        z: 10

        Connections {
            target: Player
            function onSubtitleTextScaleStepped(scale, shortcut) {
                // xgettext:no-c-format
                const text = qsTr("Subtitle size %1%").arg(scale)
                // the feedback of the shortcuts in full screen: its card,
                // the one message there
                if (shortcutFeedback.active)
                    shortcutFeedback.say(text)
                else
                    subtitleSizeToast.say(text, shortcut)
            }
        }
    }

    // "When you use a shortcut in full screen" of the settings (issue #72):
    // while it applies, a key of VLC's hotkeys shows what it did instead of
    // the controls (the filter of the keys below), and the core draws no
    // message of its own on the video for it (MainCtx)
    Binding {
        target: MainCtx
        property: "shortcutFeedbackActive"
        value: MainCtx.fsShortcutFeedback !== 0 && rootPlayer._fullscreen
               && MainCtx.hasEmbededVideo && !Player.isInteractive
    }

    ShortcutFeedback {
        id: shortcutFeedback
        objectName: "shortcutFeedback"
        anchors.fill: parent
        z: 10
        controlsVisible: toolbarVisibility.state === "visible"
        // where the player's messages show (subtitleSizeToast): under the
        // top bar while it shows
        messageTop: topBar.opacity > 0.5 ? Math.max(0, topBar.y + topBar.height) : 0
        // a key a panel took after all: as before
        onUntouched: playerToolbarVisibilityFSM.keyboardMove()
    }

    Widgets.FloatingNotification {
        id: notif

        anchors {
            bottom: controlBar.top
            left: parent.left
            right: parent.right
            margins: VLCStyle.margin_large
        }
    }

    ControlBar {
        id: controlBar

        anchors {
            bottom: parent.bottom
            left: parent.left
            right: parent.right
        }

        opacity: toolbarVisibility.fadeOpacity
        visible: toolbarVisibility.fadeVisible

        hoverEnabled: true

        focus: true

        // (its paddings: the Bindings of ControlBar, which replaced values
        // set here as it started)

        textPosition: (MainCtx.pinVideoControls)
                      ? ControlBar.TimeTextPosition.LeftRightSlider
                      : ControlBar.TimeTextPosition.AboveSlider

        // hide right text so that it won't overlap with play queue
        showRemainingTime: (textPosition !== ControlBar.TimeTextPosition.AboveSlider)
                           || !playlistVisibility.isPlaylistVisible

        Navigation.parentItem: rootPlayer
        Navigation.upItem: {
            if (playlistVisibility.isPlaylistVisible)
                return playlistpopup
            if (Player.isInteractive)
                return toggleControlBarButton
            if (!MainCtx.hasEmbededVideo)
                return playerSpecializationLoader
            return topBar
        }

        onRequestLockUnlockAutoHide: (lock) => rootPlayer.lockUnlockAutoHide(lock)

        // the video's bar while it plays on a TV too (no video output here)
        identifier: (Player.hasVideoOutput || (Player.rendererManager.useRenderer && Player.rendererManager.rendererVideo
                                               && Player.videoTracks.count > 0))
                    ? PlayerControlbarModel.Videoplayer : PlayerControlbarModel.Audioplayer
        // the bar Customize Player edits (its palette marks what it holds)
        Binding {
            target: VLCStyle
            property: "customizedBar"
            value: controlBar.identifier
            when: VLCStyle.customizing
            restoreMode: Binding.RestoreNone
        }

        background: Rectangle {
            id: controlBarBackground

            // always under the timeline in the bar (see ControlBar)
            visible: controlBar.inlineTimeline
                     || !MainCtx.hasEmbededVideo || MainCtx.pinVideoControls || !rootPlayer.displayFadeRectangles

            opacity: {
                if (VLCStyle.redesign.highContrast)
                    return 1.0
                if (MainCtx.hasEmbededVideo && !MainCtx.pinVideoControls && !rootPlayer.displayFadeRectangles) {
                    return 0.6
                } else if ((Window.visibility === Window.FullScreen) && MainCtx.hasEmbededVideo) {
                    return MainCtx.pinOpacity
                } else if (AcrylicController.enabled || !MainCtx.hasEmbededVideo) {
                    return 0.7
                } else {
                    return 1.0
                }
            }

            color: rootPlayer.Theme.bg.primary
        }
    }

    // Next to the play button, where it is seen in the seconds it stays
    ResumeDialog {
        id: resumeDialog

        // (on the left in a right to left layout too, as the play button:
        // a mirrored anchors.right is the left edge)
        readonly property real _sideMargin: VLCStyle.dp(16, VLCStyle.scale) + rootPlayer._videoInset
        anchors.left: rootPlayer._mirrored ? undefined : controlBar.left
        anchors.right: rootPlayer._mirrored ? controlBar.right : undefined
        anchors.bottom: controlBar.top
        anchors.leftMargin: _sideMargin
        anchors.rightMargin: _sideMargin
        anchors.bottomMargin: VLCStyle.dp(12, VLCStyle.scale)
        width: Math.min(implicitWidth, rootPlayer.width - _sideMargin * 2)
        height: implicitHeight
        z: 2

        Navigation.parentItem: rootPlayer
        Navigation.downItem: controlBar

        onHidden: {
            if (activeFocus)
                controlBar.forceActiveFocus()
        }
    }

    // and the subtitles keep above them: it covered the start of a long line
    Binding {
        target: Player
        property: "subtitleClearance"
        when: resumeDialog.visible && MainCtx.hasEmbededVideo && playerSpecializationLoader.height > 0
        value: Math.max(0, playerSpecializationLoader.y + playerSpecializationLoader.height
                           - resumeDialog.y + VLCStyle.dp(8, VLCStyle.scale))
               / playerSpecializationLoader.height
        restoreMode: Binding.RestoreValue
    }

    // Casting: a subtitle chosen goes to the TV at once; a note in the top
    // corner where reading starts says which (the right one right to left)
    Rectangle {
        id: castSubtitleNote
        objectName: "castSubtitleNote"
        property string text: ""
        // the subtitles last seen ("\u0001": none yet, since the cast began)
        property string _seen: "\u0001"
        // a media that ends unselects its tracks and removes them: nobody
        // turned the subtitles off (until the next media lists its own)
        property bool _ending: false
        function refresh() {
            const model = Player.subtitleTracks
            const names = []
            for (let i = 0; i < model.count; ++i) {
                const index = model.index(i, 0)
                if (model.data(index, Qt.CheckStateRole))
                    names.push(model.data(index, Qt.DisplayRole))
            }
            const now = names.join(" + ")
            if (Player.rendererManager.useRenderer && !_ending && _seen !== "\u0001" && now !== _seen) {
                text = now.length ? qsTr("Subtitles on the TV: %1").arg(now) : qsTr("Subtitles off on the TV")
                castNoteTimer.restart()
            }
            _seen = Player.rendererManager.useRenderer ? now : "\u0001"
        }
        Connections {
            target: Player.subtitleTracks
            function onDataChanged() { castSubtitleNote.refresh() }
            function onModelReset() { castSubtitleNote.refresh() }
            function onRowsInserted() { castSubtitleNote._ending = false; castSubtitleNote.refresh() }
            function onRowsRemoved() { castSubtitleNote.refresh() }
        }
        Connections {
            target: Player
            function onMediaStopping() { castSubtitleNote._ending = true }
        }
        Connections {
            target: Player.rendererManager
            function onUseRendererChanged() { castSubtitleNote.refresh() }
        }
        Timer { id: castNoteTimer; interval: 3000 }

        z: 3
        visible: opacity > 0
        opacity: castNoteTimer.running ? 1 : 0
        Behavior on opacity { NumberAnimation { duration: VLCStyle.duration_short } }
        anchors.top: parent.top
        anchors.topMargin: topBar.height + VLCStyle.dp(12, VLCStyle.scale)
        anchors.left: parent.left
        anchors.leftMargin: VLCStyle.dp(16, VLCStyle.scale)
        width: Math.min(noteRow.implicitWidth + VLCStyle.dp(28, VLCStyle.scale),
                        rootPlayer.width - VLCStyle.dp(32, VLCStyle.scale))
        height: VLCStyle.dp(40, VLCStyle.scale)
        radius: VLCStyle.dp(8, VLCStyle.scale)
        color: VLCStyle.redesign.color("#141414", "#c4c4c3")
        border.width: 1
        border.color: VLCStyle.redesign.color(VLCStyle.redesign.separator, "#9c9c9b")
        Accessible.role: Accessible.AlertMessage
        Accessible.name: text

        Row {
            id: noteRow
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: VLCStyle.dp(14, VLCStyle.scale)
            spacing: VLCStyle.dp(8, VLCStyle.scale)
            Image {
                anchors.verticalCenter: parent.verticalCenter
                source: "qrc:///redesign/track-subtitles-active.svg"
                width: VLCStyle.dp(20, VLCStyle.scale)
                height: width
                sourceSize: Qt.size(width, height)
                smooth: !VLCStyle.redesign.svgExact(width, height, Screen.devicePixelRatio)
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, rootPlayer.width - VLCStyle.dp(90, VLCStyle.scale))
                textFormat: Text.PlainText
                text: castSubtitleNote.text
                elide: Text.ElideRight
                color: VLCStyle.redesign.color("#EAEAEA", "#2e2e2e")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: VLCStyle.dp(14, VLCStyle.scale)
            }
        }
    }

    // Casting: the media plays on a TV (CastButton). Here, which one, and the
    // way back to this computer; the bar goes on controlling it
    Rectangle {
        id: castingCard
        objectName: "castingCard"
        visible: Player.rendererManager.useRenderer
                 && (!Player.rendererManager.displayHere || !Player.rendererManager.displayHereAvailable
                     || rootPlayer._castTrouble)
        anchors.centerIn: parent
        z: 2
        width: Math.min(castColumn.implicitWidth + VLCStyle.dp(72, VLCStyle.scale),
                        rootPlayer.width - VLCStyle.dp(32, VLCStyle.scale))
        height: castColumn.implicitHeight + VLCStyle.dp(56, VLCStyle.scale)
        radius: VLCStyle.dp(14, VLCStyle.scale)
        color: VLCStyle.redesign.color("#141414", "#c4c4c3")
        border.width: 1
        border.color: VLCStyle.redesign.color(VLCStyle.redesign.separator, "#9c9c9b")

        ColumnLayout {
            id: castColumn
            anchors.centerIn: parent
            width: Math.min(implicitWidth, castingCard.width - VLCStyle.dp(48, VLCStyle.scale))
            spacing: VLCStyle.dp(12, VLCStyle.scale)

            Impl.IconImage {
                id: castIcon
                Layout.alignment: Qt.AlignHCenter
                Layout.preferredWidth: VLCStyle.dp(48, VLCStyle.scale)
                Layout.preferredHeight: VLCStyle.dp(48, VLCStyle.scale)
                source: "qrc:///redesign/icons/cast/large.svg"
                sourceSize: Qt.size(VLCStyle.dp(48, VLCStyle.scale), VLCStyle.dp(48, VLCStyle.scale))
                color: rootPlayer._castTrouble ? VLCStyle.redesign.color("#8F8F8F", "#2e2e2e")
                                               : VLCStyle.redesign.accent
                // connecting: it breathes until the device plays
                readonly property bool connecting: castingCard.visible
                    && Player.rendererManager.castStatus === RendererManager.CastConnecting
                SequentialAnimation on opacity {
                    running: castIcon.connecting
                    loops: Animation.Infinite
                    NumberAnimation { from: 1; to: 0.35; duration: 700; easing.type: Easing.InOutQuad }
                    NumberAnimation { from: 0.35; to: 1; duration: 700; easing.type: Easing.InOutQuad }
                    onRunningChanged: if (!running) castIcon.opacity = 1
                }
            }
            Text {
                objectName: "castTitle"
                Layout.alignment: Qt.AlignHCenter
                Layout.maximumWidth: rootPlayer.width - VLCStyle.dp(96, VLCStyle.scale)
                textFormat: Text.PlainText
                text: Player.rendererManager.castStatus === RendererManager.CastFailed
                      ? qsTr("Not playing on %1").arg(Player.rendererManager.rendererName)
                      : Player.rendererManager.castStatus === RendererManager.CastConnecting
                        ? qsTr("Connecting to %1…").arg(Player.rendererManager.rendererName)
                        : Player.rendererManager.rendererVideo
                          ? qsTr("Playing on %1").arg(Player.rendererManager.rendererName)
                          : qsTr("The sound plays on %1").arg(Player.rendererManager.rendererName)
                color: VLCStyle.redesign.color(VLCStyle.redesign.textPrimary, "#2e2e2e")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: VLCStyle.dp(18, VLCStyle.scale)
                font.weight: Font.Medium
                elide: Text.ElideRight
            }
            // what plays there
            Text {
                Layout.alignment: Qt.AlignHCenter
                Layout.maximumWidth: rootPlayer.width - VLCStyle.dp(96, VLCStyle.scale)
                visible: text !== ""
                // (a file without a title: its name, as the window says it)
                textFormat: Text.PlainText
                text: Player.title !== "" ? Player.title : Player.name
                color: VLCStyle.redesign.color("#B8B8B8", "#2e2e2e")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: VLCStyle.dp(14, VLCStyle.scale)
                elide: Text.ElideRight
            }
            Text {
                Layout.alignment: Qt.AlignHCenter
                Layout.maximumWidth: rootPlayer.width - VLCStyle.dp(96, VLCStyle.scale)
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                visible: !rootPlayer._castTrouble
                text: qsTr("Pause, seek and change the subtitles here: the TV follows.")
                color: VLCStyle.redesign.color("#8F8F8F", "#2e2e2e")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: VLCStyle.dp(13, VLCStyle.scale)
            }
            // why it failed; or, before it does, that the device reads the
            // media from this computer and Windows Firewall keeps it out
            Text {
                objectName: "castFirewallText"
                Layout.alignment: Qt.AlignHCenter
                Layout.maximumWidth: Math.min(VLCStyle.dp(400, VLCStyle.scale),
                                              rootPlayer.width - VLCStyle.dp(96, VLCStyle.scale))
                visible: rootPlayer._castTrouble
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
                text: Player.rendererManager.castStatus === RendererManager.CastFailed
                      ? Player.rendererManager.castMessage
                      : qsTr("Windows Firewall doesn't let %1 connect to this computer to read the media.")
                        .arg(Player.rendererManager.rendererName)
                color: VLCStyle.redesign.accent
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: VLCStyle.dp(13, VLCStyle.scale)
            }
            Widgets.RedesignButton {
                objectName: "castFirewallButton"
                Layout.alignment: Qt.AlignHCenter
                visible: Player.rendererManager.firewallBlocked
                enabled: !Player.rendererManager.firewallAllowing
                accent: true
                text: Player.rendererManager.firewallAllowing ? qsTr("Waiting for Windows…")
                      : Player.rendererManager.firewallPublic ? qsTr("Allow on public networks too")
                      : qsTr("Allow on private networks")
                onClicked: Player.rendererManager.allowFirewall()
            }
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: VLCStyle.dp(4, VLCStyle.scale)
                spacing: VLCStyle.dp(10, VLCStyle.scale)
                visible: Player.rendererManager.castStatus === RendererManager.CastFailed
                         && !Player.rendererManager.firewallBlocked
                Widgets.RedesignButton {
                    objectName: "castRetryButton"
                    accent: true
                    text: qsTr("Try again")
                    onClicked: Player.rendererManager.retry()
                }
                Widgets.RedesignButton {
                    objectName: "castPlayHereButton"
                    text: qsTr("Play here")
                    onClicked: Player.rendererManager.disableRenderer()
                }
            }
            Widgets.RedesignButton {
                objectName: "stopCastingButton"
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: VLCStyle.dp(4, VLCStyle.scale)
                visible: !(Player.rendererManager.castStatus === RendererManager.CastFailed
                           && !Player.rendererManager.firewallBlocked)
                text: Player.rendererManager.firewallBlocked ? qsTr("Play here") : qsTr("Stop casting")
                onClicked: Player.rendererManager.disableRenderer()
            }
        }
    }

    // Casting with the picture here too: a small bar instead of the card,
    // what plays there and the way back
    Rectangle {
        id: castingBadge
        objectName: "castingBadge"
        visible: Player.rendererManager.useRenderer && Player.rendererManager.displayHere
                 && Player.rendererManager.displayHereAvailable && !rootPlayer._castTrouble
        z: 2
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: topBar.bottom
        anchors.topMargin: VLCStyle.dp(12, VLCStyle.scale)
        width: Math.min(badgeRow.implicitWidth + VLCStyle.dp(28, VLCStyle.scale),
                        rootPlayer.width - VLCStyle.dp(32, VLCStyle.scale))
        height: VLCStyle.dp(38, VLCStyle.scale)
        radius: height / 2
        color: VLCStyle.redesign.color("#141414", "#c4c4c3")
        border.width: 1
        border.color: VLCStyle.redesign.color(VLCStyle.redesign.separator, "#9c9c9b")

        RowLayout {
            id: badgeRow
            anchors.centerIn: parent
            width: Math.min(implicitWidth, castingBadge.width - VLCStyle.dp(28, VLCStyle.scale))
            spacing: VLCStyle.dp(10, VLCStyle.scale)

            Impl.IconImage {
                Layout.preferredWidth: VLCStyle.dp(20, VLCStyle.scale)
                Layout.preferredHeight: VLCStyle.dp(20, VLCStyle.scale)
                source: "qrc:///redesign/icons/cast/large.svg"
                sourceSize: Qt.size(VLCStyle.dp(20, VLCStyle.scale), VLCStyle.dp(20, VLCStyle.scale))
                color: VLCStyle.redesign.accent
            }
            Text {
                Layout.fillWidth: true
                textFormat: Text.PlainText
                text: Player.rendererManager.castStatus === RendererManager.CastConnecting
                      ? qsTr("Connecting to %1…").arg(Player.rendererManager.rendererName)
                      : qsTr("Also on %1").arg(Player.rendererManager.rendererName)
                color: VLCStyle.redesign.color(VLCStyle.redesign.textPrimary, "#2e2e2e")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: VLCStyle.dp(14, VLCStyle.scale)
                elide: Text.ElideRight
            }
            T.AbstractButton {
                objectName: "castingBadgeStop"
                focusPolicy: Qt.StrongFocus
                text: qsTr("Stop casting")
                Accessible.name: text
                implicitWidth: stopText.implicitWidth + VLCStyle.dp(16, VLCStyle.scale)
                implicitHeight: VLCStyle.dp(26, VLCStyle.scale)
                background: Rectangle {
                    radius: height / 2
                    color: parent.hovered || parent.visualFocus ? VLCStyle.redesign.color("#262626", "#9c9c9b")
                                                                : "transparent"
                }
                contentItem: Text {
                    id: stopText
                    textFormat: Text.PlainText
                    text: parent.text
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    color: VLCStyle.redesign.accent
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: VLCStyle.dp(13, VLCStyle.scale)
                    font.weight: Font.Medium
                }
                onClicked: Player.rendererManager.disableRenderer()
            }
        }
    }

    QmlAudioContextMenu {
        id: audioContextMenu

        ctx: MainCtx
    }

    // The menu of a right click on the music view (AudioContent asks for it:
    // the handler below didn't get the clicks there)
    function showAudioContextMenu(globalPoint) {
        audioContextMenu.popup(globalPoint)
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        enabled: !MainCtx.hasEmbededVideo

        onTapped: (eventPoint, button) => {
            if (button & Qt.RightButton) {
                audioContextMenu.popup(eventPoint.globalPosition)
            }
        }
    }

    // The mouse's Back and Forward buttons. With an action of the user's
    // choice on the Browser Back or Browser Forward key (the shortcuts
    // editor takes these buttons as those keys, #361): that action, as from
    // the keyboard, Live TV's own first. Else Back leaves the player, as it
    // always did
    MouseArea {
        anchors.fill: parent
        acceptedButtons: Qt.BackButton | Qt.ForwardButton
        propagateComposedEvents: true
        cursorShape: undefined
        onClicked: (mouse) => {
            const key = mouse.button === Qt.BackButton ? Qt.Key_Back : Qt.Key_Forward
            if (tvOverlay.item && tvOverlay.item.takeAssignedKey(key, mouse.modifiers))
                return
            if (MainCtx.takeMouseKey(key, mouse.modifiers))
                return
            if (mouse.button === Qt.BackButton)
                MainCtx.playerView = false
        }
    }

    //filter key events to keep toolbar
    //visible when user navigates within the control bar
    KeyEventFilter {
    id: filter
    target: MainCtx.intfMainWindow

        Keys.onPressed: (event) => {
            if (Player.isInteractive)
                interactiveAutoHideTimer.restart()
            // in full screen with the feedback of the shortcuts: a key of
            // the hotkeys shows what it did, not the controls (the mouse,
            // Tab, Enter and the menu key still show them)
            else if (!shortcutFeedback.takesKey(event))
                playerToolbarVisibilityFSM.keyboardMove()
        }
    }
}
