/*****************************************************************************
 * Copyright (C) 2023 VLC authors and VideoLAN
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
import VLC.Style
import VLC.Util

Image {
    id: root

    // the logo of the design, in the color of the theme and on its background
    readonly property url logoSource: !VLCStyle.redesign.logoTile && Qt.colorEqual(VLCStyle.redesign.logoColor, "#D37918")
        ? "qrc:///redesign/logo.svg"
        : SVGColorImage.colorize("qrc:///redesign/logo.svg").any({ "#D37918": VLCStyle.redesign.logoColor })
                       .tile(VLCStyle.redesign.logoTile).uri()

    sourceSize: Qt.size(VLCStyle.icon_normal, VLCStyle.icon_normal)

    mipmap: MainCtx.useXmasCone()
    source: MainCtx.useXmasCone() ? "qrc:///logo/vlc48-xmas.png" // TODO: new xmas cone for designs?
                                  : logoSource

    focus: false
}
