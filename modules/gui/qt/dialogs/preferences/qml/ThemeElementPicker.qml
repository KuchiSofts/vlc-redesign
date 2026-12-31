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
// name; a click picks it (VLCStyle.themeElementPicked: its name, itself and
// what holds it with their properties), a right click or Escape stops.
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
    // (root: a question VLC asks is there, which takes no rule. Nothing is
    // picked, nor what is under it.)
    function _deepest(item, x, y) {
        const styler = VLCStyle.themeStyler
        const children = Array.from(item.children)
            .map((child, i) => ({ child: child, i: i }))
            .sort((a, b) => (b.child.z - a.child.z) || (b.i - a.i))
        for (const entry of children) {
            const child = entry.child
            if (child === root || !child.visible || child.opacity <= 0.01 || child.width <= 0 || child.height <= 0)
                continue
            // (a row its list keeps to use again: where it was, not drawn,
            // and it reads as visible)
            if (styler && styler.hidden(child))
                continue
            const p = item.mapToItem(child, x, y)
            if (p.x < 0 || p.y < 0 || p.x >= child.width || p.y >= child.height)
                continue
            if (MainCtx.paletteProtected(child))
                return root
            // (what draws nothing there, a mouse area, an empty item, the
            // inside of a window's frame: what is under it)
            const found = _deepest(child, p.x, p.y)
                          ?? (_draws(child) && !_hollowAt(child, p.x, p.y) ? child : null)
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
    // (the frame of a window, RedesignWindowBorder, is a box as large as the
    // window with a line around it and nothing inside. Over the main window,
    // where the system draws no frame, it was all that could be picked.)
    function _hollowAt(item, x, y) {
        if (item.frameOnly !== true)
            return false
        const line = item.border.width
        return x >= line && y >= line && x < item.width - line && y < item.height - line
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
        const found = _deepest(scope, p.x, p.y)
        return found === root ? null : found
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

    // The element and what holds it, up to eight: { type, name (to read),
    // item, kind (the selector of every element like it), values and kinds
    // (ThemeStyler.valuesOf) }. The selector of the element alone is asked
    // of the styler for the one that is edited (ThemeEditor).
    function _chain(item) {
        const styler = VLCStyle.themeStyler
        const plain = ["Item", "Loader", "FocusScope", "MouseArea"]
        const chain = []
        if (!styler)
            return chain
        for (let i = item; i && i !== scope && chain.length < 8; i = i.parent) {
            const type = styler.typeOf(i)
            if (plain.includes(type))
                continue
            const kinds = {}
            const values = styler.valuesOf(i, kinds)
            const words = type.replace(/([a-z0-9])([A-Z])/g, "$1 $2").toLowerCase()
            chain.push({ type: type, name: words.charAt(0).toUpperCase() + words.slice(1), item: i,
                         kind: styler.kindSelector(i), values: values, kinds: kinds })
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
