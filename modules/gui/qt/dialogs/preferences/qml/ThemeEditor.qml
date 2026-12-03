/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import QtQuick.Controls.Basic
import VLC.Dialogs
import VLC.MainInterface
import VLC.Style
import VLC.Widgets as Widgets

// The theme editor (Settings > General > Appearance > Colors > Edit theme):
// a panel on the end side of the window, over the whole height, Settings
// hidden behind it: every change is drawn on the interface as it is made.
//
//  - Visual: a sample of the parts of the interface, palettes to start from
//    (Original, Slate, a hue, or any color), and each role's color: a click
//    opens the color picker, the hex can be typed, the texts say their
//    contrast on the background
//  - Code: the theme as CSS custom properties (RedesignPalette::parse), with
//    colors, line numbers, and what it cannot read, line by line
//
// Import and Export read and write the theme as a .css file. Apply gives the
// theme to Settings (kept with Save, as the other choices of the page);
// Cancel, Escape or the close button put back what was shown before.
Popup {
    id: root
    objectName: "redesignThemeEditor"

    // the theme's text being edited
    property string text: ""
    // the scheme edited, and shown on the interface (Dark or Light)
    property bool editingDark: VLCStyle.palette.isDark
    property bool codeTab: false
    property var issues: []
    property string message: ""

    signal applied(string text, string accent)
    // shows the interface in a scheme while it is edited (Settings puts its
    // own back when the editor closes)
    signal schemeRequested(bool dark)

    readonly property var values: controller.values(text, editingDark)
    readonly property string scheme: editingDark ? "dark" : "light"
    readonly property bool rightToLeft: MainCtx.rightToLeft

    property string _startPalette
    property string _startTheme
    property string _startAccent
    // the accent shown when it opened, as a color (_startAccent may be
    // "system": Follow the Windows accent color)
    property string _startAccentColor
    property bool _applied: false

    function px(v) { return VLCStyle.dp(v, VLCStyle.scale) }
    function c(dark, light) { return VLCStyle.redesign.color(dark, light) }
    function hexOf(color) {
        const s = Qt.color(color).toString()
        return (s.length === 9 ? "#" + s.slice(3) : s).toLowerCase()
    }
    // a color of the theme's text ("#rrggbbaa" puts the alpha last, Qt
    // first) as Qt reads it
    function qtColor(css) {
        const s = String(css)
        return s.length === 9 && s[0] === "#" ? "#" + s.slice(7, 9) + s.slice(1, 7) : s
    }

    // Opens on the palette Settings shows: its theme (or one that draws the
    // interface as the palette does), its accent in it
    function openWith(palette, theme, accent) {
        _startPalette = MainCtx.paletteChoice
        _startTheme = MainCtx.paletteTheme
        _startAccent = VLCStyle.redesign.accentChoice
        _startAccentColor = hexOf(accent)
        _applied = false
        message = ""
        editingDark = VLCStyle.palette.isDark
        let start = palette === "custom" && theme.trim().length > 0 ? theme
                                                                     : MainCtx.paletteThemeText(palette, accent)
        start = controller.withProperty(start, "accent", hexOf(accent), "")
        setText(start)
        open()
    }

    function setText(value) {
        text = value
        if (codeArea.text !== value)
            codeArea.text = value
        issues = controller.check(value)
        previewTimer.restart()
    }

    // a role's color in the scheme edited (the accent: in both)
    function setRole(role, color) {
        setText(controller.withProperty(text, role, hexOf(color), role === "accent" ? "" : scheme))
    }

    function roleColor(role) {
        const given = values[role]
        if (given !== undefined)
            return given
        if (role === "accent")
            return hexOf(VLCStyle.redesign.accent)
        return hexOf(MainCtx.paletteSample("custom", text, controller.roleGrey(role, editingDark), editingDark))
    }

    // WCAG contrast of two colors
    function luminance(color) {
        const col = Qt.color(color)
        const lin = (v) => v <= 0.04045 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4)
        return 0.2126 * lin(col.r) + 0.7152 * lin(col.g) + 0.0722 * lin(col.b)
    }
    function contrast(a, b) {
        const la = luminance(a)
        const lb = luminance(b)
        return (Math.max(la, lb) + 0.05) / (Math.min(la, lb) + 0.05)
    }

    function preview() {
        MainCtx.previewPalette("custom", text)
        // (compared as colors: the choice may be "system")
        const accent = values["accent"]
        if (accent === undefined)
            return
        const wanted = hexOf(qtColor(accent))
        if (wanted === _startAccentColor)
            VLCStyle.redesign.accentChoice = _startAccent
        else if (wanted !== hexOf(VLCStyle.redesign.accent))
            VLCStyle.redesign.accentChoice = wanted
    }

    function apply() {
        previewTimer.stop()
        preview()
        _applied = true
        // the accent it opened with: no new choice (Follow the Windows
        // accent color stays on)
        const accent = hexOf(qtColor(roleColor("accent")))
        applied(text, accent === _startAccentColor ? "" : accent)
        close()
    }

    function cancel() {
        close()
    }

    function importTheme() {
        const file = filePicker.chooseOpenFile(qsTr("Import…"), "CSS (*.css);;* (*)")
        if (!file)
            return
        const content = controller.readFile(file)
        if (content.trim().length === 0) {
            message = qsTr("The file could not be read.")
            return
        }
        message = ""
        setText(content)
    }

    function exportTheme() {
        const file = filePicker.chooseSaveFile(qsTr("Export…"), controller.exportPath())
        if (!file)
            return
        message = controller.writeFile(file, text) ? "" : qsTr("The file could not be saved.")
    }

    // the cursor on a line of the code (from 1)
    function goToLine(line) {
        const lines = codeArea.text.split("\n")
        let position = 0
        for (let i = 0; i < Math.min(line - 1, lines.length); ++i)
            position += lines[i].length + 1
        codeTab = true
        codeArea.cursorPosition = position
        codeArea.forceActiveFocus()
    }

    readonly property var roleNames: ({
        "background": qsTr("Background"),
        "surface": qsTr("Panels"),
        "surface-hover": qsTr("Hover"),
        "field": qsTr("Fields"),
        "border": qsTr("Lines"),
        "text": qsTr("Text"),
        "text-secondary": qsTr("Secondary text"),
        "text-muted": qsTr("Muted text"),
        "text-disabled": qsTr("Disabled text"),
        "accent": qsTr("Accent color")
    })
    // the contrast a text needs on the background (AA: 4.5 for text, 3 for
    // what is less read)
    readonly property var textRoles: ({ "text": 4.5, "text-secondary": 3, "text-muted": 3 })
    // the roles of the scheme edited (in light, the muted text is the text)
    readonly property var editedRoles: controller.roleNames().filter(role => editingDark || role !== "text-muted")
                                       .concat(["accent"])
    // to start from: hues of a moderate color (a tint of a third of its
    // chroma: Slate's strength, about)
    readonly property var startColors: ["#5f8fc9", "#4fa3a0", "#6a9f6a", "#9a7bc4", "#c47b9a", "#c98a5f", "#b5a06a"]

    ThemeEditorController {
        id: controller
        commentColor: root.c("#6b6b6b")
        selectorColor: VLCStyle.redesign.accent
        propertyColor: root.editingDark ? "#8fb8e8" : "#1f5fa8"
        valueColor: root.c("#eaeaea")
        errorColor: "#e15033"
    }
    Widgets.FilePicker { id: filePicker; ctx: MainCtx }

    Timer {
        id: previewTimer
        interval: 60
        onTriggered: root.preview()
    }

    // a role's color picked: drawn as it moves, put back on Cancel
    ColorPickerPopup {
        id: picker
        property string role
        parent: Overlay.overlay
        centered: false
        // beside the editor, inside the window
        x: root.rightToLeft ? Math.min(root.width + root.px(12), (parent ? parent.width : root.width) - width - root.px(8))
                            : Math.max(root.px(8), root.x - width - root.px(12))
        y: Math.max(root.px(16), Math.round((root.height - height) / 2))
        accent: role === "accent"
        title: root.roleNames[role] || qsTr("Choose a color")
        swatches: role === "accent" ? VLCStyle.redesign.accentChoices : []
        onChanged: (value) => {
            if (role === "tint")
                root.setText(MainCtx.paletteThemeFromColor(value, root.qtColor(root.roleColor("accent"))))
            else
                root.setRole(role, value)
        }
        property string _textBefore
        onAboutToShow: _textBefore = root.text
        onCanceled: root.setText(_textBefore)
    }

    modal: true
    dim: false
    focus: true
    closePolicy: Popup.CloseOnEscape
    padding: 0
    width: Math.min(px(440), parent ? parent.width * 0.6 : px(440))
    height: parent ? parent.height : px(800)
    x: rightToLeft ? 0 : (parent ? parent.width - width : 0)
    y: 0

    onClosed: {
        previewTimer.stop()
        if (!_applied) {
            MainCtx.previewPalette(_startPalette, _startTheme)
            VLCStyle.redesign.accentChoice = _startAccent
        }
    }

    enter: Transition {
        NumberAnimation { property: "opacity"; from: 0; to: 1; duration: 120 }
    }

    background: Rectangle {
        color: root.c("#141414", "#b6b6b5")
        Rectangle {
            // the line on the side of the interface
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            x: root.rightToLeft ? parent.width - width : 0
            width: 1
            color: VLCStyle.redesign.color(VLCStyle.redesign.windowBorder)
        }
    }

    contentItem: FocusScope {
        LayoutMirroring.enabled: root.rightToLeft
        LayoutMirroring.childrenInherit: true

        // the title, the scheme, the close button
        Item {
            id: header
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: root.px(56)

            Text {
                anchors.left: parent.left
                anchors.leftMargin: root.px(20)
                anchors.right: schemeChoice.left
                anchors.rightMargin: root.px(12)
                anchors.verticalCenter: parent.verticalCenter
                text: qsTr("Theme editor")
                color: root.c("#eaeaea")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: root.px(16)
                font.weight: Font.DemiBold
                horizontalAlignment: Text.AlignLeft
                elide: Text.ElideRight
            }
            SettingsSegmented {
                id: schemeChoice
                anchors.right: closeButton.left
                anchors.rightMargin: root.px(10)
                anchors.verticalCenter: parent.verticalCenter
                width: Math.max(root.px(150), neededWidth)
                options: [{ text: qsTr("Dark"), value: true }, { text: qsTr("Light"), value: false }]
                value: root.editingDark
                onChosen: (value) => {
                    root.editingDark = value
                    root.schemeRequested(value)
                    root.issues = controller.check(root.text)
                }
            }
            AbstractButton {
                id: closeButton
                anchors.right: parent.right
                anchors.rightMargin: root.px(12)
                anchors.verticalCenter: parent.verticalCenter
                width: root.px(32)
                height: root.px(32)
                Accessible.name: qsTr("Cancel")
                onClicked: root.cancel()
                background: Rectangle {
                    radius: root.px(4)
                    color: closeButton.hovered ? root.c("#222222") : "transparent"
                    border.width: closeButton.visualFocus ? 1 : 0
                    border.color: VLCStyle.redesign.accent
                }
                contentItem: Item {
                    // an x of two lines
                    Repeater {
                        model: [45, -45]
                        Rectangle {
                            required property var modelData
                            anchors.centerIn: parent
                            width: root.px(14)
                            height: Math.max(1, root.px(1.5))
                            rotation: modelData
                            color: root.c("#969696")
                        }
                    }
                }
            }
        }

        SettingsSegmented {
            id: tabChoice
            anchors.top: header.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: root.px(20)
            anchors.rightMargin: root.px(20)
            options: [{ text: qsTr("Visual"), value: false }, { text: qsTr("Code"), value: true }]
            value: root.codeTab
            onChosen: (value) => root.codeTab = value
        }

        // ---- Visual
        Flickable {
            id: visualFlick
            visible: !root.codeTab
            anchors.top: tabChoice.bottom
            anchors.topMargin: root.px(16)
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: footer.top
            clip: true
            contentHeight: visualColumn.implicitHeight + root.px(16)
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            Column {
                id: visualColumn
                x: root.px(20)
                width: visualFlick.width - root.px(40)
                spacing: root.px(16)

                // A sample of the interface in the theme: a page, a panel
                // with its texts, a field, a row under the pointer, a line,
                // a button in the accent
                Rectangle {
                    width: parent.width
                    height: root.px(132)
                    radius: root.px(6)
                    color: root.c("#0e0e0e")
                    border.color: root.c("#373737")

                    Rectangle {
                        id: samplePanel
                        anchors.fill: parent
                        anchors.margins: root.px(12)
                        radius: root.px(4)
                        color: root.c("#191919")

                        Column {
                            anchors.left: parent.left
                            anchors.leftMargin: root.px(12)
                            anchors.right: sampleButton.left
                            anchors.rightMargin: root.px(12)
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: root.px(6)
                            Text {
                                text: "VLC"
                                color: root.c("#eaeaea")
                                font.family: VLCStyle.redesign.fontFamily
                                font.pixelSize: root.px(15)
                                font.weight: Font.DemiBold
                            }
                            Text {
                                text: "00:42 / 03:15"
                                color: root.c("#969696")
                                font.family: VLCStyle.redesign.fontFamily
                                font.pixelSize: root.px(12)
                            }
                            Rectangle {
                                width: parent.width
                                height: root.px(1)
                                color: root.c("#373737")
                            }
                            Rectangle {
                                width: parent.width
                                height: root.px(22)
                                radius: root.px(3)
                                color: root.c("#222222")
                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.left: parent.left
                                    anchors.leftMargin: root.px(8)
                                    text: "Sintel"
                                    color: root.c("#eaeaea")
                                    font.family: VLCStyle.redesign.fontFamily
                                    font.pixelSize: root.px(12)
                                }
                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.right: parent.right
                                    anchors.rightMargin: root.px(8)
                                    text: "14:48"
                                    color: root.c("#404040")
                                    font.family: VLCStyle.redesign.fontFamily
                                    font.pixelSize: root.px(12)
                                }
                            }
                        }
                        Column {
                            id: sampleButton
                            anchors.right: parent.right
                            anchors.rightMargin: root.px(12)
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: root.px(8)
                            Rectangle {
                                width: root.px(92)
                                height: root.px(28)
                                radius: root.px(4)
                                color: VLCStyle.redesign.accentBackground
                                Text {
                                    anchors.centerIn: parent
                                    text: qsTr("OK")
                                    color: VLCStyle.redesign.accent
                                    font.family: VLCStyle.redesign.fontFamily
                                    font.pixelSize: root.px(13)
                                }
                            }
                            Rectangle {
                                width: root.px(92)
                                height: root.px(28)
                                radius: root.px(4)
                                color: root.c("#090909")
                                border.color: root.c("#373737")
                                Text {
                                    anchors.left: parent.left
                                    anchors.leftMargin: root.px(8)
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: root.roleColor("field")
                                    color: root.c("#8f8f8f")
                                    font.family: VLCStyle.redesign.monoFontFamily
                                    font.pixelSize: root.px(12)
                                }
                            }
                            // the accent's bar (a slider's fill)
                            Rectangle {
                                width: root.px(92)
                                height: root.px(4)
                                radius: height / 2
                                color: root.c("#373737")
                                Rectangle {
                                    width: parent.width * 0.6
                                    height: parent.height
                                    radius: parent.radius
                                    color: VLCStyle.redesign.accent
                                }
                            }
                        }
                    }
                }

                // to start from
                Text {
                    width: parent.width
                    text: qsTr("Start from")
                    color: root.c("#8f8f8f")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: root.px(13)
                    horizontalAlignment: Text.AlignLeft
                }
                Flow {
                    width: parent.width
                    spacing: root.px(8)

                    // Original and Slate, by name
                    Repeater {
                        model: [{ palette: "original", name: qsTr("Original"), sample: "#191919" },
                                { palette: "slate", name: qsTr("Slate"), sample: "#171820" }]
                        delegate: ActionButton {
                            required property var modelData
                            text: modelData.name
                            onClicked: root.setText(controller.withProperty(
                                           MainCtx.paletteThemeText(modelData.palette, root.roleColor("accent")),
                                           "accent", root.roleColor("accent"), ""))
                        }
                    }
                    // a hue each
                    Repeater {
                        model: root.startColors
                        delegate: AbstractButton {
                            id: hueChip
                            required property var modelData
                            width: root.px(34)
                            height: root.px(34)
                            Accessible.name: modelData
                            onClicked: root.setText(MainCtx.paletteThemeFromColor(modelData, root.qtColor(root.roleColor("accent"))))
                            background: Rectangle {
                                radius: root.px(4)
                                color: hueChip.hovered ? root.c("#292929") : root.c("#202020")
                                border.width: hueChip.visualFocus ? root.px(2) : 1
                                border.color: hueChip.visualFocus ? VLCStyle.redesign.accent : root.c("#353535")
                            }
                            contentItem: Item {
                                Rectangle {
                                    anchors.centerIn: parent
                                    width: root.px(16)
                                    height: width
                                    radius: width / 2
                                    color: hueChip.modelData
                                }
                            }
                        }
                    }
                    ActionButton {
                        text: qsTr("From a color…")
                        onClicked: {
                            picker.role = "tint"
                            picker.openWith(root.startColors[0])
                        }
                    }
                }

                // each role
                Text {
                    width: parent.width
                    text: qsTr("Colors")
                    color: root.c("#8f8f8f")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: root.px(13)
                    horizontalAlignment: Text.AlignLeft
                }
                Column {
                    width: parent.width
                    spacing: root.px(4)
                    Repeater {
                        model: root.editedRoles
                        delegate: Rectangle {
                            id: roleRow
                            required property string modelData
                            readonly property string value: root.roleColor(modelData)
                            readonly property real needed: root.textRoles[modelData] || 0
                            readonly property real ratio: needed > 0 ? root.contrast(root.qtColor(value), root.qtColor(root.roleColor("background"))) : 0
                            width: parent.width
                            height: root.px(44)
                            radius: root.px(4)
                            color: rowHover.hovered ? root.c("#1b1b1b") : "transparent"
                            HoverHandler { id: rowHover }

                            AbstractButton {
                                id: swatchButton
                                anchors.left: parent.left
                                anchors.leftMargin: root.px(6)
                                anchors.verticalCenter: parent.verticalCenter
                                width: root.px(30)
                                height: root.px(30)
                                Accessible.name: root.roleNames[roleRow.modelData]
                                Accessible.description: roleRow.value
                                onClicked: {
                                    picker.role = roleRow.modelData
                                    picker.openWith(root.qtColor(roleRow.value))
                                }
                                background: Rectangle {
                                    radius: root.px(4)
                                    color: root.qtColor(roleRow.value)
                                    border.width: swatchButton.visualFocus ? root.px(2) : 1
                                    border.color: swatchButton.visualFocus ? VLCStyle.redesign.accent : root.c("#4c4c4c")
                                }
                            }
                            Column {
                                anchors.left: swatchButton.right
                                anchors.leftMargin: root.px(12)
                                anchors.right: contrastBadge.left
                                anchors.rightMargin: root.px(8)
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: root.px(1)
                                Text {
                                    width: parent.width
                                    textFormat: Text.PlainText
                                    text: root.roleNames[roleRow.modelData]
                                    color: root.c("#eaeaea")
                                    font.family: VLCStyle.redesign.fontFamily
                                    font.pixelSize: root.px(13)
                                    horizontalAlignment: Text.AlignLeft
                                    elide: Text.ElideRight
                                }
                                Text {
                                    width: parent.width
                                    textFormat: Text.PlainText
                                    text: "--" + roleRow.modelData
                                    color: root.c("#6b6b6b")
                                    font.family: VLCStyle.redesign.monoFontFamily
                                    font.pixelSize: root.px(11)
                                    horizontalAlignment: Text.AlignLeft
                                    elide: Text.ElideRight
                                }
                            }
                            // the contrast on the background, red below what
                            // a text needs
                            Rectangle {
                                id: contrastBadge
                                visible: roleRow.needed > 0
                                anchors.right: hexInput.left
                                anchors.rightMargin: root.px(8)
                                anchors.verticalCenter: parent.verticalCenter
                                width: visible ? badgeText.implicitWidth + root.px(12) : 0
                                height: root.px(20)
                                radius: height / 2
                                readonly property bool low: roleRow.ratio < roleRow.needed
                                color: low ? Qt.rgba(0.88, 0.31, 0.2, 0.22) : root.c("#202020")
                                Text {
                                    id: badgeText
                                    anchors.centerIn: parent
                                    text: roleRow.ratio.toFixed(1) + ":1"
                                    color: contrastBadge.low ? "#e15033" : root.c("#969696")
                                    font.family: VLCStyle.redesign.monoFontFamily
                                    font.pixelSize: root.px(11)
                                }
                            }
                            SettingsTextField {
                                id: hexInput
                                anchors.right: parent.right
                                anchors.rightMargin: root.px(6)
                                anchors.verticalCenter: parent.verticalCenter
                                width: root.px(96)
                                font.family: VLCStyle.redesign.monoFontFamily
                                maximumLength: 9
                                Accessible.name: root.roleNames[roleRow.modelData]
                                inputMethodHints: Qt.ImhNoPredictiveText
                                // the theme's value, while it isn't being typed
                                Binding on text {
                                    value: roleRow.value
                                    when: !hexInput.activeFocus
                                    restoreMode: Binding.RestoreNone
                                }
                                function commit(threeDigits) {
                                    const t = text.trim()
                                    // (left as it was: the role stays out of the theme if it was)
                                    if (t.toLowerCase() === String(roleRow.value).toLowerCase())
                                        return
                                    const digits = threeDigits ? /^#?([0-9a-fA-F]{3}|[0-9a-fA-F]{6}|[0-9a-fA-F]{8})$/
                                                         : /^#?([0-9a-fA-F]{6}|[0-9a-fA-F]{8})$/
                                    if (digits.test(t))
                                        root.setText(controller.withProperty(root.text, roleRow.modelData,
                                                                             t.startsWith("#") ? t : "#" + t,
                                                                             roleRow.modelData === "accent" ? "" : root.scheme))
                                }
                                // (#rgb only when done: typing #123456 passes by #123)
                                onTextEdited: commit(false)
                                onEditingFinished: commit(true)
                            }
                        }
                    }
                }
            }
        }

        // ---- Code
        Item {
            id: codePage
            visible: root.codeTab
            anchors.top: tabChoice.bottom
            anchors.topMargin: root.px(16)
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: footer.top
            anchors.leftMargin: root.px(20)
            anchors.rightMargin: root.px(20)

            FontMetrics {
                id: codeMetrics
                font: codeArea.font
            }

            Rectangle {
                id: codeFrame
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: issueList.top
                anchors.bottomMargin: root.issues.length > 0 ? root.px(10) : 0
                radius: root.px(6)
                color: root.c("#090909")
                border.color: codeArea.activeFocus ? VLCStyle.redesign.accent : root.c("#373737")
                clip: true

                Flickable {
                    id: codeFlick
                    anchors.fill: parent
                    anchors.margins: 1
                    boundsBehavior: Flickable.StopAtBounds
                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                    ScrollBar.horizontal: ScrollBar { policy: ScrollBar.AsNeeded }

                    TextArea.flickable: TextArea {
                        id: codeArea
                        // (the code reads left to right in every language)
                        LayoutMirroring.enabled: false
                        horizontalAlignment: TextEdit.AlignLeft
                        wrapMode: TextEdit.NoWrap
                        textFormat: TextEdit.PlainText
                        selectByMouse: true
                        persistentSelection: true
                        leftPadding: gutter.width + root.px(10)
                        topPadding: root.px(10)
                        bottomPadding: root.px(10)
                        rightPadding: root.px(10)
                        font.family: VLCStyle.redesign.monoFontFamily
                        font.pixelSize: root.px(13)
                        color: root.c("#eaeaea")
                        selectionColor: VLCStyle.redesign.accentBackground
                        selectedTextColor: root.c("#eaeaea")
                        background: null
                        Accessible.name: qsTr("Code")
                        Component.onCompleted: controller.document = textDocument
                        onTextChanged: {
                            if (text !== root.text) {
                                root.text = text
                                codeCheck.restart()
                            }
                        }
                        Keys.onTabPressed: (event) => {
                            codeArea.insert(codeArea.cursorPosition, "    ")
                            event.accepted = true
                        }

                        // the line numbers, a line the theme cannot read in red
                        Column {
                            id: gutter
                            x: 0
                            y: codeArea.topPadding
                            width: root.px(16) + codeMetrics.advanceWidth(String(Math.max(10, codeArea.lineCount)))
                            Repeater {
                                model: codeArea.lineCount
                                Text {
                                    required property int index
                                    readonly property bool wrong: root.issues.some(issue => issue.line === index + 1)
                                    width: gutter.width - root.px(6)
                                    height: codeMetrics.lineSpacing
                                    text: index + 1
                                    horizontalAlignment: Text.AlignRight
                                    color: wrong ? "#e15033" : root.c("#404040")
                                    font: codeArea.font
                                }
                            }
                        }
                    }
                }
                Timer {
                    id: codeCheck
                    interval: 200
                    onTriggered: {
                        root.issues = controller.check(root.text)
                        root.preview()
                    }
                }
            }

            // what the theme cannot read: a line each, a click goes there
            Column {
                id: issueList
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                spacing: root.px(2)
                Repeater {
                    model: root.issues.slice(0, 4)
                    delegate: AbstractButton {
                        id: issueRow
                        required property var modelData
                        width: issueList.width
                        height: root.px(24)
                        onClicked: root.goToLine(modelData.line)
                        Accessible.name: issueText.text
                        background: Rectangle {
                            radius: root.px(3)
                            color: issueRow.hovered || issueRow.visualFocus ? root.c("#1b1b1b") : "transparent"
                        }
                        contentItem: Text {
                            id: issueText
                            textFormat: Text.PlainText
                            text: qsTr("Line %1").arg(issueRow.modelData.line) + "  ·  "
                                  + (issueRow.modelData.kind === "color" ? qsTr("Not a color")
                                     : issueRow.modelData.kind === "property" ? qsTr("Unknown property")
                                     : qsTr("Cannot be read")) + "  ·  " + issueRow.modelData.text
                            color: "#e15033"
                            font.family: VLCStyle.redesign.fontFamily
                            font.pixelSize: root.px(12)
                            horizontalAlignment: Text.AlignLeft
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }

        // Import, Export; Cancel, Apply
        Item {
            id: footer
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: root.px(64) + (messageText.visible ? messageText.height + root.px(6) : 0)

            Text {
                id: messageText
                visible: root.message.length > 0
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.leftMargin: root.px(20)
                anchors.rightMargin: root.px(20)
                text: root.message
                color: "#e15033"
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: root.px(12)
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignLeft
            }
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: buttons.top
                anchors.bottomMargin: root.px(14)
                height: 1
                color: root.c("#222222")
            }
            Row {
                id: buttons
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.leftMargin: root.px(20)
                anchors.rightMargin: root.px(20)
                anchors.bottomMargin: root.px(14)
                spacing: root.px(8)
                ActionButton { id: importButton; text: qsTr("Import…"); onClicked: root.importTheme() }
                ActionButton { id: exportButton; text: qsTr("Export…"); onClicked: root.exportTheme() }
                Item {
                    width: Math.max(0, buttons.width - importButton.width - exportButton.width
                                    - cancelButton.width - applyButton.width - 4 * buttons.spacing)
                    height: 1
                }
                ActionButton { id: cancelButton; text: qsTr("Cancel"); onClicked: root.cancel() }
                ActionButton { id: applyButton; text: qsTr("Apply"); primary: true; onClicked: root.apply() }
            }
        }
    }
}
