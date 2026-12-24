/*****************************************************************************
 * Copyright (C) 2021 VLC authors and VideoLAN
 *
 * Authors: Benjamin Arnaud <bunjee@omega.gg>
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
import QtQml.Models

import VLC.MainInterface
import VLC.MediaLibrary

import VLC.Widgets as Widgets
import VLC.Util
import VLC.Style
import VLC.Dialogs

Widgets.PageExt {
    id: root

    property bool isMusic: true

    // NOTE: This is used to determine which media(s) shall be displayed.
    property alias parentId: model.parentId
    property alias searchPattern: model.searchPattern
    property alias sortOrder: model.sortOrder
    property alias sortCriteria: model.sortCriteria

    property int initialIndex: 0
    readonly property int currentIndex: view.currentIndex
    property alias model: model
    property alias dragItem: dragItem
    readonly property bool canEditPositions: model.searchPattern === ""
                                             && !model.loading && !model.transactionPending

    property string _placeHolder: root.isMusic ? VLCStyle.noArtAlbumCover : VLCStyle.noArtVideoCover

    hasGridListMode: false
    isSearchable: true
    title: root.isMusic ? "" : qsTr("Playlists")
    libraryTitle: qsTr("Playlists")
    libraryHeader: !root.isMusic
    libraryItemCount: model.count

    headerAction: Component {
        Item {
            implicitWidth: {
                let total = 0
                for (let i = 0; i < actions.children.length; ++i)
                    total += actions.children[i].implicitWidth
                return total + actions.spacing * (actions.children.length - 1)
            }
            implicitHeight: actions.implicitHeight
            Flow {
                id: actions
                width: parent.width
                spacing: VLCStyle.margin_xsmall

                Widgets.ButtonExt {
                    objectName: "playlistAddFilesButton"
                    text: qsTr("Add files")
                    enabled: root.canEditPositions
                    onClicked: {
                        const selected = filePicker.chooseFiles(qsTr("Add files to playlist"))
                        if (selected.length > 0 && root.canEditPositions)
                            model.insert(selected, model.count)
                    }
                }

                Widgets.ButtonExt {
                    objectName: "playlistSubtitlesButton"
                    text: qsTr("Subtitles…")
                    visible: !root.isMusic
                    onClicked: root._tracksDialog().openFor(root.parentId)
                }

                Widgets.ButtonExt {
                    objectName: "playlistMoveUpButton"
                    text: qsTr("Move up")
                    enabled: root.canEditPositions && root.selectedRow > 0
                    onClicked: model.move(view.selectionModel.selectedRows(), root.selectedRow - 1)
                }

                Widgets.ButtonExt {
                    objectName: "playlistMoveDownButton"
                    text: qsTr("Move down")
                    enabled: root.canEditPositions && root.selectedRow >= 0 && root.selectedRow < model.count - 1
                    onClicked: model.move(view.selectionModel.selectedRows(), root.selectedRow + 2)
                }

                Widgets.ButtonExt {
                    objectName: "playlistRemoveItemButton"
                    text: qsTr("Remove")
                    enabled: root.canEditPositions && view.selectionModel.hasSelection
                    onClicked: root.onDelete()
                }
            }
        }
    }

    // made when first opened: it holds models of the library
    property var _subtitleDialog: null
    Component {
        id: subtitleDialogComponent
        SubtitleAssociationsDialog { }
    }
    function _tracksDialog() {
        if (!_subtitleDialog)
            _subtitleDialog = subtitleDialogComponent.createObject(root)
        return _subtitleDialog
    }

    readonly property int selectedRow: view.selectionModel.selectedIndexesFlat.length === 1
                                       ? view.selectionModel.selectedIndexesFlat[0] : -1

    Widgets.FilePicker { id: filePicker; ctx: MainCtx }

    // Events

    onModelChanged: resetFocus()

    onInitialIndexChanged: resetFocus()


    function setCurrentItemFocus(reason) { view.setCurrentItemFocus(reason); }

    function resetFocus() {
        const count = model.count

        if (count === 0 || initialIndex === -1) return

        var index

        if (initialIndex < count)
            index = initialIndex
        else
            index = 0

        view.selectionModel.select(model.index(index, 0), ItemSelectionModel.ClearAndSelect);

        view.positionViewAtIndex(index, ItemView.Contain)

        view.setCurrentItem(index)
    }

    property int _deleteRequest: 0

    // The media of the rows chosen: the model removes these ones, wherever
    // they are by then (not the ones it may not have read from their rows)
    function _removeRows(indexes, dataList, copies) {
        model.remove(indexes, dataList.map(data => data.uncertain ? undefined : data.id), copies)
    }

    function onDelete()
    {
        if (!root.canEditPositions)
            return;

        const indexes = view.selectionModel.selectedIndexes;

        if (indexes.length === 0)
            return;

        const request = ++_deleteRequest
        const copies = model.copiesShown(indexes)
        model.getData(indexes, (dataList) => {
            // asked once for a key pressed again meanwhile
            if (request !== root._deleteRequest)
                return
            // asked even with the error dialogs turned off: nothing undoes it
            if (DialogsProvider.questionDialog(qsTr("Remove selected media from this playlist?"),
                                               qsTr("Remove from playlist"), true,
                                               qsTr("Remove"), qsTr("Cancel")) && root.canEditPositions)
                root._removeRows(indexes, dataList, copies)
        })
    }


    contentItem: FocusScope {

        MLPlaylistModel {
            id: model

            ml: MediaLib

            onCountChanged: {
                // NOTE: We need to cancel the Drag item manually when resetting. Should this be called
                //       from 'onModelReset' only ?
                dragItem.Drag.cancel();

                if (count === 0 || view.selectionModel.hasSelection)
                    return;

                resetFocus();
            }

            function onBusynessChanged() {
                if (transactionPending || loading) {
                    MainCtx.setCursor(root, Qt.BusyCursor)
                    visibilityTimer.start()
                } else {
                    visibilityTimer.stop()
                    progressIndicator.visible = false
                    MainCtx.unsetCursor(root)
                }
            }
        }

        Component.onCompleted: {
            model.transactionPendingChanged.connect(model, model.onBusynessChanged)
            model.loadingChanged.connect(model, model.onBusynessChanged)
            model.onBusynessChanged()
        }

        Widgets.ProgressIndicator {
            id: progressIndicator
            anchors.bottom: parent.bottom
            anchors.right: parent.right
            anchors.margins: VLCStyle.margin_small

            visible: false

            z: 99

            text: root.model?.transactionPending ? qsTr("Processing...") : ""

            Timer {
                id: visibilityTimer

                interval: VLCStyle.duration_humanMoment
            }
        }

        MLDragItem {
            id: dragItem

            view: view

            indexes: indexesFlat ? view.selectionModel.selectedIndexesFlat
                                 : view.selectionModel.selectedIndexes
            indexesFlat: !!view.selectionModel.selectedIndexesFlat

            coverRole: "thumbnail"

            defaultCover: root._placeHolder
        }


        // Figma "file context menu", and the removal from the playlist
        MLContextMenu {
            id: contextMenu

            model: root.model

            parentItem: root

            showPlayAsAudioAction: true

            tableView_popup: (_, indexes, globalPos) => contextMenu.popup(indexes, globalPos, {
                canEditPositions: root.canEditPositions,
                copies: root.model.copiesShown(indexes)
            })
            extraActions: [{
                "text": qsTr("Remove Selected"),
                "icon": "remove",
                "enabled": (dataList, options) => options?.canEditPositions && root.canEditPositions,
                "action": (dataList, options, indexes) => {
                    if (options?.canEditPositions && root.canEditPositions)
                        root._removeRows(indexes, dataList, options.copies)
                }
            }]
        }

        PlaylistMedia
        {
            id: view

            // Settings

            anchors.fill: parent

            focus: (model.count !== 0)

            model: root.model

            dragItem: root.dragItem

            rowContextMenu: contextMenu
            canEditPositions: root.canEditPositions

            isMusic: root.isMusic

            displayMarginBeginning: root.displayMarginBeginning
            displayMarginEnd: root.displayMarginEnd
            fadingEdge.enableBeginningFade: root.enableBeginningFade
            fadingEdge.enableEndFade: root.enableEndFade

            Navigation.parentItem: root

            Navigation.upItem: root.header

            Navigation.cancelAction: function () {
                if (view.currentIndex <= 0) {
                    root.Navigation.defaultNavigationCancel()
                } else {
                    positionViewAtIndex(0, ItemView.Contain)

                    setCurrentItem(0)
                }
            }

            // Events

            onRightClick: (_,_,globalMousePos) => {
                contextMenu.tableView_popup(-1, selectionModel.selectedRows(), globalMousePos)
            }

            // Keys

            Keys.onDeletePressed: root.onDelete()
        }

        Widgets.EmptyLabelButton {
            anchors.centerIn: parent

            visible: !model.loading && (model.count <= 0)

            focus: visible

            text: qsTr("No media found")

            cover: root._placeHolder

            Navigation.parentItem: root
        }
    }
}
