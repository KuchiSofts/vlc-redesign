/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import VLC.Style

// The elements a selector of the theme names, shown over the interface as a
// browser's inspector shows them: while the theme editor's pointer is on a
// rule of its code, or on the element it picked (VLCStyle.themeHighlight).
// How many there are goes back to the editor (VLCStyle.themeHighlightCount:
// 61 for more than sixty).
Item {
    id: root

    readonly property string selector: VLCStyle.themeHighlight
    // the elements the selector names: found when it changes and when the
    // interface's elements do (the styler tells), not at every look
    property var found: []
    // [rect], in this item's coordinates
    property var rects: []

    visible: rects.length > 0
    enabled: false

    function find() {
        const styler = VLCStyle.themeStyler
        if (!styler || selector.length === 0) {
            found = []
            if (rects.length > 0)
                rects = []
            VLCStyle.themeHighlightCount = -1
            return
        }
        // (sixty shown at most; one more asked, to tell there are more)
        found = styler.matching(selector, 61)
        VLCStyle.themeHighlightCount = found.length
        place()
    }
    // Where they are now: an element moves and changes size while the
    // interface's elements stay the same ones
    function place() {
        const list = []
        for (const item of found.slice(0, 60)) {
            // (one that left since reads as nothing: not shown)
            if (!item || item.visible !== true || !(item.width > 0) || !(item.height > 0))
                continue
            const r = item.mapToItem(root, 0, 0, item.width, item.height)
            // (what is in the window)
            if (r.x + r.width > 0 && r.y + r.height > 0 && r.x < root.width && r.y < root.height)
                list.push({ x: r.x, y: r.y, width: r.width, height: r.height })
        }
        // (the same places: nothing drawn again)
        if (JSON.stringify(list) !== JSON.stringify(rects))
            rects = list
    }

    onSelectorChanged: {
        // (the first one shown with no rule on: the styler takes the
        // interface as seen then, and says so, which finds: not twice)
        const styler = VLCStyle.themeStyler
        if (selector.length > 0 && styler && styler.scope && !styler.following)
            return
        find()
    }
    Connections {
        target: VLCStyle.themeStyler
        enabled: root.selector.length > 0
        function onInterfaceChanged() {
            root.find()
        }
    }
    Timer {
        interval: 150
        repeat: true
        running: root.selector.length > 0
        onTriggered: root.place()
    }

    Repeater {
        model: root.rects
        Rectangle {
            required property var modelData
            x: modelData.x
            y: modelData.y
            width: modelData.width
            height: modelData.height
            color: Qt.rgba(VLCStyle.redesign.accent.r, VLCStyle.redesign.accent.g, VLCStyle.redesign.accent.b, 0.22)
            border.width: Math.max(1, VLCStyle.dp(2, VLCStyle.scale))
            border.color: VLCStyle.redesign.accent
        }
    }
}
