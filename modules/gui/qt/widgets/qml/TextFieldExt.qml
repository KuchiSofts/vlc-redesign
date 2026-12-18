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
import QtQuick.Controls.Basic


import VLC.Style

TextField {
    id: control

    Theme.colorSet: Theme.TextField
    Theme.focused: control.activeFocus
    Theme.hovered: control.hovered
    Theme.enabled: control.enabled

    selectedTextColor : control.Theme.fg.highlight
    selectionColor : control.Theme.bg.highlight
    color : control.Theme.fg.primary
    placeholderTextColor: control.Theme.fg.secondary

    font.pixelSize: VLCStyle.fontSize_normal

    // from the start of the field: the right in a right to left layout
    // (Hebrew, Arabic...), whatever is typed
    horizontalAlignment: Text.AlignLeft
    verticalAlignment: Text.AlignVCenter

    property real radius

    background: Rectangle {
        implicitWidth: 200
        implicitHeight: 40
        border.width: control.enabled ? VLCStyle.dp(2, VLCStyle.scale) : 0
        color: control.Theme.bg.primary
        border.color: control.Theme.border
        border.pixelAligned: (radius < Number.EPSILON)
        radius: control.radius
    }

}
