/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import QtQuick.Templates as T
import QtQuick.Controls.impl as Impl
import VLC.Style
import VLC.Widgets as Widgets

// Dropdown of the design (Figma component "Dropdown"): a 320 x 36 well
// (#090909, 2 px padding) around a 316 x 32 option (#191919), 14 px text
// and the 24 px chevron at 14 px from the edges
T.ComboBox {
    id: root

    function px(value) { return VLCStyle.dp(value, VLCStyle.scale) }
    function c(value) { return VLCStyle.redesign.color(value) }

    implicitWidth: px(320)
    implicitHeight: px(36)
    padding: px(2)
    // (the chevron on the left, right to left)
    leftPadding: mirrored ? px(16 + 24 + 10) : px(16)
    rightPadding: mirrored ? px(16) : px(16 + 24 + 10)
    textRole: "label"
    // the whole choice when it is cut short (a long translation)
    T.ToolTip.visible: hovered && !popup.visible && valueText.truncated
    T.ToolTip.text: displayText
    T.ToolTip.delay: 650
    focusPolicy: Qt.StrongFocus
    // a press through an assistive tool opens the list, as a click does (Qt's combo box answers its keys only)
    Accessible.onPressAction: popup.visible ? popup.close() : popup.open()
    // (its name is the setting's: the choice it shows is told with it)
    Accessible.description: displayText
    font.family: VLCStyle.redesign.fontFamily
    font.pixelSize: px(14)

    // A long list (the TV catalog's languages and countries, about 200): a
    // field above it to type in, the list then showing the choices whose
    // name holds the text, those starting with it first. (A row found
    // emits activated() without setting the box's current index, which
    // would undo its binding: the box follows its choice from onActivated.)
    property bool searchable: false
    readonly property string _query: searchable ? searchBox.text.trim().toLowerCase() : ""
    readonly property bool _searching: _query.length > 0
    readonly property var _found: {
        void root.model
        if (!_searching)
            return []
        const starting = []
        const holding = []
        for (let i = 0; i < count; ++i) {
            const text = String(textAt(i))
            const lower = text.toLowerCase()
            if (!lower.includes(_query))
                continue
            const entry = { __choiceIndex: i }
            entry[textRole || "label"] = text
            if (lower.startsWith(_query))
                starting.push(entry)
            else
                holding.push(entry)
        }
        return starting.concat(holding)
    }
    function _chooseFound(index) {
        popup.close()
        activated(index)
    }

    // The scroll bar of the list: the 3 px bar of the design, a strip 12 px
    // wide to take hold of (it only showed the place: a touchpad, without a
    // wheel, could not drag it, discussion #269), wider under the pointer
    component DragBar: T.ScrollBar {
        id: bar
        readonly property real handleWidth: root.px(bar.hovered || bar.pressed ? 6 : 3)
        readonly property real edgeGap: root.px(2)
        implicitWidth: root.px(12)
        implicitHeight: implicitContentHeight + topPadding + bottomPadding
        topPadding: edgeGap
        bottomPadding: edgeGap
        // (the bar at the list's edge: on the left, right to left)
        leftPadding: bar.mirrored ? edgeGap : implicitWidth - edgeGap - handleWidth
        rightPadding: bar.mirrored ? implicitWidth - edgeGap - handleWidth : edgeGap
        // (two hundred rows: still a handle to take)
        minimumSize: height > 0 ? Math.min(1, root.px(40) / height) : 0
        hoverEnabled: true
        visible: bar.size < 1.0
        contentItem: Rectangle {
            implicitWidth: bar.handleWidth
            implicitHeight: root.px(40)
            radius: width / 2
            color: bar.pressed ? root.c("#8F8F8F") : root.c("#6B6B6B")
        }
    }

    background: Rectangle {
        radius: root.px(6)
        color: root.c("#090909")
        border.width: root.visualFocus ? 1 : 0
        border.color: VLCStyle.redesign.accent

        Rectangle {
            anchors.fill: parent
            anchors.margins: root.px(2)
            radius: root.px(4)
            // (open, as closed: Figma 6456:13892)
            color: root.hovered && !root.popup.visible ? root.c("#222222") : root.c("#191919")
        }
    }

    contentItem: Text {
        id: valueText
        textFormat: Text.PlainText
        text: root.displayText
        color: root.c("#8F8F8F")
        font: root.font
        verticalAlignment: Text.AlignTop
        // the baseline where the design centres a line of Inter
        topPadding: height / 2 + VLCStyle.redesign.centeredBaseline(font.pixelSize) - valueMetrics.ascent
        FontMetrics { id: valueMetrics; font: valueText.font }
        elide: Text.ElideRight
        horizontalAlignment: Text.AlignLeft
    }

    indicator: Image {
        x: root.mirrored ? root.px(2 + 14) : root.width - root.px(2 + 14) - width
        y: (root.height - height) / 2
        width: root.px(24)
        height: width
        sourceSize: Qt.size(width, height)
        smooth: !VLCStyle.redesign.svgExact(width, height, Screen.devicePixelRatio)
        source: "qrc:///redesign/icons/chevron-down/default.svg"
    }

    // Figma 6456:13892 / 2372:8300: rows of 44, 2 apart, the text 14 in,
    // #1F1F1F under the one chosen or the pointer; the one chosen keeps its
    // grey and gets the check of the accent, 13 from the end
    delegate: T.ItemDelegate {
        id: option
        required property var modelData
        required property int index

        // a row of the search's list: the choice it found, its index in the
        // box's list with it
        readonly property bool found: !!(ListView.view && ListView.view.searchResults)
        readonly property int choiceIndex: found ? modelData.__choiceIndex : index
        readonly property bool chosen: choiceIndex === root.currentIndex

        // (not drawn, the row has its own text: the name an assistive tool
        // reads, with the one chosen)
        text: optionText.text
        Accessible.selected: option.chosen

        width: ListView.view ? ListView.view.width : root.width
        implicitHeight: root.px(44)
        highlighted: found ? ListView.isCurrentItem && ListView.view.activeFocus : root.highlightedIndex === index
        // (the box takes the clicks of its own list's rows only)
        onClicked: if (found) root._chooseFound(choiceIndex)

        // a choice with an icon (the curves of the equalizer presets): the
        // icon 14 in, the text 10 after it (from the right, right to left)
        readonly property string iconDir: option.modelData.icon ?? ""
        readonly property real startPadding: iconDir ? root.px(14 + 24 + 10) : root.px(14)
        readonly property real endPadding: root.px(14 + 24 + 13)
        leftPadding: option.mirrored ? endPadding : startPadding
        rightPadding: option.mirrored ? startPadding : endPadding

        T.ToolTip.visible: option.hovered && optionText.truncated
        T.ToolTip.text: optionText.text
        T.ToolTip.delay: 650

        contentItem: Text {
            id: optionText
            textFormat: Text.PlainText
            text: option.modelData[root.textRole] !== undefined ? option.modelData[root.textRole] : option.modelData
            color: root.c("#8F8F8F")
            font: root.font
            verticalAlignment: Text.AlignTop
            // the baseline where the design centres a line of Inter
            topPadding: height / 2 + VLCStyle.redesign.centeredBaseline(font.pixelSize) - optionMetrics.ascent
            FontMetrics { id: optionMetrics; font: optionText.font }
            elide: Text.ElideRight
            horizontalAlignment: Text.AlignLeft
        }
        background: Rectangle {
            radius: root.px(4)
            color: option.chosen || option.highlighted || option.hovered ? root.c("#1F1F1F") : "transparent"

            // drawn in grey and the accent: with another accent, the grey
            // part and the rest tinted above it
            Image {
                // drawn at the size shown (an SVG: sharp at any scale and zoom)
                sourceSize: Qt.size(width, height)
                smooth: !VLCStyle.redesign.svgExact(width, height, Screen.devicePixelRatio)
                id: choiceIcon
                visible: option.iconDir.length > 0
                readonly property bool twoTone: !VLCStyle.redesign.defaultAccent
                anchors.left: parent.left
                anchors.leftMargin: root.px(14)
                anchors.verticalCenter: parent.verticalCenter
                width: root.px(24)
                height: width
                source: visible ? option.iconDir + (twoTone ? "/default-grey.svg" : "/default.svg") : ""
                Impl.ColorImage {
                    // drawn at the size shown (an SVG: sharp at any scale and zoom)
                    sourceSize: Qt.size(width, height)
                    smooth: !VLCStyle.redesign.svgExact(width, height, Screen.devicePixelRatio)
                    anchors.fill: parent
                    visible: choiceIcon.twoTone
                    source: visible ? option.iconDir + "/default-accent.svg" : ""
                    color: VLCStyle.redesign.accent
                }
            }
            Impl.ColorImage {
                // drawn at the size shown (an SVG: sharp at any scale and zoom)
                sourceSize: Qt.size(width, height)
                smooth: !VLCStyle.redesign.svgExact(width, height, Screen.devicePixelRatio)
                visible: option.chosen
                anchors.right: parent.right
                anchors.rightMargin: root.px(13)
                anchors.verticalCenter: parent.verticalCenter
                width: root.px(24)
                height: width
                source: "qrc:///redesign/track-check-active.svg"
                color: VLCStyle.redesign.accentTint
            }
        }
    }

    popup: T.Popup {
        // a press outside only closes it (on the box too: it doesn't open
        // again), and goes no further, as in a native list
        closePolicy: T.Popup.CloseOnEscape | T.Popup.CloseOnPressOutside
        modal: true
        dim: false
        // Figma: 20 under the field, as wide, padding 2, no border, the
        // drop shadow of the menus
        y: root.height + root.px(20)
        width: root.width
        // (with its search field: as tall while the field finds fewer)
        implicitHeight: Math.min(contentItem.implicitHeight + topPadding + bottomPadding,
                                 root.px(46 * 8 + 2) + listTop)
        readonly property real listTop: root.searchable ? searchBox.implicitHeight + root.px(4) : 0
        padding: root.px(2)
        margins: root.px(8)
        // the search field takes the keys (a list without one: the box)
        focus: root.searchable
        onAboutToShow: searchBox.text = ""
        onOpened: if (root.searchable) searchBox.forceActiveFocus()

        contentItem: Item {
            // the list is a popup (not under the mirrored interface): right
            // to left as the box
            LayoutMirroring.enabled: root.mirrored
            LayoutMirroring.childrenInherit: true
            implicitHeight: root.popup.listTop + popupList.implicitHeight

            Widgets.RedesignTextArea {
                id: searchBox
                visible: root.searchable
                width: parent.width
                placeholderText: qsTr("Search")
                Accessible.name: qsTr("Search")
                // down: the rows found, or the box's list (its keys)
                Keys.onDownPressed: (event) => {
                    event.accepted = true
                    if (root._searching) {
                        if (foundList.count > 0) {
                            foundList.currentIndex = 0
                            foundList.forceActiveFocus()
                        }
                    } else {
                        root.forceActiveFocus()
                        root.incrementCurrentIndex()
                    }
                }
                onAccepted: if (root._found.length > 0) root._chooseFound(root._found[0].__choiceIndex)
            }

            ListView {
                id: popupList
                y: root.popup.listTop
                width: parent.width
                height: parent.height - y
                visible: !root._searching
                clip: true
                spacing: root.px(2)
                implicitHeight: contentHeight
                model: root.popup.visible ? root.delegateModel : null
                currentIndex: root.highlightedIndex
                boundsBehavior: Flickable.StopAtBounds

                // More than its 8 rows (the equalizer presets, the
                // languages): it scrolls, the rows after the 8th cut off
                // where a row ends; show it, as the menus do
                T.ScrollBar.vertical: DragBar { }
            }

            // the wheel moves it by whole rows
            Widgets.RowSnapWheel {
                anchors.fill: popupList
                view: popupList
                visible: popupList.visible
            }

            // the rows the search found (as the box's, the same delegate)
            ListView {
                id: foundList
                readonly property bool searchResults: true
                y: root.popup.listTop
                width: parent.width
                height: parent.height - y
                visible: root._searching
                clip: true
                spacing: root.px(2)
                model: root._found
                delegate: root.delegate
                boundsBehavior: Flickable.StopAtBounds
                keyNavigationEnabled: true
                // up from the first row: back to the field
                Keys.onUpPressed: (event) => {
                    event.accepted = currentIndex <= 0
                    if (event.accepted)
                        searchBox.forceActiveFocus()
                }
                Keys.onReturnPressed: if (currentIndex >= 0) root._chooseFound(root._found[currentIndex].__choiceIndex)
                Keys.onEnterPressed: if (currentIndex >= 0) root._chooseFound(root._found[currentIndex].__choiceIndex)
                T.ScrollBar.vertical: DragBar { }
            }
            Widgets.RowSnapWheel {
                anchors.fill: foundList
                view: foundList
                visible: foundList.visible
            }
            Text {
                y: root.popup.listTop + root.px(12)
                width: parent.width
                visible: root._searching && root._found.length === 0
                textFormat: Text.PlainText
                text: qsTr("No results")
                color: root.c("#6B6B6B")
                font: root.font
                horizontalAlignment: Text.AlignHCenter
            }
        }
        background: Rectangle {
            radius: root.px(6)
            color: root.c("#191919")

            // Figma: drop shadow 0 8 blur 15 #000000 46 % (as RedesignMenu)
            Widgets.RoundedRectangleShadow {
                yOffset: root.px(8)
                blurRadius: 7.5 * VLCStyle.scale
                color: Qt.rgba(0, 0, 0, 0.46)
            }

            // the frame of the main window
            Widgets.RedesignWindowBorder { }
        }
    }
}
