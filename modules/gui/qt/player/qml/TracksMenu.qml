/*****************************************************************************
 * Copyright (C) 2020 VLC authors and VideoLAN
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
import QtQuick.Controls.impl as Impl

import VLC.Dialogs
import VLC.MainInterface
import VLC.Player
import VLC.Style
import VLC.Widgets as Widgets

T.Popup {
    id: root
    objectName: "tracksMenu"

    property int currentTab: 0
    readonly property var trackTabs: [
        { title: qsTr("Video"), icon: "qrc:///redesign/track-video.svg", activeIcon: "qrc:///redesign/track-video-active.svg", tab: 2 },
        { title: qsTr("Audio"), icon: "qrc:///redesign/track-audio.svg", activeIcon: "qrc:///redesign/track-audio-active.svg", tab: 1 },
    ].concat(subtitlesOffered
             ? [{ title: qsTr("Subtitles"), icon: "qrc:///redesign/track-subtitles.svg", activeIcon: "qrc:///redesign/track-subtitles-active.svg", tab: 0 }]
             : [])
    // Subtitles are for films and videos (here or cast to a TV): a live TV
    // channel or music has no Subtitles tab, unless it carries subtitle
    // tracks of its own (teletext, DVB, closed captions: then their choice only)
    readonly property bool subtitlesOffered: ((Player.hasVideoOutput || (Player.rendererManager.useRenderer
                                                                         && Player.rendererManager.rendererVideo
                                                                         && Player.videoTracks.count > 0))
                                              && !Iptv.playing)
                                             || Player.subtitleTracks.count > 0
    onSubtitlesOfferedChanged: if (!subtitlesOffered && currentTab === 0) currentTab = 1
    Component.onCompleted: if (!subtitlesOffered && currentTab === 0) currentTab = 1
    // The pictures of the tabs and the checks are drawn in #8F8F8F and the
    // default accent: tinted in the light theme and for the other accents
    readonly property color iconTint: VLCStyle.palette.isDark ? "transparent"
                                      : VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e")
    readonly property color accentTint: Qt.colorEqual(VLCStyle.redesign.accent, "#D37918") ? "transparent"
                                        : VLCStyle.redesign.accent

    function ensureVisible(item) {
        const top = item.mapToItem(scroll, 0, 0).y
        if (top < 0)
            scroll.contentY = Math.max(0, scroll.contentY + top)
        else if (top + item.height > scroll.height)
            scroll.contentY = Math.min(Math.max(0, scroll.contentHeight - scroll.height),
                                       scroll.contentY + top + item.height - scroll.height)
    }

    // wide enough for the languages and the subtitles side by side
    width: Math.min(VLCStyle.dp(600, VLCStyle.scale), parent ? parent.width : VLCStyle.dp(600, VLCStyle.scale))
    // (the room between the window's bar and the controls, two rows high in
    // a small window: the panel lay over the window's bar at 200 %)
    height: Math.min(VLCStyle.dp(560, VLCStyle.scale), parent ? Math.max(0, parent.height - VLCStyle.dp(140, VLCStyle.scale)) : VLCStyle.dp(560, VLCStyle.scale))
    padding: 0
    // see-through while the subtitles are moved or resized: they are
    // behind the menu
    opacity: subtitlePanel.adjusting ? 0.3 : 1
    Behavior on opacity { NumberAnimation { duration: VLCStyle.duration_short } }
    focus: true
    closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutside
    // a press outside only closes it, as a menu: the video under it does
    // not pause, the button pressed (its own included) does nothing more
    modal: true
    dim: false

    onOpened: {
        MainCtx.holdGlobalShortcuts(root, true)
        tabs.itemAt(currentTab === 3 ? 0 : 2 - currentTab).forceActiveFocus()
    }
    onClosed: MainCtx.holdGlobalShortcuts(root, false)

    background: Rectangle {
        color: VLCStyle.redesign.color(VLCStyle.redesign.windowBackground, "#c2c2c1")
        radius: VLCStyle.dp(6, VLCStyle.scale)
    }

    // the frame of the main window, over the content (which reaches the
    // card's edges): the card reads as a window over the interface
    readonly property Item _windowBorder: Widgets.RedesignWindowBorder {
        parent: root.background ? root.background.parent : null
        radius: VLCStyle.dp(6, VLCStyle.scale)
    }

    contentItem: ColumnLayout {
        // right to left (Hebrew, Arabic...): a popup is not under the
        // mirrored interface (the bar it opens from keeps its order)
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            spacing: 0
            Repeater {
                id: tabs
                model: root.trackTabs
                delegate: T.Button {
                    objectName: "tracksTab" + modelData.tab
                    Layout.fillWidth: true
                    implicitHeight: VLCStyle.dp(58, VLCStyle.scale)
                    focusPolicy: Qt.StrongFocus
                    Accessible.name: modelData.title
                    onClicked: root.currentTab = modelData.tab
                    background: Rectangle {
                        color: parent.hovered ? VLCStyle.redesign.color("#151515", "#b5b5b4") : "transparent"
                        Rectangle {
                            anchors.bottom: parent.bottom
                            anchors.horizontalCenter: parent.horizontalCenter
                            width: parent.width - VLCStyle.dp(24, VLCStyle.scale)
                            height: VLCStyle.dp(2, VLCStyle.scale)
                            color: root.currentTab === modelData.tab ? VLCStyle.redesign.accent : "transparent"
                        }
                    }
                    contentItem: RowLayout {
                        spacing: VLCStyle.dp(8, VLCStyle.scale)
                        Item { Layout.fillWidth: true }
                        Impl.ColorImage {
                            source: root.currentTab === modelData.tab ? modelData.activeIcon : modelData.icon
                            color: root.currentTab === modelData.tab ? root.accentTint : root.iconTint
                            visible: root.width >= VLCStyle.dp(320, VLCStyle.scale)
                            sourceSize.width: VLCStyle.dp(24, VLCStyle.scale)
                            sourceSize.height: VLCStyle.dp(24, VLCStyle.scale)
                            Layout.preferredWidth: VLCStyle.dp(24, VLCStyle.scale)
                            Layout.preferredHeight: VLCStyle.dp(24, VLCStyle.scale)
                        }
                        Text {
                            // its whole name first, the spacers around it
                            // get what is left (filling, it got a third of
                            // the room with them: "Subtitl…" in a wide
                            // tab); narrower than its name (a translation
                            // in a small window): elided, named by the tab
                            Layout.preferredWidth: implicitWidth
                            Layout.minimumWidth: 0
                            elide: Text.ElideRight
                            textFormat: Text.PlainText
                            text: modelData.title
                            color: root.currentTab === modelData.tab ? VLCStyle.redesign.accent
                                                                     : VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e")
                            font.family: VLCStyle.redesign.fontFamily
                            font.pixelSize: VLCStyle.dp(14, VLCStyle.scale)
                        }
                        Item { Layout.fillWidth: true }
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: VLCStyle.dp(1, VLCStyle.scale)
            color: VLCStyle.redesign.color(VLCStyle.redesign.separator, "#9c9c9b")
        }

        Flickable {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.leftMargin: VLCStyle.dp(12, VLCStyle.scale)
            Layout.rightMargin: VLCStyle.dp(12, VLCStyle.scale)
            clip: true
            contentHeight: page.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            // (the panel scrolls: its body fades under the edge it goes on
            // under, where a row of buttons looked cut by the footer)
            Widgets.ScrollHint {
                view: scroll
                surface: VLCStyle.redesign.color(VLCStyle.redesign.windowBackground, "#c2c2c1")
            }

            ColumnLayout {
                id: page
                width: scroll.width
                spacing: VLCStyle.dp(12, VLCStyle.scale)

                SubtitleTracksPanel {
                    id: subtitlePanel
                    visible: root.currentTab === 0
                    Layout.fillWidth: true
                    reveal: root.ensureVisible
                    // (no exit transition on this menu: "closed" must come
                    // before the dialog opens, or the button taking the
                    // keyboard back (LangButton) takes it out of the dialog)
                    onDialogRequested: root.close()
                }

                ColumnLayout {
                    visible: root.currentTab === 1
                    Layout.fillWidth: true
                    spacing: VLCStyle.dp(8, VLCStyle.scale)

                    SectionTitle { text: qsTr("Embedded Tracks") }
                    TrackRow {
                        objectName: "audioOffButton"
                        Layout.fillWidth: true
                        text: qsTr("None")
                        checked: {
                            for (let i = 0; i < audioRows.count; ++i) {
                                const row = audioRows.itemAt(i)
                                if (row && row.checked)
                                    return false
                            }
                            return true
                        }
                        onClicked: {
                            for (let i = 0; i < audioRows.count; ++i) {
                                const row = audioRows.itemAt(i)
                                if (row && row.checked)
                                    row.disable()
                            }
                        }
                    }
                    EmptyLabel {
                        visible: Player.audioTracks.count === 0
                        text: qsTr("No audio tracks in this media")
                    }
                    Repeater {
                        id: audioRows
                        model: Player.audioTracks
                        delegate: TrackChoice {
                            objectName: "audioTrack" + index
                            Layout.fillWidth: true
                            allowOff: true
                        }
                    }
                    SectionDivider { }
                    RowLayout {
                        Layout.fillWidth: true

                        SectionTitle {
                            Layout.fillWidth: true
                            text: qsTr("Output Device")
                        }

                        T.Button {
                            id: refreshDevices
                            objectName: "refreshOutputDevices"
                            implicitWidth: VLCStyle.dp(32, VLCStyle.scale)
                            implicitHeight: VLCStyle.dp(32, VLCStyle.scale)
                            focusPolicy: Qt.StrongFocus
                            Accessible.name: qsTr("Refresh output devices")
                            T.ToolTip.visible: hovered
                            T.ToolTip.text: Accessible.name
                            T.ToolTip.delay: VLCStyle.delayToolTipAppear
                            onActiveFocusChanged: if (activeFocus) root.ensureVisible(this)
                            onClicked: Player.audioDevices.refresh()
                            background: Rectangle {
                                radius: VLCStyle.redesign.controlRadius
                                color: refreshDevices.hovered || refreshDevices.down
                                       ? VLCStyle.redesign.color(VLCStyle.redesign.controlHoverBackground, "#9c9c9b")
                                       : "transparent"
                                border.width: refreshDevices.visualFocus ? 1 : 0
                                border.color: VLCStyle.redesign.focusColor
                            }
                            contentItem: Image {
                                source: "qrc:///redesign/icons/refresh/default.svg"
                                sourceSize: Qt.size(VLCStyle.redesign.iconSize, VLCStyle.redesign.iconSize)
                                fillMode: Image.Pad
                            }
                        }
                    }
                    EmptyLabel {
                        visible: outputRows.count === 0
                        text: qsTr("No output device available")
                    }
                    Repeater {
                        id: outputRows
                        model: Player.audioDevices
                        delegate: TrackChoice {
                            objectName: "outputDevice" + index
                            Layout.fillWidth: true
                        }
                    }
                    SectionDivider { }
                    DelayControl {
                        objectName: "audioDelayControl"
                        Layout.fillWidth: true
                        title: qsTr("Audio delay")
                        value: Player.audioDelayMS
                        onRequested: (ms) => Player.audioDelayMS = ms
                    }
                }

                ColumnLayout {
                    visible: root.currentTab === 2
                    Layout.fillWidth: true
                    spacing: VLCStyle.dp(8, VLCStyle.scale)

                    SectionTitle { text: qsTr("Embedded Tracks") }
                    TrackRow {
                        objectName: "videoOffButton"
                        Layout.fillWidth: true
                        visible: Player.videoTracks.count > 0
                        text: qsTr("None")
                        checked: {
                            for (let i = 0; i < videoRows.count; ++i) {
                                const row = videoRows.itemAt(i)
                                if (row && row.checked)
                                    return false
                            }
                            return true
                        }
                        onClicked: {
                            for (let i = 0; i < videoRows.count; ++i) {
                                const row = videoRows.itemAt(i)
                                if (row && row.checked)
                                    row.disable()
                            }
                        }
                    }
                    EmptyLabel {
                        visible: Player.videoTracks.count === 0
                        text: qsTr("No video tracks in this media")
                    }
                    Repeater {
                        id: videoRows
                        model: Player.videoTracks
                        delegate: TrackChoice {
                            objectName: "videoTrack" + index
                            Layout.fillWidth: true
                        }
                    }
                }

                ColumnLayout {
                    visible: root.currentTab === 3
                    Layout.fillWidth: true
                    spacing: VLCStyle.dp(8, VLCStyle.scale)

                    SectionTitle { text: qsTr("Playback speed") }
                    EmptyLabel { text: qsTr("Current: %1×").arg(Number(Player.rate).toFixed(2)) }
                    Flow {
                        Layout.fillWidth: true
                        spacing: VLCStyle.dp(6, VLCStyle.scale)
                        Repeater {
                            model: [0.5, 0.75, 1, 1.25, 1.5, 2]
                            delegate: PanelButton {
                                objectName: "speed" + modelData
                                text: modelData + "×"
                                enabled: Player.ratechangable
                                checked: Math.abs(Player.rate - modelData) < 0.01
                                onClicked: Player.rate = modelData
                            }
                        }
                    }
                    EmptyLabel {
                        visible: !Player.ratechangable
                        text: qsTr("Speed cannot be changed for this media")
                    }
                    SectionTitle { text: qsTr("Chapters") }
                    EmptyLabel {
                        visible: Player.chapters.count === 0
                        text: qsTr("No chapters in this media")
                    }
                    Repeater {
                        model: Player.chapters
                        delegate: PanelButton {
                            objectName: "chapter" + index
                            Layout.fillWidth: true
                            text: model.display
                            checked: model.checked
                            onClicked: Player.chapters.selectChapter(index)
                        }
                    }
                    SectionTitle { text: qsTr("Bookmarks") }
                    PanelButton {
                        objectName: "manageBookmarksButton"
                        Layout.fillWidth: true
                        text: qsTr("Manage bookmarks…")
                        enabled: MainCtx.mediaLibraryAvailable
                        onClicked: DialogsProvider.bookmarksDialog()
                    }
                    EmptyLabel {
                        visible: !MainCtx.mediaLibraryAvailable
                        text: qsTr("Bookmarks require the media library")
                    }
                }
            }
        }

        Rectangle {
            Layout.fillWidth: true
            height: VLCStyle.dp(1, VLCStyle.scale)
            color: VLCStyle.redesign.color(VLCStyle.redesign.separator, "#9c9c9b")
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: VLCStyle.dp(12, VLCStyle.scale)
            Layout.rightMargin: VLCStyle.dp(12, VLCStyle.scale)
            Layout.bottomMargin: VLCStyle.dp(8, VLCStyle.scale)
            spacing: VLCStyle.dp(8, VLCStyle.scale)

            FooterButton {
                objectName: "playbackFooterButton"
                text: qsTr("Playback")
                selected: root.currentTab === 3
                onClicked: root.currentTab = 3
            }
            Item { Layout.fillWidth: true }
            // the settings of what the tab is about; this menu closes
            FooterButton {
                objectName: "showPreferencesButton"
                text: qsTr("Show Preferences")
                onClicked: {
                    const page = { 0: "subtitles", 1: "audio", 2: "video", 3: "playback" }[root.currentTab]
                    root.close()
                    DialogsProvider.prefsDialogSection(page || "general")
                }
            }
        }
    }

    component FooterButton: T.Button {
        implicitWidth: implicitContentWidth
        property bool selected: false
        implicitHeight: VLCStyle.dp(36, VLCStyle.scale)
        focusPolicy: Qt.StrongFocus
        background: Rectangle {
            color: parent.hovered || parent.activeFocus ? VLCStyle.redesign.color("#151515", "#b5b5b4") : "transparent"
            radius: VLCStyle.dp(4, VLCStyle.scale)
        }
        contentItem: Text {
            textFormat: Text.PlainText
            text: parent.text
            color: parent.selected ? VLCStyle.redesign.accent : VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e")
            verticalAlignment: Text.AlignVCenter
            leftPadding: VLCStyle.dp(8, VLCStyle.scale)
            rightPadding: VLCStyle.dp(8, VLCStyle.scale)
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: VLCStyle.dp(13, VLCStyle.scale)
        }
    }

    component PanelButton: T.Button {
        implicitHeight: VLCStyle.dp(34, VLCStyle.scale)
        // wider for a longer word (a translation)
        implicitWidth: Math.max(VLCStyle.dp(62, VLCStyle.scale),
                                Math.ceil(implicitContentWidth) + 2 * VLCStyle.dp(8, VLCStyle.scale))
        focusPolicy: Qt.StrongFocus
        onActiveFocusChanged: if (activeFocus) root.ensureVisible(this)
        background: Rectangle {
            color: parent.checked ? VLCStyle.redesign.color(VLCStyle.redesign.accentBackground, "#dedede")
                 : parent.hovered || parent.activeFocus ? VLCStyle.redesign.color(VLCStyle.redesign.controlHoverBackground, "#9c9c9b")
                 : "transparent"
            border.width: VLCStyle.dp(1, VLCStyle.scale)
            border.color: parent.activeFocus ? VLCStyle.redesign.focusColor : VLCStyle.redesign.color(VLCStyle.redesign.border, "#8e8e8d")
            radius: VLCStyle.dp(4, VLCStyle.scale)
        }
        contentItem: Text {
            textFormat: Text.PlainText
            text: parent.text
            color: parent.checked ? VLCStyle.redesign.accent : VLCStyle.redesign.color(VLCStyle.redesign.textPrimary, "#2e2e2e")
            verticalAlignment: Text.AlignVCenter
            horizontalAlignment: Text.AlignHCenter
            elide: Text.ElideRight
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: VLCStyle.dp(12, VLCStyle.scale)
        }
    }

    // (the texts from the start of the line: the right in a right to left
    // layout)
    component SectionTitle: Text {
        color: VLCStyle.redesign.tinted("#6B6B6B")
        horizontalAlignment: Text.AlignLeft
        elide: Text.ElideRight
        font.family: VLCStyle.redesign.fontFamily
        font.pixelSize: VLCStyle.dp(14, VLCStyle.scale)
    }

    component SectionDivider: Rectangle {
        Layout.fillWidth: true
        implicitHeight: VLCStyle.dp(1, VLCStyle.scale)
        color: VLCStyle.redesign.color(VLCStyle.redesign.separator, "#9c9c9b")
    }

    component EmptyLabel: Text {
        Layout.fillWidth: true
        color: VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e")
        horizontalAlignment: Text.AlignLeft
        wrapMode: Text.WordWrap
        font.family: VLCStyle.redesign.fontFamily
        font.pixelSize: VLCStyle.dp(12, VLCStyle.scale)
    }

    component TrackRow: T.Button {
        implicitHeight: VLCStyle.dp(40, VLCStyle.scale)
        focusPolicy: Qt.StrongFocus
        onActiveFocusChanged: if (activeFocus) root.ensureVisible(this)
        background: Rectangle {
            color: parent.hovered || parent.activeFocus ? VLCStyle.redesign.color("#151515", "#b5b5b4") : "transparent"
            radius: VLCStyle.dp(4, VLCStyle.scale)
        }
        contentItem: Item {
            Impl.ColorImage {
                // drawn at the size shown (an SVG: sharp at any scale and zoom)
                sourceSize: Qt.size(width, height)
                smooth: !VLCStyle.redesign.svgExact(width, height, Screen.devicePixelRatio)
                anchors.left: parent.left
                anchors.leftMargin: VLCStyle.dp(12, VLCStyle.scale)
                anchors.verticalCenter: parent.verticalCenter
                source: "qrc:///redesign/track-check-active.svg"
                color: root.accentTint
                visible: parent.parent.checked
                width: VLCStyle.dp(24, VLCStyle.scale)
                height: width
            }
            Text {
                anchors.left: parent.left
                anchors.leftMargin: VLCStyle.dp(40, VLCStyle.scale)
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                textFormat: Text.PlainText
                text: parent.parent.text
                color: VLCStyle.redesign.color(VLCStyle.redesign.textSecondary, "#4d4d4d")
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignLeft
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: VLCStyle.dp(14, VLCStyle.scale)
            }
        }
    }

    component TrackChoice: TrackRow {
        property bool allowOff: false
        function disable() { model.checked = false }

        text: model.display
        checked: model.checked
        onClicked: model.checked = allowOff ? !model.checked : true
    }

    component DelayControl: ColumnLayout {
        property string title
        property int value
        signal requested(int ms)
        spacing: VLCStyle.dp(4, VLCStyle.scale)

        Text {
            textFormat: Text.PlainText
            text: title
            color: VLCStyle.redesign.color(VLCStyle.redesign.textPrimary, "#2e2e2e")
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignLeft
            elide: Text.ElideRight
            font.pixelSize: VLCStyle.dp(12, VLCStyle.scale)
        }
        Flow {
            Layout.fillWidth: true
            spacing: VLCStyle.dp(4, VLCStyle.scale)
            PanelButton {
                text: "−50"
                onClicked: requested(Math.max(-10000, value - 50))
            }
            Text {
                textFormat: Text.PlainText
                text: qsTr("%1 ms").arg(value)
                color: VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e")
                width: VLCStyle.dp(64, VLCStyle.scale)
                height: VLCStyle.dp(34, VLCStyle.scale)
                verticalAlignment: Text.AlignVCenter
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: VLCStyle.dp(12, VLCStyle.scale)
            }
            PanelButton {
                text: "+50"
                onClicked: requested(Math.min(10000, value + 50))
            }
            PanelButton {
                text: qsTr("Reset")
                onClicked: requested(0)
            }
        }
    }
}
