/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
import QtQuick
import QtQuick.Templates as T

import VLC.MainInterface
import VLC.Style
import VLC.Util
import VLC.Widgets as Widgets

// The programme guide: the channels of the TV page (its group and search)
// down, the time across, the line of now; the programmes as cells of the
// controls' grey, the one on now brighter, the archived ones marked. A
// channel's programmes are asked of the add-on six hours at a time, for
// the hours in sight only: a guide of 20 000 channels scrolls as one of 20.
// The time goes from left to right in every language, as the seek bar.
FocusScope {
    id: root

    signal programmeClicked(var channel, var programme)

    function px(value) { return VLCStyle.dp(value, VLCStyle.scale) }
    // (the light theme from the map of the design: VLCStyle.redesign.color)
    function c(dark, light) { return VLCStyle.redesign.color(dark) }

    LayoutMirroring.enabled: false
    LayoutMirroring.childrenInherit: true

    readonly property real channelWidth: px(260)
    readonly property real rowHeight: px(56)
    readonly property real timelineWidth: width - channelWidth - px(20)
    readonly property real gridWidth: Math.max(px(200), timelineWidth)
    // Settings > TV: the hours across the guide
    readonly property real guideScale: gridWidth / (Iptv.guideHours * 3600)
    property real pxPerSec: guideScale
    // two days back (the archives), a week ahead
    readonly property real origin: {
        const d = new Date()
        d.setHours(0, 0, 0, 0)
        return Math.floor(d.getTime() / 1000) - 2 * 86400
    }
    readonly property real span: 9 * 86400
    readonly property real blockSecs: 6 * 3600
    // the time shown at the left of the grid
    readonly property real timeX: timeline.contentX
    readonly property real leftTime: origin + timeX / pxPerSec
    readonly property int firstBlock: Math.max(0, Math.floor(timeX / (blockSecs * pxPerSec)) - 1)
    readonly property int lastBlock: Math.floor((timeX + gridWidth) / (blockSecs * pxPerSec)) + 1
    // The add-on's reminders, read once here: every cell follows this, and none asks for the list itself.
    readonly property var reminders: Iptv.reminders

    // the rows in sight that show a programme: none of them, once they have
    // been answered, is the guide's empty state (the hours shown lie outside
    // what the guide holds, or the guide was read long ago)
    property int rowsWithCells: 0
    // (counted again every ten minutes of the time scrolled)
    readonly property int viewStep: Math.floor(leftTime / 600)
    property bool settled: false
    readonly property bool nothingToShow: settled && rowsWithCells === 0 && Iptv.channelModel.count > 0
    Timer {
        id: settle
        interval: 500
        onTriggered: root.settled = true
    }
    function unsettle() {
        settled = false
        settle.restart()
    }
    onTimeXChanged: if (rowsWithCells === 0) unsettle()

    // the programmes the rows ask for, gathered for a moment and asked at
    // once: each row asked on its own, twenty trips through the add-on's
    // threads (and as many JSON answers) for a screen scrolled
    property var _asked: ({})
    property bool _askQueued: false
    function askProgrammes(key, from, to, done) {
        const list = _asked[key] || (_asked[key] = [])
        list.push({ from: from, to: to, done: done })
        if (!_askQueued) {
            _askQueued = true
            Qt.callLater(_askNow)
        }
    }
    function _askNow() {
        _askQueued = false
        const asked = _asked
        _asked = ({})
        const keys = Object.keys(asked)
        if (keys.length === 0)
            return
        let from = Infinity, to = -Infinity
        for (const key of keys)
            for (const r of asked[key]) {
                from = Math.min(from, r.from)
                to = Math.max(to, r.to)
            }
        Iptv.programmes(keys, from, to, (result) => {
            settle.restart()
            // handed to the rows a few at a time (each row makes its cells:
            // every row at once held the interface for seconds after a
            // guide came)
            const queue = root._toDeliver
            for (const key of keys) {
                const list = result[key] || []
                for (const r of asked[key])
                    queue.push({ done: r.done, list: list.filter(p => p.stop > r.from && p.start < r.to) })
            }
            if (!deliver.running)
                deliver.start()
        })
    }
    property var _toDeliver: []
    Timer {
        id: deliver
        // (1, not 0: a repeating Timer of 0 ms never fires)
        interval: 1
        repeat: true
        onTriggered: {
            // (under half a frame, at 120 Hz too, so that scrolling the guide
            // goes on while it fills: a row of a day of shows takes a few ms)
            const queue = root._toDeliver
            const until = Date.now() + 6
            while (queue.length > 0 && Date.now() < until) {
                const d = queue.shift()
                d.done(d.list)
            }
            if (queue.length === 0)
                stop()
        }
    }

    // A guide that came reaches the rows once it has settled: an update
    // brings one guide after another (seven for a large playlist), and each
    // made every row ask for its shows and make its cells again
    Timer {
        id: guideSettled
        interval: 400
    }
    Connections {
        target: Iptv
        // (guideRevision's NOTIFY signal is guideChanged)
        function onGuideChanged() { guideSettled.restart() }
    }

    function scrollTo(time, animate) {
        const x = Math.max(0, Math.min(timeline.contentWidth - timeline.width, (time - origin) * pxPerSec))
        if (animate) {
            scrollAnimation.to = x
            scrollAnimation.restart()
        } else {
            timeline.contentX = x
        }
    }
    function jumpToNow() { scrollTo(Iptv.now - Iptv.guideHours * 3600 / 4, true) }
    function showChannel(key) {
        const i = Iptv.channelModel.indexOfKey(key)
        if (i >= 0) {
            rows.currentIndex = i
            rows.positionViewAtIndex(i, ListView.Center)
        }
    }

    function resizeTimeline() {
        // Either width can clamp the offset, so keep the time before changing them.
        const time = leftTime
        scrollAnimation.stop()
        timeline.width = timelineWidth
        pxPerSec = guideScale
        scrollTo(time, false)
    }

    Component.onCompleted: {
        // Take over from the initial bindings so later resizes can save the old time.
        resizeTimeline()
        settle.start()
        Qt.callLater(() => root.scrollTo(Iptv.now - Iptv.guideHours * 3600 / 4, false))
    }
    onTimelineWidthChanged: Qt.callLater(resizeTimeline)
    onGuideScaleChanged: Qt.callLater(resizeTimeline)

    NumberAnimation {
        id: scrollAnimation
        target: timeline
        property: "contentX"
        duration: VLCStyle.duration_short
        easing.type: Easing.OutCubic
    }

    // keys: Up and Down the channels, Left and Right half an hour
    Keys.onPressed: (event) => {
        if (event.key === Qt.Key_Left || event.key === Qt.Key_Right) {
            root.scrollTo(root.leftTime + (event.key === Qt.Key_Right ? 1800 : -1800), true)
            event.accepted = true
        } else if (event.key === Qt.Key_Home) {
            root.jumpToNow()
            event.accepted = true
        }
    }

    // the day and the way through the days, Now
    Row {
        id: toolbar
        x: root.px(20)
        height: root.px(34)
        spacing: root.px(10)

        Widgets.RedesignButton {
            text: qsTr("Now")
            accent: true
            onClicked: root.jumpToNow()
        }
        Widgets.RedesignButton {
            text: qsTr("Earlier")
            implicitWidth: root.px(90)
            onClicked: root.scrollTo(root.leftTime - Iptv.guideHours * 3600, true)
        }
        Widgets.RedesignButton {
            text: qsTr("Later")
            implicitWidth: root.px(90)
            onClicked: root.scrollTo(root.leftTime + Iptv.guideHours * 3600, true)
        }
        Text {
            textFormat: Text.PlainText
            anchors.verticalCenter: parent.verticalCenter
            leftPadding: root.px(8)
            // the day of the hours shown: of now while now is in them (Now
            // puts it a quarter in: from 23:15 the middle was already past
            // midnight, "Tomorrow" over tonight's shows), else of the middle
            text: {
                const width = Iptv.guideHours * 3600
                const nowShown = Iptv.now >= root.leftTime && Iptv.now < root.leftTime + width
                return Iptv.dayText(nowShown ? Iptv.now : root.leftTime + width / 2)
            }
            color: root.c("#969696", "#4d4d4d")
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: root.px(16)
            font.weight: Font.DemiBold
        }
    }

    // the hours, every half hour; dragging them moves the time
    Flickable {
        id: timeline
        anchors.left: parent.left
        anchors.leftMargin: root.channelWidth
        width: root.timelineWidth
        anchors.top: toolbar.bottom
        anchors.topMargin: root.px(12)
        height: root.px(28)
        contentWidth: root.span * root.pxPerSec
        contentHeight: height
        flickableDirection: Flickable.HorizontalFlick
        boundsBehavior: Flickable.StopAtBounds
        clip: true

        Repeater {
            // the half hours in sight
            model: Math.ceil(root.gridWidth / (1800 * root.pxPerSec)) + 2
            Item {
                required property int index
                // (counted from the origin, a local midnight: on the clock's
                // half hours in every time zone, UTC+5:45 or +12:45 too)
                readonly property real time: root.origin + Math.floor((root.leftTime - root.origin) / 1800) * 1800
                                             + index * 1800
                x: (time - root.origin) * root.pxPerSec
                width: 1800 * root.pxPerSec
                height: timeline.height
                Rectangle {
                    width: 1
                    height: root.px(8)
                    anchors.bottom: parent.bottom
                    color: root.c("#373737", "#8e8e8d")
                }
                Text {
                    textFormat: Text.PlainText
                    x: root.px(6)
                    anchors.verticalCenter: parent.verticalCenter
                    text: Iptv.timeText(parent.time)
                    color: root.c("#6B6B6B", "#5a5a59")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: root.px(12)
                }
            }
        }
    }

    // the line under the hours (Dark/Divider/Dim)
    Rectangle {
        anchors.left: parent.left
        anchors.leftMargin: root.px(20)
        anchors.right: parent.right
        anchors.rightMargin: root.px(20)
        anchors.top: timeline.bottom
        height: 1
        color: root.c("#222222", "#9c9c9b")
    }

    ListView {
        id: rows
        // (a vertical list keeps its rows at x 0: the margin is the list's)
        anchors.leftMargin: root.px(20)
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: timeline.bottom
        anchors.topMargin: root.px(6)
        anchors.bottom: hScroll.top
        model: Iptv.channelModel
        clip: true
        focus: true
        spacing: root.px(2)
        cacheBuffer: root.rowHeight * 4
        boundsBehavior: Flickable.StopAtBounds
        keyNavigationEnabled: true
        highlightMoveDuration: 0
        T.ScrollBar.vertical: Widgets.ScrollBarExt { }

        Keys.onReturnPressed: if (currentIndex >= 0) Iptv.play(Iptv.channelModel.keyAt(currentIndex))
        Keys.onEnterPressed: if (currentIndex >= 0) Iptv.play(Iptv.channelModel.keyAt(currentIndex))

        // a wheel across (or Shift and the wheel) moves the time
        WheelHandler {
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            acceptedModifiers: Qt.ShiftModifier
            onWheel: (event) => {
                timeline.contentX = Math.max(0, Math.min(timeline.contentWidth - timeline.width,
                                                         timeline.contentX - event.angleDelta.y))
            }
        }
        WheelHandler {
            acceptedDevices: PointerDevice.TouchPad
            orientation: Qt.Horizontal
            onWheel: (event) => {
                timeline.contentX = Math.max(0, Math.min(timeline.contentWidth - timeline.width,
                                                         timeline.contentX - event.angleDelta.x))
            }
        }

        delegate: FocusScope {
            id: row
            required property var model
            required property int index
            readonly property string key: model.key
            width: ListView.view.width
            height: root.rowHeight
            readonly property bool inView: y + height > rows.contentY && y < rows.contentY + rows.height

            // the programmes of the blocks asked, by start (both set as the
            // row is made, and again for another channel: no initial binding,
            // which each of these assignments would overwrite)
            property var programmes
            property var _blocks
            property int _loadGeneration: 0
            // the ones of the blocks in sight, as cells: changed at its ends
            // only (a new list made every cell of every row again at each
            // block the time crossed)
            ListModel { id: shown }
            property bool counted: false
            function count() {
                // (in the hours shown: the cells of the blocks beside them
                // are kept too)
                const from = root.leftTime, to = root.leftTime + root.gridWidth / root.pxPerSec
                let has = false
                for (let i = 0; i < shown.count && !has; ++i) {
                    const p = shown.get(i)
                    has = p.stop > from && p.start < to
                }
                if (has !== counted) {
                    counted = has
                    root.rowsWithCells += has ? 1 : -1
                }
            }
            Connections {
                target: shown
                function onCountChanged() { row.count() }
            }
            Connections {
                target: root
                function onViewStepChanged() { row.count() }
            }
            Component.onDestruction: if (counted) root.rowsWithCells -= 1

            function load() {
                // (a row gone before its delayed load: its context is too)
                if (!root)
                    return
                const wanted = []
                for (let b = root.firstBlock; b <= root.lastBlock; ++b)
                    if (!_blocks[b])
                        wanted.push(b)
                if (wanted.length === 0) {
                    refreshShown()
                    return
                }
                const from = root.origin + wanted[0] * root.blockSecs
                const to = root.origin + (wanted[wanted.length - 1] + 1) * root.blockSecs
                for (const b of wanted)
                    _blocks[b] = true
                const key = row.key
                const generation = row._loadGeneration
                root.askProgrammes(key, from, to, (list) => {
                    // A guide refresh can keep the same channel key.
                    if (row.key !== key || row._loadGeneration !== generation)
                        return
                    const known = {}
                    for (const p of row.programmes)
                        known[p.start] = true
                    const merged = row.programmes.concat(list.filter(p => !known[p.start]))
                    merged.sort((a, b) => a.start - b.start)
                    row.programmes = merged
                    row.refreshShown()
                })
            }
            function refreshShown() {
                const from = root.origin + root.firstBlock * root.blockSecs
                const to = root.origin + (root.lastBlock + 1) * root.blockSecs
                const wanted = programmes.filter(p => p.stop > from && p.start < to)
                if (wanted.length === 0) {
                    shown.clear()
                    return
                }
                const first = wanted[0].start
                const last = wanted[wanted.length - 1].start
                while (shown.count > 0 && shown.get(0).start < first)
                    shown.remove(0)
                while (shown.count > 0 && shown.get(shown.count - 1).start > last)
                    shown.remove(shown.count - 1)
                // the cells left are kept when they are the same ones, in order
                let kept = shown.count
                let at = kept > 0 ? wanted.findIndex(p => p.start === shown.get(0).start) : -1
                if (kept > 0 && (at < 0 || at + kept > wanted.length
                                 || shown.get(kept - 1).start !== wanted[at + kept - 1].start)) {
                    shown.clear()
                    kept = 0
                }
                if (kept === 0)
                    at = 0
                // a cell kept whose show changed (a guide read again): its
                // words in place, the cell itself stays
                for (let i = 0; i < kept; ++i) {
                    const cell = cellOf(wanted[at + i])
                    const old = shown.get(i)
                    if (old.start !== cell.start || old.stop !== cell.stop || old.title !== cell.title
                            || old.subtitle !== cell.subtitle || old.category !== cell.category
                            || old.episode !== cell.episode || old.hasDescription !== cell.hasDescription
                            || old.archived !== cell.archived)
                        shown.set(i, cell)
                }
                for (let i = 0; i < at; ++i)
                    shown.insert(i, cellOf(wanted[i]))
                for (let i = at + kept; i < wanted.length; ++i)
                    shown.append(cellOf(wanted[i]))
            }
            function cellOf(p) {
                return { start: p.start, stop: p.stop, title: p.title || "", subtitle: p.subtitle || "",
                         category: p.category || "", episode: p.episode || "",
                         hasDescription: !!p.hasDescription, archived: !!p.archived }
            }
            onKeyChanged: reload(false)
            // A guide that came (Update, the automatic one) reaches the rows
            // twice: guideChanged at once, and the channel list read again on
            // a worker, its "has a guide" flags after it. Both start the row
            // again, so a row whose flag turns on only then gets its shows
            // (the grid stayed on "No guide" until the tab was left).
            readonly property bool hasGuide: model.hasGuide
            onHasGuideChanged: reload(true)
            // keep: the same channel's guide read again: the cells shown stay
            // until its shows come (most are the same ones: kept, not made
            // again); another channel in this row starts empty
            function reload(keep) {
                ++_loadGeneration
                programmes = []
                _blocks = {}
                if (!keep || !hasGuide)
                    shown.clear()
                if (hasGuide)
                    Qt.callLater(load)
            }
            Component.onCompleted: {
                if (!programmes)
                    programmes = []
                if (!_blocks)
                    _blocks = {}
                if (model.hasGuide)
                    load()
            }
            Connections {
                target: root
                function onFirstBlockChanged() { if (row.model.hasGuide) row.load() }
                function onLastBlockChanged() { if (row.model.hasGuide) row.load() }
            }
            Connections {
                target: guideSettled
                function onTriggered() { row.reload(true) }
            }

            // the channel: its number, its logo, its name (a click plays it)
            T.ItemDelegate {
                id: channelCell
                width: root.channelWidth - root.px(28)
                height: parent.height
                padding: 0
                focus: true
                focusPolicy: rows.currentIndex === row.index && row.inView ? Qt.TabFocus : Qt.NoFocus
                readonly property bool keyboardSelected: rows.currentIndex === row.index && rows.activeFocus && focus
                Accessible.name: row.model.name
                onClicked: Iptv.play(row.model.key)
                background: Rectangle {
                    radius: root.px(6)
                    color: row.model.current ? VLCStyle.redesign.color(VLCStyle.redesign.accentBackground)
                           : (channelCell.hovered || channelCell.keyboardSelected)
                             ? root.c("#151515", "#b5b5b4") : "transparent"
                    border.width: channelCell.keyboardSelected ? 1 : 0
                    border.color: VLCStyle.redesign.focusColor
                }
                contentItem: Item {
                    Text {
                        id: number
                        x: root.px(4)
                        width: root.px(32)
                        anchors.verticalCenter: parent.verticalCenter
                        horizontalAlignment: Text.AlignRight
                        textFormat: Text.PlainText
                        text: row.model.number > 0 ? row.model.number : ""
                        color: root.c("#6B6B6B", "#5a5a59")
                        font.family: VLCStyle.redesign.fontFamily
                        font.pixelSize: root.px(13)
                    }
                    TvLogo {
                        id: logo
                        anchors.left: number.right
                        anchors.leftMargin: root.px(10)
                        anchors.verticalCenter: parent.verticalCenter
                        width: root.px(36)
                        height: width
                        source: row.model.logo
                        name: row.model.name
                    }
                    Text {
                        anchors.left: logo.right
                        anchors.leftMargin: root.px(10)
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        textFormat: Text.PlainText
                        text: row.model.name
                        elide: Text.ElideRight
                        color: channelCell.hovered || row.model.current ? VLCStyle.redesign.accent
                                                                        : root.c(VLCStyle.redesign.textSecondary, "#4d4d4d")
                        font.family: VLCStyle.redesign.fontFamily
                        font.pixelSize: root.px(13)
                    }
                }
            }

            // the programmes, moved with the time
            Item {
                x: root.channelWidth - root.px(20)
                width: root.gridWidth
                height: parent.height
                clip: true

                Text {
                    textFormat: Text.PlainText
                    anchors.verticalCenter: parent.verticalCenter
                    x: root.px(12)
                    visible: !row.model.hasGuide
                    text: qsTr("No guide for this channel")
                    color: root.c("#404040", "#7c7c7b")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: root.px(12)
                }

                Item {
                    x: -root.timeX
                    height: parent.height

                    Repeater {
                        model: shown
                        // A guide refresh can remove the focused programme.
                        onItemRemoved: (index, item) => {
                            if (item && item.focus)
                                channelCell.focus = true
                        }
                        delegate: T.AbstractButton {
                            id: cell
                            required property var model
                            readonly property var modelData: model
                            // a copy that outlives the cell
                            function programme() {
                                return { start: model.start, stop: model.stop, title: model.title,
                                         subtitle: model.subtitle, category: model.category,
                                         episode: model.episode, hasDescription: model.hasDescription,
                                         archived: model.archived }
                            }
                            readonly property bool onNow: modelData.start <= Iptv.now && Iptv.now < modelData.stop
                            readonly property bool past: modelData.stop <= Iptv.now
                            x: (modelData.start - root.origin) * root.pxPerSec + 1
                            width: Math.max(root.px(4), (modelData.stop - modelData.start) * root.pxPerSec - 2)
                            height: row.height
                            // The prefetched programmes and channels outside the current row
                            // would put invisible buttons in the tab order.
                            readonly property bool keyboardReachable: rows.currentIndex === row.index && row.inView
                                                                      && x + width > root.timeX && x < root.timeX + root.gridWidth
                            focusPolicy: keyboardReachable ? Qt.TabFocus : Qt.NoFocus
                            onKeyboardReachableChanged: if (!keyboardReachable && focus) channelCell.focus = true
                            // Its reminder, tested once for the mark and for the name. The list is
                            // read first: the test is a call, and a binding that read nothing else
                            // would not run again when a reminder is set.
                            readonly property bool hasReminder: root.reminders.length >= 0
                                                                && Iptv.hasReminder(row.model.key, modelData.start)
                            Accessible.role: Accessible.Button
                            // (a reminder is in the name: on the screen it is a picture)
                            Accessible.name: (modelData.title || qsTr("Untitled")) + ", " + Iptv.timeText(modelData.start)
                                             + (hasReminder ? ", " + qsTr("Reminder Set") : "")
                            Accessible.onPressAction: cell.clicked()
                            Keys.onReturnPressed: (event) => { if (!event.isAutoRepeat) cell.clicked() }
                            Keys.onEnterPressed: (event) => { if (!event.isAutoRepeat) cell.clicked() }
                            onClicked: root.programmeClicked(Iptv.channelModel.get(row.index), cell.programme())
                            onDoubleClicked: {
                                if (onNow)
                                    Iptv.play(row.model.key)
                                else if (past && modelData.archived)
                                    Iptv.playCatchup(row.model.key, modelData.start, modelData.stop, modelData.title)
                            }

                            background: Rectangle {
                                radius: root.px(6)
                                color: cell.hovered ? root.c("#222222", "#9c9c9b")
                                       : cell.onNow ? root.c("#1F1F1F", "#a3a3a2")
                                       : root.c(cell.past ? "#121212" : "#191919", cell.past ? "#bdbdbc" : "#ababaa")
                                // Tab-only focus keeps the ring through dialog focus restoration.
                                border.width: cell.activeFocus ? 1 : 0
                                border.color: VLCStyle.redesign.focusColor
                            }
                            // the progress of the one on now (its start to now)
                            Rectangle {
                                visible: cell.onNow && Iptv.showProgress
                                anchors.left: parent.left
                                anchors.bottom: parent.bottom
                                anchors.leftMargin: root.px(6)
                                height: root.px(2)
                                width: Math.max(0, (Iptv.now - cell.modelData.start) * root.pxPerSec - root.px(6))
                                color: VLCStyle.redesign.accent
                            }
                            // (no clip of its own: its texts are cut to its width,
                            // a clip each kept the cells from being drawn together)
                            contentItem: Item {
                                // the text stays in sight while its start is
                                // left of the grid; a programme that ended
                                // left of it shows none (a Text 0 wide is not
                                // elided but drawn whole: the times of past
                                // programmes piled up on the grid's edge)
                                visible: cell.width - inset > root.px(28)
                                readonly property real inset: Math.max(0, root.timeX - cell.x)
                                Column {
                                    id: texts
                                    x: parent.inset + root.px(10)
                                    width: Math.max(0, parent.width - x - root.px(8))
                                    anchors.verticalCenter: parent.verticalCenter
                                    spacing: root.px(3)
                                    Text {
                                        width: parent.width
                                        textFormat: Text.PlainText
                                        text: cell.modelData.title
                                        elide: Text.ElideRight
                                        horizontalAlignment: Text.AlignLeft
                                        color: cell.onNow ? root.c(VLCStyle.redesign.textPrimary, "#191919")
                                               : root.c(cell.past ? "#6B6B6B" : VLCStyle.redesign.textSecondary,
                                                        cell.past ? "#5a5a59" : "#4d4d4d")
                                        font.family: VLCStyle.redesign.fontFamily
                                        font.pixelSize: root.px(13)
                                        font.weight: cell.onNow ? Font.Medium : Font.Normal
                                    }
                                    Row {
                                        spacing: root.px(6)
                                        Text {
                                            width: Math.min(implicitWidth, Math.max(0, texts.width
                                                - (archivedMark.visible ? archivedMark.width + parent.spacing : 0)
                                                - (reminderMark.visible ? reminderMark.width + parent.spacing : 0)))
                                            elide: Text.ElideRight
                                            textFormat: Text.PlainText
                                            text: Iptv.timeText(cell.modelData.start)
                                                  + (cell.modelData.episode ? "  ·  " + cell.modelData.episode : "")
                                            color: root.c("#6B6B6B", "#5a5a59")
                                            font.family: VLCStyle.redesign.fontFamily
                                            font.pixelSize: root.px(11)
                                        }
                                        Image {
                                            id: archivedMark
                                            visible: cell.past && cell.modelData.archived && texts.width >= root.px(48)
                                            anchors.verticalCenter: parent.verticalCenter
                                            width: root.px(13)
                                            height: width
                                            sourceSize: Qt.size(width, height)
                                            source: visible ? SVGColorImage.colorize("qrc:///redesign/duo/recent.svg")
                                                                         .color1(root.c("#8F8F8F", "#5A5A59"))
                                                                         .color2(VLCStyle.redesign.accent).uri()
                                                            : ""
                                        }
                                        // The mark of a reminder, with its hover and its tool tip: made
                                        // only for a programme that has one, of the guide's thousands.
                                        Loader {
                                            id: reminderMark
                                            active: cell.hasReminder && texts.width >= root.px(48)
                                            visible: active
                                            anchors.verticalCenter: parent.verticalCenter
                                            sourceComponent: Image {
                                                width: root.px(13)
                                                height: width
                                                sourceSize: Qt.size(width, height)
                                                source: SVGColorImage.colorize("qrc:///redesign/duo/info-small.svg")
                                                                     .color1(VLCStyle.redesign.accent).uri()
                                                // its name under the pointer, as the badges have theirs
                                                // (TvBadge): the text of the player's reminder button
                                                HoverHandler { id: markHover }
                                                T.ToolTip.visible: markHover.hovered
                                                T.ToolTip.text: qsTr("Reminder Set")
                                                T.ToolTip.delay: 650
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // now: a line of the accent across the rows
    Rectangle {
        readonly property real xNow: root.channelWidth + (Iptv.now - root.origin) * root.pxPerSec - root.timeX
        visible: xNow >= root.channelWidth && xNow <= root.channelWidth + root.gridWidth
        x: xNow - width / 2
        y: timeline.y + timeline.height - root.px(6)
        width: root.px(2)
        // (it ends with the last channel's row: not on through the empty
        // page under a short list)
        height: rows.y + Math.min(rows.height, rows.contentHeight) - y
        color: VLCStyle.redesign.accent
        Rectangle {
            anchors.horizontalCenter: parent.horizontalCenter
            width: root.px(8)
            height: width
            radius: width / 2
            color: VLCStyle.redesign.accent
        }
    }

    // the time across, under the grid
    Widgets.ScrollBarExt {
        id: hScroll
        anchors.left: timeline.left
        anchors.right: timeline.right
        anchors.bottom: parent.bottom
        orientation: Qt.Horizontal
        size: timeline.width / timeline.contentWidth
        position: timeline.contentX / timeline.contentWidth
        onPositionChanged: if (pressed) timeline.contentX = position * timeline.contentWidth
        // Shown while the time moves and while it is held, as the other
        // scroll bars: always on, its handle (days of guide make it a dot)
        // sat under the grid as a stray mark.
        minimumSize: Math.min(1, root.px(48) / Math.max(1, width))
        active: hScrollShown.running || hovered || pressed
        Timer { id: hScrollShown; interval: 800 }
        Connections {
            target: timeline
            function onContentXChanged() { hScrollShown.restart() }
        }
    }

    // nothing for the hours shown: said, with the way out
    Column {
        visible: root.nothingToShow
        x: root.channelWidth + Math.round((root.gridWidth - width) / 2)
        y: rows.y + Math.round(Math.max(0, Math.min(rows.height, rows.contentHeight) - height) / 2)
        spacing: root.px(14)
        Text {
            textFormat: Text.PlainText
            anchors.horizontalCenter: parent.horizontalCenter
            // (a text the catalogs already have, in every language)
            text: qsTr("No guide")
            color: root.c("#969696", "#4d4d4d")
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: VLCStyle.redesign.fontMedium
        }
        Widgets.RedesignButton {
            anchors.horizontalCenter: parent.horizontalCenter
            accent: true
            enabled: !Iptv.busy
            text: Iptv.busy ? qsTr("Updating…") : qsTr("Update")
            onClicked: Iptv.refresh("")
        }
    }

    Text {
        textFormat: Text.PlainText
        anchors.centerIn: rows
        visible: Iptv.channelModel.count === 0
        text: qsTr("No channel matches the search")
        color: root.c("#6B6B6B", "#4d4d4d")
        font.family: VLCStyle.redesign.fontFamily
        font.pixelSize: VLCStyle.redesign.fontMedium
    }
}
