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
import QtQuick.Layouts

import VLC.MediaLibrary

import VLC.MainInterface
import VLC.Style
import VLC.Widgets as Widgets
import VLC.Util

Widgets.PageLoader {
    id: root

    pageModel: [{
        name: "base",
        component: homeComponent,
        default: true
    }, {
        name: "continueWatching",
        component: continueWatchingComponent
    }, {
        name: "favorites",
        component: favoritesComponent
    }, {
        name: "newVideo",
        component: newVideoComponent
    }, {
        name: "newMusic",
        component: newMusicComponent
    }, {
        name: "listenAgain",
        component: listenAgainComponent
    }, {
        // "Recent" of the sidebar
        name: "recent",
        component: recentComponent
    }]

    property int displayMarginBeginning: 0
    property int displayMarginEnd: 0

    property bool enableBeginningFade: true
    property bool enableEndFade: true

    Accessible.role: Accessible.Client
    Accessible.name: qsTr("Home View")
    AccessibleCompat.id: "homeDisplay"


    Component {
        id: homeComponent

        HomePage {
            focus: true
            headerAction: Component {
                RowLayout {
                    spacing: VLCStyle.dp(12, VLCStyle.scale)
                    // Figma: the more button only (the add folder action is in its menu)
                    OpenMediaButton { iconOnly: true; libraryFolder: true }
                }
            }

            onSeeAllButtonClicked: (name, reason) => {
                History.push([...root.pagePrefix, name], reason)
            }
        }
    }

    Component {
        id: continueWatchingComponent

        Widgets.PageExt {
            id: continueWatchingPage

            defaultSortOrder: Qt.DescendingOrder

            title: qsTr("Continue Watching")

            contentItem: VideoAll {
                id: continueWatching

                focus: true

                dateCriteria: "date"

                model: MLRecentVideoModel {
                    ml: MediaLib

                    sortCriteria: continueWatchingPage.sort.criteria
                    sortOrder: continueWatchingPage.sort.order
                    searchPattern: continueWatchingPage.search.pattern

                    readonly property bool needToNavigateBack: !loading && count === 0
                                                               && continueWatchingPage.search.pattern === ""

                    onNeedToNavigateBackChanged: {
                        if (needToNavigateBack)
                            History.previous(Qt.BacktabFocusReason)
                    }
                }

                sectionProperty: model.sortCriteria === "title" ? "title_first_symbol" : ""

                contextMenu: MLContextMenu {
                    model: continueWatching.model

                    showPlayAsAudioAction: true
                }

                displayMarginBeginning: root.displayMarginBeginning
                displayMarginEnd: root.displayMarginEnd

                enableBeginningFade: root.enableBeginningFade
                enableEndFade: root.enableEndFade
            }
        }
    }

    Component {
        id: favoritesComponent

        Widgets.PageExt {
            id: favoritesPage

            defaultSortOrder: Qt.DescendingOrder

            title: qsTr("Favorites")

            contentItem: MediaView {
                // (the id: without one Qt makes the item late, and the page keeps the
                // empty item it had first: no count, Sort, view switch and search)
                id: favoritesView

                // (Home's cards for the same media)
                focus: true
                compactMargins: true
                gridCoverWidth: VLCStyle.dp(200, VLCStyle.scale)
                gridCoverHeight: VLCStyle.dp(200, VLCStyle.scale)

                dateCriteria: "insertion"

                model: MLMediaModel {
                    favoriteOnly: true

                    ml: MediaLib

                    sortCriteria: favoritesPage.sort.criteria || "insertion"
                    sortOrder: favoritesPage.sort.order
                    searchPattern: favoritesPage.search.pattern
                }

                displayMarginBeginning: root.displayMarginBeginning
                displayMarginEnd: root.displayMarginEnd

                enableBeginningFade: root.enableBeginningFade
                enableEndFade: root.enableEndFade
            }
        }
    }

    Component {
        id: newVideoComponent

        Widgets.PageExt {
            id: newVideoPage

            defaultSortOrder: Qt.DescendingOrder

            title: qsTr("New Videos")

            contentItem: VideoAll {
                id: newVideo

                focus: true

                dateCriteria: "insertion"

                model: MLVideoModel {
                    ml: MediaLib

                    sortCriteria: newVideoPage.sort.criteria || "insertion"
                    sortOrder: newVideoPage.sort.order
                    searchPattern: newVideoPage.search.pattern
                }

                sectionProperty: model.sortCriteria === "title" ? "title_first_symbol" : ""

                contextMenu: MLContextMenu {
                    model: newVideo.model

                    showPlayAsAudioAction: true
                }

                displayMarginBeginning: root.displayMarginBeginning
                displayMarginEnd: root.displayMarginEnd

                enableBeginningFade: root.enableBeginningFade
                enableEndFade: root.enableEndFade
            }
        }
    }

    // The media played last, videos and songs (the history of the library),
    // not only the videos left unfinished as "Continue Watching"
    Component {
        id: recentComponent

        Widgets.PageExt {
            id: recentPage

            defaultSortOrder: Qt.DescendingOrder

            title: qsTr("Recent")

            // the header of the library's pages (Home, Videos): the arrows,
            // the count, the sort, the grid/list switch and the search field
            libraryHeader: true
            libraryItemCount: recentView.model?.count ?? -1
            hasGridListMode: recentView.hasGridListMode
            isSearchable: recentView.isSearchable
            sortModel: recentView.sortModel

            MediaView {
                id: recentView

                focus: true
                // Home's cards for the same media (Continue Watching: 316 x
                // 178, 20 apart), not small squares that crop the videos
                compactMargins: true
                gridCoverWidth: VLCStyle.dp(316, VLCStyle.scale)
                gridCoverHeight: VLCStyle.dp(178, VLCStyle.scale)

                anchors.fill: parent

                dateCriteria: "date"

                model: MLRecentMediaModel {
                    ml: MediaLib

                    // the last played first
                    sortCriteria: recentPage.sort.criteria
                    sortOrder: recentPage.sort.order
                    searchPattern: recentPage.search.pattern
                }

                displayMarginBeginning: root.displayMarginBeginning
                displayMarginEnd: root.displayMarginEnd

                enableBeginningFade: root.enableBeginningFade
                enableEndFade: root.enableEndFade
            }
        }
    }

    Component {
        id: listenAgainComponent

        Widgets.PageExt {
            id: listenAgainPage

            defaultSortOrder: Qt.DescendingOrder

            title: qsTr("Listen Again")

            contentItem: MediaView {
                id: listenAgainView // (see favoritesView)

                focus: true
                compactMargins: true
                gridCoverWidth: VLCStyle.dp(200, VLCStyle.scale)
                gridCoverHeight: VLCStyle.dp(200, VLCStyle.scale)

                dateCriteria: "date"

                model: MLRecentAudioModel {
                    ml: MediaLib

                    // the order of Continue Watching: the last played first
                    sortCriteria: listenAgainPage.sort.criteria
                    sortOrder: listenAgainPage.sort.order
                    searchPattern: listenAgainPage.search.pattern
                }

                displayMarginBeginning: root.displayMarginBeginning
                displayMarginEnd: root.displayMarginEnd

                enableBeginningFade: root.enableBeginningFade
                enableEndFade: root.enableEndFade
            }
        }
    }

    Component {
        id: newMusicComponent

        Widgets.PageExt {
            id: newMusicPage

            defaultSortOrder: Qt.DescendingOrder

            title: qsTr("New Music")

            contentItem: MediaView {
                id: newMusicView // (see favoritesView)

                focus: true
                compactMargins: true
                gridCoverWidth: VLCStyle.dp(200, VLCStyle.scale)
                gridCoverHeight: VLCStyle.dp(200, VLCStyle.scale)

                dateCriteria: "insertion"

                model: MLAudioModel {
                    ml: MediaLib

                    sortCriteria: newMusicPage.sort.criteria || "insertion"
                    sortOrder: newMusicPage.sort.order
                    searchPattern: newMusicPage.search.pattern
                }

                displayMarginBeginning: root.displayMarginBeginning
                displayMarginEnd: root.displayMarginEnd

                enableBeginningFade: root.enableBeginningFade
                enableEndFade: root.enableEndFade
            }
        }
    }
}
