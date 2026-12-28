/*
 * Copyright (C) 2026 VLC authors and VideoLAN
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License, version 2 or later.
 */
import QtQuick
import QtQuick.Controls.Basic as Controls
import QtQuick.Controls.impl as Impl
import QtQuick.Templates as T

import VLC.MainInterface
import VLC.Playlist
import VLC.Player
import VLC.Style
import VLC.Widgets as Widgets

T.Control {
    id: root
    objectName: "libraryMiniPlayer"
    Accessible.name: qsTr("Mini player")

    property real dragXMin: 0
    property real dragXMax: 0
    property real dragYMin: 0
    property real dragYMax: 0
    // Maximum height of the card (negative: uncapped); when smaller than the
    // expanded card, the queue drawer shrinks to fit instead of overflowing
    property real maximumHeight: -1
    property bool queueExpanded: false
    readonly property bool lightTheme: !VLCStyle.palette.isDark
    // Parent folder of a local media (a stream has none: not its host)
    readonly property string folderName: {
        const url = Player.url.toString()
        if (!url.startsWith("file://"))
            return ""
        // (a path can hold bytes that are not valid UTF-8: kept as written)
        const decoded = (text) => { try { return decodeURIComponent(text) } catch (e) { return text } }
        const parts = decoded(url).split("/")
        return parts.length > 1 ? parts[parts.length - 2] : ""
    }

    // Figma "Miniplayer": padding 8, "Frame 112" of 230, 20, "Frame 115"
    // (4, the title 19, 14, the row 32, 4)
    padding: VLCStyle.dp(8, VLCStyle.scale)
    implicitWidth: VLCStyle.dp(391, VLCStyle.scale)
    readonly property real _baseHeight: topPadding + bottomPadding +
                                        _frameHeight + VLCStyle.dp(20 + 4 + 19 + 14 + 32 + 4, VLCStyle.scale)
    implicitHeight: _baseHeight + (queueExpanded ? queueArea.height : 0)
    // "Frame 112": the video and the seek bar, 230 for the video of 211;
    // narrower, the video is lower (16:9) and the frame with it
    readonly property real _frameHeight: video.height + VLCStyle.dp(19, VLCStyle.scale)
    background: Rectangle {
        color: VLCStyle.redesign.color(VLCStyle.redesign.playerControlBackground, "#ababaa")
        radius: VLCStyle.dp(14, VLCStyle.scale)
        border.width: root.lightTheme || VLCStyle.redesign.highContrast ? 1 : 0
        border.color: VLCStyle.redesign.highContrast ? VLCStyle.redesign.border : VLCStyle.redesign.tinted("#858585")

        // Figma: drop shadow 0 0, blur 11.8, #000000 38 %
        Widgets.RoundedRectangleShadow {
            visible: !root.lightTheme
            color: Qt.rgba(0, 0, 0, 0.38)
            blurRadius: 5.9 * VLCStyle.scale // (dp() rounds to whole pixels)
        }
    }
    contentItem: Item {
        // Figma 970:3091: the queue fills the top of the card, edge to edge
        // (out of the padding), the video 8 under it
        MiniPlayerQueue {
            id: queueArea
            x: -root.leftPadding
            y: -root.topPadding
            width: parent.width + root.leftPadding + root.rightPadding
            height: root.maximumHeight >= 0
                    ? Math.min(implicitHeight, Math.max(0, root.maximumHeight - root._baseHeight))
                    : implicitHeight
            visible: root.queueExpanded && height > 0
            // the card's border and radius (background)
            edge: root.lightTheme ? 1 : 0
            radius: VLCStyle.dp(14, VLCStyle.scale)
        }

        PIPPlayer {
            id: video
            objectName: "miniPlayerVideo"
            y: root.queueExpanded ? queueArea.y + queueArea.height + root.topPadding : 0
            width: parent.width
            // Figma: 375 x 210.94
            height: Math.round(width * 9 / 16)
            dragTarget: root
            dragXMin: root.dragXMin
            dragXMax: root.dragXMax
            dragYMin: root.dragYMin
            dragYMax: root.dragYMax
            hideControls: false
        }

        // the rounded corners of the video (radius 6): the panel around them,
        // as far as its edge (8: the outer radius is the panel's 14)
        Rectangle {
            readonly property real cover: root.leftPadding
            x: video.x - cover
            y: video.y - cover
            width: video.width + 2 * cover
            height: video.height + 2 * cover
            radius: VLCStyle.dp(6, VLCStyle.scale) + cover
            color: "transparent"
            border.width: cover
            border.color: VLCStyle.redesign.color(VLCStyle.redesign.playerControlBackground, "#ababaa")
        }
        // Figma: a border of 2 #090909 inside
        Rectangle {
            x: video.x
            y: video.y
            width: video.width
            height: video.height
            radius: VLCStyle.dp(6, VLCStyle.scale)
            color: "transparent"
            border.width: VLCStyle.dp(2, VLCStyle.scale)
            border.color: VLCStyle.redesign.color(VLCStyle.redesign.seekBackground, "#dedede")
        }

        Controls.Slider {
            id: seek
            objectName: "miniPlayerSeek"
            // the time from left to right in right to left languages too
            // (as SliderBar)
            LayoutMirroring.enabled: false
            LayoutMirroring.childrenInherit: true
            // Figma "Frame 21": 4 under the video, 375 x 16
            y: video.y + video.height + VLCStyle.dp(4, VLCStyle.scale)
            z: 1
            width: parent.width
            height: VLCStyle.dp(16, VLCStyle.scale)
            padding: 0
            from: 0
            to: 1
            // (the range, under the names Qt reads it from for assistive tools: it was told as 0 to 0)
            readonly property real minimumValue: from
            readonly property real maximumValue: to
            enabled: Player.seekable
            Accessible.name: qsTr("Playback position")

            Connections {
                target: seek.visible ? Player : null
                function onPositionChanged() { seek.value = Player.position }
            }

            function _refreshPosition() {
                if (visible)
                    value = Player.samplePosition()
            }

            onVisibleChanged: _refreshPosition()
            Component.onCompleted: _refreshPosition()

            // Dragged: key frame seeks, at most one every 150 ms (a precise
            // seek decodes up to seconds of frames), the release precisely,
            // as SliderBar does
            onMoved: {
                if (!pressed) {
                    Player.position = value
                    return
                }
                fastSeekTimer.pending = value
                fastSeekTimer.moved = true
                if (!fastSeekTimer.running)
                    fastSeekTimer.start()
            }
            onPressedChanged: {
                if (pressed)
                    return
                fastSeekTimer.stop()
                fastSeekTimer.pending = -1
                // (a click moves it on release, still pressed)
                if (fastSeekTimer.moved)
                    Player.position = value
                fastSeekTimer.moved = false
            }
            Timer {
                id: fastSeekTimer
                property real pending: -1
                property bool moved: false
                interval: 150
                onTriggered: {
                    if (pending < 0 || !seek.pressed)
                        return
                    Player.setPositionFast(pending)
                    pending = -1
                    restart()
                }
            }
            Keys.onLeftPressed: Player.jumpBwd()
            Keys.onRightPressed: Player.jumpFwd()
            // Figma: the track radius 6 #090909, the fill 2 inside, radius 4,
            // #371F06
            background: Rectangle {
                color: VLCStyle.redesign.color(VLCStyle.redesign.seekBackground, "#dedede")
                border.width: VLCStyle.redesign.highContrast ? 1 : 0
                border.color: VLCStyle.redesign.border
                radius: VLCStyle.dp(6, VLCStyle.scale)
                Rectangle {
                    readonly property real inset: VLCStyle.dp(2, VLCStyle.scale)
                    x: inset
                    y: inset
                    visible: width > 0
                    width: Math.max(0, (parent.width - 2 * inset) * seek.visualPosition)
                    height: parent.height - 2 * inset
                    radius: VLCStyle.dp(4, VLCStyle.scale)
                    color: VLCStyle.redesign.highContrast ? VLCStyle.redesign.seekFill
                           : root.lightTheme
                           ? Qt.rgba(VLCStyle.redesign.accent.r, VLCStyle.redesign.accent.g,
                                     VLCStyle.redesign.accent.b, 0.35)
                           : VLCStyle.redesign.accentBackground
                }
            }
            handle: Rectangle {
                width: VLCStyle.dp(7, VLCStyle.scale)
                height: VLCStyle.dp(7, VLCStyle.scale)
                radius: width / 2
                x: Math.max(0, Math.min(seek.width - width, seek.visualPosition * seek.width - width / 2))
                y: (seek.height - height) / 2
                color: VLCStyle.redesign.highContrast ? VLCStyle.redesign.highlightedText : VLCStyle.redesign.accent
                border.width: VLCStyle.redesign.highContrast ? 1 : 0
                border.color: VLCStyle.redesign.accent
                visible: seek.hovered || seek.pressed || seek.visualFocus
            }
        }

        // Figma "Frame 115": padding 4 8, the title (box 19), 14, the row
        Text {
            id: titleLabel
            x: VLCStyle.dp(8, VLCStyle.scale)
            y: video.y + root._frameHeight + VLCStyle.dp(20 + 4, VLCStyle.scale)
            width: parent.width - 2 * x
            height: VLCStyle.dp(19, VLCStyle.scale)
            textFormat: Text.PlainText
            text: Player.name
            color: VLCStyle.redesign.highContrast || !root.lightTheme ? VLCStyle.redesign.textSecondary : VLCStyle.redesign.tinted("#4d4d4d")
            elide: Text.ElideRight
            // (from the right in a right to left layout)
            horizontalAlignment: Text.AlignLeft
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: VLCStyle.dp(16, VLCStyle.scale)
            verticalAlignment: Text.AlignTop
            topPadding: VLCStyle.redesign.textBaseline(0, font.pixelSize) - titleMetrics.ascent
            FontMetrics {
                id: titleMetrics
                font: titleLabel.font
            }
        }

        // the folder and the artist (icon 24, 8, the name), 20 apart
        Row {
            id: details
            // (from the right in a right to left layout; stop dp(4) before queueButton, which keeps two
            // 120 dp names at the 391 dp design width)
            x: LayoutMirroring.enabled ? queueButton.x + queueButton.width + VLCStyle.dp(4, VLCStyle.scale)
                                       : VLCStyle.dp(8, VLCStyle.scale)
            y: titleLabel.y + titleLabel.height + VLCStyle.dp(14, VLCStyle.scale)
            width: Math.max(0, LayoutMirroring.enabled
                               ? parent.width - VLCStyle.dp(8, VLCStyle.scale) - x
                               : queueButton.x - x - VLCStyle.dp(4, VLCStyle.scale))
            height: VLCStyle.dp(32, VLCStyle.scale)
            spacing: VLCStyle.dp(20, VLCStyle.scale)
            clip: true

            readonly property int _visibleCount: (root.folderName ? 1 : 0) + (Player.artist ? 1 : 0)
            readonly property real _textMaxWidth: {
                const n = Math.max(1, _visibleCount)
                const overhead = n * (VLCStyle.redesign.iconSize + VLCStyle.dp(8, VLCStyle.scale))
                                 + (n - 1) * spacing
                return Math.min(VLCStyle.dp(120, VLCStyle.scale),
                                Math.max(0, Math.floor((width - overhead) / n)))
            }

            Repeater {
                model: [
                    { iconName: "folder", label: root.folderName },
                    { iconName: "artist", label: Player.artist }
                ]
                delegate: Row {
                    id: detail
                    required property var modelData
                    visible: detail.modelData.label.length > 0
                    height: details.height
                    spacing: VLCStyle.dp(8, VLCStyle.scale)
                    Impl.ColorImage {
                        anchors.verticalCenter: parent.verticalCenter
                        width: VLCStyle.redesign.iconSize
                        height: width
                        source: "qrc:///redesign/icons/" + detail.modelData.iconName + "/default.svg"
                        color: VLCStyle.redesign.highContrast ? VLCStyle.redesign.textPrimary : "transparent"
                        sourceSize: Qt.size(width, height)
                        fillMode: Image.Pad
                        smooth: false
                    }
                    Text {
                        id: detailText
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.min(implicitWidth, details._textMaxWidth)
                        height: VLCStyle.dp(19, VLCStyle.scale)
                        textFormat: Text.PlainText
                        text: detail.modelData.label
                        color: VLCStyle.redesign.highContrast || !root.lightTheme ? VLCStyle.redesign.textSecondary : VLCStyle.redesign.tinted("#4d4d4d")
                        elide: Text.ElideRight
                        font.family: VLCStyle.redesign.fontFamily
                        font.pixelSize: VLCStyle.dp(16, VLCStyle.scale)
                        verticalAlignment: Text.AlignTop
                        topPadding: VLCStyle.redesign.textBaseline(0, font.pixelSize) - detailMetrics.ascent
                        FontMetrics {
                            id: detailMetrics
                            font: detailText.font
                        }
                    }
                }
            }
        }

        // Figma "Icon Wrapper": 30 x 32, radius 4, padding 4
        Controls.Button {
            id: queueButton
            objectName: "miniPlayerQueueToggle"
            // (on the left in a right to left layout)
            x: LayoutMirroring.enabled ? VLCStyle.dp(8, VLCStyle.scale)
                                       : parent.width - width - VLCStyle.dp(8, VLCStyle.scale)
            y: details.y
            width: VLCStyle.dp(30, VLCStyle.scale)
            height: VLCStyle.dp(32, VLCStyle.scale)
            padding: VLCStyle.dp(4, VLCStyle.scale)
            Accessible.name: root.queueExpanded ? qsTr("Hide queue") : qsTr("Show queue")
            onClicked: root.queueExpanded = !root.queueExpanded
            background: Rectangle {
                radius: VLCStyle.dp(4, VLCStyle.scale)
                color: queueButton.hovered
                       ? VLCStyle.redesign.color(VLCStyle.redesign.controlHoverBackground, "#9c9c9b")
                       : "transparent"
            }
            // Figma 970:3091: the queue open, the icon in the accent (no box)
            contentItem: Item {
                Impl.ColorImage {
                    width: VLCStyle.redesign.iconSize
                    height: width
                    source: root.queueExpanded ? "qrc:///redesign/icons/lists/active.svg"
                                               : "qrc:///redesign/icons/lists/default.svg"
                    sourceSize: Qt.size(width, height)
                    fillMode: Image.Pad
                    smooth: false
                    // (drawn in the default accent: another one tints it)
                    color: root.queueExpanded ? VLCStyle.redesign.accentTint
                           : VLCStyle.redesign.highContrast ? VLCStyle.redesign.textPrimary : "transparent"
                }
            }
        }
    }
}
