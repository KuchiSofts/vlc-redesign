/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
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

import VLC.Style
import VLC.Util

// The border around the video (Figma "Player", Frame 312, and "Player - hide
// UI"), the player's and Hide UI's alike: bands of the bars' colour beside
// the video and its rounded corners. Only the corners are drawn over the
// video (the video layer is under the interface). Placed beside `video`,
// under the same parent: before it when it draws nothing (the player's),
// after it when it clears its own rectangle (Hide UI's VideoSurface), so the
// corners stay on top.
Item {
    id: root

    // the item the video is drawn in, a sibling of this one
    required property Item video
    // the bands: left and right (and how far the top and bottom ones reach
    // out on each side), top, bottom
    property real sideWidth: 0
    property real topWidth: sideWidth
    property real bottomWidth: sideWidth
    // a side with no band (the one next to the player's library)
    property bool leftBand: true
    property bool rightBand: true

    // The corners: the design's 9 pixels with its 10-pixel border, one more
    // than a thinner border, none without one
    readonly property real designRadius: VLCStyle.dp(9, VLCStyle.scale)
    readonly property real radius: sideWidth <= 0 ? 0
                                   : Math.min(designRadius, sideWidth + VLCStyle.dp(1, VLCStyle.scale))
    readonly property color color: VLCStyle.redesign.color(VLCStyle.redesign.playerControlBackground, "#ababaa",
                                                           VLCStyle.palette.isDark)
    // The corners' pictures are in the default look's colours (#1B1B1B dark,
    // #ABABAA light). Another colour (high contrast, a theme) is put in their
    // place, so the corners always match the bands.
    readonly property bool _defaultColour: Qt.colorEqual(color, VLCStyle.palette.isDark ? "#1b1b1b" : "#ababaa")

    // the pointer moved on a band (the views count it as a move on the video)
    signal pointerMoved(point scenePosition)

    anchors.fill: parent

    component Band: Rectangle {
        color: root.color
        visible: width > 0 && height > 0
        HoverHandler {
            onPointChanged: {
                if (hovered)
                    root.pointerMoved(point.scenePosition)
            }
        }
    }

    Band {
        x: root.video.x - width
        y: root.video.y - root.topWidth
        width: root.leftBand ? root.sideWidth : 0
        height: root.video.height + root.topWidth + root.bottomWidth
    }
    Band {
        x: root.video.x + root.video.width
        y: root.video.y - root.topWidth
        width: root.rightBand ? root.sideWidth : 0
        height: root.video.height + root.topWidth + root.bottomWidth
    }
    Band {
        x: root.video.x - root.sideWidth
        y: root.video.y - root.topWidth
        width: root.video.width + 2 * root.sideWidth
        height: root.topWidth
    }
    Band {
        x: root.video.x - root.sideWidth
        y: root.video.y + root.video.height
        width: root.video.width + 2 * root.sideWidth
        height: root.bottomWidth
    }

    // The rounded corners (radius 9 in the design), inside the video's
    // rectangle: the bar colour outside the quarter circle, its coverage as
    // Figma draws it
    Repeater {
        model: root.radius > 0 ? 4 : 0

        // drawn 1:1 (a coloured icon is filtered half a pixel off)
        Image {
            required property int index
            readonly property bool atRight: index === 1 || index === 3
            readonly property bool atBottom: index >= 2
            readonly property string picture: "qrc:///redesign/player/corner-" + (atBottom ? "b" : "t")
                                              + (atRight ? "r" : "l")

            // drawn at the size shown (an SVG: sharp at any scale and zoom;
            // a recoloured one gets the same size from Qt)
            sourceSize: Qt.size(width, height)
            x: atRight ? root.video.x + root.video.width - width : root.video.x
            y: atBottom ? root.video.y + root.video.height - height : root.video.y
            width: root.radius
            height: width
            smooth: false
            // (a recoloured picture is drawn on another thread: the last one
            // stays until it is ready, no square corner in between)
            retainWhileLoading: true
            opacity: root.color.a
            source: root._defaultColour
                    ? picture + (VLCStyle.palette.isDark ? "-dark" : "-light") + ".svg"
                    : SVGColorImage.colorize(picture + "-dark.svg").any({ "#1B1B1B": root.color }).uri()
        }
    }
}
