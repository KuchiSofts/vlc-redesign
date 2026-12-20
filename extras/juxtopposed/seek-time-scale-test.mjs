// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later
import assert from "node:assert/strict"
import { readFileSync } from "node:fs"

// The steps of the seek bar's time scale (#371) and its labels, run as the
// QML has them, with plain numbers. What the bar draws with them (the ticks,
// the fonts, the colours, the setting) still needs Qt Quick.
const source = readFileSync(new URL("../../modules/gui/qt/player/qml/SeekTimeScale.qml", import.meta.url), "utf8")
    .replace(/\r/g, "")

function extract(name, parameters) {
    const found = source.match(new RegExp("^    function " + name + "\\([^)]*\\): \\w+ \\{\\n([\\s\\S]*?)^    \\}", "m"))
    assert.ok(found, name + " must be defined in SeekTimeScale.qml")
    return new Function(...parameters, found[1])
}

const scaleSteps = extract("scaleSteps", ["lengthSeconds", "widthPixels", "labelWidth", "labelGap", "tickGap",
                                          "maximumCount"])
const label = extract("label", ["seconds", "hours"])

// widths of the widest label as Qt Quick measures them in Inter at 9 px (the
// font and the size of the player's bar at 100 %): 20 for "0:00", 26 for
// "00:00", 34 for "0:00:00", 40 for "00:00:00"; the gaps as the bar passes them
const gap = 16, tick = 6, most = 400
const steps = (length, width, labelWidth) => scaleSteps(length, width, labelWidth, gap, tick, most)

// the three videos of the request, in the player's bar of a 1280 px window
// (530 px, 2 px of inset at both ends)
assert.deepEqual(steps(120, 526, 20), [10, 5])       // 2 min: a time every 10 s
assert.deepEqual(steps(1200, 526, 26), [120, 60])    // 20 min: a tick every minute
assert.deepEqual(steps(7200, 526, 34), [900, 300])   // 2 h: a tick every 5 minutes

// a wider bar is finer, a narrower one coarser
assert.deepEqual(steps(120, 1496, 20), [5, 1])
assert.deepEqual(steps(120, 296, 20), [15, 5])
assert.deepEqual(steps(7200, 1496, 34), [300, 60])
assert.deepEqual(steps(36000, 526, 40), [7200, 3600])

// nothing to draw
assert.deepEqual(steps(0, 526, 20), [0, 0])
assert.deepEqual(steps(-5, 526, 20), [0, 0])
assert.deepEqual(steps(NaN, 526, 20), [0, 0])
assert.deepEqual(steps(120, 0, 20), [0, 0])
assert.deepEqual(steps(120, 526, 0), [0, 0])
// a clip too short for one label inside the bar
assert.deepEqual(steps(1, 526, 20), [0, 0])
// a bar too narrow for one label
assert.deepEqual(steps(120, 30, 20), [0, 0])

// longer than a day, longer than the ladder
assert.deepEqual(steps(3 * 86400, 526, 40), [43200, 21600])
assert.deepEqual(steps(30 * 86400, 296, 46), [8 * 86400, 86400])

// the ticks never pass the guard: the labelled ones alone then
assert.deepEqual(scaleSteps(7200, 4000, 34, gap, tick, 40), [120, 120])

// for every length and width: the label step holds its labels apart, the
// tick step divides it, keeps its distance and stays under the guard
for (const length of [3, 7, 7.4, 30, 45, 59.94, 61, 119, 119.5, 120, 600, 1199, 1200, 2700, 3599, 3600, 5400, 7200, 9000, 36000,
                      86399, 86400, 86400.5, 200000, 5000000]) {
    for (let width = 40; width <= 4000; width += 37) {
        const labelWidth = length >= 360000 ? 46 : length >= 36000 ? 40 : length >= 3600 ? 34 : length >= 600 ? 26 : 20
        const [labelStep, tickStep] = steps(length, width, labelWidth)
        const context = `${length} s over ${width} px`
        if (labelStep === 0) {
            assert.equal(tickStep, 0, context)
            continue
        }
        const perSecond = width / length
        assert.ok(labelStep < length, context)
        assert.ok(labelStep * perSecond >= labelWidth + gap, context)
        assert.ok(tickStep > 0 && tickStep <= labelStep && labelStep % tickStep === 0, context)
        if (tickStep < labelStep) {
            assert.ok(tickStep * perSecond >= tick, context)
            assert.ok(length / tickStep <= most, context)
        }
        assert.ok(Number.isInteger(labelStep) && Number.isInteger(tickStep), context)
    }
}

// the times: minutes and seconds, hours from one hour up
assert.equal(label(5, false), "0:05")
assert.equal(label(10, false), "0:10")
assert.equal(label(600, false), "10:00")
assert.equal(label(3599, false), "59:59")
assert.equal(label(300, true), "0:05:00")
assert.equal(label(3900, true), "1:05:00")
assert.equal(label(36000, true), "10:00:00")
assert.equal(label(691200, true), "192:00:00")

console.log("seek-time-scale: ok")
