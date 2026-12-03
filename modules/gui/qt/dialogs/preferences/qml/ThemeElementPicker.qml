/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import VLC.MainInterface
import VLC.Style

// The theme editor's element picker, over the whole interface while it picks
// (VLCStyle.themePicking): the element under the pointer outlined with its
// name; a click picks it (VLCStyle.themeElementPicked: its name, the color of
// its background and of its text as drawn and as the design's greys), a
// right click or Escape stops.
MouseArea {
    id: root

    // where elements are looked for
    property Item scope: parent
    property Item _target: null
    property string _name: ""

    visible: VLCStyle.themePicking
    enabled: visible
    hoverEnabled: true
    acceptedButtons: Qt.LeftButton | Qt.RightButton
    cursorShape: Qt.CrossCursor
    preventStealing: true

    onVisibleChanged: {
        _target = null
        if (visible)
            forceActiveFocus()
    }

    function px(v) { return VLCStyle.dp(v, VLCStyle.scale) }

    // the item drawn at a point, the topmost of the deepest (z, then the
    // order of the children)
    function _deepest(item, x, y) {
        const children = Array.from(item.children)
            .map((child, i) => ({ child: child, i: i }))
            .sort((a, b) => (b.child.z - a.child.z) || (b.i - a.i))
        for (const entry of children) {
            const child = entry.child
            if (child === root || !child.visible || child.opacity <= 0.01 || child.width <= 0 || child.height <= 0)
                continue
            const p = item.mapToItem(child, x, y)
            if (p.x < 0 || p.y < 0 || p.x >= child.width || p.y >= child.height)
                continue
            return _deepest(child, p.x, p.y) ?? child
        }
        return null
    }

    function _find(x, y) {
        const p = root.mapToItem(scope, x, y)
        return _deepest(scope, p.x, p.y)
    }

    // a QML component's name, "SideNavigationPane" as "Side navigation pane"
    function _nameOf(item) {
        for (let i = item; i; i = i.parent) {
            const type = String(i).split(/[_(]/)[0]
            if (type.length > 0 && !type.startsWith("QQuick") && !type.startsWith("QObject")) {
                const words = type.replace(/([a-z0-9])([A-Z])/g, "$1 $2").toLowerCase()
                return words.charAt(0).toUpperCase() + words.slice(1)
            }
        }
        return ""
    }

    function _isText(item) {
        return !!item && item.font !== undefined && item.text !== undefined && item.color !== undefined
    }

    // what the editor needs of an element: its name, its background (the
    // first item from it up drawn in a color) and its text color
    function _describe(item) {
        const dark = VLCStyle.palette.isDark
        const colorOf = (c) => {
            const drawn = Qt.color(c)
            return { drawn: String(drawn), design: String(MainCtx.paletteDesignColorFor(drawn, dark)) }
        }
        let background = null
        for (let i = item; i && i !== scope; i = i.parent) {
            if (!_isText(i) && i.color !== undefined && typeof i.color === "object" && i.color.a > 0.05
                    && i.width > 2 && i.height > 2) {
                background = colorOf(i.color)
                break
            }
        }
        return {
            name: _nameOf(item),
            background: background,
            text: _isText(item) ? colorOf(item.color) : null
        }
    }

    onPositionChanged: (mouse) => {
        _target = _find(mouse.x, mouse.y)
        _name = _target ? _nameOf(_target) : ""
    }
    onExited: _target = null
    onClicked: (mouse) => {
        if (mouse.button === Qt.LeftButton) {
            const item = _find(mouse.x, mouse.y)
            if (item)
                VLCStyle.themeElementPicked(_describe(item))
        }
        VLCStyle.themePicking = false
    }
    Keys.onEscapePressed: VLCStyle.themePicking = false

    // the element under the pointer
    Rectangle {
        id: outline
        visible: !!root._target
        readonly property rect r: root._target ? root._target.mapToItem(root, 0, 0, root._target.width, root._target.height)
                                               : Qt.rect(0, 0, 0, 0)
        x: r.x - 1
        y: r.y - 1
        width: r.width + 2
        height: r.height + 2
        color: Qt.rgba(VLCStyle.redesign.accent.r, VLCStyle.redesign.accent.g, VLCStyle.redesign.accent.b, 0.12)
        border.width: Math.max(1, root.px(2))
        border.color: VLCStyle.redesign.accent
    }
    // its name, above it (below when it is at the top)
    Rectangle {
        visible: outline.visible && root._name.length > 0
        x: Math.max(0, Math.min(outline.x, root.width - width))
        y: outline.y >= height + root.px(4) ? outline.y - height - root.px(4)
                                            : Math.min(root.height - height, outline.y + outline.height + root.px(4))
        width: nameText.implicitWidth + root.px(12)
        height: nameText.implicitHeight + root.px(6)
        radius: root.px(4)
        color: VLCStyle.redesign.accent
        Text {
            id: nameText
            anchors.centerIn: parent
            textFormat: Text.PlainText
            text: root._name
            color: "#0e0e0e"
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: root.px(12)
        }
    }
}
