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
// the interface (ThemeItemWatcher), which looks when the window draws a frame:
// the rules are matched again for what changed and nothing else, and a still
// interface costs nothing.
//
// A selector, as in CSS: steps separated by a space (inside, at any depth) or
// " > " (directly inside); a step is an element's QML type (PlayButton, Text)
// or its object name (#name), with :nth(n) (the n-th of its type in what
// holds it, from 1) or :index(n) (the row n of a list, from 0):
//
//   PlayButton { scale: 1.2; }                              every play button
//   Sidebar SideNavigationDelegate:index(2) Label { ... }   one label of one row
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

    readonly property var rules: MainCtx.paletteElementRules
    property string _applied: ""
    // the rules read once for each change: [{ steps, properties }]
    property var _parsed: []
    // The interface as the last pass saw it, a tree of entries beside the
    // items' own: { item, type, name, nth, index, moved, bindings: {
    // "property": Binding }, follows, kids: [entry] }. An item is found again by its
    // place among its parent's children, never by a search (a Map of QML is
    // searched from its start: thousands of items at each pass).
    property var _tree: null
    property bool _told: false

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
            const m = /^(#?[A-Za-z_][A-Za-z0-9_]*)((?::(?:nth|index)\(\d+\))*)$/.exec(token)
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
            steps.push(step)
            child = false
        }
        return steps
    }
    function _stepMatches(step, entry) {
        if (step.name !== undefined ? entry.name !== step.name : entry.type !== step.type)
            return false
        return (step.nth === undefined || entry.nth === step.nth)
            && (step.index === undefined || entry.index === step.index)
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
    function _each(visit) {
        const walk = (item, chain, nth) => {
            if (!item || root.skip.includes(item))
                return
            chain.push({ type: typeOf(item), name: item.objectName ?? "", nth: nth, index: _indexOf(item) })
            if (visit(item, chain) !== false) {
                const children = item.children
                if (children.length > 0) {
                    const counts = {}
                    for (let i = 0; i < children.length; ++i) {
                        const type = typeOf(children[i])
                        counts[type] = (counts[type] ?? 0) + 1
                        walk(children[i], chain, counts[type])
                    }
                }
            }
            chain.pop()
        }
        if (scope)
            walk(scope, [], 1)
    }

    // The elements a selector names now (at most `limit`)
    function matching(selector, limit) {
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
        })
        return found
    }

    // An element's step: its name when no other in what holds it has the same
    // (in the same row of a list), else its type; with the row it is (a
    // list's) and, when another of its type there would read the same, which
    // of its type it is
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
                const alike = typeOf(other) === type
                if (alike)
                    ++same
                if (other === item) {
                    nth = same
                    continue
                }
                // (one with no row of its own is told apart from every other)
                const sameRow = index < 0 || _indexOf(other) === index
                if (named && sameRow && (other.objectName ?? "") === name)
                    nameTwin = true
                if (alike && sameRow)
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
            values[name] = written(value)
            if (kinds)
                kinds[name] = kind
        }
        return values
    }
    function propertiesOf(selector) {
        const items = matching(selector, 1)
        if (items.length === 0)
            return []
        const kinds = {}
        const values = valuesOf(items[0], kinds)
        return Object.keys(values).map(name => ({ name: name, value: values[name], kind: kinds[name] }))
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
            return isFinite(number) ? _clamped(name, number) : undefined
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

    // A number kept within what an interface is made of: no size of a
    // million pixels, no text of none (what is still too much for a
    // computer is the start guard's to catch, MainCtx.paletteRulesOff)
    function _clamped(name, number) {
        if (name === "opacity")
            return Math.max(0, Math.min(1, number))
        if (name === "scale")
            return Math.max(0.05, Math.min(20, number))
        if (name === "font.pixelSize")
            return Math.max(1, Math.min(400, Math.round(number)))
        if (name === "font.weight")
            return Math.max(1, Math.min(1000, Math.round(number)))
        return Math.max(-8192, Math.min(8192, number))
    }

    // What the rules give an item now: { "property": { target, name, value } }
    // (the last rule that sets a property gives it its value)
    function _wanted(item, chain) {
        const wanted = {}
        for (const rule of _parsed) {
            if (!_matches(rule.steps, chain))
                continue
            for (const property in rule.properties) {
                // (the parser left the others out already: twice is safer)
                const offered = _offeredSet[property] === true
                if (!offered && !MainCtx.paletteRuleProperty(property))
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
                // (a color by its name alone, "...Color": only where a color is,
                // and one that can be written: some are read-only)
                if (!offered && (!_isColor(current) || !MainCtx.paletteWritable(target, name)))
                    continue
                const value = _value(rule.properties[property], current, property, item)
                if (value !== undefined)
                    wanted[property] = { target: target, name: name, value: value }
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
            const known = entry.bindings[property]
            if (known !== undefined) {
                try {
                    // (still on the same object: its value given, nothing made)
                    if (known.when !== undefined && known.target === given.target) {
                        known.value = given.value
                        continue
                    }
                } catch (e) {
                }
                _giveBack(entry, property)
            }
            // A width or height that follows the element's content: there is
            // no number to give back, it follows the content again (below)
            const follows = (property === "width" && Math.abs(item.width - item.implicitWidth) < 0.5)
                            || (property === "height" && Math.abs(item.height - item.implicitHeight) < 0.5)
            const binding = (follows ? followBinding : ruleBinding)
                .createObject(item, { target: given.target, property: given.name, value: given.value })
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
            if (binding && binding.when !== undefined) {
                const themed = binding.value
                binding.when = false
                binding.destroy()
                // (a size that followed the content: its own binding is back
                // if it had one; if the theme's number is still there it had
                // none, and it follows the content again. A binding of its
                // own that gives exactly the theme's number would be taken
                // for none: two chances in one, left as it is.)
                const item = entry.item
                if (follows && item && item[property] === themed)
                    item[property] = undefined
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
        // (index -2: never matched yet)
        return { item: item, type: typeOf(item), name: item.objectName ?? "", nth: 0, index: -2, moved: false,
                 bindings: {}, follows: {}, kids: [] }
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
            const counts = {}
            for (let i = 0; i < count; ++i) {
                const child = children[i]
                let at = i < old.length && old[i] !== null && old[i].item === child ? i : -1
                for (let k = 0; at < 0 && k < old.length; ++k) {
                    if (old[k] !== null && old[k].item === child)
                        at = k
                }
                let kid
                if (at >= 0) {
                    kid = old[at]
                    old[at] = null
                } else {
                    kid = _entry(child)
                }
                const nth = (counts[kid.type] ?? 0) + 1
                counts[kid.type] = nth
                if (kid.nth !== nth) {
                    kid.nth = nth
                    kid.moved = true
                }
                kids.push(kid)
            }
            for (const gone of old) {
                if (gone !== null)
                    _releaseTree(gone)
            }
            entry.kids = kids
        }
        for (let i = 0; i < count; ++i) {
            if (!root.skip.includes(kids[i].item))
                _sync(kids[i])
        }
    }

    // Then an entry and what is under it matched against the rules: an item
    // not seen yet, one whose place changed (a list's row given another
    // index, another place among its like), and everything inside such a
    // one (a rule can name the row a text is in).
    function _walk(entry, chain, again) {
        const index = _indexOf(entry.item)
        const match = again || entry.moved || entry.index !== index
        entry.index = index
        entry.moved = false
        chain.push(entry)
        if (match)
            _settle(entry, _wanted(entry.item, chain))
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
            _applied = text
            _parsed = rules.map(rule => ({ steps: parseSelector(rule.selector), properties: rule.properties }))
        }
        // (the interface as it is now is the one matched: what changes from
        // here on is the watcher's to tell)
        watcher.seen()
        if (rules.length > 0) {
            if (!_tree || _tree.item !== scope) {
                if (_tree)
                    _releaseTree(_tree)
                _tree = _entry(scope)
                _tree.nth = 1
            }
            _sync(_tree)
            _walk(_tree, [], false)
        }
        // the first pass done: VLC is up with the theme's rules on it (the
        // start guard counts from here, MainCtx.paletteRulesApplied)
        if (!_told) {
            _told = true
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
                    interfaceChanged()
                    return
                }
                found.push({ entry: entry, chain: chain })
            }
            // (as when everything is matched: the entries of all that changed
            // first, so an element moved from one to another gives back what
            // it had there before it is given what it has here)
            for (const one of found)
                _sync(one.entry)
            for (const one of found)
                _walk(one.entry, one.chain, false)
        }
        interfaceChanged()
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
}
