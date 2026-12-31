// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later
import assert from "node:assert/strict"
import { readFileSync } from "node:fs"

// The menu of a card on a touch screen: asked for when the finger leaves
// after a long press, and only then. The function is run as the QML has it,
// with a plain object for the handler; the presses themselves need Qt Quick.
const source = readFileSync(new URL("../../modules/gui/qt/util/qml/DelegateTouchTapHandler.qml", import.meta.url), "utf8")
    .replace(/\r/g, "")
const found = source.match(/^    function invokeContextMenu\(point : point\) : bool \{\n([\s\S]*?)^    \}/m)
assert.ok(found, "invokeContextMenu() of DelegateTouchTapHandler.qml")
const invokeContextMenu = new Function("root", "point", found[1])

const asked = []
const root = {
    delegate: { index: 3 },
    pendingContextMenu: false,
    contextMenuRequested: (index, point) => asked.push([index, point])
}

// a short tap: the finger leaves, no menu
invokeContextMenu(root, "a")
assert.deepEqual(asked, [])

// a long press (onLongPressed sets the flag), then the finger leaves: the menu
root.pendingContextMenu = true
invokeContextMenu(root, "b")
assert.deepEqual(asked, [[3, "b"]])

// short taps on the same card after it: no menu again
invokeContextMenu(root, "c")
invokeContextMenu(root, "d")
assert.deepEqual(asked, [[3, "b"]], "a short tap after a long press asks for the menu again")

// the next long press asks again
root.pendingContextMenu = true
invokeContextMenu(root, "e")
assert.deepEqual(asked, [[3, "b"], [3, "e"]])

// a card that is gone: nothing, and nothing thrown
root.pendingContextMenu = true
root.delegate = null
invokeContextMenu(root, "f")
assert.equal(asked.length, 2)

console.log("touch menu: all passed")
