/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import QtQuick.Controls.Basic
import VLC.Dialogs
import VLC.MainInterface
import VLC.Style
import VLC.Util
import VLC.Widgets as Widgets

// Settings of the design (Figma "Settings - *", 1048 x 865): the 50 px header
// (search, page title, close), the 200 px sidebar in an 8 px margin, and the
// page (24 px sides, 20 px top, 20 px between sections). No footer: the
// changes are kept when the dialog closes; when VLC refuses them, the dialog
// stays open with what went wrong.
Dialog {
    id: root
    objectName: "redesignSettingsDialog"
    modal: true
    focus: true
    padding: 0
    topPadding: 0
    bottomPadding: 0
    // Escape and the close button keep the changes first (requestClose)
    closePolicy: Popup.NoAutoClose
    width: Math.min(px(1048), parent ? parent.width - px(32) : px(1048))
    height: Math.min(px(865), parent ? parent.height - px(32) : px(865))
    // Centred on whole pixels: at half a pixel every edge and text blurs
    x: Math.round(((parent ? parent.width : width) - width) / 2)
    y: Math.round(((parent ? parent.height : height) - height) / 2)
    header: null
    footer: null

    property string selectedCategory: "general"
    property bool saved: false
    // Discard changes: the subtitle forms keep what was saved before (their
    // save() also writes defaults that were never chosen)
    property bool _discarding: false
    // The last attempt to keep the changes failed (Discard changes shows)
    property bool applyFailed: false
    property bool previousGlobalShortcuts: true
    property bool advancedExpanded: false
    // Edit Sidebar (Interface), made when first opened
    property var _sidebarDialog: null
    readonly property string searchText: searchField.text
    // Advanced Options start closed on every page
    onSelectedCategoryChanged: advancedExpanded = false
    readonly property bool dark: VLCStyle.palette.isDark

    function px(value) { return VLCStyle.dp(value, VLCStyle.scale) }
    function c(value) { return VLCStyle.redesign.color(value) }

    // Titles of the pages in the design
    readonly property var titles: ({
        extensions: qsTr("Add-ons & Scripts"),
        general: qsTr("Global Settings"), interface: qsTr("Interface Settings"),
        privacy: qsTr("Privacy Settings"), controls: qsTr("Mouse, Keyboard & Remote Controls"),
        playback: qsTr("Playback Preferences"), video: qsTr("Video Defaults"),
        audio: qsTr("Audio Defaults"), subtitles: qsTr("Subtitle Defaults"),
        library: qsTr("Playlists, Folders & Files"), network: qsTr("Network Connections & Security"),
        performance: qsTr("Performance Settings"), recording: qsTr("Recording, Casting & Streaming Out"),
        tv: qsTr("Live TV")
    })
    // The names of the pages as the sidebar lists them, by their key: a
    // search names the page of each group it finds (SettingsOptionList)
    readonly property var categoryNames: {
        const names = {}
        for (const entry of sidebar.entries)
            if (entry.key)
                names[entry.key] = entry.label
        return names
    }

    function openSettings(category) {
        selectedCategory = category || "general"
        searchField.text = ""
        open()
    }

    // The search holds one of these texts (labels shown outside the lists
    // of options)
    function searchMatches(texts) {
        const text = searchField.text.toLowerCase()
        return text.length > 0 && texts.some(label => String(label).toLowerCase().includes(text))
    }

    // Keeps every change (the design has no Apply button); false when VLC
    // refused them: they stay as they were chosen and the error shows
    function commit() {
        if (saved)
            return true
        const audioOutputReady = audioOutputPreview.canCommit()
        if (!config.applyWithEffects(inlineEffects.audioForSave(), inlineEffects.videoForSave())) {
            applyFailed = true
            // the preview of the effects was put back: start it again
            inlineEffects.cancel()
            inlineEffects.beginForCurrentCategory()
            return false
        }
        saved = true
        applyFailed = false
        if (audioOutputReady)
            audioOutputPreview.commit()
        inlineEffects.clearDirty()
        appearance.save()
        if (!_discarding) {
            subtitleLanguages.save()
            subtitleServices.save()
        }
        developerMode.save()
        MainCtx.controlbarProfileModel.save()
        // Live TV switched on or off: its entry, its page and its keys follow
        Iptv.reloadSettings()
        return true
    }

    // Closes once the changes are kept
    function requestClose() {
        if (!commit())
            return false
        close()
        return true
    }

    // Leaves without the changes of the options VLC refused (the theme, the
    // accent and Developer mode are kept)
    function discardAndClose() {
        config.cancel()
        inlineEffects.cancel()
        subtitleLanguages.begin()
        subtitleServices.begin()
        _discarding = true
        requestClose()
        // still open (VLC refused again): a later Save keeps the subtitle forms
        _discarding = false
    }

    onOpened: {
        saved = false
        applyFailed = false
        _discarding = false
        previousGlobalShortcuts = MainCtx.useGlobalShortcuts
        MainCtx.useGlobalShortcuts = false
        config.refresh()
        appearance.begin()
        subtitleLanguages.begin()
        subtitleServices.begin()
        developerMode.begin()
        lastfm.begin()
        advancedExpanded = false
        inlineEffects.beginForCurrentCategory()
    }
    onClosed: {
        // closed another way than requestClose: keep what can be kept
        commit()
        inlineEffects.cancel()
        audioOutputPreview.cancel()
        MainCtx.useGlobalShortcuts = previousGlobalShortcuts
    }
    // VLC quits with the window open (its close button, Quit): the changes
    // are kept as a close keeps them (the window is destroyed unclosed)
    Connections {
        target: MainCtx
        function onInterfaceUnloading() {
            if (root.opened)
                root.commit()
        }
    }
    // The Keyboard Shortcuts dialog: made when it is first asked for, or
    // when a search lists shortcuts (with the names of their actions); it
    // was made with every opening of Settings
    Loader {
        id: shortcutsLoader
        active: false
        sourceComponent: ShortcutsDialog { parent: root.parent }
    }
    Binding {
        target: shortcutsLoader
        property: "active"
        value: true
        when: shortcutsSection.searching
        restoreMode: Binding.RestoreNone
    }
    function shortcutsDialog() {
        shortcutsLoader.active = true
        return shortcutsLoader.item
    }

    // The theme editor (Appearance > Colors > Edit theme), made when first
    // opened: Settings hides while it is open, the interface shows each
    // change
    Loader {
        id: themeEditorLoader
        active: false
        sourceComponent: ThemeEditor {
            parent: root.parent
            onApplied: (text, accent) => appearance.applyTheme(text, accent)
            onSchemeRequested: (dark) => appearance.previewScheme(dark)
            onClosed: appearance.restoreScheme()
        }
    }
    readonly property bool themeEditorShown: themeEditorLoader.item !== null && themeEditorLoader.item.visible
    function themeEditor() {
        themeEditorLoader.active = true
        return themeEditorLoader.item
    }
    opacity: themeEditorShown ? 0 : 1
    dim: !themeEditorShown

    // The keyboard shortcuts a search finds (by the name of their action)
    ShortcutsModel {
        id: shortcutSearch
        ctx: root.searchText.length > 0 ? MainCtx : null
        search: root.searchText
        searchField: "action"
    }

    // the labels of the options, for the four lists below
    SettingsPresentation { id: settingsPresentation }

    ConfigModel {
        id: config
        ctx: MainCtx
        category: searchField.text.length > 0 ? "" : root.selectedCategory
        search: searchField.text
    }

    // A device choice lasts until Settings closes, even if the chooser is hidden.
    AudioOutputPreview { id: audioOutputPreview; ctx: MainCtx }

    // #0E0E0E at 95 %, radius 14 (Dark/BG/B1 Transparent)
    background: Rectangle {
        radius: root.px(14)
        // 95 % over a 50 px blur in the design: solid where nothing shows through
        color: root.c("#0E0E0E")
    }

    // the frame of the main window, over the content (which reaches the
    // card's edges): the card reads as a window over the interface
    readonly property Item _windowBorder: Widgets.RedesignWindowBorder {
        parent: root.background ? root.background.parent : null
        radius: root.px(14)
    }

    contentItem: Item {
        // a screen reader names the dialog
        Accessible.role: Accessible.Dialog
        Accessible.name: qsTr("Settings")

        // A popup is not under the main interface: right to left in Hebrew,
        // Arabic... (the sidebar on the right) as it is
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true
        // Escape closes as the close button does (once the changes are kept)
        focus: true
        Keys.onEscapePressed: (event) => {
            event.accepted = true
            root.requestClose()
        }

        // Header: #090909, 50 px, search at 8 px, title at 240 px, close at 14 px
        Rectangle {
            id: topbar
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: root.px(50)
            radius: root.px(14)
            color: root.c("#090909")
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: parent.radius
                color: parent.color
            }

            Rectangle {
                anchors.left: parent.left
                anchors.leftMargin: root.px(8)
                anchors.verticalCenter: parent.verticalCenter
                width: root.px(200)
                height: root.px(34)
                radius: root.px(6)
                color: root.c("#151515")

                Image {
                    anchors.left: parent.left
                    anchors.leftMargin: root.px(8)
                    anchors.verticalCenter: parent.verticalCenter
                    width: root.px(24)
                    height: width
                    sourceSize: Qt.size(width, height)
                    source: SVGColorImage.colorize("qrc:///redesign/search.svg")
                                         .any({ "#6B6B6B": root.c("#6B6B6B") }).uri()
                }
                TextField {
                    id: searchField
                    objectName: "settingsSearch"
                    anchors.fill: parent
                    implicitHeight: root.px(34)
                    // (the icon on the right, right to left)
                    leftPadding: LayoutMirroring.enabled ? root.px(8) : root.px(8 + 24 + 10)
                    rightPadding: LayoutMirroring.enabled ? root.px(8 + 24 + 10) : root.px(8)
                    horizontalAlignment: TextInput.AlignLeft
                    placeholderText: qsTr("Search")
                    placeholderTextColor: root.c("#404040")
                    // (the field has no label but its placeholder)
                    Accessible.name: placeholderText
                    Accessible.searchEdit: true
                    // Figma's baseline: the 17 px line centred in the 34
                    // (8.5), the baseline 14 px under its top (measured)
                    verticalAlignment: TextInput.AlignTop
                    topPadding: (height - Math.round(1.2109375 * font.pixelSize)) / 2
                                + Math.round(VLCStyle.redesign.textBaseline(0, font.pixelSize)) - searchMetrics.ascent
                    bottomPadding: 0
                    FontMetrics { id: searchMetrics; font: searchField.font }
                    color: root.c("#8F8F8F")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: root.px(14)
                    background: Item {}
                }
            }

            Text {
                anchors.left: parent.left
                anchors.leftMargin: root.px(240)
                // the design centres its 19 px line at 15.5 px (not rounded)
                // and draws the baseline 15 px under it (measured)
                anchors.baseline: parent.top
                anchors.baselineOffset: (parent.height - Math.round(1.2109375 * font.pixelSize)) / 2
                                        + Math.round(VLCStyle.redesign.textBaseline(0, font.pixelSize))
                anchors.right: closeButton.left
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignLeft
                textFormat: Text.PlainText
                text: searchField.text.length > 0 ? qsTr("Search results")
                      : root.titles[root.selectedCategory] || qsTr("Settings")
                color: root.c("#969696")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: root.px(16)
            }
            // The Icon component of the design: 32 x 32 around the 12 px cross
            Button {
                id: closeButton
                objectName: "settingsClose"
                anchors.right: parent.right
                anchors.rightMargin: root.px(14)
                anchors.verticalCenter: parent.verticalCenter
                width: root.px(32)
                height: width
                padding: root.px(4)
                // the Basic style adds 2 px to the sides otherwise
                horizontalPadding: root.px(4)
                onClicked: root.requestClose()
                Accessible.name: qsTr("Close")
                background: Rectangle {
                    radius: root.px(4)
                    color: closeButton.hovered ? root.c("#191919") : "transparent"
                    border.width: closeButton.visualFocus ? 1 : 0
                    border.color: VLCStyle.redesign.accent
                }
                contentItem: Image {
                    width: root.px(24)
                    height: width
                    sourceSize: Qt.size(width, height)
                    source: SVGColorImage.colorize("qrc:///redesign/duo/close.svg").color1(root.c("#8F8F8F")).uri()
                }
            }
        }

        // The page column of the design is #0F0F0F (the sidebar column stays
        // #0E0E0E); the rounded corner of the dialog at the bottom right (left,
        // right to left)
        Item {
            x: LayoutMirroring.enabled ? 0 : root.px(216)
            y: root.px(50)
            width: parent.width - root.px(216)
            height: parent.height - y
            clip: true
            Rectangle {
                x: -parent.x
                y: -parent.y
                width: root.width
                height: root.height
                radius: root.px(14)
                color: root.c("#0F0F0F")
            }
        }

        SettingsSidebar {
            id: sidebar
            objectName: "settingsSidebar"
            anchors.left: parent.left
            anchors.leftMargin: root.px(8)
            anchors.top: topbar.bottom
            anchors.topMargin: root.px(8)
            anchors.bottom: parent.bottom
            anchors.bottomMargin: root.px(8)
            width: root.px(200)
            category: root.selectedCategory
            availableCategories: config.categories
            onSelected: (category) => {
                root.selectedCategory = category
                searchField.text = ""
                contentFlick.contentY = -contentFlick.topMargin
                root.advancedExpanded = false
                inlineEffects.beginForCurrentCategory()
            }
        }

        Flickable {
            id: contentFlick
            objectName: "settingsContent"
            anchors.left: parent.left
            anchors.leftMargin: root.px(216 + 24)
            anchors.right: parent.right
            anchors.rightMargin: root.px(24)
            anchors.top: topbar.bottom
            anchors.bottom: parent.bottom
            topMargin: root.px(20)
            bottomMargin: root.px(100)
            contentHeight: contentColumn.implicitHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds

            Widgets.ScrollHint {
                view: contentFlick
                surface: root.c("#0E0E0E")
            }

            // The keyboard focus stays in sight: Tab down the page scrolls
            // to the control that takes it (one partly shown when clicked
            // is shown whole)
            readonly property Item focusItem: Window.activeFocusItem
            onFocusItemChanged: {
                const item = focusItem
                let inside = false
                for (let it = item; it; it = it.parent)
                    if (it === contentColumn) {
                        inside = true
                        break
                    }
                if (!inside)
                    return
                const top = item.mapToItem(contentColumn, 0, 0).y
                const margin = root.px(20)
                const highest = contentHeight + bottomMargin - height
                if (top - margin < contentY || item.height + 2 * margin > height)
                    contentY = Math.max(-topMargin, Math.min(highest, top - margin))
                else if (top + item.height + margin > contentY + height)
                    contentY = Math.max(-topMargin, Math.min(highest, top + item.height + margin - height))
            }

            ScrollBar.vertical: ScrollBar {
                parent: contentFlick.parent
                anchors.top: contentFlick.top
                anchors.bottom: contentFlick.bottom
                anchors.right: parent.right
                anchors.rightMargin: root.px(4)
                policy: ScrollBar.AsNeeded
                // Basic's handle is light grey: darker in the light theme
                palette.mid: VLCStyle.palette.isDark ? undefined : VLCStyle.redesign.tinted("#6b6b6b")
                palette.dark: VLCStyle.palette.isDark ? undefined : VLCStyle.redesign.tinted("#2e2e2e")
            }

            Column {
                id: contentColumn
                width: contentFlick.width
                spacing: root.px(20)

                SettingsAppearance {
                    id: appearance
                    width: parent.width
                    onEditThemeRequested: root.themeEditor().openWith(appearance.selectedPalette,
                                                                      appearance.selectedThemeText,
                                                                      VLCStyle.redesign.accent)
                    // (in a search, with its page as the groups of the list)
                    text: searchField.text.length > 0 && root.categoryNames["general"]
                          ? root.categoryNames["general"] + " › " + qsTr("Appearance")
                          : qsTr("Appearance")
                    visible: searchField.text.length === 0
                             ? root.selectedCategory === "general"
                             : root.searchMatches([qsTr("Appearance"), qsTr("Theme"), qsTr("Accent color"),
                                                   qsTr("Colors"), qsTr("Theme editor"),
                                                   qsTr("Interface language"), qsTr("Dark"), qsTr("Light"),
                                                   qsTr("System")])
                }

                // Keyboard Shortcuts of the controls page; in a search, with
                // the shortcuts whose action matches
                SettingsSectionTitle {
                    id: shortcutsSection
                    readonly property bool searching: searchField.text.length > 0
                    readonly property bool labelsMatch: root.searchMatches([qsTr("Keyboard Shortcuts"),
                                                                            qsTr("Edit Keyboard Shortcuts"),
                                                                            qsTr("Reset all shortcuts")])
                    // the results listed, the others behind "more"
                    readonly property int shown: 8
                    visible: searching ? labelsMatch || shortcutResults.count > 0
                                       : root.selectedCategory === "controls"
                    text: qsTr("Keyboard Shortcuts")

                    SettingsActionRow {
                        visible: !shortcutsSection.searching || shortcutsSection.labelsMatch
                        label: qsTr("Defaults")
                        buttonText: qsTr("Edit Keyboard Shortcuts")
                        onClicked: root.shortcutsDialog().open()
                    }
                    SettingsActionRow {
                        visible: !shortcutsSection.searching || shortcutsSection.labelsMatch
                        label: qsTr("Reset all shortcuts")
                        buttonText: qsTr("Reset")
                        onClicked: root.shortcutsDialog().openReset()
                    }
                    Repeater {
                        id: shortcutResults
                        model: shortcutsSection.searching ? shortcutSearch : null
                        // the rows listed only are built (a search finds a
                        // hundred, on every key typed)
                        delegate: Loader {
                            id: shortcutResult
                            required property int index
                            required property string key
                            required property string action
                            required property string hotkey
                            active: index < shortcutsSection.shown
                            visible: active
                            width: shortcutsSection.width
                            sourceComponent: SettingsActionRow {
                                width: shortcutsSection.width
                                // the names of the design for the actions it shows
                                // (the dialog is made as the search starts)
                                readonly property var dialog: shortcutsLoader.item
                                label: dialog ? (dialog.actionLabels[shortcutResult.key] ?? shortcutResult.action)
                                              : shortcutResult.action
                                buttonText: shortcutResult.hotkey.length
                                            ? (dialog ? dialog.displayKeys(shortcutResult.hotkey.split(", ")[0])
                                                      : shortcutResult.hotkey.split(", ")[0])
                                            : qsTr("Set a shortcut")
                                buttonWidth: root.px(200)
                                onClicked: root.shortcutsDialog().openWithSearch(shortcutResult.action)
                            }
                        }
                    }
                    SettingsActionRow {
                        visible: shortcutsSection.searching && shortcutResults.count > shortcutsSection.shown
                        label: qsTr("%1 more matching shortcut", "%1 more matching shortcuts", shortcutResults.count - shortcutsSection.shown)
                               .arg(shortcutResults.count - shortcutsSection.shown)
                        buttonText: qsTr("Show all")
                        buttonWidth: root.px(200)
                        onClicked: root.shortcutsDialog().openWithSearch(searchField.text)
                    }
                }

                SettingsExtensions {
                    id: extensions
                    width: parent.width
                    visible: root.selectedCategory === "extensions" && !searchField.text.length
                    settingsModel: config
                }
                // Live TV: its sources above its options (made while the add-on is on)
                Loader {
                    width: parent.width
                    active: Iptv.enabled && root.selectedCategory === "tv" && !searchField.text.length
                    visible: active
                    source: "qrc:///qt/qml/VLC/Dialogs/SettingsTv.qml"
                }

                // The Last.fm rows continue the Network section of the privacy page
                Column {
                    width: parent.width
                    // Not the visible of the children: it depends on this one
                    visible: !extensions.visible

                    SettingsOptionList {
                        id: optionList
                        presentationData: settingsPresentation
                        visible: !extensions.visible
                        width: parent.width
                        settingsModel: config
                        subtitleLanguages: subtitleLanguages
                        categoryNames: root.categoryNames
                        category: root.selectedCategory
                        search: searchField.text
                        filterMode: searchField.text.length ? "all" : "basic"
                        showExpert: developerMode.selected
                        sectionFilter: root.selectedCategory === "video" && !searchField.text.length
                                       ? qsTr("Output")
                                       : root.selectedCategory === "general" && !searchField.text.length
                                         ? qsTr("Startup") : ""
                    }

                    SettingsLastfm {
                        id: lastfm
                        width: parent.width
                        settingsModel: config
                        visible: (!searchField.text.length && root.selectedCategory === "privacy")
                                 || root.searchMatches(["Last.fm", "lastfm", qsTr("Submit played tracks to last.fm"),
                                                        qsTr("Last.fm username"), qsTr("Last.fm password"),
                                                        qsTr("Last.fm submission URL")])
                    }
                }

                // The order of the library's sidebar and its pages shown, after
                // the sections of the interface page (Edit Sidebar)
                SettingsSectionTitle {
                    id: sidebarSection
                    width: parent.width
                    visible: searchField.text.length === 0
                             ? root.selectedCategory === "interface"
                             : root.searchMatches([qsTr("Sidebar"), qsTr("Edit Sidebar"),
                                                   qsTr("Order and pages of the sidebar")])
                    text: qsTr("Sidebar")

                    SettingsActionRow {
                        label: qsTr("Order and pages of the sidebar")
                        buttonText: qsTr("Edit Sidebar")
                        onClicked: {
                            if (!root._sidebarDialog) {
                                const component = Qt.createComponent("qrc:///qt/qml/VLC/MainInterface/SidebarEditDialog.qml")
                                if (component.status !== Component.Ready) {
                                    console.warn(component.errorString())
                                    return
                                }
                                root._sidebarDialog = component.createObject(root)
                            }
                            root._sidebarDialog.open()
                        }
                    }
                }

                // (below the sections of the design)
                SettingsSubtitleLanguages {
                    id: subtitleLanguages
                    width: parent.width
                    visible: searchField.text.length === 0
                             ? root.selectedCategory === "subtitles"
                             : root.searchMatches([qsTr("Second Language & Online Subtitles"), qsTr("Dual subtitles"),
                                                   qsTr("Second language"), qsTr("OpenSubtitles"),
                                                   qsTr("Find subtitles online when a video has none in these languages"),
                                                   qsTr("Languages to search"), qsTr("Every other language too")])
                }

                // the services asked, after the languages (they follow them)
                SettingsSubtitleServices {
                    id: subtitleServices
                    width: parent.width
                    languagesOn: subtitleLanguages.searchOn
                    visible: searchField.text.length === 0
                             ? root.selectedCategory === "subtitles"
                             : root.searchMatches([qsTr("Subtitle services"), "OpenSubtitles", "SubSource", "SubDL",
                                                   "Wizdom", "Addic7ed", "YIFY", "Titlovi", "Assrt", "Jimaku",
                                                   "BetaSeries", "Subs.ro", "Napisy24", "Legendas.net",
                                                   qsTr("Get a free key")])
                }

                Column {
                    width: parent.width
                    visible: searchField.text.length === 0
                             ? root.selectedCategory === "general"
                             : root.searchMatches([qsTr("Diagnostics"), qsTr("Developer mode")])
                    SettingsDeveloperMode {
                        id: developerMode
                        width: parent.width
                    }
                    SettingsOptionList {
                        id: generalMoreOptions
                        presentationData: settingsPresentation
                        width: parent.width
                        visible: !searchField.text.length
                        settingsModel: config
                        category: root.selectedCategory
                        filterMode: "basic"
                        showExpert: developerMode.selected
                        excludedSection: qsTr("Startup")
                        hideSectionHeadings: true
                    }
                }

                // The device of the playing output, where the list has no
                // "Output device" option for it (Linux, macOS, an output
                // other than mmdevice): the designer's device chooser
                SettingsSectionTitle {
                    id: outputDeviceSection
                    width: parent.width
                    readonly property string _aout: String(config.valueFor("aout") ?? "")
                    readonly property bool _needed: !config.hasOption("mmdevice-audio-device")
                                                    || (_aout.length > 0 && _aout !== "any" && _aout !== "mmdevice")
                    visible: _needed && (searchField.text.length === 0
                             ? root.selectedCategory === "audio"
                             : root.searchMatches([qsTr("Output device"), qsTr("Current output device")]))
                    text: qsTr("Output device")

                    Loader {
                        width: parent.width
                        active: outputDeviceSection.visible
                        sourceComponent: SettingsAudioOutput { preview: audioOutputPreview }
                    }
                }

                SettingsInlineEffects {
                    id: inlineEffects
                    width: parent.width
                    category: root.selectedCategory
                    searchActive: searchField.text.length > 0
                }

                SettingsOptionList {
                    id: videoMoreOptions
                    presentationData: settingsPresentation
                    width: parent.width
                    visible: active
                    active: root.selectedCategory === "video" && !searchField.text.length
                    settingsModel: config
                    category: root.selectedCategory
                    filterMode: "basic"
                    showExpert: developerMode.selected
                    excludedSection: qsTr("Output")
                }

                Text {
                    visible: optionList.availableCount === 0 && !appearance.visible
                             && !subtitleLanguages.visible && !subtitleServices.visible
                             && !developerMode.visible
                             && !lastfm.visible && !shortcutsSection.visible && !sidebarSection.visible
                             && !inlineEffects.visible && !extensions.visible
                    textFormat: Text.PlainText
                    text: searchField.text.length > 0
                          ? qsTr("No matching settings")
                          : qsTr("No settings are available for this category on this VLC installation")
                    color: root.c("#6B6B6B")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: root.px(14)
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignLeft
                    width: parent.width
                }

                // Advanced Options of the design: 38 px, #191919 at 95 %, radius 2
                Button {
                    id: advancedButton
                    objectName: "settingsAdvancedOptions"
                    // Every page of the design ends with it, but Privacy
                    visible: !searchField.text.length && root.selectedCategory !== "privacy"
                    width: parent.width
                    height: root.px(38)
                    onClicked: root.advancedExpanded = !root.advancedExpanded
                    Accessible.name: qsTr("Advanced Options")
                    background: Rectangle {
                        radius: root.px(2)
                        color: root.dark ? Qt.rgba(25 / 255, 25 / 255, 25 / 255, 0.95) : root.c("#191919")
                        border.width: advancedButton.visualFocus ? 1 : 0
                        border.color: VLCStyle.redesign.accent
                    }
                    contentItem: Item {
                        Row {
                            anchors.centerIn: parent
                            spacing: root.px(10)
                            Text {
                                anchors.baseline: parent.verticalCenter
                                anchors.baselineOffset: VLCStyle.redesign.centeredBaseline(font.pixelSize)
                                text: qsTr("Advanced Options")
                                color: root.c("#8F8F8F")
                                font.family: VLCStyle.redesign.fontFamily
                                font.pixelSize: root.px(14)
                            }
                            Image {
                                anchors.verticalCenter: parent.verticalCenter
                                width: root.px(24)
                                height: width
                                sourceSize: Qt.size(width, height)
                                smooth: !VLCStyle.redesign.svgExact(width, height, Screen.devicePixelRatio)
                                source: root.advancedExpanded ? "qrc:///redesign/icons/chevron-down/default.svg"
                                                              : "qrc:///redesign/icons/chevron-right/default.svg"
                                // closed, it points the way the text reads
                                mirror: LayoutMirroring.enabled && !root.advancedExpanded
                            }
                        }
                    }
                }

                SettingsOptionList {
                    id: advancedOptions
                    presentationData: settingsPresentation
                    width: parent.width
                    visible: advancedButton.visible && root.advancedExpanded
                    active: root.advancedExpanded
                    onResetAllRequested: confirmReset.open()
                    settingsModel: config
                    category: root.selectedCategory
                    filterMode: "advanced"
                    showExpert: developerMode.selected
                }


                // Advanced Options of the add-ons
                Column {
                    width: parent.width
                    visible: advancedButton.visible && root.advancedExpanded
                             && root.selectedCategory === "extensions"
                    Item {
                        width: parent.width
                        height: root.px(42)
                        Text {
                            id: installedOnlyLabel
                            anchors.left: parent.left
                            anchors.baseline: parent.verticalCenter
                            anchors.baselineOffset: VLCStyle.redesign.centeredBaseline(font.pixelSize)
                            // cut short before the toggle (a long translation)
                            width: Math.max(0, Math.min(implicitWidth, parent.width - installedOnlyToggle.width - root.px(20)))
                            elide: Text.ElideRight
                            text: qsTr("Show installed add-ons only")
                            color: root.c("#8F8F8F")
                            font.family: VLCStyle.redesign.fontFamily
                            font.pixelSize: root.px(14)
                            HoverHandler { id: installedOnlyHover }
                            ToolTip.visible: installedOnlyHover.hovered && installedOnlyLabel.truncated
                            ToolTip.text: installedOnlyLabel.text
                            ToolTip.delay: 650
                        }
                        SettingsToggle {
                            id: installedOnlyToggle
                            objectName: "settingsInstalledOnly"
                            anchors.right: parent.right
                            anchors.verticalCenter: parent.verticalCenter
                            on: extensions.installedOnly
                            onSwitched: (on) => extensions.installedOnly = on
                            Accessible.name: qsTr("Show installed add-ons only")
                        }
                    }
                    SettingsActionRow {
                        width: parent.width
                        label: qsTr("Plugins and extensions")
                        buttonText: qsTr("Open")
                        onClicked: DialogsProvider.pluginDialog()
                    }
                }

                Text {
                    visible: advancedButton.visible && root.advancedExpanded
                             && root.selectedCategory !== "general" && root.selectedCategory !== "extensions"
                             && advancedOptions.availableCount === 0
                    width: parent.width
                    text: qsTr("No advanced options on this page.")
                    wrapMode: Text.WordWrap
                    horizontalAlignment: Text.AlignLeft
                    color: root.c("#6B6B6B")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: root.px(14)
                }

                SettingsActionRow {
                    visible: advancedButton.visible && root.advancedExpanded
                             && root.selectedCategory === "general"
                    width: parent.width
                    label: qsTr("Welcome setup")
                    buttonText: qsTr("Open")
                    onClicked: {
                        if (root.requestClose())
                            DialogsProvider.firstRunDialog()
                    }
                }

                // Developer mode: every option of VLC and its modules (the
                // classic preferences, with their Expert view)
                SettingsActionRow {
                    visible: advancedButton.visible && root.advancedExpanded
                             && root.selectedCategory === "general" && developerMode.selected
                    width: parent.width
                    label: qsTr("All VLC options")
                    buttonText: qsTr("Open")
                    onClicked: {
                        if (root.requestClose())
                            DialogsProvider.nativePrefsDialog()
                    }
                }
            }
        }
    }

    // the dialog of the redesign, in the theme of the window (Qt's own
    // Dialog was a light box over the dark settings)
    Widgets.RedesignDialog {
        id: confirmReset
        objectName: "confirmResetAllSettings"
        title: qsTr("Reset all settings")
        acceptText: qsTr("Reset")
        preferredWidth: root.px(560)
        onAccepted: {
            config.resetAll()
            // nothing staged to keep: the settings are the defaults now
            root.saved = true
            root.close()
        }

        Widgets.RedesignDialogHeading {
            // (a popup of its own: not under the mirrored content)
            LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
            LayoutMirroring.childrenInherit: true
            text: qsTr("Reset all settings?")
            description: qsTr("Every setting of %1 goes back to its default.").arg("VLC Media Player Redesign")
        }
    }

    // What went wrong keeping a change (VLC refused it, a folder could not
    // be opened...): over the bottom of the page, the dialog stays open.
    // #191919 as the Advanced Options bar, the error colour of the redesign
    Rectangle {
        id: errorBar
        objectName: "settingsError"
        parent: root.contentItem
        z: 1
        readonly property string message: config.error || (outputDeviceSection.visible ? audioOutputPreview.lastError : "")
                                          || inlineEffects.error
        visible: message.length > 0
        // over the page, the sidebar on the right right to left
        x: LayoutMirroring.enabled ? root.px(24) : root.px(216 + 24)
        width: parent ? parent.width - root.px(216 + 24 + 24) : 0
        y: parent ? parent.height - height - root.px(16) : 0
        height: Math.max(root.px(48), errorText.implicitHeight + root.px(24))
        radius: root.px(6)
        color: root.c("#191919")
        border.width: 1
        border.color: root.c("#2C2C2C")

        Text {
            id: errorText
            anchors.left: parent.left
            anchors.leftMargin: root.px(16)
            anchors.right: discardButton.visible ? discardButton.left : parent.right
            anchors.rightMargin: root.px(16)
            anchors.verticalCenter: parent.verticalCenter
            text: errorBar.message
            wrapMode: Text.WordWrap
            maximumLineCount: 3
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignLeft
            // the error colour of the redesign, a dark red on the light grey
            color: VLCStyle.redesign.color("#E4A580", "#7a1414")
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: root.px(14)
            Accessible.role: Accessible.AlertMessage
            Accessible.name: text
        }
        // the changes VLC refused, given up to leave
        SettingsButton {
            id: discardButton
            objectName: "settingsDiscardChanges"
            visible: root.applyFailed
            anchors.right: parent.right
            anchors.rightMargin: root.px(8)
            anchors.verticalCenter: parent.verticalCenter
            // wider for a longer translation
            width: Math.max(root.px(150), implicitWidth)
            text: qsTr("Discard changes")
            onClicked: root.discardAndClose()
        }
    }

    // Keeps the title bar draggable while this modal dialog is open
    Widgets.CSDModalDragStrip { dialog: root }
}
