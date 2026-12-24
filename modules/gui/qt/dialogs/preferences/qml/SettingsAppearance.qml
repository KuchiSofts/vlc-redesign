/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import QtQuick.Controls.Basic
import VLC.Dialogs
import VLC.MainInterface
import VLC.Style

SettingsSectionTitle {
    id: root
    text: qsTr("Appearance")
    property int selectedTheme: 0
    property int initialTheme: 0
    // a color, or "system": Follow the Windows accent color
    // (set once here and by begin(): a binding would be dropped by begin() with a warning)
    property string selectedAccent
    property string initialAccent
    Component.onCompleted: {
        selectedAccent = VLCStyle.redesign.accentChoice
        initialAccent = selectedAccent
        selectedPalette = MainCtx.paletteChoice
        initialPalette = selectedPalette
        selectedThemeText = MainCtx.settingValue("redesign/theme", "")
        initialThemeText = selectedThemeText
    }
    property string selectedLanguage: "auto"
    property string initialLanguage: "auto"
    property bool selectedRightToLeft: false
    property bool initialRightToLeft: false
    // The palette of the surfaces and texts (Colors): "original", "slate" or
    // "custom", the custom theme's text (RedesignPalette, MainCtx)
    property string selectedPalette: "original"
    property string initialPalette: "original"
    property string selectedThemeText: ""
    property string initialThemeText: ""
    // Slate came with its indigo (the default accent was shown): another
    // palette puts the default back
    property bool _slateAccent: false
    readonly property bool paletteDirty: selectedPalette !== initialPalette || selectedThemeText !== initialThemeText
    // Edit theme: Settings opens the theme editor (ThemeEditor.qml)
    signal editThemeRequested()
    readonly property var languages: themeBridge.interfaceLanguages()
    readonly property bool dark: VLCStyle.palette.isDark
    readonly property bool accentDirty: selectedAccent.toLowerCase() !== initialAccent.toLowerCase()
    readonly property bool dirty: selectedTheme !== initialTheme
                                  || accentDirty
                                  || selectedLanguage !== initialLanguage
                                  || selectedRightToLeft !== initialRightToLeft
                                  || paletteDirty

    readonly property var themeChoices: [
        { text: qsTr("Dark"), index: 2 },
        { text: qsTr("Light"), index: 1 },
        { text: qsTr("System"), index: 0 }
    ]
    readonly property var accentChoices: VLCStyle.redesign.accentChoices

    OnboardingController { id: themeBridge; ctx: MainCtx }

    function begin() {
        themeBridge.begin()
        initialTheme = themeBridge.themeIndex
        selectedTheme = initialTheme
        initialAccent = VLCStyle.redesign.accentChoice
        selectedAccent = initialAccent
        initialLanguage = themeBridge.interfaceLanguage()
        selectedLanguage = initialLanguage
        initialRightToLeft = MainCtx.rightToLeft
        selectedRightToLeft = initialRightToLeft
        initialPalette = MainCtx.settingValue("redesign/palette", "original")
        selectedPalette = initialPalette
        initialThemeText = MainCtx.settingValue("redesign/theme", "")
        selectedThemeText = initialThemeText
        // (Slate brought its accent in an earlier visit: it leaves with it)
        _slateAccent = initialPalette === "slate" && initialAccent.toLowerCase() === hexOf(MainCtx.slateAccent())
    }

    // Everything reset: the theme shown is the default now, not one to go
    // back from when Settings closes
    function keepShown() { themeBridge.acceptTheme() }

    function chooseTheme(index) {
        selectedTheme = index
        themeBridge.previewTheme(index)
    }

    // The interface shows the language at once (Save keeps it, Cancel goes
    // back), as the theme, laid out in the direction of the language (its
    // catalog says it: Layout direction below changes it)
    function chooseLanguage(iso) {
        selectedLanguage = iso
        themeBridge.previewInterfaceLanguage(iso)
        chooseRightToLeft(MainCtx.languageRightToLeft())
    }

    // The layout, mirrored at once too
    function chooseRightToLeft(rightToLeft) {
        selectedRightToLeft = rightToLeft
        MainCtx.rightToLeft = rightToLeft
    }

    function chooseAccent(choice) {
        selectedAccent = choice
        VLCStyle.redesign.accentChoice = choice
    }

    // Follow the Windows accent color: on, the accent is the system's
    // ("system"); off, the color chosen before it (the default if none)
    readonly property bool followSystemAccent: selectedAccent === VLCStyle.redesign.systemAccentChoice
    property string _accentBefore: "#D37918"
    function chooseFollowSystemAccent(on) {
        if (on && !followSystemAccent)
            _accentBefore = selectedAccent
        chooseAccent(on ? VLCStyle.redesign.systemAccentChoice : _accentBefore)
    }

    function hexOf(color) {
        const s = Qt.color(color).toString()
        return (s.length === 9 ? "#" + s.slice(3) : s).toLowerCase()
    }

    // A palette shown at once (Save keeps it); Custom without a theme yet
    // opens the theme editor
    function choosePalette(palette) {
        if (palette === "custom" && selectedThemeText.trim().length === 0) {
            editThemeRequested()
            return
        }
        const wasSlate = selectedPalette === "slate"
        selectedPalette = palette
        MainCtx.previewPalette(palette, selectedThemeText)
        if (palette === "slate" && selectedAccent.toLowerCase() === "#d37918") {
            chooseAccent(hexOf(MainCtx.slateAccent()))
            _slateAccent = true
        } else if (wasSlate && palette !== "slate" && _slateAccent) {
            if (selectedAccent.toLowerCase() === hexOf(MainCtx.slateAccent()))
                chooseAccent("#D37918")
            if (_accentBefore.toLowerCase() === hexOf(MainCtx.slateAccent()))
                _accentBefore = "#D37918"
            _slateAccent = false
        }
    }

    function resetDefaults() {
        chooseTheme(0)
        choosePalette("original")
        chooseAccent("#D37918")
        // English until one is chosen (Windows), else the system's
        // (laid out as the language)
        chooseLanguage(languages.length > 0 ? "en" : "auto")
    }

    function cancel() {
        themeBridge.cancel()
        selectedTheme = initialTheme
        selectedAccent = initialAccent
        VLCStyle.redesign.accentChoice = initialAccent
        selectedPalette = initialPalette
        selectedThemeText = initialThemeText
        MainCtx.previewPalette(initialPalette, initialThemeText)
        if (selectedLanguage !== initialLanguage)
            chooseLanguage(initialLanguage)
        if (selectedRightToLeft !== initialRightToLeft)
            chooseRightToLeft(initialRightToLeft)
    }

    function save() {
        // (the theme editor may show the other scheme: the one chosen is kept)
        themeBridge.previewTheme(selectedTheme)
        themeBridge.acceptTheme()
        if (accentDirty)
            MainCtx.setSettingValue("redesign/accent", selectedAccent)
        if (paletteDirty)
            MainCtx.savePalette(selectedPalette, selectedThemeText)
        initialPalette = selectedPalette
        initialThemeText = selectedThemeText
        _slateAccent = false
        if (selectedLanguage !== initialLanguage)
            themeBridge.setInterfaceLanguage(selectedLanguage)
        initialTheme = selectedTheme
        initialAccent = selectedAccent
        initialLanguage = selectedLanguage
        if (selectedRightToLeft !== initialRightToLeft)
            MainCtx.setSettingValue("redesign/right-to-left", selectedRightToLeft)
        initialRightToLeft = selectedRightToLeft
    }

    function c(value) { return VLCStyle.redesign.color(value) }

    SettingsLanguageAction {
        width: parent.width
        languages: root.languages
        language: root.selectedLanguage
        changed: root.selectedLanguage !== root.initialLanguage
        onChosen: (iso) => root.chooseLanguage(iso)
    }

    // Layout direction: the one of the language chosen above, until changed
    // here (a right-to-left language can stay left to right, as some prefer)
    Item {
        width: parent.width
        height: root.px(46)
        Text {
            anchors.left: parent.left
            anchors.right: directionChoice.left
            anchors.rightMargin: root.px(12)
            anchors.baseline: parent.verticalCenter
            anchors.baselineOffset: VLCStyle.redesign.centeredBaseline(font.pixelSize)
            id: directionLabel
            text: qsTr("Layout direction")
            color: root.c("#8F8F8F")
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: root.px(14)
            // on the start side, whatever the script (mirrored right to left)
            horizontalAlignment: Text.AlignLeft
            elide: Text.ElideRight
        }
        SettingsSegmented {
            id: directionChoice
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            // wider for a long translation, as far as the label leaves room
            width: Math.min(Math.max(root.px(320), neededWidth),
                            Math.max(parent.width * 0.62, parent.width - directionLabel.implicitWidth - root.px(12)))
            options: [{ text: qsTr("Left to right"), value: false },
                      { text: qsTr("Right to left"), value: true }]
            value: root.selectedRightToLeft
            onChosen: (value) => root.chooseRightToLeft(value)
        }
    }

    // Theme: the Values component of the design (Dark, Light, System)
    Item {
        width: parent.width
        height: root.px(46)
        Text {
            anchors.left: parent.left
            anchors.baseline: parent.verticalCenter
            anchors.baselineOffset: VLCStyle.redesign.centeredBaseline(font.pixelSize)
            id: themeLabel
            text: qsTr("Theme")
            color: root.c("#8F8F8F")
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: root.px(14)
        }
        SettingsSegmented {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            // (as wide as its texts ask, up to the label: "System" was cut
            // in Hebrew at 200 % beside a short label and an empty row)
            width: Math.min(Math.max(root.px(320), neededWidth),
                            Math.max(parent.width * 0.62, parent.width - themeLabel.implicitWidth - root.px(12)))
            options: root.themeChoices.map(choice => ({ text: choice.text, value: choice.index }))
            value: root.selectedTheme
            onChosen: (value) => root.chooseTheme(value)
        }
    }

    // Colors: the palette of the surfaces and texts (Original, the design's
    // greys; Slate, a cool blue-grey; Custom, a theme of the theme editor),
    // and Edit theme, which opens the editor
    Item {
        width: parent.width
        height: root.px(46)
        Text {
            id: colorsLabel
            anchors.left: parent.left
            anchors.right: editThemeButton.left
            anchors.rightMargin: root.px(12)
            anchors.baseline: parent.verticalCenter
            anchors.baselineOffset: VLCStyle.redesign.centeredBaseline(font.pixelSize)
            text: qsTr("Colors")
            color: root.c("#8F8F8F")
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: root.px(14)
            horizontalAlignment: Text.AlignLeft
            elide: Text.ElideRight
        }
        ActionButton {
            id: editThemeButton
            objectName: "settingsEditTheme"
            anchors.right: paletteChoice.left
            anchors.rightMargin: root.px(10)
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Edit theme…")
            onClicked: root.editThemeRequested()
        }
        SettingsSegmented {
            id: paletteChoice
            objectName: "settingsPalette"
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(Math.max(root.px(320), neededWidth),
                            Math.max(parent.width * 0.46, parent.width - colorsLabel.implicitWidth
                                                          - editThemeButton.width - root.px(34)))
            options: [{ text: qsTr("Original"), value: "original" },
                      { text: qsTr("Slate"), value: "slate" },
                      { text: qsTr("Custom"), value: "custom" }]
            value: root.selectedPalette
            onChosen: (value) => root.choosePalette(value)
        }
    }

    // The custom theme's element rules were left off: VLC did not finish
    // starting with them the last time (MainCtx.paletteRulesOff)
    Item {
        visible: MainCtx.paletteRulesOff
        width: parent.width
        height: visible ? Math.max(root.px(46), rulesOffText.implicitHeight + root.px(12)) : 0
        Text {
            id: rulesOffText
            anchors.left: parent.left
            anchors.right: rulesOnButton.left
            anchors.rightMargin: root.px(12)
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("VLC did not start properly with your theme last time, so its element rules are off. Its colors are kept.")
            color: "#e15033"
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: root.px(13)
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignLeft
        }
        ActionButton {
            id: rulesOnButton
            objectName: "settingsThemeRulesOn"
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            text: qsTr("Turn on again")
            onClicked: MainCtx.paletteTrustRules()
        }
    }

    // Accent color: 9 cells of 31.56 x 32 (6 px padding, 4 px gap) in a
    // 320 x 36 well; the chosen cell in Accent Bright, the others at 70 %;
    // a tenth, any color (the color picker)
    Item {
        width: parent.width
        height: root.px(46)
        Text {
            anchors.left: parent.left
            anchors.baseline: parent.verticalCenter
            anchors.baselineOffset: VLCStyle.redesign.centeredBaseline(font.pixelSize)
            text: qsTr("Accent color")
            color: root.c("#8F8F8F")
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: root.px(14)
        }
        Rectangle {
            id: accentWell
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            width: Math.min(root.px(320), parent.width * 0.46)
            height: root.px(36)
            radius: root.px(6)
            color: root.c("#090909")

            Row {
                anchors.fill: parent
                anchors.margins: root.px(2)
                spacing: root.px(4)
                Repeater {
                    model: root.accentChoices
                    delegate: Button {
                        id: swatch
                        required property int index
                        required property var modelData
                        readonly property bool chosen: root.selectedAccent.toLowerCase() === modelData.toLowerCase()
                        width: (parent.width - root.px(4) * (root.accentChoices.length - 1)) / root.accentChoices.length
                        height: parent.height
                        padding: root.px(6)
                        // (Basic adds 2 px each side otherwise: 16 wide, not 20)
                        horizontalPadding: root.px(6)
                        onClicked: root.chooseAccent(modelData)
                        Accessible.name: qsTr("Accent color %1 of %2").arg(index + 1).arg(root.accentChoices.length)
                        Accessible.checkable: true
                        Accessible.checked: chosen
                        background: Rectangle {
                            radius: root.px(4)
                            color: swatch.chosen ? Qt.rgba(Qt.color(swatch.modelData).r * 0.26,
                                                           Qt.color(swatch.modelData).g * 0.26,
                                                           Qt.color(swatch.modelData).b * 0.26, 1)
                                                 : "transparent"
                            border.width: swatch.visualFocus ? 1 : 0
                            border.color: VLCStyle.redesign.accent
                        }
                        contentItem: Item {
                            Rectangle {
                                anchors.centerIn: parent
                                width: parent.width
                                height: root.px(20)
                                radius: root.px(1)
                                color: swatch.modelData
                                opacity: swatch.chosen ? 1.0 : 0.7
                            }
                        }
                    }
                }
            }
        }
        // any color: the chosen one when it is not of the nine, else the
        // hues; a well of its own before the design's (its nine keep their
        // size)
        Rectangle {
            id: customAccentWell
            anchors.right: accentWell.left
            anchors.rightMargin: root.px(8)
            anchors.verticalCenter: parent.verticalCenter
            width: root.px(36)
            height: root.px(36)
            radius: root.px(6)
            color: root.c("#090909")
            Button {
                id: customAccentCell
                objectName: "settingsCustomAccent"
                readonly property bool chosen: root.customAccent
                anchors.fill: parent
                anchors.margins: root.px(2)
                padding: root.px(6)
                horizontalPadding: root.px(6)
                onClicked: {
                    accentPicker.accentBefore = root.selectedAccent
                    accentPicker.openWith(root.customAccent ? root.selectedAccent : VLCStyle.redesign.accent)
                }
                Accessible.name: qsTr("Choose a color")
                Accessible.checkable: true
                Accessible.checked: chosen
                background: Rectangle {
                    radius: root.px(4)
                    readonly property color chosenColor: Qt.color(root.selectedAccent.startsWith("#") ? root.selectedAccent : "#000000")
                    color: customAccentCell.chosen ? Qt.rgba(chosenColor.r * 0.26, chosenColor.g * 0.26, chosenColor.b * 0.26, 1)
                                                   : "transparent"
                    border.width: customAccentCell.visualFocus ? 1 : 0
                    border.color: VLCStyle.redesign.accent
                }
                contentItem: Item {
                    Rectangle {
                        anchors.centerIn: parent
                        width: parent.width
                        height: root.px(20)
                        radius: root.px(1)
                        visible: customAccentCell.chosen
                        color: customAccentCell.chosen ? root.selectedAccent : "transparent"
                    }
                    Rectangle {
                        anchors.centerIn: parent
                        width: parent.width
                        height: root.px(20)
                        radius: root.px(1)
                        visible: !customAccentCell.chosen
                        opacity: customAccentCell.hovered ? 1.0 : 0.7
                        gradient: Gradient {
                            orientation: Gradient.Horizontal
                            GradientStop { position: 0.0; color: "#ff4d4d" }
                            GradientStop { position: 0.2; color: "#ffd24d" }
                            GradientStop { position: 0.4; color: "#4dff88" }
                            GradientStop { position: 0.6; color: "#4dd2ff" }
                            GradientStop { position: 0.8; color: "#8a4dff" }
                            GradientStop { position: 1.0; color: "#ff4dc4" }
                        }
                    }
                }
            }
        }
    }

    readonly property bool customAccent: selectedAccent !== VLCStyle.redesign.systemAccentChoice
                                         && !accentChoices.some(choice => choice.toLowerCase() === selectedAccent.toLowerCase())

    // the accent of any color: shown as it is picked, back on Cancel
    ColorPickerPopup {
        id: accentPicker
        property string accentBefore
        parent: Overlay.overlay
        accent: true
        title: qsTr("Accent color")
        swatches: root.accentChoices.concat(vivid)
        onChanged: (value) => root.chooseAccent(root.hexOf(value))
        onCanceled: root.chooseAccent(accentBefore)
    }

    // Follow the Windows accent color: a toggle row as Developer mode (42
    // high, the label at 14 in #8F8F8F, the Toggle on the end side); on, the
    // swatches above show no choice, and picking one turns it off
    Item {
        width: parent.width
        height: root.px(42)
        Text {
            anchors.left: parent.left
            anchors.right: followAccentToggle.left
            anchors.rightMargin: root.px(20)
            anchors.baseline: parent.verticalCenter
            anchors.baselineOffset: VLCStyle.redesign.centeredBaseline(font.pixelSize)
            textFormat: Text.PlainText
            text: followAccentToggle.label
            color: root.c("#8F8F8F")
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: root.px(14)
            horizontalAlignment: Text.AlignLeft
            elide: Text.ElideRight
        }
        SettingsToggle {
            id: followAccentToggle
            readonly property string label: Qt.platform.os === "windows" ? qsTr("Follow the Windows accent color")
                                                                        : qsTr("Follow the system accent color")
            objectName: "settingsFollowSystemAccent"
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            on: root.followSystemAccent
            onSwitched: (on) => root.chooseFollowSystemAccent(on)
            Accessible.name: label
        }
    }

    // Where VLC follows the system language (not Windows): the one of the
    // session it runs in (a new language of the system comes with a new
    // session)
    Text {
        id: languageNote
        visible: root.languages.length === 0
        width: parent.width
        text: qsTr("VLC follows the system language.")
        color: root.c("#6B6B6B")
        font.family: VLCStyle.redesign.fontFamily
        font.pixelSize: root.px(12)
        elide: Text.ElideRight
    }
}
