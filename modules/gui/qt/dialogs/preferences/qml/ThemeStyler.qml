/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import VLC.MainInterface
import VLC.Style

// The element rules of the custom theme (MainCtx.paletteElementRules), applied
// to the interface: every item under `scope` whose QML type (or #objectName)
// a rule names gets the rule's properties, each through a Binding that gives
// the property back to the interface when the rule goes (another theme, the
// rule edited, Original). Items made later (a page opened, a list scrolled)
// are found by a pass every few hundred milliseconds while there are rules.
//
//   PlayButton { scale: 1.2; }
//   SideNavigationPane Text { font.pixelSize: 15px; }   an element inside another
//   #settingsContent { opacity: 0.95; }                 by its object name
//
// A value: a number ("12", "12px": pixels of the design, scaled as the
// interface is; "90%": 0.9), true or false, a color, or a text.
Item {
    id: root

    property Item scope: null
    // never styled: the theme editor's own picker, over the interface
    property var skip: []

    readonly property var rules: MainCtx.paletteElementRules
    property string _applied: ""
    // the items styled, with their Bindings: item -> [Binding]
    property var _styled: new Map()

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

    function _value(text, current) {
        const t = String(text).trim()
        if (typeof current === "number") {
            if (t.endsWith("%"))
                return parseFloat(t) / 100
            if (t.endsWith("px"))
                return VLCStyle.dp(parseFloat(t), VLCStyle.scale)
            return parseFloat(t)
        }
        if (typeof current === "boolean")
            return ["true", "on", "yes", "1"].includes(t.toLowerCase())
        // a color ("#rrggbbaa" as CSS writes it: the alpha last)
        if (current !== null && typeof current === "object" && current.r !== undefined)
            return Qt.color(t.length === 9 && t[0] === "#" ? "#" + t.slice(7, 9) + t.slice(1, 7) : t)
        return t.replace(/^["']|["']$/g, "")
    }

    function _apply(item, rule) {
        const made = []
        for (const property in rule.properties) {
            let target = item
            let name = property
            // a group that is an object of its own (border.width: the border's
            // width); a value's part stays a path on the item (font.pixelSize)
            const dot = property.indexOf(".")
            if (dot > 0) {
                const group = item[property.slice(0, dot)]
                if (group === undefined || group === null)
                    continue
                if (group.objectName !== undefined) {
                    target = group
                    name = property.slice(dot + 1)
                }
            }
            let current
            try {
                current = name.indexOf(".") > 0 ? target[name.split(".")[0]][name.split(".")[1]] : target[name]
            } catch (e) {
                continue
            }
            if (current === undefined)
                continue
            const value = _value(rule.properties[property], current)
            if (typeof value === "number" && isNaN(value))
                continue
            const binding = ruleBinding.createObject(item, { target: target, property: name, value: value })
            if (binding)
                made.push(binding)
        }
        return made
    }

    function _walk(item, ancestors, parsed) {
        if (!item || root.skip.includes(item))
            return
        const type = typeOf(item)
        const name = item.objectName ?? ""
        if (!_styled.has(item)) {
            let made = []
            for (const rule of parsed) {
                if (_matches(rule.parts, type, name, ancestors))
                    made = made.concat(_apply(item, rule))
            }
            _styled.set(item, made)
        }
        const here = ancestors.concat([{ type: type, name: name }])
        const children = item.children
        for (let i = 0; i < children.length; ++i)
            _walk(children[i], here, parsed)
    }

    function _clear() {
        for (const made of _styled.values()) {
            for (const binding of made) {
                // (gone with its item already)
                try {
                    if (binding && binding.when !== undefined)
                        binding.destroy()
                } catch (e) {
                }
            }
        }
        _styled = new Map()
    }

    // every item not styled yet (all of them after the rules changed)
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
        // (the items gone since the last pass: forgotten)
        for (const item of Array.from(_styled.keys())) {
            let gone = true
            try {
                gone = !item || item.width === undefined
            } catch (e) {
            }
            if (gone)
                _styled.delete(item)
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
