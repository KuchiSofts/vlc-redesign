// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later
import assert from "node:assert/strict"
import { readFileSync } from "node:fs"

// What "Pick an element" of the theme editor takes at a point, run as the QML
// has it, with plain objects for the items. The highlight, the names and the
// rules it writes still need Qt Quick.
const read = path => readFileSync(new URL("../../modules/gui/qt/" + path, import.meta.url), "utf8").replace(/\r/g, "")
const source = read("dialogs/preferences/qml/ThemeElementPicker.qml")

// (a function the picker has not is left out: what calls it then fails below)
const functions = ["_deepest", "_draws", "_hollowAt"].map(name => {
    const found = source.match(new RegExp("^    function " + name + "\\(([^)]*)\\) \\{\\n([\\s\\S]*?)^    \\}", "m"))
    return found ? "function " + name + "(" + found[1] + ") {\n" + found[2] + "}" : ""
})
const deepest = new Function("VLCStyle", "MainCtx", "root", functions.join("\n") + "\nreturn _deepest")(
    { themeStyler: null }, { paletteProtected: () => false }, {})

function item(properties, children = []) {
    return { x: 0, y: 0, z: 0, width: 0, height: 0, visible: true, opacity: 1, children,
             mapToItem: (child, x, y) => ({ x: x - child.x, y: y - child.y }), ...properties }
}
// a Rectangle
const box = (properties, children) => item({ color: { a: 1 }, border: { width: 0 }, radius: 0, ...properties },
                                           children)
// the frame of a window (widgets/qml/RedesignWindowBorder.qml): a line around, nothing inside
assert.match(read("widgets/qml/RedesignWindowBorder.qml"), /^    readonly property bool frameOnly: true$/m)
const frame = properties => box({ color: { a: 0 }, border: { width: 1 }, frameOnly: true, ...properties })

// The main window where the system draws no frame (Linux): its frame is over
// everything and as large as the window. It was all that could be picked.
const view = box({ width: 800, height: 600 })
const windowFrame = frame({ width: 800, height: 600, z: 100 })
const mainWindow = item({ width: 800, height: 600 }, [view, windowFrame])
assert.equal(deepest(mainWindow, 400, 300), view)
assert.equal(deepest(mainWindow, 1, 1), view)
// (its line, on the four sides)
assert.equal(deepest(mainWindow, 0, 300), windowFrame)
assert.equal(deepest(mainWindow, 799, 300), windowFrame)
assert.equal(deepest(mainWindow, 400, 0), windowFrame)
assert.equal(deepest(mainWindow, 400, 599), windowFrame)

// A card: the frame fills the card's background, under what the card holds
const label = item({ x: 20, y: 20, width: 100, height: 20, font: {} })
const cardFrame = frame({ width: 300, height: 200 })
const card = box({ x: 100, y: 100, width: 300, height: 200 }, [cardFrame, label])
const page = item({ width: 800, height: 600 }, [view, card])
assert.equal(deepest(page, 130, 130), label)
assert.equal(deepest(page, 110, 190), card)
assert.equal(deepest(page, 100, 190), cardFrame)
assert.equal(deepest(page, 50, 50), view)

// Any other box with a line and no fill (an outlined button) is taken all
// over, as it was
const outline = box({ x: 10, y: 10, width: 100, height: 30, color: { a: 0 }, border: { width: 1 } })
assert.equal(deepest(item({ width: 800, height: 600 }, [view, outline]), 50, 25), outline)

// What is not shown is looked through
const hidden = box({ width: 800, height: 600, z: 5, visible: false })
const faint = box({ width: 800, height: 600, z: 6, opacity: 0 })
assert.equal(deepest(item({ width: 800, height: 600 }, [view, hidden, faint]), 400, 300), view)
