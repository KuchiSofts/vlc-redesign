/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import QtQuick.Controls.Basic as Controls

import VLC.MainInterface
import VLC.Style
import VLC.Util

// A language among all of them (SubtitlePreferences.languages): a field with
// the one chosen, and a list to type in (its English name, its own name or
// its code), the system's language and English first
T.Button {
    id: root

    property string code: ""
    // a choice of no language at all ("None"), for a secondary language
    property bool allowNone: false
    property string noneText: qsTr("None")
    // the setting it picks for: the name an assistive tool reads, the
    // language told with it (without one, the language is the name)
    property string label: ""
    signal picked(string code)

    // the colours of the place it is in
    property color fieldColor: VLCStyle.redesign.color("#090909", "#dedede")
    property color borderColor: VLCStyle.redesign.color("#191919", "#ababaa")
    property color textColor: VLCStyle.redesign.color(VLCStyle.redesign.textPrimary, "#2e2e2e")
    property color mutedColor: VLCStyle.redesign.color("#6B6B6B", "#6b6b6b")
    property color listColor: VLCStyle.redesign.color("#141414", "#b4b4b3")
    property real fontSize: VLCStyle.dp(14, VLCStyle.scale)
    property real listHeight: VLCStyle.dp(320, VLCStyle.scale)

    // the names come translated by SubtitlePreferences: asked again in
    // another language of the interface (no qsTr() here to follow it)
    property int _languageRevision: 0
    Connections {
        target: MainCtx
        function onInterfaceLanguageChanged() { ++root._languageRevision }
    }

    readonly property string _name: { void root._languageRevision; return code === "" ? noneText : SubtitlePreferences.name(code) }
    readonly property string _native: code === "" ? "" : SubtitlePreferences.nativeName(code)

    implicitWidth: VLCStyle.dp(280, VLCStyle.scale)
    implicitHeight: VLCStyle.dp(44, VLCStyle.scale)
    focusPolicy: Qt.StrongFocus
    Accessible.role: Accessible.ComboBox
    Accessible.name: label !== "" ? label : _name
    Accessible.description: label !== "" ? _name : ""

    onClicked: {
        popup.open()
    }

    background: Rectangle {
        radius: VLCStyle.dp(6, VLCStyle.scale)
        color: root.fieldColor
        border.width: root.visualFocus || popup.visible ? 2 : 2
        border.color: root.visualFocus || popup.visible ? VLCStyle.redesign.accent : root.borderColor
    }

    contentItem: RowLayout {
        spacing: VLCStyle.dp(8, VLCStyle.scale)
        Text {
            Layout.leftMargin: VLCStyle.dp(14, VLCStyle.scale)
            textFormat: Text.PlainText
            text: root._name
            color: root.textColor
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: root.fontSize
            elide: Text.ElideRight
            Layout.maximumWidth: root.width * 0.6
        }
        // after the name, in its own script (a right to left one too)
        Text {
            Layout.fillWidth: true
            visible: root._native !== "" && root._native !== root._name
            text: root._native
            color: root.mutedColor
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: root.fontSize - 1
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignLeft
        }
        Item { Layout.fillWidth: !(root._native !== "" && root._native !== root._name) }
        Image {
            Layout.rightMargin: VLCStyle.dp(12, VLCStyle.scale)
            source: "qrc:///redesign/icons/chevron-down/default.svg"
            sourceSize: Qt.size(VLCStyle.redesign.iconSize, VLCStyle.redesign.iconSize)
            opacity: 0.8
        }
    }

    T.Popup {
        id: popup
        y: root.height + VLCStyle.dp(4, VLCStyle.scale)
        width: root.width
        height: root.listHeight
        // kept in the window (moved up, or made lower, near its bottom)
        margins: 0
        padding: VLCStyle.dp(6, VLCStyle.scale)
        focus: true
        closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutside
        // a press outside only closes it (on the picker too: it doesn't open
        // again), and goes no further
        modal: true
        dim: false
        onOpened: {
            search.text = ""
            search.forceActiveFocus()
            list.positionViewAtIndex(Math.max(0, list.currentIndexOf(root.code)), ListView.Center)
        }

        background: Rectangle {
            radius: VLCStyle.dp(8, VLCStyle.scale)
            color: root.listColor
            // the frame of the main window
            border.width: 1
            border.color: VLCStyle.redesign.color(VLCStyle.redesign.windowBorder)
        }

        contentItem: ColumnLayout {
            // right to left (Hebrew, Arabic...): a popup is not under the
            // mirrored interface
            LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
            LayoutMirroring.childrenInherit: true

            spacing: VLCStyle.dp(6, VLCStyle.scale)

            T.TextField {
                id: search
                Layout.fillWidth: true
                implicitHeight: VLCStyle.dp(34, VLCStyle.scale)
                leftPadding: VLCStyle.dp(10, VLCStyle.scale)
                rightPadding: VLCStyle.dp(10, VLCStyle.scale)
                placeholderText: qsTr("Search a language")
                // (the placeholder is not its name: a screen reader read an unnamed "edit")
                Accessible.name: placeholderText
                placeholderTextColor: root.mutedColor
                // (the Templates field draws no placeholder: the empty box said nothing)
                Text {
                    x: search.leftPadding
                    width: search.width - search.leftPadding - search.rightPadding
                    height: search.height
                    visible: search.text.length === 0 && search.preeditText.length === 0
                    textFormat: Text.PlainText
                    text: search.placeholderText
                    color: search.placeholderTextColor
                    font: search.font
                    elide: Text.ElideRight
                    horizontalAlignment: Text.AlignLeft
                    verticalAlignment: Text.AlignVCenter
                }
                color: root.textColor
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: root.fontSize
                horizontalAlignment: TextInput.AlignLeft
                verticalAlignment: TextInput.AlignVCenter
                selectByMouse: true
                background: Rectangle {
                    radius: VLCStyle.dp(6, VLCStyle.scale)
                    color: root.fieldColor
                    border.width: 1
                    border.color: search.activeFocus ? VLCStyle.redesign.accent : root.borderColor
                }
                Keys.onDownPressed: (event) => { list.forceActiveFocus(); list.currentIndex = 0; event.accepted = true }
                onAccepted: {
                    if (list.count > 0)
                        list.choose(list.model[0].code)
                }
            }

            ListView {
                id: list
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                keyNavigationEnabled: true

                function currentIndexOf(code) {
                    for (let i = 0; i < model.length; ++i)
                        if (model[i].code === code)
                            return i
                    return -1
                }
                function choose(code) {
                    root.picked(code)
                    popup.close()
                }

                // the system's language, English and the one chosen first,
                // then all of them by name; the search keeps those it finds.
                // Made while the list is open only: its rows write the names
                // in every script, and the fonts of all of them took most of
                // a second each time a page with a picker was made (Settings)
                model: {
                    void root._languageRevision
                    if (!popup.visible)
                        return []
                    const all = SubtitlePreferences.languages
                    const query = search.text.trim().toLowerCase()
                    const first = []
                    if (root.allowNone)
                        first.push({ code: "", name: root.noneText, native: "" })
                    if (query === "") {
                        const suggested = [SubtitlePreferences.systemLanguage(), "en", root.code]
                        for (const code of suggested) {
                            if (code === "" || first.some(e => e.code === code))
                                continue
                            const entry = all.find(e => e.code === code)
                            if (entry)
                                first.push(entry)
                        }
                        return first.concat(all.filter(e => !first.some(f => f.code === e.code)))
                    }
                    const matches = all.filter(e => e.name.toLowerCase().includes(query)
                                                    || e.native.toLowerCase().includes(query)
                                                    || e.code.toLowerCase() === query)
                    // those starting with it first, each group by name (a
                    // sort that only tells the groups apart left them mixed)
                    matches.sort((a, b) => (b.name.toLowerCase().startsWith(query) ? 1 : 0)
                                           - (a.name.toLowerCase().startsWith(query) ? 1 : 0)
                                           || a.name.localeCompare(b.name))
                    return (root.allowNone && root.noneText.toLowerCase().includes(query) ? first : []).concat(matches)
                }

                delegate: T.ItemDelegate {
                    id: item
                    required property var modelData
                    required property int index
                    width: ListView.view.width
                    implicitHeight: VLCStyle.dp(34, VLCStyle.scale)
                    focusPolicy: Qt.StrongFocus
                    highlighted: ListView.isCurrentItem && list.activeFocus
                    Accessible.name: modelData.name + (modelData.native ? ", " + modelData.native : "")
                    onClicked: list.choose(modelData.code)
                    Keys.onReturnPressed: list.choose(modelData.code)
                    background: Rectangle {
                        radius: VLCStyle.dp(4, VLCStyle.scale)
                        color: item.highlighted || item.hovered ? Qt.rgba(VLCStyle.redesign.accent.r, VLCStyle.redesign.accent.g,
                                                                          VLCStyle.redesign.accent.b, 0.16)
                                                               : "transparent"
                    }
                    contentItem: RowLayout {
                        spacing: VLCStyle.dp(8, VLCStyle.scale)
                        Text {
                            Layout.leftMargin: VLCStyle.dp(8, VLCStyle.scale)
                            textFormat: Text.PlainText
                            text: item.modelData.name
                            color: item.modelData.code === root.code ? VLCStyle.redesign.accent : root.textColor
                            font.family: VLCStyle.redesign.fontFamily
                            font.pixelSize: root.fontSize
                            elide: Text.ElideRight
                            horizontalAlignment: Text.AlignLeft
                            Layout.maximumWidth: item.width * 0.55
                        }
                        Text {
                            Layout.fillWidth: true
                            visible: item.modelData.native !== "" && item.modelData.native !== item.modelData.name
                            textFormat: Text.PlainText
                            text: item.modelData.native
                            color: root.mutedColor
                            font.family: VLCStyle.redesign.fontFamily
                            font.pixelSize: root.fontSize - 1
                            elide: Text.ElideRight
                            horizontalAlignment: Text.AlignRight
                            Layout.rightMargin: VLCStyle.dp(8, VLCStyle.scale)
                        }
                    }
                }
                Controls.ScrollBar.vertical: Controls.ScrollBar {
                    policy: Controls.ScrollBar.AsNeeded
                    // Basic's handle is light grey: darker in the light theme
                    palette.mid: VLCStyle.palette.isDark ? undefined : VLCStyle.redesign.tinted("#6b6b6b")
                    palette.dark: VLCStyle.palette.isDark ? undefined : VLCStyle.redesign.tinted("#2e2e2e")
                }
            }
        }
    }
}
