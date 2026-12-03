/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Window
import VLC.Dialogs
import VLC.MainInterface
import VLC.Style
import VLC.Widgets as Widgets

// The theme editor (Settings > General > Appearance > Colors > Edit theme): a
// window of its own, beside VLC's (stuck to its side, its height; on the
// other side when there is no room; dragged away by its title it stays where
// it is left, and comes back to the side when let go near it). Every change
// is drawn on the interface as it is made.
//
//  - Pick: click any element of VLC; its background and text colors open here
//  - Themes: the ones that come with VLC, Original and Slate
//  - Visual: a sample, palettes to start from (a hue, or any color), and each
//    role's color: the color picker, its hex, the texts' contrast
//  - Code: the theme as CSS custom properties (RedesignPalette::parse), with
//    colors, line numbers, and what it cannot read, line by line
//
// Import and Export read and write the theme as a .css file. Apply keeps the
// theme (Custom); Cancel, Escape or the close button put back what was shown
// before. On closing, Settings opens again at Appearance.
Window {
    id: root
    objectName: "redesignThemeEditor"

    // the theme's text being edited
    property string text: ""
    // the scheme edited, and shown on the interface (Dark or Light)
    property bool editingDark: VLCStyle.palette.isDark
    property bool codeTab: false
    property var issues: []
    property string message: ""
    // the element picked in VLC: { name, background, text }, each color
    // { drawn, design } (ThemeElementPicker)
    property var picked: null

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

    // Opens on the palette shown: its theme (or one that draws the interface
    // as the palette does), its accent in it
    function openWith(palette, theme, accent) {
        // (open already: its own start stays)
        if (visible) {
            raise()
            requestActivate()
            return
        }
        _startPalette = MainCtx.paletteChoice
        _startTheme = MainCtx.paletteTheme
        _startAccent = VLCStyle.redesign.accentChoice
        _startAccentColor = hexOf(accent)
        _applied = false
        message = ""
        picked = null
        editingDark = VLCStyle.palette.isDark
        themeBridge.begin()
        let start = palette === "custom" && theme.trim().length > 0 ? theme
                                                                     : MainCtx.paletteThemeText(palette, accent)
        start = controller.withProperty(start, "accent", hexOf(accent), "")
        setText(start)
        stuck = true
        place()
        show()
        raise()
        requestActivate()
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
        if (!visible)
            return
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

    // The theme kept (Custom), its accent with it (the one it opened with: no
    // new choice, Follow the Windows accent color stays on)
    function apply() {
        previewTimer.stop()
        preview()
        _applied = true
        MainCtx.savePalette("custom", text)
        const accent = hexOf(qtColor(roleColor("accent")))
        if (accent !== _startAccentColor)
            MainCtx.setSettingValue("redesign/accent", accent)
        hide()
    }

    function cancel() {
        hide()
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

    // A color of the element picked: its role when it draws one (the shades
    // around follow), else that single color of the design (--design-rrggbb)
    function pickedTarget(color) {
        if (!color)
            return ""
        const role = controller.roleOf(color.design, editingDark)
        if (role.length > 0)
            return role
        const design = hexOf(color.design)
        if (design === hexOf(VLCStyle.redesign.accent))
            return "accent"
        return "design-" + design.slice(1)
    }
    function editPicked(color) {
        const target = pickedTarget(color)
        if (target.length === 0)
            return
        picker.role = target
        picker.openWith(color.drawn)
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
    // the themes that come with VLC (themes/*.css)
    readonly property var builtInThemes: controller.builtInThemes()

    ThemeEditorController {
        id: controller
        commentColor: root.c("#6b6b6b")
        selectorColor: VLCStyle.redesign.accent
        propertyColor: root.editingDark ? "#8fb8e8" : "#1f5fa8"
        valueColor: root.c("#eaeaea")
        errorColor: "#e15033"
    }
    Widgets.FilePicker { id: filePicker; ctx: MainCtx }
    // the scheme shown while it is edited, and back on closing
    OnboardingController { id: themeBridge; ctx: MainCtx }

    Timer {
        id: previewTimer
        interval: 60
        onTriggered: root.preview()
    }

    // the element picked in VLC
    Connections {
        target: VLCStyle
        enabled: root.visible
        function onThemeElementPicked(element) {
            root.picked = element
            root.codeTab = false
            root.requestActivate()
        }
    }

    // a color picked: drawn as it moves, put back on Cancel
    ColorPickerPopup {
        id: picker
        property string role
        accent: role === "accent"
        title: root.roleNames[role] || (root.picked && role.startsWith("design-") ? root.picked.name : "")
               || qsTr("Choose a color")
        swatches: role === "accent" ? VLCStyle.redesign.accentChoices : []
        onChanged: (value) => {
            if (role === "tint")
                root.setText(MainCtx.paletteThemeFromColor(value, root.qtColor(root.roleColor("accent"))))
            else if (role.startsWith("design-"))
                root.setText(controller.withProperty(root.text, role, root.hexOf(value), root.scheme))
            else
                root.setRole(role, value)
        }
        property string _textBefore
        onAboutToShow: _textBefore = root.text
        onCanceled: root.setText(_textBefore)
    }

    // ---- the window: beside VLC's, its height (stuck), or where it is left
    flags: Qt.Tool | Qt.FramelessWindowHint
    transientParent: MainCtx.intfMainWindow
    title: qsTr("Theme editor")
    color: root.c("#141414", "#b6b6b5")
    width: px(440)
    minimumWidth: px(360)
    minimumHeight: px(420)

    property bool stuck: true
    property bool _placing: false
    readonly property var _main: MainCtx.intfMainWindow

    // the screen of VLC's window (its center)
    function _mainScreen() {
        const cx = _main.x + _main.width / 2
        const cy = _main.y + _main.height / 2
        for (const s of Qt.application.screens) {
            if (cx >= s.virtualX && cx < s.virtualX + s.width && cy >= s.virtualY && cy < s.virtualY + s.height)
                return s
        }
        return Qt.application.screens.length > 0 ? Qt.application.screens[0] : null
    }
    // beside the main window, on its end side when there is room (MainCtx:
    // the screen's available area, the frames), its height; the shadow margin
    // of its drawn frame (Linux) left out
    function place() {
        if (!stuck || !_main)
            return
        _placing = true
        MainCtx.placeWindowBesideParent(root, rightToLeft, 0)
        const margin = (MainCtx.windowSuportExtendedFrame && MainCtx.clientSideDecoration
                        && _main.visibility === Window.Windowed) ? MainCtx.windowExtendedMargin : 0
        if (margin > 0) {
            const onLeft = x + width / 2 < _main.x + _main.width / 2
            x += onLeft ? margin : -margin
            y += margin
            height = Math.max(minimumHeight, height - 2 * margin)
        }
        _placing = false
    }
    Connections {
        target: root._main
        enabled: root.visible && root.stuck
        function onXChanged() { root.place() }
        function onYChanged() { root.place() }
        function onWidthChanged() { root.place() }
        function onHeightChanged() { root.place() }
        function onVisibilityChanged() { root.place() }
    }
    // let go near VLC's side: stuck again
    onXChanged: if (!_placing && !stuck) snapTimer.restart()
    onYChanged: if (!_placing && !stuck) snapTimer.restart()
    Timer {
        id: snapTimer
        interval: 400
        onTriggered: {
            if (root.stuck || !root._main)
                return
            const toRight = Math.abs(root.x - (root._main.x + root._main.width))
            const toLeft = Math.abs(root.x + root.width - root._main.x)
            if (Math.min(toRight, toLeft) <= root.px(24) && Math.abs(root.y - root._main.y) <= root.px(120)) {
                root.stuck = true
                root.place()
            }
        }
    }

    // VLC quits with the editor open: the scheme it showed back first (the
    // one chosen is the one saved), no Settings opened again
    property bool _quitting: false
    Connections {
        target: MainCtx
        function onInterfaceUnloading() {
            if (!root.visible)
                return
            root._quitting = true
            previewTimer.stop()
            codeCheck.stop()
            VLCStyle.themePicking = false
            themeBridge.cancel()
        }
    }

    onVisibleChanged: {
        if (visible)
            return
        previewTimer.stop()
        codeCheck.stop()
        VLCStyle.themePicking = false
        if (_quitting)
            return
        if (!_applied) {
            MainCtx.previewPalette(_startPalette, _startTheme)
            VLCStyle.redesign.accentChoice = _startAccent
        }
        // the scheme it showed, back to the one chosen
        themeBridge.cancel()
        // back to Settings, where it was opened
        DialogsProvider.prefsDialogSection("general")
    }

    // (no white flash as it opens: Windows' composition)
    Component.onCompleted: {
        if (MainCtx.createWindowWithoutRedirectionSurface)
            MainCtx.createWindowWithoutRedirectionSurface(this)
    }

    Shortcut {
        sequences: [StandardKey.Cancel]
        onActivated: VLCStyle.themePicking ? (VLCStyle.themePicking = false) : root.cancel()
    }

    FocusScope {
        id: content
        anchors.fill: parent
        focus: true
        LayoutMirroring.enabled: root.rightToLeft
        LayoutMirroring.childrenInherit: true

        // the window's 1 px frame (it has no system one)
        Rectangle {
            anchors.fill: parent
            z: 100
            color: "transparent"
            border.width: 1
            border.color: VLCStyle.redesign.color(VLCStyle.redesign.windowBorder)
        }
        // its outer side resizes it (the side away from VLC)
        MouseArea {
            z: 99
            width: root.px(6)
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            x: root.x >= root._main.x + root._main.width / 2 ? parent.width - width : 0
            cursorShape: Qt.SizeHorCursor
            // (macOS: no system resize of a frameless window, done here)
            property bool manual: false
            property point pressedAt
            property rect startGeometry
            onPressed: (mouse) => {
                manual = !root.startSystemResize(x > 0 ? Qt.RightEdge : Qt.LeftEdge)
                if (manual) {
                    pressedAt = mapToGlobal(mouse.x, mouse.y)
                    startGeometry = Qt.rect(root.x, root.y, root.width, root.height)
                }
            }
            onPositionChanged: (mouse) => {
                if (!manual || !pressed)
                    return
                const p = mapToGlobal(mouse.x, mouse.y)
                const dx = p.x - pressedAt.x
                if (x > 0) {
                    root.width = Math.max(root.minimumWidth, startGeometry.width + dx)
                } else {
                    const w = Math.max(root.minimumWidth, startGeometry.width - dx)
                    root.x = startGeometry.x + startGeometry.width - w
                    root.width = w
                }
            }
        }

        // the title, the scheme, the close button
        Item {
            id: header
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: root.px(56)

            // dragged by its title: away from VLC's side, it stays where it
            // is left (back near the side, stuck again)
            DragHandler {
                target: null
                grabPermissions: PointerHandler.TakeOverForbidden
                onActiveChanged: {
                    if (active) {
                        root.stuck = false
                        root.startSystemMove()
                    }
                }
            }

            Text {
                anchors.left: parent.left
                anchors.leftMargin: root.px(20)
                anchors.right: pickButton.left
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
            // Pick: an element of VLC, its colors here
            AbstractButton {
                id: pickButton
                anchors.right: stickButton.left
                anchors.rightMargin: root.px(4)
                anchors.verticalCenter: parent.verticalCenter
                width: root.px(32)
                height: root.px(32)
                checkable: false
                Accessible.name: qsTr("Pick an element")
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Pick an element")
                ToolTip.delay: 500
                onClicked: VLCStyle.themePicking = !VLCStyle.themePicking
                background: Rectangle {
                    radius: root.px(4)
                    color: VLCStyle.themePicking ? VLCStyle.redesign.accentBackground
                           : pickButton.hovered ? root.c("#222222") : "transparent"
                    border.width: pickButton.visualFocus ? 1 : 0
                    border.color: VLCStyle.redesign.accent
                }
                contentItem: Image {
                    source: "qrc:///redesign/icons/pick/default.svg"
                    sourceSize: Qt.size(VLCStyle.redesign.iconSize, VLCStyle.redesign.iconSize)
                    fillMode: Image.Pad
                    smooth: true
                }
            }
            // Stuck to VLC's side, or where it is left
            AbstractButton {
                id: stickButton
                anchors.right: schemeChoice.left
                anchors.rightMargin: root.px(10)
                anchors.verticalCenter: parent.verticalCenter
                width: root.px(32)
                height: root.px(32)
                Accessible.name: qsTr("Stick to the window")
                Accessible.checkable: true
                Accessible.checked: root.stuck
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Stick to the window")
                ToolTip.delay: 500
                onClicked: {
                    root.stuck = !root.stuck
                    root.place()
                }
                background: Rectangle {
                    radius: root.px(4)
                    color: root.stuck ? VLCStyle.redesign.accentBackground
                           : stickButton.hovered ? root.c("#222222") : "transparent"
                    border.width: stickButton.visualFocus ? 1 : 0
                    border.color: VLCStyle.redesign.accent
                }
                contentItem: Image {
                    source: "qrc:///redesign/icons/dock/default.svg"
                    sourceSize: Qt.size(VLCStyle.redesign.iconSize, VLCStyle.redesign.iconSize)
                    fillMode: Image.Pad
                    smooth: true
                    mirror: root.rightToLeft
                }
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
                    // (an element picked in the other scheme: its colors were that scheme's)
                    root.picked = null
                    // the interface shown in it while it is edited
                    themeBridge.previewTheme(value ? 2 : 1)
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

                // the element picked in VLC: its background and its text
                Rectangle {
                    visible: !!root.picked
                    width: parent.width
                    height: pickedColumn.implicitHeight + root.px(20)
                    radius: root.px(6)
                    color: root.c("#1b1b1b")
                    border.color: VLCStyle.redesign.accent

                    Column {
                        id: pickedColumn
                        x: root.px(12)
                        y: root.px(10)
                        width: parent.width - root.px(24)
                        spacing: root.px(8)
                        Text {
                            width: parent.width
                            textFormat: Text.PlainText
                            text: root.picked ? (root.picked.name || qsTr("Pick an element")) : ""
                            color: root.c("#eaeaea")
                            font.family: VLCStyle.redesign.fontFamily
                            font.pixelSize: root.px(14)
                            font.weight: Font.DemiBold
                            horizontalAlignment: Text.AlignLeft
                            elide: Text.ElideRight
                        }
                        Repeater {
                            model: root.picked ? [{ label: qsTr("Background"), color: root.picked.background },
                                                  { label: qsTr("Text"), color: root.picked.text }]
                                                 .filter(entry => !!entry.color) : []
                            delegate: AbstractButton {
                                id: pickedRow
                                required property var modelData
                                readonly property string target: root.pickedTarget(modelData.color)
                                width: pickedColumn.width
                                height: root.px(36)
                                Accessible.name: modelData.label
                                onClicked: root.editPicked(modelData.color)
                                background: Rectangle {
                                    radius: root.px(4)
                                    color: pickedRow.hovered ? root.c("#222222") : "transparent"
                                    border.width: pickedRow.visualFocus ? 1 : 0
                                    border.color: VLCStyle.redesign.accent
                                }
                                contentItem: Item {
                                    Rectangle {
                                        id: pickedSwatch
                                        anchors.verticalCenter: parent.verticalCenter
                                        x: root.px(4)
                                        width: root.px(26)
                                        height: width
                                        radius: root.px(4)
                                        color: pickedRow.modelData.color.drawn
                                        border.color: root.c("#4c4c4c")
                                    }
                                    Text {
                                        anchors.left: pickedSwatch.right
                                        anchors.leftMargin: root.px(10)
                                        anchors.right: parent.right
                                        anchors.verticalCenter: parent.verticalCenter
                                        textFormat: Text.PlainText
                                        // its label, and what it changes: a role, or that color only
                                        text: pickedRow.modelData.label + "  ·  "
                                              + (root.roleNames[pickedRow.target] ?? ("--" + pickedRow.target))
                                        color: root.c("#969696")
                                        font.family: VLCStyle.redesign.fontFamily
                                        font.pixelSize: root.px(13)
                                        horizontalAlignment: Text.AlignLeft
                                        elide: Text.ElideRight
                                    }
                                }
                            }
                        }
                    }
                }

                // the themes that come with VLC, and Original and Slate
                Text {
                    width: parent.width
                    text: qsTr("Themes")
                    color: root.c("#8f8f8f")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: root.px(13)
                    horizontalAlignment: Text.AlignLeft
                }
                Grid {
                    id: themeGrid
                    width: parent.width
                    columns: 3
                    spacing: root.px(8)
                    readonly property real cellWidth: (width - spacing * (columns - 1)) / columns
                    Repeater {
                        model: root.builtInThemes
                        delegate: AbstractButton {
                            id: themeCard
                            required property var modelData
                            readonly property var colors: root.editingDark ? modelData.dark : modelData.light
                            width: themeGrid.cellWidth
                            height: root.px(78)
                            Accessible.name: modelData.name ?? ""
                            Accessible.description: modelData.description ?? ""
                            ToolTip.visible: hovered && !!modelData.description
                            ToolTip.text: modelData.description ?? ""
                            ToolTip.delay: 500
                            onClicked: root.setText(modelData.text)
                            background: Rectangle {
                                radius: root.px(6)
                                color: themeCard.colors.background
                                border.width: themeCard.visualFocus || themeCard.hovered ? root.px(2) : 1
                                border.color: themeCard.visualFocus || themeCard.hovered ? VLCStyle.redesign.accent
                                                                                        : root.c("#373737")
                                // a panel, a line of text, the accent
                                Rectangle {
                                    x: root.px(8); y: root.px(8)
                                    width: parent.width - root.px(16)
                                    height: root.px(30)
                                    radius: root.px(4)
                                    color: themeCard.colors.surface
                                    Rectangle {
                                        x: root.px(8); y: root.px(9)
                                        width: parent.width * 0.45; height: root.px(4)
                                        radius: height / 2
                                        color: themeCard.colors.text
                                    }
                                    Rectangle {
                                        x: root.px(8); y: root.px(18)
                                        width: parent.width * 0.3; height: root.px(3)
                                        radius: height / 2
                                        color: themeCard.colors.text
                                        opacity: 0.5
                                    }
                                    Rectangle {
                                        anchors.right: parent.right
                                        anchors.rightMargin: root.px(8)
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: root.px(12); height: width
                                        radius: width / 2
                                        color: themeCard.colors.accent || VLCStyle.redesign.accent
                                    }
                                }
                                Text {
                                    x: root.px(8)
                                    anchors.bottom: parent.bottom
                                    anchors.bottomMargin: root.px(8)
                                    width: parent.width - root.px(16)
                                    textFormat: Text.PlainText
                                    text: themeCard.modelData.name ?? ""
                                    color: themeCard.colors.text
                                    font.family: VLCStyle.redesign.fontFamily
                                    font.pixelSize: root.px(12)
                                    font.weight: Font.DemiBold
                                    horizontalAlignment: Text.AlignLeft
                                    elide: Text.ElideRight
                                }
                            }
                            contentItem: Item {}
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
