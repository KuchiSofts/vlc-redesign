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

import VLC.MediaLibrary

import VLC.Util
import VLC.Widgets as Widgets
import VLC.MainInterface
import VLC.Style

MainViewLoader {
    id: root

    // Properties

    readonly property int currentIndex: currentItem?.currentIndex ?? - 1

    property Component header: null

    readonly property int contentLeftMargin: currentItem?.contentLeftMargin ?? 0
    readonly property int contentRightMargin: currentItem?.contentRightMargin ?? 0

    property int displayMarginBeginning: 0
    property int displayMarginEnd: 0

    // Currently only respected by the list view:
    property bool enableBeginningFade: true
    property bool enableEndFade: true

    property alias parentId: artistModel.parentId
    property alias searchPattern: artistModel.searchPattern
    property alias sortOrder: artistModel.sortOrder
    property alias sortCriteria: artistModel.sortCriteria

    signal artistAlbumViewRequested(var id, int reason)

    function requestArtistAlbumView(reason: int, id = null) {
        if (id !== null) {
            console.assert(id !== undefined)
            artistAlbumViewRequested(id, reason)
        } else {
            // Do not call this function if there is no current item,
            // and you are not providing an explicit id:
            console.assert(currentIndex >= 0)
            // Do not call this function if there is no model:
            console.assert(root.model)
            const data = root.model.getDataAt(currentIndex)
            artistAlbumViewRequested(data.id, reason)
        }
    }

    isSearchable: true

    model: MLArtistModel {
        id: artistModel
        ml: MediaLib
    }

    sortModel: [
        { text: qsTr("Alphabetic"), criteria: "name" },
        { text: qsTr("Tracks Count"),   criteria: "nb_tracks" }
    ]

    grid: gridComponent
    list: tableComponent
    emptyLabel: emptyLabelComponent

    MLContextMenu {
        id: contextMenu

        model: artistModel

        // "Choose pictures for artists" of the settings (discussion #290;
        // off: the menu as it was). The picture is the artist's by name
        // (the library's Unknown Artist and Various Artist: by what they
        // are, their names change with the language).
        extraActions: MainCtx.artistPictures ? [{
            "text": qsTr("Change Picture…"),
            "icon": "profile",
            "action": (dataList) => {
                const id = dataList[0].id
                const name = dataList[0].name
                // (once the menu has closed: the system's file window waits
                // for its answer inside this call)
                Qt.callLater(() => {
                    const chosen = filePicker.chooseImage(qsTr("Choose a picture for %1").arg(name))
                    if (chosen.toString() !== "")
                        artistModel.setArtistPicture(id, name, chosen)
                })
            },
            "enabled": (dataList) => dataList.length === 1 && !!dataList[0].name
        }, {
            "text": qsTr("Remove Picture"),
            "icon": "remove",
            "action": (dataList) => {
                for (const artist of dataList) {
                    if (artist.cover_chosen === true)
                        artistModel.removeArtistPicture(artist.id, artist.name)
                }
            },
            "visible": (dataList) => dataList.some(artist => artist.cover_chosen === true)
        }] : []
    }

    Widgets.FilePicker { id: filePicker; ctx: MainCtx }

    MLDragItem {
        id: artistsDragItem

        view: root.currentItem
        indexes: indexesFlat ? selectionModel.selectedIndexesFlat
                             : selectionModel.selectedIndexes
        indexesFlat: !!selectionModel.selectedIndexesFlat
        defaultCover: VLCStyle.noArtArtistSmall
    }

    Component {
        id: gridComponent

        Widgets.ExpandGridItemView {
            id: artistGrid

            // the cards of the redesign (Home's music cards: 200, 20 apart,
            // the name 20 under the cover), which fill the row as the videos'
            basePictureWidth: VLCStyle.dp(200, VLCStyle.scale)
            basePictureHeight: VLCStyle.dp(200, VLCStyle.scale)
            fixedPictureWidth: true
            horizontalSpacing: VLCStyle.dp(20, VLCStyle.scale)
            verticalSpacing: VLCStyle.dp(40, VLCStyle.scale)
            titleTopMargin: VLCStyle.dp(20, VLCStyle.scale)
            titleHeight: VLCStyle.dp(18, VLCStyle.scale)
            subtitleTopMargin: VLCStyle.dp(6, VLCStyle.scale)
            subtitleHeight: VLCStyle.dp(16, VLCStyle.scale)

            selectionModel: root.selectionModel
            model: artistModel
            focus: true

            displayMarginBeginning: root.displayMarginBeginning
            displayMarginEnd: root.displayMarginEnd

            headerDelegate: root.header
            Navigation.parentItem: root

            onActionAtIndex: (index) => {
                if (selectionModel.selectedIndexes.length > 1) {
                    artistModel.addAndPlay( selectionModel.selectedIndexes )
                } else {
                    currentIndex = index
                    root.requestArtistAlbumView(Qt.TabFocusReason)
                }
            }

            delegate: AudioGridItem {
                id: gridItem

                width: artistGrid.cellWidth
                height: artistGrid.cellHeight

                pictureWidth: artistGrid.maxPictureWidth
                pictureHeight: artistGrid.maxPictureHeight
                pictureRadius: (width / 2) // "pictureWidth" is image source width, postprocessing is done on item

                image: model.cover || ""
                fallbackImage: VLCStyle.noArtArtistSmall

                title: model.name || qsTr("Unknown artist")
                subtitle: qsTr("%1 song", "%1 songs", model.nb_tracks).arg(model.nb_tracks)
                redesign: true
                titleTopMargin: artistGrid.titleTopMargin
                subtitleTopMargin: artistGrid.subtitleTopMargin
                textAlignHCenter: true
                dragItem: artistsDragItem

                onItemClicked: (modifier, select) => { artistGrid.leftClickOnItem(modifier, index, select) }

                onItemDoubleClicked: root.requestArtistAlbumView(Qt.MouseFocusReason, model.id)

                onContextMenuButtonClicked: (_, globalMousePos) => {
                    artistGrid.rightClickOnItem(index)
                    contextMenu.popup(selectionModel.selectedIndexes, globalMousePos)
                }

                selectedShadow.anchors.margins: VLCStyle.dp(1, VLCStyle.scale) // outside border
                unselectedShadow.anchors.margins: VLCStyle.dp(1, VLCStyle.scale) // outside border
            }
        }
    }


    Component {
        id: tableComponent

        Widgets.TableViewExt {
            id: artistTable

            property var _modelSmall: [{
                weight: 1,

                model: ({
                    criteria: "name",

                    subCriterias: [ "nb_tracks" ],

                    text: qsTr("Name"),

                    headerDelegate: tableColumns.titleHeaderDelegate,
                    colDelegate: tableColumns.titleDelegate,

                    placeHolder: VLCStyle.noArtArtistSmall
                })
            }]

            property var _modelMedium: [{
                weight: 1,

                model: {
                    criteria: "name",

                    text: qsTr("Name"),

                    headerDelegate: tableColumns.titleHeaderDelegate,
                    colDelegate: tableColumns.titleDelegate,

                    placeHolder: VLCStyle.noArtArtistSmall
                }
            }, {
                size: 1,

                model: {
                    criteria: "nb_tracks",

                    text: qsTr("Tracks")
                }
            }]

            selectionModel: root.selectionModel
            model: artistModel
            focus: true
            dragItem: artistsDragItem
            rowContextMenu: contextMenu
            rowHeight: VLCStyle.tableCoverRow_height

            displayMarginBeginning: root.displayMarginBeginning
            displayMarginEnd: root.displayMarginEnd

            fadingEdge.enableBeginningFade: root.enableBeginningFade
            fadingEdge.enableEndFade: root.enableEndFade

            preferredHeader: root.header
            Navigation.parentItem: root

            onActionForSelection: (selection) => {
                artistModel.addAndPlay( selection )
                if ( selection.length === 1)
                    requestArtistAlbumView(Qt.TabFocusReason)
            }

            sortModel: (_availableRowWidth < VLCStyle.colWidth(4)) ? _modelSmall
                                                                   : _modelMedium

            onItemDoubleClicked: function(index, model) {
                root.requestArtistAlbumView(Qt.MouseFocusReason, model.id)
            }

            onRightClick: (_,_,globalMousePos) => {
                contextMenu.popup(selectionModel.selectedIndexes, globalMousePos)
            }

            MLTableColumns {
                id: tableColumns

                showCriterias: (artistTable.sortModel === artistTable._modelSmall)
            }
        }
    }

    Component {
        id: emptyLabelComponent

        Widgets.EmptyLabelButton {
            // (a search that finds nothing says so: "try adding sources" stood
            // under a search of a full library)
            text: (root.model?.searchPattern ?? "") !== "" ? qsTr("No results")
                  : qsTr("No artists found\nPlease try adding sources")
            Navigation.parentItem: root
            cover: VLCStyle.noArtArtistCover
        }
    }
}
