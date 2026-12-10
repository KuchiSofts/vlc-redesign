/*****************************************************************************
 * Copyright (C) 2019 VLC authors and VideoLAN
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
import QtQuick.Controls.Basic as Controls
import QtQml.Models


import VLC.MainInterface
import VLC.Style
import VLC.Widgets as Widgets
import VLC.Util
import VLC.PlayerControls

Item {
    id: root

    // The editor remains the sole owner of its drag views. In the in-player
    // dialog, only their visual parent moves to the player's bottom strip.
    property Item previewHost: null

    property bool dragActive: !!_viewThatContainsDrag || buttonDragItem.Drag.active

    property alias removeInfoRectVisible: buttonList.removeInfoRectVisible
    property alias usedControls: buttonList.usedControls

    property EditorDNDView _viewThatContainsDrag: null

    signal dragStarted(int controlId)
    signal dragStopped(int controlId)

    // A bar changed and not saved yet: its tab's name with a mark (the
    // dialog that held this function is gone: the editor is in the player)
    function _markDirty(text) {
        return text + " *"
    }

    readonly property ColorContext colorContext: ColorContext {
        id: theme
        colorSet: ColorContext.View
    }

    ColumnLayout {
        id: editorColumn
        anchors.fill: parent
        spacing: 0

        // Figma: no player tabs (the main player is edited)
        Controls.TabBar {
            id: bar
            z: 1
            visible: false
            Layout.preferredHeight: 0

            background: Rectangle {
                color: VLCStyle.redesign.color("#0e0e0e", "#c2c2c1")
            }

            readonly property int currentIdentifier: currentItem ? currentItem.identifier : -1

            Repeater {
                model: MainCtx.controlbarProfileModel.availableModels

                delegate: EditorTabButton {
                    readonly property int identifier: modelData.identifier

                    selected: index === bar.currentIndex

                    implicitWidth: VLCStyle.button_width_large

                    text: {
                        const text = modelData.name

                        const profile = MainCtx.controlbarProfileModel.currentModel
                        if (profile && profile.getModel(identifier).dirty)
                            return _markDirty(text)
                        else
                            return text
                    }

                    onDropEnterred: {
                        bar.currentIndex = index
                    }
                }
            }
        }

        Item {
            id: previewArea
            parent: root.previewHost ? root.previewHost : editorColumn
            anchors.fill: root.previewHost ? parent : undefined
            Layout.preferredHeight: root.previewHost ? -1 : VLCStyle.controlLayoutHeight * 1.5
            Layout.fillWidth: !root.previewHost

            TextMetrics {
                id: leftMetric
                text: qsTr("L   E   F   T")
                font.pixelSize: VLCStyle.fontSize_xxlarge
            }

            TextMetrics {
                id: centerMetric
                text: qsTr("C   E   N   T   E   R")
                font.pixelSize: VLCStyle.fontSize_xxlarge
            }

            TextMetrics {
                id: rightMetric
                text: qsTr("R   I   G   H   T")
                font.pixelSize: VLCStyle.fontSize_xxlarge
            }

            Repeater {
                // none made while the strip they are shown in is hidden (the
                // bar of the player is edited in place)
                model: previewArea.visible ? MainCtx.controlbarProfileModel.availableModels : 0

                delegate: RowLayout {
                    id: layout

                    // can't use StackLayout or change visibility
                    // because there is a bug with the dragging
                    // that it doesn't work when the visibility
                    // is set to false, so instead use stacking
                    // and width/height to show the current view
                    clip: true
                    z: bar.currentIdentifier === identifier ? 0 : -1
                    width: bar.currentIdentifier === identifier ? parent.width : 0
                    height: bar.currentIdentifier === identifier ? parent.height : 0
                    visible: root.dragActive || (bar.currentIdentifier === identifier)

                    readonly property int identifier: modelData.identifier
                    readonly property PlayerControlbarModel model: {
                        if (!!MainCtx.controlbarProfileModel.currentModel)
                            return MainCtx.controlbarProfileModel.currentModel.getModel(identifier)
                        else
                            return null
                    }

                    spacing: VLCStyle.margin_small

                    Repeater {
                        id: repeater

                        model: 3 // left, center, and right

                        function getModel(index) {
                            if (!!layout.model) {
                                switch (index) {
                                case 0:
                                    return layout.model.left
                                case 1:
                                    return layout.model.center
                                case 2:
                                    return layout.model.right
                                default:
                                    return undefined
                                }
                            } else {
                                return undefined
                            }
                        }

                        function getMetric(index) {
                            switch (index) {
                            case 0:
                                return leftMetric
                            case 1:
                                return centerMetric
                            case 2:
                                return rightMetric
                            }
                        }

                        Loader {
                            id : playerBtnDND
                            active: !!repeater.getModel(index)

                            Layout.fillHeight: true
                            Layout.fillWidth: {
                                if (count === 0) {
                                    for (let i = 0; i < repeater.count; ++i) {
                                        const item = repeater.itemAt(i)
                                        if (!!item && item.count > 0)
                                            return false
                                    }
                                }

                                return true
                            }

                            Layout.minimumWidth: (!!item && item.visible && item.count <= 0) ? Math.max(leftMetric.width,
                                                                                                      centerMetric.width,
                                                                                                      rightMetric.width) * 1.25
                                                                                             : 0

                            readonly property int count: item ? item.count : 0

                            sourceComponent: Rectangle {
                                color: VLCStyle.redesign.color("#151515", "#b5b5b4")

                                border.color: VLCStyle.redesign.color("#373737", "#8e8e8d")
                                border.width: VLCStyle.border
                                border.pixelAligned: (radius < Number.EPSILON)

                                property alias count: dndView.count

                                Connections {
                                    target: root
                                    enabled: dndView.model === layout.model.center

                                    function onDragStarted(controlId) {
                                        // extending spacer widget should not be placed in the
                                        // central alignment view
                                        if (controlId === ControlListModel.WIDGET_SPACER_EXTEND)
                                            visible = false
                                    }

                                    function onDragStopped(controlId) {
                                        if (controlId === ControlListModel.WIDGET_SPACER_EXTEND)
                                            visible = true
                                    }
                                }

                                EditorDNDView {
                                    id: dndView
                                    anchors.fill: parent
                                    anchors.leftMargin: spacing
                                    anchors.rightMargin: spacing

                                    model: repeater.getModel(index)

                                    // controls in the center view can not have
                                    // extra width
                                    extraWidthAvailable: model !== layout.model.center

                                    onContainsDragChanged: {
                                        if (containsDrag)
                                            _viewThatContainsDrag = this
                                        else if (_viewThatContainsDrag === this)
                                            _viewThatContainsDrag = null
                                    }

                                    Text {
                                        anchors.fill: parent

                                        textFormat: Text.PlainText
                                        text: root.previewHost ? "" : repeater.getMetric(index).text
                                        verticalAlignment: Text.AlignVCenter
                                        font.pixelSize: VLCStyle.fontSize_xxlarge
                                        color: VLCStyle.redesign.color("#969696", "#4d4d4d")
                                        horizontalAlignment: Text.AlignHCenter
                                        visible: (count === 0)
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }

        // Figma "Frame 124": the palette
        ToolbarEditorButtonList {
            id: buttonList

            Layout.fillWidth: true
            Layout.fillHeight: true

            Component.onCompleted: {
                controlDragStarted.connect(root.dragStarted)
                controlDragStopped.connect(root.dragStopped)
            }
        }
    }

    // the item of the palette being dragged: its box and icon
    Item {
        id: buttonDragItem

        property string text
        property url iconSource

        visible: Drag.active
        opacity: 0.85
        width: VLCStyle.dp(30, VLCStyle.scale)
        height: VLCStyle.dp(32, VLCStyle.scale)
        Drag.hotSpot.x: width / 2
        Drag.hotSpot.y: height / 2

        x: -1
        y: -1

        Rectangle {
            anchors.fill: parent
            radius: VLCStyle.dp(4, VLCStyle.scale)
            color: VLCStyle.redesign.color(VLCStyle.redesign.controlHoverBackground, "#9c9c9b")
        }
        Widgets.DashedRect {
            anchors.fill: parent
            color: VLCStyle.redesign.accent
        }
        Image {
            anchors.centerIn: parent
            width: VLCStyle.redesign.iconSize
            height: width
            visible: source.toString().length > 0
            source: buttonDragItem.iconSource
            sourceSize: Qt.size(width, height)
            smooth: !VLCStyle.redesign.svgExact(width, height, Screen.devicePixelRatio)
        }
        EditorDummyButton {
            anchors.centerIn: parent
            visible: buttonDragItem.iconSource.toString().length === 0
            text: buttonDragItem.text
            color: theme.fg.primary
        }

        Drag.onActiveChanged: {
            dragAutoScrollHandler.dragItem = Drag.active ? this : null
        }
    }

    ViewDragAutoScrollHandler {
        id: dragAutoScrollHandler

        view: _viewThatContainsDrag ? _viewThatContainsDrag : null
    }
}
