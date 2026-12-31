// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later

const assert = require("node:assert/strict")
const fs = require("node:fs")

// An address as the pages of the network show it, run from the QML singleton
// without loading Qt Quick. Every name, password and host here is made up.
const qml = fs.readFileSync("modules/gui/qt/util/qml/Helpers.qml", "utf8").replace(/\r/g, "")
const helper = qml.match(/^    function urlWithoutPassword\(url : var\) : string \{([\s\S]*?)^    \}/m)
assert.ok(helper, "urlWithoutPassword must be defined in Helpers.qml")
const urlWithoutPassword = new Function("url", helper[1])

function check(url, expected) {
    assert.equal(urlWithoutPassword(url), expected, String(url))
}

// the password goes, the name stays
check("ftp://user:secret@host.example/films/", "ftp://user@host.example/films/")
check("smb://guest:p%40ss@192.0.2.7/share/a.mkv", "smb://guest@192.0.2.7/share/a.mkv")
check("SFTP://user:secret@host.example:2222/", "SFTP://user@host.example:2222/")
check("ftp://user:se:cret@host.example/", "ftp://user@host.example/")
check("ftp://:secret@host.example/", "ftp://@host.example/")
// (what QML gives: a url, read through toString())
check({ toString: () => "ftp://user:secret@host.example/" }, "ftp://user@host.example/")

// nothing to take out: a port, a colon or an at sign after the host
check("ftp://user@host.example/", "ftp://user@host.example/")
check("http://host.example:8080/a@b:c", "http://host.example:8080/a@b:c")
check("http://[2001:db8::1]:8080/x@y", "http://[2001:db8::1]:8080/x@y")
check("upnp://http://192.0.2.9:1234/desc.xml?ObjectID=0", "upnp://http://192.0.2.9:1234/desc.xml?ObjectID=0")
check("file:///C:/Users/USER/a:b@c.mkv", "file:///C:/Users/USER/a:b@c.mkv")
check("vlc://nop", "vlc://nop")

// no address
check("", "")
check(undefined, "")
check(null, "")
