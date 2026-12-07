/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import VLC.Dialogs
import VLC.MainInterface
import VLC.Style

// The element rules of the custom theme (MainCtx.paletteElementRules), applied
// to the interface: every item under `scope` a rule's selector names gets the
// rule's properties, each through one Binding that gives the property back to
// the interface when the rule goes (another theme, the rule edited, Original).
// Items made later (a page opened, a list scrolled) are told by a watcher of
// the interface (ThemeItemWatcher), which looks at a frame in which elements
// came or left: the rules are matched again for what changed and nothing
// else, and an interface whose elements stay the same ones costs nothing.
//
// A selector, as in CSS: steps separated by a space (inside, at any depth) or
// " > " (directly inside); a step is an element's QML type (PlayButton, Text)
// or its object name (#name), with :nth(n) (the n-th of its type in what
// holds it, from 1, a list's rows not counted: rows come and go) or :index(n)
// (the row n of a list, from 0; with :nth(n), the n-th of its type in that
// row, for two lists in one place), and the states it must be in for the
// rule to hold: :hover, :pressed, :focus, :checked, :selected, :disabled (on what
// reacts to the pointer and the keys: a button, a row, a field):
//
//   PlayButton { scale: 1.2; }                              every play button
//   Sidebar SideNavigationDelegate:index(2) Label { ... }   one label of one row
//   SideNavigationDelegate:hover Label { color: #fff; }     a row's label, the pointer on the row
//   #settingsContent > Column:nth(1) { opacity: 0.95; }
//
// uniqueSelector(item) writes one that names a single element (Pick);
// matching(selector) gives the elements a selector names (the editor shows
// them); typeNames() and propertiesOf() feed its completion.
//
// A theme is a file people share. A rule sets only what a look is made of
// (MainCtx.paletteRuleProperties: colors, sizes, places, fonts, an icon),
// never what an element does or holds, and only as a number, a yes or no, a
// color, the name of a font, or an icon's picture: one of VLC's own by its
// name, icon(play), or one written in the theme itself as a PNG,
// url(data:image/png;base64,...). Never a text, an address or a file: a theme
// cannot make the interface load anything.
// A value: a number ("12", "12px": pixels of the design, scaled as the
// interface is; "90%": 0.9), true or false, a color.
Item {
    id: root

    property Item scope: null
    // never styled nor listed: the theme editor's own layers over the interface
    property var skip: []

    // The item whose children are the window's layers (the interface, what
    // is shown over it): no rule is given to it, nor puts one of them over
    // another (z). And the ones a rule is not given either, what is in them
    // apart: what a notice of VLC takes its place from.
    property Item layers: null
    property var fixed: []
    readonly property var rules: MainCtx.paletteElementRules
    property string _applied: ""
    // the rules read once for each change: [{ steps, properties, stated,
    // order }], and the ones an element can be given, by what their last
    // step names (its type, or its name): an element is matched against
    // those alone, not against every rule of the theme
    property var _parsed: []
    // (objects with nothing of their own: a rule may be named "constructor")
    property var _byType: Object.create(null)
    property var _byName: Object.create(null)
    readonly property var _none: []
    // rules were given to elements that came, since MainCtx was last told
    property bool _gave: false
    // The interface as the last pass saw it, a tree of entries beside the
    // items' own: { item, type, name, nth, index, moved, bindings: {
    // "property": Binding }, follows, kids: [entry] }. An item is found again by its
    // place among its parent's children, never by a search (a Map of QML is
    // searched from its start: thousands of items at each pass).
    property var _tree: null
    property bool _told: false
    // the watcher has the interface as seen and tells what changes
    // (interfaceChanged follows): false until the matching that comes after
    // it was put to work
    property bool following: false
    // one of the elements the watcher last saw is still being made: each one
    // is asked before it is given anything (see _walk)
    property bool _careful: false

    // the interface's elements changed, or the rules were matched again:
    // what a selector names may not be what it named (ThemeHighlight)
    signal interfaceChanged()

    visible: false

    Component.onCompleted: VLCStyle.themeStyler = root
    Component.onDestruction: {
        if (VLCStyle.themeStyler === root)
            VLCStyle.themeStyler = null
    }

    function typeOf(item) {
        const type = String(item).split(/[_(]/)[0]
        return type.startsWith("QQuick") ? type.slice(6) : type
    }
    // one of VLC's components (a file of its own), not a plain Item, Text...
    function _isComponent(item) {
        const text = String(item)
        return !text.startsWith("QQuick") && !text.startsWith("QObject")
    }
    function _indexOf(item) {
        let index
        try {
            index = item.index
        } catch (e) {
        }
        return typeof index === "number" && index >= 0 ? index : -1
    }
    function _named(name) {
        return /^[A-Za-z_][A-Za-z0-9_]*$/.test(name)
    }
    function iconNames() {
        return MainCtx.paletteIconNames()
    }

    // ---- selectors
    // "A > B:nth(2) C" as steps: { type or name, nth, index, child (directly
    // inside the step before) }
    function parseSelector(selector) {
        const steps = []
        let child = false
        for (const token of String(selector).replace(/>/g, " > ").trim().split(/\s+/)) {
            if (token === ">") {
                child = true
                continue
            }
            // (as the theme's parser reads a step, RedesignPalette: six digits at most)
            const m = /^(#?[A-Za-z_][A-Za-z0-9_]*)((?::(?:nth|index)\(\d{1,6}\)|:(?:hover|pressed|focus|checked|selected|disabled))*)$/
                .exec(token)
            if (!m)
                return []
            const step = { child: child }
            if (m[1][0] === "#")
                step.name = m[1].slice(1)
            else
                step.type = m[1]
            const nth = /:nth\((\d+)\)/.exec(m[2])
            const index = /:index\((\d+)\)/.exec(m[2])
            if (nth)
                step.nth = parseInt(nth[1])
            if (index)
                step.index = parseInt(index[1])
            // the states the element must be in for the rule to hold (not
            // part of which element it is: see _wanted)
            const states = m[2].match(/:(?:hover|pressed|focus|checked|selected|disabled)/g)
            if (states)
                step.states = states.map(state => state.slice(1))
            steps.push(step)
            child = false
        }
        return steps
    }
    // (an entry's nth: which of its type it is among those of its row, or
    // among those that are no row. ":nth" alone names one that is no row.)
    function _stepMatches(step, entry) {
        if (step.name !== undefined ? entry.name !== step.name : entry.type !== step.type)
            return false
        if (step.index !== undefined ? entry.index !== step.index : step.nth !== undefined && entry.index >= 0)
            return false
        return step.nth === undefined || entry.nth === step.nth
    }
    // which of their type an element's children are: counted apart for each
    // row and for those that are no row
    // (A row its list keeps hidden is counted with the others of its index:
    // where two lists of one type of row share a place and one keeps rows
    // to use again, "T:index(n):nth(k)" can name another row while a kept
    // one has the index n. VLC has no such place.)
    function _countKey(type, index) {
        return index < 0 ? type : type + ":" + index
    }
    // (see ThemeItemWatcher.hidden: a row its list keeps to use again)
    function hidden(item) {
        return watcher.hidden(item)
    }
    // chain: the entries from the scope down to the element (the last one).
    // Each step finds its element going up: "directly inside" on the one
    // just above, "inside" on any above. Every place a step can be at is
    // kept (an outer B can be the one "A > B C" means), a row of yes and no
    // for each step: steps x depth, never more.
    function _matches(steps, chain) {
        const last = steps.length - 1
        const end = chain.length - 1
        if (last < 0 || !_stepMatches(steps[last], chain[end]))
            return false
        if (last === 0)
            return true
        // at[c]: the steps from the current one down match with it on chain[c]
        let at = []
        at[end] = true
        for (let s = last - 1; s >= 0; --s) {
            const above = []
            let any = false
            if (steps[s + 1].child) {
                for (let c = 1; c <= end; ++c) {
                    if (at[c] === true && _stepMatches(steps[s], chain[c - 1])) {
                        above[c - 1] = true
                        any = true
                    }
                }
            } else {
                let below = false
                for (let c = end; c >= 0; --c) {
                    if (below && _stepMatches(steps[s], chain[c])) {
                        above[c] = true
                        any = true
                    }
                    if (at[c] === true)
                        below = true
                }
            }
            if (!any)
                return false
            at = above
        }
        return true
    }

    // every item under the scope with its chain: visit(item, chain) for each
    // (false: not what is inside it). Called for what the editor asks (a
    // pick, a rule shown), never from a binding: it reads every item.
    // A row its list keeps hidden to use again is not one of the interface's
    // elements now (it has the index it had: a second row of that number),
    // and is left out with what is inside it (unless `everything`). It is
    // counted, as when the rules are applied: they are given to it too,
    // ready for when it shows.
    function _fixed(item) {
        return item === root.layers || root.fixed.includes(item)
    }
    function _each(visit, everything) {
        // (notItself: the layer the dialogs are in takes no rule, what is in
        // it does)
        const walk = (item, chain, type, nth, index, notItself) => {
            chain.push({ type: type, name: item.objectName ?? "", nth: nth, index: index })
            if (notItself || visit(item, chain) !== false) {
                const children = item.children
                if (children.length > 0) {
                    const counts = {}
                    for (let i = 0; i < children.length; ++i) {
                        const child = children[i]
                        if (!child)
                            continue
                        const childType = typeOf(child)
                        const childIndex = _indexOf(child)
                        const key = _countKey(childType, childIndex)
                        const childNth = (counts[key] ?? 0) + 1
                        counts[key] = childNth
                        if (root.skip.includes(child))
                            continue
                        // (nor a question VLC asks: no rule is given there)
                        const kind = MainCtx.paletteRuleScope(child)
                        if ((kind & MainCtx.ThemeRulesNone) !== 0
                                || (everything !== true && childIndex >= 0 && watcher.hidden(child)))
                            continue
                        walk(child, chain, childType, childNth, childIndex,
                             (kind & MainCtx.ThemeRulesNotItself) !== 0 || root._fixed(child))
                    }
                }
            }
            chain.pop()
        }
        // (nor the window itself, what everything is in)
        if (scope && !root.skip.includes(scope))
            walk(scope, [], typeOf(scope), 1, -1, true)
    }

    // The elements a selector names now (at most `limit`); with `everything`,
    // all the rule is given to: the rows a list keeps hidden too
    function matching(selector, limit, everything) {
        const steps = parseSelector(selector)
        const found = []
        if (steps.length === 0)
            return found
        const most = limit ?? 200
        _each((item, chain) => {
            if (found.length >= most)
                return false
            if (_matches(steps, chain))
                found.push(item)
            return true
        }, everything)
        return found
    }

    // An element's step: its name when no other in what holds it has the same
    // (in the same row of a list), else its type; with the row it is (a
    // list's) and, when another of its type there would read the same, which
    // of its type it is: among those of its row, or among those that are no
    // row (rows come and go, and it must stay the one it is). A row its list
    // keeps hidden is no other one: it is this row's number left on an
    // object put aside.
    function _stepOf(item) {
        const type = typeOf(item)
        const name = item.objectName ?? ""
        const named = _named(name)
        const index = _indexOf(item)
        let same = 0
        let nth = 0
        let nameTwin = false
        let typeTwin = false
        const parent = item.parent
        if (parent) {
            const children = parent.children
            for (let i = 0; i < children.length; ++i) {
                const other = children[i]
                if (!other)
                    continue
                const alike = typeOf(other) === type
                const otherIndex = _indexOf(other)
                if (alike && otherIndex === index)
                    ++same
                if (other === item) {
                    nth = same
                    continue
                }
                // (one with no row of its own is told apart from every other)
                if (index >= 0 && (otherIndex !== index || watcher.hidden(other)))
                    continue
                if (named && (other.objectName ?? "") === name)
                    nameTwin = true
                if (alike)
                    typeTwin = true
            }
        }
        let step = named && !nameTwin ? "#" + name : type
        if (index >= 0)
            step += ":index(" + index + ")"
        if (step[0] !== "#" && typeTwin && nth > 0)
            step += ":nth(" + nth + ")"
        return step
    }
    // A selector that names this element alone: itself, then what holds it,
    // step by step, until one element is left and one of VLC's components (or
    // a name) is in it: a plain "Text:nth(2)" alone would name another text
    // on the next page
    function uniqueSelector(item) {
        const steps = [_stepOf(item)]
        let selector = steps[0]
        let anchored = selector[0] === "#" || _isComponent(item)
        let above = item.parent
        while (above && above !== scope && steps.length < 16
               && !(anchored && matching(selector, 2).length === 1)) {
            steps.unshift(_stepOf(above))
            anchored = anchored || steps[0][0] === "#" || _isComponent(above)
            selector = steps.join(" > ")
            above = above.parent
        }
        return selector
    }
    // Every element of its kind: its type, a plain one (Text, Rectangle...)
    // inside the component it is part of
    function kindSelector(item) {
        const type = typeOf(item)
        if (_isComponent(item))
            return type
        for (let above = item.parent; above && above !== scope; above = above.parent) {
            if (_isComponent(above))
                return typeOf(above) + " " + type
        }
        return type
    }

    // The types (and names) of the elements of the interface now, for the
    // code view's completion
    function typeNames() {
        const names = new Set()
        _each((item, chain) => {
            const entry = chain[chain.length - 1]
            if (entry.type !== "Item")
                names.add(entry.type)
            if (_named(entry.name))
                names.add("#" + entry.name)
            return true
        })
        return Array.from(names).sort()
    }

    // What a theme can set of an element: what its look is made of (the
    // parser's list, RedesignPalette::elementProperties). Never what an
    // element does or holds (checked, value, text...): a rule that set those
    // would act on VLC, and a shared theme must not.
    readonly property var _offered: MainCtx.paletteRuleProperties()
    readonly property var _offeredSet: {
        const set = {}
        for (const name of _offered)
            set[name] = true
        return set
    }
    function written(value) {
        if (typeof value === "number")
            return String(Math.round(value * 100) / 100)
        if (value !== null && typeof value === "object" && value.r !== undefined) {
            // "#aarrggbb" as CSS writes it: "#rrggbbaa"
            const s = String(value)
            return s.length === 9 ? "#" + s.slice(3) + s.slice(1, 3) : s
        }
        return String(value)
    }
    function _isColor(value) {
        return value !== null && typeof value === "object" && value.r !== undefined && value.hsvHue !== undefined
    }
    // { "property": value }; kinds, when given, gets { "property": "number" |
    // "boolean" | "color" | "font" | "icon" }
    function valuesOf(item, kinds) {
        const values = {}
        for (const name of _offered) {
            let value
            try {
                const dot = name.indexOf(".")
                value = dot > 0 ? item[name.slice(0, dot)][name.slice(dot + 1)] : item[name]
            } catch (e) {
                continue
            }
            if (value === undefined || value === null)
                continue
            let kind = typeof value
            if (name === "source") {
                // an icon of VLC's (an Image drawn from its own files): by its
                // name, and its state when it is not the plain one
                const icon = /^qrc:\/+redesign\/icons\/([A-Za-z0-9-]+)\/([A-Za-z0-9-]+)\.svg$/.exec(String(value))
                if (item.sourceSize === undefined || !icon)
                    continue
                value = icon[2] === "default" ? "icon(" + icon[1] + ")" : "icon(" + icon[1] + "/" + icon[2] + ")"
                kind = "icon"
            } else if (_isColor(value)) {
                kind = "color"
            } else if (kind === "string" && name === "font.family") {
                kind = "font"
            } else if (kind !== "number" && kind !== "boolean") {
                continue
            }
            // (what the element only tells, a read-only property of the same
            // name as one a theme sets: nothing to offer)
            if (!MainCtx.paletteWritable(item, name))
                continue
            values[name] = written(value)
            // (what Qt names, by its name)
            const named = _namedValues[name]
            if (named !== undefined) {
                for (const key in named) {
                    if (named[key] === value)
                        values[name] = key
                }
            }
            if (kinds)
                kinds[name] = kind
        }
        return values
    }
    // the names a property's values have, when Qt names them ("AlignLeft"...)
    function valueNames(property) {
        const named = _namedValues[property]
        return named !== undefined ? Object.keys(named) : []
    }
    function propertiesOf(selector) {
        const items = matching(selector, 1)
        if (items.length === 0)
            return []
        const kinds = {}
        const values = valuesOf(items[0], kinds)
        // (a rule with a state gives no place: see _wanted)
        const parsed = parseSelector(selector)
        const stated = parsed !== null && parsed.some(step => step.states !== undefined)
        return Object.keys(values).filter(name => !stated || (name !== "x" && name !== "y"))
            .map(name => ({ name: name, value: values[name], kind: kinds[name] }))
    }

    // ---- the rules applied
    // The value a rule's text gives a property, by what the property holds
    // now; undefined for what a theme may not set (a text other than a font's
    // name, an address, an object) or cannot be read
    function _value(text, current, name, item) {
        const t = String(text).trim()
        if (name === "source") {
            // an icon's picture: one of VLC's own, or a PNG written in the
            // theme (never a file's or a site's address). The PNG is drawn by
            // VLC's own provider (image://themeicon), which checks it again.
            if (item.sourceSize === undefined)
                return undefined
            const icon = /^icon\(\s*([A-Za-z0-9][A-Za-z0-9-]*)(?:\/([A-Za-z0-9][A-Za-z0-9-]*))?\s*\)$/.exec(t)
            if (icon) {
                const state = icon[2] ?? "default"
                return MainCtx.paletteIconExists(icon[1], state)
                       ? "qrc:///redesign/icons/" + icon[1] + "/" + state + ".svg" : undefined
            }
            const data = /^(?:url\(\s*)?["']?data:image\/png;base64,([A-Za-z0-9+\/=]+)["']?(?:\s*\))?$/.exec(t)
            if (!data || data[1].length > 130000)
                return undefined
            return "image://themeicon/" + data[1].replace(/\+/g, "-").replace(/\//g, "_").replace(/=+$/, "")
        }
        if (typeof current === "number") {
            // (what Qt names: by its name, or its number among the ones it has)
            const named = _namedValues[name]
            if (named !== undefined) {
                const number = named[t] !== undefined ? named[t] : parseInt(t)
                return Object.values(named).includes(number) ? number : undefined
            }
            const number = t.endsWith("%") ? parseFloat(t) / 100
                         : t.endsWith("px") ? VLCStyle.dp(parseFloat(t), VLCStyle.scale) : parseFloat(t)
            return isFinite(number) ? _clamped(name, number, item) : undefined
        }
        if (typeof current === "boolean") {
            const on = ["true", "on", "yes", "1"].includes(t.toLowerCase())
            // (a theme hides what it does not want; what VLC itself keeps
            // hidden is not a theme's to show)
            return name === "visible" && on ? undefined : on
        }
        // a color ("#rrggbbaa" as CSS writes it: the alpha last)
        if (_isColor(current)) {
            try {
                return Qt.color(t.length === 9 && t[0] === "#" ? "#" + t.slice(7, 9) + t.slice(1, 7) : t)
            } catch (e) {
                return undefined
            }
        }
        if (typeof current === "string" && name === "font.family")
            return t.replace(/^["']|["']$/g, "").slice(0, 64)
        return undefined
    }

    // The properties whose values Qt names (a theme writes the name)
    readonly property var _namedValues: ({
        "elide": { "ElideLeft": Text.ElideLeft, "ElideRight": Text.ElideRight, "ElideMiddle": Text.ElideMiddle,
                   "ElideNone": Text.ElideNone },
        "wrapMode": { "NoWrap": Text.NoWrap, "WordWrap": Text.WordWrap, "WrapAnywhere": Text.WrapAnywhere,
                      "Wrap": Text.Wrap },
        "horizontalAlignment": { "AlignLeft": Text.AlignLeft, "AlignRight": Text.AlignRight,
                                 "AlignHCenter": Text.AlignHCenter, "AlignJustify": Text.AlignJustify },
        "verticalAlignment": { "AlignTop": Text.AlignTop, "AlignBottom": Text.AlignBottom,
                               "AlignVCenter": Text.AlignVCenter },
        "font.capitalization": { "MixedCase": Font.MixedCase, "AllUppercase": Font.AllUppercase,
                                 "AllLowercase": Font.AllLowercase, "SmallCaps": Font.SmallCaps,
                                 "Capitalize": Font.Capitalize }
    })

    // A number kept within what an interface is made of, each kind by what
    // it is: no size of a million pixels, no text of none, no size or gap
    // below nothing (a list whose rows overlap by more than they are tall
    // makes every row it has), no element drawn twenty times its size over
    // the others. What is still too much for a computer is the guard's to
    // catch (MainCtx.paletteRulesOff).
    readonly property var _limits: ({
        "opacity": [0, 1], "scale": [0.25, 4], "rotation": [-360, 360], "z": [-100, 100],
        "font.letterSpacing": [-64, 256], "font.wordSpacing": [-64, 256], "lineHeight": [0.1, 400],
        "width": [0, 4096], "height": [0, 4096], "implicitWidth": [0, 4096], "implicitHeight": [0, 4096],
        "icon.width": [0, 1024], "icon.height": [0, 1024],
        "radius": [0, 2048], "topLeftRadius": [0, 2048], "topRightRadius": [0, 2048],
        "bottomLeftRadius": [0, 2048], "bottomRightRadius": [0, 2048], "border.width": [0, 256],
        "spacing": [0, 512], "rowSpacing": [0, 512], "columnSpacing": [0, 512]
    })
    readonly property var _sizes: ["width", "height", "implicitWidth", "implicitHeight"]
    function _clamped(name, number, item) {
        if (name === "font.pixelSize")
            return Math.max(1, Math.min(400, Math.round(number)))
        if (name === "font.weight")
            return Math.max(1, Math.min(1000, Math.round(number)))
        const limits = _limits[name]
        if (limits !== undefined) {
            // (a picture is drawn at its element's size: no larger than the
            // providers' own ceiling, ThemeIconProvider)
            const picture = _sizes.includes(name) && item && item.sourceSize !== undefined
            return Math.max(limits[0], Math.min(picture ? 1024 : limits[1], number))
        }
        // a place: anywhere near the window
        if (name === "x" || name === "y")
            return Math.max(-8192, Math.min(8192, number))
        // (the paddings, the margins, the insets)
        return Math.max(-1024, Math.min(1024, number))
    }

    // Where each step of a selector that matches is on the chain, one way of
    // them (each step on the nearest element above that fits): [the place of
    // the first step, ...]; null if none. Asked for a rule with a state
    // only: the state is read on the element its step is on (of two A, one
    // in the other, "A:hover B" reads the one nearest to B that fits).
    function _placed(steps, chain) {
        const placed = []
        const dead = {}
        const span = chain.length
        // step s on chain[c]: the steps before it placed above
        const place = (s, c) => {
            const key = s * span + c
            if (dead[key] === true)
                return false
            placed[s] = c
            if (s === 0)
                return true
            if (steps[s].child) {
                if (c > 0 && _stepMatches(steps[s - 1], chain[c - 1]) && place(s - 1, c - 1))
                    return true
            } else {
                for (let above = c - 1; above >= 0; --above) {
                    if (_stepMatches(steps[s - 1], chain[above]) && place(s - 1, above))
                        return true
                }
            }
            dead[key] = true
            return false
        }
        const last = steps.length - 1
        const end = chain.length - 1
        return last >= 0 && end >= 0 && _stepMatches(steps[last], chain[end]) && place(last, end) ? placed : null
    }
    // The states a rule can ask for (as parseSelector and the theme's
    // parser, RedesignPalette, read them)
    readonly property var stateNames: ["hover", "pressed", "focus", "checked", "selected", "disabled"]
    // an element is in a state: read where a rule's value depends on it
    // (`holding` of a stateBinding: it is asked again when the state changes)
    function _inState(item, state) {
        try {
            switch (state) {
            case "hover":
                return item.hovered === true || item.containsMouse === true
            case "pressed":
                return item.pressed === true || item.down === true
            case "focus":
                return item.activeFocus === true
            case "checked":
                return item.checked === true
            case "selected":
                return item.selected === true
            case "disabled":
                return item.enabled === false
            }
        } catch (e) {
        }
        return false
    }
    // the last of the values whose states hold now (-1: none)
    function _holding(cascade) {
        if (!cascade)
            return -1
        for (let i = cascade.length - 1; i >= 0; --i) {
            let holds = true
            for (const cond of cascade[i].conds) {
                for (const state of cond.states) {
                    if (!_inState(cond.item, state)) {
                        holds = false
                        break
                    }
                }
                if (!holds)
                    break
            }
            if (holds)
                return i
        }
        return -1
    }

    // What the rules give an item now: { "property": { target, name, value,
    // cascade } }. value: what the last rule with no state gives (undefined:
    // none does). cascade: what the rules with a state give, in their order,
    // [{ value, conds: [{ item, states }] }]: the last one whose states hold
    // is the property's value while they do, before `value`, as CSS has a
    // rule with :hover go before the plain one wherever it is written.
    function _wanted(item, chain) {
        const wanted = {}
        // (the rules whose last step names this element's type or its name,
        // in the order the theme has them)
        const last = chain[chain.length - 1]
        const typed = _byType[last.type]
        const named = last.name !== "" ? _byName[last.name] : undefined
        let rules = typed !== undefined ? typed : _none
        if (named !== undefined) {
            rules = []
            let t = 0
            let n = 0
            const types = typed !== undefined ? typed : _none
            while (t < types.length || n < named.length) {
                if (n >= named.length || (t < types.length && types[t].order < named[n].order))
                    rules.push(types[t++])
                else
                    rules.push(named[n++])
            }
        }
        for (const rule of rules) {
            if (!_matches(rule.steps, chain))
                continue
            let conds = null
            if (rule.stated) {
                const placed = _placed(rule.steps, chain)
                if (placed === null)
                    continue
                conds = []
                for (let s = 0; s < rule.steps.length; ++s) {
                    if (rule.steps[s].states !== undefined)
                        conds.push({ item: chain[placed[s]].item, states: rule.steps[s].states })
                }
            }
            for (const property in rule.properties) {
                // (the parser left the others out already: twice is safer)
                const offered = _offeredSet[property] === true
                if (!offered && !MainCtx.paletteRuleProperty(property))
                    continue
                // (no place in a state: a list or a row places its elements
                // itself, and the place put back when the state ends would be
                // the one from before, wherever the list has moved it since)
                if (conds !== null && (property === "x" || property === "y"))
                    continue
                // (the window's layers, the dialogs: none is put over a
                // question VLC asks)
                if (property === "z" && last.flat === true)
                    continue
                let target = item
                let name = property
                // a group that is an object of its own (border.width: the
                // border's width); a value's part stays a path on the item
                // (font.pixelSize)
                const dot = property.indexOf(".")
                let current
                try {
                    if (dot > 0) {
                        const group = item[property.slice(0, dot)]
                        if (group === undefined || group === null)
                            continue
                        if (group.objectName !== undefined) {
                            target = group
                            name = property.slice(dot + 1)
                            current = target[name]
                        } else {
                            current = group[property.slice(dot + 1)]
                        }
                    } else {
                        current = target[name]
                    }
                } catch (e) {
                    continue
                }
                if (current === undefined)
                    continue
                // (a color by its name alone, "...Color": only where a color is)
                if (!offered && !_isColor(current))
                    continue
                // What can be written: some elements only tell their color
                // or their padding (a read-only property). A Binding on one
                // sets nothing, takes its own binding off, and Qt says so
                // for every element.
                if (!MainCtx.paletteWritable(target, name))
                    continue
                const value = _value(rule.properties[property], current, property, item)
                if (value === undefined)
                    continue
                let given = wanted[property]
                if (given === undefined || given.target !== target)
                    given = wanted[property] = { target: target, name: name, value: undefined, cascade: [] }
                if (conds !== null)
                    given.cascade.push({ value: value, conds: conds })
                else
                    given.value = value
            }
        }
        return wanted
    }

    // An entry's Bindings made to be what the rules give its item: the ones
    // whose property is still set are kept (their value given: nothing is
    // drawn twice), the others released, the new ones made. One Binding for
    // a property.
    function _settle(entry, wanted) {
        const item = entry.item
        // (listed first: what is given back leaves the object while it is read)
        for (const property of Object.keys(entry.bindings)) {
            if (wanted[property] === undefined)
                _giveBack(entry, property)
        }
        for (const property in wanted) {
            const given = wanted[property]
            const stated = given.cascade.length > 0
            const known = entry.bindings[property]
            if (known !== undefined) {
                try {
                    // (still on the same object: its value given, nothing
                    // made. One that depends on a state takes the new values
                    // and the elements whose state it reads.)
                    if (known.when !== undefined && known.target === given.target
                            && stated === (known.holding !== undefined)) {
                        if (stated) {
                            // (the base first: a new cascade can change
                            // which value holds)
                            known.base = given.value
                            known.hasBase = given.value !== undefined
                            known.cascade = given.cascade
                            known.apply()
                        } else {
                            known.value = given.value
                        }
                        continue
                    }
                } catch (e) {
                }
                _giveBack(entry, property)
            }
            // A width or height that follows the element's content, a text's
            // side that follows its writing's direction: there is no value
            // to give back, it follows again (below)
            const follows = (property === "width" || property === "height" || property === "horizontalAlignment")
                            && watcher.unset(item, property)
            // (the guard is told before the first rule of a pass is on an
            // element: one that stops VLC there and then is counted)
            if (!_gave) {
                _gave = true
                MainCtx.paletteRulesApplied()
            }
            let binding
            if (stated) {
                const made = { target: given.target, property: given.name, cascade: given.cascade, follows: follows }
                if (given.value !== undefined) {
                    made.base = given.value
                    made.hasBase = true
                }
                binding = stateBinding.createObject(item, made)
            } else {
                binding = (follows ? followBinding : ruleBinding)
                    .createObject(item, { target: given.target, property: given.name, value: given.value })
            }
            if (binding) {
                entry.bindings[property] = binding
                if (follows)
                    entry.follows[property] = true
            }
        }
    }

    // A property given back to the interface, now (a Binding switched off
    // restores at once; destroyed only, it would restore later, over the next
    // rule's value)
    function _giveBack(entry, property) {
        const binding = entry.bindings[property]
        const follows = entry.follows[property] === true
        delete entry.bindings[property]
        delete entry.follows[property]
        try {
            if (binding && binding.holding !== undefined) {
                // (one that depends on a state gives back by itself: see
                // stateBinding)
                binding.release()
                binding.destroy()
            } else if (binding && binding.when !== undefined) {
                const themed = binding.value
                binding.when = false
                binding.destroy()
                // (what had no value of its own: it follows the content, or
                // the writing's direction, again. The theme's value left
                // there would stay, a value of its own. Not when its own
                // binding is back on it: see the watcher's follow.)
                const item = entry.item
                if (follows && item)
                    watcher.follow(item, property, themed)
            }
        } catch (e) {
        }
    }
    function _release(entry) {
        for (const property of Object.keys(entry.bindings))
            _giveBack(entry, property)
        entry.bindings = {}
        entry.follows = {}
    }
    function _releaseTree(entry) {
        _release(entry)
        for (const kid of entry.kids)
            _releaseTree(kid)
    }
    function _entry(item) {
        // (nth 0: not numbered yet, see _number)
        // (off: not known yet, see _walk)
        return { item: item, type: typeOf(item), name: "", nth: 0, index: -1, moved: false, off: undefined,
                 bare: false, flat: false, popup: false, bindings: {}, follows: {}, kids: [] }
    }
    // An entry's kids numbered as they are now: the row each one is (a
    // list's), which of its type it is in that row (or among those that are
    // no row), its name. One that is not what it was is matched again, with
    // what is inside it (_walk).
    function _number(entry) {
        const kids = entry.kids
        const counts = {}
        for (let i = 0; i < kids.length; ++i) {
            const kid = kids[i]
            const item = kid.item
            const index = _indexOf(item)
            const key = _countKey(kid.type, index)
            const nth = (counts[key] ?? 0) + 1
            counts[key] = nth
            let name = ""
            try {
                name = item.objectName ?? ""
            } catch (e) {
            }
            if (kid.nth !== nth || kid.index !== index || kid.name !== name) {
                kid.nth = nth
                kid.index = index
                kid.name = name
                kid.moved = true
            }
        }
    }

    // First, the tree of entries made to be the tree of items: an entry kept
    // where its item still is, made for an item that came, and what left is
    // released (with what is under it). Done for the whole interface before
    // anything is matched: an item moved under another parent gives back
    // what it had there before it is given what it has here.
    function _sync(entry) {
        const children = entry.item.children
        const count = children.length
        let kids = entry.kids
        let same = kids.length === count
        for (let i = 0; same && i < count; ++i)
            same = kids[i].item === children[i]
        if (!same) {
            const old = kids
            kids = []
            for (let i = 0; i < count; ++i) {
                const child = children[i]
                let at = i < old.length && old[i] !== null && old[i].item === child ? i : -1
                for (let k = 0; at < 0 && k < old.length; ++k) {
                    if (old[k] !== null && old[k].item === child)
                        at = k
                }
                if (at >= 0) {
                    kids.push(old[at])
                    old[at] = null
                } else {
                    kids.push(_entry(child))
                }
            }
            for (const gone of old) {
                if (gone !== null)
                    _releaseTree(gone)
            }
            entry.kids = kids
        }
        _number(entry)
        for (let i = 0; i < count; ++i) {
            if (!root.skip.includes(kids[i].item))
                _sync(kids[i])
        }
    }

    // Then an entry and what is under it matched against the rules: an item
    // not seen yet, one that is not what it was (a list's row given another
    // index, another place among its like, another name), and everything
    // inside such a one (a rule can name the row a text is in).
    // An entry and what is inside it asked again (see _walk), its rules given back
    function _forget(entry) {
        _release(entry)
        entry.off = undefined
        for (const kid of entry.kids)
            _forget(kid)
    }
    function _walk(entry, chain, again) {
        let match = again || entry.moved
        entry.moved = false
        // (a popup that takes rules is asked again at each walk: one opened
        // for an element and then moved into a question has no new entry.
        // Once it takes none it stays so until it closes; the tool tips of
        // what takes no rules are their own popups, not the shared one.)
        if (entry.popup === true
            && ((MainCtx.paletteRuleScope(entry.item) & MainCtx.ThemeRulesNone) !== 0) !== entry.off) {
            _forget(entry)
            match = true
        }
        chain.push(entry)
        // A question VLC asks (to delete a file, to trust a site, a
        // password), the update's notice: no rule of a theme is given to it
        // nor to anything inside it, so a theme made by someone else cannot
        // hide what is asked or swap its answers. Its colors are the
        // theme's all the same. Nor is one given to the layer the dialogs
        // are in (bare: what is in it takes them), and no rule puts a dialog
        // or one of the window's layers over another (flat). Asked once for
        // an entry (an element moved elsewhere has another entry, and so
        // has a dialog each time it opens).
        if (entry.off === undefined) {
            const kind = (chain.length > 1 && chain[chain.length - 2].off === true)
                         ? MainCtx.ThemeRulesNone : MainCtx.paletteRuleScope(entry.item)
            entry.off = (kind & MainCtx.ThemeRulesNone) !== 0
            // (nor to the window itself, what everything is in)
            entry.bare = (kind & MainCtx.ThemeRulesNotItself) !== 0 || chain.length === 1 || _fixed(entry.item)
            entry.popup = (kind & MainCtx.ThemeRulesNoOrder) !== 0
            entry.flat = entry.popup
                         || (root.layers !== null && chain.length > 1
                             && chain[chain.length - 2].item === root.layers)
        }
        if (entry.off || entry.bare) {
            if (match)
                _release(entry)
        } else if (match) {
            // (an element still being made is given nothing: Qt would drop
            // its own binding of the property for good. It stays to be
            // matched, and the watcher tells it once it is whole.)
            if (_careful && !watcher.complete(entry.item))
                entry.moved = true
            else
                _settle(entry, _wanted(entry.item, chain))
        }
        const kids = entry.kids
        for (let i = 0; i < kids.length; ++i) {
            if (!root.skip.includes(kids[i].item))
                _walk(kids[i], chain, match)
        }
        chain.pop()
    }

    // Everything matched: when the rules change, and at the start
    function pass() {
        if (!scope)
            return
        const text = JSON.stringify(rules)
        if (text !== _applied) {
            if (_tree)
                _releaseTree(_tree)
            _tree = null
            const byType = Object.create(null)
            const byName = Object.create(null)
            _parsed = rules.map((rule, order) => {
                const steps = parseSelector(rule.selector)
                const parsed = { steps: steps, properties: rule.properties, order: order,
                                 stated: steps.some(step => step.states !== undefined) }
                if (steps.length > 0) {
                    const last = steps[steps.length - 1]
                    const index = last.name !== undefined ? byName : byType
                    const key = last.name !== undefined ? last.name : last.type
                    if (index[key] === undefined)
                        index[key] = []
                    index[key].push(parsed)
                }
                return parsed
            })
            _byType = byType
            _byName = byName
            // (once they are read: a pass that failed reads them again)
            _applied = text
        }
        // (the interface as it is now is the one matched: what changes from
        // here on is the watcher's to tell)
        watcher.seen()
        _careful = watcher.unmade()
        following = watcher.active
        if (rules.length > 0) {
            if (!_tree || _tree.item !== scope) {
                if (_tree)
                    _releaseTree(_tree)
                _tree = _entry(scope)
                _tree.nth = 1
                _tree.name = scope.objectName ?? ""
                _tree.moved = true
            }
            _sync(_tree)
            _walk(_tree, [], false)
        }
        // the first pass done: VLC is up with the theme's rules on it (the
        // guard counts from here, MainCtx.paletteRulesApplied), and again
        // each time rules are given to elements that came
        if (!_told || _gave) {
            _told = true
            _gave = false
            MainCtx.paletteRulesApplied()
        }
        interfaceChanged()
    }

    // What the watcher tells: the elements that changed, each as its places
    // from the scope down ([2, 0, 5]: the sixth child of the first child of
    // the scope's third), matched again with what is inside them. What holds
    // such an element did not change: its entry is found by the places.
    function passAt(paths) {
        if (!scope)
            return
        if (rules.length > 0) {
            if (!_tree || _tree.item !== scope) {
                pass()
                return
            }
            try {
                _matchAt(paths)
            } catch (e) {
                // (the watcher has taken these as seen and will not tell
                // them again: everything, once)
                console.warn("ThemeStyler: " + e)
                Qt.callLater(pass)
                return
            }
            // (a page opened, a dialog, a list's new rows: see pass)
            if (_gave) {
                _gave = false
                MainCtx.paletteRulesApplied()
            }
        }
        interfaceChanged()
    }
    function _matchAt(paths) {
        _careful = watcher.unmade()
        const found = []
        for (const path of paths) {
            let entry = _tree
            const chain = []
            let known = true
            for (let i = 0; known && i < path.length; ++i) {
                const kid = entry.kids[path[i]]
                known = kid !== undefined && kid.item === entry.item.children[path[i]]
                chain.push(entry)
                entry = kid
            }
            if (!known) {
                // (not the interface the entries know: all of it again)
                _sync(_tree)
                _walk(_tree, [], false)
                return
            }
            // (one of the editor's own layers: never styled)
            if (!root.skip.includes(entry.item))
                found.push({ entry: entry, chain: chain })
        }
        // What holds each one numbers its kids again: a row given another
        // index is why it was told, and the ones beside it of its type can
        // be another one of their type for it.
        const above = []
        const beside = []
        for (const one of found) {
            const chain = one.chain
            if (chain.length === 0)
                continue
            const holder = chain[chain.length - 1]
            if (above.includes(holder))
                continue
            above.push(holder)
            _number(holder)
            for (const kid of holder.kids) {
                if (kid.moved && !root.skip.includes(kid.item))
                    beside.push({ entry: kid, chain: chain })
            }
        }
        // (as when everything is matched: the entries of all that changed
        // first, so an element moved from one to another gives back what
        // it had there before it is given what it has here)
        for (const one of found)
            _sync(one.entry)
        for (const one of found)
            _walk(one.entry, one.chain, false)
        // (the ones beside them that were not told themselves)
        for (const one of beside) {
            if (one.entry.moved)
                _walk(one.entry, one.chain, false)
        }
    }

    onRulesChanged: Qt.callLater(pass)
    onScopeChanged: Qt.callLater(pass)
    onSkipChanged: Qt.callLater(pass)

    ThemeItemWatcher {
        id: watcher
        scope: root.scope
        skip: root.skip
        // (while the editor shows what a selector names, too: ThemeHighlight)
        active: (root.rules.length > 0 || VLCStyle.themeHighlight.length > 0) && !!root.scope
        onActiveChanged: {
            if (active)
                Qt.callLater(root.pass)
            else
                root.following = false
        }
        onChanged: paths => root.passAt(paths)
    }

    Component {
        id: ruleBinding
        Binding {
            restoreMode: Binding.RestoreBindingOrValue
        }
    }
    // (for a size that follows the element's content: its binding back if it
    // had one, and no number put back if it had none, see _giveBack)
    Component {
        id: followBinding
        Binding {
            restoreMode: Binding.RestoreBinding
        }
    }
    // A property whose value depends on a state (PlayButton:hover): given
    // while a rule's states hold, or always when a rule with no state gives
    // it too (`base`), and given back to the interface otherwise. `holding`
    // reads the states themselves: Qt asks it again when one changes, and
    // nothing is matched again when the pointer moves.
    // (An object that switches a plain Binding. The properties declared on a
    // Binding itself are set late by Qt, over the values given at creation.)
    Component {
        id: stateBinding
        QtObject {
            id: stateHolder
            property QtObject target: null
            property string property
            // (see _wanted)
            property var cascade: null
            property var base
            property bool hasBase: false
            // (what had no value of its own: see _settle)
            property bool follows: false
            // which of the cascade's values holds now (-1: none)
            readonly property int holding: root._holding(cascade)
            // What the Binding gives, and whether it gives: set by apply(),
            // the value first and then the switch (a value that is not one
            // is never written)
            property var value
            property bool when: false
            property bool live: true
            property Binding binding: Binding {
                target: stateHolder.target
                property: stateHolder.property
                value: stateHolder.value
                when: stateHolder.when
                restoreMode: stateHolder.follows ? Binding.RestoreBinding : Binding.RestoreBindingOrValue
            }
            // A value that undoes its own state: `:hover { scale: 0.9 }` with
            // the pointer near the edge, the smaller element is not under it
            // any more, the hover ends, the element grows back under the
            // pointer... a new picture every frame. A change with no input of
            // the user since the value was given (watcher.input()) is the
            // value's own doing: more than 8 of those in a row, and the
            // states are let go (the base is given) until the user changes
            // the state. What the user does is never counted: clicks as fast
            // as they come each show their state.
            property bool calm: false
            property int changes: 0
            property double counted: 0
            // the user's input when the value was last given (-1: never)
            property double givenAt: -1
            // (the value is given once Qt has finished telling the state:
            // given while it tells it, a value that ends the state itself,
            // `:pressed { visible: false }`, would come back into `holding`
            // while it is being set)
            property Timer later: Timer {
                interval: 0
                onTriggered: stateHolder.apply()
            }
            function stateChanged() {
                if (watcher.input() !== givenAt) {
                    // (the user's doing)
                    calm = false
                    changes = 0
                } else {
                    // (in a row, each within 1.5 s of the last: a flip slowed
                    // by an animation is caught as well as one every frame)
                    const now = watcher.clock()
                    if (now - counted > 1500)
                        changes = 0
                    counted = now
                    if (++changes > 8)
                        calm = true
                }
                later.restart()
            }
            function apply() {
                const at = calm ? -1 : holding
                const gives = live && (at >= 0 || hasBase)
                const gave = when
                if (gives) {
                    const next = at >= 0 ? cascade[at].value : base
                    if (!gave || next !== value)
                        givenAt = watcher.input()
                    value = next
                } else if (gave) {
                    givenAt = watcher.input()
                }
                when = gives
                // (given back just above; what had no value of its own
                // follows its content again, see _giveBack. `value` is
                // still what the theme had set.)
                if (gave && !gives && follows && target)
                    watcher.follow(target, property, value)
            }
            // given back now, and nothing given again, whatever the states do
            // before the object is gone
            function release() {
                live = false
                apply()
                cascade = null
            }
            onHoldingChanged: stateChanged()
            Component.onCompleted: apply()
        }
    }
}
