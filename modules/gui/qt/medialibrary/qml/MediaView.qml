/******************************************************************************
 * Copyright (C) 2024 VLC authors and VideoLAN
 *
 * Author: Ash <ashutoshv191@gmail.com>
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
 ******************************************************************************/
import QtQuick

import VLC.MediaLibrary

import VLC.MainInterface
import VLC.Widgets as Widgets
import VLC.Util
import VLC.Style

// NOTE: This is a customizable view that can be used with
//       the `MLMediaModel` and its drivatives.
// TODO: Investigate and derive `VideoAll` from `MediaView`.
MainViewLoader {
    id: root

    Accessible.role: Accessible.Pane
    Accessible.name: qsTr("Media view")
    AccessibleCompat.id: "mediaView"

    property int listHeaderPositioning: ListView.OverlayHeader // ListView.InlineHeader, when as a row

    // Currently only respected by the list view:
    property bool enableBeginningFade: true
    property bool enableEndFade: true

    property string listSectionProperty: model.sortCriteria === "title" ? "title_first_symbol" : "" // "", when as a row

    property int listCoverWidth: VLCStyle.trackListAlbumCover_width
    property int listCoverHeight: VLCStyle.trackListAlbumCover_heigth
    property int listCoverRadius: VLCStyle.trackListAlbumCover_radius

    property int gridCoverWidth: VLCStyle.gridCover_music_width
    property int gridCoverHeight: VLCStyle.gridCover_music_height

    property int fillMode: MainCtx.gridView ? Image.PreserveAspectCrop : Image.PreserveAspectFit

    property int displayMarginBeginning: 0
    property int displayMarginEnd: 0

    property bool interactive: true // false, when as a row

    // The grid keeps the 20px side margins of the video grids (rows of the
    // home page), instead of the responsive margins of the base view
    property bool compactMargins: false
    // Home's rows: the design's card sizes at the design's own page width
    property bool designWidthWins: false

    property bool reuseItems: true

    property bool seeAllButtonVisible: model.maximumCount > model.count

    readonly property int currentIndex: currentItem?.currentIndex ?? -1

    readonly property int rowHeight: currentItem?.rowHeight ?? 0

    readonly property int contentLeftMargin: currentItem?.contentLeftMargin ?? 0
    readonly property int contentRightMargin: currentItem?.contentRightMargin ?? 0

    isSearchable: true

    // The order by date the page starts with ("insertion", or "date" for the
    // last played), first in its Sort menu ("Newest First"): without it the
    // menu ticked the title, and there was no way back to it
    property string dateCriteria: ""

    sortModel: [
        ...(dateCriteria !== "" ? [{ text: "", criteria: dateCriteria }] : []),
        { text: qsTr("Alphabetic"), criteria: "title" },
        { text: qsTr("Duration"), criteria: "duration" },
        // (the date the page starts with is above: once in the menu)
        ...(dateCriteria !== "insertion" ? [{ text: qsTr("Added"), criteria: "insertion" }] : []),
        { text: qsTr("Modified"), criteria: "modified" },
        { text: qsTr("Size"), criteria: "file_size" }
    ]

    list: listComponent
    grid: gridComponent
    emptyLabel: emptyLabelComponent


    signal seeAllButtonClicked(int reason)


    function getItemY(index) {
        return currentItem?.getItemY(index) ?? 0
    }

    function _onItemDoubleClicked(model) {
        MediaLib.addAndPlay(model.id)
    }

    // The cover of a media: the library's, else a song's own artwork (a song
    // opened from no library folder, as Listen Again shows, has no cover of
    // the library: the placeholder stood for every one of them, #111)
    function _coverOf(m) {
        if (!m)
            return ""
        if (m.small_cover)
            return m.small_cover
        if (!m.isVideo && m.isLocal && m.mrl)
            return VLCThumbnail.artwork(m.mrl)
        return ""
    }

    function _onActionAtIndex() {
        model.addAndPlay(selectionModel.selectedIndexes)
    }


    MLDragItem {
        id: dragItemId

        view: root.currentItem

        coverRole: "small_cover"

        defaultCover: VLCStyle.noArtAlbumCover // TODO: better fallback image
                                               // use a better vlc branding fallback image like 'noart.png' which is used in vlc 3 for media

        indexesFlat: !!root.selectionModel.selectedIndexesFlat

        indexes: indexesFlat ? root.selectionModel.selectedIndexesFlat : root.selectionModel.selectedIndexes
    }

    MLContextMenu {
        id: contextMenu

        model: root.model
    }

    Component {
        id: gridComponent

        Widgets.ExpandGridItemView {
            id: gridView

            focus: true

            model: root.model

            selectionModel: root.selectionModel

            basePictureWidth: root.gridCoverWidth
            basePictureHeight: root.gridCoverHeight

            // Figma home "Frame 39": cover 200, 20, title 19, 10, artist
            // 19 (268: 18 + 18 with the 1 + 1 the helper adds), gap 20
            fixedPictureWidth: root.compactMargins
            designWidthWins: root.designWidthWins
            horizontalSpacing: root.compactMargins ? VLCStyle.dp(20, VLCStyle.scale) : VLCStyle.column_spacing
            verticalSpacing: root.compactMargins ? VLCStyle.dp(40, VLCStyle.scale) : VLCStyle.column_spacing
            titleTopMargin: root.compactMargins ? VLCStyle.dp(20, VLCStyle.scale) : VLCStyle.gridItemTitle_topMargin
            titleHeight: root.compactMargins ? VLCStyle.dp(18, VLCStyle.scale) : VLCStyle.gridItemTitle_height
            subtitleTopMargin: root.compactMargins ? VLCStyle.dp(10, VLCStyle.scale) : VLCStyle.gridItemSubtitle_topMargin
            subtitleHeight: root.compactMargins ? VLCStyle.dp(18, VLCStyle.scale) : VLCStyle.gridItemSubtitle_height

            leftMargin: (root.compactMargins ? VLCStyle.dp(20, VLCStyle.scale) - extraMargin
                                             : VLCStyle.layout_left_margin) + leftPadding
            rightMargin: (root.compactMargins ? VLCStyle.dp(20, VLCStyle.scale) - extraMargin
                                              : VLCStyle.layout_right_margin) + rightPadding

            displayMarginBeginning: root.displayMarginBeginning
            displayMarginEnd: root.displayMarginEnd

            interactive: root.interactive

            reuseItems: root.reuseItems
            delegateRoles: ["id", "title", "duration", "small_cover", "main_artist", "isVideo", "isLocal", "mrl"]

            Navigation.parentItem: root

            delegate: Widgets.GridItem {
                id: gridDelegate

                required property int index
                required property var model

                // TODO: Investigate if it makes sense to use `sourceClipRect`
                //       instead of setting `fillMode` to preserve aspect crop.
                width: gridView.cellWidth
                height: gridView.cellHeight

                pictureWidth: gridView.maxPictureWidth
                pictureHeight: gridView.maxPictureHeight

                fillMode: root.fillMode

                image: root._coverOf(model)
                fallbackImage: model.isVideo ? VLCStyle.noArtVideoCover : VLCStyle.noArtAlbumCover

                title: model.title || qsTr("Unknown Title")
                // The design: the artist under a regular title (Inter 16,
                // #969696 and #6B6B6B), covers with a radius of 12
                // (the artist, else the duration once it is known: "--:--" under
                // every card of media not read yet looked unfinished)
                subtitle: model.main_artist ? model.main_artist
                          : (model.duration?.valid() ? model.duration.formatHMS() : "")
                titleTopMargin: gridView.titleTopMargin
                subtitleTopMargin: gridView.subtitleTopMargin
                redesign: root.compactMargins
                pictureRadius: root.compactMargins ? VLCStyle.dp(12, VLCStyle.scale) : VLCStyle.gridCover_radius
                titleFontWeight: Font.Normal
                titleFontFamily: VLCStyle.redesign.fontFamily
                titleFontPixelSize: VLCStyle.dp(16, VLCStyle.scale)
                titleColor: VLCStyle.redesign.color(VLCStyle.redesign.textSecondary, "#4d4d4d")
                subtitleFontFamily: VLCStyle.redesign.fontFamily
                subtitleFontPixelSize: VLCStyle.dp(16, VLCStyle.scale)
                subtitleColor: VLCStyle.redesign.color("#6B6B6B", "#6b6b6b")
                titleBoxHeight: root.compactMargins ? VLCStyle.dp(19, VLCStyle.scale) : 0
                subtitleBoxHeight: root.compactMargins ? VLCStyle.dp(19, VLCStyle.scale) : 0

                opacity: gridView.expandIndex !== -1 && gridView.expandIndex !== index ? 0.7 : 1

                dragItem: dragItemId

                onPlayClicked: {
                    if (model.id !== undefined) {
                        MediaLib.addAndPlay(model.id)
                        if (model.isVideo)
                            MainCtx.playerView = true
                    }
                }

                onItemDoubleClicked: root._onItemDoubleClicked(model)

                onContextMenuButtonClicked: (_, globalMousePos) => {
                    gridView.rightClickOnItem(index)
                    contextMenu.popup(selectionModel.selectedIndexes, globalMousePos)
                }

                onItemClicked: (modifier, select) => {
                    gridView.leftClickOnItem(modifier, index, select)
                }

                Behavior on opacity {
                    // NOTE: Do not use `OpacityAnimator` here, interrupting the fade stalls the UI (QTBUG-151700).
                    NumberAnimation {
                        duration: VLCStyle.duration_short
                    }
                }
            }

            onActionAtIndex: root._onActionAtIndex()
        }
    }

    Component {
        id: listComponent

        Widgets.TableViewExt {
            id: tableView

            property var _sortModelLarge: [{
                weight: 1,

                model: {
                    criteria: "title",

                    text: qsTr("Title"),

                    headerDelegate: tableColumns.titleHeaderDelegate,
                    colDelegate: tableColumns.titleDelegate,

                    placeHolder: VLCStyle.noArtAlbumCover // TODO: better fallback image
                }
            }, {
                size: 1,

                model: {
                    criteria: "duration",

                    text: qsTr("Duration"),

                    headerDelegate: tableColumns.timeHeaderDelegate,
                    colDelegate: tableColumns.timeColDelegate
                }
            }]

            property var _sortModelSmall: [{
                weight: 1,

                model: {
                    criteria: "title",

                    text: qsTr("Title"),

                    headerDelegate: tableColumns.titleHeaderDelegate,
                    colDelegate: tableColumns.titleDelegate,

                    placeHolder: VLCStyle.noArtAlbumCover, // TODO: better fallback image

                    subCriterias: ["duration"]
                }
            }]

            focus: true

            model: root.model

            selectionModel: root.selectionModel

            sortModel: _availableRowWidth >= VLCStyle.colWidth(4) ? _sortModelLarge : _sortModelSmall

            headerPositioning: root.listHeaderPositioning

            rowHeight: VLCStyle.tableCoverRow_height

            section.property: root.listSectionProperty

            fadingEdge.enableBeginningFade: root.enableBeginningFade
            fadingEdge.enableEndFade: root.enableEndFade

            dragItem: dragItemId

            displayMarginBeginning: root.displayMarginBeginning
            displayMarginEnd: root.displayMarginEnd

            interactive: root.interactive

            reuseItems: root.reuseItems

            Navigation.parentItem: root

            rowContextMenu: contextMenu

            onItemDoubleClicked: (_, model) => {
                root._onItemDoubleClicked(model)
            }

            onRightClick: (_, _, globalMousePos) => {
                contextMenu.popup(selectionModel.selectedIndexes, globalMousePos)
            }

            onActionForSelection: root._onActionAtIndex()


            MLTableColumns {
                id: tableColumns

                fillMode: root.fillMode

                titleCover_width: root.listCoverWidth
                titleCover_height: root.listCoverHeight
                titleCover_radius: root.listCoverRadius

                criteriaCover: "small_cover"
                coverProvider: (rowModel) => root._coverOf(rowModel)

                showCriterias: tableView.sortModel === tableView._sortModelSmall
            }
        }
    }

    Component {
        id: emptyLabelComponent

        Widgets.EmptyLabelButton {
            focus: true

            cover: VLCStyle.noArtAlbumCover // TODO: better fallback image

            // (a search that finds nothing says so: "try adding sources" stood
            // under a search of a full library)
            text: (root.model?.searchPattern ?? "") !== "" ? qsTr("No results")
                  : qsTr("No media found\nPlease try adding sources")

            Navigation.parentItem: root
        }
    }
}
