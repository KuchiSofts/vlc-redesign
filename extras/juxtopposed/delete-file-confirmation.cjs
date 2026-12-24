// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later

const assert = require("node:assert/strict")
const { readFileSync } = require("node:fs")
const { test } = require("node:test")
const { runInNewContext } = require("node:vm")

const menu = readFileSync("modules/gui/qt/medialibrary/qml/MLContextMenu.qml", "utf8")
// Run the QML action itself with stubbed dialogs and model so no GUI is needed.
const action = menu.match(/^    function deleteFileFromSource\([\s\S]*?^    }/m)?.[0]
assert.ok(action)

const selected = { id: 2, mrl: "file:///B.mp4" }
const trash = [selected.id, selected.mrl, true]
const permanent = [selected.id, selected.mrl, false]

function confirmDeletion(answers, trashFailed) {
    const rows = [selected]
    const calls = []
    let retry
    let prompt = 0
    const model = {
        deleteFileFromSource(id, mrl, toTrash, onTrashFailed) {
            calls.push([id, mrl, toTrash])
            if (toTrash && trashFailed)
                retry = onTrashFailed
        }
    }
    const deleteFile = runInNewContext(`(${action})`, {
        model,
        idDataRole: "id",
        Qt: { platform: { os: "windows" } },
        qsTr: text => text,
        DialogsProvider: {
            questionDialog() {
                assert.ok(prompt < answers.length, "unexpected confirmation")
                rows.unshift({ id: 3 + prompt, mrl: `file:///A${answers.length - prompt}.mp4` })
                return answers[prompt++]
            }
        }
    })
    deleteFile(rows.slice(), {}, [{ row: 0 }])
    if (retry)
        retry()
    assert.equal(prompt, answers.length)
    return calls
}

test("Favorite and Mark as Watched act on the ids of the items the menu opened for", () => {
    const source = name => menu.match(new RegExp(`^    function ${name}\\([\\s\\S]*?^    }`, "m"))[0]
    const calls = []
    const context = {
        console,
        root: { idDataRole: "id" },
        model: {
            setItemPlayed: (ids, played) => calls.push(["played", [...ids], played]),
            setMediaIsFavorite: (ids, favorite) => calls.push(["favorite", [...ids], favorite])
        }
    }
    const run = runInNewContext(["_mlIDList", "_setPlayed", "_setFavorite"].map(source).join("\n")
        + "; ({ _setPlayed, _setFavorite })", context)
    run._setPlayed([{ id: 7 }, { id: 900 }], true)
    run._setFavorite([{ id: 7 }, { id: 900 }], false)
    assert.deepEqual(calls, [["played", [7, 900], true], ["favorite", [7, 900], false]])
})

test("deleting playlists asks once and takes the ones not loaded too", () => {
    const list = readFileSync("modules/gui/qt/medialibrary/qml/PlaylistMediaList.qml", "utf8")
    const source = list.match(/^    function deleteSelectedPlaylists\([\s\S]*?^    }/m)[0]
    const answers = []
    const deleted = []
    let asked = 0
    const root = {
        _deleteRequest: 0,
        _deletedIds: [],
        selectionModel: { hasSelection: true, selectedIndexes: [{ row: 0 }, { row: 1 }, { row: 500 }] },
        model: {
            getData: (indexes, callback) => answers.push(callback),
            deletePlaylists: ids => { deleted.push([...ids]); return true }
        }
    }
    // (in QML the function sees the properties of the page by their name)
    const deletePlaylists = runInNewContext(`with (root) (${source})`, {
        console,
        root,
        qsTr: text => text,
        DialogsProvider: { questionDialog: () => { ++asked; return true } },
        sidebarPins: { isPinnedPlaylist: () => false }
    })
    deletePlaylists()
    deletePlaylists()
    for (const answer of answers)
        answer([{ id: 1 }, {}, { id: 501 }])
    assert.equal(asked, 1)
    assert.deepEqual(deleted, [[1, 501]])

    // the row of a playlist just deleted is still shown, and the database
    // already holds another one at a row not loaded: neither is deleted
    deletePlaylists()
    answers.pop()([{ id: 1 }, { id: 2 }, { id: 502, uncertain: true }])
    assert.deepEqual(deleted, [[1, 501], [2]])
    deletePlaylists()
    answers.pop()([{ id: 1 }, { id: 502, uncertain: true }])
    assert.equal(asked, 2)
})

test("a library refresh during the trash prompt keeps the original media and path", () => {
    assert.deepEqual(confirmDeletion([true], false), [trash])
})

test("a second refresh during the permanent-delete prompt keeps the same target", () => {
    assert.deepEqual(confirmDeletion([true, true], true), [trash, permanent])
})

test("cancelling either confirmation stops that delete attempt", () => {
    assert.deepEqual(confirmDeletion([false], false), [])
    assert.deepEqual(confirmDeletion([true, false], true), [trash])
})
