/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 *****************************************************************************/
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic as Controls
import QtQuick.Templates as T

import VLC.MainInterface
import VLC.Player
import VLC.Widgets as Widgets
import VLC.Style
import VLC.Dialogs

Controls.Popup {
    id: root
    objectName: "toolbarEditorDialog"
    parent: Controls.Overlay.overlay
    // Figma "Add Subtitles to Playlist/Folder" (the dialog of the design):
    // 1048 x 655, 23 above the middle. Only the panel: a popup takes every
    // press inside its bounds, and the player under it is edited in place
    // (its controls dragged around, Figma "Player - customize")
    width: Math.min(VLCStyle.dp(1048, VLCStyle.scale), (parent ? parent.width : 0) - VLCStyle.dp(32, VLCStyle.scale))
    height: Math.min(VLCStyle.dp(94 + 489 + 72, VLCStyle.scale), (parent ? parent.height : 0) - VLCStyle.dp(32, VLCStyle.scale))
    x: Math.round(((parent ? parent.width : 0) - width) / 2)
    y: Math.max(VLCStyle.dp(16, VLCStyle.scale),
                Math.round(((parent ? parent.height : 0) - height) / 2 - VLCStyle.dp(23, VLCStyle.scale)))
    margins: 0
    padding: 0
    modal: false
    dim: false
    focus: true
    closePolicy: Controls.Popup.CloseOnEscape
    background: Item {}

    signal unload()
    property bool saved: false
    // popups inherit from their window: the palette of the interface, or the
    // controls in it draw in magenta
    Theme.palette: VLCStyle.palette
    Theme.colorSet: Theme.Window

    // Undo and Redo: each layout of the profile's bars before a change (as
    // the controls are dropped, moved, removed); Cancel still leaves them all
    QtObject {
        id: history
        property var undoStack: []
        property var redoStack: []
        property var current: null
        readonly property var profile: MainCtx.controlbarProfileModel.currentModel
        readonly property bool canUndo: undoStack.length > 0
        readonly property bool canRedo: redoStack.length > 0

        function _same(a, b) {
            return JSON.stringify(a) === JSON.stringify(b)
        }
        function reset() {
            undoStack = []
            redoStack = []
            current = profile ? profile.layout() : null
            toolbarEditor.usedControls = used()
        }
        // after a change (later: the drops change the models after their
        // event; an undo puts the layout back bar after bar)
        function changed() {
            if (!profile)
                return
            const now = profile.layout()
            toolbarEditor.usedControls = used()
            if (current === null || _same(now, current))
                return
            undoStack = undoStack.concat([current]).slice(-100)
            redoStack = []
            current = now
        }
        function undo() {
            if (!canUndo || !profile)
                return
            redoStack = redoStack.concat([current])
            current = undoStack[undoStack.length - 1]
            undoStack = undoStack.slice(0, -1)
            profile.setLayout(current)
            toolbarEditor.usedControls = used()
        }
        function redo() {
            if (!canRedo || !profile)
                return
            undoStack = undoStack.concat([current])
            current = redoStack[redoStack.length - 1]
            redoStack = redoStack.slice(0, -1)
            profile.setLayout(current)
            toolbarEditor.usedControls = used()
        }
        // every control of the bar edited (the player view's)
        function used() {
            const layout = profile ? profile.layout() : {}
            const zones = layout[String(VLCStyle.customizedBar)] ?? []
            let ids = []
            for (const zone of zones)
                ids = ids.concat(zone)
            return ids
        }
    }
    Connections {
        target: VLCStyle
        enabled: root.opened
        function onCustomizedBarChanged() { toolbarEditor.usedControls = history.used() }
    }
    Connections {
        target: history.profile
        enabled: root.opened
        function onControlListChanged() { Qt.callLater(history.changed) }
    }
    Connections {
        target: MainCtx.controlbarProfileModel
        enabled: root.opened
        // another profile chosen: its own history
        function onSelectedProfileChanged() { Qt.callLater(history.reset) }
    }
    // (not while a control is dragged: its zone would be made again under it;
    // Ctrl+Y is Redo's key on Windows already: two matches of one key come as
    // "ambiguous")
    readonly property bool _historyKeys: root.opened && !namePrompt.visible && !deleteConfirmation.visible
                                         && !VLCStyle.customizeDragging && !toolbarEditor.dragActive
    Shortcut {
        enabled: root._historyKeys
        sequences: [StandardKey.Undo]
        onActivated: history.undo()
        onActivatedAmbiguously: history.undo()
    }
    Shortcut {
        enabled: root._historyKeys
        sequences: [StandardKey.Redo, "Ctrl+Y"]
        onActivated: history.redo()
        onActivatedAmbiguously: history.redo()
    }

    onOpened: {
        VLCStyle.customizing = true
        saved = false
        MainCtx.holdGlobalShortcuts(root, true)
        // Retain the current profile as the rollback point for Cancel/Escape.
        // (opened for another profile: that was kept before it was chosen)
        const action = MainCtx.controlbarProfileModel.takeProfileAction()
        if (!action)
            MainCtx.controlbarProfileModel.save(false)
        MainCtx.controlbarProfileModel.editing = true
        closeButton.forceActiveFocus(Qt.PopupFocusReason)
        // "New profile", or Rename, Clone, Delete of a profile, opened the
        // editor: the name or the confirmation first
        root.profileAction(action)
        history.reset()
    }
    onVisibleChanged: if (!visible && opened) close()
    // VLC quits with the editor open: as Cancel (it is destroyed unclosed; the
    // profile it was opened for left its settings in use)
    Connections {
        target: MainCtx
        function onInterfaceUnloading() {
            if (root.opened && !root.saved)
                MainCtx.controlbarProfileModel.reload()
        }
    }
    onClosed: {
        // before the shortcuts come back: the prompts give them back too
        namePrompt.close()
        deleteConfirmation.close()
        VLCStyle.customizing = false
        VLCStyle.customizeDragging = false
        MainCtx.controlbarProfileModel.editing = false
        if (!saved)
            MainCtx.controlbarProfileModel.reload()
        MainCtx.holdGlobalShortcuts(root, false)
        // opened from the library: back to it (unless something plays now)
        if (VLCStyle.customizeFromLibrary) {
            VLCStyle.customizeFromLibrary = false
            if (Player.playingState === Player.PLAYING_STATE_STOPPED)
                MainCtx.playerView = false
        }
        unload()
    }

    function saveEditor() {
        if (!MainCtx.controlbarProfileModel.save())
            return
        saved = true
        close()
    }

    // What New, Rename and Clone do with the name given: the profile made
    // (or renamed) is the one edited, kept by Save, dropped by Cancel
    function applyName(mode, name) {
        const model = MainCtx.controlbarProfileModel
        if (mode === "rename")
            return model.renameSelectedProfile(name)
        if (mode === "clone")
            return model.cloneSelectedProfile(name) >= 0
        return model.createProfile(name) >= 0
    }

    // "new", "rename", "clone" (the name asked) or "delete" (confirmed)
    function profileAction(action) {
        if (action === "delete")
            deleteConfirmation.open()
        else if (action)
            namePrompt.openFor(action)
    }

    contentItem: Item {
        // a screen reader names the dialog
        Accessible.role: Accessible.Dialog
        Accessible.name: qsTr("Customize Player")

        id: scene

        // a popup does not inherit the mirroring of the window (right to left)
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        // A strip over the player's control bar, kept hidden: the bar of the
        // player is edited in place.
        Rectangle {
            id: playerDropHost
            objectName: "toolbarEditorPlayerDropHost"
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            // the bar of the player is edited in place: no strip
            visible: false
            height: 0
            color: VLCStyle.redesign.color("#1b1b1b", "#ababaa")
            border.color: VLCStyle.redesign.color("#343434", root.Theme.border)
            border.width: 1
        }

        // the panel: the whole popup
        Item {
            id: panel
            objectName: "toolbarEditorPanel"
            anchors.fill: parent

            readonly property real radius: VLCStyle.dp(14, VLCStyle.scale)

            MouseArea { anchors.fill: parent; acceptedButtons: Qt.AllButtons }

            // #0E0E0E 95 %, shadow 0 8 blur 15 #000000 46 %
            Rectangle {
                anchors.fill: parent
                radius: panel.radius
                color: VLCStyle.redesign.color(Qt.rgba(14 / 255, 14 / 255, 14 / 255, 0.95), root.Theme.bg.primary)

                Widgets.RoundedRectangleShadow {
                    yOffset: VLCStyle.dp(8, VLCStyle.scale)
                    blurRadius: 7.5 * VLCStyle.scale // (dp() rounds to whole pixels)
                    color: Qt.rgba(0, 0, 0, 0.46)
                }
            }

            // "Frame 120": #090909, radius 14 on top, padding 9, gap 12
            // (taller when the description takes two lines)
            Rectangle {
                id: head
                width: parent.width
                height: VLCStyle.dp(94, VLCStyle.scale) + Math.max(0, descriptionText.height - VLCStyle.dp(32, VLCStyle.scale))
                radius: panel.radius
                color: VLCStyle.redesign.color("#090909", "#dedede")
                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: panel.radius
                    color: parent.color
                }

                // the title and the close button
                Item {
                    x: VLCStyle.dp(9, VLCStyle.scale)
                    y: VLCStyle.dp(9, VLCStyle.scale)
                    width: parent.width - 2 * x
                    height: VLCStyle.dp(32, VLCStyle.scale)

                    // 10 from the start, up to 16 before the close button
                    // (right to left: mirrored)
                    Text {
                        id: titleText
                        x: LayoutMirroring.enabled ? parent.width - width - VLCStyle.dp(10, VLCStyle.scale)
                                                   : VLCStyle.dp(10, VLCStyle.scale)
                        width: Math.max(0, parent.width - closeButton.width - historyButtons.width
                                           - VLCStyle.dp(10, VLCStyle.scale) - VLCStyle.dp(16, VLCStyle.scale))
                        height: parent.height
                        elide: Text.ElideRight
                        horizontalAlignment: Text.AlignLeft
                        Controls.ToolTip.visible: titleHover.hovered && titleText.truncated
                        Controls.ToolTip.text: titleText.text
                        Controls.ToolTip.delay: 650
                        HoverHandler { id: titleHover }
                        text: qsTr("Customize Player")
                        color: VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e")
                        font.family: VLCStyle.redesign.fontFamily
                        font.pixelSize: VLCStyle.dp(14, VLCStyle.scale)
                        verticalAlignment: Text.AlignTop
                        topPadding: VLCStyle.redesign.textBaseline(Math.round((height - Math.round(1.2109375 * font.pixelSize)) / 2),
                                                                   font.pixelSize) - titleMetrics.ascent
                        FontMetrics {
                            id: titleMetrics
                            font: titleText.font
                        }
                    }

                    // Undo and Redo, before the close button (Ctrl+Z, Ctrl+Y)
                    Row {
                        id: historyButtons
                        anchors.right: closeButton.left
                        anchors.rightMargin: VLCStyle.dp(4, VLCStyle.scale)
                        spacing: VLCStyle.dp(2, VLCStyle.scale)
                        Repeater {
                            model: [{ icon: "undo", text: qsTr("Undo"), redo: false },
                                    { icon: "redo", text: qsTr("Redo"), redo: true }]
                            delegate: T.Button {
                                id: historyButton
                                required property var modelData
                                width: VLCStyle.dp(32, VLCStyle.scale)
                                height: VLCStyle.dp(32, VLCStyle.scale)
                                padding: VLCStyle.dp(4, VLCStyle.scale)
                                enabled: (modelData.redo ? history.canRedo : history.canUndo)
                                         && !VLCStyle.customizeDragging && !toolbarEditor.dragActive
                                activeFocusOnTab: true
                                Accessible.name: modelData.text
                                onClicked: modelData.redo ? history.redo() : history.undo()
                                Controls.ToolTip.visible: hovered
                                Controls.ToolTip.text: modelData.text
                                Controls.ToolTip.delay: 650
                                background: Rectangle {
                                    radius: VLCStyle.dp(4, VLCStyle.scale)
                                    color: historyButton.enabled && (historyButton.hovered || historyButton.down)
                                           ? VLCStyle.redesign.color(VLCStyle.redesign.controlHoverBackground, "#9c9c9b")
                                           : "transparent"
                                    border.width: historyButton.visualFocus ? 1 : 0
                                    border.color: VLCStyle.redesign.focusColor
                                }
                                contentItem: Image {
                                    // (mirrored right to left: undo points to the start)
                                    mirror: historyButton.LayoutMirroring.enabled
                                    source: "qrc:///redesign/icons/" + historyButton.modelData.icon + "/default.svg"
                                    sourceSize: Qt.size(VLCStyle.redesign.iconSize, VLCStyle.redesign.iconSize)
                                    fillMode: Image.Pad
                                    smooth: true
                                    opacity: historyButton.enabled ? 1 : 0.35
                                }
                            }
                        }
                    }

                    T.Button {
                        id: closeButton
                        objectName: "toolbarEditorClose"
                        anchors.right: parent.right
                        width: VLCStyle.dp(32, VLCStyle.scale)
                        height: VLCStyle.dp(32, VLCStyle.scale)
                        padding: VLCStyle.dp(4, VLCStyle.scale)
                        Accessible.name: qsTr("Cancel and close")
                        onClicked: root.close()
                        background: Rectangle {
                            radius: VLCStyle.dp(4, VLCStyle.scale)
                            color: (closeButton.hovered || closeButton.down)
                                   ? VLCStyle.redesign.color(VLCStyle.redesign.controlHoverBackground, "#9c9c9b")
                                   : "transparent"
                            border.width: closeButton.visualFocus ? 1 : 0
                            border.color: VLCStyle.redesign.focusColor
                        }
                        contentItem: Image {
                            source: "qrc:///redesign/icons/close/default.svg"
                            sourceSize: Qt.size(VLCStyle.redesign.iconSize, VLCStyle.redesign.iconSize)
                            fillMode: Image.Pad
                            smooth: true
                        }
                    }
                }

                // the description: one line of the 32 of the design, two for
                // a longer translation (the header grows)
                Text {
                    id: descriptionText
                    x: LayoutMirroring.enabled ? parent.width - width - VLCStyle.dp(9 + 10, VLCStyle.scale)
                                               : VLCStyle.dp(9 + 10, VLCStyle.scale)
                    y: VLCStyle.dp(9 + 32 + 12, VLCStyle.scale)
                    width: parent.width - VLCStyle.dp(9 + 10, VLCStyle.scale) - VLCStyle.dp(9, VLCStyle.scale)
                    height: Math.max(VLCStyle.dp(32, VLCStyle.scale), implicitHeight)
                    text: qsTr("Drag items around and out of the box below to re-order them. Drag items into the box to remove them from the player.")
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                    horizontalAlignment: Text.AlignLeft
                    color: VLCStyle.redesign.color("#6B6B6B", "#6b6b6b")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: VLCStyle.dp(14, VLCStyle.scale)
                    verticalAlignment: Text.AlignTop
                    // the first line centred in the 32 of the design
                    topPadding: VLCStyle.redesign.textBaseline(Math.round((VLCStyle.dp(32, VLCStyle.scale) - Math.round(1.2109375 * font.pixelSize)) / 2),
                                                               font.pixelSize) - descriptionMetrics.ascent
                    FontMetrics {
                        id: descriptionMetrics
                        font: descriptionText.font
                    }
                }
            }

            // "Frame 124": the palette, padding 34
            ToolbarEditor {
                id: toolbarEditor
                objectName: "toolbarEditorContents"
                x: VLCStyle.dp(34, VLCStyle.scale)
                y: head.height + VLCStyle.dp(34, VLCStyle.scale)
                width: parent.width - 2 * x
                height: parent.height - y - foot.height - VLCStyle.dp(34, VLCStyle.scale)
                previewHost: playerDropHost
            }

            // "Frame 225": padding 20, Cancel and Save
            Item {
                id: foot
                anchors.bottom: parent.bottom
                width: parent.width
                height: VLCStyle.dp(72, VLCStyle.scale)

                readonly property bool changed: !!MainCtx.controlbarProfileModel.currentModel
                                                && MainCtx.controlbarProfileModel.currentModel.dirty

                // Cancel at the start, Save at the end (right to left:
                // mirrored); 100 wide, wider for a longer word
                T.Button {
                    id: cancelButton
                    objectName: "toolbarEditorCancel"
                    x: LayoutMirroring.enabled ? parent.width - width - VLCStyle.dp(20, VLCStyle.scale)
                                               : VLCStyle.dp(20, VLCStyle.scale)
                    y: VLCStyle.dp(20, VLCStyle.scale)
                    width: Math.max(VLCStyle.dp(100, VLCStyle.scale),
                                    cancelLabel.implicitWidth + 2 * VLCStyle.dp(16, VLCStyle.scale))
                    height: VLCStyle.dp(32, VLCStyle.scale)
                    text: qsTr("Cancel")
                    activeFocusOnTab: true
                    onClicked: root.close()
                    background: Rectangle {
                        radius: VLCStyle.dp(6, VLCStyle.scale)
                        color: cancelButton.down || cancelButton.hovered
                               ? VLCStyle.redesign.color(VLCStyle.redesign.controlHoverBackground, "#9c9c9b")
                               : VLCStyle.redesign.color(VLCStyle.redesign.playerControlBackground, "#ababaa")
                        // the frame of the window: #1B1B1B melts into the
                        // card (docs/MASTER-PLAN.md section 6)
                        border.width: 1
                        border.color: cancelButton.visualFocus ? VLCStyle.redesign.focusColor
                                                               : VLCStyle.redesign.color(VLCStyle.redesign.windowBorder)
                    }
                    contentItem: Text {
                        id: cancelLabel
                        textFormat: Text.PlainText
                        text: cancelButton.text
                        color: VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e")
                        font.family: VLCStyle.redesign.fontFamily
                        font.pixelSize: VLCStyle.dp(14, VLCStyle.scale)
                        font.weight: Font.DemiBold
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }

                Text {
                    id: footError
                    anchors.left: cancelButton.right
                    anchors.leftMargin: VLCStyle.dp(16, VLCStyle.scale)
                    anchors.right: saveButton.left
                    anchors.rightMargin: VLCStyle.dp(16, VLCStyle.scale)
                    anchors.verticalCenter: cancelButton.verticalCenter
                    visible: !!MainCtx.controlbarProfileModel.lastError
                    textFormat: Text.PlainText
                    text: MainCtx.controlbarProfileModel.lastError
                    color: VLCStyle.redesign.color("#e4a580", "#c62828")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: VLCStyle.redesign.fontSmall
                    elide: Text.ElideRight
                    horizontalAlignment: Text.AlignLeft
                    HoverHandler { id: footErrorHover }
                    Controls.ToolTip.visible: footErrorHover.hovered && footError.truncated
                    Controls.ToolTip.text: footError.text
                    Controls.ToolTip.delay: 650
                    Accessible.role: Accessible.AlertMessage
                }

                // Figma: #371F06 and the accent; until something changed, at
                // half its luminosity (the greys it gives over the dialog)
                T.Button {
                    id: saveButton
                    objectName: "toolbarEditorSave"
                    x: LayoutMirroring.enabled ? VLCStyle.dp(20, VLCStyle.scale)
                                               : parent.width - width - VLCStyle.dp(20, VLCStyle.scale)
                    y: VLCStyle.dp(20, VLCStyle.scale)
                    width: Math.max(VLCStyle.dp(100, VLCStyle.scale),
                                    saveLabel.implicitWidth + 2 * VLCStyle.dp(16, VLCStyle.scale))
                    height: VLCStyle.dp(32, VLCStyle.scale)
                    text: qsTr("Save")
                    // a layout changed, or profiles added, renamed, deleted
                    // or chosen
                    enabled: foot.changed || MainCtx.controlbarProfileModel.modified
                    activeFocusOnTab: true
                    onClicked: root.saveEditor()
                    background: Rectangle {
                        radius: VLCStyle.dp(6, VLCStyle.scale)
                        color: !saveButton.enabled ? VLCStyle.redesign.color("#191919", "#ababaa")
                               : saveButton.down ? Qt.lighter(VLCStyle.redesign.accentBackground, 1.15)
                                                 : VLCStyle.redesign.accentBackground
                        border.width: saveButton.visualFocus ? 1 : 0
                        border.color: VLCStyle.redesign.focusColor
                    }
                    contentItem: Text {
                        id: saveLabel
                        textFormat: Text.PlainText
                        text: saveButton.text
                        color: saveButton.enabled ? VLCStyle.redesign.accent
                                                  : VLCStyle.redesign.color("#4C4C4C", "#8e8e8d")
                        font.family: VLCStyle.redesign.fontFamily
                        font.pixelSize: VLCStyle.dp(14, VLCStyle.scale)
                        font.weight: Font.DemiBold
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }

            // the frame of the main window, over the title bar
            Widgets.RedesignWindowBorder {
                radius: panel.radius
            }
        }

        // the same while the editor is open
        Connections {
            target: MainCtx.controlbarProfileModel
            function onProfileActionRequested() {
                if (root.opened)
                    root.profileAction(MainCtx.controlbarProfileModel.takeProfileAction())
            }
        }

        // New, Rename and Clone of the header: the name of the profile, in the
        // dialog of the design that names things (Figma "new playlist": a
        // heading, then the field of the dialogs)
        Widgets.RedesignDialog {
            id: namePrompt
            objectName: "toolbarEditorProfileName"

            // "new", "rename" or "clone"
            property string mode: "new"
            // what went wrong making the profile
            property string failure: ""
            // one line, whatever was pasted
            readonly property string name: nameField.text.replace(/\s+/g, " ").trim()
            readonly property string nameError: name.length > 0
                                                ? MainCtx.controlbarProfileModel.nameError(name, mode === "rename") : ""

            title: mode === "rename" ? qsTr("Rename Profile")
                                     : mode === "clone" ? qsTr("Clone Profile") : qsTr("New Profile")
            acceptText: mode === "rename" ? qsTr("Rename") : mode === "clone" ? qsTr("Clone") : qsTr("Create")
            acceptEnabled: name.length > 0 && nameError.length === 0
            preferredWidth: VLCStyle.dp(713, VLCStyle.scale)
            closeOnAccept: false

            // the field holds a name to start from, selected: typing replaces it
            function openFor(newMode) {
                const model = MainCtx.controlbarProfileModel
                const current = model.currentModel ? model.currentModel.name : ""
                mode = newMode
                nameField.text = newMode === "rename" ? current
                               : newMode === "clone" ? model.uniqueName(current)
                               : model.uniqueName(qsTr("Profile %1").arg(model.count + 1))
                failure = ""
                open()
            }

            onOpened: {
                nameField.forceActiveFocus()
                nameField.selectAll()
            }
            onAccepted: {
                if (root.applyName(mode, name))
                    close()
                else
                    failure = MainCtx.controlbarProfileModel.lastError
            }

            // (the dialog is a popup: its parts mirror right to left by
            // themselves)
            Widgets.RedesignDialogHeading {
                LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
                LayoutMirroring.childrenInherit: true
                text: qsTr("Profile Name")
                description: namePrompt.mode === "rename" ? qsTr("The profile keeps its layout and its settings.")
                             : namePrompt.mode === "clone" ? qsTr("The copy starts with the layout and the settings of this profile.")
                             : qsTr("The new profile starts with the default layout and the settings in use.")
            }

            Widgets.RedesignTextArea {
                id: nameField
                objectName: "toolbarEditorProfileNameField"
                LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
                LayoutMirroring.childrenInherit: true
                placeholderText: qsTr("e.g., Late Night")
                Accessible.name: qsTr("Profile name")
                onAccepted: namePrompt.accept()
                onTextChanged: namePrompt.failure = ""
            }

            PromptError {
                text: namePrompt.failure || namePrompt.nameError
            }
        }

        // Delete of the header
        Widgets.RedesignDialog {
            id: deleteConfirmation
            objectName: "toolbarEditorDeleteConfirmation"
            themeProtected: true

            property string failure: ""
            readonly property string profileName: MainCtx.controlbarProfileModel.currentModel
                                                  ? MainCtx.controlbarProfileModel.currentModel.name : ""

            title: qsTr("Delete Profile")
            acceptText: qsTr("Delete")
            preferredWidth: VLCStyle.dp(713, VLCStyle.scale)
            closeOnAccept: false

            onOpened: failure = ""
            onAccepted: {
                if (MainCtx.controlbarProfileModel.deleteSelectedProfile())
                    close()
                else
                    failure = MainCtx.controlbarProfileModel.lastError
            }

            Widgets.RedesignDialogHeading {
                LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
                LayoutMirroring.childrenInherit: true
                plain: true
                text: qsTr("Delete %1?").arg(deleteConfirmation.profileName)
                description: qsTr("Its layout and its settings go with it.")
            }

            PromptError {
                text: deleteConfirmation.failure
            }
        }
    }

    // a line of error of the prompts, as the footer shows them
    component PromptError: Text {
        // (in a dialog: a popup, not mirrored with the window)
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        Layout.fillWidth: true
        visible: text.length > 0
        color: VLCStyle.redesign.color("#e4a580", "#c62828")
        font.family: VLCStyle.redesign.fontFamily
        font.pixelSize: VLCStyle.redesign.fontSmall
        wrapMode: Text.WordWrap
        horizontalAlignment: Text.AlignLeft
        Accessible.role: Accessible.AlertMessage
    }
}
