/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import QtQuick.Controls.Basic
import VLC.Style
import VLC.MainInterface
import VLC.Widgets as Widgets


Column {
    id: root
    Widgets.FilePicker { id: filePicker; ctx: MainCtx }
    // The labels of the options (a table of hundreds of texts): the one of
    // the dialog, shared by its lists (one each took 10 ms to make)
    property QtObject presentationData: null
    // false: no rows made (the list of another page, Advanced Options
    // closed: hidden, they took 9 ms to make at each opening); not the
    // visible of the list, which changes as the dialog is made and opens
    property bool active: true
    // The rows made at once when a page opens (the first screen); those
    // after it are made over the next frames (the page of the subtitles
    // held the window half a second making all its rows at once)
    property int immediateRows: 12
    property var settingsModel
    property string category: ""
    property string search: ""
    property string filterMode: "all"
    property string sectionFilter: ""
    property string excludedSection: ""
    property bool hideSectionHeadings: false
    // Developer mode: the expert options (the design leaves them out) show
    // under Advanced Options
    property bool showExpert: false
    // The subtitle languages (SettingsSubtitleLanguages): the Preferred
    // language row picks their default one
    property var subtitleLanguages: null
    // The names of the pages (the sidebar's), by their key: a search lists
    // the rows of every page, and names the page of each group before its
    // title ("Subtitles > Appearance"; two pages have an "Appearance", and
    // "Text color" alone did not say it is the subtitles', issue #100)
    property var categoryNames: ({})
    // Reset all settings was clicked (the dialog confirms it)
    signal resetAllRequested()
    readonly property int count: optionsRepeater.count
    // Whether the option of a row of the model shows in this list
    // Font size of the subtitles: by name (Relative) or in pixels, as Size values says
    function sizeModeHidden(key) {
        if (key !== "sub-text-scale" && key !== "freetype-fontsize")
            return false
        const pixels = Number((root.settingsModel.revision,
                               root.settingsModel.valueFor("redesign/subtitle-size-mode"))) === 1
        return (key === "freetype-fontsize") !== pixels
    }
    // "Translucent sidebar" shows only where it can do something: the window
    // has the system's blurred backdrop (not on GNOME), the system's
    // transparency effects are on (Windows 11 22H2 and later give the window
    // its backdrop whatever they say) and no contrast theme is in use.
    // Elsewhere the switch would change nothing
    function backdropHidden(key) {
        return key === "redesign/glass-sidebar"
               && (!MainCtx.hasAcrylicSurface || !MainCtx.systemTransparency || VLCStyle.redesign.highContrast)
    }
    // A search shows the rows whose label, section or help (the text of
    // their (i)) holds the text: what the page shows, not the keys of VLC
    // ("Shuffle" is "random"; every key of the interface starts with "qt").
    // Worked out once per text, not for each row and the rows before it
    readonly property var searchMatches: {
        const count = optionsRepeater.count
        if (!root.search.length)
            return null
        const text = root.search.toLowerCase()
        const matches = []
        for (let i = 0; i < count; ++i) {
            const key = root.settingsModel.keyAt(i)
            const entry = presentationData.entry(key, root.settingsModel.labelAt(i))
            // a row shown again elsewhere is found once
            matches.push(!key.startsWith("x-mirror:")
                         && (String(entry.label || "").toLowerCase().includes(text)
                             || String(entry.section || "").toLowerCase().includes(text)
                             || root.settingsModel.helpAt(i).toLowerCase().includes(text)))
        }
        return matches
    }
    function entryVisible(i) {
        const key = root.settingsModel.keyAt(i)
        const entry = presentationData.entry(key, root.settingsModel.labelAt(i))
        return !entry.hidden && (!entry.expert || root.showExpert) && !sizeModeHidden(key) && !backdropHidden(key)
               && (filterMode === "all" || (filterMode === "advanced") === entry.advanced)
               && (!sectionFilter || entry.section === sectionFilter)
               && (!excludedSection || entry.section !== excludedSection)
               && (!root.searchMatches || !!root.searchMatches[i])
    }
    // A new category can have as many rows as the last one: the rows shown
    // are worked out again when the model is rebuilt
    property int _rowsRevision: 0
    Connections {
        target: root.settingsModel
        function onModelReset() { ++root._rowsRevision }
    }
    // Whether each row shows, and the row shown before it (-1: none),
    // worked out once for the list: each row looking back through the rows
    // before it took the time of the square of the rows on every key typed.
    // (A row still asks for itself whether it shows: a row created while
    // the model is rebuilt would read the rows of the last one here.)
    readonly property var shownRows: {
        root._rowsRevision
        const shown = []
        for (let i = 0; i < optionsRepeater.count; ++i)
            shown.push(entryVisible(i))
        return shown
    }
    readonly property var previousShownRows: {
        const previous = []
        let last = -1
        for (let i = 0; i < shownRows.length; ++i) {
            previous.push(last)
            if (shownRows[i])
                last = i
        }
        return previous
    }
    readonly property int availableCount: shownRows.filter(shown => shown).length
    width: parent ? parent.width : implicitWidth
    spacing: 0

    Repeater {
        id: optionsRepeater
        model: root.active ? root.settingsModel : null
        delegate: Column {
            width: root.width
            spacing: 0
            readonly property var presentation: presentationData.entry(model.key, model.label)
            // A category can place an inline effect panel between native option groups.
            visible: root.entryVisible(index)
            // The row shown before this one in the list (-1: the first one)
            readonly property int previousVisible: root.previousShownRows[index] ?? -1
            readonly property string previousSection: previousVisible >= 0
                ? presentationData.entry(root.settingsModel.keyAt(previousVisible), "").section : ""
            // (in a search: the group of another page starts with its title too)
            readonly property bool pageChanged: root.search.length > 0 && previousVisible >= 0
                && root.settingsModel.categoryAt(previousVisible) !== (model.category ?? "")
            readonly property string pageName: root.search.length > 0
                ? (root.categoryNames[model.category ?? ""] ?? "") : ""

            // Section title of the design: Inter Medium 16 #C6C6C6, 10 px
            // above and below, 20 px after the previous section
            Text {
                id: sectionTitle
                visible: !root.hideSectionHeadings
                         && (root.filterMode !== "advanced" || !!presentation.heading)
                         && (previousVisible < 0 || presentation.section !== previousSection || pageChanged)
                width: parent.width
                // whole pixels: the rows below stay on the pixel grid
                height: visible ? VLCStyle.dp(previousVisible < 0 ? 39 : 59, VLCStyle.scale) : 0
                // the baseline where the design puts it (the line 10 px from
                // the top), whatever the line metrics of Qt
                topPadding: Math.round(VLCStyle.redesign.textBaseline(VLCStyle.dp(previousVisible < 0 ? 10 : 30, VLCStyle.scale),
                                                                      font.pixelSize)) - titleMetrics.ascent
                FontMetrics { id: titleMetrics; font: sectionTitle.font }
                text: pageName.length > 0 && presentation.section.length > 0
                      ? pageName + " › " + presentation.section
                      : pageName.length > 0 ? pageName : presentation.section
                textFormat: Text.PlainText
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignLeft
                color: VLCStyle.redesign.color("#C6C6C6", "#2e2e2e")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: VLCStyle.dp(16, VLCStyle.scale)
                font.weight: Font.Medium
            }

            // Equalizer of the design: the bar (or the open panel), 5 px
            // above and below as a row
            // (the editors of a row are only created for a row shown: a
            // page creates them for each option of its category)
            Loader {
                width: parent.width
                active: parent.visible && presentation.editor === "equalizer"
                sourceComponent: Item {
                    height: equalizerPanel.implicitHeight + VLCStyle.dp(10, VLCStyle.scale)
                    SettingsEqualizerPanel {
                        id: equalizerPanel
                        y: VLCStyle.dp(5, VLCStyle.scale)
                        width: parent.width
                        // the bands of the user, else those of the preset
                        readonly property var preset: presentation.editor === "equalizer"
                            ? (root.settingsModel.revision, root.settingsModel.equalizerPreset(
                                   String(root.settingsModel.valueFor("equalizer-preset")))) : []
                        bands: String(model.value || "").trim().length
                               ? String(model.value).trim().split(/\s+/).map(Number)
                               : preset.slice(1)
                        preamp: (root.settingsModel.revision,
                                 Number(root.settingsModel.valueFor("equalizer-preamp") ?? 12))
                        onBandsEdited: (bands) => root.settingsModel.setValue(model.key,
                                                      bands.map(v => v.toFixed(1)).join(" "))
                        onPreampEdited: (preamp) => root.settingsModel.setValue("equalizer-preamp", preamp)
                    }
                }
            }

            Loader {
                width: parent.width
                active: parent.visible && presentation.editor !== "equalizer"
                // (below the first screen and not in a search: made a few at
                // a frame, the page first, its end a moment later)
                asynchronous: index >= root.immediateRows && !root.search.length
                // the roles of a row read undefined for a moment while the
                // list is rebuilt: fall back to empty values
                sourceComponent: SettingsOptionRow {
                    settingKey: model.key ?? ""
                    label: presentation.label ?? ""
                    accessibleLabel: presentation.accessible || presentation.label || ""
                    help: model.help ?? ""
                    settingType: model.type ?? ""
                    settingValue: model.key === "sub-language" && root.subtitleLanguages
                                  ? root.subtitleLanguages.primary
                                  // the equalizer off: no preset (Figma 3180:17398)
                                  : model.key === "equalizer-preset"
                                    && !(root.settingsModel.revision, root.settingsModel.valueFor("x-filter:equalizer"))
                                  ? "none" : model.value
                    choices: {
                        const labels = presentation.choiceLabels
                        // Wheels: the core's "reversed" seek (3, of a config from
                        // before 0.7.1 until it is moved) reads as Seek too
                        const setting = (model.key ?? "").replace(/^x-mirror:/, "")
                        // Figma "EQ presets" (2372:8487): None (the equalizer
                        // off), then the presets with their curve
                        if (setting === "equalizer-preset" && model.choices)
                            return [{ value: "none", label: qsTr("None") }].concat(model.choices.map(choice => ({
                                value: choice.value, label: choice.label,
                                icon: "qrc:///redesign/icons/eq-" + String(choice.value).toLowerCase() })))
                        // Figma "Audio Visualizer" (2372:8639): the effects
                        // of the visualizer with their icon (the VU meter,
                        // not drawn there, with the gauge of the icon set)
                        if (setting === "x-visualizer" && model.choices) {
                            const icons = { spectrometer: "spectrometer", scope: "scope",
                                            spectrum: "spectrum", waveform: "waveform", vuMeter: "vumeter" }
                            return model.choices.map(choice => icons[choice.value]
                                ? { value: choice.value, label: choice.label,
                                    icon: "qrc:///redesign/icons/" + icons[choice.value] }
                                : choice)
                        }
                        if (setting === "hotkeys-y-wheel-mode" || setting === "hotkeys-x-wheel-mode")
                            return [{ value: -1, label: qsTr("Nothing") }, { value: 0, label: qsTr("Volume") },
                                    { value: model.value === 3 ? 3 : 2, label: qsTr("Seek") }]
                        if (presentation.editor === "boolchoice" && labels)
                            return [{ value: false, label: labels[false] }, { value: true, label: labels[true] }]
                        if (!labels || !model.choices)
                            return model.choices || []
                        const named = model.choices.map(choice => ({ value: choice.value,
                                                                     label: labels[choice.value] ?? choice.label }))
                        // the default of VLC as a choice of its own, shown for
                        // that value; not when it is one of the choices (its
                        // name would never show)
                        return presentation.defaultChoice
                               && !model.choices.some(choice => choice.value === model.defaultValue)
                            ? [{ value: model.defaultValue, label: presentation.defaultChoice }].concat(named)
                            : named
                    }
                    minimum: model.minimum
                    maximum: model.maximum
                    editorKind: presentation.editor
                    showInfo: presentation.info !== undefined ? presentation.info : (model.help ?? "").length > 0
                    infoGap: presentation.infoGap !== undefined ? presentation.infoGap : 10
                    unit: presentation.unit || ""
                    onValue: model.defaultValue
                    // (kept by an option of the audio output chosen)
                    otherValue: model.key === "volume-save"
                                ? (root.settingsModel.revision, root.settingsModel.startupVolume())
                                : undefined
                    onCommitOther: (value) => root.settingsModel.setStartupVolume(value)
                    defaultText: model.type === "directory" ? root.settingsModel.defaultText(model.key) : ""
                    displayValue: model.type === "directory"
                                  ? root.settingsModel.displayPath(String(model.value || "").length
                                                                   ? String(model.value) : defaultText)
                                  : ""
                    dirty: !!model.dirty
                    onCommit: (value) => {
                        if (settingKey === "sub-language" && root.subtitleLanguages) {
                            root.subtitleLanguages.pickPrimary(value)
                        } else if (settingKey === "equalizer-preset") {
                            // None turns the equalizer off, a preset on
                            root.settingsModel.setValue("x-filter:equalizer", value !== "none")
                            if (value !== "none")
                                root.settingsModel.setValue(settingKey, value)
                        } else {
                            root.settingsModel.setValue(settingKey, value)
                        }
                    }
                    decimals: presentation.decimals
                    rowHeight: presentation.rowHeight || 0
                    fieldHeight: presentation.fieldHeight || 0
                    defaultDisplay: presentation.defaultDisplay || ""
                    controlTop: presentation.controlTop
                    labelsBaseline: presentation.labelsBaseline
                    // files opened from the file manager go to the running
                    // window by themselves (that option alone, VLC's
                    // system_Configure): adding them to the queue applies
                    // when either sends them there
                    // (macOS sends them to the running app itself: no
                    // option for it)
                    available: (model.key !== "playlist-enqueue"
                                || !root.settingsModel.hasOption("one-instance")
                                || !!(root.settingsModel.revision, root.settingsModel.valueFor("one-instance"))
                                || !!(root.settingsModel.revision,
                                      root.settingsModel.valueFor("one-instance-when-started-from-file")))
                               // the mouse sensitivity of the controls in
                               // fullscreen, and where it shows them: while
                               // the mouse shows them
                               && ((model.key !== "qt-fs-sensitivity" && model.key !== "qt-fs-edge-bars")
                                   || !!(root.settingsModel.revision, root.settingsModel.valueFor("qt-fs-controller")))
                               && (!(model.key ?? "").endsWith("-caching") || model.category !== "network"
                                   || Number((root.settingsModel.revision, root.settingsModel.valueFor("x-buffering"))) === 4)
                    placeholder: presentation.placeholder || ""
                    valueShown: model.key !== "http-port"
                                || !!(root.settingsModel.revision, root.settingsModel.valueFor("x-web-remote"))
                    // The web interface without a password only shows a page
                    // asking for one (http.lua)
                    readonly property bool webRemoteLocked: model.key === "x-web-remote" && !!model.value
                        && (root.settingsModel.revision, root.settingsModel.hasOption("http-password"))
                        && !String(root.settingsModel.valueFor("http-password") || "").length
                    note: {
                        const notes = []
                        if (webRemoteLocked)
                            notes.push(qsTr("Set a web remote password in the Advanced Options: the remote stays locked without one."))
                        // the few settings VLC can only read when it starts
                        // (its command line, the interface, the media
                        // library), once changed
                        if (presentation.restart && model.pendingRestart)
                            notes.push(qsTr("Applies the next time VLC starts"))
                        // what still shows the controls whatever the choice
                        if (model.key === "qt-fs-shortcut-feedback")
                            notes.push(qsTr("Moving the mouse or pressing Tab still shows the controls."))
                        return notes.join(" ")
                    }
                    noteWarning: webRemoteLocked
                    onColorRequested: {
                        const rgb = filePicker.chooseColor(Number(settingValue), label)
                        if (rgb >= 0)
                            root.settingsModel.setValue(settingKey, rgb)
                    }
                    onBrowseRequested: {
                        if (editorKind === "directory") {
                            const titles = {
                                "snapshot-path": qsTr("Choose a snapshot folder"),
                                "input-timeshift-path": qsTr("Choose a time-shift buffer folder"),
                                "input-record-path": qsTr("Choose a recording folder")
                            }
                            const folder = filePicker.chooseFolder(titles[settingKey] || qsTr("Choose a folder"))
                            if (folder.toString() !== "")
                                root.settingsModel.setDirectoryUrl(settingKey, folder)
                        } else if (editorKind === "openfile") {
                            const file = filePicker.chooseOpenFile(qsTr("Choose a skin"),
                                                                   qsTr("Skin files (*.vlt *.wsz *.xml)"))
                            if (file.length) root.settingsModel.setValue(settingKey, file)
                        } else if (editorKind === "savefile") {
                            const file = filePicker.chooseSaveFile(qsTr("Choose a log file"), String(settingValue || ""))
                            if (file.length) root.settingsModel.setValue(settingKey, file)
                        }
                    }
                }
            }

            // (built in the list that shows the row only: each holds a model
            // of the media library)
            Loader {
                width: parent.width
                active: parent.visible && root.category === "privacy" && root.search.length === 0
                        && model.key === "redesign/recentplay-filter"
                sourceComponent: SettingsPrivacyActions { width: root.width }
            }

            // the folders of the media library, under its switch (issue #81)
            Loader {
                width: parent.width
                active: parent.visible && root.category === "library" && root.search.length === 0
                        && model.key === "media-library-enabled"
                sourceComponent: SettingsLibraryFolders { width: root.width }
            }

            // Open configurations folder, Reset all settings: after the
            // advanced rows of Diagnostics in the design
            Loader {
                width: parent.width
                active: parent.visible && root.category === "general" && root.filterMode === "advanced"
                        && model.key === "stats"
                sourceComponent: Column {
                    width: root.width
                    SettingsActionRow {
                        width: parent.width
                        label: qsTr("Open configurations folder")
                        help: qsTr("Shows the folder of the settings of VLC.")
                        buttonText: qsTr("Open")
                        buttonWidth: VLCStyle.dp(100, VLCStyle.scale)
                        onClicked: root.settingsModel.openConfigFolder()
                    }
                    SettingsActionRow {
                        width: parent.width
                        label: qsTr("Reset all settings")
                        help: qsTr("Puts every setting of VLC back to its default.")
                        buttonText: qsTr("Reset")
                        buttonWidth: VLCStyle.dp(100, VLCStyle.scale)
                        destructive: true
                        onClicked: root.resetAllRequested()
                    }
                }
            }

            // "Rescan plugins" ends Smooth Playback in the design (not on
            // macOS: the cache is in the signed app, made with it; the row of
            // the process priority is not on Linux, where the folder of the
            // plugins is often read-only)
            Loader {
                width: parent.width
                active: parent.visible && root.category === "performance" && root.search.length === 0
                        && root.filterMode !== "advanced" && model.key === (Qt.platform.os === "windows" ? "redesign/process-priority" : "drop-late-frames")
                        && Qt.platform.os !== "osx" && Qt.platform.os !== "macos"
                        && root.settingsModel.canRescanPlugins
                sourceComponent: SettingsActionRow {
                    width: root.width
                    label: qsTr("Rescan plugins")
                    // (while it scans the button says so: a press answered nothing that could be seen)
                    buttonText: root.settingsModel.rescanningPlugins ? qsTr("Scanning...") : qsTr("Rescan")
                    onClicked: root.settingsModel.rescanPlugins()
                }
            }
        }
    }
}
