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

import VLC.Player
import VLC.Playlist
import VLC.Widgets as Widgets
import VLC.Style
import VLC.Util
import VLC.MainInterface

T.ProgressBar {
    id: control

    // (the range, under the names Qt reads it from for assistive tools: it was told as 0 to 0)
    readonly property real minimumValue: from
    readonly property real maximumValue: to

    // The time of a media runs from left to right in right to left
    // languages too (Hebrew, Arabic...), as Material, Apple and YouTube
    // keep it: the bar, its chapters, its waveform and the arrow keys
    LayoutMirroring.enabled: false
    LayoutMirroring.childrenInherit: true

    // Dragging the bar: playback pauses (no bursts of sound), the picture
    // follows with key frame seeks, at most one per scrubTimer interval (a
    // precise seek of a 4K HEVC video decodes seconds of frames), and the
    // release seeks precisely, then plays again if it was playing
    property bool _scrubbing: false
    property bool _resumeAfterScrub: false
    property real _scrubPending: -1
    // where the press seeked: a drag starts past the system's drag distance
    // (a click moves the pointer a pixel or two, and stays one seek)
    property real _pressPosition: -1

    Timer {
        id: scrubTimer
        interval: 150
        onTriggered: {
            if (control._scrubPending < 0)
                return
            Player.setPositionFast(control._scrubPending)
            control._scrubPending = -1
            restart()
        }
    }

    function _scrubTo(position) {
        if (!_scrubbing) {
            _scrubbing = true
            _resumeAfterScrub = Player.playingState === Player.PLAYING_STATE_PLAYING
            if (_resumeAfterScrub)
                MainPlaylistController.pause()
        }
        if (scrubTimer.running) {
            _scrubPending = position
        } else {
            Player.setPositionFast(position)
            scrubTimer.restart()
        }
    }

    // returns whether playback has to start again
    function _endScrub() {
        scrubTimer.stop()
        _scrubPending = -1
        const resume = _scrubbing && _resumeAfterScrub
        _scrubbing = false
        _resumeAfterScrub = false
        return resume
    }

    property bool redesign: false
    // The time scale (#371) may show in this bar; the player's bar turns it
    // off while the waveform of a song covers the bar
    property bool timeScaleAllowed: true
    readonly property real _hoveredScalingFactor: redesign ? 1.0 : 1.8
    property int barHeight: VLCStyle.dp(5, VLCStyle.scale)
    readonly property real _scaledBarHeight: control.barHeight * _hoveredScalingFactor
    readonly property real _scaledY: (-control.barHeight / 2) * (control._hoveredScalingFactor - 1)

    property bool _isSeekPointsShown: true
    readonly property int _seekPointsDistance: VLCStyle.dp(2, VLCStyle.scale)
    readonly property int _seekPointsRadius: redesign ? VLCStyle.redesign.controlRadius : VLCStyle.dp(0.5, VLCStyle.scale)
    readonly property real _scaledSeekPointsRadius: _seekPointsRadius * _hoveredScalingFactor

    property bool _currentChapterHovered: false
    property real _tooltipPosition: (Widgets.PointingToolTipAttached.instance?.pos.x ?? 0.0) / width

    property color backgroundColor: redesign ? VLCStyle.redesign.color(VLCStyle.redesign.seekBackground, "#dedede", control.Theme.palette?.isDark ?? VLCStyle.darkPalette.isDark) : control.Theme.bg.primary
    readonly property color progressColor: redesign ? VLCStyle.redesign.color(VLCStyle.redesign.seekFill, control.Theme.fg.primary, control.Theme.palette?.isDark ?? VLCStyle.darkPalette.isDark) : control.Theme.fg.primary
    property real touchHandlerMargin: VLCStyle.touchHandlerMargin

    Keys.onRightPressed: Player.jumpFwd()
    Keys.onLeftPressed: Player.jumpBwd()

    Accessible.onIncreaseAction: Player.jumpFwd()
    Accessible.onDecreaseAction: Player.jumpBwd()

    function showChapterMarks() {
        _isSeekPointsShown = true
        seekpointTimer.restart()
    }

    Theme.colorSet: Theme.Slider
    Theme.enabled: control.enabled
    Theme.focused: control.visualFocus
    Theme.hovered: hoverHandler.hovered

    Timer {
        id: seekpointTimer
        running: Player.hasChapters && !hoverHandler.hovered && _isSeekPointsShown
        interval: 3000
        onTriggered: control._isSeekPointsShown = false
    }

    // The frame preview shows the time itself
    Widgets.PointingToolTipAttached.visible: control.visible
                                             && (hoverHandler.hovered || control.visualFocus || dragHandler.active)
                                             && !framePreview.visible

    Widgets.PointingToolTipAttached.text: {
        if (!Widgets.PointingToolTipAttached.instance?.visible)
            return ""

        let _text

        const length = Player.length
        if (hoverHandler.hovered)
            _text = length.scale(Widgets.PointingToolTipAttached.instance.pos.x / control.width)
        else
            _text = Player.time

        _text = _text.formatHMS(length.isSubSecond() ? VLCTick.SubSecondFormattedAsMS : 0)

        if (Player.hasChapters)
            _text += " - " + Player.chapters.getNameAtPosition(control._tooltipPosition)

        // the subtitle line at the hovered time, under it
        if (hoverHandler.hovered && subtitleCues.ready) {
            const line = subtitleCues.textAt(control._tooltipPosition)
            if (line.length > 0)
                _text += "\n" + line
        }

        return _text
    }

    Widgets.PointingToolTipAttached.pos: Qt.point(hoverHandler.hovered ? Helpers.clamp(hoverHandler.point.position.x, 0, control.availableWidth)
                                                                       : (control.visualPosition * control.width), 0)

    // Frame at the hovered position ("Show thumbnail while scrubbing").
    // Local files only: a preview reopens the media for each frame.
    SeekFramePreview {
        id: framePreview

        readonly property real _hoverPosition: control.width > 0
            ? Helpers.clamp(hoverHandler.point.position.x / control.width, 0, 1) : 0

        visible: control.redesign && MainCtx.seekThumbnail && hoverHandler.hovered
                 && Player.hasVideoOutput && Player.seekable
                 && Player.url.toString().startsWith("file:")
        position: _hoverPosition
        timeText: Player.length.scale(_hoverPosition)
                      .formatHMS(VLCTick.ForceHours
                                 | (Player.length.isSubSecond() ? VLCTick.SubSecondFormattedAsMS : 0))
        darkTheme: control.Theme.palette?.isDark ?? VLCStyle.darkPalette.isDark
        cueText: visible && subtitleCues.ready ? subtitleCues.textAt(_hoverPosition) : ""

        width: implicitWidth
        height: implicitHeight
        // Centered on the pointer, kept over the bar at its ends
        x: Helpers.clamp(_hoverPosition * control.width - width / 2, 0, Math.max(0, control.width - width))
        y: -height - VLCStyle.dp(10, VLCStyle.scale)
        z: 10
    }

    FSM {
        id: fsm
        signal playerUpdatePosition(real position)
        signal pressControl(real position, bool forcePrecise)
        signal releaseControl(real position, bool forcePrecise)
        signal moveControl(real position, bool forcePrecise)
        signal inputChanged()

        //each signal is associated to a key, when a signal is received,
        //transitions of active state for the given key are evaluated
        signalMap: ({
            "playerUpdatePosition": fsm.playerUpdatePosition,
            "pressControl": fsm.pressControl,
            "releaseControl": fsm.releaseControl,
            "moveControl": fsm.moveControl,
            "inputChanged": fsm.inputChanged
        })

        initialState: fsmReleased

        function _setPositionFromValue(position) {
            control.value = position
        }

        function _seekToPosition(position, threshold, forcePrecise) {
            position = Helpers.clamp(position, 0., 1.)
            control.value = position
            if (!forcePrecise) {
                const chapter = Player.chapters.getClosestChapterFromPos(position, threshold)
                if (chapter !== -1) {
                    Player.chapters.selectChapter(chapter)
                    return
                }
            }
            Player.position = position
        }

        FSMState {
            id: fsmReleased

            transitions: ({
                "playerUpdatePosition": {
                    action: (position) => {
                        control.value = position
                    }
                },
                "pressControl": {
                    action: (position, forcePrecise) => {
                        control.forceActiveFocus()
                        control._pressPosition = Helpers.clamp(position, 0., 1.)
                        fsm._seekToPosition(position, VLCStyle.dp(4, VLCStyle.scale) / control.width, forcePrecise)
                    },
                    target: fsmHeld
                }
            })
        }

        FSMState  {
            id: fsmHeld

            transitions: ({
                "moveControl": {
                    action: (position, forcePrecise) => {
                        position = Helpers.clamp(position, 0., 1.)
                        // a click, not a drag yet: the press seeked there already
                        if (!control._scrubbing
                            && Math.abs(position - control._pressPosition) * control.width < Qt.styleHints.startDragDistance)
                            return
                        control.value = position
                        control._scrubTo(position)
                    }
                },
                "releaseControl": {
                    action: (position, forcePrecise) => {
                        if (!control._scrubbing)
                            return
                        const resume = control._endScrub()
                        fsm._seekToPosition(position, VLCStyle.dp(2, VLCStyle.scale) / control.width, forcePrecise)
                        if (resume)
                            MainPlaylistController.resume()
                    },
                    target: fsmReleased
                },
                "inputChanged": {
                    target: fsmHeldWrongInput
                }
            })
        }

        FSMState  {
            id: fsmHeldWrongInput

            function enter() {
                // another media plays: no seek, nothing to resume
                control._endScrub()
                fsm._setPositionFromValue(Player.position)
            }

            transitions: ({
                "playerUpdatePosition": {
                    action: fsm._setPositionFromValue
                },
                "releaseControl": {
                    target: fsmReleased
                }
            })
        }
    }

    Connections {
        target: control.visible ? Player : null
        function onPositionChanged() { fsm.playerUpdatePosition(Player.position) }
    }

    Connections {
        target: Player
        function onInputChanged() {  fsm.inputChanged() }
    }

    onVisibleChanged: {
        // The FSM keeps a held slider under the pointer when it is shown again.
        if (visible && fsm.started)
            fsm.playerUpdatePosition(Player.samplePosition())
    }

    Component.onCompleted: {
        if (visible)
            value = Player.samplePosition()
    }

    implicitHeight: control.barHeight
    height: implicitHeight

    padding: 0

    //we use our own HoverHandler
    hoverEnabled: false

    HoverHandler {
        id: hoverHandler

        onHoveredChanged: () => {
            if (hovered) {
                if(Player.hasChapters)
                    control._isSeekPointsShown = true
            } else {
                if(Player.hasChapters)
                    seekpointTimer.restart()
            }
        }
    }

    contentItem: Item {
        implicitHeight: control.implicitHeight
        implicitWidth: control.implicitWidth

        //placing the TapHandler directly in the Control doesn't work with 6.2
        TapHandler {
            acceptedButtons: Qt.LeftButton
            // the timeline dragged while the player is customized, no seek
            enabled: !VLCStyle.customizing

            gesturePolicy: TapHandler.WithinBounds

            // Make it easier to tap with touch screen:
            margin: MainCtx.usingTouch ? control.touchHandlerMargin : 0.0

            onPressedChanged: {
                if (pressed) {
                    fsm.pressControl(point.position.x / control.width, point.modifiers === Qt.ShiftModifier)
                } else {
                    // NOTE: Point is still valid at this point.
                    fsm.releaseControl(point.position.x / control.width, point.modifiers === Qt.ShiftModifier)
                }
            }
        }

        DragHandler {
            id: dragHandler
            acceptedButtons: Qt.LeftButton
            enabled: !VLCStyle.customizing

            // Make it easier to drag with touch screen:
            margin: MainCtx.usingTouch ? control.touchHandlerMargin : 0

            target: null
            dragThreshold: 0
            grabPermissions: PointerHandler.CanTakeOverFromAnything

            property bool filterEvents: false

            function moveControl() {
                fsm.moveControl(dragHandler.centroid.position.x / control.width,
                                dragHandler.centroid.modifiers === Qt.ShiftModifier)
            }

            onActiveChanged: {
                if (active) {
                    filterEvents = false
                    fsm.pressControl(centroid.position.x / control.width, centroid.modifiers === Qt.ShiftModifier)
                } else {
                    fsm.releaseControl( centroid.position.x / control.width, centroid.modifiers === Qt.ShiftModifier)
                }
            }

            xAxis.onActiveValueChanged: {
                if (filterEvents) {
                    Qt.callLater(dragHandler.moveControl)
                } else {
                    dragHandler.moveControl()
                    filterEvents = true
                }
            }
        }

        WheelHandler {
            orientation: Qt.Vertical | Qt.Horizontal

            acceptedDevices: PointerDevice.AllDevices

            onWheel: (wheel) => {
                wheelToVLC.qmlWheelEvent(wheel)
                wheel.accepted = true
            }
        }

        WheelToVLCConverter {
            id: wheelToVLC

            function handleVertical(steps: int) {
                if (steps > 0)
                    Player.jumpFwd()
                else
                    Player.jumpBwd()
            }

            function handleHorizontal(steps: int) {
                if (steps > 0)
                    Player.jumpBwd()
                else
                    Player.jumpFwd()
            }

            Component.onCompleted: {
                wheelUpDown.connect(wheelToVLC, wheelToVLC.handleVertical)
                wheelLeftRight.connect(wheelToVLC, wheelToVLC.handleHorizontal)
            }
        }
    }

    background: Item {
        width: control.availableWidth
        implicitHeight: control.implicitHeight
        height: implicitHeight

        Rectangle {
            id: sliderRect
            visible: !Player.hasChapters
            color: control.backgroundColor
            anchors.fill: parent
            radius: control.redesign ? VLCStyle.redesign.controlRadius : implicitHeight
            border.width: control.redesign && VLCStyle.redesign.highContrast ? 1 : 0
            border.color: VLCStyle.redesign.border
        }

        Repeater {
            id: seekpointsRptr

            anchors.left: parent.left
            anchors.right: parent.right
            height: control.barHeight
            visible: Player.hasChapters

            model: Player.chapters
            Item {
                Rectangle {
                    id: seekpointsRect
                    readonly property real startPosition: model.startPosition ??  0.0
                    readonly property real endPosition: model.endPosition ?? 1.0

                    readonly property int _currentChapter: {
                        if (control.visualPosition < seekpointsRect.startPosition)
                            return 1
                        else if (control.visualPosition > seekpointsRect.endPosition)
                            return -1
                        return 0
                    }
                    on_CurrentChapterChanged: {
                        if(_hovered)
                            control._currentChapterHovered = _currentChapter === 0
                    }

                    readonly property bool _hovered: hoverHandler.hovered &&
                                            (hoverHandler.point.position.x > x && hoverHandler.point.position.x < x+width)

                    color: _currentChapter < 0 ? control.progressColor : control.backgroundColor
                    width: sliderRect.width * seekpointsRect.endPosition - x - control._seekPointsDistance
                    x: sliderRect.width * seekpointsRect.startPosition

                    Rectangle {
                        id: progressRepRect
                        anchors.left: parent.left
                        anchors.top: parent.top
                        anchors.bottom: parent.bottom
                        radius: parent.radius

                        width: sliderRect.width * control.visualPosition - parent.x - control._seekPointsDistance
                        visible: parent._currentChapter === 0
                        color: control.progressColor

                        // We use dynamic mutability group because time interpolation
                        // may induce rapid change:
                        // TODO: Do not use `Binding` when minimum Qt is 6.12:
                        Binding {
                            target: progressRepRect
                            property: "mutabilityGroup"
                            when: (progressRepRect.mutabilityGroup !== undefined)
                            value: (Player.playingState === Player.PLAYING_STATE_PLAYING) ? Item.DynamicMutabilityGroup
                                                                                          : Item.StaticMutabilityGroup
                        }
                    }
                }

                transitions: [
                    Transition {
                        to: "*"
                        SequentialAnimation{
                            PropertyAction { targets: control; property: "_currentChapterHovered" }
                            NumberAnimation {
                                targets: [seekpointsRect, progressRepRect]; properties: "height, y, radius"
                                duration: VLCStyle.duration_short; easing.type: Easing.InSine
                            }
                        }
                    }
                ]

                states:[
                    State {
                        name: "visible"
                        // (VLC Redesign: the seek bar is named as a target, the form of
                        // before. It is the root of the file, another component than this
                        // delegate, and Qt 6.8 refuses VideoLAN's form of 2026-12 there,
                        // control._currentChapterHovered: "Cannot assign to non-existent
                        // property", at each chapter the pointer went over)
                        PropertyChanges {
                            target: control
                            _currentChapterHovered: seekpointsRect._currentChapter === 0 ? false : control._currentChapterHovered
                        }
                        PropertyChanges {
                            seekpointsRect.height: control.barHeight
                            seekpointsRect.y: 0
                            seekpointsRect.radius: control._seekPointsRadius
                        }
                    },
                    State {
                        name: "visibleLarge"
                        PropertyChanges {
                            target: control
                            _currentChapterHovered: seekpointsRect._currentChapter === 0 ? true : control._currentChapterHovered
                        }
                        PropertyChanges {
                            seekpointsRect.height: control._scaledBarHeight
                            seekpointsRect.y: control._scaledY
                            seekpointsRect.radius: control._scaledSeekPointsRadius
                        }
                    }
                ]

                state: (seekpointsRect._hovered || (seekpointsRect._currentChapter === 0 && fsm._state === fsm.fsmHeld))
                       ? "visibleLarge"
                       : "visible"
            }
        }

        // Where the lines of the subtitle shown are (from its file: a file
        // added, found next to the video or online), still to come: under
        // the played part, clipped at its end. Painted once per width (the
        // clip moves, the marks stay); none for a stream that can't seek
        Item {
            id: subtitleCuesClip

            readonly property real inset: control.redesign ? VLCStyle.redesign.seekInset : 0

            x: Math.max(inset, progressRect.x + progressRect.width)
            width: Math.max(0, parent.width - inset - x)
            height: parent.height
            clip: true
            visible: subtitleCues.ready

            SubtitleCues {
                id: subtitleCues

                // the bar's time runs over the same width as its fill
                x: subtitleCuesClip.inset - subtitleCuesClip.x
                width: Math.max(0, subtitleCuesClip.parent.width - subtitleCuesClip.inset * 2)
                height: VLCStyle.dp(4, VLCStyle.scale)
                y: Math.round((subtitleCuesClip.height - height) / 2)

                player: Player
                active: control.redesign && MainCtx.seekSubtitleCues && control.visible
                        && Player.seekable && Player.length.valid()
                // Dark/FG/A3 of the design (#5A5A59 in the light theme)
                color: VLCStyle.redesign.highContrast ? VLCStyle.redesign.textPrimary
                       : (control.Theme.palette?.isDark ?? VLCStyle.darkPalette.isDark) ? VLCStyle.redesign._tint("#6B6B6B", true)
                                                                                 : VLCStyle.redesign._tint("#5A5A59", false)
                minimumWidth: VLCStyle.dp(1, VLCStyle.scale)
                // closer lines are one mark
                mergeDistance: VLCStyle.dp(2, VLCStyle.scale)
            }
        }

        Rectangle {
            id: progressRect
            x: control.redesign ? VLCStyle.redesign.seekInset : 0
            y: control.redesign ? VLCStyle.redesign.seekInset : 0
            width: control.visualPosition * Math.max(0, parent.width - x * 2)
            visible: !Player.hasChapters
            color: control.progressColor
            height: control.barHeight - y * 2
            radius: control.redesign ? VLCStyle.redesign.controlRadius - VLCStyle.redesign.seekInset : control._seekPointsRadius

            // We use dynamic mutability group because time interpolation
            // may induce rapid change:
            // TODO: Do not use `Binding` when minimum Qt is 6.12:
            Binding {
                target: progressRect
                property: "mutabilityGroup"
                when: (progressRect.mutabilityGroup !== undefined)
                value: (Player.playingState === Player.PLAYING_STATE_PLAYING) ? Item.DynamicMutabilityGroup
                                                                              : Item.StaticMutabilityGroup
            }
        }

        Rectangle {
            id: bufferRect
            property int bufferAnimWidth: VLCStyle.dp(100, VLCStyle.scale)
            property int bufferAnimPosition: 0
            property int bufferFrames: 1000
            property alias animateLoading: loadingAnim.running
            property bool display: false
            property bool buffering: Player.buffering > 0 && Player.buffering < 1

            height: control.barHeight
            opacity: 0.4
            color: control.Theme.fg.neutral //FIXME buffer color ?
            radius: control.barHeight

            // TODO: Do not use `Binding` when minimum Qt is 6.12:
            Binding {
                target: bufferRect
                property: "mutabilityGroup"
                when: bufferRect.mutabilityGroup !== undefined
                value: bufferRect.buffering ? Item.DynamicMutabilityGroup
                                            : Item.StaticMutabilityGroup
            }

            Timer {
                id: bufferingTimer
                interval: VLCStyle.duration_humanMoment
                repeat: false
                running: false
                onTriggered: {
                    bufferRect.display = true
                }
            }

            onBufferingChanged: {
                if(buffering)
                {
                    bufferingTimer.start()
                }
                else
                {
                    bufferingTimer.stop()
                    bufferRect.display = false
                }
            }

            states: [
                State {
                    name: "hidden"
                    when: !control.visible
                    PropertyChanges {
                        bufferRect.width: bufferRect.bufferAnimWidth
                        bufferRect.visible: false
                        bufferRect.x: 0
                        bufferRect.animateLoading: false
                    }
                },
                // nothing plays (the bar kept shown): nothing loads, no
                // animation (it redrew the window all the time)
                State {
                    name: "nothing plays"
                    when: control.visible && !Player.isStarted
                    PropertyChanges {
                        target: bufferRect
                        width: bufferAnimWidth
                        visible: false
                        x: 0
                        animateLoading: false
                    }
                },
                State {
                    name: "buffering not started"
                    when: control.visible && Player.isStarted && Player.buffering === 0
                    PropertyChanges {
                        bufferRect.width: bufferRect.bufferAnimWidth
                        bufferRect.visible: true
                        bufferRect.x: (bufferRect.bufferAnimPosition / bufferRect.bufferFrames) * (bufferRect.parent.width - bufferRect.bufferAnimWidth)
                        bufferRect.animateLoading: true
                    }
                },
                State {
                    name: "time to start playing known"
                    when: control.visible && bufferRect.display
                    PropertyChanges {
                        bufferRect.width: Player.buffering * bufferRect.parent.width
                        bufferRect.visible: true
                        bufferRect.x: 0
                        bufferRect.animateLoading: false
                    }
                },
                State {
                    name: "playing from buffer"
                    when: control.visible && !bufferRect.display
                    PropertyChanges {
                        bufferRect.width: Player.buffering * bufferRect.parent.width
                        bufferRect.visible: false
                        bufferRect.x: 0
                        bufferRect.animateLoading: false
                    }
                }
            ]

            SequentialAnimation on bufferAnimPosition {
                id: loadingAnim
                running: bufferRect.animateLoading
                loops: Animation.Infinite
                PropertyAnimation {
                    from: 0.0
                    to: bufferRect.bufferFrames
                    duration: VLCStyle.durationSliderBouncing
                    easing.type: "OutBounce"
                }
                PauseAnimation {
                    duration: VLCStyle.duration_veryLong
                }
                PropertyAnimation {
                    from: bufferRect.bufferFrames
                    to: 0.0
                    duration: VLCStyle.durationSliderBouncing
                    easing.type: "OutBounce"
                }
                PauseAnimation {
                    duration: VLCStyle.duration_veryLong
                }
            }
        }

        // A ruler of the time over the bar, its fill and its chapters (#371,
        // "Show a time scale on the seek bar", off by default), under the
        // handle: only in a bar as tall as the player's (the thin bar of the
        // mini player has no room for it) and for a media that can seek.
        // While the setting is off none of its items exist. It never
        // mirrors: the bar does not (above)
        Item {
            id: timeScaleClip

            readonly property real inset: VLCStyle.redesign.seekInset
            readonly property bool dark: control.Theme.palette?.isDark ?? VLCStyle.darkPalette.isDark
            // in a high contrast theme the played part has the highlight
            // colour, where the colour of the text may not read: the scale
            // then shows ahead of the played part only, as the subtitle
            // marks do
            readonly property real start: VLCStyle.redesign.highContrast
                                          ? Math.max(inset, progressRect.x + progressRect.width) : inset

            x: start
            y: inset
            width: Math.max(0, parent.width - inset - x)
            height: Math.max(0, control.barHeight - inset * 2)
            clip: VLCStyle.redesign.highContrast

            Loader {
                // the bar's time runs over the same width as its fill
                x: timeScaleClip.inset - timeScaleClip.x
                width: Math.max(0, timeScaleClip.parent.width - timeScaleClip.inset * 2)
                height: timeScaleClip.height
                active: control.redesign && control.timeScaleAllowed && MainCtx.seekTimeScale
                        && control.barHeight >= VLCStyle.redesign.seekHeight
                        && Player.seekable && Player.length.valid()

                sourceComponent: SeekTimeScale {
                    // (to the millisecond: whole seconds would put the ticks of a
                    // short clip beside the place the fill reaches at their time)
                    lengthSeconds: Player.length.toMilliseconds() / 1000
                    // the greys of the design, each with its own of the
                    // light theme: the ticks as the hints, the times as
                    // the secondary text
                    tickColor: VLCStyle.redesign.highContrast ? VLCStyle.redesign.textPrimary
                               : VLCStyle.redesign.color("#6B6B6B", undefined, timeScaleClip.dark)
                    labelColor: VLCStyle.redesign.highContrast ? VLCStyle.redesign.textPrimary
                                : VLCStyle.redesign.color("#969696", undefined, timeScaleClip.dark)
                    fontFamily: VLCStyle.redesign.fontFamily
                    fontPixelSize: VLCStyle.dp(9, VLCStyle.scale)
                    tickWidth: Math.max(1, VLCStyle.dp(1, VLCStyle.scale))
                    tickHeight: VLCStyle.dp(3, VLCStyle.scale)
                    labelledTickHeight: VLCStyle.dp(6, VLCStyle.scale)
                    edge: VLCStyle.redesign.controlRadius - VLCStyle.redesign.seekInset
                    tickDistance: VLCStyle.dp(6, VLCStyle.scale)
                    labelDistance: VLCStyle.dp(16, VLCStyle.scale)
                }
            }
        }
    }

    Rectangle {
        id: sliderHandle

        property int _size: control.redesign ? VLCStyle.redesign.seekHandleWidth : control.barHeight * 3

        x: control.redesign ? Helpers.clamp(control.visualPosition * control.availableWidth - width / 2, 0, control.availableWidth - width) : (control.visualPosition * control.availableWidth) - width / 2
        y: (control.barHeight - height) / 2

        implicitWidth: sliderHandle._size
        implicitHeight: control.redesign ? control.barHeight - VLCStyle.redesign.seekInset * 2 : sliderHandle._size
        radius: control.redesign ? VLCStyle.redesign.controlRadius : VLCStyle.margin_small
        color: control.redesign && VLCStyle.redesign.highContrast ? VLCStyle.redesign.highlightedText
               : control.redesign ? VLCStyle.redesign.color(VLCStyle.redesign.accent, control.Theme.fg.primary, control.Theme.palette?.isDark ?? VLCStyle.darkPalette.isDark)
                                  : control.Theme.fg.primary
        border.width: control.redesign && VLCStyle.redesign.highContrast ? 1 : 0
        border.color: VLCStyle.redesign.accent

        // We use dynamic mutability group because time interpolation
        // may induce rapid change:
        // TODO: Do not use `Binding` when minimum Qt is 6.12:
        Binding {
            target: sliderHandle
            property: "mutabilityGroup"
            when: (sliderHandle.mutabilityGroup !== undefined)
            value: (Player.playingState === Player.PLAYING_STATE_PLAYING) ? Item.DynamicMutabilityGroup
                                                                          : Item.StaticMutabilityGroup
        }

        transitions: [
            Transition {
                to: "hidden"
                SequentialAnimation {
                    NumberAnimation {
                        target: sliderHandle; properties: "implicitWidth,implicitHeight"
                        to: 0
                        duration: VLCStyle.duration_short; easing.type: Easing.OutSine
                    }
                    PropertyAction { target: sliderHandle; property: "visible"; value: false; }
                }
            },
            Transition {
                to: "visible"
                SequentialAnimation {
                    PropertyAction { target: sliderHandle; property: "visible"; value: true; }
                    NumberAnimation {
                        target: sliderHandle; properties: "implicitWidth,implicitHeight"
                        to: sliderHandle._size
                        duration: VLCStyle.duration_short; easing.type: Easing.InSine
                    }
                }
            },
            Transition {
                to: "visibleLarge"
                SequentialAnimation {
                    PropertyAction { target: sliderHandle; property: "visible"; value: true; }
                    NumberAnimation {
                        target: sliderHandle; properties: "implicitWidth,implicitHeight"
                        to: sliderHandle._size * (0.8 * control._hoveredScalingFactor)
                        duration: VLCStyle.duration_short; easing.type: Easing.InSine
                    }
                }
            }
        ]

        visible: !control.redesign || control.enabled

        state: control.redesign ? "" : (hoverHandler.hovered || control.visualFocus)
               ? ((control._currentChapterHovered || (Player.hasChapters && fsm._state === fsm.fsmHeld)) ? "visibleLarge" : "visible")
               : "hidden"
    }
}
