/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 or later.
 *****************************************************************************/
import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import QtQuick.Controls.impl as Impl

import VLC.Dialogs
import VLC.MainInterface
import VLC.MediaLibrary
import VLC.Network as Network
import VLC.Playlist
import VLC.Style
import VLC.Util
import VLC.Widgets as Widgets

// Library next to the video (Figma "Player" with the sidebar open, the
// places of Figma 848:1996 "sidebar"): a column of sections and a compact
// list, to pick media without leaving the player. With Live TV on, TV after
// Network: the channels to tune to, where it opens while one plays.
FocusScope {
    id: root

    // Current place: { section, title, trail (the places above it, as
    // crumbs { title, place }), and its own: folder (url) and root (the
    // library folder it was opened from), playlistId, parentId (album,
    // artist, genre), kind (a section of Home), source (a network service),
    // tree (a network node) }
    property var location: ({ section: "home" })
    property var _back: []
    property var _forward: []
    // The models filtered by the search field (the place it was typed in)
    property var _searchedModels: []
    // Home sorted from the panel (its sections have no order of their own)
    property bool _homeSorted: false
    // The service and the node of the network places: changed when one is
    // entered only, its model kept as it was until it goes
    property string _netSource: ""
    property var _netTree: null

    // The search belongs to the place it was typed in: another place starts
    // without it, and the place left shows all of its items again
    onLocationChanged: {
        root._clearSearch()
        root._updateNetwork()
        if (location.section === "tv")
            Qt.callLater(root._showTvChannel)
    }
    // Closed, the models of the panel are gone (and nothing is searched)
    onVisibleChanged: {
        root._clearSearch()
        root._updateNetwork()
        if (visible)
            root._openedWhileTv()
    }
    // (made when first opened: maybe while a channel plays)
    Component.onCompleted: root._openedWhileTv()

    // A wheel its lists don't take (at their ends, or too short to scroll)
    // stays in the panel: under it the music view turns any wheel into the
    // volume (#113). Under every other child: the lists get it first
    MouseArea {
        z: -1
        anchors.fill: parent
        acceptedButtons: Qt.NoButton
        onWheel: (wheel) => { wheel.accepted = true }
    }

    function _clearSearch() {
        for (const model of _searchedModels) {
            if (model && model.searchPattern !== undefined)
                model.searchPattern = ""
        }
        _searchedModels = []
        // (the channels of TV, searched by their own property)
        _searchTv("")
        searchField.visible = false
        searchField.text = ""
    }

    readonly property bool _mlAvailable: MainCtx.mediaLibraryAvailable
    // The folder shown holds the song playing (the paths compared: the same
    // file has URLs encoded differently), with "/" for the separators: the
    // native paths have backslashes on Windows only
    readonly property bool _songFolder: {
        if (location.section !== "folder" || !Player.isStarted
            || Player.videoTracks.count > 0 || Player.audioTracks.count === 0)
            return false
        const folder = Helpers.localPathFromUrl(location.folder ?? "").replace(/\\/g, "/").toLowerCase()
        const song = Helpers.localPathFromUrl(Player.url).replace(/\\/g, "/").toLowerCase()
        return folder !== "" && song.startsWith(folder.endsWith("/") ? folder : folder + "/")
    }
    // Live TV: while its add-on is there and on (as the TV of the sidebar)
    readonly property bool _tvAvailable: Iptv.available && Iptv.enabled
    readonly property bool _tvShown: location.section === "tv"
    readonly property bool _tvHasSources: Iptv.sources.length > 0
    // every section of the panel (their names for the trail)
    readonly property var _allSections: [
        { section: "home", icon: "home", title: qsTr("Home") },
        { section: "videos", icon: "videos", title: qsTr("Videos") },
        { section: "music", icon: "songs", title: qsTr("Music") },
        // the library's folders, videos and songs, as the library's sidebar has them (#139: it had no Folders)
        { section: "folders", icon: "folder", title: qsTr("Folders") },
        { section: "network", icon: "streaming", title: qsTr("Network") }
    ].concat(_tvAvailable ? [{ section: "tv", icon: "tv", title: qsTr("TV") }] : []).concat([
        { section: "playlists", icon: "playlist", title: qsTr("Playlists") },
        { section: "recent", icon: "recent", title: qsTr("Recent") }
    ])

    // The rail: the library's sidebar as Edit Sidebar leaves it, its order,
    // without the rows hidden, with the folders and playlists pinned to it
    // (it listed every section, whatever the sidebar showed)
    readonly property SidebarItems _sidebar: SidebarItems {}
    readonly property var _sidebarSection: ({
        home: "home", video: "videos", music: "music", folders: "folders", network: "network",
        tv: "tv", playlists: "playlists", recent: "recent"
    })
    readonly property var _sections: {
        const rows = []
        for (const entry of _sidebar.shown) {
            if (entry.pin) {
                if (entry.pin.kind === "folder")
                    rows.push({ section: "folder", icon: "folder", title: entry.title, pin: true,
                                place: { section: "folder", folder: entry.pin.url, title: entry.title } })
                else if (_mlAvailable)
                    rows.push({ section: "playlist", icon: "playlist", title: entry.title, pin: true,
                                place: { section: "playlist", playlistId: _ownId(entry.pin.id), title: entry.title } })
                continue
            }
            // (its place: the service of the same name)
            if (entry.key === "radio")
                rows.push({ section: "service", icon: "radio", title: entry.title,
                            place: { section: "service", source: "radio", rail: true, title: entry.title } })
            const section = _allSections.find(s => s.section === _sidebarSection[entry.key])
            if (section)
                rows.push(section)
        }
        return rows.length > 0 ? rows : [_allSections[0]]
    }
    // a folder's path to compare (its URL encoded one way or another, a last
    // slash or not), as the library's sidebar compares its pins
    function _folderKey(url) {
        const path = Helpers.localPathFromUrl(String(url)).replace(/[\/\\]+$/, "")
        return Qt.platform.os === "windows" ? path.toLowerCase() : path
    }
    // the pin is the place open
    function _isPinOpen(row) {
        return row.section === "folder"
            ? location.section === "folder" && _folderKey(location.folder) === _folderKey(row.place.folder)
            : location.section === "playlist" && String(location.playlistId) === String(row.place.playlistId)
    }
    // the radio's countries, or what is in one of them
    readonly property bool radioShown: location.source === "radio"
        || (location.trail ?? []).some(crumb => crumb.place?.source === "radio")
    // (then its row is lit, not its section's)
    readonly property bool _pinShown: _sections.some(row => row.pin && _isPinOpen(row))

    // Leave the player for the library window, on the same section (the
    // properties of its page: null for none)
    signal openLibraryRequested(string section, var properties)

    // Figma "sidebar": the column of sections (50) and the panel (377)
    implicitWidth: VLCStyle.dp(427, VLCStyle.scale)

    // Text of the design in a box of `box` px: a line of `line` px centred
    // in it (Inter: ascender 0.96875, line 1.2109375 em), the baseline from
    // the top of the box
    function _baseline(box, pixelSize, line, ascent) {
        const l = line !== undefined ? line : Math.round(1.2109375 * pixelSize)
        // 0.3 px higher: where Figma 187:328 draws the title and the rows
        // (measured on their glyphs: 0.26..0.43 low otherwise)
        return Math.round((box - l) / 2) + (l - 1.2109375 * pixelSize) / 2 + 0.96875 * pixelSize - ascent - 0.3 * VLCStyle.scale
    }

    function go(place) {
        _back = _back.concat([location])
        _forward = []
        location = place
    }
    function back() {
        if (_back.length === 0)
            return
        _forward = [location].concat(_forward)
        location = _back[_back.length - 1]
        _back = _back.slice(0, -1)
    }
    function forward() {
        if (_forward.length === 0)
            return
        _back = _back.concat([location])
        location = _forward[0]
        _forward = _forward.slice(1)
    }
    // Folder holding a local media (empty for streams)
    function folderOf(media) {
        return folderModel.folderOf(media)
    }
    function showFolder(url) {
        if (!url || url.toString() === "")
            return
        go({ section: "folder", folder: url })
    }
    // A folder from the folder shown: still under the library folder it
    // was opened from, while it is in it
    function _openFolder(url) {
        if (!url || url.toString() === "")
            return
        const libraryRoot = location.section === "folder" ? location.root : undefined
        go({ section: "folder", folder: url,
             root: libraryRoot && _isPrefix(Helpers.folderBreadcrumbs(libraryRoot.folder), Helpers.folderBreadcrumbs(url))
                   ? libraryRoot : undefined })
    }

    // The folders `parts` begin the path `path` (a folder holds the other)
    function _isPrefix(parts, path) {
        return parts.length > 0 && parts.length <= path.length
               && parts.every((part, i) => part.isAuthority === path[i].isAuthority
                                           && part.title.toLowerCase() === path[i].title.toLowerCase())
    }
    // Name of a folder url (its last folder)
    function _nameOf(url) {
        const text = String(url ?? "")
        let path = text.replace(/^file:\/\/\/?/, "")
        try {
            path = decodeURIComponent(path)
        } catch (e) {
            // (not encoded: kept as it is)
        }
        const parts = path.split("/").filter(part => part.length > 0)
        return parts.length > 0 ? parts[parts.length - 1] : text
    }
    function _icon(name) {
        return "qrc:///redesign/icons/" + name + "/default.svg"
    }

    // Folders of the path of the current folder
    readonly property var _folderParts: location.section === "folder" ? Helpers.folderBreadcrumbs(folderModel.folder) : []

    function _isVideoFile(url) {
        return /\.(3gp|asf|avi|flv|m2ts|m4v|mkv|mov|mp4|mpe?g|mts|ogv|ts|vob|webm|wmv)$/i.test(String(url))
    }
    function _isAudioFile(url) {
        return /\.(aac|aiff?|alac|ape|flac|m4a|mka|mp3|oga|ogg|opus|wav|wma)$/i.test(String(url))
    }
    // What the folder shown holds: videos, songs
    readonly property var _folderContent: {
        const content = { video: false, audio: false }
        if (location.section !== "folder")
            return content
        for (let i = 0; i < folderModel.count; ++i) {
            const url = folderModel.data(folderModel.index(i, 0), LocalFolderModel.UrlRole)
            if (_isVideoFile(url))
                content.video = true
            else if (_isAudioFile(url))
                content.audio = true
        }
        return content
    }

    // The crumbs of the sections, above their places
    readonly property var _musicCrumb: ({ title: qsTr("Music"), place: { section: "music" } })
    readonly property var _videosTrail: [{ title: qsTr("Videos"), place: { section: "videos" } }]
    readonly property var _songsTrail: [_musicCrumb, { title: qsTr("Songs"),
                                                      place: { section: "songs", title: qsTr("Songs"),
                                                               trail: [_musicCrumb] } }]

    // The library folder holding the folder shown, and the section it is
    // in: the one it was opened from, else the one holding it (Music >
    // Songs for songs, Videos otherwise)
    readonly property var _folderRoot: {
        if (location.section !== "folder")
            return null
        if (location.root)
            return location.root
        const urls = mlModels.item ? mlModels.item.libraryFolderUrls : []
        let best = ""
        let bestLength = 0
        for (const url of urls) {
            const parts = Helpers.folderBreadcrumbs(url)
            if (parts.length > bestLength && _isPrefix(parts, _folderParts)) {
                best = url
                bestLength = parts.length
            }
        }
        if (best === "")
            return null
        const songs = _songFolder || (_folderContent.audio && !_folderContent.video)
        return { section: songs ? "songs" : "videos", folder: best, trail: songs ? _songsTrail : _videosTrail }
    }
    // The section of the column the place is in
    readonly property string _columnSection: {
        switch (location.section) {
        case "homeall":
            return "home"
        case "songs":
        case "albums":
        case "artists":
        case "genres":
        case "album":
        case "artist":
        case "genre":
            return "music"
        case "service":
        case "netfolder":
            // (Radio hidden in Edit Sidebar: Network, as its other services)
            return radioShown && _sections.some(row => row.section === "service") ? "service" : "network"
        case "playlist":
            return "playlists"
        case "folder":
            // Figma 2160:8732: a folder shown, the Videos icon filled; the
            // folder of the song playing, the Music one (4778:25123)
            if (_folderRoot)
                return _folderRoot.section === "songs" ? "music"
                     : _folderRoot.section === "folders" ? "folders" : "videos"
            return _songFolder ? "music" : "videos"
        default:
            return location.section
        }
    }

    // The address of the place (Figma 848:1996: "Videos > Shows", "... >
    // Shows > The Wand", "Music > Songs", "... > Songs > My Songs"): crumbs
    // { title, place }, the place shown last
    readonly property var _folderCrumbs: {
        const parts = _folderParts
        const libraryRoot = _folderRoot
        const rootParts = libraryRoot ? Helpers.folderBreadcrumbs(libraryRoot.folder) : []
        const inRoot = libraryRoot !== null && _isPrefix(rootParts, parts)
        // (under the library folder, from it; else the whole path)
        const crumbs = inRoot ? libraryRoot.trail.slice() : []
        for (let depth = inRoot ? rootParts.length : 1; depth <= parts.length; ++depth) {
            const part = parts[depth - 1]
            crumbs.push({ title: part.title,
                          place: { section: "folder", folder: part.url,
                                   root: inRoot ? libraryRoot : undefined } })
        }
        if (crumbs.length > 0 && folderModel.folderName !== "")
            crumbs[crumbs.length - 1].title = folderModel.folderName
        return crumbs
    }
    readonly property var _crumbs: {
        let crumbs
        if (location.section === "folder") {
            crumbs = _folderCrumbs
        } else {
            const entry = _allSections.find(s => s.section === location.section)
            const own = { title: location.title ?? (entry ? entry.title : ""), place: location }
            crumbs = location.trail ? location.trail.concat([own]) : [own]
        }
        // the places of the panel itself in the language of the interface
        // (their names were kept with the places, in the language then)
        return crumbs.map(crumb => ({ title: root._placeName(crumb.place) || crumb.title, place: crumb.place }))
    }

    // The name of a place of the panel itself ("" for the places of media:
    // an album, a folder, a playlist keep their names)
    function _placeName(place) {
        switch (place ? place.section : "") {
        case "home": return qsTr("Home")
        case "videos": return qsTr("Videos")
        case "music": return qsTr("Music")
        case "folders": return qsTr("Folders")
        case "network": return qsTr("Network")
        case "playlists": return qsTr("Playlists")
        case "recent": return qsTr("Recent")
        case "tv": return qsTr("TV")
        // (from the column; the same service in Network has the name of the service)
        case "service": return place.rail ? qsTr("Radio") : ""
        case "songs": return qsTr("Songs")
        case "albums": return qsTr("Albums")
        case "artists": return qsTr("Artists")
        case "genres": return qsTr("Genres")
        case "homeall": {
            const section = _homeSections.find(s => s.kind === place.kind)
            return section ? section.title : ""
        }
        default: return ""
        }
    }

    // The models of the place: the media library's (loaded with it, while
    // the panel is shown) and the network's (VLC.Network, as the library's
    // network pages: they always exist)
    Loader {
        id: mlModels
        active: root.visible && root._mlAvailable
        source: "qrc:///qt/qml/VLC/Player/CompactLibraryModels.qml"
        onLoaded: root._homeSorted = false
    }
    Binding {
        target: mlModels.item
        property: "location"
        // (what they use of the place: not its crumbs)
        value: ({ section: root.location.section, kind: root.location.kind, parentId: root.location.parentId })
        when: mlModels.status === Loader.Ready
    }

    Loader {
        id: networkModels
    }
    // (set here, after the service or the node of the place)
    function _updateNetwork() {
        const section = location.section
        if (section === "service")
            _netSource = location.source ?? ""
        else if (section === "netfolder")
            _netTree = location.tree ?? null
        networkModels.sourceComponent = !root.visible ? null
                                      : section === "network" ? networkSourcesComponent
                                      : section === "service" ? networkServiceComponent
                                      : section === "netfolder" ? networkNodeComponent
                                      : null
    }
    // Figma 848:1996 "Network": the services of the Internet (Podcasts,
    // Radio), as the library's Discover > Services
    Component {
        id: networkSourcesComponent
        Item {
            readonly property Network.NetworkSourcesModel model: Network.NetworkSourcesModel { ctx: MainCtx }
        }
    }
    Component {
        id: networkServiceComponent
        Item {
            readonly property Network.NetworkDeviceModel model: Network.NetworkDeviceModel {
                ctx: MainCtx
                sd_source: Network.NetworkDeviceModel.CAT_INTERNET
                source_name: root._netSource
            }
        }
    }
    Component {
        id: networkNodeComponent
        Item {
            readonly property Network.NetworkMediaModel model: Network.NetworkMediaModel {
                ctx: MainCtx
                tree: root._netTree
            }
        }
    }

    // Model and row presentation of the current place (Home: its sections)
    readonly property var _model: {
        const ml = mlModels.item
        switch (location.section) {
        case "folder": return folderModel
        case "videos": return ml ? ml.videoFolders : null
        case "songs": return ml ? ml.songFolders : null
        // (the library's folders as the folder model lists them for the library's Folders page: its order, sort
        // and search)
        case "folders": return _mlAvailable ? folderModel : null
        case "music": return _mlAvailable ? musicCategories : null
        case "albums": return ml ? ml.albums : null
        case "artists": return ml ? ml.artists : null
        case "genres": return ml ? ml.genres : null
        case "album":
        case "artist":
        case "genre": return ml ? ml.tracks : null
        case "homeall": return ml ? (ml[location.kind] ?? null) : null
        case "network":
        case "service":
        case "netfolder": return networkModels.item ? networkModels.item.model : null
        case "playlists": return _mlAvailable ? playlistListModel : null
        case "playlist": return _mlAvailable ? playlistModel : null
        case "recent": return _mlAvailable ? recentModel : null
        default: return null
        }
    }
    // Home: its sections, as the library's Home (HomePage.qml)
    readonly property var _homeSections: {
        const ml = mlModels.item
        if (!ml)
            return []
        return [
            { kind: "continueWatching", title: qsTr("Continue Watching"), model: ml.continueWatching },
            { kind: "listenAgain", title: qsTr("Listen Again"), model: ml.listenAgain },
            { kind: "frequentFolders", title: qsTr("Frequently Visited Folders"), model: ml.frequentFolders },
            { kind: "favorites", title: qsTr("Favorites"), model: ml.favorites },
            { kind: "newVideos", title: qsTr("New Videos"), model: ml.newVideos },
            { kind: "newMusic", title: qsTr("New Music"), model: ml.newMusic }
        ]
    }
    // The models Home sorts and searches (its folders have neither)
    function _homeModels() {
        const ml = mlModels.item
        return ml ? [ml.continueWatching, ml.listenAgain, ml.favorites, ml.newVideos, ml.newMusic] : []
    }
    // The models the sort and the search of the tool row act on
    readonly property var _toolModels: location.section === "home" ? _homeModels()
                                                                  : (_model ? [_model] : [])

    // Items counted in the tool row (Figma: "3 items" under Add; Home, the
    // media of the library)
    readonly property int _count: {
        switch (location.section) {
        case "home":
            return mlModels.item ? mlModels.item.allMedia.count : 0
        case "network":
            // (the "Add a service" row of the sources, gone while searching)
            return Math.max(0, list.count - (searchField.text === "" ? 1 : 0))
        case "tv":
            return Iptv.playerModel.count
        default:
            return list.count
        }
    }
    readonly property bool _counted: location.section === "home" ? !!mlModels.item
                                   : _tvShown ? _tvHasSources
                                   : !!_model

    // The Add row at the top of the list (Figma 848:1996): a folder to the
    // library, or media to a folder (the Open media menu of the library's
    // folders), in Videos, Music and their folders; not in a folder of
    // videos (2425:13624); a playlist in Playlists
    readonly property bool _addShown: {
        switch (location.section) {
        case "playlists":
        case "videos":
        case "songs":
        case "music":
        case "folders":
            return _mlAvailable
        case "folder":
            return folderModel.count > 0 && !_folderContent.video
        default:
            return false
        }
    }

    // The Open media menu of Add, under its row
    OpenMediaButton {
        id: addMediaButton
        // (the list is in the panel, right of the column; the row from the
        // right in a right to left layout)
        x: LayoutMirroring.enabled ? panel.x + list.x + list.width - list.rightMargin - width
                                   : panel.x + list.x + list.leftMargin
        y: panel.y + list.y + list.topMargin
        width: VLCStyle.dp(32, VLCStyle.scale)
        height: width
        // (under the list: the row takes the clicks)
        z: -1
        // (and it shows no tooltip of its own)
        T.ToolTip.visible: false
        opacity: 0
        enabled: root._addShown && root.location.section !== "playlists"
        iconOnly: true
        libraryFolder: true
    }

    // the library's folders (its entry points), the rows of Folders (as FolderDisplay.qml reads them)
    Network.MLFoldersModel {
        id: libraryFolders
        ctx: MainCtx
    }
    Instantiator {
        id: libraryFolderUrls
        model: libraryFolders
        delegate: QtObject {
            required property var url
        }
        // (a folder replaced by another leaves the count as it was)
        property int revision: 0
        onObjectAdded: ++revision
        onObjectRemoved: ++revision
    }
    readonly property var _libraryRootUrls: {
        void libraryFolderUrls.revision
        let urls = []
        for (let i = 0; i < libraryFolderUrls.count; ++i) {
            const entry = libraryFolderUrls.objectAt(i)
            if (entry)
                urls.push(String(entry.url))
        }
        return urls
    }

    LocalFolderModel {
        id: folderModel
        folder: root.location.section === "folder" ? root.location.folder : ""
        // Folders: the library's folders themselves
        roots: root.location.section === "folders" ? root._libraryRootUrls : []
        ml: root._mlAvailable ? MainCtx.mediaLibrary : null
        // Figma: unwatched first, as the folder pages
        sortCriteria: "unwatched"
        sortOrder: Qt.AscendingOrder
    }

    MLPlaylistListModel {
        id: playlistListModel
        ml: root._mlAvailable ? MediaLib : null
        // in the order of the Playlists page of the library (its saved sort)
        Component.onCompleted: {
            const criteria = MainCtx.settingValue("sortCriteria/video/playlists/all", undefined)
            if (criteria !== undefined && String(criteria).length > 0)
                sortCriteria = String(criteria)
            const order = MainCtx.settingValue("sortOrder/video/playlists/all", undefined)
            if (order !== undefined)
                sortOrder = parseInt(order)
        }
    }
    MLPlaylistModel { id: playlistModel; ml: root._mlAvailable ? MediaLib : null }
    // (the last played first, as the Recent page of the library)
    MLRecentMediaModel {
        id: recentModel
        ml: root._mlAvailable ? MediaLib : null
        sortOrder: Qt.DescendingOrder
    }

    Binding {
        target: playlistModel
        property: "parentId"
        value: root.location.playlistId
        when: root.location.section === "playlist"
    }

    // Figma 848:1996 "Music": Songs (the library's folders, "My Songs"),
    // Albums, Artists, Genres
    ListModel {
        id: musicCategories
        ListElement { place: "songs"; name: qsTr("Songs"); icon: "music" }
        ListElement { place: "albums"; name: qsTr("Albums"); icon: "album" }
        ListElement { place: "artists"; name: qsTr("Artists"); icon: "artist" }
        ListElement { place: "genres"; name: qsTr("Genres"); icon: "genre" }
    }

    // A copy of the id of a row: the id read from a row refers to its data,
    // dead once the list changes ("Type error"), and Play all, Shuffle and
    // Add all to queue of an album, an artist, a genre or a playlist added
    // nothing
    function _ownId(id) {
        return id ? MediaLib.deserializeMlItemIdFromString(id.toString()) : id
    }

    function _activate(entry, index) {
        const place = root.location
        switch (place.section) {
        case "folder":
            if (entry.isFolder)
                root._openFolder(entry.url)
            else
                MainPlaylistController.append([entry.url], true)
            break
        case "videos":
        case "songs":
        case "folders":
            // a folder of the library, browsed under the section
            root.go({ section: "folder", folder: entry.url,
                      root: { section: place.section, folder: String(entry.url), trail: root._crumbs } })
            break
        case "music":
            root.go({ section: entry.place, title: entry.name, trail: root._crumbs })
            break
        case "albums":
        case "artists":
        case "genres":
            root.go({ section: place.section.slice(0, -1), parentId: root._ownId(entry.id),
                      title: entry.name ?? entry.title ?? "", trail: root._crumbs })
            break
        case "network":
            if (entry.type === Network.NetworkSourcesModel.TYPE_DUMMY)
                DialogsProvider.openNetDialog()
            else
                root.go({ section: "service", source: entry.name, title: entry.long_name, trail: root._crumbs })
            break
        case "service":
        case "netfolder":
            if (root._isNetworkContainer(entry.type))
                root.go({ section: "netfolder", tree: entry.tree, title: entry.name, trail: root._crumbs })
            else if (root._model)
                root._model.addAndPlay(index)
            break
        case "playlists":
            root.go({ section: "playlist", playlistId: root._ownId(entry.id), title: entry.name, trail: root._crumbs })
            break
        case "homeall":
            if (place.kind === "frequentFolders")
                root.showFolder(entry.url)
            else
                MediaLib.addAndPlay([entry.id])
            break
        default:
            MediaLib.addAndPlay([entry.id])
        }
    }
    // A node of a network source that opens (a directory, a feed, a list)
    function _isNetworkContainer(type) {
        return type === Network.NetworkMediaModel.TYPE_DIRECTORY
               || type === Network.NetworkMediaModel.TYPE_NODE
               || type === Network.NetworkMediaModel.TYPE_PLAYLIST
    }

    // Section column
    Rectangle {
        id: sectionColumn

        // (on the right in a right to left layout, the list on its left)
        anchors.left: parent.left
        width: VLCStyle.dp(50, VLCStyle.scale)
        height: parent.height
        color: VLCStyle.redesign.color(VLCStyle.redesign.sidebarBackground, "#ababaa")

        // In a window too low for every section (under about 470 px), they
        // scroll in the column instead of running over the player's bar
        Flickable {
            anchors.fill: parent
            contentWidth: width
            contentHeight: sectionButtons.y + sectionButtons.height + VLCStyle.dp(8, VLCStyle.scale)
            interactive: contentHeight > height
            boundsBehavior: Flickable.StopAtBounds
            clip: true

            Column {
                id: sectionButtons
                y: VLCStyle.dp(8, VLCStyle.scale)
                width: parent.width
                spacing: VLCStyle.dp(14, VLCStyle.scale)

                Repeater {
                    model: root._sections
                    delegate: SectionButton {
                        required property var modelData
                        // (a pin: its own folder or playlist open)
                        readonly property bool current: modelData.pin
                            ? root._isPinOpen(modelData)
                            : root.location.section === modelData.section
                                  && (modelData.section !== "service" || root.radioShown)
                              || (modelData.section === "playlists" && root.location.section === "playlist"
                                  && !root._pinShown)
                        iconName: modelData.icon
                        // Figma 848:1996: a section's own place, its icon in the
                        // accent; the places in it (a folder, Songs, a
                        // service...), the icon filled (grey)
                        iconState: current && modelData.icon !== "recent" ? "active"
                                 : (!current && !modelData.pin && root._columnSection === modelData.section
                                    && modelData.section !== "recent" && modelData.section !== "playlists") ? "selected"
                                 : "default"
                        description: modelData.title
                        onClicked: {
                            // (Playlists lit by a playlist open: to the list)
                            if (!current || (!modelData.pin && root.location.section !== modelData.section))
                                root.go(modelData.place ?? { section: modelData.section })
                        }
                    }
                }

                SectionButton {
                    iconName: "add"
                    description: qsTr("Open media")
                    onClicked: DialogsProvider.simpleOpenDialog()
                }
            }
        }
    }

    // List panel
    Rectangle {
        id: panel

        anchors.left: sectionColumn.right
        anchors.right: parent.right
        height: parent.height
        // #0E0E0E at 95 % over the video
        color: VLCStyle.redesign.color("#0F0F0F", "#c2c2c1")

        // Header: history, title, menu and the full library
        RowLayout {
            id: header

            x: VLCStyle.dp(20, VLCStyle.scale)
            y: VLCStyle.dp(20, VLCStyle.scale)
            width: parent.width - 2 * x
            height: VLCStyle.dp(24, VLCStyle.scale)
            spacing: 0

            PanelButton {
                iconSource: "qrc:///redesign/arrow-left.svg"
                mirrorIcon: true
                description: qsTr("Previous")
                enabled: root._back.length > 0
                onClicked: root.back()
            }
            PanelButton {
                Layout.leftMargin: VLCStyle.dp(12, VLCStyle.scale)
                iconSource: "qrc:///redesign/arrow-right.svg"
                mirrorIcon: true
                description: qsTr("Next")
                enabled: root._forward.length > 0
                onClicked: root.forward()
            }
            Text {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.leftMargin: VLCStyle.dp(10, VLCStyle.scale)
                visible: root._crumbs.length < 2
                textFormat: Text.PlainText
                text: root._crumbs.length > 0 ? root._crumbs[0].title : ""
                elide: Text.ElideRight
                // (from the right in a right to left layout)
                horizontalAlignment: Text.AlignLeft
                color: VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: VLCStyle.dp(16, VLCStyle.scale)
                // a line of 100 % centred in the 24 px of the row
                id: titleText
                verticalAlignment: Text.AlignTop
                topPadding: root._baseline(height, font.pixelSize, font.pixelSize, titleMetrics.ascent)
                FontMetrics {
                    id: titleMetrics
                    font: titleText.font
                }
            }

            // Address line of the places in a section: "... > parent > place"
            RowLayout {
                Layout.fillWidth: true
                // never wider than what the buttons leave ("... > Artists >
                // Kevin MacLeod" pushed the menu and the full library button
                // out of the panel, the last one cut at its edge)
                Layout.minimumWidth: 0
                Layout.leftMargin: VLCStyle.dp(10, VLCStyle.scale)
                visible: root._crumbs.length >= 2
                spacing: VLCStyle.dp(6, VLCStyle.scale)
                // cut only when the crumbs do not fit (the clip of the row of
                // 24 would cut the accents of taller scripts, Thai, Hindi)
                clip: implicitWidth > width

                CrumbButton {
                    readonly property var crumbData: root._crumbs.length > 2 ? root._crumbs[root._crumbs.length - 3] : null
                    visible: !!crumbData
                    dimmed: true
                    text: "\u2026"
                    description: crumbData ? crumbData.title : ""
                    onClicked: root.go(crumbData.place)
                }
                CrumbSeparator { visible: root._crumbs.length > 2 }
                CrumbButton {
                    readonly property var crumbData: root._crumbs.length >= 2 ? root._crumbs[root._crumbs.length - 2] : null
                    // Gives way to the current place first (fillWidth: an
                    // item without it keeps its whole width, its minimum
                    // never used: the place was cut instead of elided)
                    Layout.fillWidth: true
                    Layout.minimumWidth: Math.min(implicitWidth, VLCStyle.dp(40, VLCStyle.scale))
                    Layout.maximumWidth: implicitWidth
                    text: crumbData ? crumbData.title : ""
                    description: text
                    onClicked: root.go(crumbData.place)
                }
                CrumbSeparator { }
                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: Math.min(implicitWidth, VLCStyle.dp(80, VLCStyle.scale))
                    Layout.maximumWidth: implicitWidth
                    textFormat: Text.PlainText
                    text: root._crumbs.length > 0 ? root._crumbs[root._crumbs.length - 1].title : ""
                    elide: Text.ElideRight
                    // Dimmed: the parents are the ones to click
                    color: VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#8f8f8f")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: VLCStyle.dp(16, VLCStyle.scale)
                }
                Item { Layout.fillWidth: true }
            }
            PanelButton {
                Layout.leftMargin: VLCStyle.dp(10, VLCStyle.scale)
                iconSource: "qrc:///redesign/icons/more/dim.svg"
                description: qsTr("More")
                // playlists are created in the media library only; the
                // songs of an album, an artist, a genre or a playlist are
                // played together
                // (Figma 848:1996 draws it on every place: the sections add
                // to the library and rescan it)
                visible: ["folder", "home", "videos", "music", "songs", "network", "tv"].includes(root.location.section)
                         || (root._mlAvailable && ["playlists", "playlist", "album", "artist", "genre"]
                                                      .includes(root.location.section))
                onClicked: {
                    switch (root.location.section) {
                    case "folder": folderMenu.toggleFrom(this); break
                    case "playlists": playlistsMenu.toggleFrom(this); break
                    case "home": homeMenu.toggleFrom(this); break
                    case "videos":
                    case "music":
                    case "songs": foldersMenu.toggleFrom(this); break
                    case "network": networkMenu.toggleFrom(this); break
                    case "tv": tvMenu.toggleFrom(this); break
                    default: collectionMenu.toggleFrom(this)
                    }
                }

                // TV: the guide of the TV page, the sources (the dialog of
                // the TV page and Settings, over the player)
                Widgets.RedesignMenu {
                    id: tvMenu
                    Widgets.RedesignMenuItem {
                        text: qsTr("Guide")
                        iconName: "lists"
                        enabled: root._tvHasSources
                        onTriggered: root._openTvGuide("")
                    }
                    Widgets.RedesignMenuItem {
                        text: qsTr("Sources")
                        iconName: "tv"
                        onTriggered: root._openTvSources(root._tvHasSources ? "sources" : "link")
                    }
                }

                Widgets.RedesignMenu {
                    id: homeMenu
                    Widgets.RedesignMenuItem {
                        text: qsTr("Rescan library")
                        iconName: "refresh"
                        enabled: root._mlAvailable
                        onTriggered: MediaLib.reload()
                    }
                }

                Widgets.RedesignMenu {
                    id: foldersMenu
                    Widgets.RedesignMenuItem {
                        text: qsTr("Add folder to library…")
                        iconName: "add"
                        onTriggered: addMediaButton.clicked()
                    }
                    Widgets.RedesignMenuItem {
                        text: qsTr("Rescan library")
                        iconName: "refresh"
                        enabled: root._mlAvailable
                        onTriggered: MediaLib.reload()
                    }
                }

                Widgets.RedesignMenu {
                    id: networkMenu
                    Widgets.RedesignMenuItem {
                        text: qsTr("Add network stream…")
                        iconName: "add"
                        onTriggered: DialogsProvider.openNetDialog()
                    }
                }

                Widgets.RedesignMenu {
                    id: playlistsMenu
                    Widgets.RedesignMenuItem {
                        text: qsTr("Create playlist")
                        iconName: "add"
                        onTriggered: root._createPlaylist()
                    }
                }

                Widgets.RedesignMenu {
                    id: collectionMenu
                    Widgets.RedesignMenuItem {
                        text: qsTr("Play all")
                        iconName: "play"
                        onTriggered: root._playCollection(false)
                    }
                    Widgets.RedesignMenuItem {
                        text: qsTr("Shuffle")
                        iconName: "shuffle"
                        onTriggered: root._playCollection(false, true)
                    }
                    Widgets.RedesignMenuItem {
                        text: qsTr("Add all to queue")
                        iconName: "queue"
                        onTriggered: root._playCollection(true)
                    }
                }

                Widgets.RedesignMenu {
                    id: folderMenu
                    Widgets.RedesignMenuItem {
                        text: qsTr("Play all")
                        iconName: "play"
                        onTriggered: root._playFolder(false)
                    }
                    Widgets.RedesignMenuItem {
                        text: qsTr("Shuffle")
                        iconName: "shuffle"
                        onTriggered: root._playFolder(false, true)
                    }
                    Widgets.RedesignMenuItem {
                        text: qsTr("Add all to queue")
                        iconName: "queue"
                        onTriggered: root._playFolder(true)
                    }
                    Widgets.RedesignMenuItem {
                        text: qsTr("Up one folder")
                        iconName: "folder"
                        enabled: folderModel.parentFolder.toString() !== ""
                        onTriggered: root._openFolder(folderModel.parentFolder)
                    }
                }
            }
            PanelButton {
                Layout.leftMargin: VLCStyle.dp(12, VLCStyle.scale)
                iconSource: "qrc:///redesign/icons/open/dim.svg"
                description: qsTr("Open in the library")
                onClicked: root.openLibraryRequested(root.location.section, null)
            }
        }

        // Count, sorting, search
        RowLayout {
            id: toolRow

            anchors.top: header.bottom
            anchors.topMargin: VLCStyle.dp(20, VLCStyle.scale)
            x: VLCStyle.dp(20, VLCStyle.scale)
            width: parent.width - 2 * x
            height: VLCStyle.dp(24, VLCStyle.scale)
            spacing: 0

            Text {
                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: !searchField.visible
                textFormat: Text.PlainText
                // (Home: no "0 items" over what it shows from the history, Continue Watching and the
                // folders, while the library itself has no media yet)
                text: !root._counted || (root.location.section === "home" && root._count === 0) ? ""
                      : root._tvShown ? qsTr("%1 channel", "%1 channels", root._count).arg(root._count)
                      : qsTr("%1 item", "%1 items", root._count).arg(root._count)
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignLeft
                color: VLCStyle.redesign.color("#6B6B6B", "#6b6b6b")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: VLCStyle.redesign.fontNormal
                // the text box (17 px) centred in the 24 px of the row
                verticalAlignment: Text.AlignTop
                topPadding: (height - VLCStyle.dp(17, VLCStyle.scale)) / 2
                            + (VLCStyle.dp(17, VLCStyle.scale) - 1.2109375 * font.pixelSize) / 2
                            + 0.96875 * font.pixelSize - countMetrics.ascent
                id: countText
                FontMetrics {
                    id: countMetrics
                    font: countText.font
                }
            }
            T.TextField {
                id: searchField

                Layout.fillWidth: true
                Layout.fillHeight: true
                // (the Templates field has no size of its own: it was 0
                // high, what was typed never showed)
                implicitHeight: VLCStyle.dp(24, VLCStyle.scale)
                visible: false
                // (hidden, it would keep the keyboard: Space and the other
                // keys went on being typed into a field nobody sees)
                enabled: visible
                color: VLCStyle.redesign.color(VLCStyle.redesign.textPrimary, "#2e2e2e")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: VLCStyle.redesign.fontNormal
                placeholderText: qsTr("Search")
                // (the placeholder is not its name: a screen reader read an unnamed "edit")
                Accessible.name: placeholderText
                placeholderTextColor: VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e")
                horizontalAlignment: TextInput.AlignLeft
                verticalAlignment: TextInput.AlignVCenter
                selectByMouse: true
                onTextChanged: {
                    // TV: the channels by their name or number
                    if (root._tvShown) {
                        root._searchTv(text)
                        return
                    }
                    const models = root._toolModels.filter(model => model && model.searchPattern !== undefined)
                    for (const model of models)
                        model.searchPattern = text
                    root._searchedModels = text !== "" ? models : []
                }
                Keys.onEscapePressed: { text = ""; visible = false }

                // (the window's shortcuts are off while this is typed in,
                // as with the header's search box; destroyed with the
                // keyboard, it is taken off the list)
                onActiveFocusChanged: MainCtx.holdGlobalShortcuts(searchField, activeFocus)

                // nor a placeholder
                Text {
                    anchors.fill: parent
                    visible: searchField.text.length === 0 && searchField.preeditText.length === 0
                    textFormat: Text.PlainText
                    text: searchField.placeholderText
                    color: searchField.placeholderTextColor
                    font: searchField.font
                    elide: Text.ElideRight
                    horizontalAlignment: Text.AlignLeft
                    verticalAlignment: Text.AlignVCenter
                }
            }
            PanelButton {
                Layout.leftMargin: VLCStyle.dp(12, VLCStyle.scale)
                iconSource: "qrc:///redesign/icons/sort/dim.svg"
                description: qsTr("Sort")
                enabled: root._toolModels.some(model => model && model.sortCriteria !== undefined)
                onClicked: sortMenu.toggleFrom(this)

                // Figma: an order applied, the accent dot at the corner (not
                // for the order of the place: folders list the unwatched
                // media first, the new media of Home the newest first)
                Rectangle {
                    // (at the other corner in a right to left layout)
                    x: LayoutMirroring.enabled ? parent.width - VLCStyle.dp(22, VLCStyle.scale) - width
                                               : VLCStyle.dp(22, VLCStyle.scale)
                    y: -VLCStyle.dp(1, VLCStyle.scale)
                    width: VLCStyle.dp(4, VLCStyle.scale)
                    height: width
                    radius: width / 2
                    color: VLCStyle.redesign.accent
                    visible: {
                        if (root.location.section === "home")
                            return root._homeSorted
                        if (!root._model || !root._model.sortCriteria)
                            return false
                        if (root._model === folderModel)
                            return folderModel.sortCriteria !== "unwatched"
                                   || folderModel.sortOrder !== Qt.AscendingOrder
                        if (root.location.section === "homeall"
                            && ["favorites", "newVideos", "newMusic"].includes(root.location.kind))
                            return root._model.sortCriteria !== "insertion"
                                   || root._model.sortOrder !== Qt.DescendingOrder
                        return true
                    }
                }

                Widgets.RedesignMenu {
                    id: sortMenu
                    Widgets.RedesignMenuItem {
                        text: qsTr("Title A-Z")
                        onTriggered: root._sort("title", Qt.AscendingOrder)
                    }
                    Widgets.RedesignMenuItem {
                        text: qsTr("Title Z-A")
                        onTriggered: root._sort("title", Qt.DescendingOrder)
                    }
                    Widgets.RedesignMenuItem {
                        text: qsTr("Newest First")
                        enabled: root._dateCriteria() !== ""
                        onTriggered: root._sort("date", Qt.DescendingOrder)
                    }
                    Widgets.RedesignMenuItem {
                        text: qsTr("Oldest First")
                        enabled: root._dateCriteria() !== ""
                        onTriggered: root._sort("date", Qt.AscendingOrder)
                    }
                }
            }
            // Figma "View Options": the list here, the grid in the library
            PanelButton {
                Layout.leftMargin: VLCStyle.dp(12, VLCStyle.scale)
                iconSource: "qrc:///redesign/icons/list/dim.svg"
                description: qsTr("View")
                enabled: root._counted
                onClicked: viewMenu.toggleFrom(this)

                // (the options of the library header: the list, the only
                // view here, stays checked: not checkable, a click keeps it)
                Widgets.RedesignMenu {
                    id: viewMenu
                    Widgets.RedesignOptionItem {
                        text: qsTr("Grid View")
                        iconSource: "qrc:///redesign/icons/grid/default.svg"
                        onTriggered: root.openLibraryRequested(root.location.section, null)
                    }
                    Widgets.RedesignOptionItem {
                        text: qsTr("List View")
                        iconSource: "qrc:///redesign/icons/list/default.svg"
                        checked: true
                    }
                }
            }
            PanelButton {
                Layout.leftMargin: VLCStyle.dp(12, VLCStyle.scale)
                iconSource: "qrc:///redesign/icons/search/dim.svg"
                description: qsTr("Search")
                enabled: root._tvShown ? root._tvHasSources
                                       : root._toolModels.some(model => model && model.searchPattern !== undefined)
                onClicked: {
                    searchField.visible = !searchField.visible
                    if (searchField.visible)
                        searchField.forceActiveFocus()
                    else
                        searchField.text = ""
                }
            }
        }

        Rectangle {
            id: separator

            // Frame 54: 17 px under the header, a line of 1 px (#222222
            // drawn #1B1B1B on the panel)
            anchors.top: toolRow.bottom
            anchors.topMargin: VLCStyle.dp(16, VLCStyle.scale)
            x: VLCStyle.dp(20, VLCStyle.scale)
            width: parent.width - 2 * x
            // Figma "Player - Light": two rows, #7D7D7D and #636363
            height: VLCStyle.dp(VLCStyle.palette.isDark ? 1 : 2, VLCStyle.scale)
            color: VLCStyle.palette.isDark ? VLCStyle.redesign.tinted("#1B1B1B") : VLCStyle.redesign.tinted("#636363")
            Rectangle {
                visible: !VLCStyle.palette.isDark
                width: parent.width
                height: VLCStyle.dp(1, VLCStyle.scale)
                color: VLCStyle.redesign.tinted("#7d7d7d")
            }
        }

        // Figma 848:1996 "Home": the sections of the library's Home, a row
        // of 32 for the name and the chevron, 15, three media (rows of 32,
        // 10 apart), 30 to the next one
        ListView {
            id: homeList

            anchors {
                top: separator.bottom
                left: parent.left
                right: parent.right
                bottom: parent.bottom
            }
            topMargin: VLCStyle.dp(20, VLCStyle.scale)
            bottomMargin: VLCStyle.dp(20, VLCStyle.scale)
            leftMargin: VLCStyle.dp(20, VLCStyle.scale)
            rightMargin: VLCStyle.dp(20, VLCStyle.scale)
            spacing: 0
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            visible: root.location.section === "home"
            // (discussion #143) the library pages' scroll bar: at the panel's edge while the list moves or
            // the bar is hovered, then faded out
            T.ScrollBar.vertical: Widgets.ScrollBarExt { }
            model: visible ? root._homeSections : []

            delegate: Column {
                id: homeSection

                required property var modelData
                readonly property var sectionModel: modelData.model
                // (a section without media is left out, as in the library's
                // Home; the folders while searching: they have no search)
                readonly property bool shown: !!sectionModel && sectionModel.count > 0
                                              && (modelData.kind !== "frequentFolders" || searchField.text === "")

                width: homeList.width - homeList.leftMargin - homeList.rightMargin
                height: shown ? implicitHeight : 0
                visible: shown
                spacing: 0

                Item {
                    width: parent.width
                    height: VLCStyle.dp(32, VLCStyle.scale)

                    // Inter 16 #969696
                    Text {
                        id: sectionTitle
                        width: parent.width - chevron.width - VLCStyle.dp(10, VLCStyle.scale)
                        height: parent.height
                        textFormat: Text.PlainText
                        text: homeSection.modelData.title
                        elide: Text.ElideRight
                        horizontalAlignment: Text.AlignLeft
                        color: VLCStyle.redesign.color(VLCStyle.redesign.textSecondary, "#4d4d4d")
                        font.family: VLCStyle.redesign.fontFamily
                        font.pixelSize: VLCStyle.dp(16, VLCStyle.scale)
                        verticalAlignment: Text.AlignTop
                        topPadding: root._baseline(height, font.pixelSize, undefined, sectionMetrics.ascent)
                        FontMetrics {
                            id: sectionMetrics
                            font: sectionTitle.font
                        }
                    }
                    // all of the section, in its own place
                    PanelButton {
                        id: chevron
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        width: VLCStyle.dp(24, VLCStyle.scale)
                        height: VLCStyle.dp(24, VLCStyle.scale)
                        iconSource: "qrc:///redesign/icons/chevron-right/default.svg"
                        mirrorIcon: true
                        description: qsTr("See all")
                        onClicked: root.go({ section: "homeall", kind: homeSection.modelData.kind,
                                             title: homeSection.modelData.title, trail: root._crumbs })
                    }
                }
                Item {
                    width: 1
                    height: VLCStyle.dp(15, VLCStyle.scale)
                }
                Column {
                    width: parent.width
                    spacing: VLCStyle.dp(10, VLCStyle.scale)

                    Repeater {
                        // (three at most: the models' limit)
                        model: homeSection.sectionModel

                        delegate: LibraryRow {
                            id: homeRow

                            required property var model
                            required property int index

                            readonly property bool folder: homeSection.modelData.kind === "frequentFolders"
                            // (a file of a folder says it by its suffix: the library may not know it yet)
                            readonly property bool song: !!model.main_artist || model.isVideo === false
                                                         || model.isAudio === true
                            readonly property bool watched: !folder && !song
                                                            && (Number(model.playcount ?? 0) > 0 || progress > 0)

                            width: parent.width
                            // videos by their file, as the library's Home
                            // names them (Figma 848:1996)
                            label: folder ? (model.name ?? "")
                                          : (model.main_artist ? (model.title ?? "") + " - " + model.main_artist
                                                               : (model.fileName || model.title || model.name || ""))
                            cover: folder ? "" : (model.thumbnail ?? model.cover ?? model.small_cover ?? "")
                            iconSource: folder ? root._icon("folder")
                                               : (song ? "qrc:///redesign/music.svg" : "qrc:///redesign/video.svg")
                            smallIcon: folder
                            progress: folder ? 0 : Math.max(0, Number(model.progress ?? 0))
                            progressShown: !folder && !song && (progress > 0 || watched)
                            // Figma 848:1996: the folders, the media watched
                            // and the songs listened again dimmed
                            dimmed: folder || watched || homeSection.modelData.kind === "listenAgain"

                            onClicked: if (folder) root.showFolder(model.url)
                            onDoubleClicked: if (!folder) MediaLib.addAndPlay([model.id])
                        }
                    }
                }
                Item {
                    width: 1
                    height: VLCStyle.dp(30, VLCStyle.scale)
                }
            }
        }

        ListView {
            id: list

            // Frame 53: padding 20, rows of 32, 10 px apart
            anchors {
                top: separator.bottom
                left: parent.left
                right: parent.right
                bottom: parent.bottom
            }
            topMargin: VLCStyle.dp(20, VLCStyle.scale)
            bottomMargin: VLCStyle.dp(20, VLCStyle.scale)
            leftMargin: VLCStyle.dp(20, VLCStyle.scale)
            rightMargin: VLCStyle.dp(20, VLCStyle.scale)
            spacing: VLCStyle.dp(10, VLCStyle.scale)
            clip: true
            // (discussion #143) as Home's
            T.ScrollBar.vertical: Widgets.ScrollBarExt { }
            boundsBehavior: Flickable.StopAtBounds
            visible: root.location.section !== "home" && !root._tvShown
            model: root._model

            header: Loader {
                width: list.width - list.leftMargin - list.rightMargin
                active: root._addShown
                // a row of 32 and the gap of the list
                height: active ? VLCStyle.dp(42, VLCStyle.scale) : 0
                sourceComponent: Item {
                    LibraryRow {
                        width: parent.width
                        // the icon of the design at 32 px (Figma "Player" 187:328)
                        iconSource: "qrc:///redesign/player/library-add.svg"
                        label: root.location.section === "playlists" ? qsTr("Create playlist") : qsTr("Add")
                        dimmed: true
                        onClicked: {
                            if (root.location.section === "playlists")
                                root._createPlaylist()
                            else
                                addMediaButton.clicked()
                        }
                    }
                }
            }

            delegate: LibraryRow {
                id: row

                required property var model
                required property int index

                readonly property string place: root.location.section
                // Figma 848:1996 "Network": the sources begin with "Add a
                // service", the design's "Add Network Stream"
                readonly property bool addRow: place === "network"
                                               && model.type === Network.NetworkSourcesModel.TYPE_DUMMY
                // Rows that open a place (on a click; media play on a
                // double click)
                readonly property bool container: {
                    switch (place) {
                    case "folder":
                        return !!model.isFolder
                    case "service":
                    case "netfolder":
                        return root._isNetworkContainer(model.type)
                    case "homeall":
                        return root.location.kind === "frequentFolders"
                    case "videos":
                    case "songs":
                    case "folders":
                    case "music":
                    case "albums":
                    case "artists":
                    case "genres":
                    case "playlists":
                        return true
                    case "network":
                        return !addRow
                    default:
                        return false
                    }
                }
                readonly property bool media: !container && !addRow
                // (not a song: one is played again, Figma 4778:25123 shows
                // its songs of Listen Again as the others)
                // (a file of a folder says it by its suffix: the library may not know it yet)
                readonly property bool song: !!model.main_artist || model.isVideo === false
                                             || model.isAudio === true
                readonly property bool watched: media && !song
                                                && (Number(model.playcount ?? 0) > 0 || progress > 0)

                // Figma "playlist" / "media": 337 x 32, an icon of 32, 10 px
                width: list.width - list.leftMargin - list.rightMargin
                // Songs read "title - artist" as in the design
                label: {
                    if (addRow)
                        return qsTr("Add Network Stream")
                    switch (place) {
                    case "folder":
                        // a song of a folder the library knows, as well
                        // (Figma 4778:25123); the videos keep their file name
                        return model.title && model.main_artist ? model.title + " - " + model.main_artist
                                                                : (model.name ?? "")
                    case "videos":
                    case "songs":
                    case "folders":
                        return root._nameOf(model.url)
                    case "network":
                        return model.long_name ?? model.name ?? ""
                    default: {
                        // (videos by their file, as Home names them)
                        const name = model.name ?? (model.main_artist ? model.title
                                                                      : (model.fileName || model.title)) ?? ""
                        return model.main_artist ? name + " - " + model.main_artist : name
                    }
                    }
                }
                // Videos of a folder show a frame, decoded on demand, songs
                // the artwork of the library
                cover: {
                    switch (place) {
                    case "folder":
                        if (model.isFolder)
                            return ""
                        // (the MRL of the library: the url as text decodes
                        // some characters)
                        if (root._isVideoFile(model.url))
                            return VLCThumbnail.uri(String(model.mrl), 0.1)
                        return VLCThumbnail.artwork(String(model.mrl))
                    case "service":
                    case "netfolder": {
                        // the artwork of a feed or a station (not the icons
                        // of the sources)
                        const artwork = String(model.artwork ?? "")
                        return /^qrc:/.test(artwork) ? "" : VLCAccessImage.uri(artwork)
                    }
                    // the icons of the design (Figma "playlist", "folder")
                    case "videos":
                    case "songs":
                    case "folders":
                    case "music":
                    case "network":
                    case "genres":
                    case "playlists":
                        return ""
                    default:
                        return model.thumbnail ?? model.cover ?? model.small_cover ?? ""
                    }
                }
                // Until the cover is ready, or without one: the icons of the
                // design (24, Figma 848:1996), the placeholders drawn at 32
                iconSource: {
                    if (addRow)
                        return "qrc:///redesign/player/library-add.svg"
                    switch (place) {
                    case "videos":
                    case "songs":
                    case "folders":
                        return root._icon("folder")
                    case "music":
                        return root._icon(model.icon)
                    case "albums":
                        return root._icon("album")
                    case "artists":
                        return root._icon("artist")
                    case "genres":
                        return root._icon("genre")
                    case "network":
                        return root._icon("streaming")
                    case "service":
                    case "netfolder":
                        return root._icon(container ? "folder" : "streaming")
                    case "playlists":
                        return "qrc:///redesign/player/library-playlist.svg"
                    default:
                        if (container)
                            return root._icon("folder")
                        return song ? "qrc:///redesign/music.svg" : "qrc:///redesign/video.svg"
                    }
                }
                smallIcon: String(iconSource).indexOf("/redesign/icons/") >= 0
                // Media of the library (Figma "media"): an accent line under
                // the thumbnail, the title dimmed once watched to the end
                progress: Math.max(0, Number(model.progress ?? 0))
                progressShown: media && !song && (progress > 0 || watched)
                // Figma 848:1996: the rows leading to a place (folders,
                // sections, sources) dimmed as the Add rows; the playlists
                // (Figma "Player": #969696) and the albums, artists and
                // genres as the media
                // (the media playing is not marked: Figma 4778:25123,
                // 970:3308)
                dimmed: addRow || watched
                        || (container && !["playlists", "albums", "artists", "genres"].includes(place))

                // Places open on a click, media play on a double click
                onClicked: if (container || addRow) root._activate(row.model, row.index)
                onDoubleClicked: if (media) root._activate(row.model, row.index)
            }

            Text {
                anchors.centerIn: parent
                width: parent.width - VLCStyle.dp(40, VLCStyle.scale)
                // (not while the model loads; the sources have their Add)
                visible: !root._model ? root.location.section !== "home"
                                      : (list.count === 0 && !(root._model.loading ?? false)
                                         && root.location.section !== "network")
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                text: !root._model ? qsTr("The media library is not available.")
                                   : qsTr("Nothing here yet.")
                color: VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: VLCStyle.redesign.fontNormal
            }
        }

        // Home: empty, or without the media library
        Text {
            anchors.centerIn: homeList
            width: homeList.width - VLCStyle.dp(40, VLCStyle.scale)
            // (only when no section shows anything: an empty library can still show the history,
            // Continue Watching and the folders, under "Nothing here yet.")
            visible: homeList.visible && (!mlModels.item || (!mlModels.item.allMedia.loading
                                                             && !root._homeSections.some(
                                                                 s => !!s.model && s.model.count > 0)))
            horizontalAlignment: Text.AlignHCenter
            wrapMode: Text.WordWrap
            text: !root._mlAvailable ? qsTr("The media library is not available.")
                                     : qsTr("Nothing here yet.")
            color: VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e")
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: VLCStyle.redesign.fontNormal
        }

        // TV (not in Figma 848:1996: Live TV came later): the groups of the
        // TV page as chips, then the channels as the list over the video
        // shows them (number, logo, name, what is on and its progress), the
        // one playing in the accent. A click or Enter tunes the player to a
        // channel; a right-click, the menu of the TV page's channels.
        Item {
            id: tvPlace

            anchors {
                top: separator.bottom
                left: parent.left
                right: parent.right
                bottom: parent.bottom
            }
            visible: root._tvShown

            Network.TvGroupChips {
                id: tvChips
                x: VLCStyle.dp(20, VLCStyle.scale)
                y: VLCStyle.dp(20, VLCStyle.scale)
                width: parent.width - 2 * x
                height: VLCStyle.dp(30, VLCStyle.scale)
                visible: root._tvHasSources
                channels: Iptv.playerModel
            }

            ListView {
                id: tvList

                anchors {
                    top: tvChips.bottom
                    left: parent.left
                    right: parent.right
                    bottom: parent.bottom
                    topMargin: VLCStyle.dp(12, VLCStyle.scale)
                    leftMargin: VLCStyle.dp(8, VLCStyle.scale)
                    rightMargin: VLCStyle.dp(8, VLCStyle.scale)
                }
                visible: root._tvHasSources
                // (the list over the video's: the channel up and down go
                // through the group chosen here; none while closed)
                model: root._tvShown && root.visible && root._tvAvailable ? Iptv.playerModel : null
                clip: true
                bottomMargin: VLCStyle.dp(20, VLCStyle.scale)
                reuseItems: true
                boundsBehavior: Flickable.StopAtBounds
                keyNavigationEnabled: true
                highlightMoveDuration: 0
                T.ScrollBar.vertical: Widgets.ScrollBarExt { }

                delegate: Network.TvChannelRow {
                    width: ListView.view.width
                    compact: true
                    focus: ListView.isCurrentItem
                    // (Enter, the keyboard on the row: it stays there)
                    onPlay: root._tune(model, visualFocus)
                    onMenu: (point) => channelMenu.popup([index], point)
                    // (the row Tab reached: Up and Down go on from it)
                    onActiveFocusChanged: if (activeFocus) ListView.view.currentIndex = index
                }

                // Up and Down through the channels, Left and Right the group
                // before and after (as the list over the video)
                Keys.onUpPressed: root._tvStep(-1)
                Keys.onDownPressed: root._tvStep(1)
                Keys.onLeftPressed: root._tvSwitchGroup(LayoutMirroring.enabled ? 1 : -1)
                Keys.onRightPressed: root._tvSwitchGroup(LayoutMirroring.enabled ? -1 : 1)

                Text {
                    anchors.centerIn: parent
                    width: parent.width - VLCStyle.dp(40, VLCStyle.scale)
                    visible: tvList.count === 0
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    // (the words of the TV page)
                    textFormat: Text.PlainText
                    text: Iptv.playerModel.search !== "" ? qsTr("No channel matches the search")
                          : Iptv.playerModel.group === "favorites" ? qsTr("No favorite channel yet: right-click a channel to add it")
                          : Iptv.playerModel.group === "recent" ? qsTr("No channel watched yet")
                          : (Iptv.busy || !Iptv.channelsLoaded) ? qsTr("Loading the channels…")
                          : qsTr("No channels")
                    color: VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: VLCStyle.redesign.fontNormal
                }
            }

            // No source yet: what Live TV is and the ways to add one, as the
            // TV page says it (its dialog opens over the player)
            Column {
                anchors.centerIn: parent
                width: parent.width - VLCStyle.dp(40, VLCStyle.scale)
                visible: !root._tvHasSources
                spacing: VLCStyle.dp(16, VLCStyle.scale)

                Image {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: VLCStyle.dp(48, VLCStyle.scale)
                    height: width
                    sourceSize: Qt.size(width, height)
                    source: SVGColorImage.colorize("qrc:///redesign/duo/tv.svg")
                                         .color1(VLCStyle.redesign.color("#8F8F8F"))
                                         .color2(VLCStyle.redesign.accent).uri()
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: qsTr("Watch TV in VLC")
                    color: VLCStyle.redesign.color("#C6C6C6", "#2e2e2e")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: VLCStyle.dp(18, VLCStyle.scale)
                    font.weight: Font.Medium
                }
                Text {
                    width: parent.width
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                    text: qsTr("Add the playlist link of your TV provider (M3U) or its Xtream Codes login, or a free channel list of the catalog. Its programme guide comes with it.")
                    color: VLCStyle.redesign.color("#6B6B6B")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: VLCStyle.redesign.fontNormal
                    lineHeight: 1.3
                }
                // side by side, one under the other when they do not fit
                Grid {
                    anchors.horizontalCenter: parent.horizontalCenter
                    columns: addLinkButton.implicitWidth + catalogButton.implicitWidth + spacing <= parent.width ? 2 : 1
                    spacing: VLCStyle.dp(12, VLCStyle.scale)
                    horizontalItemAlignment: Grid.AlignHCenter

                    Widgets.RedesignButton {
                        id: addLinkButton
                        text: qsTr("Add a Link")
                        accent: true
                        onClicked: root._openTvSources("link")
                    }
                    Widgets.RedesignButton {
                        id: catalogButton
                        text: qsTr("Browse the Catalog")
                        onClicked: root._openTvSources("catalog")
                    }
                }
            }
        }
    }

    // The menu of a channel (the TV page's)
    Network.TvChannelMenu {
        id: channelMenu
        parentItem: root
        channels: Iptv.playerModel
        onGuideRequested: (key) => root._openTvGuide(key)
        onProgrammeRequested: (channel, programme) => root._tvDialog("TvProgrammeDialog")?.show(channel, programme)
    }

    // the add-on switched off: TV is gone from the column and the history
    Connections {
        target: Iptv
        function onEnabledChanged() {
            if (root._tvAvailable)
                return
            root._back = root._back.filter(place => place.section !== "tv")
            root._forward = root._forward.filter(place => place.section !== "tv")
            if (root._tvShown)
                root.location = { section: "home" }
        }
        // a channel switched to (here, by its keys, a number typed, the list
        // over the video) or the channels loaded: in view
        function onChannelSwitched() { Qt.callLater(root._followTvChannel) }
        function onChannelsChanged() { Qt.callLater(root._followTvChannel) }
    }

    // Opened while a channel plays: on TV, at the channel
    function _openedWhileTv() {
        if (!_tvAvailable || !Iptv.playing)
            return
        if (_tvShown)
            Qt.callLater(_showTvChannel)
        else
            go({ section: "tv" })
    }

    // The group of the TV list was chosen (a chip, Left and Right, the list
    // over the video), All too: TV opens on it while it has the channel
    // playing. The groups set here are not choices (_tvAutoGroup).
    property bool _tvAllChosen: false
    property bool _tvAutoGroup: false
    Connections {
        target: Iptv.playerModel
        function onFilterChanged() {
            if (!root._tvAutoGroup)
                root._tvAllChosen = Iptv.playerModel.group === ""
        }
    }

    // TV shown: the channel playing in the group chosen (here, in the list
    // over the video: its channel up and down go through it), else in the
    // group of the TV page it was likely picked in, else in its own group,
    // highlighted and in view; the channel watched last in view otherwise.
    // Recently Watched in the order of now.
    function _showTvChannel() {
        if (!_tvShown || !_tvAvailable || !visible)
            return
        const model = Iptv.playerModel
        const key = Iptv.currentChannel.key ?? ""
        _tvAutoGroup = true
        if (model.group === "recent")
            model.refilter()
        if (Iptv.playing && key !== ""
                && ((model.group === "" && !_tvAllChosen) || model.indexOfKey(key) < 0)) {
            let chosen = ""
            for (const group of [Iptv.channelModel.group, Iptv.currentChannel.group ?? ""]) {
                if (group === "")
                    continue
                model.group = group
                if (model.indexOfKey(key) >= 0) {
                    chosen = group
                    break
                }
            }
            model.group = chosen
        }
        _tvAutoGroup = false
        const i = model.indexOfKey(key)
        if (i >= 0) {
            tvList.currentIndex = i
            tvList.positionViewAtIndex(i, ListView.Center)
        } else {
            tvList.positionViewAtBeginning()
        }
        tvChips.showCurrent()
    }

    // The channel switched to, in view when the group shown has it (the
    // keyboard's focus kept on its row)
    function _followTvChannel() {
        if (!_tvShown || !visible)
            return
        const key = Iptv.currentChannel.key ?? ""
        const keyboard = _tvKeyboardKey !== "" && _tvKeyboardKey === key
        _tvKeyboardKey = ""
        const i = Iptv.playerModel.indexOfKey(key)
        if (i < 0)
            return
        if (keyboard || (tvList.currentItem && tvList.currentItem.visualFocus)) {
            _tvFocusRow(i)
        } else {
            tvList.currentIndex = i
            tvList.positionViewAtIndex(i, ListView.Contain)
        }
    }

    // A channel tuned to in the player, as the TV page does (the one watched
    // live is left as it is: a click on it would start it again). Tuned by
    // the keyboard (Enter on a row with its focus frame), the row keeps the
    // keyboard once the channel switched; a click forces no frame.
    property string _tvKeyboardKey: ""
    function _tune(channel, byKeyboard) {
        if (channel.current && Iptv.playing && !((Iptv.catchupProgramme.start ?? 0) > 0))
            return
        _tvKeyboardKey = byKeyboard ? channel.key : ""
        Iptv.play(channel.key)
    }

    // The keys of the list (it has them while a row has the keyboard's
    // focus: the player's hotkeys take them otherwise, so the row keeps it;
    // given before the row is made current, which focuses it for no key)
    function _tvFocusRow(i) {
        tvList.positionViewAtIndex(i, ListView.Contain)
        const row = tvList.itemAtIndex(i)
        if (row)
            row.forceActiveFocus(Qt.TabFocusReason)
        tvList.currentIndex = i
    }
    function _tvStep(step) {
        if (tvList.count > 0)
            _tvFocusRow(Math.max(0, Math.min(tvList.count - 1, tvList.currentIndex + step)))
    }
    function _tvSwitchGroup(step) {
        const names = tvChips.groups.map(g => g.name)
        const i = Math.max(0, names.indexOf(Iptv.playerModel.group))
        Iptv.playerModel.group = names[(i + step + names.length) % names.length]
        if (tvList.count > 0)
            _tvFocusRow(Math.max(0, Iptv.playerModel.currentIndex))
    }

    // TV searched: among all the channels (a number typed is found whatever
    // the group shown), the group back when the search is cleared (All when
    // it does not have the channel playing then)
    property var _tvGroupBeforeSearch: null
    function _searchTv(text) {
        const model = Iptv.playerModel
        _tvAutoGroup = true
        if (text !== "" && _tvGroupBeforeSearch === null) {
            _tvGroupBeforeSearch = model.group
            model.group = ""
        }
        model.search = text
        if (text === "" && _tvGroupBeforeSearch !== null) {
            // (unless another group was chosen while searching)
            if (model.group === "") {
                model.group = _tvGroupBeforeSearch
                if (Iptv.playing && model.indexOfKey(Iptv.currentChannel.key ?? "") < 0)
                    model.group = ""
            }
            _tvGroupBeforeSearch = null
            Qt.callLater(_followTvChannel)
        }
        _tvAutoGroup = false
    }

    // The guide of the TV page, at a channel ("": as it was left)
    function _openTvGuide(key) {
        MainCtx.setSettingValue("iptv/view", "guide")
        openLibraryRequested("tv", key !== "" ? { guideChannel: key } : null)
    }

    // The dialogs of Live TV (the sources of the TV page and Settings, the
    // card of a programme), over the player: made when first opened
    property var _tvDialogs: ({})
    function _tvDialog(name) {
        if (!_tvDialogs[name]) {
            const component = Qt.createComponent("qrc:///qt/qml/VLC/Network/" + name + ".qml")
            if (component.status !== Component.Ready) {
                console.warn(component.errorString())
                return null
            }
            _tvDialogs[name] = component.createObject(root)
        }
        return _tvDialogs[name]
    }
    function _openTvSources(page) {
        _tvDialog("TvSourceDialog")?.openAt(page)
    }

    PlaylistCreateDialog {
        id: playlistCreate
        playlistModel: playlistListModel
    }

    // The model of the playlists needs the media library (it asserts it)
    function _createPlaylist() {
        if (root._mlAvailable)
            playlistCreate.open()
    }

    // The criteria of the place's model to sort by date ("" when it has
    // none: artists, genres, the network's sources)
    function _dateCriteria() {
        switch (location.section) {
        case "folder": return "date"
        case "albums": return "release_year"
        case "artists":
        case "genres":
        case "network":
        case "service": return ""
        case "netfolder": return "fileModified"
        default: return "insertion"
        }
    }
    function _sort(kind, order) {
        let criteria
        switch (location.section) {
        case "folder":
        case "artists":
        case "genres":
        case "network":
        case "service":
        case "netfolder":
            criteria = kind === "title" ? "name" : _dateCriteria()
            break
        default:
            criteria = kind === "title" ? "title" : _dateCriteria()
        }
        if (criteria === "")
            return
        for (const model of _toolModels) {
            if (!model || model.sortCriteria === undefined)
                continue
            model.sortCriteria = criteria
            model.sortOrder = order
        }
        if (location.section === "home")
            _homeSorted = true
    }

    function _playFolder(enqueue, shuffled) {
        const urls = []
        for (let i = 0; i < folderModel.count; ++i) {
            const index = folderModel.index(i, 0)
            if (!folderModel.data(index, LocalFolderModel.IsFolderRole))
                urls.push(folderModel.data(index, LocalFolderModel.UrlRole))
        }
        // (Shuffle: the files in a random order, discussion #130)
        for (let i = shuffled ? urls.length - 1 : 0; i > 0; --i) {
            const j = Math.floor(Math.random() * (i + 1))
            const t = urls[i]; urls[i] = urls[j]; urls[j] = t
        }
        if (urls.length > 0)
            MainPlaylistController.append(urls, !enqueue)
    }
    // The songs of the album, the artist, the genre or the playlist shown
    function _playCollection(enqueue, shuffled) {
        const id = location.section === "playlist" ? location.playlistId : location.parentId
        if (!root._mlAvailable || id === undefined)
            return
        if (enqueue)
            MediaLib.addToPlaylist([id])
        else if (shuffled)
            MediaLib.addAndPlayShuffled([id])
        else
            MediaLib.addAndPlay([id])
    }

    // Row of the lists (Figma "media", "playlist", "folder": 32 high, the
    // image or the icon in a box of 32, 10, the name in Inter 14)
    component LibraryRow: T.ItemDelegate {
        id: libraryRow

        // the name, the image of the media (a frame, a cover) and the icon
        // drawn without one
        property string label
        property string cover
        property string iconSource
        // an icon of the design at 24, centred in the box (folders,
        // sections, sources), not a placeholder drawn at 32
        property bool smallIcon: false
        // Media of the library (Figma "media"): an accent line under the
        // thumbnail, its progress (all of it once watched)
        property real progress: 0
        property bool progressShown: false
        // #6B6B6B (Figma 848:1996), #969696 otherwise
        property bool dimmed: false

        height: VLCStyle.dp(32, VLCStyle.scale)
        leftPadding: 0
        rightPadding: 0
        spacing: VLCStyle.dp(10, VLCStyle.scale)
        Accessible.name: label

        background: Rectangle {
            radius: VLCStyle.redesign.controlRadius
            color: libraryRow.hovered ? VLCStyle.redesign.color(VLCStyle.redesign.controlHoverBackground, "#9c9c9b")
                                      : "transparent"
        }

        contentItem: RowLayout {
            spacing: libraryRow.spacing

            Item {
                Layout.preferredWidth: VLCStyle.dp(32, VLCStyle.scale)
                Layout.preferredHeight: VLCStyle.dp(32, VLCStyle.scale)

                Impl.ColorImage {
                    anchors.centerIn: parent
                    width: libraryRow.smallIcon ? VLCStyle.redesign.iconSize : parent.width
                    height: width
                    // Until the cover is ready, or without one
                    visible: libraryRow.cover === "" || coverImage.status !== Image.Ready
                    source: libraryRow.iconSource
                    sourceSize: Qt.size(width, height)
                    smooth: !VLCStyle.redesign.svgExact(width, height, Screen.devicePixelRatio)
                    fillMode: Image.Pad
                    // Figma "Player - Light": the icons #2E2E2E
                    color: libraryRow.smallIcon && !VLCStyle.palette.isDark ? VLCStyle.redesign.tinted("#2e2e2e") : "transparent"
                }
                Image {
                    id: coverImage

                    anchors.fill: parent
                    visible: status === Image.Ready
                    source: libraryRow.cover
                    fillMode: Image.PreserveAspectCrop
                    sourceSize: Qt.size(width * 2, height * 2)
                    asynchronous: true
                }
                // the time watched, from the left in right to left
                // languages too (as the seek bar)
                Rectangle {
                    LayoutMirroring.enabled: false
                    anchors.left: parent.left
                    anchors.bottom: parent.bottom
                    visible: libraryRow.progressShown
                    width: parent.width * (libraryRow.progress > 0 ? Math.min(1, libraryRow.progress) : 1)
                    height: VLCStyle.dp(2, VLCStyle.scale)
                    color: VLCStyle.redesign.accent
                }
            }

            Text {
                id: rowText

                Layout.fillWidth: true
                Layout.fillHeight: true
                // the text box (17 px) centred in the row, 0.3 px higher
                // (where Figma 187:328 draws the rows)
                verticalAlignment: Text.AlignTop
                topPadding: {
                    const line = Math.round(1.2109375 * font.pixelSize)
                    return Math.round((height - line) / 2) + (line - 1.2109375 * font.pixelSize) / 2
                           + 0.96875 * font.pixelSize - rowMetrics.ascent - 0.3 * VLCStyle.scale
                }
                FontMetrics {
                    id: rowMetrics
                    font: rowText.font
                }
                textFormat: Text.PlainText
                text: libraryRow.label
                elide: Text.ElideMiddle
                // (#342) a name cut short shows in full under the mouse
                T.ToolTip.delay: VLCStyle.delayToolTipAppear
                T.ToolTip.text: libraryRow.label
                T.ToolTip.visible: libraryRow.hovered && truncated
                horizontalAlignment: Text.AlignLeft
                // Figma "Player - Light" (2425:13624): #8F8F8F, the watched
                // ones #6B6B6B; dark: #969696
                color: libraryRow.dimmed ? VLCStyle.redesign.color("#6B6B6B", "#6b6b6b")
                                         : VLCStyle.redesign.color(VLCStyle.redesign.textSecondary, "#8f8f8f")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: VLCStyle.redesign.fontNormal
            }
        }
    }

    // Icon button of the section column
    component SectionButton: Widgets.IconToolButton {
        id: sectionButton

        property string iconName
        property string iconState: "default"

        // Drawn from an image, the text only names the button
        text: description
        anchors.horizontalCenter: parent?.horizontalCenter
        // Figma "Icon Wrapper": 30 x 32, radius 4
        width: VLCStyle.dp(30, VLCStyle.scale)
        height: VLCStyle.dp(32, VLCStyle.scale)
        radius: VLCStyle.dp(4, VLCStyle.scale)
        backgroundColor: VLCStyle.redesign.color(hovered || down ? VLCStyle.redesign.controlHoverBackground
                                                                 : "transparent", "#9c9c9b")
        contentItem: Impl.ColorImage {
            source: "qrc:///redesign/icons/" + sectionButton.iconName + "/" + sectionButton.iconState + ".svg"
            sourceSize: Qt.size(VLCStyle.redesign.iconSize, VLCStyle.redesign.iconSize)
            fillMode: Image.Pad
            // the filled icon of the section shown, drawn in the accent
            color: sectionButton.iconState === "active" ? VLCStyle.redesign.accentTint : "transparent"
        }
    }

    // Icon button of the panel header and tool row
    component CrumbSeparator: Text {
        // Figma (as the library header): "\u25B6", Inter 8, #404040, a box of 8
        // ("\u25C0" in a right to left address)
        text: LayoutMirroring.enabled ? "\u25C0" : "\u25B6"
        Layout.preferredWidth: VLCStyle.dp(8, VLCStyle.scale)
        Layout.fillHeight: true
        horizontalAlignment: Text.AlignLeft
        verticalAlignment: Text.AlignVCenter
        // (Figma "Player - Light" as dark)
        color: VLCStyle.redesign.tinted("#404040")
        font.family: VLCStyle.redesign.fontFamily
        font.pixelSize: VLCStyle.dp(8, VLCStyle.scale)
    }

    component CrumbButton: T.AbstractButton {
        id: crumb

        property string description
        // the "..." of the parents above (Figma "Player - Light": #8F8F8F)
        property bool dimmed: false

        implicitWidth: implicitContentWidth
        implicitHeight: implicitContentHeight
        Accessible.name: description

        contentItem: Text {
            textFormat: Text.PlainText
            text: crumb.text
            elide: Text.ElideMiddle
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: VLCStyle.dp(16, VLCStyle.scale)
            font.underline: crumb.hovered
            // Figma: the parents as the folder, #8F8F8F
            color: (crumb.dimmed && !VLCStyle.palette.isDark) ? VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#8f8f8f")
                                                              : VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e")
        }
    }

    component PanelButton: Widgets.IconToolButton {
        id: panelButton

        property string iconSource
        // an arrow of the reading direction (back, forward, see all): it
        // points the other way in a right to left layout
        property bool mirrorIcon: false

        // Drawn from an image, the text only names the button
        text: description
        // the icons of the design, 24 x 24
        Layout.preferredWidth: VLCStyle.dp(24, VLCStyle.scale)
        Layout.preferredHeight: VLCStyle.dp(24, VLCStyle.scale)
        radius: VLCStyle.dp(4, VLCStyle.scale)
        backgroundColor: VLCStyle.redesign.color(hovered || down ? VLCStyle.redesign.controlHoverBackground
                                                                 : "transparent", "#9c9c9b")
        contentItem: Image {
            // the arrows (SVG, #8F8F8F): Figma "Player - Light" #2E2E2E
            source: (!VLCStyle.palette.isDark && panelButton.iconSource.endsWith(".svg"))
                    ? SVGColorImage.colorize(panelButton.iconSource)
                                   .any({ "#8F8F8F": VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e") }).uri()
                    : panelButton.iconSource
            sourceSize: Qt.size(VLCStyle.redesign.iconSize, VLCStyle.redesign.iconSize)
            fillMode: Image.Pad
            opacity: panelButton.enabled ? 1 : 0.35
            mirror: panelButton.mirrorIcon && panelButton.mirrored
        }
    }
}
