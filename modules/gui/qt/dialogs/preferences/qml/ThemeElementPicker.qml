/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import QtQuick.Window
import VLC.MainInterface
import VLC.Style

// The theme editor's element picker, over the whole interface while it picks
// (VLCStyle.themePicking): the element under the pointer outlined with its
// name; a click picks it (VLCStyle.themeElementPicked: its name, the color of
// its background and of its text as drawn and as the design's greys), a
// right click or Escape stops.
MouseArea {
    id: root
    objectName: "themeElementPicker"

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

    // the focus of the window before it picked, given back after
    property Item _focusBefore: null
    onVisibleChanged: {
        _target = null
        if (visible) {
            _focusBefore = Window.activeFocusItem
            forceActiveFocus()
        } else if (_focusBefore) {
            _focusBefore.forceActiveFocus()
            _focusBefore = null
        }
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
            // (what draws nothing, a mouse area, an empty item: what is under it)
            const found = _deepest(child, p.x, p.y) ?? (_draws(child) ? child : null)
            if (found)
                return found
        }
        return null
    }
    // (an image has its sourceSize, a text its font: a Loader, empty and
    // over a whole page, has neither, and is looked through)
    function _draws(item) {
        return item.color !== undefined || item.sourceSize !== undefined || item.font !== undefined
    }
    // a box drawn in a color (a Rectangle: its border and radius)
    function _isBox(item) {
        return item.color !== undefined && item.border !== undefined && item.radius !== undefined
    }
    // an icon tinted in a color (ColorImage)
    function _isIcon(item) {
        return item.color !== undefined && item.source !== undefined && item.font === undefined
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
            if (_isBox(i) && typeof i.color === "object" && i.color.a > 0.05 && i.width > 2 && i.height > 2) {
                background = colorOf(i.color)
                break
            }
        }
        // the text, or the icon's tint
        const foreground = (_isText(item) || _isIcon(item)) && typeof item.color === "object" ? colorOf(item.color) : null
        return {
            name: _nameOf(item),
            background: background,
            text: foreground,
            chain: _chain(item)
        }
    }

    // the properties shown for an element (those it has), as the theme writes them
    readonly property var _shown: ["opacity", "scale", "rotation", "visible", "radius", "width", "height",
                                   "spacing", "padding", "border.width", "border.color", "color",
                                   "font.pixelSize", "font.family", "font.bold", "font.italic"]
    function _typeOf(item) {
        const type = String(item).split(/[_(]/)[0]
        return type.startsWith("QQuick") ? type.slice(6) : type
    }
    function _written(value) {
        if (typeof value === "number")
            return String(Math.round(value * 100) / 100)
        if (value !== null && typeof value === "object" && value.r !== undefined) {
            // "#aarrggbb" as CSS writes it: "#rrggbbaa"
            const s = String(value)
            return s.length === 9 ? "#" + s.slice(3) + s.slice(1, 3) : s
        }
        return String(value)
    }
    function _values(item) {
        const values = {}
        for (const name of _shown) {
            let value
            try {
                const dot = name.indexOf(".")
                value = dot > 0 ? item[name.slice(0, dot)][name.slice(dot + 1)] : item[name]
            } catch (e) {
                continue
            }
            if (value !== undefined && value !== null)
                values[name] = _written(value)
        }
        return values
    }
    // The element and what holds it, up to eight: { type, name (to read),
    // selector (a component by its type; a plain Text, Rectangle... inside
    // its component, not every one of the interface), values }
    function _chain(item) {
        const plain = ["Item", "Loader", "FocusScope", "MouseArea"]
        const chain = []
        for (let i = item; i && i !== scope && chain.length < 8; i = i.parent) {
            const type = _typeOf(i)
            if (plain.includes(type))
                continue
            const primitive = String(i).startsWith("QQuick")
            let selector = type
            if (primitive) {
                for (let p = i.parent; p && p !== scope; p = p.parent) {
                    if (!String(p).startsWith("QQuick")) {
                        selector = _typeOf(p) + " " + type
                        break
                    }
                }
            }
            const words = type.replace(/([a-z0-9])([A-Z])/g, "$1 $2").toLowerCase()
            chain.push({ type: type, name: words.charAt(0).toUpperCase() + words.slice(1),
                         selector: selector, values: _values(i) })
        }
        return chain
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
