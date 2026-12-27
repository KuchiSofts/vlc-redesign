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

import VLC.Style
import VLC.MainInterface
import VLC.Widgets as Widgets
import VLC.Playlist
import VLC.Player

import VLC.Util
import VLC.Dialogs

FocusScope {
    id: g_mainDisplay

    Accessible.role: Accessible.Pane
    Accessible.name: qsTr("Main display")
    AccessibleCompat.id: "mainDisplay"

    // Properties

    property bool hasMiniPlayer: miniPlayer.visible

    // NOTE: The main view must be above the indexing bar and the mini player.
    property real displayMargin: (miniPlayer.visible ? height - miniPlayer.y : 0) +
                                 (loaderUpdatePane.active ? loaderUpdatePane.height : 0)

    //MainDisplay behave as a PageLoader
    property alias pagePrefix: stackView.pagePrefix

    readonly property int positionSliderY: {
        var size = miniPlayer.y + miniPlayer.sliderY

        if (MainCtx.pinVideoControls)
            return size - VLCStyle.margin_xxxsmall
        else
            return size
    }

    property bool _showMiniPlayer: false

    // Audio (or a video outside the window) plays in the card of the design
    // too, with its cover
    readonly property bool _showAudioMiniPlayer: MainCtx.canShowVideoPIP && Player.isStarted
                                                 && !(Player.hasVideoOutput && MainCtx.hasEmbededVideo)

    readonly property bool _showPipPlayer: MainCtx.canShowVideoPIP
                                           && ((_showMiniPlayer && MainCtx.hasEmbededVideo) || _showAudioMiniPlayer)
    property Item _pipPlayer: null

    property bool _showCSD: MainCtx.clientSideDecoration
        && !(MainCtx.intfMainWindow.visibility === Window.FullScreen)

    // The pages left with "Previous", for "Next" (the arrows of the library
    // header, the mouse buttons): History keeps the pages before only. Any
    // other navigation drops them.
    property var _historyForward: []
    property bool _historyMoving: false
    readonly property bool historyForwardEmpty: _historyForward.length === 0

    // A small window: the panel that lies open over the dimmed page (the
    // queue, or the wide sidebar). Esc closes it, and the keyboard of the
    // page goes to it: the keys stayed with the dimmed page, so Esc went
    // back in that page and the queue stayed open over another one.
    readonly property Item panelOverPage: !VLCStyle.isScreenSmall ? null
                                        : playlistLoader.shown ? playlistLoader.item
                                        : (sidebar.visible && sidebar.state === "expanded") ? sidebar
                                        : null
    // the panel that was given the keyboard of the page
    property Item _keyboardTaker: null
    // (once the change has settled: a window made small closes its wide
    // sidebar in the same step, and that one must not take the keyboard)
    onPanelOverPageChanged: Qt.callLater(g_mainDisplay._movePanelKeyboard)

    // From the page only: a dialog, the time field of the play bar or the
    // button that opened the panel keeps the keyboard (Esc closes the panel
    // from there too). The sidebar that took it gives it back to the page
    // when it closes; the queue does so itself.
    function _movePanelKeyboard() {
        if (!g_mainDisplay)
            return
        if (panelOverPage) {
            if (stackView.activeFocus) {
                _keyboardTaker = panelOverPage
                panelOverPage.forceActiveFocus(Qt.OtherFocusReason)
            }
        } else {
            if (_keyboardTaker === sidebar && sidebar.activeFocus && sidebar.state !== "expanded")
                stackView.forceActiveFocus(Qt.OtherFocusReason)
            _keyboardTaker = null
        }
    }

    // functions

    function historyBack(focusReason) {
        if (History.previousEmpty)
            return
        // (copies, taken before History goes back: what is read from
        // History here stays tied to it. The path read later was that of
        // the page gone back to, and an id among the properties went with
        // the map of the page left: "Next" opened the wrong page)
        const current = { path: [...History.viewPath], properties: History.viewPropValues() }
        _historyMoving = true
        History.previous(focusReason ?? Qt.OtherFocusReason)
        _historyMoving = false
        _historyForward = _historyForward.concat([current])
    }

    function historyForward(focusReason) {
        if (_historyForward.length === 0)
            return
        const next = _historyForward[_historyForward.length - 1]
        _historyForward = _historyForward.slice(0, -1)
        _historyMoving = true
        History.push(next.path, next.properties, focusReason ?? Qt.OtherFocusReason)
        _historyMoving = false
    }

    Connections {
        target: History
        function onNavigate() {
            if (!g_mainDisplay._historyMoving)
                g_mainDisplay._historyForward = []
        }
    }

    //MainDisplay behave as a PageLoader
    function loadView(path, properties, focusReason) {
        const found = stackView.loadView(path, properties, focusReason)
        if (!found)
            return false

        if (Player.hasVideoOutput && MainCtx.hasEmbededVideo)
            _showMiniPlayer = true
        return true
    }

    // VLC opened again after its update: the page it was closed on, over the
    // start page just loaded (the session of RedesignUpdater). Nothing when
    // there is none or when it is the start page; the start page again when
    // the page does not open any more
    property bool _sessionPageOpening: false
    property var _startProps: ({})
    function _openSessionPage() {
        const page = RedesignUpdater.takeSessionPage()
        if (!page.path || page.path.length === 0)
            return
        const properties = page.properties ?? {}
        // (a pinned folder or playlist as the start page: every folder has
        // its path, so the folder or the playlist is compared too. A folder
        // by its place, as the sidebar does; never the title: a playlist
        // can be renamed)
        const same = (key, text) => !(key in _startProps) || !(key in properties)
                                    || text(properties[key]) === text(_startProps[key])
        const place = (link) => Helpers.localPathFromUrl(String(link)).replace(/[\/\\]+$/, "")
        if (page.path.join("/") === History.viewPath.join("/")
            && same("folderUrl", place) && same("parentId", String)) {
            // (the start page itself: never a second entry of it; its place
            // in the page, when it had one, goes into the entry there)
            const keys = Object.keys(properties)
            if (keys.length === 0)
                return
            try {
                for (const key of keys)
                    History.viewProp[key] = properties[key]
                loadCurrentHistoryView(Qt.OtherFocusReason)
            } catch (e) {
                console.warn("the place in the page VLC was closed on is not put back:", e)
                // (out of the entry again: the page would be loaded with them
                // at every return to it)
                for (const key of keys)
                    History.viewProp[key] = undefined
                // (the pin's own folder or playlist stays)
                for (const key in _startProps)
                    History.viewProp[key] = _startProps[key]
            }
            return
        }
        let found = false
        _sessionPageOpening = true
        try {
            History.push(page.path, properties)
            found = loadView(History.viewPath, History.viewProp, Qt.OtherFocusReason)
            if (found)
                contextSaver.restore(History.viewPath)
        } catch (e) {
            // (a property that no longer fits the page, in a newer version)
            console.warn("the page VLC was closed on does not open:", e)
            found = false
        } finally {
            if (!found)
                History.previous()
            _sessionPageOpening = false
        }
        if (!found)
            loadCurrentHistoryView(Qt.OtherFocusReason)
    }

    // (#258) the page of Settings › General › Start page, as the sidebar opens it; Home when that page cannot
    // open now (the library off, the Live TV add-on off). (#415) Or a folder or playlist pinned to the sidebar,
    // by its key there; Home once it is no longer pinned
    SidebarItems { id: startPins }
    function _startPage() {
        const pages = [["home"], ["video", "all"], ["music"], ["folders"], ["network"], ["tv"],
                       ["video", "playlists"], ["home", "recent"], ["radio"]]
        const library = [false, true, true, true, false, false, true, true, false]
        const stored = String(MainCtx.settingValue("redesign/start-page", 0))
        if (stored.startsWith("pin-")) {
            const pin = startPins.pins.find(p => p.key === stored)
            if (!pin || (pin.library && !MainCtx.mediaLibraryAvailable))
                return { path: ["home"] }
            return { path: [...pin.uri],
                     properties: pin.pin.kind === "playlist" ? startPins.playlistProps(pin.pin) : pin.props }
        }
        const index = Number(stored)
        if (!(index > 0 && index < pages.length))
            return { path: ["home"] }
        if (library[index] && !MainCtx.mediaLibraryAvailable)
            return { path: ["home"] }
        if (index === 5 && !Iptv.enabled)
            return { path: ["home"] }
        return { path: pages[index] }
    }

    function loadCurrentHistoryView(focusReason) {
        loadView(History.viewPath, History.viewProp, focusReason)
        contextSaver.restore(History.viewPath)
    }

    function _ensurePipPlayer() {
        // Keep the surface ready when the card is needed, and keep the card's
        // dragged position and queue state when it hides again.
        if (_showPipPlayer && !_pipPlayer)
            _pipPlayer = pipPlayerComponent.createObject(g_mainDisplay)
    }

    Component.onCompleted: {
        if (MainCtx.canShowVideoPIP) {
            _ensurePipPlayer()
            _showPipPlayerChanged.connect(g_mainDisplay, _ensurePipPlayer)
        } else {
            if (MainCtx.hasEmbededVideo)
                MainPlaylistController.stop()
        }

        const first = History.previousEmpty
        if (first) {
            const start = g_mainDisplay._startPage()
            g_mainDisplay._startProps = start.properties ?? {}
            History.update(start.path)
            // (a pin's folder or playlist: written into the entry, which may
            // be there already, after the player closed. What an earlier pin
            // left in it goes first)
            for (const key of ["folderUrl", "parentId", "title"])
                if (History.viewProp[key] !== undefined)
                    History.viewProp[key] = undefined
            for (const key in g_mainDisplay._startProps)
                History.viewProp[key] = g_mainDisplay._startProps[key]
        }
        loadCurrentHistoryView(Qt.OtherFocusReason)
        if (first)
            g_mainDisplay._openSessionPage()

        // At the start, and when the view of the player closes (Stop, the
        // media ended), no item of the window had the keyboard: Space, Q and
        // the other keys did nothing until a click or Tab (#124). The library
        // takes it, without the frame of keyboard navigation, but only when no
        // item has it: the welcome dialog opens first and keeps it (0.7.6 took
        // it there, and Escape no longer closed the dialog)
        Qt.callLater(g_mainDisplay._takeKeyboardIfNobodyHasIt)
    }

    // A dialog or a menu that closes gives the keyboard to the window itself
    // (Qt: its content item), and no item has it then either (What's new at
    // the start, #124): the library takes it back. Never from an item that
    // has it (a field, a dialog, a menu)
    function _takeKeyboardIfNobodyHasIt() {
        // (called later: the view may be gone, the player's opened)
        if (!g_mainDisplay)
            return
        const w = g_mainDisplay.Window.window
        if (!w || !w.active)
            return
        const item = w.activeFocusItem
        // the keyboard on a container of the library (the window's content,
        // the main interface, the loader of the views): no item has it
        let container = false
        for (let p = g_mainDisplay.parent; p && !container; p = p.parent)
            container = (p === item)
        if (!item || container || !item.visible) {
            // (a small window: to the panel that lies over the dimmed page)
            _keyboardTaker = panelOverPage
            const taker = panelOverPage ?? g_mainDisplay
            taker.forceActiveFocus(Qt.OtherFocusReason)
        }
    }

    Connections {
        target: g_mainDisplay.Window.window
        function onActiveFocusItemChanged() { Qt.callLater(g_mainDisplay._takeKeyboardIfNobodyHasIt) }
        function onActiveChanged() { Qt.callLater(g_mainDisplay._takeKeyboardIfNobodyHasIt) }
    }

    // Esc (and the other keys of "back") in the library and on its play bar
    function cancel() {
        // a small window: the panel that lies over the dimmed page first
        if (panelOverPage) {
            pannelVisiblity.hideVisiblePanels()
            return
        }
        historyBack(Qt.BacktabFocusReason)
    }

    Navigation.cancelAction: function() { g_mainDisplay.cancel() }

    Keys.onPressed: (event) => {
        if (KeyHelper.matchSearch(event)) {
            MainCtx.search.askShow()
            event.accepted = true
        } else if (event.key === Qt.Key_Q && event.modifiers === Qt.NoModifier
                   && MainCtx.isHotkeyFree(event.key, event.modifiers)) {
            // the key of the design (onboarding): the queue
            if (!event.isAutoRepeat)
                MainCtx.playqueuePanel.visible = !MainCtx.playqueuePanel.visible
            event.accepted = true
        } else if (KeyHelper.matchCancel(event) && (panelOverPage || !History.previousEmpty)
                   && !_typing() && !_hotkeyNeeds(event)) {
            // "back" that no item took: the keyboard is on the library
            // itself (a page with nothing in it, or any page once the queue
            // has closed), and Esc did nothing there until Tab
            // (not for the repeats of a key held down: Esc held a moment
            // too long on a dialog went on to leave the page under it)
            if (!event.isAutoRepeat)
                cancel()
            event.accepted = true
        }
        //unhandled keys are forwarded as hotkeys
        if (!event.accepted)
            MainCtx.sendHotkey(event.key, event.modifiers, event.isAutoRepeat);
    }

    // the keyboard is in a text field (it keeps its keys: Esc in the search
    // field of the header is not "back")
    function _typing() {
        const item = g_mainDisplay.Window.activeFocusItem
        return (item instanceof TextInput) || (item instanceof TextEdit)
    }

    // A cancel key that is a hotkey stays one: Alt+Left jumps back in the
    // media, and Esc leaves the fullscreen of the video from the library (the
    // window's own fullscreen is left before the key gets here). With no
    // fullscreen to leave, this window's or that of a video in a window of
    // its own, Esc is "back"
    function _hotkeyNeeds(event) {
        if (MainCtx.isHotkeyFree(event.key, event.modifiers))
            return false
        return event.key !== Qt.Key_Escape
               || MainCtx.intfMainWindow.visibility === Window.FullScreen
               || (Player.hasVideoOutput && Player.fullscreen)
    }

    readonly property var pageModel: sidebar.pageModel

    PinchHandler {
        id: interfaceScalePinchHandler

        acceptedDevices: PointerDevice.TouchScreen | PointerDevice.TouchPad

        minimumPointCount: 2
        maximumPointCount: 2

        target: null

        // Default in QPlatformTheme::defaultThemeHint is 10
        dragThreshold: ((Application.styleHints?.startDragDistance ?? 10) * 4)

        property double accumulatedDelta: 0.0

        function adjustScaleFactor() {
            // We don't want too fine change, since changing it requires reloading
            // all images from disk:
            if (accumulatedDelta >= 0.5) {
                MainCtx.setIntfUserScaleFactor(+((MainCtx.getIntfUserScaleFactor() * accumulatedDelta).toFixed(2)))
                accumulatedDelta = 0.0
            }
        }

        scaleAxis.onActiveValueChanged: (delta) => {
            if (delta < 0.25)
                return

            // (a trackpad's pinch over a volume control is the volume's,
            // when that is turned on in the settings: VolumeWidget, which
            // takes a trackpad's only. A pinch of two fingers on a touch
            // screen has no device here and stays this one's.)
            const device = interfaceScalePinchHandler.centroid.device
            if (device && device.type === PointerDevice.TouchPad
                    && MainCtx.volumePinchAt(interfaceScalePinchHandler.centroid.scenePosition))
                return

            accumulatedDelta += delta

            // Naive compression:
            Qt.callLater(interfaceScalePinchHandler.adjustScaleFactor)
        }

        onActiveChanged: {
            if (!active) {
                accumulatedDelta = 0.0
            }
        }
    }

    ModelSortSettingHandler {
        id: contextSaver
    }

    Connections {
        target: MainCtx.sort

        function onCriteriaChanged(criteria) {
            contextSaver.save(History.viewPath)
        }

        function onOrderChanged(order) {
            contextSaver.save(History.viewPath)
        }
    }

    Connections {
        target: History
        function onNavigate(focusReason) {
            // (_openSessionPage loads its page itself)
            if (!g_mainDisplay._sessionPageOpening)
                loadCurrentHistoryView(focusReason)
        }
    }

    Theme.palette: VLCStyle.palette
    Theme.colorSet: Theme.View

    Loader {
        id: voronoiSnowLoader

        z: 3.5
        source: "qrc:///qt/qml/VLC/Widgets/VoronoiSnow.qml"
        anchors.fill: parent
        active: false

        function toggleActive() {
            voronoiSnowLoader.active = !voronoiSnowLoader.active
        }

        Component.onCompleted: {
            if (MainCtx.useXmasCone()) {
                MainCtx.kc_pressed.connect(voronoiSnowLoader, voronoiSnowLoader.toggleActive)
            }
        }
    }

    MenuTopbar {
        id: menuTopbar
        z: 6

        visible: MainCtx.hasToolbarMenu
        enabled: visible

        anchors {
            top: parent.top
            right: parent.right
            left: parent.left
        }

        plListView: {
            if (MainCtx.playqueuePanel.docked)
                return playlistLoader.item
            else if (playlistWindowLoader.status === Loader.Ready)
                return playlistWindowLoader.item.playlistView
            else
                return null
        }
    }

    LocalTopbar {
        id: localTopbar
        z: 5

        anchors {
            top: menuTopbar.visible ? menuTopbar.bottom : parent.top
            left: parent.left
            right: parent.right
        }

        leftPadding: VLCStyle.applicationHorizontalMargin
        rightPadding: VLCStyle.applicationHorizontalMargin
        topPadding: menuTopbar.visible ? 0 : VLCStyle.applicationVerticalMargin

        plListView: {
            if (MainCtx.playqueuePanel.docked)
                return playlistLoader.item
            else if (playlistWindowLoader.status === Loader.Ready)
                return playlistWindowLoader.item.playlistView
            else
                return null
        }

        navigationVisible: pannelVisiblity.showNavigation
        playqueueVisible: pannelVisiblity.showPlayqueue

        Navigation.parentItem: g_mainDisplay
        Navigation.upItem: menuTopbar
        Navigation.downItem: mainRow

        onToggleNavigationVisibility: pannelVisiblity.toggleNavigationVisibility()
        onTogglePlayqueueVisibility:  pannelVisiblity.togglePlayqueueVisibility()
    }

    FocusScope {
        id: mainRow

        anchors {
            top: localTopbar.bottom
            right: parent.right
            left: parent.left
            bottom: parent.bottom
        }

        z: 0

        Navigation.parentItem: g_mainDisplay

        Rectangle {
            id: stackViewParent

            // This rectangle is used to display the effect in
            // the area of miniplayer background.
            // We can not directly apply the effect on the
            // view because its size is limited and the effect
            // should exceed the size. Also, it is beneficial
            // to have a rectangle here because if the background
            // is transparent we would lose subpixel font rendering
            // support.

            z: 1

            anchors.fill: parent

            implicitWidth: stackView.implicitWidth
            implicitHeight: stackView.implicitHeight

            color: VLCStyle.redesign.color(VLCStyle.redesign.windowBackground, "#c2c2c1")

            layer.enabled: MainCtx.backdropBlurRequested() &&
                           (GraphicsInfo.shaderType === GraphicsInfo.RhiShader) &&
                           (miniPlayer.visible || !!loaderUpdatePane.item?.visible)

            // Blurring requires to access neighbour pixels, thus the source texture should be bigger than
            // the effect so that the effect have access to the neighbor pixels for the pixels near the
            // border, where the extra size would depend on the blur configuration. When the source is
            // static, this problem is harder to notice, but when the source is not static, such as
            // during scrolling, not considering this causes glitches in the bottom side. `PartialEffect`,
            // since 03b0de26, already provides the effect the whole source texture with a proper sub-rect,
            // so the effect here can sample the top edge neighbour pixels, but for the bottom edge we
            // need to configure the layer:
            readonly property int edgeExtension: 16
            // The layer width is smaller than the item width, this is intentional because we do not want
            // to include the area that playqueue occupies in the layer since it is empty. Note that we
            // still want to do layering here, because even though the layer is smaller than the item
            // size, what we display is covered by the item size. The effect, which needs to cover the
            // item width is going to respect the empty area due to clamp to edge behavior, so we don't
            // need to use background coloring. It is currently a todo to further reduce video memory
            // consumption by covering the effect for only the area of interest, currently the blur
            // effect does not support having an extension area for postprocessing.
            layer.sourceRect: Qt.rect(stackView.x - edgeExtension,
                                      0,
                                      Helpers.alignUpAtScale(stackView.width + (2 * edgeExtension), eDPR),
                                      Helpers.alignUpAtScale(height + edgeExtension, eDPR))

            // Before Qt 6.12, Qt derives the texture size from the ceiled logical size, which does
            // not match the device pixel aligned size above when it is fractional (QTBUG-149373):
            Binding on layer.textureSize {
                when: MainCtx.qtVersion() < MainCtx.qtVersionCheck(6, 12, 0)
                value: Qt.size(Math.round(stackViewParent.layer.sourceRect.width * stackViewParent.eDPR),
                               Math.round(stackViewParent.layer.sourceRect.height * stackViewParent.eDPR))
            }

            property real eDPR: MainCtx.effectiveDevicePixelRatio(Window.window) || 1.0

            Connections {
                target: MainCtx

                function onIntfDevicePixelRatioChanged() {
                    stackViewParent.eDPR = MainCtx.effectiveDevicePixelRatio(stackViewParent.Window.window) || 1.0
                }
            }

            Rectangle {
                // Extension of parent rectangle for edge and device pixel alignment extension.
                anchors.fill: parent
                anchors.margins: -(stackViewParent.edgeExtension + devicePixelAlignmentExtensionSize)

                // Since we align up the layer size to device pixels, we also need to extend here
                // because the background must cover the extension area, which is less than one
                // device pixel. Note that the background extension here does not consume
                // additional video memory.
                readonly property real devicePixelAlignmentExtensionSize: Math.ceil(1.0 / stackViewParent.eDPR)

                visible: stackViewParent.layer.enabled && (height > 0 && width > 0)
                // We can't simply adjust the color because the color might not be opaque,
                // so we use border instead. Note that border is always placed inside the
                // rectangle:
                border.width: -anchors.margins
                border.pixelAligned: false
                border.color: parent.color
                color: "transparent"
            }

            layer.effect: Widgets.PartialEffect {
                id: stackViewParentLayerEffect

                // Setting `height` does not seem to work here. Anchoring the effect is not very nice, but it works:
                anchors.fill: stackViewParent // WARNING: layered item is not necessarily the visual parent of its layer effect.
                anchors.bottomMargin: (stackViewParent.height - stackViewParent.layer.sourceRect.height)
                // Layer width is limited to `stackView` width to save memory, in `PartialEffect` the source visual uses the
                // size of the `PartialEffect` unless `sourceVisualRect` is used, so we define the boundary in `PartialEffect`
                // for the source visual here. The effect rect exceeds the boundaries of `PartialEffect` due to this (see
                // `effectRect`), which is not particularly nice, but there is not much we can do about that here without
                // using `sourceVisualRect`, and saving video memory is considered more important:
                // (the source rect is in x: the anchors, mirrored in a right to left layout, take
                // the margins the other way round)
                anchors.rightMargin: LayoutMirroring.enabled ? stackViewParent.layer.sourceRect.x
                                                             : (stackViewParent.width - stackViewParent.layer.sourceRect.width - stackViewParent.layer.sourceRect.x)
                anchors.leftMargin: LayoutMirroring.enabled ? (stackViewParent.width - stackViewParent.layer.sourceRect.width - stackViewParent.layer.sourceRect.x)
                                                            : stackViewParent.layer.sourceRect.x

                blending: stackViewParent.color.a < (1.0 - Number.EPSILON)

                // Each pass of the blur effect also suffers from the border neighbour pixel issue mentioned
                // above, making all the borders problematic, to a less considerable extent. For that reason,
                // we extend both the top and the bottom edges and use viewport to prevent overdraw:
                // (upstream's PartialEffect takes a list of areas since da8cf042aa: one area here)
                effectRects: [Qt.rect(-stackView.x,
                                      stackView.height - stackViewParent.edgeExtension,
                                      stackViewParent.width + 2 * stackViewParent.edgeExtension,
                                      loaderUpdatePane.height + miniPlayer.height + 2 * stackViewParent.edgeExtension)]

                // WARNING: We are not using `sourceVisualRect` because it is not trivial to guarantee that
                //          the visual (`ShaderEffect`) scene graph sizing and sub-texturing are synchronized.
                //          This can cause the visual to deviate from 1:1 representation of the texture
                //          momentarily, leading to sizing glitches during initialization and animations.

                // NOTE: This is a `Component`, the effect item is instantiated by `PartialEffect`:
                effect: Widgets.FrostedGlassEffect {
                    id: frostedGlassEffect

                    required property int index

                    Theme.palette: VLCStyle.palette
                    Theme.colorSet: Theme.Window

                    backgroundColor: (ready ? "transparent" : stackViewParent.color)
                    tint: frostedGlassEffect.Theme.bg.secondary

                    // Prevent overdraw (the extension margin should not be painted).
                    // This also saves video memory compared to solely using visual rect.
                    // Note that viewport rect does not cover edge extension in y-axis
                    // but covers edge extension in x-axis because we don't want to
                    // have artifacts with regard to clamp-to-edge texture extension
                    // in x-axis (relevant with delegate background coloring in list
                    // view mode). Since we don't do texture extension in y-axis, we
                    // don't need to cover the edge extension in y-axis, which allows
                    // us to save some video memory (as opposed to `visualRect`).
                    viewportRect: Qt.rect(stackView.x,
                                          stackViewParent.edgeExtension,
                                          stackView.width + (2 * stackViewParent.edgeExtension),
                                          height - (2 * stackViewParent.edgeExtension))

                    visualRect: (stackView.width < stackViewParent.width) ? Qt.rect(stackViewParent.edgeExtension,
                                                                                    viewportRect.y,
                                                                                    width - (2 * stackViewParent.edgeExtension),
                                                                                    viewportRect.height)
                                                                          : Qt.rect(0, 0, 0, 0)
                }
            }

            Widgets.PageLoader {
                id: stackView

                focus: true

                anchors.fill: parent
                // Prevent animating x on collapse with overlayed side navigation bar
                // (in the binding: a Binding over it took its value for a
                // change from elsewhere)
                anchors.leftMargin: (VLCStyle.isScreenSmall && sidebar.state === "" && sidebar.transitioning)
                                    ? 0.0
                                    : (sidebar.visible && (VLCStyle.isScreenSmall ? (sidebar.state === "") : true)) ? sidebar.width : 0.0
                anchors.rightMargin: (playlistLoader.shown && !VLCStyle.isScreenSmall)
                                     ? playlistLoader.width
                                     : 0
                anchors.bottomMargin: g_mainDisplay.displayMargin

                pageModel: g_mainDisplay.pageModel

                leftPadding: sidebar.visible  ? 0 : VLCStyle.applicationHorizontalMargin

                rightPadding: playlistLoader.shown ? 0 : VLCStyle.applicationHorizontalMargin

                // Top-left corner rounding (the corner next to the side bar:
                // the top-right one in a right to left layout, the anchors
                // are mirrored):
                Widgets.AcrylicBackground {
                    id: topLeftCornerBackground

                    z: 99
                    color: sidebar.background.color
                    visible: sidebar.visible && (stackViewTopLeftRadiusRectangle.topLeftRadius !== undefined)

                    anchors.left: stackView.left
                    anchors.leftMargin: -1
                    anchors.top: stackView.top

                    // (-1) is to prevent seams
                    width: stackViewTopLeftRadiusRectangle.width - 1
                    height: stackViewTopLeftRadiusRectangle.height - 1

                    Rectangle {
                        id: stackViewTopLeftRadiusRectangle

                        width: (stackViewTopLeftRadiusRectangle.implicitTopLeftRadius * 2)
                        height: (stackViewTopLeftRadiusRectangle.implicitTopLeftRadius * 2)

                        anchors.top: parent.top
                        anchors.left: parent.left
                        anchors.leftMargin: 1

                        color: stackViewParent.color

                        property real implicitTopLeftRadius: VLCStyle.mainView_topLeftRadius

                        // (the rounded corner is on the side bar's side: the other one right to left)
                        topLeftRadius: LayoutMirroring.enabled ? 0 : implicitTopLeftRadius
                        topRightRadius: LayoutMirroring.enabled ? implicitTopLeftRadius : 0
                    }
                }

                onCurrentItemChanged: {
                    if (currentItem) {
                        {
                            // Main pages need to compensate for the mini player:

                            if (currentItem.displayMarginEnd !== undefined)
                                currentItem.displayMarginEnd = Qt.binding(() => { return g_mainDisplay.displayMargin })

                            if (currentItem.enableEndFade !== undefined)
                                currentItem.enableEndFade = Qt.binding(() => { return (g_mainDisplay.hasMiniPlayer === false) })
                        }
                    }
                }

                Navigation.parentItem: g_mainDisplay
                Navigation.upItem: localTopbar
                // the side bar on the right, the queue on the left in a right
                // to left layout
                Navigation.rightItem: LayoutMirroring.enabled ? sidebar : playlistLoader
                Navigation.leftItem: LayoutMirroring.enabled ? playlistLoader : sidebar
                Navigation.downItem: loaderUpdatePane
            }
        }

        Sidebar {
            id: sidebar
            mainDisplay: g_mainDisplay
            view: stackView
            toolbar: localTopbar
            updatePane: loaderUpdatePane
            panels: pannelVisiblity
            playqueueShown: playlistLoader.shown
            roundedCornerVisible: topLeftCornerBackground.visible
        }

        Loader {
            id: playlistLoader

            z: 3
            anchors {
                top: parent.top
                right: parent.right
            }

            width: 0

            visible: false
            height: parent.height - g_mainDisplay.displayMargin

            // A restored open queue must reserve its width on the first frame.
            active: MainCtx.playqueuePanel.docked
                    && (MainCtx.playqueuePanel.visible || pannelVisiblity.showPlayqueue || MainCtx.firstFrameSwapped)

            state: ((status === Loader.Ready) && pannelVisiblity.showPlayqueue) ? "expanded" : ""

            readonly property bool shown: (status === Loader.Ready) && item.visible

            onVisibleChanged: {
                if (!visible) {
                    stackView.focus = true
                }
            }

            Component.onCompleted: {
                Qt.callLater(() => { if (playlistTransition) playlistTransition.enabled = true })
            }

            states: State {
                name: "expanded"
                PropertyChanges {
                    target: playlistLoader
                    width: playlistLoader.implicitWidth
                    visible: true
                }
            }

            transitions: Transition {
                id: playlistTransition
                enabled: false

                from: ""; to: "expanded";
                reversible: true

                SequentialAnimation {
                    PropertyAction { property: "visible" }

                    NumberAnimation {
                        property: "width"
                        duration: VLCStyle.duration_short
                        easing.type: Easing.InOutSine
                    }
                }
            }

            sourceComponent: PlaylistPane {
                id: playlist

                // Rows and actions of the queue card of the player
                card: true
                cardTitle: true
                onAddRequested: DialogsProvider.simpleOpenDialog(false)

                property int maximumWidth: Math.max(minimumWidth, (g_mainDisplay.width + playqueueResizeHandle.width)
                                                    / (pannelVisiblity.showNavigation ? 3 : 2))

                implicitWidth: Math.round(Helpers.clamp(MainCtx.playqueuePanel.width, minimumWidth, maximumWidth))

                focus: true

                // the resize handle on the left, on the right in a right to
                // left layout (the queue is then on the left of the window)
                leftPadding: LayoutMirroring.enabled ? VLCStyle.applicationHorizontalMargin
                                                     : playqueueResizeHandle.visualBorder.width
                rightPadding: LayoutMirroring.enabled ? playqueueResizeHandle.visualBorder.width
                                                      : VLCStyle.applicationHorizontalMargin
                bottomPadding: Math.max(VLCStyle.applicationVerticalMargin - g_mainDisplay.displayMargin, 0)
                topPadding: VLCStyle.layoutTitle_top_padding

                useAcrylic: !VLCStyle.isScreenSmall

                view.fadingEdge.pixelAlignedForDPR: !miniPlayer.visible
                view.fadingEdge.uniformBackdrop: useAcrylic

                Navigation.parentItem: g_mainDisplay
                Navigation.upItem: localTopbar
                Navigation.downItem: loaderUpdatePane
                // the content is on its right in a right to left layout
                Navigation.leftItem: LayoutMirroring.enabled ? null : stackView.currentItem
                Navigation.rightItem: LayoutMirroring.enabled ? stackView.currentItem : null

                Navigation.cancelAction: function() {
                    MainCtx.playqueuePanel.visible = false
                    stackView.forceActiveFocus()
                }

                PaneResizeHandle {
                    id: playqueueResizeHandle

                    parent: playlist
                    target: playlist

                    minimumWidth: playlist.minimumWidth
                    maximumWidth: playlist.maximumWidth

                    panelObject: MainCtx.playqueuePanel
                    accessibleName: qsTr("Resize the play queue")
                    atRight: false

                    anchors {
                        top: parent.top
                        bottom: parent.bottom
                        left: parent.left
                    }
                }
            }
        }
    }

    Loader {
        id: loaderUpdatePane

        z: 2

        // WARNING: Object name is used from C++ side to acknowledge the modern update pane is loaded,
        //          if C++ side does not get this acknowledgement, the old update dialog is shown as
        //          fallback.
        objectName: "updatePaneLoader"

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: miniPlayer.visible ? miniPlayer.top : parent.bottom

        // VideoLAN's feed offers the official VLC: RedesignUpdateBanner
        // tells about this build's releases instead
        readonly property bool updateModelIsAvailable: false

        active: updateModelIsAvailable && (shouldShow || height > 0.0)

        focus: !!item

        readonly property bool shouldShow: {
            if (!updateModelIsAvailable)
                return false

            if (DialogsProvider.updateDialogVisible)
                return false

            if (UpdateModel.explicitCheck) {
                return (UpdateModel.updateStatus !== UpdateModel.Unchecked)
            } else {
                if (sidebar.loaderUpdateButton.active && !sidebar.loaderUpdateButton.suppressed)
                    return false

                if (UpdateModel.updateStatus === UpdateModel.updateStatusOnAcknowledgment)
                    return false // already dismissed with the same status

                switch (UpdateModel.updateStatus) {
                    case UpdateModel.Unchecked:
                    case UpdateModel.Checking:
                    case UpdateModel.UpToDate:
                        return false
                    default:
                        return true
                }
            }
        }

        // This property can be used to enable/disable the animation:
        property alias toggleAnimation: heightBehavior.enabled

        function dismiss() {
            // This could be also be an assertion:
            if (updateModelIsAvailable) {
                UpdateModel.updateStatusOnAcknowledgment = UpdateModel.updateStatus
                UpdateModel.explicitCheck = undefined // Resets the property
            }

            height = 0.0
        }

        onShouldShowChanged: {
            if (shouldShow)
                height = Qt.binding(() => { return implicitHeight })
        }

        clip: (height < implicitHeight)

        Behavior on height {
            id: heightBehavior

            NumberAnimation {
                easing.type: Easing.InOutSine
                duration: VLCStyle.duration_long
            }
        }

        source: "qrc:///qt/qml/VLC/MainInterface/UpdatePane.qml"

        Navigation.parentItem: g_mainDisplay
        Navigation.upItem: mainRow
        Navigation.downItem: miniPlayer
        Navigation.navigable: (active && height > 0.0)

        onLoaded: {
            item.background.visible = Qt.binding(function() { return !stackViewParent.layer.enabled })

            item.leftPadding = Qt.binding(function() { return VLCStyle.margin_large + VLCStyle.applicationHorizontalMargin })
            item.rightPadding = Qt.binding(function() { return VLCStyle.margin_large + VLCStyle.applicationHorizontalMargin })
            item.bottomPadding = Qt.binding(function() { return VLCStyle.margin_small + (miniPlayer.visible ? 0
                                                                                                            : VLCStyle.applicationVerticalMargin) })

            item.dismissRequested.connect(loaderUpdatePane, loaderUpdatePane.dismiss)

            // We have height animation here, we don't want animation inside the item in addition to that:
            item.animations = Qt.binding(function() { return !loaderUpdatePane.toggleAnimation })

            item.Navigation.parentItem = loaderUpdatePane

            item.focus = true // Loader itself is a focus scope, so we need this
        }
    }

    //track the visiblity state of the side panels
    //FIXME do we want proper state machine?
    Item {
        id: pannelVisiblity
        property bool showNavigation: false
        property bool showPlayqueue: false

        Component.onCompleted: {
            onIsScreenSmallChanged()
        }

        onShowNavigationChanged: {
            if (VLCStyle.isScreenSmall && pannelVisiblity.showPlayqueue && MainCtx.playqueuePanel.docked && pannelVisiblity.showNavigation) {
                pannelVisiblity.showPlayqueue = false
            }
        }

        onShowPlayqueueChanged: {
            if (VLCStyle.isScreenSmall && pannelVisiblity.showPlayqueue && MainCtx.playqueuePanel.docked && pannelVisiblity.showNavigation) {
                pannelVisiblity.showNavigation = false
            }
        }

        function hideVisiblePanels() {
            pannelVisiblity.showNavigation = false
            MainCtx.navigationPanel.visible = false
            if (MainCtx.playqueuePanel.docked) {
                pannelVisiblity.showPlayqueue = false
                MainCtx.playqueuePanel.visible = false
            }
        }

        function toggleNavigationVisibility() {
            showNavigation = !showNavigation
            MainCtx.navigationPanel.visible = showNavigation
        }

        function togglePlayqueueVisibility() {
            showPlayqueue = !showPlayqueue
            MainCtx.playqueuePanel.visible = showPlayqueue
        }

        function onIsScreenSmallChanged() {
            //when screen becomes small hide side panels
            if (VLCStyle.isScreenSmall) {
                pannelVisiblity.showNavigation = false
                pannelVisiblity.showPlayqueue = MainCtx.playqueuePanel.visible
            } else {
                //reshow the navigation panels to original state; the
                //navigation of the design has no toggle: always shown
                pannelVisiblity.showNavigation = true
                pannelVisiblity.showPlayqueue =  MainCtx.playqueuePanel.visible
            }
        }

        Connections {
            target: VLCStyle

            function onIsScreenSmallChanged() {
                pannelVisiblity.onIsScreenSmallChanged()
            }
        }

        Connections {
            target: MainCtx.playqueuePanel

            function onVisibleChanged() {
                pannelVisiblity.showPlayqueue = MainCtx.playqueuePanel.visible
            }

            // The queue comes back from its own window (View > Docked Play
            // Queue) while the sidebar lies open over a small window: one
            // of the two, as when either of them is opened.
            function onDockedChanged() {
                if (VLCStyle.isScreenSmall && MainCtx.playqueuePanel.docked
                        && pannelVisiblity.showPlayqueue && pannelVisiblity.showNavigation)
                    pannelVisiblity.showNavigation = false
            }
        }

        Connections {
            target: MainCtx.navigationPanel

            function onVisibleChanged() {
                pannelVisiblity.showNavigation = MainCtx.navigationPanel.visible
            }
        }
    }

    Component {
        id: pipPlayerComponent

        LibraryMiniPlayer {
            id: playerPip
            anchors {
                bottom: loaderUpdatePane.top
                left: parent.left
                bottomMargin: VLCStyle.dp(6, VLCStyle.scale)
                leftMargin: VLCStyle.dp(6, VLCStyle.scale)
            }

            // in a low window, at most half its height (the video 16:9, the
            // rest of the panel 128): the design's 391 from 720 high
            width: Math.min(implicitWidth, parent.width < VLCStyle.dp(900, VLCStyle.scale)
                            ? parent.width * 0.42 : parent.width - VLCStyle.margin_normal * 2,
                            (parent.height / 2 - VLCStyle.dp(128, VLCStyle.scale)) * 16 / 9
                            + VLCStyle.dp(16, VLCStyle.scale))
            height: implicitHeight
            maximumHeight: Math.max(0, loaderUpdatePane.y - playerPip.dragYMin - playerPip.anchors.bottomMargin)
            z: 4
            visible: g_mainDisplay._showPipPlayer
            enabled: visible

            Binding on visible {
                id: visibleBinding
                when: false
                delayed: true
                value: g_mainDisplay._showPipPlayer
            }

            Component.onCompleted: {
                Qt.callLater(() => { if (visibleBinding) visibleBinding.when = true })
            }

            dragXMin: VLCStyle.applicationHorizontalMargin
            dragXMax: g_mainDisplay.width - playerPip.width - VLCStyle.applicationHorizontalMargin
            dragYMin: localTopbar.y + localTopbar.height
            dragYMax: Math.max(dragYMin, loaderUpdatePane.y - playerPip.height)

            //keep the player visible on resize, and when it grows (its
            //queue opened) after it was dragged
            onDragXMaxChanged: {
                if (playerPip.x > playerPip.dragXMax)
                    playerPip.x = playerPip.dragXMax
            }
            onDragYMaxChanged: {
                if (playerPip.y > playerPip.dragYMax)
                    playerPip.y = Math.max(playerPip.dragYMin, playerPip.dragYMax)
            }
        }
    }

    Dialogs {
        z: 10
        bgContent: g_mainDisplay

        anchors {
            bottom: miniPlayer.visible ? miniPlayer.top : parent.bottom
            left: parent.left
            right: parent.right
        }
    }

    Widgets.FloatingNotification {
        id: notif
        z: 11

        anchors {
            bottom: miniPlayer.top
            left: parent.left
            right: parent.right
            margins: VLCStyle.margin_large
        }
    }

    MiniPlayer {
        id: miniPlayer

        // "Always show the player bar": also while nothing plays
        visible: (Player.isStarted || MainCtx.alwaysShowPlayerBar)
                 && !g_mainDisplay._showMiniPlayer && !g_mainDisplay._showAudioMiniPlayer

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        z: 3

        horizontalPadding: VLCStyle.applicationHorizontalMargin
        bottomPadding: VLCStyle.applicationVerticalMargin + VLCStyle.margin_xsmall

        background.visible: !stackViewParent.layer.enabled

        Navigation.parentItem: g_mainDisplay
        Navigation.upItem: loaderUpdatePane
        // Esc on the bar is the library's: the bar's own went straight to
        // the history, back in the page dimmed under the queue its button
        // had just opened (and "Next" of the header was lost)
        Navigation.cancelAction: function() { g_mainDisplay.cancel() }

        onVisibleChanged: {
            if (!visible && miniPlayer.activeFocus)
                stackView.forceActiveFocus()
        }
    }

    Connections {
        target: Player
        function onHasVideoOutputChanged() {
            if (Player.hasVideoOutput && MainCtx.hasEmbededVideo) {
                // (VLC opened again after its update, closed on the library
                // with the video in its card: there again)
                if (MainCtx.canShowVideoPIP && RedesignUpdater.takeLibraryStay())
                    _showMiniPlayer = true
                else
                    MainCtx.playerView = true
            } else {
                _showMiniPlayer = false;
            }
        }
    }

    MouseArea {
        /// handles mouse navigation buttons
        z:9
        anchors.fill: parent
        acceptedButtons: Qt.BackButton | Qt.ForwardButton
        cursorShape: undefined
        onClicked: (mouse) => {
            // a small window: the panel that lies over the dimmed page
            // closes first, as with any click on that page (Back went back
            // in the dimmed page, and the queue stayed open)
            if (g_mainDisplay.panelOverPage)
                pannelVisiblity.hideVisiblePanels()
            else if (mouse.button === Qt.ForwardButton)
                g_mainDisplay.historyForward()
            else
                g_mainDisplay.historyBack()
        }
    }
}
