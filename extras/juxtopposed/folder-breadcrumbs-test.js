// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later

const assert = require("node:assert/strict")
const fs = require("node:fs")

// Run the JavaScript from the QML singleton without loading Qt Quick.
const qml = fs.readFileSync("modules/gui/qt/util/qml/Helpers.qml", "utf8")
const helper = qml.match(/^    function folderBreadcrumbs\(url : var\) : var \{([\s\S]*?)^    \}/m)
assert.ok(helper, "folderBreadcrumbs must be defined in Helpers.qml")
const folderBreadcrumbs = new Function("url", helper[1])

function check(url, expected) {
    assert.deepEqual(folderBreadcrumbs(url).map(crumb => [crumb.title, crumb.url]), expected, url)
}

check("file://nas/library/shows/season/", [
    ["nas", "file://nas"],
    ["library", "file://nas/library"],
    ["shows", "file://nas/library/shows"],
    ["season", "file://nas/library/shows/season"]
])
check("file:///C:/Shows/Season", [
    ["C:", "file:///C:/"],
    ["Shows", "file:///C:/Shows"],
    ["Season", "file:///C:/Shows/Season"]
])
check("file://nas/library/Rock%20%26%20Roll/%E6%97%A5%23%25%2F/Season", [
    ["nas", "file://nas"],
    ["library", "file://nas/library"],
    ["Rock & Roll", "file://nas/library/Rock%20%26%20Roll"],
    ["日#%/", "file://nas/library/Rock%20%26%20Roll/%E6%97%A5%23%25%2F"],
    ["Season", "file://nas/library/Rock%20%26%20Roll/%E6%97%A5%23%25%2F/Season"]
])
check("file:///nas/library/%FF", [
    ["nas", "file:///nas"],
    ["library", "file:///nas/library"],
    ["%FF", "file:///nas/library/%FF"]
])
assert.equal(folderBreadcrumbs("file://nas/library")[0].isAuthority, true)
assert.equal(folderBreadcrumbs("file:///nas/library")[0].isAuthority, undefined)
check("file:///", [])
check("", [])

// A name that does not decode stays as it is (decodeURIComponent() throws on
// bytes that are no UTF-8 and on a lone "%": the binding that called it kept
// the folder or the series of the file before).
const decoder = qml.match(/^    function decodedText\(text : string\) : string \{([\s\S]*?)^    \}/m)
assert.ok(decoder, "decodedText must be defined in Helpers.qml")
const decodedText = new Function("text", decoder[1])
assert.equal(decodedText("A%20film%20%E6%97%A5"), "A film 日")
for (const raw of ["%FF", "caf%E9", "100%", "%E0%A4", "%ZZ", ""])
    assert.equal(decodedText(raw), raw)

// And no QML decodes outside a try (the line, or one of the two before it)
const path = require("node:path")
const unguarded = []
const walk = folder => {
    for (const entry of fs.readdirSync(folder, { withFileTypes: true })) {
        const full = path.join(folder, entry.name)
        if (entry.isDirectory())
            walk(full)
        else if (entry.name.endsWith(".qml")) {
            const lines = fs.readFileSync(full, "utf8").split("\n")
            lines.forEach((line, n) => {
                if (line.includes("decodeURIComponent(") && !line.trimStart().startsWith("//")
                        && !lines.slice(Math.max(0, n - 2), n + 1).some(near => /\btry\b/.test(near)))
                    unguarded.push(`${full}:${n + 1}`)
            })
        }
    }
}
walk("modules/gui/qt")
assert.deepEqual(unguarded, [], "decodeURIComponent() outside a try: use Helpers.decodedText()")

console.log("folder breadcrumbs passed")
