/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import VLC.MainInterface
import VLC.Style

// The element rules of the custom theme (MainCtx.paletteElementRules), applied
// to the interface: every item under `scope` a rule's selector names gets the
// rule's properties, each through one Binding that gives the property back to
// the interface when the rule goes (another theme, the rule edited, Original).
// Items made later (a page opened, a list scrolled) are found by a pass every
// few hundred milliseconds while there are rules.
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
// A theme is a file people share: a rule only sets what is a number, a yes or
// no, or a color, the name of a font, and an icon's picture: one of VLC's own
// by its name, icon(play), or one written in the theme itself as a PNG,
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
    // the items seen: item -> { type, name, nth, index, bindings: { "property":
    // Binding }, resets: ["property"] }
    property var _styled: new Map()
    property int _passes: 0
    // VLC's own icons by their names (asked once)
    property var _icons: null

    visible: false

    Component.onCompleted: VLCStyle.themeStyler = root
    Component.onDestruction: {
        if (VLCStyle.themeStyler === root)
            VLCStyle.themeStyler = null
    }

    // (kept for each item: asked for every item of the window at each pass)
    property var _types: new Map()
    function typeOf(item) {
        let type = _types.get(item)
        if (type === undefined) {
            type = String(item).split(/[_(]/)[0]
            if (type.startsWith("QQuick"))
                type = type.slice(6)
            _types.set(item, type)
        }
        return type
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
    function iconNames() {
        if (_icons === null)
            _icons = MainCtx.paletteIconNames()
        return _icons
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
    // chain: the entries from the scope down to the element (the last one)
    function _matches(steps, chain) {
        if (steps.length === 0)
            return false
        let at = chain.length - 1
        if (!_stepMatches(steps[steps.length - 1], chain[at]))
            return false
        for (let s = steps.length - 2; s >= 0; --s) {
            --at
            if (steps[s + 1].child) {
                if (at < 0 || !_stepMatches(steps[s], chain[at]))
                    return false
            } else {
                while (at >= 0 && !_stepMatches(steps[s], chain[at]))
                    --at
                if (at < 0)
                    return false
            }
        }
        return true
    }

    // every item under the scope with its chain: visit(item, chain) for each
    // (false: not what is inside it)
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

    // An element's step: its name, or its type with the row it is (a list's)
    // or which of its type it is in what holds it
    function _stepOf(item) {
        const name = item.objectName ?? ""
        if (/^[A-Za-z_][A-Za-z0-9_]*$/.test(name))
            return "#" + name
        const type = typeOf(item)
        const index = _indexOf(item)
        if (index >= 0)
            return type + ":index(" + index + ")"
        const parent = item.parent
        if (parent) {
            let same = 0
            let nth = 0
            const children = parent.children
            for (let i = 0; i < children.length; ++i) {
                if (typeOf(children[i]) === type) {
                    ++same
                    if (children[i] === item)
                        nth = same
                }
            }
            if (same > 1)
                return type + ":nth(" + nth + ")"
        }
        return type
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
            if (/^[A-Za-z_][A-Za-z0-9_]*$/.test(entry.name))
                names.add("#" + entry.name)
            return true
        })
        return Array.from(names).sort()
    }

    // What a theme can set of an element: its properties that hold a number,
    // a yes or no, a color (a font's name, an icon's picture), as a theme
    // writes them
    readonly property var _offered: ["color", "opacity", "scale", "rotation", "visible", "radius",
                                     "border.width", "border.color",
                                     "font.pixelSize", "font.family", "font.bold", "font.italic", "font.weight",
                                     "font.letterSpacing", "lineHeight",
                                     "width", "height", "implicitWidth", "implicitHeight", "x", "y", "z",
                                     "spacing", "padding", "topPadding", "bottomPadding", "leftPadding",
                                     "rightPadding", "topMargin", "bottomMargin", "leftMargin", "rightMargin",
                                     "clip", "enabled", "source"]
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
                // an icon of VLC's (an Image drawn from its own files): by its name
                const icon = /^qrc:\/+redesign\/icons\/([A-Za-z0-9-]+)\/default\.svg$/.exec(String(value))
                if (item.sourceSize === undefined || !icon)
                    continue
                value = "icon(" + icon[1] + ")"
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
            // theme (never a file's or a site's address)
            if (item.sourceSize === undefined)
                return undefined
            const icon = /^icon\(\s*([A-Za-z0-9][A-Za-z0-9-]*)\s*\)$/.exec(t)
            if (icon)
                return iconNames().includes(icon[1]) ? "qrc:///redesign/icons/" + icon[1] + "/default.svg" : undefined
            const data = /^(?:url\(\s*)?["']?(data:image\/png;base64,[A-Za-z0-9+\/=]+)["']?(?:\s*\))?$/.exec(t)
            return data && data[1].length <= 120000 ? data[1] : undefined
        }
        if (typeof current === "number") {
            const number = t.endsWith("%") ? parseFloat(t) / 100
                         : t.endsWith("px") ? VLCStyle.dp(parseFloat(t), VLCStyle.scale) : parseFloat(t)
            return isFinite(number) ? _clamped(name, number) : undefined
        }
        if (typeof current === "boolean")
            return ["true", "on", "yes", "1"].includes(t.toLowerCase())
        // a color ("#rrggbbaa" as CSS writes it: the alpha last)
        if (_isColor(current)) {
            try {
                return Qt.color(t.length === 9 && t[0] === "#" ? "#" + t.slice(7, 9) + t.slice(1, 7) : t)
            } catch (e) {
                return undefined
            }
        }
        if (typeof current === "string" && (name === "font.family" || name === "family"))
            return t.replace(/^["']|["']$/g, "")
        return undefined
    }

    // A number kept within what the interface can draw: a shared theme must
    // not ask for a texture of a million pixels, nor a text of none
    function _clamped(name, number) {
        if (name === "opacity")
            return Math.max(0, Math.min(1, number))
        if (name === "scale")
            return Math.max(0.05, Math.min(20, number))
        if (name === "font.pixelSize")
            return Math.max(1, Math.min(400, Math.round(number)))
        if (name === "font.weight")
            return Math.max(1, Math.min(1000, Math.round(number)))
        return Math.max(-16384, Math.min(16384, number))
    }

    function _apply(item, rule, entry) {
        const bindings = entry.bindings
        for (const property in rule.properties) {
            let target = item
            let name = property
            // a group that is an object of its own (border.width: the border's
            // width); a value's part stays a path on the item (font.pixelSize)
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
            const value = _value(rule.properties[property], current, property, item)
            if (value === undefined)
                continue
            // one Binding for a property: a later rule gives it its value
            const known = bindings[property]
            if (known) {
                known.value = value
                continue
            }
            // (a width or height that follows the element's content: given
            // back, it follows it again, not the number it was)
            if ((property === "width" && Math.abs(item.width - item.implicitWidth) < 0.5)
                    || (property === "height" && Math.abs(item.height - item.implicitHeight) < 0.5))
                entry.resets.push(property)
            const binding = ruleBinding.createObject(item, { target: target, property: name, value: value })
            if (binding)
                bindings[property] = binding
        }
    }

    // every property of an element given back, now (a Binding switched off
    // restores at once; destroyed only, it would restore later, over the next
    // rule's value)
    function _release(item, entry) {
        for (const binding of Object.values(entry.bindings).reverse()) {
            try {
                if (binding && binding.when !== undefined) {
                    binding.when = false
                    binding.destroy()
                }
            } catch (e) {
            }
        }
        for (const property of entry.resets) {
            try {
                item[property] = undefined
            } catch (e) {
            }
        }
        entry.bindings = {}
        entry.resets = []
    }
    function _clear() {
        for (const [item, entry] of _styled)
            _release(item, entry)
        _styled = new Map()
    }
    function _forget(map) {
        for (const item of map.keys()) {
            let gone = true
            try {
                gone = !item || item.width === undefined
            } catch (e) {
            }
            if (gone)
                map.delete(item)
        }
    }

    // every item not seen yet (all of them after the rules changed), and the
    // ones whose place changed (a list's row given another index)
    function pass() {
        if (!scope)
            return
        const text = JSON.stringify(rules)
        if (text !== _applied) {
            _clear()
            _applied = text
        }
        // (the items gone: forgotten, now and then)
        if (++_passes % 30 === 0) {
            _forget(_styled)
            _forget(_types)
        }
        if (rules.length === 0)
            return
        const parsed = rules.map(rule => ({ steps: parseSelector(rule.selector), properties: rule.properties }))
        const styled = _styled
        const walk = (item, chain, nth) => {
            if (!item || root.skip.includes(item))
                return
            const index = _indexOf(item)
            let entry = styled.get(item)
            const known = entry !== undefined
            if (!known || entry.nth !== nth || entry.index !== index) {
                if (known)
                    _release(item, entry)
                else
                    entry = { type: typeOf(item), name: item.objectName ?? "", bindings: {}, resets: [] }
                entry.nth = nth
                entry.index = index
                chain.push(entry)
                for (const rule of parsed) {
                    if (_matches(rule.steps, chain))
                        _apply(item, rule, entry)
                }
                if (!known)
                    styled.set(item, entry)
            } else {
                chain.push(entry)
            }
            const children = item.children
            if (children.length > 0) {
                const counts = {}
                for (let i = 0; i < children.length; ++i) {
                    const type = typeOf(children[i])
                    counts[type] = (counts[type] ?? 0) + 1
                    walk(children[i], chain, counts[type])
                }
            }
            chain.pop()
        }
        walk(scope, [], 1)
    }

    onRulesChanged: Qt.callLater(pass)
    onScopeChanged: Qt.callLater(pass)

    Timer {
        interval: 350
        repeat: true
        running: root.rules.length > 0 && !!root.scope
        onTriggered: root.pass()
    }

    Component {
        id: ruleBinding
        Binding {
            restoreMode: Binding.RestoreBindingOrValue
        }
    }
}
