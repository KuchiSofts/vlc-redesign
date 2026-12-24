/*****************************************************************************
 * Copyright (C) 2023 VLC authors and VideoLAN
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
import QtQuick.Layouts
import QtQuick.Templates as T
import QtQuick.Controls.Basic as Controls

import VLC.MainInterface
import VLC.PlayerControls
import VLC.Style
import VLC.Widgets as Widgets
import VLC.PlayerControls as PC

Repeater {
    id: repeater

    property int alignment: Qt.AlignVCenter

    property real availableWidth: Number.MAX_VALUE
    // the first spacer stays of no width while customizing: the center's,
    // the design's (it keeps the timeline on a row of its own, Figma
    // 2160:6137: PlayerControlLayout)
    property bool hideFirstSpacer: false

    // The center's first spacer is the design's, of no width while
    // customizing: a spacer the user puts first gets one before it (so it
    // shows, and can be removed; both have no width outside customizing, the
    // bar is the same). hadDesign: the zone began with a spacer before the drop
    function keepFirstSpacer(zone, hadDesign) {
        if (!hideFirstSpacer || hadDesign || !zone || zone.count < 2)
            return
        const spacer = ControlListModel.WIDGET_SPACER
        if (zone.data(zone.index(0, 0), ControlListModel.ID_ROLE) === spacer
                && zone.data(zone.index(1, 0), ControlListModel.ID_ROLE) !== spacer)
            zone.insert(0, { "id": spacer })
    }
    property real availableHeight: Number.MAX_VALUE

    // In a row too narrow for every control, they show while they fit in
    // their order, from the end on the right (its outer controls, the full
    // screen one, stay the longest); reservedWidth: what the rest of the row
    // needs. (Each control compared its x with the width, and its x moved
    // as others were hidden: which ones stayed changed from start to start.)
    property bool fromEnd: (alignment & Qt.AlignRight)
    property real reservedWidth: 0

    // the width of the controls from..to (excluded), the gaps included
    function _span(from, to) {
        let width = 0
        for (let i = from; i < to; ++i) {
            const item = itemAt(i)
            if (item)
                width += item._spanWidth
        }
        return width
    }

    readonly property real neededWidth: _span(0, count)

    signal requestLockUnlockAutoHide(bool lock)
    signal menuOpened(var menu)

    // Figma "Controls": the buttons are grouped, 8 px apart among the
    // playback buttons, 12 px among the tool buttons (audio effects,
    // subtitles, settings), 20 px from one group to the other
    function designGroup(id) {
        switch (id) {
        case ControlListModel.PREVIOUS_BUTTON:
        case ControlListModel.PLAY_BUTTON:
        case ControlListModel.NEXT_BUTTON:
        case ControlListModel.SKIP_BACK_BUTTON:
        case ControlListModel.SKIP_FW_BUTTON:
        case ControlListModel.SLOWER_BUTTON:
        case ControlListModel.FASTER_BUTTON:
        case ControlListModel.STOP_BUTTON:
            return 1
        case ControlListModel.EXTENDED_BUTTON:
        case ControlListModel.LANG_BUTTON:
        case ControlListModel.SETTINGS_BUTTON:
            return 2
        // the items of the top bar (Figma 2160:8732)
        case ControlListModel.MENU_BUTTON:
        case ControlListModel.BACK_BUTTON:
            return 3
        default:
            return 0
        }
    }

    // the folder after the ⋯ menu or the library toggle: the divider of the
    // top bar between them (24, no gap)
    function _dividedFolder(previousId, id) {
        return id === ControlListModel.FOLDER_NAME_WIDGET && designGroup(previousId) === 3
    }

    function designGap(previousId, id) {
        if (_dividedFolder(previousId, id))
            return VLCStyle.dp(24, VLCStyle.scale)
        const group = designGroup(id)
        if (group !== 0 && group === designGroup(previousId))
            return VLCStyle.dp(group === 2 ? 12 : group === 3 ? 7 : 8, VLCStyle.scale)
        return VLCStyle.dp(20, VLCStyle.scale)
    }
    ///incomming signal to request all menu and popup to close
    signal forceUnlock()

    // NOTE: We apply the 'navigation chain' after adding the item.
    onItemAdded: (index, item) => {
        item.applyNavigation()
    }

    onItemRemoved: (index, item) => {
        // NOTE: We update the 'navigation chain' after removing the item.
        item.removeNavigation()

        // The focus goes on to a neighbour only when the control removed had
        // it (still known here: the item leaves the scene after the signal).
        // Every control was taken away when the bar was made again for a new
        // media, as a channel tuned from the library next to the video, and
        // the focus pulled into the bar from wherever it was: the keyboard
        // left the channel list after Enter.
        if (item.activeFocus)
            item.recoverFocus(index)
    }

    delegate: Loader {
        id: loader

        // Settings

        // (the binding only: the fallback below goes through setSource(),
        // which keeps it; a handler writing source too replaced it as each
        // control started)
        source: targetSource

        readonly property url targetSource: PlayerControlbarControls.control(model.id).source

        readonly property int controlId: model.id

        // Figma 2160:8732: the divider icon of the top bar before the folder
        Image {
            readonly property var previous: index > 0 ? repeater.itemAt(index - 1) : null
            visible: !!previous && repeater._dividedFolder(previous.controlId, loader.controlId)
            x: -width
            anchors.verticalCenter: parent.verticalCenter
            width: VLCStyle.redesign.iconSize
            height: width
            sourceSize: Qt.size(width, height)
            smooth: !VLCStyle.redesign.svgExact(width, height, Screen.devicePixelRatio)
            source: "qrc:///redesign/icons/divider/default.svg"
        }

        // Figma "Player - customize": the control outlined, dragged around
        // or out of the player; the items dropped before or after it
        readonly property var zoneModel: repeater.model ? (repeater.model.sourceModel ?? repeater.model) : null

        // the row of this control in its zone (not a binding: through the
        // filter, it went stale after the rows before it moved)
        function currentSourceRow() {
            let row = -1
            for (let i = 0; i < repeater.count; ++i) {
                if (repeater.itemAt(i) === loader) {
                    row = i
                    break
                }
            }
            const m = repeater.model
            if (row < 0 || !m)
                return -1
            return m.mapToSource ? m.mapToSource(m.index(row, 0)).row : row
        }

        // only while customizing: every control of every bar has one
        Loader {
            anchors.fill: parent
            z: 100
            active: VLCStyle.customizing

            sourceComponent: Item {
                id: editOverlay
                // not the spacers of no width (the empty center of 2160:6137)
                visible: VLCStyle.customizing && loader.status === Loader.Ready && loader.width > 0
                // (its control gone mid-drag, the bar made again: Undo back)
                Component.onDestruction: if (dragArea.drag.active) VLCStyle.customizeDragging = false

                // the frame of the play component of the design (54 x 34)
                readonly property bool isPlay: loader.controlId === ControlListModel.PLAY_BUTTON
                // the volume's frame of the design: 5 wider on each side, 36 high
                readonly property bool isVolume: loader.controlId === ControlListModel.VOLUME
                readonly property real volumeInflate: VLCStyle.dp(5, VLCStyle.scale)

                Widgets.DashedRect {
                    x: editOverlay.isPlay ? Math.round((parent.width - width) / 2)
                       : editOverlay.isVolume ? -editOverlay.volumeInflate : 0
                    y: (editOverlay.isPlay || editOverlay.isVolume) ? Math.round((parent.height - height) / 2) : 0
                    width: editOverlay.isPlay ? VLCStyle.dp(54, VLCStyle.scale)
                           : editOverlay.isVolume ? parent.width + 2 * editOverlay.volumeInflate : parent.width
                    height: editOverlay.isPlay ? VLCStyle.dp(34, VLCStyle.scale)
                            : editOverlay.isVolume ? VLCStyle.dp(36, VLCStyle.scale) : parent.height
                    color: VLCStyle.redesign.color("#6B6B6B", "#6b6b6b")
                    opacity: dragArea.drag.active ? 0.4 : 1
                }

                // where a dropped item goes
                Rectangle {
                    visible: dropArea.containsDrag
                    x: dropArea.after ? parent.width - width / 2 : -width / 2
                    width: VLCStyle.dp(2, VLCStyle.scale)
                    height: parent.height
                    color: VLCStyle.redesign.accent
                }

                // one click takes it out of the player (dragging it to the
                // palette does too)
                function removeControl() {
                    const zone = loader.zoneModel
                    const row = loader.currentSourceRow()
                    if (!zone || row < 0)
                        return
                    Qt.callLater(() => {
                        if (row < zone.count)
                            zone.remove(row)
                    })
                }

                MouseArea {
                    id: dragArea
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: drag.active ? Qt.DragMoveCursor : Qt.OpenHandCursor
                    // the control's name (its own tooltip is under this)
                    Controls.ToolTip.visible: containsMouse && !drag.active && !removeButton.hovered
                    Controls.ToolTip.text: PlayerControlbarControls.control(loader.controlId).text ?? ""
                    Controls.ToolTip.delay: 650
                    drag.target: dragProxy
                    drag.smoothed: false
                    onPressed: (mouse) => {
                        dragProxy.x = mouse.x - dragProxy.width / 2
                        dragProxy.y = mouse.y - dragProxy.height / 2
                    }
                    drag.onActiveChanged: {
                        VLCStyle.customizeDragging = drag.active
                        if (drag.active) {
                            dragProxy.sourceRow = loader.currentSourceRow()
                            dragProxy.Drag.start()
                        } else {
                            dragProxy.Drag.drop()
                            dragProxy.x = 0
                            dragProxy.y = 0
                        }
                    }
                }

                // the remove button: on the end corner of each control while
                // customizing (always there: the pointer's hover does not
                // reach the bar under the dialog, nor a touch screen)
                T.AbstractButton {
                    id: removeButton
                    objectName: "playerControlRemove"
                    readonly property real size: VLCStyle.dp(16, VLCStyle.scale)
                    visible: !dragArea.drag.active
                    opacity: hovered || dragArea.containsMouse ? 1 : 0.75
                    z: 2
                    width: size
                    height: size
                    x: (editOverlay.LayoutMirroring.enabled ? -size / 2 : parent.width - size / 2)
                       + (editOverlay.isVolume ? (editOverlay.LayoutMirroring.enabled ? -1 : 1) * editOverlay.volumeInflate : 0)
                    y: -size / 2 + VLCStyle.dp(2, VLCStyle.scale)
                    hoverEnabled: true
                    focusPolicy: Qt.NoFocus
                    Accessible.name: qsTr("Remove %1").arg(PlayerControlbarControls.control(loader.controlId).text ?? "")
                    onClicked: editOverlay.removeControl()
                    background: Rectangle {
                        radius: width / 2
                        color: removeButton.hovered ? VLCStyle.redesign.accent
                                                    : VLCStyle.redesign.color("#373737", "#8e8e8d")
                        border.width: 1
                        border.color: VLCStyle.redesign.color("#0e0e0e", "#c2c2c1")
                    }
                    contentItem: Item {
                        // an x of two lines
                        Repeater {
                            model: [45, -45]
                            Rectangle {
                                required property var modelData
                                anchors.centerIn: parent
                                width: removeButton.size * 0.5
                                height: Math.max(1, VLCStyle.dp(1.5, VLCStyle.scale))
                                rotation: modelData
                                color: removeButton.hovered ? "#0e0e0e"
                                                            : VLCStyle.redesign.color("#eaeaea", "#2e2e2e")
                            }
                        }
                    }
                }

                // what is dragged: the control's icon in a dashed box
                Item {
                    id: dragProxy
                    objectName: "playerControl"
                    // above the bar and the dialog while dragged
                    parent: Drag.active ? T.Overlay.overlay : editOverlay
                    readonly property int controlId: loader.controlId
                    property int sourceRow: -1
                    readonly property var zoneModel: loader.zoneModel
                    visible: Drag.active
                    z: 1
                    width: VLCStyle.dp(30, VLCStyle.scale)
                    height: VLCStyle.dp(32, VLCStyle.scale)
                    Drag.hotSpot.x: width / 2
                    Drag.hotSpot.y: height / 2
                    Drag.source: dragProxy

                    Rectangle {
                        anchors.fill: parent
                        radius: VLCStyle.dp(4, VLCStyle.scale)
                        color: VLCStyle.redesign.color(VLCStyle.redesign.controlHoverBackground, "#9c9c9b")
                    }
                    Widgets.DashedRect {
                        anchors.fill: parent
                        color: VLCStyle.redesign.accent
                    }
                    Image {
                        id: dragIcon
                        anchors.centerIn: parent
                        width: VLCStyle.redesign.iconSize
                        height: width
                        source: PlayerControlbarControls.control(loader.controlId).icon ?? ""
                        sourceSize: Qt.size(width, height)
                        smooth: !VLCStyle.redesign.svgExact(width, height, Screen.devicePixelRatio)
                    }
                    // (no icon, a spacer: its glyph)
                    Text {
                        anchors.centerIn: parent
                        visible: dragIcon.source.toString().length === 0
                        textFormat: Text.PlainText
                        text: PlayerControlbarControls.control(loader.controlId).label ?? ""
                        font.family: VLCIcons.fontFamily
                        font.pixelSize: VLCStyle.icon_toolbar
                        color: VLCStyle.redesign.color("#969696", "#4d4d4d")
                    }
                }

                DropArea {
                    id: dropArea
                    // over the gaps beside the control too: an item let go
                    // between two controls goes between them
                    readonly property real reach: VLCStyle.dp(10, VLCStyle.scale)
                    anchors.fill: parent
                    anchors.leftMargin: -reach
                    anchors.rightMargin: -reach
                    property bool after: false
                    onPositionChanged: (drag) => { after = drag.x > width / 2 }
                    onEntered: (drag) => {
                        after = drag.x > width / 2
                        if (drag.source === dragProxy)
                            drag.accepted = false
                    }
                    onDropped: (drop) => {
                        const zone = loader.zoneModel
                        if (!zone)
                            return
                        const source = drop.source
                        const row = loader.currentSourceRow()
                        if (row < 0)
                            return
                        let dest = row + (after ? 1 : 0)
                        const hadDesign = zone.count > 0
                            && zone.data(zone.index(0, 0), ControlListModel.ID_ROLE) === ControlListModel.WIDGET_SPACER
                        const rep = repeater
                        // the models change after the event: a zone left empty
                        // deletes its controls, the dragged one among them
                        if (source.objectName === "buttonsList") {
                            const id = source.mIndex
                            Qt.callLater(() => {
                                zone.insert(Math.min(dest, zone.count), { "id": id })
                                rep.keepFirstSpacer(zone, hadDesign)
                            })
                            drop.accept(Qt.CopyAction)
                        } else if (source.objectName === "playerControl" && source.zoneModel === zone) {
                            const from = source.sourceRow
                            if (from < dest)
                                --dest
                            if (from >= 0 && from !== dest)
                                Qt.callLater(() => {
                                    if (from < zone.count && dest < zone.count) {
                                        zone.move(from, dest)
                                        rep.keepFirstSpacer(zone, hadDesign)
                                    }
                                })
                            drop.accept(Qt.MoveAction)
                        } else if (source.objectName === "playerControl" && source.zoneModel) {
                            const id = source.controlId
                            const fromZone = source.zoneModel
                            const from = source.sourceRow
                            Qt.callLater(() => {
                                if (from < 0 || from >= fromZone.count)
                                    return
                                fromZone.remove(from)
                                zone.insert(Math.min(dest, zone.count), { "id": id })
                                rep.keepFirstSpacer(zone, hadDesign)
                            })
                            drop.accept(Qt.MoveAction)
                        }
                    }
                }
            }
        }

        focus: (index === 0)

        // the gaps of the design, the layout already spaces the controls
        Layout.leftMargin: {
            const previous = (index > 0) ? repeater.itemAt(index - 1) : null
            if (!previous || !parent || parent.spacing === undefined)
                return 0
            return Math.max(0, repeater.designGap(previous.controlId, controlId) - parent.spacing)
        }

        Layout.fillWidth: (item && item.Layout.minimumWidth > 0)
        Layout.minimumWidth: Layout.fillWidth ? item.Layout.minimumWidth : (item ? item.implicitWidth : -1)
        Layout.maximumWidth: Layout.fillWidth ? (item ? item.implicitWidth : -1) : -1

        Layout.minimumHeight: 0
        Layout.maximumHeight: Math.min((!item || item.implicitHeight <= 0) ? Number.MAX_VALUE : item.implicitHeight, repeater.availableHeight)
        Layout.fillHeight: true

        Layout.alignment: repeater.alignment

        // its width in the row, the gap before it included (see _span)
        readonly property real _spanWidth: Math.max(0, Layout.minimumWidth)
                                           + ((index > 0) ? Layout.leftMargin + (parent?.spacing ?? 0) : 0)

        onStatusChanged: {
            if (status === Loader.Error) {
                const fallback = "qrc:///qt/qml/VLC/PlayerControls/Fallback.qml"
                console.assert(loader.source !== fallback)
                loader.setSource(fallback, { type: PC.Fallback.Broken })
            }
        }

        // The Binding sets a property of its own: visible also changes as the
        // bar is shown or hidden, which it took for a change from elsewhere
        property bool _overflows
        visible: !_overflows

        Binding on _overflows {
            delayed: true // this is important
            when: condition
            value: {
                if (condition) {
                    const span = repeater.fromEnd ? repeater._span(index, repeater.count)
                                                  : repeater._span(0, index + 1)
                    return !(repeater.reservedWidth + span <= repeater.availableWidth)
                } else
                    return false;
            }

            property bool condition // (false: no value set beside the Binding)

            Binding on condition {
                delayed: true
                value: (loader.status === Loader.Ready) &&
                       (loader.Layout.minimumWidth > 0) &&
                       (repeater.availableWidth < Number.MAX_VALUE)
            }
        }

        // Events

        onActiveFocusChanged: {
            if (activeFocus && !item?.focus) {
                recoverFocus()
            }
        }

        onLoaded: {
            // a spacer, seen and grabbed while customizing
            if (typeof item.shown === "boolean")
                item.shown = Qt.binding(() => VLCStyle.customizing
                                              && !(repeater.hideFirstSpacer && index === 0
                                                   && loader.controlId === ControlListModel.WIDGET_SPACER
                                                   && loader.currentSourceRow() === 0))

            // labels and dividers only show something: no focus, no Tab stop
            const indicator = (item.Accessible.role === Accessible.Indicator)

            // control should not request focus if they are not enabled:
            item.focus = Qt.binding(function() { return !indicator && item.enabled && item.visible })

            // navigation parent of control is always controlLayout
            // so it can be set here unlike leftItem and rightItem:
            item.Navigation.parentItem = repeater
            // the arrow keys go past them
            if (indicator)
                item.Navigation.navigable = false

            if (typeof item.activeFocusOnTab === "boolean")
                item.activeFocusOnTab = !indicator

            item.visible = Qt.binding(function() { return loader.visible })

            if (item.requestLockUnlockAutoHide)
                PlayerControlbarControls.relayLocks(item, repeater.requestLockUnlockAutoHide)

            if (item.menuOpened)
                item.menuOpened.connect(repeater.menuOpened)

            // with the item as receiver: the connection goes with it (a
            // connect() of the bare function stayed on the repeater, a new
            // one each time the controls of a media were made)
            if (item.forceUnlock)
                repeater.forceUnlock.connect(item, item.forceUnlock)

            //can't connect to enabledChanged in a Connections
            // (with the loader as receiver: Qt found none for the function)
            item.onEnabledChanged.connect(loader, () => {
                if (loader.activeFocus && !item.enabled) // Loader has focus but item is not enabled
                    recoverFocus()
            })
        }

        // Connections

        Connections {
            target: item

            enabled: loader.status === Loader.Ready

            function onVisibleChanged() {
                if (loader.activeFocus && !item.visible)
                    recoverFocus()
            }
        }

        // Functions

        function applyNavigation() {
            if (item === null) return

            const itemLeft  = repeater.itemAt(index - 1)
            const itemRight = repeater.itemAt(index + 1)

            if (itemLeft) {
                const componentLeft = itemLeft.item

                if (componentLeft)
                {
                    item.Navigation.leftItem = componentLeft

                    componentLeft.Navigation.rightItem = item
                }
            }

            if (itemRight) {
                const componentRight = itemRight.item

                if (componentRight)
                {
                    item.Navigation.rightItem = componentRight

                    componentRight.Navigation.leftItem = item
                }
            }
        }

        function removeNavigation() {
            if (item === null) return

            const itemLeft = repeater.itemAt(index - 1)

            // NOTE: The current item was removed from the repeater so we test against the
            //       same index.
            const itemRight = repeater.itemAt(index)

            if (itemLeft) {
                if (itemRight) {
                    itemLeft.item.Navigation.rightItem = itemRight.item
                    itemRight.item.Navigation.leftItem = itemLeft.item
                }
                else
                    itemLeft.item.Navigation.rightItem = null
            }
            else if (itemRight) {
                itemRight.item.Navigation.leftItem = null
            }
        }

        function recoverFocus(_index) {
            if (item === null) return

            // the bar edited in the customize dialog keeps no focus frame
            if (VLCStyle.customizing) return

            const controlLayout = repeater.Navigation.parentItem

            if (!controlLayout || !controlLayout.visible)
                return

            if (_index === undefined)
                _index = index

            for (let i = 1; i <= Math.max(_index, repeater.count - (_index + 1)); ++i) {
                 if (i <= _index) {
                     const leftItem = repeater.itemAt(_index - i)

                     if (_focusIfFocusable(leftItem))
                         return
                 }

                 if (_index + i <= repeater.count - 1) {
                     const rightItem = repeater.itemAt(_index + i)

                     if (_focusIfFocusable(rightItem))
                         return
                 }
            }

            // focus to other alignment if focusable control
            // in the same alignment is not found:
            if (!!controlLayout.Navigation.rightItem) {
                controlLayout.Navigation.defaultNavigationRight()
            } else if (!!controlLayout.Navigation.leftItem) {
                controlLayout.Navigation.defaultNavigationLeft()
            } else if (controlLayout.altFocusAction) {
                controlLayout.altFocusAction()
            }
        }

        // Private

        function _focusIfFocusable(_loader) {
            if (_loader?.item?.focus) {
                if (item.focusReason !== undefined)
                    _loader.item.forceActiveFocus(item.focusReason)
                else {
                    console.warn("focusReason is not available in %1!".arg(item))
                    _loader.item.forceActiveFocus()
                }
                return true
            } else {
                return false
            }
        }
    }
}
