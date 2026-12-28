/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * ( at your option ) any later version.
 *****************************************************************************/
import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import QtQuick.Controls.impl as Impl

import VLC.MainInterface
import VLC.MediaLibrary
import VLC.Player
import VLC.Style
import VLC.Util
import VLC.Widgets as Widgets
import VLC.Network as Network

// Figma "Add Subtitles to Playlist/Folder" (1911:7545 a folder, 1919:9278
// OpenSubtitles, and a file): 1048 x 800, "Dark/BG/B1" (#0E0E0E 95 %). The
// title bar holds the target ("To This Folder"), the origin ("From
// Computer") and the folder of the subtitles (or the search and its
// language), 200 / 200 / the rest, 10 apart, 34 high (#151515, radius 6).
// A folder lists its media (30 from the left, rows of 24 every 40) joined
// by a dashed line to the file of the same name (rows of 36, 20 + 8 from
// the middle); a file lists the files named after it, checked ones on
// #090909 with the accent check.
Widgets.RedesignDialog {
    id: root
    objectName: "subtitleAssociationsDialog"

    // what the dialog was opened for: 0 a file, 1 a folder, 2 a playlist
    // (named by a binding: it follows a change of the language)
    property int _targetType: 0
    readonly property string targetKind: _targetType === 1 ? qsTr("To This Folder")
                                       : _targetType === 2 ? qsTr("To This Playlist")
                                       : qsTr("To This File")
    // audio files (the folder menu's "Edit Audio Tracks"): from the computer
    property bool audio: false
    // 0 the computer, 1 a link, 2 the internet: OpenSubtitles (its account)
    // for one media, the services of the player for several (batch)
    property int originIndex: 0
    readonly property bool online: originIndex === 2 && singleMedia
    readonly property bool singleMedia: associations.destinations.length === 1
    // a folder, a season or a playlist: each of its videos searched as the
    // player searches the one playing, the subtitles chosen linked to it
    readonly property bool batchMode: originIndex === 2 && !singleMedia && !audio
    // (OpenSubtitles' search is of one media, the batch of several)
    onSingleMediaChanged: if (originIndex === 2) originIndex = 0
    // the videos of the target: searched again when it changes
    readonly property string _destinationKey: associations.destinations.map(destination => String(destination.url)).join("\n")
    on_DestinationKeyChanged: if (batchMode) batch.start(associations.destinations)
    onBatchModeChanged: {
        if (batchMode)
            batch.start(associations.destinations)
        else
            batch.cancel()
    }
    // what the downloads ended with, when some failed (else it closes)
    property string _batchResult: ""
    // "The_Wand_S01E01.mp4" searched as "The Wand S01E01"
    readonly property string mediaQuery: associations.destinations.length === 1
        ? String(associations.destinations[0].label).replace(/\.[^.]*$/, "").replace(/[_.]+/g, " ").trim()
        : ""
    // the result of OpenSubtitles chosen
    property int onlineSelection: -1
    property bool _saveAfterDownload: false

    readonly property bool readyToSave: {
        if (associations.busy || service.busy)
            return false
        if (root.batchMode)
            return batch.chosenCount > 0 && !batch.downloading
        if (root.online)
            return onlineSelection >= 0 && root.singleMedia
        const rows = associations.sources
        for (let i = 0; i < rows.length; ++i) {
            if (rows[i].destination >= 0)
                return true
        }
        return false
    }

    Theme.colorSet: Theme.Window
    Theme.palette: VLCStyle.palette

    title: root.audio ? qsTr("Add Audio Tracks") : qsTr("Add Subtitles")
    cardColor: VLCStyle.redesign.color("#0F0F0F", "#c2c2c1")
    preferredWidth: VLCStyle.dp(1048, VLCStyle.scale)
    bodyHeight: VLCStyle.dp(632, VLCStyle.scale)
    bodyHorizontalPadding: 0
    bodyVerticalPadding: 0
    // "Download 12": the subtitles chosen for the videos
    acceptText: root.batchMode ? qsTr("Download %1").arg(batch.chosenCount) : qsTr("Save")
    acceptEnabled: readyToSave
    // the dialog closes once saved
    closeOnAccept: false
    closePolicy: associations.busy || batch.downloading ? T.Popup.NoAutoClose : T.Popup.CloseOnEscape

    function openFor(itemId) {
        const serialized = itemId.toString()
        _targetType = serialized.startsWith("VLC_ML_PARENT_FOLDER") ? 1
                    : serialized.startsWith("VLC_ML_PARENT_PLAYLIST") ? 2
                    : 0
        originIndex = 0
        associations.open(itemId)
        open()
    }

    function openForUrl(url) {
        _targetType = 0
        originIndex = 0
        associations.openUrl(url)
        open()
    }

    function openForFolderUrl(url) {
        _targetType = 1
        originIndex = 0
        associations.openFolderUrl(url)
        open()
    }

    onAccepted: {
        if (root.batchMode) {
            root._batchResult = ""
            batch.download()
        } else if (root.online) {
            root._saveAfterDownload = true
            service.download(root.onlineSelection, apiKeyField.text, usernameField.text, passwordField.text)
        } else {
            associations.save()
        }
    }

    // The OpenSubtitles.com account: the one of the subtitle services
    // (Settings, Subtitles: one key for both), kept as they keep it
    // (SubtitleSearch::setCredentials: on Windows sealed for this user)
    onAboutToShow: {
        const account = SubtitleFinder.serviceCredentials("opensubtitlescom")
        apiKeyField.text = account.key
        usernameField.text = account.username
        passwordField.text = account.password
    }

    onClosed: {
        _saveAfterDownload = false
        associations.cancel()
        service.cancel()
        // (the searches and downloads going on stopped)
        batch.cancel()
        root._batchResult = ""
        SubtitleFinder.setServiceCredentials("opensubtitlescom", { key: apiKeyField.text, username: usernameField.text,
                                                                 password: passwordField.text, email: "" })
        onlineSelection = -1
    }

    MLSubtitleAssociations {
        id: associations
        ml: MediaLib
        audio: root.audio
        onSaved: root.close()
        onChanged: {
            // the file of OpenSubtitles downloaded: saved for the media
            if (root._saveAfterDownload && !busy) {
                root._saveAfterDownload = false
                if (error.length === 0)
                    save()
            }
        }
    }

    MLSubtitleBatch {
        id: batch
        ml: MediaLib
        finder: SubtitleFinder
        // all linked: done; else what failed stays in the list
        onFinished: (linked, failed) => {
            if (failed === 0 && linked > 0)
                root.close()
            else
                root._batchResult = linked > 0 ? qsTr("%1 linked, %2 failed.").arg(linked).arg(failed)
                                                : qsTr("Nothing was linked: %1 failed.").arg(failed)
        }
    }

    MLOpenSubtitles {
        id: service
        onFileReady: (url, filename) => associations.addLinkWithName(url, filename)
        onChanged: if (error.length > 0) root._saveAfterDownload = false
    }

    Connections {
        target: associations
        function onTargetsChanged() { targetPicker.currentIndex = associations.selectedTarget }
    }

    // the address of the folder of the subtitles, as the folder pages show
    // it ("Videos / Shows / The Wand / S01")
    Network.MLFoldersModel {
        id: libraryFolders
        ctx: MainCtx
    }
    Instantiator {
        id: libraryFolderUrls
        model: libraryFolders
        delegate: QtObject {
            required property var url
        }
    }
    readonly property string folderPath: {
        // (a path can hold bytes that are not valid UTF-8: kept as written)
        const decoded = (text) => { try { return decodeURIComponent(text) } catch (e) { return text } }
        const parts = decoded(String(associations.folder).replace(/^file:\/\/\/?/, ""))
                          .split("/").filter(part => part.length > 0)
        if (parts.length === 0)
            return ""
        let depth = 0
        for (let i = 0; i < libraryFolderUrls.count; ++i) {
            const entry = libraryFolderUrls.objectAt(i)
            if (!entry)
                continue
            const entryParts = decoded(String(entry.url).replace(/^file:\/\/\/?/, ""))
                                   .split("/").filter(part => part.length > 0)
            if (entryParts.length >= parts.length || entryParts.length <= depth)
                continue
            if (entryParts.every((part, j) => part.toLowerCase() === parts[j].toLowerCase()))
                depth = entryParts.length
        }
        // the section as the folder pages name it (FolderDisplay): Music for
        // a folder of music, else Videos
        const destinations = associations.destinations
        const music = destinations.length > 0 && destinations.every(destination =>
            /\.(aac|aiff?|alac|ape|flac|m4a|mka|mp3|oga|ogg|opus|wav|wma)$/i.test(String(destination.label)))
        const shown = depth > 0 ? [music ? qsTr("Music") : qsTr("Videos")].concat(parts.slice(depth))
                                : parts.slice(-3)
        // right to left: from the right, the names in Latin letters too (a
        // right-to-left mark at each separator keeps them from reading as
        // one left-to-right run)
        if (Qt.application.layoutDirection === Qt.RightToLeft) {
            const rlm = String.fromCharCode(0x200F)
            return rlm + shown.join(" " + rlm + "/ ")
        }
        return shown.join(" / ")
    }

    readonly property var languages: [
        { label: qsTr("English"), code: "en" }, { label: qsTr("French"), code: "fr" },
        { label: qsTr("German"), code: "de" }, { label: qsTr("Spanish"), code: "es" },
        { label: qsTr("Italian"), code: "it" }, { label: qsTr("Portuguese"), code: "pt" },
        { label: qsTr("Dutch"), code: "nl" }, { label: qsTr("Russian"), code: "ru" },
        { label: qsTr("Japanese"), code: "ja" }, { label: qsTr("Chinese"), code: "zh" },
        { label: qsTr("Korean"), code: "ko" }, { label: qsTr("Arabic"), code: "ar" },
        { label: qsTr("Hebrew"), code: "he" }
    ]

    // ---- components of the design --------------------------------------

    // a line of Inter 14 centred in its box as Figma does
    component CenteredText: Text {
        id: centeredText
        // (file names: one with "<" and ">" in it, possible on Linux and macOS, is not markup)
        textFormat: Text.PlainText
        // the box the (first) line is centred in
        property real boxHeight: height
        // from the start of the line (the right in a right to left layout)
        horizontalAlignment: Text.AlignLeft
        verticalAlignment: Text.AlignTop
        elide: Text.ElideRight
        font.family: VLCStyle.redesign.fontFamily
        font.pixelSize: VLCStyle.dp(14, VLCStyle.scale)
        color: VLCStyle.redesign.color("#969696", "#4d4d4d")
        topPadding: VLCStyle.redesign.textBaseline(Math.round((boxHeight - Math.round(1.2109375 * font.pixelSize)) / 2),
                                                   font.pixelSize) - centeredMetrics.ascent
        FontMetrics {
            id: centeredMetrics
            font: centeredText.font
        }
    }

    // Figma "target" (the dropdowns of the title bar): 200 x 34, #151515,
    // radius 6, padding 5 / 8 / 5 / 12, the text and the chevron
    component HeaderDropdown: T.ComboBox {
        id: dropdown

        property string shownText: displayText
        // the list under it: as wide (at least), from its start; wider and
        // from its end for the long names of the batch's subtitles
        property real popupWidth: VLCStyle.dp(200, VLCStyle.scale)
        property bool popupFromEnd: false

        Layout.preferredWidth: VLCStyle.dp(200, VLCStyle.scale)
        Layout.preferredHeight: VLCStyle.dp(34, VLCStyle.scale)
        textRole: "label"
        // (a target chosen while downloading would save, then cancel it)
        enabled: !associations.busy && !service.busy && !batch.downloading
        font.family: VLCStyle.redesign.fontFamily
        font.pixelSize: VLCStyle.dp(14, VLCStyle.scale)
        // the chevron at the end: on the left in a right to left layout
        leftPadding: LayoutMirroring.enabled ? VLCStyle.dp(8 + 24, VLCStyle.scale) : VLCStyle.dp(12, VLCStyle.scale)
        rightPadding: LayoutMirroring.enabled ? VLCStyle.dp(12, VLCStyle.scale) : VLCStyle.dp(8 + 24, VLCStyle.scale)

        // a longer text (a translation) elided: in full under the pointer
        T.ToolTip.visible: hovered && !popup.visible && contentItem.truncated
        T.ToolTip.text: shownText
        T.ToolTip.delay: 650

        background: Rectangle {
            radius: VLCStyle.dp(6, VLCStyle.scale)
            color: dropdown.hovered || dropdown.popup.visible ? VLCStyle.redesign.color("#1B1B1B", "#ababaa")
                                                              : VLCStyle.redesign.color("#151515", "#b5b5b4")
            border.width: dropdown.visualFocus ? 1 : 0
            border.color: VLCStyle.redesign.focusColor
        }
        contentItem: CenteredText {
            text: dropdown.shownText
        }
        indicator: Image {
            x: LayoutMirroring.enabled ? VLCStyle.dp(8, VLCStyle.scale)
                                       : dropdown.width - VLCStyle.dp(8, VLCStyle.scale) - width
            y: Math.round((dropdown.height - height) / 2)
            width: VLCStyle.redesign.iconSize
            height: width
            sourceSize: Qt.size(width, height)
            source: "qrc:///redesign/icons/chevron-down/default.svg"
            smooth: !VLCStyle.redesign.svgExact(width, height, Screen.devicePixelRatio)
            rotation: dropdown.popup.visible ? 180 : 0
        }
        delegate: T.ItemDelegate {
            required property var modelData
            required property int index

            width: ListView.view ? ListView.view.width : dropdown.width
            implicitHeight: VLCStyle.dp(32, VLCStyle.scale)
            leftPadding: VLCStyle.dp(12, VLCStyle.scale)
            rightPadding: VLCStyle.dp(12, VLCStyle.scale)
            highlighted: dropdown.highlightedIndex === index
            // (the row draws its own text: the name an assistive tool reads)
            Accessible.name: contentItem.text
            Accessible.selected: index === dropdown.currentIndex

            contentItem: CenteredText {
                text: modelData[dropdown.textRole] !== undefined ? modelData[dropdown.textRole] : modelData
                color: index === dropdown.currentIndex ? VLCStyle.redesign.accent
                                                       : VLCStyle.redesign.color("#8F8F8F", "#2e2e2e")
            }
            background: Rectangle {
                radius: VLCStyle.dp(4, VLCStyle.scale)
                color: parent.highlighted || parent.hovered ? VLCStyle.redesign.color("#222222", "#9c9c9b") : "transparent"
            }
        }
        popup: T.Popup {
            // under the box, from its end in a right to left layout
            x: dropdown.mirrored !== dropdown.popupFromEnd ? dropdown.width - width : 0
            y: dropdown.height + VLCStyle.dp(4, VLCStyle.scale)
            width: Math.max(dropdown.width, dropdown.popupWidth)
            implicitHeight: Math.min(contentItem.implicitHeight + topPadding + bottomPadding,
                                     VLCStyle.dp(32 * 10 + 4, VLCStyle.scale))
            padding: VLCStyle.dp(2, VLCStyle.scale)

            contentItem: Item {
                implicitWidth: popupList.implicitWidth
                implicitHeight: popupList.implicitHeight

                ListView {
                    id: popupList
                    anchors.fill: parent
                    // a popup is not under the mirrored interface: its rows
                    // mirror from here
                    LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
                    LayoutMirroring.childrenInherit: true
                    clip: true
                    implicitHeight: contentHeight
                    model: dropdown.popup.visible ? dropdown.delegateModel : null
                    currentIndex: dropdown.highlightedIndex
                    boundsBehavior: Flickable.StopAtBounds
                }

                // the wheel moves it by whole rows
                Widgets.RowSnapWheel {
                    anchors.fill: popupList
                    view: popupList
                }
            }
            background: Rectangle {
                radius: VLCStyle.dp(6, VLCStyle.scale)
                color: VLCStyle.redesign.color("#191919", "#ababaa")
                // the frame of the main window
                border.width: 1
                border.color: VLCStyle.redesign.color(VLCStyle.redesign.windowBorder)
            }
        }
    }

    // Figma "Frame 122": #151515, radius 6, padding 5 / 8, the icon and
    // what follows 10 apart
    component HeaderField: Rectangle {
        property alias iconSource: fieldIcon.source
        default property alias content: fieldContent.data

        Layout.preferredHeight: VLCStyle.dp(34, VLCStyle.scale)
        radius: VLCStyle.dp(6, VLCStyle.scale)
        color: VLCStyle.redesign.color("#151515", "#b5b5b4")

        // (anchored: from the right in a right to left layout)
        Image {
            id: fieldIcon
            anchors.left: parent.left
            anchors.leftMargin: VLCStyle.dp(8, VLCStyle.scale)
            y: VLCStyle.dp(5, VLCStyle.scale)
            width: VLCStyle.redesign.iconSize
            height: width
            sourceSize: Qt.size(width, height)
            smooth: false
        }
        Item {
            id: fieldContent
            anchors.left: fieldIcon.right
            anchors.leftMargin: VLCStyle.dp(10, VLCStyle.scale)
            anchors.right: parent.right
            anchors.rightMargin: VLCStyle.dp(8, VLCStyle.scale)
            height: parent.height
        }
    }

    // a text typed in a field of the title bar
    component HeaderInput: TextInput {
        id: headerInput

        property string placeholderText

        // (its placeholder is drawn below, so a screen reader is told what it is for)
        Accessible.role: Accessible.EditableText
        Accessible.name: placeholderText

        anchors.fill: parent
        // from the start of the field (the right in a right to left layout)
        horizontalAlignment: TextInput.AlignLeft
        verticalAlignment: TextInput.AlignTop
        topPadding: VLCStyle.redesign.textBaseline(Math.round((height - Math.round(1.2109375 * font.pixelSize)) / 2),
                                                   font.pixelSize) - inputMetrics.ascent
        clip: true
        selectByMouse: true
        enabled: !associations.busy
        color: VLCStyle.redesign.color("#969696", "#4d4d4d")
        selectionColor: VLCStyle.redesign.selectionBackground
        selectedTextColor: VLCStyle.redesign.highContrast ? VLCStyle.redesign.highlightedText
                           : "white"
        font.family: VLCStyle.redesign.fontFamily
        font.pixelSize: VLCStyle.dp(14, VLCStyle.scale)
        FontMetrics {
            id: inputMetrics
            font: headerInput.font
        }
        Text {
            y: headerInput.topPadding
            width: parent.width
            visible: headerInput.length === 0 && !headerInput.activeFocus
            text: headerInput.placeholderText
            color: VLCStyle.redesign.color(VLCStyle.redesign.textDisabled, "#929291")
            font: headerInput.font
            horizontalAlignment: Text.AlignLeft
            elide: Text.ElideRight
        }
    }

    // the subtitle and video icons of the lists, "Dark/FG/A3" (#6B6B6B)
    component DimIcon: Image {
        width: VLCStyle.redesign.iconSize
        height: width
        sourceSize: Qt.size(width, height)
        smooth: false
    }

    // Figma "Vector 77": 1 px "Dark/Divider/Bright" (#373737), dashes of 8
    // spread on the line (half dashes at its ends), centred on y: half on
    // two lines of pixels
    component DashedLine: Item {
        id: dashedLine
        readonly property real period: VLCStyle.dp(16, VLCStyle.scale)
        readonly property int count: Math.max(1, Math.round(width / period))
        readonly property real step: width / count
        height: VLCStyle.dp(2, VLCStyle.scale)
        clip: true
        Repeater {
            model: dashedLine.width > 0 ? dashedLine.count + 1 : 0
            delegate: Rectangle {
                required property int index
                readonly property real start: Math.max(0, index * dashedLine.step - dashedLine.step / 4)
                readonly property real end: Math.min(dashedLine.width, index * dashedLine.step + dashedLine.step / 4)
                x: Math.round(start)
                width: Math.max(1, Math.round(end) - x)
                height: dashedLine.height
                color: VLCStyle.redesign.color(Qt.rgba(55 / 255, 55 / 255, 55 / 255, 0.5), "#80666666")
            }
        }
    }

    // a file of the lists (rows of 36): the icon at 8, the name 14 after,
    // checked on #090909 (radius 6) with the accent check 8 from the end
    component FileRow: T.AbstractButton {
        id: fileRow

        property string label
        // checked: saved (AbstractButton.checked is final)
        property bool selected: false
        property bool showCheck: true
        // a file left out (a folder's media without subtitles)
        property bool dimmed: false

        height: VLCStyle.dp(36, VLCStyle.scale)
        hoverEnabled: true

        background: Rectangle {
            radius: VLCStyle.dp(6, VLCStyle.scale)
            color: fileRow.selected ? VLCStyle.redesign.color("#090909", "#dedede")
                 : fileRow.hovered ? VLCStyle.redesign.color("#141414", "#b8b8b7")
                 : "transparent"
            border.width: fileRow.visualFocus ? 1 : 0
            border.color: VLCStyle.redesign.focusColor
        }
        // (the icon and the check anchored: mirrored in a right to left
        // layout; the name as far from both ends)
        contentItem: Item {
            DimIcon {
                anchors.left: parent.left
                anchors.leftMargin: VLCStyle.dp(8, VLCStyle.scale)
                y: VLCStyle.dp(6, VLCStyle.scale)
                source: root.audio ? "qrc:///redesign/icons/spectrum/dim.svg"
                                   : "qrc:///redesign/icons/subtitle/dim.svg"
            }
            CenteredText {
                x: VLCStyle.dp(8 + 24 + 14, VLCStyle.scale)
                width: parent.width - x - VLCStyle.dp(8 + 24 + 14, VLCStyle.scale)
                height: parent.height
                text: fileRow.label
                opacity: fileRow.dimmed ? 0.4 : 1
            }
            Impl.ColorImage {
                visible: fileRow.selected && fileRow.showCheck
                anchors.right: parent.right
                anchors.rightMargin: VLCStyle.dp(8, VLCStyle.scale)
                y: VLCStyle.dp(6, VLCStyle.scale)
                width: VLCStyle.redesign.iconSize
                height: width
                sourceSize: Qt.size(width, height)
                source: "qrc:///redesign/icons/check/active.svg"
                color: VLCStyle.redesign.accentTint
                smooth: false
            }
        }
    }

    // ---- the title bar: "Frame 206" ------------------------------------

    headerContent: [
        RowLayout {
            // the dialog is a popup, not under the mirrored interface: what
            // it is given mirrors from here (right to left: the target on
            // the right)
            LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
            LayoutMirroring.childrenInherit: true

            Layout.fillWidth: true
            Layout.preferredHeight: VLCStyle.dp(34, VLCStyle.scale)
            spacing: VLCStyle.dp(10, VLCStyle.scale)

            HeaderDropdown {
                id: targetPicker
                objectName: "subtitleTargetPicker"
                model: associations.targets
                currentIndex: associations.selectedTarget
                shownText: currentIndex <= 0 ? root.targetKind
                           : (associations.targets[currentIndex] ? associations.targets[currentIndex].kind + ": "
                                                                   + associations.targets[currentIndex].label : "")
                onActivated: (index) => associations.selectTarget(index)
            }

            HeaderDropdown {
                id: originPicker
                objectName: "subtitleOriginPicker"
                textRole: ""
                model: root.audio ? [qsTr("From Computer")]
                                  : root.singleMedia
                                    ? [qsTr("From Computer"), qsTr("From Link"), qsTr("From OpenSubtitles")]
                                    : [qsTr("From Computer"), qsTr("From Link"), qsTr("From the Internet")]
                currentIndex: root.originIndex
                onActivated: (index) => {
                    root.originIndex = index
                    // Figma: the search starts from the name of the media
                    if (index === 2 && queryField.text.length === 0)
                        queryField.text = root.mediaQuery
                }
            }

            // the folder of the subtitles: another one chosen from here
            T.Button {
                id: folderButton

                objectName: "subtitleFolderButton"
                Layout.fillWidth: true
                Layout.preferredHeight: VLCStyle.dp(34, VLCStyle.scale)
                visible: root.originIndex === 0
                enabled: !associations.busy && !service.busy
                padding: 0
                Accessible.name: root.audio ? qsTr("Choose the folder of the audio tracks")
                                            : qsTr("Choose the folder of the subtitles")

                background: Rectangle {
                    radius: VLCStyle.dp(6, VLCStyle.scale)
                    color: folderButton.hovered ? VLCStyle.redesign.color("#1B1B1B", "#ababaa")
                                                : VLCStyle.redesign.color("#151515", "#b5b5b4")
                    border.width: folderButton.visualFocus ? 1 : 0
                    border.color: VLCStyle.redesign.focusColor
                }
                // (anchored: from the right in a right to left layout)
                contentItem: Item {
                    Image {
                        id: folderIcon
                        anchors.left: parent.left
                        anchors.leftMargin: VLCStyle.dp(8, VLCStyle.scale)
                        y: VLCStyle.dp(5, VLCStyle.scale)
                        width: VLCStyle.redesign.iconSize
                        height: width
                        sourceSize: Qt.size(width, height)
                        source: "qrc:///redesign/icons/folder/default.svg"
                        smooth: false
                    }
                    CenteredText {
                        id: folderText
                        anchors.left: folderIcon.right
                        anchors.leftMargin: VLCStyle.dp(10, VLCStyle.scale)
                        anchors.right: parent.right
                        anchors.rightMargin: VLCStyle.dp(8, VLCStyle.scale)
                        height: parent.height
                        text: root.folderPath
                    }
                }
                // a long path elided: in full under the pointer
                T.ToolTip.visible: hovered && folderText.truncated
                T.ToolTip.text: root.folderPath
                T.ToolTip.delay: 650
                onClicked: associations.chooseFolder()
            }

            // a direct link to a subtitle file
            HeaderField {
                Layout.fillWidth: true
                visible: root.originIndex === 1
                iconSource: "qrc:///redesign/icons/link/default.svg"

                HeaderInput {
                    id: linkField
                    objectName: "subtitleLinkField"
                    placeholderText: qsTr("Direct HTTPS link to a subtitle file")
                    onAccepted: if (text.trim().length > 0) associations.addLink(text.trim())
                }
            }

            // OpenSubtitles: the search (400) and its language
            HeaderField {
                Layout.preferredWidth: VLCStyle.dp(400, VLCStyle.scale)
                Layout.fillWidth: true
                visible: root.online
                iconSource: "qrc:///redesign/icons/search/default.svg"

                HeaderInput {
                    id: queryField
                    objectName: "openSubtitlesQuery"
                    placeholderText: qsTr("Title or episode")
                    onAccepted: {
                        if (text.trim().length === 0 || apiKeyField.text.trim().length === 0)
                            return
                        root.onlineSelection = -1
                        service.search(text, root.languages[languagePicker.currentIndex].code, apiKeyField.text)
                    }
                }
            }

            HeaderDropdown {
                id: languagePicker
                objectName: "openSubtitlesLanguage"
                visible: root.online
                model: root.languages
                currentIndex: 0
            }

            // the internet, for several videos: the language looked for
            // (else the second one, SubtitlePreferences) and the services
            // asked (as the player's subtitle panel has them)
            HeaderField {
                id: batchField
                objectName: "subtitleBatchField"
                Layout.fillWidth: true
                visible: root.batchMode
                iconSource: "qrc:///redesign/icons/search/default.svg"

                readonly property string languages: {
                    const first = batch.language !== "" ? SubtitlePreferences.name(batch.language) : ""
                    const second = batch.secondLanguage !== "" ? SubtitlePreferences.name(batch.secondLanguage) : ""
                    return second !== "" ? qsTr("%1, else %2").arg(first).arg(second) : first
                }
                readonly property string text: {
                    // (those asked: on, with their credentials, one of their languages searched)
                    const services = SubtitleFinder.services.filter(service => service.asked)
                                                            .map(service => service.name)
                    return services.length > 0 ? languages + " · " + services.join(", ")
                                               : qsTr("Every subtitle service is off (Subtitles panel of the player)")
                }

                CenteredText {
                    id: batchFieldText
                    anchors.fill: parent
                    text: batchField.text
                }
                // elided: in full under the pointer
                HoverHandler { id: batchFieldHover }
                T.ToolTip.visible: batchFieldHover.hovered && batchFieldText.truncated
                T.ToolTip.text: batchField.text
                T.ToolTip.delay: 650
            }
        }
    ]

    // ---- "Frame 124": the lists -----------------------------------------

    Item {
        // (mirrored from here, as the title bar's row)
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        Layout.fillWidth: true
        // lower in a low window (the dialog within it)
        Layout.fillHeight: true
        Layout.preferredHeight: VLCStyle.dp(632, VLCStyle.scale)

        // a folder or a playlist: its media, each joined to its file
        ListView {
            id: pairs

            objectName: "subtitlePairs"
            anchors.fill: parent
            visible: !root.online && !root.singleMedia && !root.batchMode
            clip: true
            topMargin: VLCStyle.dp(22, VLCStyle.scale)
            boundsBehavior: Flickable.StopAtBounds
            model: visible ? associations.destinations : []

            T.ScrollBar.vertical: Widgets.ScrollBarExt { }

            delegate: Item {
                id: pair

                required property int index
                required property var modelData
                // the file joined to this media, else the one of its name
                readonly property int sourceIndex: {
                    const rows = associations.sources
                    for (let i = 0; i < rows.length; ++i) {
                        if (rows[i].destination === index)
                            return i
                    }
                    const name = String(modelData.label).replace(/\.[^.]*$/, "").toLowerCase()
                    for (let i = 0; i < rows.length; ++i) {
                        if (rows[i].destination < 0
                                && String(rows[i].label).replace(/\.[^.]*$/, "").toLowerCase() === name)
                            return i
                    }
                    return -1
                }
                readonly property bool joined: sourceIndex >= 0
                                               && associations.sources[sourceIndex].destination === index

                width: pairs.width
                height: VLCStyle.dp(40, VLCStyle.scale)

                // "Frame 3": 30 from the left, rows of 24 (8 under the file's)
                // (anchored, the widths from widths: the media on the right
                // in a right to left layout, the files on the left)
                DimIcon {
                    anchors.left: parent.left
                    anchors.leftMargin: VLCStyle.dp(30, VLCStyle.scale)
                    y: VLCStyle.dp(8, VLCStyle.scale)
                    source: "qrc:///redesign/icons/video/dim.svg"
                }
                CenteredText {
                    id: mediaName
                    anchors.left: parent.left
                    anchors.leftMargin: VLCStyle.dp(30 + 24 + 14, VLCStyle.scale)
                    y: VLCStyle.dp(8, VLCStyle.scale)
                    width: Math.min(implicitWidth, VLCStyle.dp(519 - 68 - 14, VLCStyle.scale))
                    height: VLCStyle.dp(24, VLCStyle.scale)
                    text: pair.modelData.label
                }
                DashedLine {
                    visible: pair.joined
                    anchors.left: mediaName.right
                    anchors.leftMargin: VLCStyle.dp(14, VLCStyle.scale)
                    y: VLCStyle.dp(8 + 12, VLCStyle.scale) - height / 2
                    width: Math.max(0, VLCStyle.dp(519, VLCStyle.scale)
                                       - (VLCStyle.dp(30 + 24 + 14, VLCStyle.scale) + mediaName.width
                                          + VLCStyle.dp(14, VLCStyle.scale)))
                }

                // "Frame 124": 20 then 8 from the middle, rows of 36
                FileRow {
                    anchors.left: parent.left
                    anchors.leftMargin: VLCStyle.dp(519 + 20, VLCStyle.scale)
                    anchors.right: parent.right
                    anchors.rightMargin: VLCStyle.dp(20, VLCStyle.scale)
                    visible: pair.sourceIndex >= 0
                    showCheck: false
                    dimmed: !pair.joined
                    label: pair.sourceIndex >= 0 ? associations.sources[pair.sourceIndex].label : ""
                    enabled: !associations.busy
                    // unjoined (dimmed): not saved
                    onClicked: associations.assign(pair.sourceIndex, pair.joined ? -1 : pair.index)
                }
            }
        }

        // one media: the files named after it, checked to be saved
        ListView {
            id: files

            objectName: "subtitleFiles"
            anchors.fill: parent
            visible: !root.online && root.singleMedia
            clip: true
            topMargin: VLCStyle.dp(22, VLCStyle.scale)
            leftMargin: VLCStyle.dp(20, VLCStyle.scale)
            rightMargin: VLCStyle.dp(20, VLCStyle.scale)
            spacing: VLCStyle.dp(4, VLCStyle.scale)
            boundsBehavior: Flickable.StopAtBounds
            model: visible ? associations.sources : []

            T.ScrollBar.vertical: Widgets.ScrollBarExt { }

            delegate: FileRow {
                required property int index
                required property var modelData

                width: files.width - files.leftMargin - files.rightMargin
                label: modelData.label
                selected: modelData.destination >= 0
                enabled: !associations.busy
                onClicked: associations.assign(index, selected ? -1 : 0)
            }
        }

        // OpenSubtitles: the account (the API key at least), then the results
        ColumnLayout {
            anchors.fill: parent
            anchors.topMargin: VLCStyle.dp(22, VLCStyle.scale)
            anchors.leftMargin: VLCStyle.dp(20, VLCStyle.scale)
            anchors.rightMargin: VLCStyle.dp(20, VLCStyle.scale)
            anchors.bottomMargin: VLCStyle.dp(22, VLCStyle.scale)
            visible: root.online
            spacing: VLCStyle.dp(4, VLCStyle.scale)

            RowLayout {
                Layout.fillWidth: true
                Layout.bottomMargin: VLCStyle.dp(16, VLCStyle.scale)
                visible: service.results.length === 0
                spacing: VLCStyle.dp(10, VLCStyle.scale)

                // the three fields as wide whatever they hold
                Widgets.RedesignTextArea {
                    id: apiKeyField
                    objectName: "openSubtitlesApiKey"
                    Layout.preferredWidth: 1
                    placeholderText: qsTr("OpenSubtitles API key")
                    Accessible.name: placeholderText
                }
                Widgets.RedesignTextArea {
                    id: usernameField
                    objectName: "openSubtitlesUsername"
                    Layout.preferredWidth: 1
                    placeholderText: qsTr("Username")
                    Accessible.name: placeholderText
                }
                // the password masked: a line input of the look of
                // RedesignTextArea (a text area can not hide its text)
                T.TextField {
                    id: passwordField
                    objectName: "openSubtitlesPassword"

                    readonly property real border: VLCStyle.dp(2, VLCStyle.scale)

                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    Layout.topMargin: VLCStyle.dp(2, VLCStyle.scale)
                    Layout.bottomMargin: VLCStyle.dp(2, VLCStyle.scale)
                    implicitHeight: VLCStyle.dp(8 + 21 + 8, VLCStyle.scale)
                    topPadding: VLCStyle.redesign.textBaseline(border + VLCStyle.dp(8, VLCStyle.scale), font.pixelSize) - passwordMetrics.ascent
                    bottomPadding: border + VLCStyle.dp(8, VLCStyle.scale)
                    // (swapped in a right to left layout, the text from the right)
                    leftPadding: border + VLCStyle.dp(LayoutMirroring.enabled ? 18 : 12, VLCStyle.scale)
                    rightPadding: border + VLCStyle.dp(LayoutMirroring.enabled ? 12 : 18, VLCStyle.scale)
                    horizontalAlignment: TextInput.AlignLeft
                    verticalAlignment: TextInput.AlignTop
                    echoMode: TextInput.Password
                    placeholderText: qsTr("Password")
                    Accessible.name: placeholderText

                    color: VLCStyle.redesign.color("#C6C6C6", "#2e2e2e")
                    placeholderTextColor: VLCStyle.redesign.color(VLCStyle.redesign.textDisabled, "#929291")
                    selectionColor: VLCStyle.redesign.highContrast ? VLCStyle.redesign.selectionBackground
                                    : VLCStyle.redesign.color(VLCStyle.redesign.accentBackground, "#dedede")
                    selectedTextColor: VLCStyle.redesign.highContrast ? VLCStyle.redesign.highlightedText
                                       : VLCStyle.redesign.color(VLCStyle.redesign.textPrimary, "#2e2e2e")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: VLCStyle.dp(14, VLCStyle.scale)
                    selectByMouse: true

                    FontMetrics {
                        id: passwordMetrics
                        font: passwordField.font
                    }

                    background: Rectangle {
                        radius: VLCStyle.dp(6, VLCStyle.scale)
                        color: VLCStyle.redesign.color("#090909", "#dedede")
                        border.width: passwordField.border
                        border.color: VLCStyle.redesign.color("#191919", "#ababaa")
                    }

                    // the placeholder, drawn by the style otherwise
                    Text {
                        x: passwordField.leftPadding
                        y: passwordField.topPadding
                        width: passwordField.width - passwordField.leftPadding - passwordField.rightPadding
                        visible: passwordField.length === 0 && passwordField.preeditText === ""
                        text: passwordField.placeholderText
                        color: passwordField.placeholderTextColor
                        font: passwordField.font
                        horizontalAlignment: Text.AlignLeft
                        elide: Text.ElideRight
                    }
                }
            }

            // where the key comes from, free (#67): an account, then API consumers
            Text {
                id: keyHelp

                objectName: "openSubtitlesKeyHelp"
                Layout.fillWidth: true
                Layout.bottomMargin: VLCStyle.dp(14, VLCStyle.scale)
                visible: service.results.length === 0
                wrapMode: Text.WordWrap
                textFormat: Text.StyledText
                horizontalAlignment: Text.AlignLeft
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: VLCStyle.dp(13, VLCStyle.scale)
                lineHeight: 1.25
                color: VLCStyle.redesign.color("#8A8A8A", "#6b6b6b")
                linkColor: VLCStyle.redesign.linkColor
                text: qsTr("No key yet? It's free: sign up on opensubtitles.com, open API consumers, choose New consumer, name it (VLC Redesign) and copy its API key here, with your account's username and password.")
                      + " <a href=\"https://www.opensubtitles.com/en/consumers\">" + qsTr("Open API consumers") + "</a>"
                onLinkActivated: (link) => Qt.openUrlExternally(link)
                Accessible.name: qsTr("No key yet? It's free: sign up on opensubtitles.com, open API consumers, choose New consumer, name it (VLC Redesign) and copy its API key here, with your account's username and password.")

                HoverHandler {
                    cursorShape: keyHelp.hoveredLink.length > 0 ? Qt.PointingHandCursor : Qt.ArrowCursor
                }
            }

            ListView {
                id: results

                objectName: "openSubtitlesResults"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                spacing: VLCStyle.dp(4, VLCStyle.scale)
                boundsBehavior: Flickable.StopAtBounds
                model: service.results

                T.ScrollBar.vertical: Widgets.ScrollBarExt { }

                delegate: FileRow {
                    required property int index
                    required property var modelData

                    width: results.width
                    label: modelData.filename
                    selected: root.onlineSelection === index
                    enabled: !service.busy && !associations.busy
                    onClicked: root.onlineSelection = (selected ? -1 : index)
                }
            }
        }

        // the internet, for several videos: each with what was found for
        // it, the subtitle to download chosen in its dropdown; under them,
        // how far the searches (or the downloads) are
        ColumnLayout {
            anchors.fill: parent
            anchors.topMargin: VLCStyle.dp(22, VLCStyle.scale)
            anchors.bottomMargin: VLCStyle.dp(12, VLCStyle.scale)
            visible: root.batchMode
            spacing: VLCStyle.dp(8, VLCStyle.scale)

            ListView {
                id: batchList

                objectName: "subtitleBatchList"
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                model: batch

                T.ScrollBar.vertical: Widgets.ScrollBarExt { }

                delegate: Item {
                    id: batchRow

                    required property int index
                    required property string label
                    required property int rowState
                    required property string title
                    required property var candidates
                    required property int choice
                    required property string error

                    readonly property bool choosing: rowState === MLSubtitleBatch.Exact
                                                     || rowState === MLSubtitleBatch.Guess
                    readonly property bool hasChoice: choosing || ((rowState === MLSubtitleBatch.Downloading
                                                                    || rowState === MLSubtitleBatch.Linked)
                                                                   && choice >= 0)
                    readonly property bool busy: rowState === MLSubtitleBatch.Searching
                                                 || rowState === MLSubtitleBatch.Downloading
                    readonly property bool done: rowState === MLSubtitleBatch.Linked
                                                 || (rowState === MLSubtitleBatch.Exact && choice === 0)
                    readonly property string status: {
                        switch (rowState) {
                        case MLSubtitleBatch.Waiting: return qsTr("Waiting…")
                        case MLSubtitleBatch.Searching: return qsTr("Searching…")
                        // (the accent badge of the player's list)
                        case MLSubtitleBatch.Exact: return qsTr("For this file")
                        case MLSubtitleBatch.Guess: return title !== "" ? title : qsTr("Best guess")
                        case MLSubtitleBatch.NotFound: return qsTr("Not found")
                        case MLSubtitleBatch.Failed: return error !== "" ? error : qsTr("No answer")
                        case MLSubtitleBatch.Downloading: return qsTr("Downloading…")
                        case MLSubtitleBatch.Linked: return qsTr("Linked")
                        }
                        return ""
                    }

                    width: batchList.width
                    height: VLCStyle.dp(40, VLCStyle.scale)

                    // the video, as the folder's list shows its media
                    DimIcon {
                        anchors.left: parent.left
                        anchors.leftMargin: VLCStyle.dp(30, VLCStyle.scale)
                        y: VLCStyle.dp(8, VLCStyle.scale)
                        source: "qrc:///redesign/icons/video/dim.svg"
                    }
                    CenteredText {
                        id: batchName
                        anchors.left: parent.left
                        anchors.leftMargin: VLCStyle.dp(30 + 24 + 14, VLCStyle.scale)
                        y: VLCStyle.dp(8, VLCStyle.scale)
                        width: VLCStyle.dp(519 - 68 - 14, VLCStyle.scale)
                        height: VLCStyle.dp(24, VLCStyle.scale)
                        text: batchRow.label
                    }

                    // what was found: from the middle, as the files of the
                    // folder's list (20 from it, 20 from the end)
                    RowLayout {
                        anchors.left: parent.left
                        anchors.leftMargin: VLCStyle.dp(519 + 20, VLCStyle.scale)
                        anchors.right: parent.right
                        anchors.rightMargin: VLCStyle.dp(20, VLCStyle.scale)
                        y: VLCStyle.dp(4, VLCStyle.scale)
                        height: VLCStyle.dp(32, VLCStyle.scale)
                        spacing: VLCStyle.dp(8, VLCStyle.scale)

                        Item {
                            Layout.preferredWidth: VLCStyle.redesign.iconSize
                            Layout.preferredHeight: VLCStyle.redesign.iconSize

                            // made for this file, or linked: the accent check
                            Impl.ColorImage {
                                anchors.fill: parent
                                visible: batchRow.done
                                sourceSize: Qt.size(width, height)
                                source: "qrc:///redesign/icons/check/active.svg"
                                color: VLCStyle.redesign.accentTint
                                smooth: false
                            }
                            // a search or a download going on
                            Rectangle {
                                anchors.centerIn: parent
                                visible: batchRow.busy
                                width: VLCStyle.dp(8, VLCStyle.scale)
                                height: width
                                radius: width / 2
                                color: VLCStyle.redesign.accent
                                SequentialAnimation on opacity {
                                    running: batchRow.busy
                                    loops: Animation.Infinite
                                    NumberAnimation { from: 1; to: 0.25; duration: 600; easing.type: Easing.InOutQuad }
                                    NumberAnimation { from: 0.25; to: 1; duration: 600; easing.type: Easing.InOutQuad }
                                }
                            }
                        }

                        CenteredText {
                            id: batchStatus
                            // the rest of the row when there is nothing to choose
                            Layout.fillWidth: !batchRow.hasChoice
                            Layout.preferredWidth: batchRow.hasChoice ? VLCStyle.dp(160, VLCStyle.scale) : -1
                            Layout.fillHeight: true
                            text: batchRow.status
                            color: batchRow.rowState === MLSubtitleBatch.Failed
                                   ? VLCStyle.redesign.accent
                                   : batchRow.rowState === MLSubtitleBatch.Exact || batchRow.rowState === MLSubtitleBatch.Linked
                                     ? VLCStyle.redesign.color("#C6C6C6", "#2e2e2e")
                                     : VLCStyle.redesign.color("#969696", "#4d4d4d")

                            // elided (a long title, an error): in full under the pointer
                            HoverHandler { id: statusHover }
                            T.ToolTip.visible: statusHover.hovered && (truncated || batchRow.error !== "")
                            T.ToolTip.text: batchRow.error !== "" && batchRow.error !== text
                                            ? text + "\n" + batchRow.error : text
                            T.ToolTip.delay: 650
                        }

                        // the subtitle to download: the best first, or none
                        HeaderDropdown {
                            id: batchChoice
                            objectName: "subtitleBatchChoice"
                            Layout.fillWidth: true
                            Layout.preferredWidth: -1
                            Layout.preferredHeight: VLCStyle.dp(32, VLCStyle.scale)
                            visible: batchRow.hasChoice
                            popupWidth: VLCStyle.dp(520, VLCStyle.scale)
                            popupFromEnd: true
                            enabled: batchRow.choosing && !batch.downloading
                            model: batchRow.candidates.map(candidate => ({
                                label: candidate.label + " · " + candidate.detail })).concat([{ label: qsTr("Don't download") }])
                            currentIndex: batchRow.choice >= 0 ? batchRow.choice : batchRow.candidates.length
                            onActivated: (index) => batch.choose(batchRow.index,
                                                                 index >= batchRow.candidates.length ? -1 : index)
                            Accessible.name: qsTr("Subtitle for %1").arg(batchRow.label)
                        }
                    }
                }
            }

            // how far it is
            CenteredText {
                objectName: "subtitleBatchStatus"
                Layout.fillWidth: true
                Layout.leftMargin: VLCStyle.dp(30, VLCStyle.scale)
                Layout.rightMargin: VLCStyle.dp(20, VLCStyle.scale)
                Layout.preferredHeight: VLCStyle.dp(24, VLCStyle.scale)
                // (not its own height: hidden, the layout gives it none, its
                // height is then the text's with the padding, and the
                // padding asked the height back: a binding loop in the log)
                boxHeight: VLCStyle.dp(24, VLCStyle.scale)
                visible: batch.total > 0
                color: root._batchResult !== "" ? VLCStyle.redesign.accent : VLCStyle.redesign.color("#6B6B6B", "#6b6b6b")
                text: {
                    if (root._batchResult !== "")
                        return root._batchResult
                    if (batch.downloading)
                        return qsTr("Downloading and linking the subtitles chosen…")
                    if (batch.searching)
                        return qsTr("Searching the internet: %1 of %2 videos done…").arg(batch.searched).arg(batch.total)
                    let text = qsTr("For the file: %1 · By title: %2 · Not found: %3")
                                   .arg(batch.exactCount).arg(batch.guessCount).arg(batch.notFoundCount)
                    if (batch.failedCount > 0)
                        text += " · " + qsTr("No answer: %1").arg(batch.failedCount)
                    return text
                }
            }
        }

        // nothing to show: why (a longer text, a translation or an error,
        // on more lines, the block centred)
        CenteredText {
            anchors.centerIn: parent
            width: parent.width - VLCStyle.dp(80, VLCStyle.scale)
            boxHeight: VLCStyle.dp(34, VLCStyle.scale)
            height: boxHeight + (lineCount > 1 ? contentHeight - contentHeight / lineCount : 0)
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.Wrap
            elide: Text.ElideNone
            visible: text.length > 0
            color: (associations.error.length > 0 || service.error.length > 0)
                   ? VLCStyle.redesign.accent : VLCStyle.redesign.color("#6B6B6B", "#6b6b6b")
            text: {
                if (associations.error.length > 0)
                    return associations.error
                if (root.batchMode)
                    return associations.busy ? qsTr("Working on subtitles…") : ""
                if (root.online) {
                    if (service.error.length > 0)
                        return service.error
                    if (service.busy)
                        return qsTr("Searching OpenSubtitles…")
                    return service.results.length === 0 && apiKeyField.text.length > 0
                           ? qsTr("Search OpenSubtitles to see the subtitle files.") : ""
                }
                if (associations.busy)
                    return root.audio ? qsTr("Working on audio tracks…") : qsTr("Working on subtitles…")
                if (root.singleMedia ? associations.sources.length === 0
                                     : associations.destinations.length > 0 && associations.sources.length === 0)
                    return root.originIndex === 1 ? qsTr("Enter a direct link to a subtitle file above.")
                         : root.audio ? qsTr("No audio file in this folder: choose another one above.")
                         : qsTr("No subtitle file in this folder: choose another one above.")
                return ""
            }
        }
    }
}
