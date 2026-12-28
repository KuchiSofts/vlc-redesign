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
const methods = ["load", "reload", "refreshShown", "cellOf"].map(name => {
    // (its parameters too: reload(keep))
    const match = qml.match(new RegExp(`^ {12}(function ${name}\\([^)]*\\) \\{[\\s\\S]*?^ {12}\\})\\r?$`, "m"))
    assert.ok(match, `TV guide row method ${name} is missing`)
    return match[1]
})
vm.runInNewContext(methods.join("\n"), row, { filename: path })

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

// A kept programme whose start time alone moved is drawn at its new time.
const makeShown = () => {
    const items = []
    return {
        get count() { return items.length },
        get(i) { return items[i] },
        set(i, value) { items[i] = value },
        insert(i, value) { items.splice(i, 0, value) },
        append(value) { items.push(value) },
        remove(i) { items.splice(i, 1) },
        clear() { items.length = 0 },
        get items() { return items }
    }
}
const shown = makeShown()
row.shown = shown
row.root.lastBlock = 0
row.programmes = [
    { start: 100, stop: 200, title: "A" },
    { start: 300, stop: 400, title: "News" },
    { start: 500, stop: 600, title: "C" }
]
row.refreshShown()
assert.deepEqual(shown.items.map(cell => cell.start), [100, 300, 500])
row.programmes = [
    { start: 100, stop: 200, title: "A" },
    { start: 350, stop: 400, title: "News" },
    { start: 500, stop: 600, title: "C" }
]
row.refreshShown()
assert.deepEqual(shown.items.map(cell => [cell.start, cell.stop]), [[100, 200], [350, 400], [500, 600]])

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
