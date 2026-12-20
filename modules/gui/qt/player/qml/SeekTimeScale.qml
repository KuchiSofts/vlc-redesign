/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
import QtQuick

// A ruler of the media's time inside the seek bar (#371, the setting "Show a
// time scale on the seek bar", off by default): ticks along the top edge and
// the time under the labelled ones, the steps as fine as the length of the
// media and the width of the bar allow. Laid over the width the bar's fill
// runs over, so a time is under its tick where the fill ends at that time.
// It takes no input and follows neither the position nor the playing time:
// nothing here changes while a media plays. (No import of the player: the
// seek bar passes the length, the colours and the sizes in.)
Item {
    id: root

    // length of the media in seconds; nothing is drawn for 0 or less
    property real lengthSeconds: 0

    property color tickColor: "#6B6B6B"
    property color labelColor: "#969696"
    property string fontFamily
    property real fontPixelSize: 9

    property real tickWidth: 1
    property real tickHeight: 3
    property real labelledTickHeight: 6
    // pixels kept free at both ends (the rounded corners of the bar)
    property real edge: 4
    // least pixels between two ticks
    property real tickDistance: 6
    // least free pixels between two labels
    property real labelDistance: 16
    // (a guard: a bar wider than any screen)
    readonly property int maximumTicks: 400

    // hours shown from one hour up ("1:05:00"): "1:05" alone reads as
    // minutes and seconds
    readonly property bool _hours: lengthSeconds >= 3600
    readonly property var _steps: scaleSteps(lengthSeconds, width, _widest.advanceWidth, labelDistance,
                                             tickDistance, maximumTicks)
    readonly property int _labelStep: _steps[0]
    readonly property int _tickStep: _steps[1]
    readonly property real _perSecond: lengthSeconds > 0 ? width / lengthSeconds : 0

    // The seconds between two labels and between two ticks, [0, 0] for no
    // scale. The label step is the smallest round step whose labels, each
    // labelWidth wide, keep labelGap free between them; the tick step is the
    // largest round step that divides it and keeps tickGap between ticks
    // (the label step itself when none does, or when the ticks would be more
    // than maximumCount). Plain JavaScript, nothing of Qt: tested as it is
    // (extras/juxtopposed/seek-time-scale-test.mjs).
    function scaleSteps(lengthSeconds: real, widthPixels: real, labelWidth: real, labelGap: real,
                        tickGap: real, maximumCount: int): var {
        const ladder = [1, 2, 5, 10, 15, 30, 60, 120, 300, 600, 900, 1800, 3600, 7200, 10800, 21600, 43200, 86400]
        if (!(lengthSeconds > 0) || !(widthPixels > 0) || !(labelWidth > 0))
            return [0, 0]
        const perSecond = widthPixels / lengthSeconds
        let labelStep = 0
        for (let i = 0; i < ladder.length && labelStep === 0; ++i) {
            if (ladder[i] * perSecond >= labelWidth + labelGap)
                labelStep = ladder[i]
        }
        // longer than the ladder reaches: whole days, doubled
        for (let days = 2; labelStep === 0 && days <= 4096; days *= 2) {
            if (days * 86400 * perSecond >= labelWidth + labelGap)
                labelStep = days * 86400
        }
        // no step with a label inside the bar: no scale
        if (labelStep === 0 || labelStep >= lengthSeconds)
            return [0, 0]
        let tickStep = labelStep
        for (let i = ladder.length - 1; i >= 0; --i) {
            const step = ladder[i]
            if (step < labelStep && labelStep % step === 0 && step * perSecond >= tickGap
                    && lengthSeconds / step <= maximumCount) {
                tickStep = step
                break
            }
        }
        return [labelStep, tickStep]
    }

    // "0:10", "12:00"; with hours "0:05:00", "1:35:00"
    function label(seconds: int, hours: bool): string {
        const two = number => (number < 10 ? "0" : "") + number
        const s = seconds % 60
        if (!hours)
            return Math.floor(seconds / 60) + ":" + two(s)
        return Math.floor(seconds / 3600) + ":" + two(Math.floor(seconds / 60) % 60) + ":" + two(s)
    }

    // the labels are spaced for the widest of them: the last one, its
    // digits taken as zeros (a wide digit; and the width then changes with
    // the count of the digits only, not with every second of a length
    // that grows)
    TextMetrics {
        id: _widest

        font.family: root.fontFamily
        font.pixelSize: root.fontPixelSize
        text: root.label(Math.max(0, Math.floor(root.lengthSeconds)), root._hours).replace(/[0-9]/g, "0")
    }

    // the ticks, one every tick step; none at the start and none at the end
    Repeater {
        model: root._tickStep > 0 ? Math.max(0, Math.ceil(root.lengthSeconds / root._tickStep) - 1) : 0

        delegate: Rectangle {
            required property int index

            readonly property int seconds: (index + 1) * root._tickStep
            readonly property real middle: seconds * root._perSecond

            x: Math.round(middle - width / 2)
            width: root.tickWidth
            height: seconds % root._labelStep === 0 ? root.labelledTickHeight : root.tickHeight
            visible: middle >= root.edge && middle <= root.width - root.edge
            color: root.tickColor
        }
    }

    // the times, each centred under its tick; one that would reach an end
    // of the bar is left out
    Repeater {
        model: root._labelStep > 0 ? Math.max(0, Math.ceil(root.lengthSeconds / root._labelStep) - 1) : 0

        delegate: Text {
            required property int index

            readonly property int seconds: (index + 1) * root._labelStep
            readonly property real middle: seconds * root._perSecond

            x: Math.round(middle - width / 2)
            y: root.height - height
            visible: x >= root.edge && x + width <= root.width - root.edge
            text: root.label(seconds, root._hours)
            textFormat: Text.PlainText
            // (a picture of the bar's time, which the bar itself tells assistive tools)
            Accessible.ignored: true
            color: root.labelColor
            font.family: root.fontFamily
            font.pixelSize: root.fontPixelSize
        }
    }
}
