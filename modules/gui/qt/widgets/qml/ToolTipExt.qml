/*****************************************************************************
 * Copyright (C) 2021 VLC authors and VideoLAN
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
import QtQuick.Templates as T
import QtQuick.Window

import VLC.MainInterface
import VLC.Style

// NOTE: Attached tool tip must be used if the popup type is `Popup.Window`.
T.ToolTip {
    id: control

    // over the start of its item: its right edge in a right to left
    // layout (Hebrew, Arabic...)
    x: (Qt.application.layoutDirection === Qt.RightToLeft && parent) ? parent.width - width : 0
    y: -implicitHeight - VLCStyle.margin_xxxsmall

    implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                            implicitContentWidth + leftPadding + rightPadding)
    implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                             implicitContentHeight + topPadding + bottomPadding)

    margins: VLCStyle.margin_xsmall
    padding: VLCStyle.margin_xsmall

    font.pixelSize: VLCStyle.fontSize_normal

    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutsideParent | T.Popup.CloseOnReleaseOutsideParent

    property real radius: VLCStyle.dp(4, VLCStyle.scale)

    // NOTE: The tool tip often moves around, particularly noticable
    //       with the attached (global) tool tip, and pointing tool
    //       tip. Ideally, we could override property `visible` and
    //       call `QQuickPopup::open()` with `Qt.callLater()`, but
    //       the property is marked as FINAL. At the same time,
    //       Qt disables the timer when the delay is 0, ideally we
    //       need a timer with 0 delay, but 1 millisecond should
    //       not be a big deal.
    // NOTE: Mispositioned tool tip upon being visible is observed
    //       especially with the independent window (`Popup.Window`)
    //       setting. We need to make sure that its position is
    //       adjusted before the tool tip is shown. For that reason,
    //       be careful to not use complex bindings for the position
    //       and text, as they may not be resolved as soon as the
    //       tool tip is shown (single event loop cycle).
    delay: 1

    // (its colours come from a ColorContext above it; one of its own outside
    // the main interface, in the update notice or a question that takes no
    // theme rules, needs `colorContext.palette: VLCStyle.palette`, or it is
    // magenta. A tool tip in what takes no theme rules is one of its own,
    // not the shared attached one, which a theme's rules reach.)
    readonly property ColorContext colorContext: ColorContext {
        id: theme
        colorSet: ColorContext.Tooltip
    }

    contentItem: Text {
        id: contentText

        textFormat: Text.PlainText
        text: control.text
        font: control.font
        wrapMode: textMetrics.width > maxContentWidth ? Text.WordWrap : Text.NoWrap
        color: theme.fg.primary

        property QtWindow _lastWindowForNoRedirectionSurface

        Component.onCompleted: {
            Window.windowChanged.connect(this, () => {
                // Only the tool tip's own window (`popupType` is `Popup.Window`). A tool tip drawn as an item is
                // inside a window of the application, and that window is not always `intfMainWindow`: where the
                // interface is a child window of the main one (macOS; Windows started with
                // QT_QUICK_BACKEND=software) it is the interface itself, and a detached window (the play queue's,
                // the theme editor's) is another. Marking it transparent for input made the whole window ignore
                // the mouse from the first tool tip on, the keyboard still working (issue #282).
                const window = Window.window
                const type = window ? (window.flags & 0xff) : 0 // Qt::WindowType_Mask
                if (window && (window !== MainCtx.intfMainWindow) && (control.popupType === T.Popup.Window)
                        && (type === Qt.ToolTip || type === Qt.Popup)) {

                    // Although Qt uses `Qt.ToolTip` window type, the platform plugins (or the platforms themselves) do not treat it
                    // implicitly as transparent for input. For that reason, we manually set it here. This fixes flickering when the
                    // cursor hovers the tool tip because the window being bounded by the screen (which
                    // is mainly relevant when the interface is maximized).
                    Window.window.flags |= Qt.WindowTransparentForInput

                    if (MainCtx.createWindowWithoutRedirectionSurface) { // Win32
                        if (Window.window !== contentText._lastWindowForNoRedirectionSurface) {
                            const ret = MainCtx.createWindowWithoutRedirectionSurface(Window.window)
                            console.debug("MainCtx::createWindowWithoutRedirectionSurface(): returned %1 for window %2.".arg(ret).arg(Window.window))
                            contentText._lastWindowForNoRedirectionSurface = Window.window
                        }
                    }
                }
            })
        }

        readonly property real maxContentWidth: (control.popupType === T.Popup.Window)
            ? Screen.desktopAvailableWidth
            : Window.width

        TextMetrics {
            id: textMetrics

            font: contentText.font
            text: {
                const lines = contentText.text.split("\n")
                let longestLine = ""
                for (let i in lines) {
                    if (lines[i].length > longestLine.length)
                        longestLine = lines[i]
                }
                return longestLine
            }
        }
    }

    background: Rectangle {
        // the frame of the main window
        border.color: VLCStyle.redesign.color(VLCStyle.redesign.windowBorder)
        border.pixelAligned: (radius < Number.EPSILON)
        color: theme.bg.primary
        radius: control.radius
    }
}
