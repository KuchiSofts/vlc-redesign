/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * ( at your option ) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/
import QtQuick
import QtTest
import VLC.Util

TestCase {
    id: root
    name: "RelayLocks"

    property var relayed: []

    Loader {
        id: loader
        active: false
        sourceComponent: Item {
            signal requestLockUnlockAutoHide(bool lock)
        }
        onLoaded: Helpers.relayLocks(item, (lock) => { root.relayed.push(lock) })
    }

    function init() {
        relayed = []
        loader.active = true
    }

    function cleanup() {
        loader.active = false
    }

    function test_destroyedWhileLocked() {
        loader.item.requestLockUnlockAutoHide(true)
        loader.active = false
        wait(0)
        compare(relayed, [true, false])
    }

    function test_closedThenDestroyed() {
        loader.item.requestLockUnlockAutoHide(true)
        loader.item.requestLockUnlockAutoHide(false)
        loader.active = false
        wait(0)
        compare(relayed, [true, false])
    }

    function test_unlockWithoutLock() {
        loader.item.requestLockUnlockAutoHide(false)
        loader.active = false
        wait(0)
        compare(relayed, [])
    }
}
