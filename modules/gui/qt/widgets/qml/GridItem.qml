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
import QtQuick.Templates as T
import QtQuick.Layouts
import QtQml.Models

import VLC.MainInterface
import VLC.Widgets as Widgets
import VLC.Util
import VLC.Style

T.ItemDelegate {
    id: root

    // Properties

    required property Item view

    property real pictureWidth: VLCStyle.colWidth(1)
    property real pictureHeight: pictureWidth
    property int titleTopMargin: VLCStyle.gridItemTitle_topMargin
    property int subtitleTopMargin: VLCStyle.gridItemSubtitle_topMargin
    property Item dragItem: null

    readonly property int selectedBorderWidth: VLCStyle.gridItemSelectedBorder

    property int _modifiersOnLastPress: Qt.NoModifier

    // if true, texts are horizontally centered, provided it can fit in pictureWidth
    property bool textAlignHCenter: false

    // if the item is selected
    property bool selected: false

    // Aliases

    property alias mediaCover: picture

    property alias image: picture.source
    property alias cacheImage: picture.cacheImage
    property alias fallbackImage: picture.fallbackImageSource

    property alias fillMode: picture.fillMode

    property alias title: titleLabel.text
    // The card of the redesign (Home's and Videos' cards): the name in the
    // design's type (Inter 16, regular, the secondary text colour) under a
    // picture of radius 12, the line under it 13 in the dim colour. The
    // pages of the music, Recent and the network take it with this.
    property bool redesign: false
    readonly property bool _dark: theme.palette?.isDark ?? true
    property int titleFontPixelSize: redesign ? VLCStyle.dp(16, VLCStyle.scale) : VLCStyle.fontSize_normal
    property string titleFontFamily: redesign ? VLCStyle.redesign.fontFamily : ""
    property int titleFontWeight: redesign ? Font.Normal : Font.DemiBold
    property color titleColor: redesign ? VLCStyle.redesign.color(VLCStyle.redesign.textSecondary, undefined, _dark)
                                        : theme.fg.primary
    property color selectedTitleColor: redesign ? VLCStyle.redesign.color(VLCStyle.redesign.textSecondary, "#4d4d4d", _dark)
                                                : theme.fg.highlight
    property alias subtitle: subtitleTxt.text
    property color subtitleColor: redesign ? VLCStyle.redesign.color("#6B6B6B", undefined, _dark) : theme.fg.secondary
    property int subtitleFontPixelSize: redesign ? VLCStyle.dp(13, VLCStyle.scale) : 0
    property string subtitleFontFamily: redesign ? VLCStyle.redesign.fontFamily : ""
    // Text boxes of the design (0: the line height of the font): the
    // baselines of Inter in them
    property int titleBoxHeight: redesign ? VLCStyle.dp(19, VLCStyle.scale) : 0
    property int subtitleBoxHeight: redesign ? VLCStyle.dp(16, VLCStyle.scale) : 0
    property alias subtitleVisible: subtitleTxt.visible
    property alias playCoverShowPlay: picture.playCoverShowPlay
    property alias implicitPlayCoverShowPlay: picture.implicitPlayCoverShowPlay
    property alias playIconSize: picture.playIconSize
    property alias pictureRadius: picture.radius
    property alias effectiveRadius: picture.effectiveRadius
    property alias pictureOverlay: picture.imageOverlay

    property alias selectedShadow: selectedShadow
    property alias unselectedShadow: unselectedShadow

    property alias artworkTextureProvider: picture.textureProvider

    // Signals

    signal playClicked
    signal addToPlaylistClicked
    signal itemClicked(int modifier, bool select)
    signal itemDoubleClicked(int modifier)
    signal contextMenuButtonClicked(Item menuParent, point globalMousePos)

    // Settings

    implicitWidth: layout.implicitWidth
    implicitHeight: layout.implicitHeight

    width: Math.round(implicitWidth)
    height: Math.round(implicitHeight)

    highlighted: (hovered || visualFocus)

    Accessible.role: Accessible.Cell
    Accessible.name: title
    Accessible.selected: root.selected
    Accessible.onPressAction: root.playClicked()

    Keys.onMenuPressed: root.contextMenuButtonClicked(picture, root.mapToGlobal(0, root.height))

    Component.onCompleted: {
        // Qt Quick AbstractButton sets a cursor for itself, unset it so that if the view has
        // busy cursor, it is visible over the delegate:
        MainCtx.unsetCursor(this)
    }

    // States

    states: [
        State {
            name: "highlighted"
            when: highlighted

            PropertyChanges {
                selectedShadow.opacity: 1.0
                unselectedShadow.opacity: 0
                picture.implicitPlayCoverShowPlay: true
            }
        }
    ]

    transitions: [
        Transition {
            from: ""
            to: "highlighted"
            // reversible: true // doesn't work

            SequentialAnimation {
                PropertyAction {
                    target: picture
                    property: "implicitPlayCoverShowPlay"
                }

                NumberAnimation {
                    properties: "opacity"
                    duration: VLCStyle.duration_long
                    easing.type: Easing.InSine
                }
            }
        },

        Transition {
            from: "highlighted"
            to: ""

            SequentialAnimation {
                PropertyAction {
                    target: picture
                    property: "implicitPlayCoverShowPlay"
                }

                NumberAnimation {
                    properties: "opacity"
                    duration: VLCStyle.duration_long
                    easing.type: Easing.OutSine
                }
            }
        }
    ]

    // Childs

    readonly property ColorContext colorContext: ColorContext {
        id: theme
        colorSet: ColorContext.Item

        focused: root.visualFocus
        hovered: root.hovered
    }

    DragHandler {
        id: dragHandler

        acceptedDevices: PointerDevice.AllDevices & ~(PointerDevice.TouchScreen)

        target: null

        // Only a press of this item's own becomes its drag. Qt shows this
        // handler a press that something lying over the item took as well
        // (the play bar and its buttons, a pane, a dimmed page), and the
        // handler took that press over once the pointer had moved: a slip
        // on a button of the play bar picked up the item hidden under the
        // bar. Such a press is left to the one that took it.
        property bool ownPress: true
        onGrabChanged: (transition, point) => {
            if (transition === PointerDevice.GrabPassive)
                ownPress = !MainCtx.pressHeldOutside(parent, point.scenePosition)
        }
        grabPermissions: ownPress ? (PointerHandler.CanTakeOverFromItems
                                     | PointerHandler.CanTakeOverFromHandlersOfDifferentType
                                     | PointerHandler.ApprovesTakeOverByAnything)
                                  : PointerHandler.TakeOverForbidden

        onActiveChanged: {
            if (dragItem) {
                if (active && !selected) {
                    root.itemClicked(root._modifiersOnLastPress, true)
                }

                if (active)
                    dragItem.Drag.active = true
                else
                    dragItem.Drag.drop()
            }
        }
    }

    TapHandler {
        acceptedDevices: PointerDevice.AllDevices & ~(PointerDevice.TouchScreen)

        acceptedButtons: Qt.RightButton | Qt.LeftButton

        onSingleTapped: (eventPoint, button) => {
            initialAction()

            // FIXME: The signals are messed up in this item.
            //        Right click does not fire itemClicked?
            if (button === Qt.RightButton)
                contextMenuButtonClicked(picture, eventPoint.globalPosition);
            else
                root.itemClicked(point.modifiers, true);
        }

        onDoubleTapped: (eventPoint, button) => {
            if (button === Qt.LeftButton)
                root.itemDoubleClicked(point.modifiers)
        }

        Component.onCompleted: {
            canceled.connect(this, initialAction)
        }

        function initialAction() {
            _modifiersOnLastPress = point.modifiers

            root.forceActiveFocus(Qt.MouseFocusReason)
        }
    }

    DelegateTouchTapHandler {
        delegate: root

        onSingleTapped: (eventPoint, button) => {
            // initial action is handled in `DelegateTouchTapHandler`
            root.itemClicked(Qt.NoModifier, false)
            root.itemDoubleClicked(Qt.NoModifier)
        }

        onDoubleTapped: (eventPoint, button) => {
            root.playClicked()
        }

        onContextMenuRequested: (index, globalPoint) => {
            root.contextMenuButtonClicked(picture ?? null, globalPoint)
        }
    }

    background: AnimatedBackground {
        width: root.width + (selectedBorderWidth * 2)
        height: root.height + (selectedBorderWidth * 2)

        x: - selectedBorderWidth
        y: - selectedBorderWidth

        enabled: theme.initialized

        // (the redesign's card: the highlight follows the card's corners)
        radius: root.redesign ? Math.min(picture.radius, VLCStyle.dp(12, VLCStyle.scale)) + selectedBorderWidth : 0

        //don't show the backgroud unless selected
        color: root.selected ?  theme.bg.highlight : theme.bg.primary
        border.color: visualFocus ? theme.visualFocus : Qt.alpha(theme.visualFocus, 0.0)
    }

    contentItem: ColumnLayout {
        id: layout

        spacing: 0

        Widgets.MediaCover {
            id: picture

            implicitPlayCoverShowPlay: false
            radius: VLCStyle.gridCover_radius
            color: theme.bg.secondary

            Layout.preferredWidth: root.width
            Layout.preferredHeight: (root.pictureHeight / root.pictureWidth) * root.width
            Layout.alignment: Qt.AlignCenter

            pictureWidth: root.pictureWidth
            pictureHeight: root.pictureHeight

            onPlayIconClicked: (point) => {
                // emulate a mouse click before delivering the play signal as to select the item
                // this helps in updating the selection and restore of initial index in the parent views
                root.itemClicked(point.modifiers, true)
                root.playClicked()
            }

            Connections {
                target: root.GridView

                function onReused() {
                    picture.reinitialize()
                }
                function onPooled() {
                    picture.releaseResources()
                }
             }

            DefaultShadow {
                id: unselectedShadow

                visible: opacity > 0
            }

            DoubleShadow {
                id: selectedShadow

                visible: opacity > 0
                opacity: 0

                primaryVerticalOffset: VLCStyle.dp(6, VLCStyle.scale)
                primaryBlurRadius: VLCStyle.dp(18, VLCStyle.scale)

                secondaryVerticalOffset: VLCStyle.dp(32, VLCStyle.scale)
                secondaryBlurRadius: VLCStyle.dp(72, VLCStyle.scale)

                z: -1
            }
        }

        Widgets.TextAutoScroller {
            id: titleTextRect

            label: titleLabel
            forceScroll: root.visualFocus
            visible: root.title !== ""
            clip: scrolling

            Layout.preferredWidth: Math.min(titleLabel.implicitWidth, root.width)
            Layout.preferredHeight: titleLabel.height
            Layout.topMargin: root.titleTopMargin
            Layout.alignment: root.textAlignHCenter ? Qt.AlignCenter : Qt.AlignLeft

            // (#342) a name cut short shows in full under the mouse: episodes
            // of a series differ only at the end of a long name
            T.ToolTip.delay: VLCStyle.delayToolTipAppear
            T.ToolTip.text: titleLabel.text
            T.ToolTip.visible: titleHover.hovered && titleTextRect.requiredTextWidth > titleLabel.width + 0.5

            HoverHandler {
                id: titleHover
            }

            Widgets.ListLabel {
                id: titleLabel
                font.pixelSize: root.titleFontPixelSize
                font.family: root.titleFontFamily || Qt.application.font.family
                font.weight: root.titleFontWeight

                height: root.titleBoxHeight > 0 ? root.titleBoxHeight : implicitHeight
                verticalAlignment: root.titleBoxHeight > 0 ? Text.AlignTop : Text.AlignVCenter
                topPadding: root.titleBoxHeight > 0
                            ? VLCStyle.redesign.textBaseline(Math.round((root.titleBoxHeight - Math.round(1.2109375 * font.pixelSize)) / 2),
                                                             font.pixelSize) - titleMetrics.ascent
                            : 0
                bottomPadding: 0

                FontMetrics {
                    id: titleMetrics
                    font: titleLabel.font
                }
                color: root.selected ? root.selectedTitleColor : root.titleColor
            }
        }

        Widgets.MenuCaption {
            id: subtitleTxt

            visible: text !== ""
            text: root.subtitle
            elide: Text.ElideRight
            color: (root.selected && !root.redesign)
                ? theme.fg.highlight
                : root.subtitleColor
            font.pixelSize: root.subtitleFontPixelSize > 0 ? root.subtitleFontPixelSize : VLCStyle.fontSize_normal
            font.family: root.subtitleFontFamily || Qt.application.font.family

            Layout.preferredWidth: Math.min(root.width, implicitWidth)
            Layout.preferredHeight: root.subtitleBoxHeight > 0 ? root.subtitleBoxHeight : -1
            Layout.alignment: root.textAlignHCenter ? Qt.AlignCenter : Qt.AlignLeft
            Layout.topMargin: root.subtitleTopMargin
            verticalAlignment: root.subtitleBoxHeight > 0 ? Text.AlignTop : Text.AlignVCenter
            topPadding: root.subtitleBoxHeight > 0
                        ? VLCStyle.redesign.textBaseline(Math.round((root.subtitleBoxHeight - Math.round(1.2109375 * font.pixelSize)) / 2),
                                                         font.pixelSize) - subtitleMetrics.ascent
                        : 0
            bottomPadding: 0

            FontMetrics {
                id: subtitleMetrics
                font: subtitleTxt.font
            }

            T.ToolTip.delay: VLCStyle.delayToolTipAppear
            T.ToolTip.text: subtitleTxt.text
            T.ToolTip.visible: subtitleTxtMouseHandler.hovered

            HoverHandler {
                id: subtitleTxtMouseHandler
            }
        }

        // (takes the room of a line that is not there: a card without an
        // artist had its title pushed down from the picture, unlike the
        // cards beside it)
        Item {
            visible: root.titleBoxHeight > 0
            Layout.fillHeight: true
            Layout.fillWidth: true
        }
    }
}
