/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import VLC.MainInterface
import VLC.Style

// The element rules of the custom theme (MainCtx.paletteElementRules), applied
// to the interface: every item under `scope` whose QML type (or #objectName)
// a rule names gets the rule's properties, each through one Binding that gives
// the property back to the interface when the rule goes (another theme, the
// rule edited, Original). Items made later (a page opened, a list scrolled)
// are found by a pass every few hundred milliseconds while there are rules.
//
//   PlayButton { scale: 1.2; }
//   SideNavigationPane Text { font.pixelSize: 15px; }   an element inside another
//   #settingsContent { opacity: 0.95; }                 by its object name
//
// A theme is a file people share: a rule only sets what is a number, a yes or
// no, or a color, and the name of a font. Never a text, an address or a
// source (a theme cannot make the interface load a file).
// A value: a number ("12", "12px": pixels of the design, scaled as the
// interface is; "90%": 0.9), true or false, a color.
Item {
    id: root

    property Item scope: null
    // never styled: the theme editor's own picker, over the interface
    property var skip: []

    readonly property var rules: MainCtx.paletteElementRules
    property string _applied: ""
    // the items seen: item -> { type, name, bindings: { "property": Binding } }
    property var _styled: new Map()
    property int _passes: 0

    visible: false

    function typeOf(item) {
        let type = String(item).split(/[_(]/)[0]
        return type.startsWith("QQuick") ? type.slice(6) : type
    }

    function _matches(parts, type, name, ancestors) {
        const last = parts[parts.length - 1]
        if (!(last === type || (last[0] === "#" && last.slice(1) === name)))
            return false
        // the ones before it: among its ancestors, in their order
        let at = ancestors.length - 1
        for (let p = parts.length - 2; p >= 0; --p) {
            const wanted = parts[p]
            while (at >= 0 && !(ancestors[at].type === wanted
                                || (wanted[0] === "#" && wanted.slice(1) === ancestors[at].name)))
                --at
            if (at < 0)
                return false
            --at
        }
        return true
    }

    // The value a rule's text gives a property, by what the property holds
    // now; undefined for what a theme may not set (a text other than a font's
    // name, an address, an object) or cannot be read
    function _value(text, current, name) {
        const t = String(text).trim()
        if (typeof current === "number") {
            const number = t.endsWith("%") ? parseFloat(t) / 100
                         : t.endsWith("px") ? VLCStyle.dp(parseFloat(t), VLCStyle.scale) : parseFloat(t)
            return isNaN(number) ? undefined : number
        }
        if (typeof current === "boolean")
            return ["true", "on", "yes", "1"].includes(t.toLowerCase())
        // a color ("#rrggbbaa" as CSS writes it: the alpha last)
        if (current !== null && typeof current === "object" && current.r !== undefined && current.hsvHue !== undefined) {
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

    function _apply(item, rule, bindings) {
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
            const value = _value(rule.properties[property], current, property)
            if (value === undefined)
                continue
            // one Binding for a property: a later rule gives it its value
            const known = bindings[property]
            if (known) {
                known.value = value
                continue
            }
            const binding = ruleBinding.createObject(item, { target: target, property: name, value: value })
            if (binding)
                bindings[property] = binding
        }
    }

    function _walk(item, ancestors, parsed) {
        if (!item || root.skip.includes(item))
            return
        let entry = _styled.get(item)
        if (entry === undefined) {
            entry = { type: typeOf(item), name: item.objectName ?? "", bindings: {} }
            for (const rule of parsed) {
                if (_matches(rule.parts, entry.type, entry.name, ancestors))
                    _apply(item, rule, entry.bindings)
            }
            _styled.set(item, entry)
        }
        ancestors.push(entry)
        const children = item.children
        for (let i = 0; i < children.length; ++i)
            _walk(children[i], ancestors, parsed)
        ancestors.pop()
    }

    // every property given back, now (a Binding switched off restores at
    // once; destroyed only, it would restore later, over the next rule's)
    function _clear() {
        for (const entry of _styled.values()) {
            for (const binding of Object.values(entry.bindings).reverse()) {
                try {
                    if (binding && binding.when !== undefined) {
                        binding.when = false
                        binding.destroy()
                    }
                } catch (e) {
                }
            }
        }
        _styled = new Map()
    }

    // every item not seen yet (all of them after the rules changed)
    function pass() {
        if (!scope)
            return
        const text = JSON.stringify(rules)
        if (text !== _applied) {
            _clear()
            _applied = text
        }
        if (rules.length === 0)
            return
        // (the items gone: forgotten, now and then)
        if (++_passes % 30 === 0) {
            for (const item of _styled.keys()) {
                let gone = true
                try {
                    gone = !item || item.width === undefined
                } catch (e) {
                }
                if (gone)
                    _styled.delete(item)
            }
        }
        _walk(scope, [], rules.map(rule => ({ parts: String(rule.selector).split(/\s+/), properties: rule.properties })))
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
