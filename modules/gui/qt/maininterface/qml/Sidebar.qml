/*****************************************************************************
 * Copyright (C) 2019 VLC authors and VideoLAN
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

import VLC.Style
import VLC.MainInterface
import VLC.Widgets as Widgets
import VLC.Playlist
import VLC.Player

import VLC.Util
import VLC.Dialogs

SideNavigationPane {
    id: sidebar

    required property Item mainDisplay
    required property Item view
    required property Item toolbar
    required property Item updatePane
    required property QtObject panels
    required property bool playqueueShown
    required property bool roundedCornerVisible
    readonly property bool transitioning: sidebarTransition.running

    readonly property var pageModel: [
        {
            name: "home",
            url: MainCtx.mediaLibraryAvailable ?
                 "qrc:///qt/qml/VLC/MediaLibrary/HomeDisplay.qml" :
                 "qrc:///qt/qml/VLC/MainInterface/NoMedialibHome.qml"
        }, {
            name: "video",
            url: "qrc:///qt/qml/VLC/MediaLibrary/VideoDisplay.qml"
        }, {
            name: "music",
            url: "qrc:///qt/qml/VLC/MediaLibrary/MusicDisplay.qml"
        }, {
            name: "network",
            url: "qrc:///qt/qml/VLC/Network/BrowseDisplay.qml"
        }, {
            name: "discover",
            url: "qrc:///qt/qml/VLC/Network/DiscoverDisplay.qml"
        }, {
            // Live TV (its page sends back home when the add-on is off)
            name: "tv",
            url: "qrc:///qt/qml/VLC/Network/TvDisplay.qml"
        }, {
            name: "radio",
            url: "qrc:///qt/qml/VLC/Network/RadioDisplay.qml"
        }, {
            name: "mlsettings",
            url: "qrc:///qt/qml/VLC/MediaLibrary/MLFoldersSettings.qml"
        }, {
            // The library's folders (#112): the folder page without a folder
            name: "folders",
            url: "qrc:///qt/qml/VLC/MediaLibrary/FolderDisplay.qml"
        }, {
            // A local folder, from the home page and the compact library
            name: "folder",
            url: "qrc:///qt/qml/VLC/MediaLibrary/FolderDisplay.qml",
            guard: function (prop) { return !!prop.folderUrl }
        }
    ]


    z: 3

    anchors {
        top : parent.top
        left: parent.left
    }

    width: VLCStyle.isScreenReallySmall ? 0.0 : collapsedWidth

    property real collapsedWidth: VLCStyle.icon_normal + VLCStyle.margin_small + VLCStyle.margin_xsmall + VLCStyle.applicationHorizontalMargin

    delegateShowText: (state === "expanded")

    menusEnabled: !(VLCStyle.isScreenSmall && playqueueShown)

    visible: (width > 0.0)

    height: parent.height - sidebar.mainDisplay.displayMargin

    property int maximumWidth: Math.max(minimumWidth, (sidebar.mainDisplay.width + sidebarResizeHandle.width) / 3)

    // Figma "Frame 3": padding 8
    // (the border of the resize handle on the right, on the left in a right
    // to left layout: the side bar is then on the right of the window)
    readonly property real _handleBorderWidth: sidebarResizeHandle.visible ? sidebarResizeHandle.visualBorder.width : 0.0
    topPadding: VLCStyle.dp(8, VLCStyle.scale)
    leftPadding: VLCStyle.dp(8, VLCStyle.scale)
                 + (LayoutMirroring.enabled ? _handleBorderWidth : 0.0)
    rightPadding: VLCStyle.dp(8, VLCStyle.scale)
                  + (LayoutMirroring.enabled ? 0.0 : _handleBorderWidth)
    bottomPadding: VLCStyle.applicationVerticalMargin + VLCStyle.dp(8, VLCStyle.scale)

    safeAreaLeftMargin: VLCStyle.applicationHorizontalMargin

    useAcrylic: (VLCStyle.isScreenSmall ? (sidebar.state === "") : true) // See `694d51a7` for the reasoning.

    NavigationBarContextMenu {
        id: navigationBarContextMenu

        ctx: MainCtx

        model: sidebar.model

        onPageRequested: (uri) => {
            if (sidebar.view.isDefaulLoadedForPath([...uri]) ||
                History.exactMatch(History.viewPath, uri)) {
                sidebar.view.positionContentAtBeginning()
                return
            }

            History.push(uri)
        }
    }

    onItemClicked: (modelUri, item) => {
        console.assert(modelUri)

        console.assert(item)
        if ((sidebar.state !== 'expanded') && item.expandable) {
            // TODO: Investigate opening the menu on hover, if
            //       we switch to `Popup.Item` type of menus.
            // (next to the item, on the side of the content: its left
            // edge in a right to left layout)
            const mappedPos = item.mapToGlobal(sidebar.LayoutMirroring.enabled ? 0 : item.width, 0)
            navigationBarContextMenu.popup(item.index, mappedPos, !item.hovered)

            return
        }

        if (sidebar.view.isDefaulLoadedForPath([...modelUri]) ||
            !!modelUri.length && History.exactMatch(History.viewPath, modelUri)) {
            sidebar.view.positionContentAtBeginning()
            return
        }

        History.push(modelUri)
    }

    implicitWidth: Math.round(Helpers.clamp(MainCtx.navigationPanel.width, minimumWidth, maximumWidth))

    Navigation.parentItem: sidebar.mainDisplay
    Navigation.upItem: sidebar.toolbar
    Navigation.downItem: sidebar.updatePane
    // the content is on the left of the side bar in a right to left layout
    Navigation.leftItem: LayoutMirroring.enabled ? sidebar.view.currentItem : null
    Navigation.rightItem: LayoutMirroring.enabled ? null : sidebar.view.currentItem

    state: sidebar.panels.showNavigation ? "expanded" : ""

    onVisibleChanged: {
        if (!visible) {
            sidebar.view.focus = true
        }
    }

    Component.onCompleted: {
        Qt.callLater(() => { if (sidebarTransition) sidebarTransition.enabled = true })
    }

    states: State {
        name: "expanded"
        PropertyChanges {
            target: sidebar
            width: sidebar.implicitWidth
        }
    }

    transitions: Transition {
        id: sidebarTransition
        enabled: false

        from: ""; to: "expanded";
        reversible: true

        NumberAnimation {
            property: "width"
            duration: VLCStyle.duration_short
            easing.type: Easing.InOutSine
        }
    }

    PaneResizeHandle {
        id: sidebarResizeHandle

        parent: sidebar
        target: sidebar

        panelObject: MainCtx.navigationPanel
        accessibleName: qsTr("Resize the sidebar")
        atRight: true

        resizeHandle.visible: (sidebar.state === "expanded") && !VLCStyle.isScreenSmall
        visualBorder.visible: !sidebar.roundedCornerVisible

        minimumWidth: sidebar.minimumWidth
        maximumWidth: sidebar.maximumWidth

        anchors {
            top: parent.top
            bottom: parent.bottom
            right: parent.right
        }

    }
    Rectangle {
        id: smallScreenOverlay
        parent: sidebar.parent

        // overlay for smallscreens
        z: 2

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right

        height: parent.height - sidebar.mainDisplay.displayMargin

        visible: VLCStyle.isScreenSmall && (sidebar.playqueueShown || (sidebar.visible && (sidebar.state === "expanded")))
        color: "black"
        opacity: 0.4

        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            // every button: a right click went through the dimmed page and
            // opened the menu of what lay under it, beside the open queue
            acceptedButtons: Qt.AllButtons
            // and it keeps the press: a press moved over a dimmed card
            // started a drag of that card (its drag handler took the press
            // over), the card got selected and the queue stayed open
            preventStealing: true
            onClicked:  sidebar.panels.hideVisiblePanels()

            // Capture WheelEvents before they reach stackView
            onWheel: (wheel) => {
                wheel.accepted = true
            }
        }
    }

}
