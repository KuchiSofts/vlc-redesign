/*****************************************************************************
 * Copyright (C) 2024 VLC authors and VideoLAN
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

import VLC.Style
import VLC.Widgets as Widgets
import VLC.MainInterface
import VLC.Dialogs
import VLC.Util

T.Pane {
    id: root

    signal itemClicked(var uri, Item item)
    property int safeAreaLeftMargin: 0
    property int safeAreaRightMargin: 0
    property bool useAcrylic: true
    property bool delegateShowText: true
    property alias model: navigationModel
    // The width of the design, more for a longer label (a translation longer
    // than the English), up to half as much again; past it, the labels elide
    readonly property int minimumWidth: Math.max(VLCStyle.expandNavigationPaneWidth,
                                                 Math.min(Math.ceil(_labelsWidth), Math.round(VLCStyle.expandNavigationPaneWidth * 1.5)))

    // The width the longest label of the rows needs (all of them, the pages
    // of Music too: the width does not change with the page shown)
    readonly property real _labelsWidth: {
        void labelMetrics.font // (measured again once the font is loaded)
        let widest = 0
        for (const label of [ qsTr("Home"), qsTr("Videos"), qsTr("Music"), qsTr("Network"), qsTr("TV"),
                              qsTr("Playlists"), qsTr("Recent"), qsTr("Add item") ])
            widest = Math.max(widest, labelMetrics.advanceWidth(label))
        for (const label of [ qsTr("Artists"), qsTr("Albums"), qsTr("Tracks"), qsTr("Genres"), qsTr("Playlists") ])
            widest = Math.max(widest, labelMetrics.advanceWidth(label) + VLCStyle.dp(16, VLCStyle.scale))
        // the paddings of the pane and the border of a resize handle (not
        // read from the paddings: they depend on the width), the paddings of
        // the rows, the icon and the spacing (see the delegates)
        return widest + 1 + 2 * padding + VLCStyle.border + safeAreaLeftMargin + safeAreaRightMargin
               + VLCStyle.dp(16 + 16 + 32, VLCStyle.scale) + VLCStyle.margin_xsmall
    }

    FontMetrics {
        id: labelMetrics
        font.family: VLCStyle.redesign.fontFamily
        font.pixelSize: VLCStyle.redesign.fontNormal
    }

    padding: VLCStyle.margin_xsmall
    implicitWidth: minimumWidth
    implicitHeight: contentItem.implicitHeight + topPadding + bottomPadding
    Accessible.name: qsTr("Sidebar")

    readonly property ColorContext colorContext: ColorContext {
        id: theme
        colorSet: ColorContext.Window
    }

    // VideoLAN's update button of this pane (2026-11): their update check is not part of this interface, which has
    // its own in About and its "ready" toast. MainDisplay asks for the button by this name: it is never active.
    readonly property QtObject loaderUpdateButton: QtObject {
        readonly property bool active: false
        readonly property bool suppressed: false
    }

    // Retain the controller model for the existing navigation context menu.
    NavigationModel {
        id: navigationModel
        hasMedialib: MainCtx.mediaLibraryAvailable
    }

    // The pages of Music listed under it (a bool: the list is made again
    // only when this changes, not on every navigation)
    readonly property bool _musicExpanded: History.viewPath[0] === "music" && delegateShowText

    // the rows in the user's order, the ones hidden left out (Edit Sidebar)
    SidebarItems { id: sidebarItems }

    readonly property var entries: {
        const rows = []
        for (const item of sidebarItems.shown) {
            rows.push(item)
            // the pages of Music under it, wherever it is
            if (item.key === "music" && _musicExpanded) {
                for (const entry of [ ["artists", qsTr("Artists")], ["albums", qsTr("Albums")],
                                      ["tracks", qsTr("Tracks")], ["genres", qsTr("Genres")],
                                      ["playlists", qsTr("Playlists")] ])
                    rows.push({title: entry[1], uri: ["music", entry[0]], icon: "", asset: "", library: true, depth: 1})
            }
        }
        return rows
    }

    // The right-click menus of the pane and of its rows. Off beside the
    // queue laid open over a small window: the menu opened over the queue,
    // as if the click had gone through it (discussion #300).
    property bool menusEnabled: true
    // (one already open goes too: the window made small while it was open)
    onMenusEnabledChanged: {
        if (!menusEnabled) {
            sidebarMenu.close()
            pinMenu.close()
        }
    }
    // (and when the sidebar itself goes, in a window too small for it)
    onVisibleChanged: {
        if (!visible) {
            sidebarMenu.close()
            pinMenu.close()
        }
    }

    // Edit Sidebar (its right-click menu, Settings > Interface), made when
    // first opened
    property var _editDialog: null
    function editSidebar() {
        if (!_editDialog) {
            const component = Qt.createComponent("qrc:///qt/qml/VLC/MainInterface/SidebarEditDialog.qml")
            if (component.status !== Component.Ready) {
                console.warn(component.errorString())
                return
            }
            _editDialog = component.createObject(root)
        }
        _editDialog.open()
    }

    Widgets.RedesignContextMenu {
        id: sidebarMenu
        parentItem: root
        actions: [ { text: qsTr("Edit Sidebar…"), icon: "edit", action: () => root.editSidebar() } ]
        onRequestData: (requestID, indexes) => setData(requestID, [{}])
    }

    // a pinned folder or playlist: Unpin, then the menu of the sidebar
    property string _menuPinKey: ""
    Widgets.RedesignContextMenu {
        id: pinMenu
        parentItem: root
        actions: [
            { text: qsTr("Unpin from Sidebar"), icon: "close", action: () => sidebarItems.unpin(root._menuPinKey) },
            { text: qsTr("Edit Sidebar…"), icon: "edit", action: () => root.editSidebar() }
        ]
        onRequestData: (requestID, indexes) => setData(requestID, [{}])
    }

    TapHandler {
        acceptedButtons: Qt.RightButton
        enabled: root.menusEnabled
        onTapped: (eventPoint) => {
            const p = root.mapToItem(listView.contentItem, eventPoint.position)
            const index = listView.indexAt(p.x, p.y)
            const row = index >= 0 ? root.entries[index] : null
            if (row && row.pin) {
                root._menuPinKey = row.key
                pinMenu.popup([0], root.mapToGlobal(eventPoint.position))
            } else {
                sidebarMenu.popup([0], root.mapToGlobal(eventPoint.position))
            }
        }
    }

    // a pin's page: its path and its folder or playlist
    function _pinMatches(row) {
        if (!History.match(History.viewPath, row.uri) || !History.viewProp)
            return false
        if (row.pin.kind === "folder") {
            const path = (link) => Helpers.localPathFromUrl(String(link)).replace(/[\/\\]+$/, "")
            return !!History.viewProp.folderUrl && path(History.viewProp.folderUrl) === path(row.pin.url)
        }
        return History.viewProp.parentId !== undefined && String(History.viewProp.parentId) === String(row.pin.id)
    }

    // The entry of the page shown (-1: none, e.g. a folder page)
    property int matchedIndex: -1
    function updateCurrentIndex() {
        let matched = -1
        let pinned = -1
        for (let i = 0; i < entries.length; ++i) {
            if (entries[i].pin) {
                if (pinned < 0 && _pinMatches(entries[i]))
                    pinned = i
            } else if (History.match(History.viewPath, entries[i].uri)
                       // (the services: a part of Network, #309)
                       || (entries[i].key === "network" && History.viewPath[0] === "discover")) {
                matched = i
            }
        }
        // a pinned folder or playlist before the page that holds it
        if (pinned >= 0)
            matched = pinned
        matchedIndex = matched
        listView.currentIndex = matched
    }
    onEntriesChanged: Qt.callLater(updateCurrentIndex)
    Connections {
        target: History
        function onViewPathChanged() { root.updateCurrentIndex() }
        // one folder or playlist to another: the same path
        function onViewPropChanged() { Qt.callLater(root.updateCurrentIndex) }
    }

    function activateEntry(index, reason) {
        if (index < 0 || index >= entries.length)
            return
        const entry = entries[index]
        if (!entry || (entry.library && !MainCtx.mediaLibraryAvailable))
            return
        const focusReason = reason ?? Qt.OtherFocusReason
        // The navigation may rebuild the delegates: the view is
        // updated first
        listView.currentIndex = index
        root.matchedIndex = index
        listView.forceActiveFocus(focusReason)
        // a pin: its folder or playlist (unless already shown)
        if (entry.pin) {
            if (!root._pinMatches(entry))
                // (from the keyboard the focus stays on the sidebar, as for
                // the pages: only a click hands it to the page)
                History.push([...entry.uri], entry.pin.kind === "playlist" ? sidebarItems.playlistProps(entry.pin)
                                                                           : entry.props,
                             focusReason === Qt.MouseFocusReason ? focusReason : Qt.OtherFocusReason)
            return
        }
        const item = listView.itemAtIndex(index) ?? listView.currentItem
        if (item)
            root.itemClicked(entry.uri, item)
    }

    // "Translucent sidebar" of the settings (discussion #285; off: the design
    // as it is): what is behind the window shows through the side bar,
    // blurred by the system, where it can and while the window is the active
    // one (AcrylicBackground, as VLC's own side bar: drawn without blending,
    // it cuts through the page's background that lies under the side bar).
    // Not while the side bar lies over the page (useAcrylic, a small window:
    // VLC's 694d51a7), where the desktop would show through in place of the
    // page it covers.
    // (or a theme's: --glass: on)
    readonly property bool _glass: (MainCtx.glassSidebar || MainCtx.paletteGlass) && MainCtx.hasAcrylicSurface && MainCtx.systemTransparency
                                   && root.useAcrylic && !VLCStyle.redesign.highContrast
    readonly property color _edgeColor: VLCStyle.redesign.color(VLCStyle.redesign.windowBackground, "#c2c2c1")
    readonly property color _panelColor: VLCStyle.redesign.color(VLCStyle.redesign.sidebarBackground, "#ababaa")

    background: Item {
        // (MainDisplay paints the corner between the side bar, the top bar and
        // the page with the colour of this background: the edge's, as before)
        readonly property color color: glassLoader.item ? glassLoader.item.color : root._edgeColor

        Rectangle {
            anchors.fill: parent
            visible: !root._glass
            color: root._edgeColor
        }
        Loader {
            id: glassLoader
            anchors.fill: parent
            active: root._glass
            sourceComponent: Widgets.AcrylicBackground {
                tintColor: root._edgeColor
                alternativeColor: root._edgeColor
            }
        }
        Rectangle {
            anchors.fill: parent
            anchors.margins: VLCStyle.margin_xsmall
            radius: VLCStyle.redesign.controlRadius
            // (its own colour over the glass, lighter while the glass shows)
            color: root._glass ? Qt.alpha(root._panelColor, 1 - 0.7 * AcrylicController.uiTransluency)
                               : root._panelColor
        }
    }

    // Figma "Frame 110": padding 12 16, rows of 32, gap 14
    readonly property real _rowHeight: VLCStyle.dp(32, VLCStyle.scale)
    readonly property real _rowSpacing: VLCStyle.dp(14, VLCStyle.scale)

    contentItem: ColumnLayout {
        spacing: 0

        Widgets.ListViewExt {
            id: listView
            Layout.fillWidth: true
            Layout.topMargin: VLCStyle.dp(12, VLCStyle.scale)
            Layout.preferredHeight: Math.min(contentHeight, root.availableHeight - Layout.topMargin
                                             - addItem.implicitHeight - addItem.Layout.topMargin)
            spacing: root._rowSpacing
            clip: true
            focus: true
            model: root.entries
            colorContext.colorSet: ColorContext.Window
            Navigation.parentItem: root
            Navigation.downItem: addItem
            onActionAtIndex: (index) => root.activateEntry(index, Qt.TabFocusReason)

            delegate: SideNavigationDelegate {
                required property var modelData
                required property int index
                readonly property var uri: modelData.uri
                readonly property bool expandable: false
                readonly property int depth: modelData.depth ?? 0
                navigationUri: uri
                navigationDepth: depth
                width: ListView.view.width
                height: root._rowHeight
                topPadding: 0
                bottomPadding: 0
                // the indent at the start of the row: on the right in a
                // right to left layout
                readonly property real _startPadding: root.safeAreaLeftMargin + VLCStyle.dp(root.delegateShowText ? 16 + depth * 16 : 8, VLCStyle.scale)
                readonly property real _endPadding: root.safeAreaRightMargin + VLCStyle.dp(16, VLCStyle.scale)
                leftPadding: LayoutMirroring.enabled ? _endPadding : _startPadding
                rightPadding: LayoutMirroring.enabled ? _startPadding : _endPadding
                leftInset: (LayoutMirroring.enabled ? root.safeAreaRightMargin : root.safeAreaLeftMargin) + VLCStyle.dp(8, VLCStyle.scale)
                rightInset: (LayoutMirroring.enabled ? root.safeAreaLeftMargin : root.safeAreaRightMargin) + VLCStyle.dp(8, VLCStyle.scale)
                // Figma "Icon Wrapper": 30 wide, 32 for Videos
                iconSlotWidth: VLCStyle.dp(modelData.asset === "video" ? 32 : 30, VLCStyle.scale)
                iconTxt: modelData.icon
                referenceIconName: modelData.asset
                text: modelData.title
                showText: root.delegateShowText
                enabled: !modelData.library || MainCtx.mediaLibraryAvailable
                // the page shown (not the keyboard position: a folder page has
                // none, the list would keep the last one)
                // (Music keeps its accent while one of its pages is shown)
                checked: index === root.matchedIndex
                         || (depth === 0 && modelData.key === "music" && root._musicExpanded)
                // Figma 970:4028: a folder page shows the icon of the page
                // listing the folders filled in grey; the design's Videos,
                // here Folders (#112)
                contextual: modelData.key === "folders" && History.viewPath[0] === "folder"
                // a row takes its own right click (the pane's handler below
                // only gets the empty part): Unpin for a pin
                TapHandler {
                    acceptedButtons: Qt.RightButton
                    enabled: root.menusEnabled
                    onTapped: (eventPoint) => {
                        const global = parent.mapToGlobal(eventPoint.position)
                        if (modelData.pin) {
                            root._menuPinKey = modelData.key
                            pinMenu.popup([0], global)
                        } else {
                            sidebarMenu.popup([0], global)
                        }
                    }
                }
                onClicked: root.activateEntry(index, Qt.MouseFocusReason)
            }
        }

        SideNavigationDelegate {
            id: addItem
            Layout.fillWidth: true
            Layout.topMargin: root._rowSpacing
            Layout.preferredHeight: root._rowHeight
            topPadding: 0
            bottomPadding: 0
            // (mirrored like the rows above)
            readonly property real _startPadding: root.safeAreaLeftMargin + VLCStyle.dp(root.delegateShowText ? 16 : 8, VLCStyle.scale)
            readonly property real _endPadding: root.safeAreaRightMargin + VLCStyle.dp(16, VLCStyle.scale)
            leftPadding: LayoutMirroring.enabled ? _endPadding : _startPadding
            rightPadding: LayoutMirroring.enabled ? _startPadding : _endPadding
            leftInset: (LayoutMirroring.enabled ? root.safeAreaRightMargin : root.safeAreaLeftMargin) + VLCStyle.dp(8, VLCStyle.scale)
            rightInset: (LayoutMirroring.enabled ? root.safeAreaLeftMargin : root.safeAreaRightMargin) + VLCStyle.dp(8, VLCStyle.scale)
            iconSlotWidth: VLCStyle.dp(30, VLCStyle.scale)
            iconTxt: VLCIcons.add
            referenceIconName: "add"
            text: qsTr("Add item")
            showText: root.delegateShowText
            focusPolicy: Qt.StrongFocus
            onClicked: DialogsProvider.simpleOpenDialog()
            // (a button takes Space only: Enter as on the rows above)
            Keys.onReturnPressed: clicked()
            Keys.onEnterPressed: clicked()
            Navigation.parentItem: root
            Navigation.upItem: listView
        }

        Item { Layout.fillHeight: true }
        Loader {
            Layout.fillWidth: true
            active: MainCtx.mediaLibraryAvailable && !MainCtx.mediaLibrary.idle
            visible: active
            source: "qrc:///qt/qml/VLC/MediaLibrary/ScanProgressBar.qml"
        }
    }
}
