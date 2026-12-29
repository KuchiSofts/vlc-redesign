/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import QtQuick.Controls.Basic
import VLC.MainInterface
import VLC.Style
import VLC.Util

Popup {
    id: capturePopup
    property bool captureGlobal: false
    property string captureAction: ""
    property string conflictAction: ""
    property string errorText: ""
    signal keyCaptured(int key, int modifiers)
    // the wheel turned: VLC's code of the key the player gets for it
    // ("Ctrl+Mouse Wheel Up", "Mouse Wheel Left")
    signal wheelCaptured(int vlcKey)
    signal clearRequested()
    signal replaceRequested()
    // Esc while asking whether to take the key from another action
    signal conflictCancelled()

    // Esc cancels: the question about a key already used first (back to
    // waiting for a key), else the capture (nothing assigned). Esc can
    // therefore not be given to an action from this editor.
    function cancel() {
        if (conflictAction.length > 0) {
            conflictCancelled()
            keyInput.forceActiveFocus()
        } else {
            close()
        }
    }

    modal: true
    focus: true
    closePolicy: Popup.NoAutoClose
    // taller when a longer translation of the message takes more lines
    height: Math.max(VLCStyle.dp(205, VLCStyle.scale),
                     topPadding + bottomPadding + 52 + message.implicitHeight + 8 + 76
                     + (wheelHint.visible ? wheelHint.implicitHeight + 8 : 0))
    onOpened: keyInput.forceActiveFocus(Qt.PopupFocusReason)
    // the window lets the wheel with Ctrl come here (not the zoom)
    onOpenedChanged: MainCtx.wheelCapture = opened
    // (never left set: the window gives the capture the wheel with Ctrl and
    // the mouse's side buttons while it is)
    Component.onDestruction: if (opened) MainCtx.wheelCapture = false
    background: Rectangle {
        color: VLCStyle.redesign.color("#1b1b1b", "#ababaa")
        // the frame of the main window
        border.color: VLCStyle.redesign.color(VLCStyle.redesign.windowBorder)
        radius: 6
    }
    contentItem: FocusScope {
        id: captureFocus
        // (a popup: not under the mirrored interface, right to left)
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true
        focus: true
        // Esc from a button of the popup (the keyboard left the capture)
        Keys.onEscapePressed: (event) => {
            event.accepted = true
            capturePopup.cancel()
        }
        // The mouse's Back and Forward buttons: the Browser Back and Browser
        // Forward keys, which they are to the player (MainCtx.takeMouseKey,
        // #361). They come from the window (interface_window_handler.cpp),
        // wherever the pointer is. Not for a global hotkey: the system's
        // keys, no mouse button
        Connections {
            target: MainCtx
            enabled: capturePopup.opened
            function onMouseKeyCaptured(key, modifiers) {
                if (!capturePopup.captureGlobal && capturePopup.conflictAction.length === 0)
                    capturePopup.keyCaptured(key, modifiers)
            }
        }
        // A turn of the wheel, up, down, left or right, with Ctrl, Alt or
        // Shift held or with no key: a key of the wheel. It is made as the
        // player makes it over a video (the same converter: a whole step,
        // the direction the settings may reverse), so the turn captured is
        // the turn that runs the action
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.NoButton
            onWheel: (wheel) => {
                wheel.accepted = true
                if (!capturePopup.captureGlobal && capturePopup.conflictAction.length === 0)
                    captureWheel.qmlWheelEvent(wheel)
            }
            WheelToVLCConverter {
                id: captureWheel
                onVlcWheelKey: (key) => {
                    if (capturePopup.opened && !capturePopup.captureGlobal
                            && capturePopup.conflictAction.length === 0)
                        capturePopup.wheelCaptured(key)
                }
            }
        }
        TextInput {
            id: keyInput
            focus: true
            // (it has the focus while a key is awaited: a screen reader reads what to do)
            Accessible.role: Accessible.EditableText
            Accessible.name: message.text
            width: 1
            height: 1
            opacity: 0
            Keys.priority: Keys.BeforeItem
            // every key comes here, none triggers a shortcut of the window
            Keys.onShortcutOverride: (event) => event.accepted = true
            Keys.onPressed: (event) => {
                event.accepted = true
                if (event.key === Qt.Key_Escape)
                    capturePopup.cancel()
                else if (capturePopup.conflictAction.length === 0)
                    capturePopup.keyCaptured(event.key, event.modifiers)
                // asking whether to take the key: Enter replaces (not the
                // key held from the capture), Tab goes to the buttons
                else if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter) && !event.isAutoRepeat)
                    capturePopup.replaceRequested()
                else if (event.key === Qt.Key_Tab)
                    cancelButton.forceActiveFocus(Qt.TabFocusReason)
                else if (event.key === Qt.Key_Backtab)
                    replaceButton.forceActiveFocus(Qt.BacktabFocusReason)
            }
        }
        Label {
            anchors.top: parent.top
            anchors.topMargin: 14
            anchors.left: parent.left
            anchors.leftMargin: 14
            anchors.right: parent.right
            anchors.rightMargin: 14
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignLeft
            text: capturePopup.captureGlobal ? qsTr("Global Hotkey") : qsTr("Hotkey")
            color: VLCStyle.redesign.color("#dddddd", "#2e2e2e")
            font.pixelSize: VLCStyle.dp(16, VLCStyle.scale)
        }
        Label {
            id: message
            anchors.top: parent.top
            anchors.topMargin: 52
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 14
            anchors.rightMargin: 14
            text: capturePopup.conflictAction.length > 0
                  ? qsTr("This key is assigned to %1. Replace that assignment?").arg(capturePopup.conflictAction)
                  : qsTr("Press a key combination to add to %1 (Esc cancels)").arg(capturePopup.captureAction)
            color: capturePopup.conflictAction.length > 0 ? VLCStyle.redesign.accent
                  : VLCStyle.redesign.color("#aaaaaa", "#4d4d4d")
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignLeft
            font.pixelSize: VLCStyle.dp(14, VLCStyle.scale)
        }
        Label {
            id: wheelHint
            // (not for a global hotkey: the system's keys, no wheel)
            visible: !capturePopup.captureGlobal && capturePopup.conflictAction.length === 0
                     && capturePopup.errorText.length === 0
            anchors.top: message.bottom
            anchors.topMargin: 8
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 14
            anchors.rightMargin: 14
            text: qsTr("Or turn the mouse wheel while holding Ctrl, Alt or Shift")
            color: VLCStyle.redesign.color("#6b6b6b", "#6b6b6b")
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignLeft
            font.pixelSize: VLCStyle.dp(12, VLCStyle.scale)
        }
        Label {
            visible: capturePopup.errorText.length > 0
                     && capturePopup.conflictAction.length === 0
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: 14
            anchors.rightMargin: 14
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 61
            textFormat: Text.PlainText
            text: capturePopup.errorText
            color: VLCStyle.redesign.accent
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignLeft
            font.pixelSize: VLCStyle.dp(12, VLCStyle.scale)
        }
        Row {
            anchors.right: parent.right
            anchors.rightMargin: 14
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 14
            spacing: 10
            ActionButton {
                text: qsTr("Unset")
                visible: capturePopup.conflictAction.length === 0
                onClicked: capturePopup.clearRequested()
            }
            ActionButton {
                id: cancelButton
                text: qsTr("Cancel")
                onClicked: capturePopup.close()
            }
            ActionButton {
                id: replaceButton
                text: qsTr("Replace")
                primary: true
                visible: capturePopup.conflictAction.length > 0
                onClicked: capturePopup.replaceRequested()
            }
        }
    }
}
