/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import QtQuick.Controls.Basic
import VLC.MainInterface
import VLC.Style

// A color picker in the redesign's look: saturation and brightness on a
// square, the hue on a bar, the value as #rrggbb, swatches to start from.
// Each change is sent as it is made (changed: the interface shows it
// at once); OK sends accepted, Cancel or Escape sends canceled with the
// color it opened with. With `accent`, it also says when the color will be
// drawn a little lighter or darker to stay readable (RedesignAccent).
Popup {
    id: root

    property string title: qsTr("Choose a color")
    property bool accent: false
    // the colors offered to start from
    property var swatches: []
    // vivid ones for an accent: indigo, violet, pink, the neons
    readonly property var vivid: ["#6366f1", "#8b5cf6", "#ec4899", "#ff2bd6", "#00e5ff", "#2de2c4", "#39ff14",
                                  "#ffe600", "#ff8a1f", "#ff4d5e"]

    // centered on the window; false: placed by who opens it (x, y)
    property bool centered: true

    property color initialColor: "#d37918"
    readonly property color value: Qt.hsva(hue, saturation, brightness, 1)
    property real hue: 0
    property real saturation: 0
    property real brightness: 0

    signal changed(color value)
    signal accepted(color value)
    signal canceled(color value)

    property bool _done: false

    function px(v) { return VLCStyle.dp(v, VLCStyle.scale) }
    function c(dark, light) { return VLCStyle.redesign.color(dark, light) }
    function hexOf(color) {
        const s = Qt.color(color).toString()
        return (s.length === 9 ? "#" + s.slice(3) : s).toLowerCase()
    }

    function openWith(color) {
        initialColor = color
        _done = false
        _escaped = false
        setColor(color, false)
        open()
    }
    // the color shown, from a color (its hue kept when it has none)
    function setColor(color, notify) {
        const col = Qt.color(color)
        if (col.hsvHue >= 0)
            hue = col.hsvHue
        saturation = col.hsvSaturation
        brightness = col.hsvValue
        if (!hexField.activeFocus)
            hexField.text = hexOf(value)
        if (notify !== false)
            _say()
    }
    function update() {
        if (!hexField.activeFocus)
            hexField.text = hexOf(value)
        _say()
    }
    // `changed`, at most thirty times a second: a fast mouse moves a thousand
    // times a second over the square, and each change redraws the interface
    function _say() {
        if (!sayTimer.running)
            sayTimer.start()
    }
    function accept() {
        // (the last color, said before it closes)
        if (sayTimer.running) {
            sayTimer.stop()
            changed(value)
        }
        _done = true
        accepted(value)
        close()
    }

    Timer {
        id: sayTimer
        interval: 33
        onTriggered: root.changed(root.value)
    }

    modal: true
    // (the interface stays bright: it shows each color as it is picked)
    dim: false
    focus: true
    // Escape cancels; a press outside keeps the color, as OK does
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    onAboutToHide: {
        if (!_done && !_escaped) {
            if (sayTimer.running) {
                sayTimer.stop()
                changed(value)
            }
            _done = true
            accepted(value)
        }
        _escaped = false
    }
    // (Escape, seen as it comes: the close that follows is a Cancel)
    property bool _escaped: false
    anchors.centerIn: centered ? parent : null
    padding: px(16)
    width: px(360)
    onOpened: square.forceActiveFocus(Qt.PopupFocusReason)
    onClosed: {
        if (!_done)
            canceled(initialColor)
    }

    background: Rectangle {
        color: root.c("#1b1b1b", "#ababaa")
        border.color: VLCStyle.redesign.color(VLCStyle.redesign.windowBorder)
        radius: root.px(6)
    }

    contentItem: FocusScope {
        Keys.onShortcutOverride: (event) => {
            if (event.key === Qt.Key_Escape && event.modifiers === Qt.NoModifier) {
                root._escaped = true
                sayTimer.stop()
                event.accepted = true
            }
        }
        // (a popup: not under the mirrored interface, right to left)
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true
        implicitHeight: column.implicitHeight

        Column {
            id: column
            width: parent.width
            spacing: root.px(14)

            Label {
                width: parent.width
                textFormat: Text.PlainText
                text: root.title
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignLeft
                color: root.c("#eaeaea", "#2e2e2e")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: root.px(16)
            }

            // saturation (across) and brightness (up) of the hue
            Item {
                id: square
                width: parent.width
                height: root.px(170)
                activeFocusOnTab: true
                Accessible.role: Accessible.Slider
                Accessible.name: qsTr("Saturation and brightness")
                Accessible.description: root.hexOf(root.value)

                function pick(x, y) {
                    root.saturation = Math.max(0, Math.min(1, x / width))
                    root.brightness = Math.max(0, Math.min(1, 1 - y / height))
                    root.update()
                }

                Rectangle {
                    anchors.fill: parent
                    radius: root.px(4)
                    color: Qt.hsva(root.hue, 1, 1, 1)
                    Rectangle {
                        anchors.fill: parent
                        radius: parent.radius
                        gradient: Gradient {
                            orientation: Gradient.Horizontal
                            GradientStop { position: 0; color: "#ffffffff" }
                            GradientStop { position: 1; color: "#00ffffff" }
                        }
                    }
                    Rectangle {
                        anchors.fill: parent
                        radius: parent.radius
                        gradient: Gradient {
                            GradientStop { position: 0; color: "#00000000" }
                            GradientStop { position: 1; color: "#ff000000" }
                        }
                    }
                    border.width: square.activeFocus ? root.px(2) : 0
                    border.color: VLCStyle.redesign.accent
                }
                // the handle: a ring in the color, white and black around it
                Rectangle {
                    width: root.px(16)
                    height: width
                    radius: width / 2
                    x: root.saturation * square.width - width / 2
                    y: (1 - root.brightness) * square.height - height / 2
                    color: root.value
                    border.width: root.px(2)
                    border.color: "white"
                    Rectangle {
                        anchors.fill: parent
                        anchors.margins: -1
                        radius: width / 2
                        color: "transparent"
                        border.width: 1
                        border.color: "#80000000"
                    }
                }
                MouseArea {
                    anchors.fill: parent
                    preventStealing: true
                    onPressed: (mouse) => { square.forceActiveFocus(); square.pick(mouse.x, mouse.y) }
                    onPositionChanged: (mouse) => square.pick(mouse.x, mouse.y)
                }
                Keys.onPressed: (event) => {
                    const step = (event.modifiers & Qt.ShiftModifier) ? 0.1 : 0.01
                    if (event.key === Qt.Key_Left) root.saturation = Math.max(0, root.saturation - step)
                    else if (event.key === Qt.Key_Right) root.saturation = Math.min(1, root.saturation + step)
                    else if (event.key === Qt.Key_Up) root.brightness = Math.min(1, root.brightness + step)
                    else if (event.key === Qt.Key_Down) root.brightness = Math.max(0, root.brightness - step)
                    else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) { root.accept(); event.accepted = true; return }
                    else return
                    event.accepted = true
                    root.update()
                }
            }

            // the hue
            Item {
                id: hueBar
                width: parent.width
                height: root.px(16)
                activeFocusOnTab: true
                Accessible.role: Accessible.Slider
                Accessible.name: qsTr("Hue")

                function pick(x) {
                    root.hue = Math.max(0, Math.min(0.9999, x / width))
                    root.update()
                }

                Rectangle {
                    anchors.fill: parent
                    radius: height / 2
                    border.width: hueBar.activeFocus ? root.px(2) : 0
                    border.color: VLCStyle.redesign.accent
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0 / 6; color: "#ff0000" }
                        GradientStop { position: 1 / 6; color: "#ffff00" }
                        GradientStop { position: 2 / 6; color: "#00ff00" }
                        GradientStop { position: 3 / 6; color: "#00ffff" }
                        GradientStop { position: 4 / 6; color: "#0000ff" }
                        GradientStop { position: 5 / 6; color: "#ff00ff" }
                        GradientStop { position: 6 / 6; color: "#ff0000" }
                    }
                }
                Rectangle {
                    width: root.px(16)
                    height: width
                    radius: width / 2
                    x: root.hue * hueBar.width - width / 2
                    anchors.verticalCenter: parent.verticalCenter
                    color: Qt.hsva(root.hue, 1, 1, 1)
                    border.width: root.px(2)
                    border.color: "white"
                }
                MouseArea {
                    anchors.fill: parent
                    preventStealing: true
                    onPressed: (mouse) => { hueBar.forceActiveFocus(); hueBar.pick(mouse.x) }
                    onPositionChanged: (mouse) => hueBar.pick(mouse.x)
                }
                Keys.onPressed: (event) => {
                    const step = (event.modifiers & Qt.ShiftModifier) ? 10 / 360 : 1 / 360
                    if (event.key === Qt.Key_Left) root.hue = Math.max(0, root.hue - step)
                    else if (event.key === Qt.Key_Right) root.hue = Math.min(0.9999, root.hue + step)
                    else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) { root.accept(); event.accepted = true; return }
                    else return
                    event.accepted = true
                    root.update()
                }
            }

            // before | now, and the value as text
            Row {
                width: parent.width
                spacing: root.px(12)
                Row {
                    id: compare
                    anchors.verticalCenter: parent.verticalCenter
                    Rectangle {
                        width: root.px(36); height: root.px(36)
                        radius: root.px(4)
                        color: root.initialColor
                        // (the right corners square: the two read as one swatch)
                        Rectangle { anchors.right: parent.right; width: parent.radius; height: parent.height; color: parent.color }
                        MouseArea {
                            anchors.fill: parent
                            onClicked: root.setColor(root.initialColor)
                        }
                    }
                    Rectangle {
                        width: root.px(36); height: root.px(36)
                        radius: root.px(4)
                        color: root.value
                        Rectangle { anchors.left: parent.left; width: parent.radius; height: parent.height; color: parent.color }
                    }
                }
                SettingsTextField {
                    id: hexField
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width - compare.width - parent.spacing
                    font.family: VLCStyle.redesign.monoFontFamily
                    maximumLength: 9
                    Accessible.name: qsTr("Hex color")
                    inputMethodHints: Qt.ImhNoPredictiveText
                    onTextEdited: {
                        const t = text.trim()
                        if (/^#?([0-9a-fA-F]{3}|[0-9a-fA-F]{6})$/.test(t))
                            root.setColor(t.startsWith("#") ? t : "#" + t)
                    }
                    onAccepted: root.accept()
                }
            }

            // how an accent is drawn when it is too dark or too light to read
            Label {
                readonly property color drawn: MainCtx.readableAccent(root.value)
                visible: root.accent && root.hexOf(drawn) !== root.hexOf(root.value)
                width: parent.width
                wrapMode: Text.WordWrap
                text: qsTr("Shown slightly adjusted to stay readable.")
                color: root.c("#8f8f8f", "#4d4d4d")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: root.px(12)
            }

            // to start from
            Flow {
                visible: root.swatches.length > 0
                width: parent.width
                spacing: root.px(6)
                Repeater {
                    model: root.swatches
                    delegate: AbstractButton {
                        id: swatch
                        required property var modelData
                        width: root.px(26)
                        height: root.px(26)
                        Accessible.name: root.hexOf(modelData)
                        onClicked: root.setColor(modelData)
                        background: Rectangle {
                            radius: root.px(4)
                            color: swatch.modelData
                            border.width: swatch.visualFocus || root.hexOf(root.value) === root.hexOf(swatch.modelData)
                                          ? root.px(2) : 0
                            border.color: VLCStyle.redesign.color("#eaeaea", "#2e2e2e")
                        }
                    }
                }
            }

            Row {
                anchors.right: parent.right
                spacing: root.px(10)
                ActionButton {
                    text: qsTr("Cancel")
                    onClicked: {
                        root._escaped = true
                        sayTimer.stop()
                        root.close()
                    }
                }
                ActionButton {
                    text: qsTr("OK")
                    primary: true
                    onClicked: root.accept()
                }
            }
        }
    }
}
