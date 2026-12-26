/*****************************************************************************
 * Copyright (C) 2020 VLC authors and VideoLAN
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
import QtQuick.Window
import QtQuick.Templates as T

import VLC.MainInterface
import VLC.Style
import VLC.Widgets as Widgets
import VLC.Playlist
import VLC.Player
import VLC.Util

T.Control {
    id: root
    width: Helpers.alignRound(320, _alignNumber)
    height: Helpers.alignRound(180, _alignNumber)

    // Default size is always aligned, this only
    // controls position alignment. Note that
    // setting this may make dragging less smooth,
    // depending on how big is the denominator
    // for the fractional DPR (the bigger, the
    // worse). See `Helpers::denominatorForFloat()`.
    property bool pixelAlignedForDPR: !MainCtx.videoSurfaceCanHaveFractionalPosition

    transform: Translate {
        x: (root.x !== targetX) ? (targetX - root.x) : 0.0
        y: (root.y !== targetY) ? (targetY - root.y) : 0.0

        // If there is not enough space, the minimum may exceed the maximum: use the maximum then.
        readonly property real alignedXMax: Helpers.alignDown(root.dragXMax, root._alignNumber)
        readonly property real alignedXMin: Math.min(Helpers.alignUp(root.dragXMin, root._alignNumber), alignedXMax)
        readonly property real alignedYMax: Helpers.alignDown(root.dragYMax, root._alignNumber)
        readonly property real alignedYMin: Math.min(Helpers.alignUp(root.dragYMin, root._alignNumber), alignedYMax)

        // The drag bounds are those of the item that is dragged: they hold this item's own
        // place only when it is that item. Inside the mini player card (the card is dragged)
        // its place is one in the card, and the bounds would push the video out of it.
        readonly property bool bounded: root.dragTarget === root

        readonly property real targetX: root.pixelAlignedForDPR ? (bounded ? Helpers.clamp(Helpers.alignRound(root.x, root._alignNumber),
                                                                                           alignedXMin, alignedXMax)
                                                                           : Helpers.alignRound(root.x, root._alignNumber))
                                                                : (MainCtx.videoSurfaceCanHaveFractionalPosition ? root.x
                                                                                                                 : Math.round(root.x))
        readonly property real targetY: root.pixelAlignedForDPR ? (bounded ? Helpers.clamp(Helpers.alignRound(root.y, root._alignNumber),
                                                                                           alignedYMin, alignedYMax)
                                                                           : Helpers.alignRound(root.y, root._alignNumber))
                                                                : (MainCtx.videoSurfaceCanHaveFractionalPosition ? root.y
                                                                                                                 : Math.round(root.y))
    }

    objectName: "pip window"

    property real dragXMin: 0
    property real dragXMax: 0
    property real dragYMin: undefined
    property real dragYMax: undefined
    property Item dragTarget: root

    property int textStyle: Text.Outline

    // `hideControls` being `false` does not necessarily mean that the buttons are shown:
    property bool hideControls: MainCtx.usingTouch // By default controls are hidden with touch

    Accessible.role: Accessible.Graphic
    Accessible.focusable: false
    Accessible.name: qsTr("video content")

    property real _eDPR: MainCtx.effectiveDevicePixelRatio(Window.window) || 1.0
    readonly property int _alignNumber: pixelAlignedForDPR ? Helpers.denominatorForFloat(_eDPR) : 1

    Connections {
        target: MainCtx

        function onIntfDevicePixelRatioChanged() {
            root._eDPR = MainCtx.effectiveDevicePixelRatio(root.Window.window) || 1.0
        }
    }

    Drag.active: dragHandler.active

    Drag.onActiveChanged: {
        dragTarget.anchors.left = undefined
        dragTarget.anchors.right = undefined
        dragTarget.anchors.top = undefined
        dragTarget.anchors.bottom = undefined
        dragTarget.anchors.verticalCenter = undefined
        dragTarget.anchors.horizontalCenter = undefined
    }

    TapHandler {
        dragThreshold: dragHandler.dragThreshold

        onDoubleTapped: (eventPoint, button) => {
            // Docs are lying, there is no `deviceType`: QTBUG-135104
            if (eventPoint.device.type !== PointerDevice.TouchScreen)
                MainCtx.playerView = true
        }

        onTapped: (eventPoint, button) => {
            // Docs are lying, there is no `deviceType`: QTBUG-135104
            if (eventPoint.device.type === PointerDevice.TouchScreen) {
                // Breaking the initial binding is intentional here:
                root.hideControls = !root.hideControls
            } else {
                MainPlaylistController.togglePlayPause()
            }
        }
    }

    DragHandler {
        id: dragHandler

        target: root.dragTarget

        cursorShape: Qt.DragMoveCursor

        dragThreshold: 0

        grabPermissions: PointerHandler.CanTakeOverFromAnything

        xAxis.minimum: root.dragXMin
        xAxis.maximum: root.dragXMax
        yAxis.minimum: root.dragYMin
        yAxis.maximum: root.dragYMax
    }

    background: VideoSurface {
        id: videoSurface
        videoSurfaceProvider: MainCtx.videoSurfaceProvider

        color: (hovered ||
                playButton?.hovered ||
                previousButton?.hovered ||
                nextButton?.hovered ||
                closeButton?.hovered ||
                fullscreenButton?.hovered) ? "#66000000" : "transparent"

        // It is acceptable for effects to exceed the boundaries of the
        // parent. They are an exception to the "hypothetical clip test".
        Widgets.DefaultShadow {

        }

        // Without a video, the cover of the media. Above the surface (it
        // clears what is below it), so it carries the hover shade itself.
        Rectangle {
            anchors.fill: parent
            visible: !MainCtx.hasEmbededVideo || !Player.hasVideoOutput
            color: VLCStyle.redesign.tinted("#090909")

            Image {
                anchors.fill: parent
                anchors.margins: VLCStyle.dp(10, VLCStyle.scale)
                source: Player.artwork.toString() !== "" ? VLCAccessImage.uri(Player.artwork)
                                                         : VLCStyle.noArtAlbumCover
                sourceSize: Qt.size(width * 2, height * 2)
                fillMode: Image.PreserveAspectFit
                asynchronous: true
            }

            Rectangle {
                anchors.fill: parent
                color: videoSurface.color
            }
        }
    }

    contentItem: Item {
        visible: !root.hideControls &&
                 (videoSurface.hovered ||
                 playButton.hovered ||
                 previousButton.hovered ||
                 nextButton.hovered ||
                 closeButton.hovered ||
                 fullscreenButton.hovered)

        Row {
            anchors.centerIn: parent
            spacing: VLCStyle.dp(12, VLCStyle.scale)

            // Previous Play Next in this order in right to left languages
            // too, as the bar of the player (see ControlBar)
            LayoutMirroring.enabled: false
            LayoutMirroring.childrenInherit: true

            Widgets.IconButton {
                id: previousButton
                width: VLCStyle.dp(32, VLCStyle.scale)
                height: VLCStyle.dp(48, VLCStyle.scale)
                contentItem: Impl.IconImage {
                    color: VLCStyle.redesign.tinted("#eaeaea")
                    source: "qrc:///redesign/icons/previous/default.svg"
                    fillMode: Image.PreserveAspectFit
                    sourceSize: Qt.size(VLCStyle.dp(24, VLCStyle.scale), VLCStyle.dp(24, VLCStyle.scale))
                }
                text: VLCIcons.previous
                textStyle: root.textStyle
                description: qsTr("Previous item")
                enabled: MainPlaylistController.hasPrev
                onClicked: MainPlaylistController.prev()
            }

            Widgets.IconButton {
                id: playButton
                width: VLCStyle.dp(48, VLCStyle.scale)
                height: width
                contentItem: Impl.IconImage {
                    color: VLCStyle.redesign.tinted("#eaeaea")
                    source: "qrc:///redesign/icons/" +
                            (Player.playingState === Player.PLAYING_STATE_PLAYING ? "pause" : "play") +
                            "/default.svg"
                    fillMode: Image.PreserveAspectFit
                    sourceSize: Qt.size(VLCStyle.dp(48, VLCStyle.scale), VLCStyle.dp(48, VLCStyle.scale))
                }

                font.pixelSize: VLCStyle.icon_large

                description: qsTr("Play or pause")

                AccessibleCompat.id: "pipPlayButton"

                text: (Player.playingState !== Player.PLAYING_STATE_PAUSED
                       && Player.playingState !== Player.PLAYING_STATE_STOPPED)
                      ? VLCIcons.pause_filled
                      : VLCIcons.play_filled

                textStyle: root.textStyle

                onClicked: MainPlaylistController.togglePlayPause()
            }

            Widgets.IconButton {
                id: nextButton
                width: VLCStyle.dp(32, VLCStyle.scale)
                height: VLCStyle.dp(48, VLCStyle.scale)
                contentItem: Impl.IconImage {
                    color: VLCStyle.redesign.tinted("#eaeaea")
                    source: "qrc:///redesign/icons/next/default.svg"
                    fillMode: Image.PreserveAspectFit
                    sourceSize: Qt.size(VLCStyle.dp(24, VLCStyle.scale), VLCStyle.dp(24, VLCStyle.scale))
                }
                text: VLCIcons.next
                textStyle: root.textStyle
                description: qsTr("Next item")
                enabled: MainPlaylistController.hasNext
                onClicked: MainPlaylistController.next()
            }
        }

        Widgets.IconButton {
            id: closeButton

            anchors {
                top: parent.top
                topMargin: VLCStyle.margin_small
                left: parent.left
                leftMargin: VLCStyle.margin_small
            }

            font.pixelSize: VLCStyle.icon_PIP
            description: qsTr("close video")

            AccessibleCompat.id: "pipCloseButton"

            text: VLCIcons.close

            textStyle: root.textStyle

            onClicked: MainPlaylistController.stop()
        }

        Widgets.IconButton {
            id: fullscreenButton

            anchors {
                top: parent.top
                topMargin: VLCStyle.margin_small
                right: parent.right
                rightMargin: VLCStyle.margin_small
            }

            font.pixelSize: VLCStyle.icon_PIP

            description: qsTr("maximize player")

            AccessibleCompat.id: "pipFullscreenButton"

            text: VLCIcons.fullscreen

            textStyle: root.textStyle

            onClicked: MainCtx.playerView = true
        }
    }
}
