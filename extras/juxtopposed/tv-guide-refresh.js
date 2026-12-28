// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later

const assert = require("node:assert/strict")
const fs = require("node:fs")
const vm = require("node:vm")

const path = "modules/gui/qt/iptv/qml/TvGuideView.qml"
const qml = fs.readFileSync(path, "utf8")
const replies = []
const deferred = []
const row = {
    key: "channel",
    hasGuide: true,
    programmes: [],
    _blocks: {},
    _loadGeneration: 0,
    shown: { clear() {} },
    refreshShown() {},
    Qt: { callLater: load => deferred.push(load) },
    root: {
        origin: 0,
        blockSecs: 3600,
        firstBlock: 0,
        lastBlock: 0,
        askProgrammes(key, from, to, done) {
            replies.push(done)
        }
    }
}

// Exercise the row's callbacks without starting the guide or its workers.
row.row = row
const methodOf = name => {
    // (its parameters too: reload(keep))
    const match = qml.match(new RegExp(`^ {12}(function ${name}\\([^)]*\\) \\{[\\s\\S]*?^ {12}\\})\\r?$`, "m"))
    assert.ok(match, `TV guide row method ${name} is missing`)
    return match[1]
}
vm.runInNewContext(["load", "reload"].map(methodOf).join("\n"), row, { filename: path })

row.load()
row.reload()
deferred.shift()()

// Scrolling can queue another request without invalidating this reload's first one.
row.root.lastBlock++
row.load()
assert.equal(replies.length, 3)

// The old reply beats the correction for the same channel and start time.
replies[0]([{ start: 100, stop: 200, title: "Old title" }])
const programmesAfterOldReply = row.programmes.length
replies[1]([{ start: 100, stop: 200, title: "Corrected title" }])
replies[2]([{ start: 3700, stop: 3800, title: "Later programme" }])
assert.equal(row.programmes.length, 2)
assert.equal(row.programmes[0].title, "Corrected title")
assert.equal(row.programmes[1].title, "Later programme")
assert.equal(programmesAfterOldReply, 0)

// A guide read again keeps the row's cells until its shows come; another channel in the row starts empty.
let cleared = 0
row.shown = { clear() { cleared++ } }
row.reload(true)
assert.equal(cleared, 0, "reload(true) kept the cells")
row.reload(false)
assert.equal(cleared, 1, "reload(false) emptied the row")

// A cell that is kept takes every change of its show: the one between two
// others whose start alone moved was left at its old time (the first and the
// last are what decides that the cells are kept).
const cells = []
const drawn = {
    programmes: [],
    shown: {
        get count() { return cells.length },
        get: i => cells[i],
        set: (i, cell) => { cells[i] = cell },
        insert: (i, cell) => { cells.splice(i, 0, cell) },
        append: cell => { cells.push(cell) },
        remove: i => { cells.splice(i, 1) },
        clear: () => { cells.length = 0 }
    },
    root: { origin: 0, blockSecs: 3600, firstBlock: 0, lastBlock: 0 }
}
vm.runInNewContext(["refreshShown", "cellOf"].map(methodOf).join("\n"), drawn, { filename: path })
const shows = middle => [
    { start: 100, stop: 200, title: "A" },
    Object.assign({ start: 300, stop: 400, title: "News" }, middle),
    { start: 500, stop: 600, title: "C" }
]
drawn.programmes = shows({})
drawn.refreshShown()
const firstCells = cells.slice()
assert.deepEqual(cells.map(cell => cell.start), [100, 300, 500])
drawn.programmes = shows({ start: 350 })
drawn.refreshShown()
assert.deepEqual(cells.map(cell => [cell.start, cell.stop, cell.title]),
                 [[100, 200, "A"], [350, 400, "News"], [500, 600, "C"]])
// (the two around it are the same cells, not made again)
assert.ok(cells[0] === firstCells[0] && cells[2] === firstCells[2] && cells[1] !== firstCells[1])
drawn.programmes = shows({ start: 350, archived: true, subtitle: "Late" })
drawn.refreshShown()
assert.deepEqual([cells[1].archived, cells[1].subtitle, cells.length], [true, "Late", 3])
// nothing changed: no cell is written
const before = cells.slice()
drawn.refreshShown()
assert.ok(cells.every((cell, i) => cell === before[i]))

// A repeating Timer of 0 ms never fires (the shows never reached the rows): none in the guide.
// (its properties: the lines before its handler or its end)
let timers = 0
for (let at = qml.indexOf("Timer {"); at >= 0; at = qml.indexOf("Timer {", at + 1)) {
    const header = qml.slice(at + 7).split(/onTriggered|\n\s*\}/)[0]
    timers++
    assert.ok(!(/interval:\s*0\b/.test(header) && /repeat:\s*true/.test(header)),
              "a repeating Timer of 0 ms in " + path + ":\n" + header)
}
assert.ok(timers >= 3, "the guide's timers were found")
