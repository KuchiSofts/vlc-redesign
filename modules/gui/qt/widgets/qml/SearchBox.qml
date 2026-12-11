/*****************************************************************************
 * Copyright (C) 2021 VLC authors and VideoLAN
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
import QtQuick.Templates as T
import QtQuick.Layouts


import VLC.MainInterface
import VLC.Style
import VLC.Widgets as Widgets

FocusScope {
    id: root

    implicitWidth: iconButton.implicitWidth
    implicitHeight: iconButton.implicitHeight

    property alias popup: popup
    property real maxSearchFieldWidth: Number.MAX_VALUE
    property alias buttonWidth: iconButton.implicitWidth
    property string searchPattern
    property alias regexButtonToggled: regexToggleButton.checked
    property alias caseSensitiveButtonToggled: caseSensitiveToggleButton.checked
    property alias compressSearchPatternChanges: searchPatternBinding.delayed
    compressSearchPatternChanges: true
    property alias displayRegexToggleButton: regexToggleButton.visible
    displayRegexToggleButton: false
    property alias displayCaseSensitiveToggleButton: caseSensitiveToggleButton.visible
    displayCaseSensitiveToggleButton: false

    Binding on searchPattern {
        id: searchPatternBinding
        value: textField.text
    }

    property bool popBelow: true
    property alias toggleButton: iconButton
    property alias textField: textField
    readonly property bool expanded: popup.visible

    // public functions

    function expandAndFocus() {
        popup.open()
        textField.forceActiveFocus(Qt.ShortcutFocusReason)
    }

    function retract() {
        popup.close()
    }

    readonly property ColorContext colorContext: ColorContext {
        id: theme
    }

    // right to left (Hebrew, Arabic...): the field opens on the other side
    // of the button, its buttons on its left (a popup is not under the
    // mirrored interface: its content mirrors itself)
    readonly property bool _rtl: Qt.application.layoutDirection === Qt.RightToLeft

    Widgets.IconToolButton {
        id: iconButton

        anchors.fill: parent

        font.pixelSize: VLCStyle.icon_banner

        text: VLCIcons.search
        description: qsTr("Filter")

        focus: true
        checked: popup.visible

        Navigation.parentItem: root
        Navigation.downItem: root.popBelow ? textField : null
        Navigation.upItem: root.popBelow ? null : textField

        onClicked: {
            if (!popup.visible)
                expandAndFocus()
            else
                root.retract()
        }

        T.Popup {
            id: popup
            focus: true

            x: iconButton.mirrored ? 0 : -width + parent.width
            y: root.popBelow ? parent.height : -height

            implicitWidth: Math.max(implicitBackgroundWidth + leftInset + rightInset,
                                    implicitContentWidth + leftPadding + rightPadding)
            implicitHeight: Math.max(implicitBackgroundHeight + topInset + bottomInset,
                                     implicitContentHeight + topPadding + bottomPadding)

            // (one binding: a Binding over the value set here took that value
            // for a change from elsewhere)
            closePolicy: (textField.text.length === 0) ? T.Popup.CloseOnPressOutside
                                                       : T.Popup.NoAutoClose

            height: 0

            onOpened: {
                textField.forceActiveFocus(iconButton.focusReason)
            }

            onClosed: {
                iconButton.forceActiveFocus(iconButton.focusReason)
            }

            onAboutToHide: {
                textField.text = ""
            }

            component EnterExitTransition : Transition {
                id: transition

                property alias animation: animation

                NumberAnimation {
                    id: animation

                    property: "height"
                    easing.type: Easing.InOutSine
                    duration: VLCStyle.duration_long
                }

                onRunningChanged: {
                    if (running)
                        textField.clip = true
                    else
                        textField.clip = false
                }
            }

            enter: EnterExitTransition {
                // NOTE: It is intentional that `from` is not used.
                animation.to: popup.implicitHeight
            }

            exit: EnterExitTransition {
                // NOTE: It is intentional that `from` is not used.
                animation.to: 0.0
            }

            contentItem: TextFieldExt {
                id: textField

                property bool _keyPressed: false

                LayoutMirroring.enabled: root._rtl
                LayoutMirroring.childrenInherit: true

                colorContext.palette: theme.palette

                implicitWidth: VLCStyle.widthSearchInput

                readonly property real _sidePadding: padding + VLCStyle.dp(4, VLCStyle.scale)
                readonly property real _buttonsWidth: insideRow.visible ? insideRow.width : 0.0

                padding: VLCStyle.dp(6, VLCStyle.scale)
                leftPadding: _sidePadding + (root._rtl ? _buttonsWidth : 0.0)
                rightPadding: _sidePadding + (root._rtl ? 0.0 : _buttonsWidth)

                radius: clearButton.radius

                selectByMouse: true

                placeholderText: qsTr("filter")

                // the buttons in the field, after its text
                readonly property Item _firstButton: caseSensitiveToggleButton.visible ? caseSensitiveToggleButton
                                                                                       : (regexToggleButton.visible ? regexToggleButton
                                                                                                                    : (clearButton.visible ? clearButton : null))

                Navigation.parentItem: root
                Navigation.upItem: root.popBelow ? iconButton : null
                Navigation.downItem: root.popBelow ? null : iconButton
                Navigation.rightItem: root._rtl ? null : _firstButton
                Navigation.leftItem: root._rtl ? _firstButton : null
                Navigation.cancelAction: function() {
                    root.retract()
                    iconButton.focusReason = Qt.ShortcutFocusReason
                }

                Accessible.searchEdit: true
                Accessible.name: placeholderText

                //ideally we should use Keys.onShortcutOverride but it doesn't
                //work with TextField before 5.13 see QTBUG-68711
                // (a holder like the popups: destroyed with the keyboard,
                // it is taken off the list; written "off", the switch stayed off)
                onActiveFocusChanged: MainCtx.holdGlobalShortcuts(textField, activeFocus)

                Keys.priority: Keys.AfterItem

                Keys.onPressed: (event) => {
                    _keyPressed = true

                    //we don't want Navigation.cancelAction to match Backspace
                    if (event.matches(StandardKey.Backspace))
                        event.accepted = true

                    Navigation.defaultKeyAction(event)
                }

                Keys.onReleased: (event) => {
                    if (_keyPressed === false)
                        return

                    _keyPressed = false

                    //we don't want Navigation.cancelAction to match Backspace
                    if (event.matches(StandardKey.Backspace))
                        event.accepted = true

                    Navigation.defaultKeyReleaseAction(event)
                }

                Row {
                    id: insideRow

                    anchors.verticalCenter: parent.verticalCenter
                    anchors.right: parent.right
                    anchors.rightMargin: VLCStyle.margin_xxsmall

                    spacing: VLCStyle.margin_xxsmall

                    visible: parent.height > height

                    Widgets.IconToolButton {
                        id: caseSensitiveToggleButton

                        anchors.verticalCenter: parent.verticalCenter

                        // Animating font properties with native rendering is probably not a good idea:
                        font.pixelSize: 0.6 * (contentItem.renderType === Text.QtRendering ? textField.height
                                                                                           : textField.implicitHeight)
                        text: VLCIcons.ic_fluent_text_change_case_24_regular

                        description: qsTr("Case sensitive")

                        onClicked: {
                            checked = !checked
                        }

                        // (the row mirrored in a right to left layout:
                        // the arrows go to the buttons the user sees there)
                        Navigation.parentItem: textField
                        Navigation.leftItem: root._rtl ? regexToggleButton : textField
                        Navigation.rightItem: root._rtl ? textField : regexToggleButton
                    }

                    Widgets.IconToolButton {
                        id: regexToggleButton

                        anchors.verticalCenter: parent.verticalCenter

                        // Animating font properties with native rendering is probably not a good idea:
                        font.pixelSize: 0.6 * (contentItem.renderType === Text.QtRendering ? textField.height
                                                                                           : textField.implicitHeight)
                        text: VLCIcons.regex

                        description: qsTr("Use regular expression")

                        onClicked: {
                            checked = !checked
                        }

                        Navigation.parentItem: textField
                        Navigation.leftItem: root._rtl ? clearButton : caseSensitiveToggleButton
                        Navigation.rightItem: root._rtl ? caseSensitiveToggleButton : clearButton
                    }

                    Widgets.IconToolButton {
                        id: clearButton

                        anchors.verticalCenter: parent.verticalCenter

                        // Animating font properties with native rendering is probably not a good idea:
                        font.pixelSize: 0.6 * (contentItem.renderType === Text.QtRendering ? textField.height
                                                                                           : textField.implicitHeight)
                        text: VLCIcons.close

                        description: qsTr("Clear")

                        visible: (textField.text.length > 0)

                        onVisibleChanged: {
                            if (activeFocus && !visible && parent.visible) {
                                textField.focus = true
                                textField.focusReason = focusReason
                            }
                        }
                        onClicked: textField.clear()

                        Navigation.parentItem: textField
                        Navigation.leftItem: root._rtl ? null : regexToggleButton
                        Navigation.rightItem: root._rtl ? regexToggleButton : null
                    }
                }
            }
        }
    }
}
