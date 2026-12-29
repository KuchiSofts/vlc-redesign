/****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 ****************************************************************************/
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Templates as T
import QtQuick.Window
import VLC.Dialogs
import VLC.MainInterface
import VLC.Style
import VLC.Util
import VLC.Widgets as Widgets

// The theme editor (Settings > General > Appearance > Colors > Edit theme): a
// window of its own that reads as part of VLC's, always on its side (its
// height; the other side when there is no room, inside it when there is none
// on either). Every change is drawn on the interface as it is made.
//
//  - Pick: click any element of VLC; its background and text colors open here
//  - Themes: the ones that come with VLC, Original and Slate
//  - Visual: a sample, palettes to start from (a hue, or any color), and each
//    role's color: the color picker, its hex, the texts' contrast
//  - Code: the theme as CSS custom properties (RedesignPalette::parse), with
//    colors, line numbers, and what it cannot read, line by line
//
// Import and Export read and write the theme as a .css file. Apply keeps the
// theme (Custom); Cancel, Escape or the close button put back what was shown
// before. On closing, Settings opens again at Appearance.
Window {
    id: root
    objectName: "redesignThemeEditor"

    // a window inherits from its transient parent, which sets no palette
    Theme.palette: VLCStyle.palette
    Theme.colorSet: Theme.Window

    // the theme's text being edited
    property string text: ""
    // the scheme edited, and shown on the interface (Dark or Light)
    property bool editingDark: VLCStyle.palette.isDark
    // the height of the code under the visual side (its divider is dragged)
    property real codeHeight: px(260)
    // the visual side writing in the code (not a typed change)
    property bool _syncing: false
    // the rule of the code the pointer is on, and the picked element's while
    // the pointer is on its panel: their elements are shown in VLC
    property string hoveredSelector: ""
    property bool panelHovered: false
    // the completion of the code: [{ text, hint, insert, back }], the one
    // chosen, and where the word it completes starts
    property var completions: []
    property int completionIndex: 0
    property int completionStart: -1
    // the elements of VLC by their names (asked when the editor opens, and
    // again while it is open)
    property var elementNames: []
    property var issues: []
    property string message: ""
    // the element picked in VLC: { name, background, text }, each color
    // { drawn, design } (ThemeElementPicker)
    property var picked: null
    // which of the picked element's chain is edited (0: itself)
    property int pickedLevel: 0
    readonly property var pickedElement: picked && picked.chain && picked.chain.length > 0
                                         ? picked.chain[Math.min(pickedLevel, picked.chain.length - 1)] : null
    // the rule edited: for this element alone (the selector the styler writes
    // for it), or for every element like it (its kind)
    property bool pickedAll: false
    property string pickedUnique: ""
    readonly property string pickedSelector: !pickedElement ? "" : pickedAll ? pickedElement.kind : pickedUnique
    // (how many elements the rule names: counted when the rule changes, in
    // a handler; a binding here would wake at every item made in VLC)
    property int pickedCount: 0
    onPickedSelectorChanged: {
        const styler = VLCStyle.themeStyler
        pickedCount = pickedSelector.length > 0 && styler ? styler.matching(pickedSelector, 500).length : 0
    }
    function _updatePickedUnique() {
        const styler = VLCStyle.themeStyler
        if (!pickedElement || !styler) {
            pickedUnique = ""
            return
        }
        // the element itself is needed to write its own selector: gone (its
        // page left, its row scrolled away), a rule for it alone cannot be
        // written, and one for all its like must not be by mistake
        let selector = ""
        try {
            const item = pickedElement.item
            if (item && item.width !== undefined) {
                selector = styler.uniqueSelector(item)
                // (still in the interface: its own selector names it)
                if (!styler.matching(selector, 50).includes(item))
                    selector = ""
            }
        } catch (e) {
        }
        if (selector.length === 0) {
            picked = null
            say(qsTr("That element is gone. Pick it again."), false)
            return
        }
        pickedUnique = selector
    }
    // what the theme gives it already: { property: value }
    readonly property var pickedOverrides: pickedSelector.length > 0
                                           ? controller.elementValues(text, pickedSelector, editingDark) : ({})
    // its properties' names: the element's own, then what the theme adds
    // (changed only when the names do: the rows stay, a field keeps its focus)
    property var pickedNames: []
    function _updatePickedNames() {
        const names = pickedElement ? Object.keys(pickedElement.values) : []
        for (const name in pickedOverrides) {
            if (!names.includes(name))
                names.push(name)
        }
        if (names.join("|") !== pickedNames.join("|"))
            pickedNames = names
    }
    onPickedElementChanged: {
        _updatePickedUnique()
        _updatePickedNames()
    }
    onPickedOverridesChanged: _updatePickedNames()
    // a property of the element edited (an empty value: back to VLC's own)
    function setElementProperty(name, value) {
        if (pickedSelector.length === 0 || String(name).trim().length === 0)
            return
        setText(controller.withElementProperty(text, pickedSelector, String(name).trim(), String(value).trim()))
    }
    // a color of the theme's text as a color to draw (never an error: grey)
    function safeColor(css) {
        let color = null
        try {
            color = Qt.color(qtColor(String(css).trim()))
        } catch (e) {
        }
        return color !== null && color !== undefined && color.r !== undefined ? color : Qt.color("#808080")
    }
    // a color property of the element: the color picker, the property set as it moves
    function editElementColor(name, shown) {
        picker.elementProperty = name
        picker.role = "element"
        picker.openWith(safeColor(shown))
    }
    // an icon of the element: a picture of the user's, kept in the theme
    function replaceIcon(name) {
        const file = filePicker.chooseOpenFile(qsTr("Choose a picture…"), "PNG, JPEG (*.png *.jpg *.jpeg)")
        if (!file)
            return
        const data = controller.iconData(file)
        if (data.length === 0) {
            say(qsTr("The file could not be read."), true)
            return
        }
        say("", false)
        setElementProperty(name, data)
    }
    property bool messageIsError: true
    function say(what, isError) {
        messageIsError = isError
        message = what
    }
    // A text field that commits on editingFinished (a picked element's
    // property, a 3-digit role hex; not the new-property fields, which wait
    // for their Add) keeps focus when a Button is clicked:
    // commit it before Apply, Copy or Export reads `text`
    function _commitFocusedField() {
        const focused = root.activeFocusItem
        if (focused && focused !== codeArea && focused.cursorPosition !== undefined)
            focused.focus = false
    }
    // the theme as text, to and from the clipboard: how it is shared
    function copyTheme() {
        _commitFocusedField()
        controller.copyText(text)
        say(qsTr("Copied. Paste it in a post to share it."), false)
    }
    function pasteTheme() {
        // (the lines of a code fence around it are taken out where it is read)
        const content = controller.clipboardText()
        if (content.indexOf("{") < 0 || content.indexOf("}") < 0) {
            say(qsTr("The clipboard does not hold a theme."), true)
            return
        }
        say("", false)
        setText(content)
    }

    readonly property var values: controller.values(text, editingDark)
    readonly property string scheme: editingDark ? "dark" : "light"
    readonly property bool rightToLeft: MainCtx.rightToLeft

    property string _startPalette
    property string _startTheme
    property string _startAccent
    // the accent shown when it opened, as a color (_startAccent may be
    // "system": Follow the Windows accent color)
    property string _startAccentColor
    property bool _applied: false

    function px(v) { return VLCStyle.dp(v, VLCStyle.scale) }
    function c(dark, light) { return VLCStyle.redesign.color(dark, light) }
    function hexOf(color) {
        const s = Qt.color(color).toString()
        return (s.length === 9 ? "#" + s.slice(3) : s).toLowerCase()
    }
    // a color of the theme's text ("#rrggbbaa" puts the alpha last, Qt
    // first) as Qt reads it
    function qtColor(css) {
        const s = String(css)
        return s.length === 9 && s[0] === "#" ? "#" + s.slice(7, 9) + s.slice(1, 7) : s
    }

    // Opens on the palette shown: its theme (or one that draws the interface
    // as the palette does), its accent in it
    function openWith(palette, theme, accent) {
        // (open already: its own start stays)
        if (visible) {
            raise()
            requestActivate()
            return
        }
        _startPalette = MainCtx.paletteChoice
        _startTheme = MainCtx.paletteTheme
        _startAccent = VLCStyle.redesign.accentChoice
        _startAccentColor = hexOf(accent)
        _applied = false
        _userChanged = false
        say("", false)
        picked = null
        pickedAll = false
        hoveredSelector = ""
        editingDark = VLCStyle.palette.isDark
        themeBridge.begin()
        let start = palette === "custom" && theme.trim().length > 0 ? theme
                                                                     : MainCtx.paletteThemeText(palette, accent)
        start = controller.withProperty(start, "accent", hexOf(accent), "")
        setText(start)
        place()
        show()
        place()
        raise()
        requestActivate()
        Qt.callLater(refreshElementNames)
    }

    function setText(value) {
        // (a file of Windows: its line ends as the code view keeps them, or
        // every change after would rewrite the whole text)
        value = String(value).replace(/\r\n?/g, "\n").replace(/\u00a0/g, " ")
        if (visible)
            _userChanged = true
        text = value
        syncCode(value)
        issues = controller.check(value)
        // shown while it changes: a preview every 50 ms at most, the last
        // one always (not a wait for the changes to end)
        if (!previewTimer.running)
            previewTimer.start()
    }
    // The code given the text: only what changed is replaced (the view stays
    // where it is, one line is colored again), and that line is shown
    function syncCode(value) {
        const old = codeArea.text
        if (old === value)
            return
        const most = Math.min(old.length, value.length)
        let a = 0
        while (a < most && old.charCodeAt(a) === value.charCodeAt(a))
            ++a
        let endOld = old.length
        let endNew = value.length
        while (endOld > a && endNew > a && old.charCodeAt(endOld - 1) === value.charCodeAt(endNew - 1)) {
            --endOld
            --endNew
        }
        _syncing = true
        if (old.length === 0 || a === 0 && endOld === old.length) {
            codeArea.text = value
        } else {
            if (endOld > a)
                codeArea.remove(a, endOld)
            if (endNew > a)
                codeArea.insert(a, value.slice(a, endNew))
        }
        _syncing = false
        completions = []
        if (visible && old.length > 0)
            showInCode(Math.min(a, value.length))
    }
    // a place of the code brought into view, its line lit for a moment
    function showInCode(position) {
        const r = codeArea.positionToRectangle(position)
        if (r.y < codeFlick.contentY || r.y + r.height > codeFlick.contentY + codeFlick.height)
            codeFlick.contentY = Math.max(0, Math.min(Math.max(0, codeFlick.contentHeight - codeFlick.height),
                                                      r.y - codeFlick.height / 3))
        // (the line's own height: one with letters of another font is taller)
        flashLine.y = r.y
        flashLine.height = r.height
        flashFade.restart()
    }

    // ---- the code's rules
    readonly property var rootSelectors: [":root", "html", ".dark", ".light", ":root.dark", ":root.light"]
    // The selector of the rule a place of the code is in (its selector's line
    // to its closing brace); "" in none
    function selectorAt(position) {
        const t = codeArea.text
        let from = 0
        for (let i = 0; i < t.length; ++i) {
            const ch = t[i]
            if (ch === "/" && t[i + 1] === "*") {
                const end = t.indexOf("*/", i + 2)
                i = end < 0 ? t.length : end + 1
                from = i + 1
            } else if (ch === "}") {
                from = i + 1
            } else if (ch === "{") {
                const raw = t.slice(from, i)
                const head = raw.trim()
                const headStart = from + (raw.length - raw.replace(/^\s+/, "").length)
                from = i + 1
                if (head.startsWith("@media"))
                    continue
                const close = t.indexOf("}", i)
                const end = close < 0 ? t.length : close
                if (position >= headStart && position <= end)
                    return rootSelectors.includes(head.toLowerCase()) ? "" : head.replace(/\s+/g, " ")
                i = end
                from = end + 1
            }
        }
        return ""
    }
    // What is typed at a place of the code: { kind: "selector" | "property" |
    // "value", selector, property, word, wordStart }; null in a comment
    function contextAt(position) {
        const t = codeArea.text.slice(0, position)
        if (t.lastIndexOf("/*") > t.lastIndexOf("*/"))
            return null
        let open = -1
        let head = ""
        let from = 0
        for (let i = 0; i < t.length; ++i) {
            const ch = t[i]
            if (ch === "{") {
                const h = t.slice(from, i).trim()
                from = i + 1
                if (!h.startsWith("@media")) {
                    open = i
                    head = h.replace(/\s+/g, " ")
                }
            } else if (ch === "}") {
                open = -1
                head = ""
                from = i + 1
            }
        }
        if (open < 0) {
            const word = t.slice(from).split(/[\s>]+/).pop()
            return { kind: "selector", selector: "", property: "", word: word, wordStart: position - word.length }
        }
        const declaration = t.slice(Math.max(open + 1, t.lastIndexOf(";") + 1))
        const colon = declaration.indexOf(":")
        if (colon >= 0) {
            const word = declaration.slice(colon + 1).replace(/^\s+/, "")
            return { kind: "value", selector: head, property: declaration.slice(0, colon).trim(), word: word,
                     wordStart: position - word.length }
        }
        const word = declaration.replace(/^\s+/, "")
        return { kind: "property", selector: head, property: "", word: word, wordStart: position - word.length }
    }
    // The completion for what is typed (forced: asked with Ctrl+Space, an
    // empty word completes too)
    function updateCompletions(forced) {
        if (!codeArea.activeFocus || _syncing) {
            completions = []
            return
        }
        const context = contextAt(codeArea.cursorPosition)
        let list = []
        if (context && (context.word.length > 0 || forced === true) && !/[\n;{}]/.test(context.word)) {
            const word = context.word.toLowerCase()
            const styler = VLCStyle.themeStyler
            let start = context.wordStart
            const isRoot = rootSelectors.includes(context.selector.toLowerCase())
            // (an element's state, "PlayButton:ho": what follows its colon)
            // (not in "@media (prefers-color-scheme:")
            const colon = context.kind === "selector" && /^[#A-Za-z_]/.test(context.word)
                          ? context.word.lastIndexOf(":") : -1
            if (colon > 0) {
                const typed = word.slice(colon + 1)
                list = (styler ? styler.stateNames : []).filter(name => name.startsWith(typed) && name !== typed)
                    .map(name => ({ text: ":" + name, hint: "", insert: name, back: 0 }))
                start = context.wordStart + colon + 1
            } else if (context.kind === "selector") {
                list = [":root", "@media (prefers-color-scheme: dark)", "@media (prefers-color-scheme: light)"]
                    .concat(elementNames)
                    .filter(name => name.toLowerCase().includes(word) && name.toLowerCase() !== word)
                    .map(name => name.startsWith("@media")
                         ? { text: name, hint: "", insert: name + " {\n  :root {\n    \n  }\n}", back: 6 }
                         : { text: name, hint: "", insert: name + " {\n    \n}", back: 2 })
            } else if (context.kind === "property") {
                const properties = isRoot
                    ? ["accent", "logo"].concat(controller.roleNames()).map(role => ({ name: "--" + role, value: String(roleColor(role)) }))
                        .concat([{ name: "--logo-background", value: "#191919" }, { name: "--logo-shape", value: "rounded" },
                                 { name: "--logo-size", value: "76%" }, { name: "--logo-radius", value: "22%" },
                                 { name: "--logo-gradient", value: "none" }, { name: "--logo-gradient-angle", value: "180deg" },
                                 { name: "--logo-border", value: "none" }, { name: "--logo-border-width", value: "0%" }])
                        .concat([{ name: "--glass", value: "on" }, { name: "--design-", value: "" }])
                    : (styler ? styler.propertiesOf(context.selector) : [])
                list = properties.filter(entry => entry.name.toLowerCase().includes(word))
                    .map(entry => ({ text: entry.name, hint: entry.value,
                                     insert: entry.name.endsWith("-") ? entry.name : entry.name + ": ", back: 0 }))
            } else {
                let values = []
                if (isRoot) {
                    if (context.property === "--glass") {
                        values = ["on", "off"]
                    } else if (context.property === "--logo-shape") {
                        values = logoShapes
                    } else if (context.property.startsWith("--")) {
                        // (the color the role has now)
                        const name = context.property.slice(2)
                        if (name === "accent" || name === "logo" || controller.roleNames().includes(name))
                            values = [String(roleColor(name))]
                    }
                } else if (styler) {
                    const entry = styler.propertiesOf(context.selector).find(e => e.name === context.property)
                    if (context.property === "source")
                        values = styler.iconNames().map(name => "icon(" + name + ")")
                    else if (entry && entry.kind === "boolean")
                        values = ["true", "false"]
                    else if (entry && entry.kind === "color")
                        values = [entry.value, "transparent", String(roleColor("accent"))]
                    else if (styler.valueNames(context.property).length > 0)
                        values = styler.valueNames(context.property)
                    else if (entry)
                        values = [entry.value]
                }
                list = values.filter((value, i) => value.toLowerCase().includes(word) && value.toLowerCase() !== word
                                                   && values.indexOf(value) === i)
                    .map(value => ({ text: value, hint: "", insert: value + ";", back: 0 }))
            }
            // (what starts with the word first)
            list.sort((x, y) => (x.text.toLowerCase().startsWith(word) ? 0 : 1) - (y.text.toLowerCase().startsWith(word) ? 0 : 1))
            completionStart = start
        }
        completions = list.slice(0, 8)
        completionIndex = 0
    }
    function acceptCompletion() {
        const chosen = completions[completionIndex]
        const start = completionStart
        completions = []
        if (!chosen || start < 0)
            return
        codeArea.remove(start, codeArea.cursorPosition)
        codeArea.insert(start, chosen.insert)
        codeArea.cursorPosition = start + chosen.insert.length - (chosen.back ?? 0)
    }

    // a role's color in the scheme edited (the accent, the logo: in both,
    // unless the theme gives the scheme edited one of its own)
    function setRole(role, value) {
        if (role === "logo-background") {
            setLogo(value, logoShape === "none" ? "rounded" : logoShape, logoSize)
            return
        }
        if (role === "icon-logo") {
            setIconLogo(value)
            return
        }
        // (the icon's: one for both schemes)
        if (role === "logo-gradient" || role === "logo-border") {
            setIconPart(role, value)
            return
        }
        if (role !== "accent" && role !== "logo") {
            setText(controller.withProperty(text, role, value, scheme))
            return
        }
        const both = controller.withProperty(text, role, value, "")
        const read = controller.values(both, editingDark)[role]
        setText(read !== undefined && Qt.colorEqual(qtColor(read), qtColor(value)) ? both
                : controller.withProperty(text, role, value, scheme))
    }

    // the app's icon: what is behind the logo, for both schemes
    readonly property var logoShapes: ["none", "circle", "rounded", "square"]
    readonly property string logoShape: values["logo-background"] === undefined || iconBackground.a === 0 ? "none" : values["logo-shape"] ?? "rounded"
    readonly property int logoSize: values["logo-size"] ?? 76
    readonly property int logoRadius: values["logo-radius"] ?? 22
    readonly property int logoAngle: values["logo-gradient-angle"] ?? 180
    readonly property int logoBorderWidth: values["logo-border-width"] ?? 0
    // what is behind the logo as the icon is drawn (RedesignPalette::iconTile:
    // "-g" in it is a second color, which one color twice is not)
    readonly property string iconTile: controller.iconTile(text)
    readonly property bool logoGradient: iconTile.includes("-g")
    function setIconPart(property, value) {
        setText(controller.withProperty(text, property, value, ""))
    }
    // a second color to start from: the background's own, towards black, or
    // towards white where it is dark
    function iconShade(color) {
        const from = Qt.color(color)
        const to = luminance(from) > 0.1 ? 0 : 1, by = to ? 0.3 : 0.45
        return hexOf(Qt.rgba(from.r + (to - from.r) * by, from.g + (to - from.g) * by, from.b + (to - from.b) * by, 1))
    }
    function setLogo(background, shape, size) {
        let theme = controller.withProperty(text, "logo-background", background, "")
        theme = controller.withProperty(theme, "logo-shape", shape, "")
        setText(controller.withProperty(theme, "logo-size", size + "%", ""))
    }
    // (one icon for both schemes, as RedesignPalette::iconLook takes it)
    readonly property color iconLogo: qtColor(controller.values(text, true)["logo"]
                                              ?? controller.values(text, false)["logo"] ?? "#d37918")
    readonly property color iconBackground: qtColor(roleColor("logo-background"))
    function setIconLogo(color) {
        let theme = controller.withProperty(text, "logo", color, "")
        for (const scheme of ["dark", "light"])
            if (!Qt.colorEqual(qtColor(controller.values(theme, scheme === "dark")["logo"]), qtColor(color)))
                theme = controller.withProperty(theme, "logo", color, scheme)
        setText(theme)
    }
    function setLogoDesign(design) {
        let theme = controller.withProperty(text, "logo-background", design.background, "")
        theme = controller.withProperty(theme, "logo-shape", design.shape, "")
        theme = controller.withProperty(theme, "logo-size", (design.size ?? 76) + "%", "")
        // (a part the design leaves out: the usual one again, where the theme names it)
        for (const [property, value, unit, usual] of [["logo-radius", design.radius, "%", 22],
                                                      ["logo-gradient", design.gradient, "", "none"],
                                                      ["logo-gradient-angle", design.angle, "deg", 180],
                                                      ["logo-border", design.border, "", "none"],
                                                      ["logo-border-width", design.borderWidth, "%", 0]])
            if (value !== undefined || new RegExp("--" + property + "\\s*:", "i").test(theme))
                theme = controller.withProperty(theme, property, (value ?? usual) + unit, "")
        setText(theme)
        setIconLogo(design.logo)
    }
    readonly property var logoDesigns: [
        { logo: "#d37918", background: "#191919", shape: "none" },
        { logo: "#d37918", background: "#191919", shape: "rounded" },
        { logo: "#ffffff", background: "#d37918", shape: "rounded" },
        { logo: "#d37918", background: "#ffffff", shape: "circle" },
        { logo: "#ffffff", background: "#4f6bd8", shape: "rounded" },
        { logo: "#ffffff", background: "#8a4fd0", shape: "circle" },
        { logo: "#191919", background: "#f2c230", shape: "rounded" },
        { logo: "#4fe0a0", background: "#10231a", shape: "circle" },
        // (with a second color, a frame, other corners)
        { logo: "#ffffff", background: "#f2994a", shape: "rounded", gradient: "#c9461a" },
        { logo: "#ffffff", background: "#5b7cfa", shape: "rounded", radius: 34, gradient: "#8a4fd0", angle: 135 },
        { logo: "#d37918", background: "#191919", shape: "circle", borderWidth: 4 },
        { logo: "#ffffff", background: "#191919", shape: "rounded", radius: 12, border: "#ffffff", borderWidth: 5 }
    ]
    // the icon as Windows and the window show it: drawn by the one who draws
    // those (ImageHelper::logoOnTile), with what is behind the logo as
    // ThemeEditorController gives it
    component AppIcon: Image {
        property color logo
        property string tile
        height: width
        sourceSize: Qt.size(width, height)
        // (the picture before stays until the next one is drawn: a slider
        // names a new one at every step)
        retainWhileLoading: true
        source: SVGColorImage.colorize("qrc:///redesign/logo.svg").any({ "#D37918": logo }).tile(tile).uri()
    }
    // a number of the icon: its name and a slider (the names in one column)
    FontMetrics {
        id: iconLabelMetrics
        font.family: VLCStyle.redesign.fontFamily
        font.pixelSize: root.px(13)
    }
    readonly property real iconLabelWidth: Math.ceil(Math.max(
        ...[qsTr("Size"), qsTr("Radius"), qsTr("Rotate"), qsTr("Outline thickness")].map(name => iconLabelMetrics.advanceWidth(name))))
    component IconSlider: Item {
        id: iconSlider
        property alias name: iconSliderLabel.text
        property alias from: iconSliderControl.from
        property alias to: iconSliderControl.to
        property int shown
        // (the number beside the slider, written as the theme's text has it)
        property string unit: "%"
        signal moved(int value)
        width: parent?.width ?? 0
        height: root.px(24)
        Text {
            id: iconSliderLabel
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            width: Math.max(implicitWidth, root.iconLabelWidth)
            color: root.c("#eaeaea")
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: root.px(13)
        }
        SettingsSlider {
            id: iconSliderControl
            anchors.left: iconSliderLabel.right
            anchors.leftMargin: root.px(12)
            anchors.right: iconSliderValue.left
            anchors.rightMargin: root.px(8)
            anchors.verticalCenter: parent.verticalCenter
            stepSize: 1
            Accessible.name: iconSliderLabel.text
            Binding on value {
                value: iconSlider.shown
                when: !iconSliderControl.pressed
                restoreMode: Binding.RestoreNone
            }
            onMoved: iconSlider.moved(Math.round(value))
        }
        Text {
            id: iconSliderValue
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            // (as wide as the widest of them, "359°": the sliders end in one line)
            width: root.px(34)
            horizontalAlignment: Text.AlignRight
            textFormat: Text.PlainText
            text: Math.round(iconSliderControl.value) + iconSlider.unit
            color: root.c("#969696")
            font.family: MainCtx.redesignMonoFontFamily
            font.pixelSize: root.px(11)
        }
    }

    function roleColor(role) {
        const given = values[role]
        if (given !== undefined)
            return given
        if (role === "accent")
            return hexOf(VLCStyle.redesign.accent)
        if (role === "logo")
            return "#d37918"
        if (role === "logo-background")
            return "#191919"
        return hexOf(MainCtx.paletteSample("custom", text, controller.roleGrey(role, editingDark), editingDark))
    }

    // WCAG contrast of two colors
    function luminance(color) {
        const col = Qt.color(color)
        const lin = (v) => v <= 0.04045 ? v / 12.92 : Math.pow((v + 0.055) / 1.055, 2.4)
        return 0.2126 * lin(col.r) + 0.7152 * lin(col.g) + 0.0722 * lin(col.b)
    }
    function contrast(a, b) {
        const la = luminance(a)
        const lb = luminance(b)
        return (Math.max(la, lb) + 0.05) / (Math.min(la, lb) + 0.05)
    }

    // (a change made here, by hand or in the code)
    property bool _userChanged: false
    function preview() {
        if (!visible)
            return
        MainCtx.previewPalette("custom", text)
        // rules a start left off: a change made here previews them (without
        // clearing the guard until Apply), once the changed theme is shown
        if (_userChanged && MainCtx.paletteRulesOff)
            MainCtx.previewPaletteRules(true)
        // (compared as colors: the choice may be "system")
        const accent = values["accent"]
        if (accent === undefined)
            return
        const wanted = hexOf(qtColor(accent))
        if (wanted === _startAccentColor)
            VLCStyle.redesign.accentChoice = _startAccent
        else if (wanted !== hexOf(VLCStyle.redesign.accent))
            VLCStyle.redesign.accentChoice = wanted
    }

    // The theme kept (Custom), its accent with it (the one it opened with: no
    // new choice, Follow the Windows accent color stays on)
    function apply() {
        _commitFocusedField()
        previewTimer.stop()
        preview()
        _applied = true
        MainCtx.savePalette("custom", text)
        const accent = hexOf(qtColor(roleColor("accent")))
        if (accent !== _startAccentColor)
            MainCtx.setSettingValue("redesign/accent", accent)
        hide()
    }

    function cancel() {
        hide()
    }

    function importTheme() {
        const file = filePicker.chooseOpenFile(qsTr("Import…"), "CSS (*.css);;* (*)")
        if (!file)
            return
        const content = controller.readFile(file)
        if (content.trim().length === 0) {
            say(qsTr("The file could not be read."), true)
            return
        }
        say("", false)
        setText(content)
    }

    function exportTheme() {
        _commitFocusedField()
        const file = filePicker.chooseSaveFile(qsTr("Export…"), controller.exportPath())
        if (!file)
            return
        if (controller.writeFile(file, text))
            say("", false)
        else
            say(qsTr("The file could not be saved."), true)
    }

    // the cursor on a line of the code (from 1)
    function goToLine(line) {
        const lines = codeArea.text.split("\n")
        let position = 0
        for (let i = 0; i < Math.min(line - 1, lines.length); ++i)
            position += lines[i].length + 1
        codeArea.cursorPosition = position
        showInCode(position)
        codeArea.forceActiveFocus()
    }

    readonly property var roleNames: ({
        "background": qsTr("Background"),
        "surface": qsTr("Panels"),
        "surface-hover": qsTr("Hover"),
        "field": qsTr("Fields"),
        "border": qsTr("Lines"),
        "text": qsTr("Text"),
        "text-secondary": qsTr("Secondary text"),
        "text-muted": qsTr("Muted text"),
        "text-disabled": qsTr("Disabled text"),
        "accent": qsTr("Accent color"),
        "logo": qsTr("Logo"),
        "icon-logo": qsTr("Logo"),
        "logo-background": qsTr("Background"),
        "logo-gradient": qsTr("Gradient"),
        "logo-border": qsTr("Outline color")
    })
    // the contrast a text needs on the background (AA: 4.5 for text, 3 for
    // what is less read)
    readonly property var textRoles: ({ "text": 4.5, "text-secondary": 3, "text-muted": 3 })
    // the roles of the scheme edited (in light, the muted text is the text)
    readonly property var editedRoles: controller.roleNames().filter(role => editingDark || role !== "text-muted")
                                       .concat(["accent", "logo"])
    // to start from: hues of a moderate color (a tint of a third of its
    // chroma: Slate's strength, about)
    readonly property var startColors: ["#5f8fc9", "#4fa3a0", "#6a9f6a", "#9a7bc4", "#c47b9a", "#c98a5f", "#b5a06a"]
    // the themes that come with VLC (themes/*.css)
    readonly property var builtInThemes: controller.builtInThemes()

    ThemeEditorController {
        id: controller
        commentColor: root.c("#6b6b6b")
        selectorColor: VLCStyle.redesign.accent
        propertyColor: root.editingDark ? "#8fb8e8" : "#1f5fa8"
        valueColor: root.c("#eaeaea")
        errorColor: root.c("#e15033", "#7a1414")
    }
    Widgets.FilePicker { id: filePicker; ctx: MainCtx }
    // the scheme shown while it is edited, and back on closing
    OnboardingController { id: themeBridge; ctx: MainCtx }

    // the elements shown in VLC, as a browser's inspector shows them: the
    // rule of the code under the pointer, or the picked element's rule while
    // the pointer is on its panel
    Binding {
        target: VLCStyle
        property: "themeHighlight"
        value: root.hoveredSelector.length > 0 ? root.hoveredSelector
                                               : root.panelHovered ? root.pickedSelector : ""
        when: root.visible
    }
    function refreshElementNames() {
        const styler = VLCStyle.themeStyler
        elementNames = styler ? styler.typeNames() : []
    }

    Timer {
        id: previewTimer
        interval: 50
        onTriggered: root.preview()
    }

    // the element picked in VLC
    Connections {
        target: VLCStyle
        enabled: root.visible
        function onThemeElementPicked(element) {
            root.pickedLevel = 0
            root.pickedAll = false
            root.picked = element
            root.requestActivate()
        }
    }

    // a color picked: drawn as it moves, put back on Cancel
    ColorPickerPopup {
        id: picker
        property string role
        // (role "element": the property of the picked element it sets)
        property string elementProperty
        accent: role === "accent"
        title: role === "element" ? elementProperty
               : root.roleNames[role] || (root.picked && role.startsWith("design-") ? root.picked.name : "")
                 || qsTr("Choose a color")
        swatches: role === "accent" ? VLCStyle.redesign.accentChoices.concat(vivid) : []
        onChanged: (value) => {
            if (role === "element")
                root.setElementProperty(elementProperty, root.hexOf(value))
            else if (role === "tint")
                root.setText(MainCtx.paletteThemeFromColor(value, root.qtColor(root.roleColor("accent"))))
            else if (role.startsWith("design-"))
                root.setText(controller.withProperty(root.text, role, root.hexOf(value), root.scheme))
            else
                root.setRole(role, root.hexOf(value))
        }
        property string _textBefore
        onAboutToShow: _textBefore = root.text
        onCanceled: root.setText(_textBefore)
    }

    // ---- the window: part of VLC's, on its side. It follows the main window
    // (place), takes its other side when there is no room there, and when
    // there is none on either side (maximized, full screen) the interface
    // makes room for it inside (VLCStyle.themeEditorInset): nothing of VLC is
    // ever under it. Its title bar is the main window's, and moves both.
    flags: Qt.Tool | Qt.FramelessWindowHint
    transientParent: MainCtx.intfMainWindow
    title: qsTr("Theme editor")
    color: VLCStyle.redesign.color(VLCStyle.redesign.windowBackground, "#c2c2c1")
    width: px(440)
    minimumWidth: px(380)
    minimumHeight: px(420)

    // on the start side of the main window, not its end side (kept)
    property bool onStartSide: String(MainCtx.settingValue("redesign/theme-editor-start-side", false)) === "true"
    readonly property var _main: MainCtx.intfMainWindow
    // on the left of the main window, as placed
    readonly property bool _onLeft: !!_main && x + width / 2 < _main.x + _main.width / 2

    function switchSide() {
        onStartSide = !onStartSide
        MainCtx.setSettingValue("redesign/theme-editor-start-side", onStartSide)
        place()
    }

    function place() {
        if (!_main)
            return
        // beside the main window (MainCtx: the screen's available area, the
        // frames), its height; never shorter than its own minimum
        MainCtx.placeWindowBesideParent(root, rightToLeft !== onStartSide, 0)
        minimumHeight = px(420)
        height = Math.max(px(420), height)
        // (the shadow margin of the main window's drawn frame, Linux: left out)
        const margin = (MainCtx.windowSuportExtendedFrame && MainCtx.clientSideDecoration
                        && _main.visibility === Window.Windowed) ? MainCtx.windowExtendedMargin : 0
        if (margin > 0) {
            x += (x + width / 2 < _main.x + _main.width / 2) ? margin : -margin
            y += margin
            height = Math.max(minimumHeight, height - 2 * margin)
        }
        // no room beside it: over the main window's side, where the interface
        // makes room
        const mainLeft = _main.x + margin
        const mainRight = _main.x + _main.width - margin
        const overlap = Math.max(0, Math.min(x + width, mainRight) - Math.max(x, mainLeft))
        VLCStyle.themeEditorInsetOnLeft = x + width / 2 < _main.x + _main.width / 2
        // (Wayland places the windows itself: nowhere known to make room)
        VLCStyle.themeEditorInset = overlap > 1 && !_wayland ? overlap : 0
    }
    readonly property bool _wayland: Qt.platform.pluginName.startsWith("wayland")
    Connections {
        target: root._main
        enabled: root.visible
        function onXChanged() { root.place() }
        function onYChanged() { root.place() }
        function onWidthChanged() { root.place() }
        function onHeightChanged() { root.place() }
        function onVisibilityChanged() { root.place() }
    }
    // (resized by its outer side: the room made inside follows)
    onWidthChanged: if (visible && VLCStyle.themeEditorInset > 0) Qt.callLater(place)

    // VLC quits with the editor open: the scheme it showed back first (the
    // one chosen is the one saved), no Settings opened again
    property bool _quitting: false
    Connections {
        target: MainCtx
        function onInterfaceUnloading() {
            if (!root.visible)
                return
            root._quitting = true
            previewTimer.stop()
            codeCheck.stop()
            VLCStyle.themePicking = false
            MainCtx.previewPaletteRules(false)
            themeBridge.cancel()
        }
    }

    onVisibleChanged: {
        if (visible)
            return
        previewTimer.stop()
        codeCheck.stop()
        VLCStyle.themePicking = false
        VLCStyle.themeEditorInset = 0
        picked = null
        hoveredSelector = ""
        completions = []
        if (_quitting)
            return
        if (!_applied) {
            MainCtx.previewPaletteRules(false)
            MainCtx.previewPalette(_startPalette, _startTheme)
            VLCStyle.redesign.accentChoice = _startAccent
        }
        // the scheme it showed, back to the one chosen
        themeBridge.cancel()
        // back to Settings, where it was opened
        DialogsProvider.prefsDialogSection("general")
    }

    // the system's close (Alt+F4): Cancel, the window kept for next time
    onClosing: (close) => {
        close.accepted = false
        root.cancel()
    }

    // (no white flash as it opens: Windows' composition)
    Component.onCompleted: {
        if (MainCtx.createWindowWithoutRedirectionSurface)
            MainCtx.createWindowWithoutRedirectionSurface(this)
    }

    Shortcut {
        sequences: [StandardKey.Cancel]
        // (a held Escape that closed the colour picker never goes on to cancel the editor)
        autoRepeat: false
        onActivated: {
            if (VLCStyle.themePicking) {
                VLCStyle.themePicking = false
                return
            }
            // (while a value is typed: out of its field, the editor stays;
            // a second Escape closes it)
            const focused = root.activeFocusItem
            if (focused && focused.cursorPosition !== undefined) {
                applyButton.forceActiveFocus(Qt.TabFocusReason)
                return
            }
            root.cancel()
        }
    }

    // The title bar, as the main window's (its height, its color, its close
    // button: the two read as one window). Dragged, it moves the main window,
    // and this one with it.
    Rectangle {
        id: titleBar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        height: VLCStyle.redesign.topbarHeight
        color: VLCStyle.redesign.color(VLCStyle.redesign.playerTopbarBackground)

        FontMetrics {
            id: titleMetrics
            font: titleText.font
        }
        Text {
            id: titleText
            anchors.horizontalCenter: parent.horizontalCenter
            width: Math.max(0, parent.width - 2 * (closeButton.width + VLCStyle.margin_normal))
            height: parent.height
            textFormat: Text.PlainText
            text: qsTr("Theme editor")
            color: VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e")
            font.family: VLCStyle.redesign.fontFamily
            font.pixelSize: VLCStyle.redesign.fontNormal
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignTop
            topPadding: VLCStyle.redesign.textBaseline(Math.round((height - Math.round(1.2109375 * font.pixelSize)) / 2),
                                                       font.pixelSize) - titleMetrics.ascent
            elide: Text.ElideRight
            Accessible.ignored: true
        }
        DragHandler {
            target: null
            grabPermissions: PointerHandler.TakeOverForbidden
            onActiveChanged: {
                if (!active || !root._main)
                    return
                // (Wayland moves a window only from a press on it: this one;
                // a full screen window is not moved)
                if (root._wayland)
                    root.startSystemMove()
                else if (root._main.visibility === Window.Windowed || root._main.visibility === Window.Maximized)
                    root._main.startSystemMove()
            }
        }
    }
    Widgets.CSDWindowButton {
        id: closeButton
        z: 4
        anchors.right: parent.right
        anchors.top: parent.top
        height: titleBar.height
        color: VLCStyle.redesign.color(VLCStyle.redesign.textMuted, "#2e2e2e")
        hoverColor: "#c42b1c"
        isThemeDark: VLCStyle.palette.isDark
        iconSource: "qrc:///redesign/player/close.svg"
        description: qsTr("Close")
        onClicked: root.cancel()
    }

    // the card, as the side bar's (its color, its corners, 8 from the edges)
    Rectangle {
        id: card
        anchors.top: titleBar.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: VLCStyle.margin_xsmall
        radius: VLCStyle.redesign.controlRadius
        color: VLCStyle.redesign.color(VLCStyle.redesign.sidebarBackground, "#ababaa")
    }

    // the window's 1 px frame on its outer sides (none on the main window's
    // side: one window)
    Repeater {
        model: 3
        Rectangle {
            required property int index
            z: 100
            color: VLCStyle.redesign.color(VLCStyle.redesign.windowBorder)
            x: index === 2 ? (root._onLeft ? 0 : parent.width - 1) : 0
            y: index === 1 ? parent.height - 1 : 0
            width: index === 2 ? 1 : parent.width
            height: index === 2 ? parent.height : 1
        }
    }
    // its outer side resizes it (5 px, clear of the card and its scroll bar)
    MouseArea {
        z: 99
        width: root.px(5)
        anchors.top: titleBar.bottom
        anchors.bottom: parent.bottom
        // (over the main window's side, its outer side is the screen's edge:
        // the inner one then)
        readonly property bool atLeft: root._onLeft !== (VLCStyle.themeEditorInset > 0)
        x: atLeft ? 0 : parent.width - width
        cursorShape: Qt.SizeHorCursor
        // (macOS: no system resize of a frameless window, done here)
        property bool manual: false
        property point pressedAt
        property rect startGeometry
        onPressed: (mouse) => {
            manual = !root.startSystemResize(atLeft ? Qt.LeftEdge : Qt.RightEdge)
            if (manual) {
                pressedAt = mapToGlobal(mouse.x, mouse.y)
                startGeometry = Qt.rect(root.x, root.y, root.width, root.height)
            }
        }
        onPositionChanged: (mouse) => {
            if (!manual || !pressed)
                return
            const dx = mapToGlobal(mouse.x, mouse.y).x - pressedAt.x
            if (!atLeft) {
                root.width = Math.max(root.minimumWidth, startGeometry.width + dx)
            } else {
                const w = Math.max(root.minimumWidth, startGeometry.width - dx)
                root.x = startGeometry.x + startGeometry.width - w
                root.width = w
            }
        }
    }

    FocusScope {
        id: content
        anchors.fill: card
        focus: true
        LayoutMirroring.enabled: root.rightToLeft
        LayoutMirroring.childrenInherit: true

        // Pick, the side, the scheme edited
        Item {
            id: header
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            height: root.px(52)

            // Pick: an element of VLC, its colors and properties here
            AbstractButton {
                id: pickButton
                objectName: "themeEditorPick"
                anchors.left: parent.left
                anchors.leftMargin: root.px(12)
                anchors.verticalCenter: parent.verticalCenter
                width: root.px(34)
                height: root.px(34)
                Accessible.name: qsTr("Pick an element")
                Accessible.checkable: true
                Accessible.checked: VLCStyle.themePicking
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Pick an element")
                ToolTip.delay: 500
                onClicked: VLCStyle.themePicking = !VLCStyle.themePicking
                background: Rectangle {
                    radius: root.px(4)
                    color: VLCStyle.themePicking ? root.c(VLCStyle.redesign.accentBackground)
                           : pickButton.hovered ? root.c("#292929", "#9c9c9b") : root.c("#202020", "#ababaa")
                    border.width: 1
                    border.color: pickButton.visualFocus || VLCStyle.themePicking ? VLCStyle.redesign.accent
                                                                                 : root.c("#353535", "#8e8e8d")
                }
                contentItem: Image {
                    source: "qrc:///redesign/icons/pick/default.svg"
                    sourceSize: Qt.size(VLCStyle.redesign.iconSize, VLCStyle.redesign.iconSize)
                    fillMode: Image.Pad
                    smooth: true
                }
            }
            // the other side of the main window
            AbstractButton {
                id: sideButton
                anchors.left: pickButton.right
                anchors.leftMargin: root.px(6)
                anchors.verticalCenter: parent.verticalCenter
                width: root.px(34)
                height: root.px(34)
                Accessible.name: qsTr("Move to the other side")
                ToolTip.visible: hovered
                ToolTip.text: qsTr("Move to the other side")
                ToolTip.delay: 500
                onClicked: root.switchSide()
                background: Rectangle {
                    radius: root.px(4)
                    color: sideButton.hovered ? root.c("#292929", "#9c9c9b") : "transparent"
                    border.width: sideButton.visualFocus ? 1 : 0
                    border.color: VLCStyle.redesign.accent
                }
                contentItem: Image {
                    source: "qrc:///redesign/icons/dock/default.svg"
                    sourceSize: Qt.size(VLCStyle.redesign.iconSize, VLCStyle.redesign.iconSize)
                    fillMode: Image.Pad
                    smooth: true
                    mirror: root._onLeft
                }
            }
            SettingsSegmented {
                id: schemeChoice
                anchors.right: parent.right
                anchors.rightMargin: root.px(12)
                anchors.verticalCenter: parent.verticalCenter
                width: Math.max(root.px(140), neededWidth)
                options: [{ text: qsTr("Dark"), value: true }, { text: qsTr("Light"), value: false }]
                value: root.editingDark
                onChosen: (value) => {
                    root.editingDark = value
                    // (an element picked in the other scheme: its colors were that scheme's)
                    root.picked = null
                    // the interface shown in it while it is edited
                    themeBridge.previewTheme(value ? 2 : 1)
                    root.issues = controller.check(root.text)
                }
            }
        }

        // ---- Visual
        Flickable {
            id: visualFlick
            anchors.top: header.bottom
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: divider.top
            clip: true
            contentHeight: visualColumn.implicitHeight + root.px(16)
            boundsBehavior: Flickable.StopAtBounds
            // (the app's own scroll bar: there whenever the page is longer,
            // not only while it moves)
            T.ScrollBar.vertical: Widgets.ScrollBarExt {
                Theme.palette: VLCStyle.palette
                policy: visualFlick.contentHeight > visualFlick.height ? T.ScrollBar.AlwaysOn : T.ScrollBar.AlwaysOff
            }

            Column {
                id: visualColumn
                x: root.px(12)
                width: visualFlick.width - root.px(24) - root.px(8)
                spacing: root.px(16)

                // A sample of the interface in the theme: a page, a panel
                // with its texts, a field, a row under the pointer, a line,
                // a button in the accent
                Rectangle {
                    width: parent.width
                    height: root.px(132)
                    radius: root.px(6)
                    color: root.c("#0e0e0e")
                    border.color: root.c("#373737")

                    Rectangle {
                        id: samplePanel
                        anchors.fill: parent
                        anchors.margins: root.px(12)
                        radius: root.px(4)
                        color: root.c("#191919")

                        Column {
                            anchors.left: parent.left
                            anchors.leftMargin: root.px(12)
                            anchors.right: sampleButton.left
                            anchors.rightMargin: root.px(12)
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: root.px(6)
                            Text {
                                text: "VLC"
                                color: root.c("#eaeaea")
                                font.family: VLCStyle.redesign.fontFamily
                                font.pixelSize: root.px(15)
                                font.weight: Font.DemiBold
                            }
                            Text {
                                text: "00:42 / 03:15"
                                color: root.c("#969696")
                                font.family: VLCStyle.redesign.fontFamily
                                font.pixelSize: root.px(12)
                            }
                            Rectangle {
                                width: parent.width
                                height: root.px(1)
                                color: root.c("#373737")
                            }
                            Rectangle {
                                width: parent.width
                                height: root.px(22)
                                radius: root.px(3)
                                color: root.c("#222222")
                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.left: parent.left
                                    anchors.leftMargin: root.px(8)
                                    text: "Sintel"
                                    color: root.c("#eaeaea")
                                    font.family: VLCStyle.redesign.fontFamily
                                    font.pixelSize: root.px(12)
                                }
                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.right: parent.right
                                    anchors.rightMargin: root.px(8)
                                    text: "14:48"
                                    color: root.c("#404040")
                                    font.family: VLCStyle.redesign.fontFamily
                                    font.pixelSize: root.px(12)
                                }
                            }
                        }
                        Column {
                            id: sampleButton
                            anchors.right: parent.right
                            anchors.rightMargin: root.px(12)
                            anchors.verticalCenter: parent.verticalCenter
                            spacing: root.px(8)
                            Rectangle {
                                width: root.px(92)
                                height: root.px(28)
                                radius: root.px(4)
                                color: VLCStyle.redesign.accentBackground
                                Text {
                                    anchors.centerIn: parent
                                    text: qsTr("OK")
                                    color: VLCStyle.redesign.accent
                                    font.family: VLCStyle.redesign.fontFamily
                                    font.pixelSize: root.px(13)
                                }
                            }
                            Rectangle {
                                width: root.px(92)
                                height: root.px(28)
                                radius: root.px(4)
                                color: root.c("#090909")
                                border.color: root.c("#373737")
                                Text {
                                    anchors.left: parent.left
                                    anchors.leftMargin: root.px(8)
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: root.roleColor("field")
                                    color: root.c("#8f8f8f")
                                    font.family: MainCtx.redesignMonoFontFamily
                                    font.pixelSize: root.px(12)
                                }
                            }
                            // the accent's bar (a slider's fill)
                            Rectangle {
                                width: root.px(92)
                                height: root.px(4)
                                radius: height / 2
                                color: root.c("#373737")
                                Rectangle {
                                    width: parent.width * 0.6
                                    height: parent.height
                                    radius: parent.radius
                                    color: VLCStyle.redesign.accent
                                }
                            }
                        }
                    }
                }

                // the element picked in VLC: its rule, property by property
                Rectangle {
                    visible: !!root.picked
                    width: parent.width
                    height: pickedColumn.implicitHeight + root.px(20)
                    radius: root.px(6)
                    color: root.c("#1b1b1b")
                    border.color: VLCStyle.redesign.accent
                    HoverHandler {
                        onHoveredChanged: root.panelHovered = hovered
                    }

                    Column {
                        id: pickedColumn
                        x: root.px(12)
                        y: root.px(10)
                        width: parent.width - root.px(24)
                        spacing: root.px(8)
                        Text {
                            width: parent.width
                            textFormat: Text.PlainText
                            text: root.picked ? (root.picked.name || qsTr("Pick an element")) : ""
                            color: root.c("#eaeaea")
                            font.family: VLCStyle.redesign.fontFamily
                            font.pixelSize: root.px(14)
                            font.weight: Font.DemiBold
                            horizontalAlignment: Text.AlignLeft
                            elide: Text.ElideRight
                        }
                        // itself, and what holds it: which one is edited
                        Flow {
                            width: parent.width
                            spacing: root.px(4)
                            visible: !!root.picked && !!root.picked.chain && root.picked.chain.length > 1
                            Repeater {
                                model: root.picked && root.picked.chain ? root.picked.chain : []
                                delegate: AbstractButton {
                                    id: levelChip
                                    required property var modelData
                                    required property int index
                                    readonly property bool chosen: index === root.pickedLevel
                                    height: root.px(24)
                                    width: levelText.implicitWidth + root.px(16)
                                    Accessible.name: modelData.name
                                    Accessible.checkable: true
                                    Accessible.checked: chosen
                                    onClicked: root.pickedLevel = index
                                    background: Rectangle {
                                        radius: height / 2
                                        color: levelChip.chosen ? root.c(VLCStyle.redesign.accentBackground)
                                               : levelChip.hovered ? root.c("#292929", "#9c9c9b") : root.c("#202020", "#ababaa")
                                        border.width: levelChip.visualFocus ? 1 : 0
                                        border.color: VLCStyle.redesign.accent
                                    }
                                    contentItem: Text {
                                        id: levelText
                                        textFormat: Text.PlainText
                                        text: levelChip.modelData.type
                                        color: levelChip.chosen ? VLCStyle.redesign.onAccent : root.c("#969696")
                                        font.family: MainCtx.redesignMonoFontFamily
                                        font.pixelSize: root.px(11)
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                    }
                                }
                            }
                        }
                        // the rule edited: this element alone, or every one like it
                        SettingsSegmented {
                            visible: !!root.pickedElement
                            width: parent.width
                            options: [{ text: qsTr("This element"), value: false },
                                      { text: qsTr("All alike"), value: true }]
                            value: root.pickedAll
                            onChosen: (value) => root.pickedAll = value
                        }
                        Item {
                            visible: !!root.pickedElement
                            width: parent.width
                            height: selectorText.implicitHeight
                            Text {
                                id: selectorText
                                anchors.left: parent.left
                                anchors.right: pickedCountChip.left
                                anchors.rightMargin: root.px(8)
                                textFormat: Text.PlainText
                                text: root.pickedSelector
                                color: root.c("#6b6b6b")
                                font.family: MainCtx.redesignMonoFontFamily
                                font.pixelSize: root.px(11)
                                horizontalAlignment: Text.AlignLeft
                                wrapMode: Text.WrapAnywhere
                                maximumLineCount: 4
                                elide: Text.ElideRight
                            }
                            // how many elements the rule names now
                            Rectangle {
                                id: pickedCountChip
                                anchors.right: parent.right
                                anchors.top: parent.top
                                width: pickedCountText.implicitWidth + root.px(12)
                                height: root.px(18)
                                radius: height / 2
                                color: root.pickedCount > 0 ? root.c(VLCStyle.redesign.accentBackground) : root.c("#202020", "#ababaa")
                                Text {
                                    id: pickedCountText
                                    anchors.centerIn: parent
                                    text: root.pickedCount
                                    color: root.pickedCount > 0 ? VLCStyle.redesign.onAccent : root.c("#6b6b6b", "#4d4d4d")
                                    font.family: MainCtx.redesignMonoFontFamily
                                    font.pixelSize: root.px(11)
                                }
                            }
                        }
                        // every property of the element edited: its value in
                        // VLC, or the theme's (in the accent). A color opens
                        // the color picker, an icon takes a picture.
                        Repeater {
                            model: root.pickedNames
                            delegate: Item {
                                id: propertyRow
                                required property string modelData
                                readonly property bool overridden: root.pickedOverrides[modelData] !== undefined
                                readonly property string shown: overridden ? String(root.pickedOverrides[modelData])
                                                                           : String(root.pickedElement?.values[modelData] ?? "")
                                readonly property string kind: root.pickedElement?.kinds[modelData]
                                                               ?? (modelData === "source" ? "icon"
                                                                   : /^#[0-9a-fA-F]{3,8}$/.test(shown) ? "color" : "")
                                width: pickedColumn.width
                                height: root.px(34)

                                Text {
                                    anchors.left: parent.left
                                    anchors.right: propertyTool.visible ? propertyTool.left : propertyField.left
                                    anchors.rightMargin: root.px(8)
                                    anchors.verticalCenter: parent.verticalCenter
                                    textFormat: Text.PlainText
                                    text: propertyRow.modelData
                                    color: propertyRow.overridden ? VLCStyle.redesign.accent : root.c("#969696")
                                    font.family: MainCtx.redesignMonoFontFamily
                                    font.pixelSize: root.px(12)
                                    horizontalAlignment: Text.AlignLeft
                                    elide: Text.ElideRight
                                }
                                // a color: its swatch (the color picker); an
                                // icon: a picture of the user's
                                AbstractButton {
                                    id: propertyTool
                                    visible: propertyRow.kind === "color" || propertyRow.kind === "icon"
                                    anchors.right: propertyField.left
                                    anchors.rightMargin: root.px(6)
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: root.px(26)
                                    height: root.px(26)
                                    Accessible.name: propertyRow.kind === "icon" ? qsTr("Choose a picture…")
                                                                                 : qsTr("Choose a color")
                                    onClicked: {
                                        if (propertyRow.kind === "icon")
                                            root.replaceIcon(propertyRow.modelData)
                                        else
                                            root.editElementColor(propertyRow.modelData, propertyRow.shown)
                                    }
                                    background: Rectangle {
                                        radius: root.px(4)
                                        color: propertyRow.kind === "color" ? root.safeColor(propertyRow.shown)
                                                                            : root.c("#202020", "#ababaa")
                                        border.width: propertyTool.visualFocus || propertyTool.hovered ? root.px(2) : 1
                                        border.color: propertyTool.visualFocus || propertyTool.hovered
                                                      ? VLCStyle.redesign.accent : root.c("#4c4c4c")
                                    }
                                    contentItem: Item {
                                        // (an icon: three dots)
                                        Row {
                                            visible: propertyRow.kind === "icon"
                                            anchors.centerIn: parent
                                            spacing: root.px(3)
                                            Repeater {
                                                model: 3
                                                Rectangle {
                                                    width: root.px(3)
                                                    height: width
                                                    radius: width / 2
                                                    color: root.c("#969696")
                                                }
                                            }
                                        }
                                    }
                                }
                                SettingsTextField {
                                    id: propertyField
                                    anchors.right: propertyReset.left
                                    anchors.rightMargin: root.px(4)
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: root.px(150)
                                    font.family: MainCtx.redesignMonoFontFamily
                                    Accessible.name: propertyRow.modelData
                                    inputMethodHints: Qt.ImhNoPredictiveText
                                    Binding on text {
                                        // (a picture in the theme: told, not its thousands of letters)
                                        value: propertyRow.shown.length > 80 ? "url(data:image/png…)" : propertyRow.shown
                                        when: !propertyField.activeFocus
                                        restoreMode: Binding.RestoreNone
                                    }
                                    onEditingFinished: {
                                        const typed = text.trim()
                                        if (typed !== propertyRow.shown && typed.length > 0 && !typed.endsWith("…)"))
                                            root.setElementProperty(propertyRow.modelData, typed)
                                    }
                                }
                                // back to VLC's own
                                AbstractButton {
                                    id: propertyReset
                                    anchors.right: parent.right
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: root.px(24)
                                    height: root.px(24)
                                    enabled: propertyRow.overridden
                                    opacity: enabled ? 1 : 0
                                    Accessible.name: qsTr("Remove %1").arg(propertyRow.modelData)
                                    onClicked: root.setElementProperty(propertyRow.modelData, "")
                                    background: Rectangle {
                                        radius: width / 2
                                        color: propertyReset.hovered ? root.c("#373737") : "transparent"
                                        border.width: propertyReset.visualFocus ? root.px(2) : 0
                                        border.color: VLCStyle.redesign.accent
                                    }
                                    contentItem: Item {
                                        Repeater {
                                            model: [45, -45]
                                            Rectangle {
                                                required property var modelData
                                                anchors.centerIn: parent
                                                width: root.px(10)
                                                height: Math.max(1, root.px(1.5))
                                                rotation: modelData
                                                color: root.c("#969696")
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        // any other property of the element, by its name
                        Item {
                            visible: !!root.pickedElement
                            width: parent.width
                            height: root.px(34)
                            SettingsTextField {
                                id: newPropertyName
                                anchors.left: parent.left
                                anchors.right: newPropertyValue.left
                                anchors.rightMargin: root.px(6)
                                anchors.verticalCenter: parent.verticalCenter
                                font.family: MainCtx.redesignMonoFontFamily
                                placeholderText: "implicitWidth"
                                Accessible.name: qsTr("Property")
                                inputMethodHints: Qt.ImhNoPredictiveText
                            }
                            SettingsTextField {
                                id: newPropertyValue
                                anchors.right: newPropertyAdd.left
                                anchors.rightMargin: root.px(6)
                                anchors.verticalCenter: parent.verticalCenter
                                width: root.px(110)
                                font.family: MainCtx.redesignMonoFontFamily
                                placeholderText: "40px"
                                Accessible.name: qsTr("Value")
                                inputMethodHints: Qt.ImhNoPredictiveText
                                onAccepted: newPropertyAdd.clicked()
                            }
                            ActionButton {
                                id: newPropertyAdd
                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                implicitWidth: root.px(56)
                                text: qsTr("Add")
                                enabled: newPropertyName.text.trim().length > 0 && newPropertyValue.text.trim().length > 0
                                onClicked: {
                                    root.setElementProperty(newPropertyName.text, newPropertyValue.text)
                                    newPropertyName.text = ""
                                    newPropertyValue.text = ""
                                }
                            }
                        }
                    }
                }

                // the themes that come with VLC, and Original and Slate
                Text {
                    width: parent.width
                    text: qsTr("Themes")
                    color: root.c("#8f8f8f")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: root.px(13)
                    horizontalAlignment: Text.AlignLeft
                }
                Grid {
                    id: themeGrid
                    width: parent.width
                    columns: 3
                    spacing: root.px(8)
                    readonly property real cellWidth: (width - spacing * (columns - 1)) / columns
                    Repeater {
                        model: root.builtInThemes
                        delegate: AbstractButton {
                            id: themeCard
                            required property var modelData
                            readonly property var colors: root.editingDark ? modelData.dark : modelData.light
                            width: themeGrid.cellWidth
                            height: root.px(78)
                            Accessible.name: modelData.name ?? ""
                            Accessible.description: modelData.description ?? ""
                            ToolTip.visible: hovered && !!modelData.description
                            ToolTip.text: modelData.description ?? ""
                            ToolTip.delay: 500
                            onClicked: root.setText(modelData.text)
                            background: Rectangle {
                                radius: root.px(6)
                                color: themeCard.colors.background
                                border.width: themeCard.visualFocus || themeCard.hovered ? root.px(2) : 1
                                border.color: themeCard.visualFocus || themeCard.hovered ? VLCStyle.redesign.accent
                                                                                        : root.c("#373737")
                                // a panel, a line of text, the accent
                                Rectangle {
                                    x: root.px(8); y: root.px(8)
                                    width: parent.width - root.px(16)
                                    height: root.px(30)
                                    radius: root.px(4)
                                    color: themeCard.colors.surface
                                    Rectangle {
                                        x: root.px(8); y: root.px(9)
                                        width: parent.width * 0.45; height: root.px(4)
                                        radius: height / 2
                                        color: themeCard.colors.text
                                    }
                                    Rectangle {
                                        x: root.px(8); y: root.px(18)
                                        width: parent.width * 0.3; height: root.px(3)
                                        radius: height / 2
                                        color: themeCard.colors.text
                                        opacity: 0.5
                                    }
                                    Rectangle {
                                        anchors.right: parent.right
                                        anchors.rightMargin: root.px(8)
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: root.px(12); height: width
                                        radius: width / 2
                                        color: themeCard.colors.accent || VLCStyle.redesign.accent
                                    }
                                }
                                Text {
                                    x: root.px(8)
                                    anchors.bottom: parent.bottom
                                    anchors.bottomMargin: root.px(8)
                                    width: parent.width - root.px(16)
                                    textFormat: Text.PlainText
                                    text: themeCard.modelData.name ?? ""
                                    color: themeCard.colors.text
                                    font.family: VLCStyle.redesign.fontFamily
                                    font.pixelSize: root.px(12)
                                    font.weight: Font.DemiBold
                                    horizontalAlignment: Text.AlignLeft
                                    elide: Text.ElideRight
                                }
                            }
                            contentItem: Item {}
                        }
                    }
                }

                // to start from
                Text {
                    width: parent.width
                    text: qsTr("Start from")
                    color: root.c("#8f8f8f")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: root.px(13)
                    horizontalAlignment: Text.AlignLeft
                }
                Flow {
                    width: parent.width
                    spacing: root.px(8)

                    // Original and Slate, by name
                    Repeater {
                        model: [{ palette: "original", name: qsTr("Original"), sample: "#191919" },
                                { palette: "slate", name: qsTr("Slate"), sample: "#171820" }]
                        delegate: ActionButton {
                            required property var modelData
                            text: modelData.name
                            onClicked: root.setText(controller.withProperty(
                                           MainCtx.paletteThemeText(modelData.palette, root.roleColor("accent")),
                                           "accent", root.roleColor("accent"), ""))
                        }
                    }
                    // a hue each
                    Repeater {
                        model: root.startColors
                        delegate: AbstractButton {
                            id: hueChip
                            required property var modelData
                            width: root.px(34)
                            height: root.px(34)
                            Accessible.name: modelData
                            onClicked: root.setText(MainCtx.paletteThemeFromColor(modelData, root.qtColor(root.roleColor("accent"))))
                            background: Rectangle {
                                radius: root.px(4)
                                color: hueChip.hovered ? root.c("#292929", "#9c9c9b") : root.c("#202020", "#ababaa")
                                border.width: hueChip.visualFocus ? root.px(2) : 1
                                border.color: hueChip.visualFocus ? VLCStyle.redesign.accent : root.c("#353535", "#8e8e8d")
                            }
                            contentItem: Item {
                                Rectangle {
                                    anchors.centerIn: parent
                                    width: root.px(16)
                                    height: width
                                    radius: width / 2
                                    color: hueChip.modelData
                                }
                            }
                        }
                    }
                    ActionButton {
                        text: qsTr("From a color…")
                        onClicked: {
                            picker.role = "tint"
                            picker.openWith(root.startColors[0])
                        }
                    }
                }

                // the app's icon: designs to start from, its colors, what is
                // behind the logo, and how it looks at Windows' sizes
                Text {
                    width: parent.width
                    text: qsTr("Logo")
                    color: root.c("#8f8f8f")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: root.px(13)
                    horizontalAlignment: Text.AlignLeft
                }
                Row {
                    spacing: root.px(16)
                    Repeater {
                        model: [96, 48, 32, 16]
                        delegate: AppIcon {
                            required property int modelData
                            anchors.bottom: parent?.bottom
                            width: root.px(modelData)
                            logo: root.iconLogo
                            tile: root.iconTile
                        }
                    }
                }
                Flow {
                    width: parent.width
                    spacing: root.px(8)
                    Repeater {
                        model: root.logoDesigns
                        delegate: AbstractButton {
                            id: designChip
                            required property var modelData
                            required property int index
                            width: root.px(42)
                            height: root.px(42)
                            Accessible.name: qsTr("Logo") + " " + (index + 1)
                            onClicked: root.setLogoDesign(modelData)
                            background: Rectangle {
                                radius: root.px(4)
                                color: designChip.hovered ? root.c("#292929", "#9c9c9b") : root.c("#202020", "#ababaa")
                                border.width: designChip.visualFocus ? root.px(2) : 1
                                border.color: designChip.visualFocus ? VLCStyle.redesign.accent : root.c("#353535", "#8e8e8d")
                            }
                            contentItem: Item {
                                AppIcon {
                                    anchors.centerIn: parent
                                    width: root.px(28)
                                    logo: designChip.modelData.logo
                                    tile: controller.designTile(designChip.modelData)
                                }
                            }
                        }
                    }
                }
                Flow {
                    width: parent.width
                    spacing: root.px(8)
                    // the shape, drawn (none: a line through it)
                    Repeater {
                        model: root.logoShapes
                        delegate: AbstractButton {
                            id: shapeChip
                            required property string modelData
                            checkable: false
                            width: root.px(34)
                            height: root.px(34)
                            readonly property bool current: root.logoShape === modelData
                            Accessible.role: Accessible.RadioButton
                            Accessible.checkable: true
                            Accessible.checked: current
                            Accessible.name: modelData === "none" ? qsTr("None") : qsTr("Background") + ": " + modelData
                            onClicked: root.setLogo(root.hexOf(root.iconBackground), modelData, root.logoSize)
                            background: Rectangle {
                                radius: root.px(4)
                                color: shapeChip.hovered ? root.c("#292929", "#9c9c9b") : root.c("#202020", "#ababaa")
                                border.width: shapeChip.visualFocus || shapeChip.current ? root.px(2) : 1
                                border.color: shapeChip.visualFocus || shapeChip.current
                                              ? VLCStyle.redesign.accent : root.c("#353535", "#8e8e8d")
                            }
                            contentItem: Item {
                                Rectangle {
                                    anchors.centerIn: parent
                                    width: root.px(18)
                                    height: shapeChip.modelData === "none" ? root.px(2) : width
                                    rotation: shapeChip.modelData === "none" ? -45 : 0
                                    radius: shapeChip.modelData === "circle" ? width / 2
                                            : shapeChip.modelData === "rounded" ? width * 0.22 : 0
                                    color: root.c("#969696", "#3a3a3a")
                                }
                            }
                        }
                    }
                    ActionButton {
                        text: qsTr("Logo")
                        onClicked: {
                            picker.role = "icon-logo"
                            picker.openWith(root.iconLogo)
                        }
                    }
                    ActionButton {
                        text: qsTr("Background")
                        onClicked: {
                            picker.role = "logo-background"
                            picker.openWith(root.qtColor(root.roleColor("logo-background")))
                        }
                    }
                }
                // (the rest is of what is behind the logo: none, none of it)
                IconSlider {
                    visible: root.logoShape !== "none"
                    name: qsTr("Size")
                    from: 40
                    to: 85
                    shown: root.logoSize
                    onMoved: (value) => root.setLogo(root.roleColor("logo-background"), root.logoShape, value)
                }
                IconSlider {
                    visible: root.logoShape === "rounded"
                    name: qsTr("Radius")
                    from: 0
                    to: 50
                    shown: root.logoRadius
                    onMoved: (value) => root.setIconPart("logo-radius", value + "%")
                }
                // a second color the background runs to, and where to
                Item {
                    width: parent.width
                    height: gradientToggle.height
                    visible: root.logoShape !== "none"
                    Text {
                        id: gradientLabel
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        text: qsTr("Gradient")
                        color: root.c("#eaeaea")
                        font.family: VLCStyle.redesign.fontFamily
                        font.pixelSize: root.px(13)
                    }
                    ActionButton {
                        anchors.right: gradientToggle.left
                        anchors.rightMargin: root.px(8)
                        anchors.verticalCenter: parent.verticalCenter
                        visible: root.logoGradient
                        text: qsTr("Color")
                        onClicked: {
                            picker.role = "logo-gradient"
                            picker.openWith(root.qtColor(root.values["logo-gradient"]))
                        }
                    }
                    SettingsToggle {
                        id: gradientToggle
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        on: root.logoGradient
                        Accessible.name: gradientLabel.text
                        onSwitched: (on) => root.setIconPart("logo-gradient", on ? root.iconShade(root.iconBackground) : "none")
                    }
                }
                IconSlider {
                    visible: root.logoShape !== "none" && root.logoGradient
                    name: qsTr("Rotate")
                    unit: "\u00b0"
                    from: 0
                    to: 359
                    shown: root.logoAngle
                    onMoved: (value) => root.setIconPart("logo-gradient-angle", value + "deg")
                }
                // a frame: as thick as asked (0: none), in the logo's color
                // until it is given one
                IconSlider {
                    visible: root.logoShape !== "none"
                    name: qsTr("Outline thickness")
                    from: 0
                    to: 12
                    shown: root.logoBorderWidth
                    onMoved: (value) => root.setIconPart("logo-border-width", value + "%")
                }
                ActionButton {
                    visible: root.logoShape !== "none" && root.logoBorderWidth > 0
                    text: qsTr("Outline color")
                    onClicked: {
                        picker.role = "logo-border"
                        picker.openWith(root.qtColor(root.values["logo-border"] ?? root.hexOf(root.iconLogo)))
                    }
                }

                // each role
                Text {
                    width: parent.width
                    text: qsTr("Colors")
                    color: root.c("#8f8f8f")
                    font.family: VLCStyle.redesign.fontFamily
                    font.pixelSize: root.px(13)
                    horizontalAlignment: Text.AlignLeft
                }
                Column {
                    width: parent.width
                    spacing: root.px(4)
                    Repeater {
                        model: root.editedRoles
                        delegate: Rectangle {
                            id: roleRow
                            required property string modelData
                            readonly property string value: root.roleColor(modelData)
                            readonly property real needed: root.textRoles[modelData] || 0
                            readonly property real ratio: needed > 0 ? root.contrast(root.qtColor(value), root.qtColor(root.roleColor("background"))) : 0
                            width: parent.width
                            height: root.px(44)
                            radius: root.px(4)
                            color: rowHover.hovered ? root.c("#1b1b1b") : "transparent"
                            HoverHandler { id: rowHover }

                            AbstractButton {
                                id: swatchButton
                                anchors.left: parent.left
                                anchors.leftMargin: root.px(6)
                                anchors.verticalCenter: parent.verticalCenter
                                width: root.px(30)
                                height: root.px(30)
                                Accessible.name: root.roleNames[roleRow.modelData]
                                Accessible.description: roleRow.value
                                onClicked: {
                                    picker.role = roleRow.modelData
                                    picker.openWith(root.qtColor(roleRow.value))
                                }
                                background: Rectangle {
                                    radius: root.px(4)
                                    color: root.qtColor(roleRow.value)
                                    border.width: swatchButton.visualFocus ? root.px(2) : 1
                                    border.color: swatchButton.visualFocus ? VLCStyle.redesign.accent : root.c("#4c4c4c")
                                }
                            }
                            Column {
                                anchors.left: swatchButton.right
                                anchors.leftMargin: root.px(12)
                                anchors.right: contrastBadge.left
                                anchors.rightMargin: root.px(8)
                                anchors.verticalCenter: parent.verticalCenter
                                spacing: root.px(1)
                                Text {
                                    width: parent.width
                                    textFormat: Text.PlainText
                                    text: root.roleNames[roleRow.modelData]
                                    color: root.c("#eaeaea")
                                    font.family: VLCStyle.redesign.fontFamily
                                    font.pixelSize: root.px(13)
                                    horizontalAlignment: Text.AlignLeft
                                    elide: Text.ElideRight
                                }
                                Text {
                                    width: parent.width
                                    textFormat: Text.PlainText
                                    text: "--" + roleRow.modelData
                                    color: root.c("#6b6b6b")
                                    font.family: MainCtx.redesignMonoFontFamily
                                    font.pixelSize: root.px(11)
                                    horizontalAlignment: Text.AlignLeft
                                    elide: Text.ElideRight
                                }
                            }
                            // the contrast on the background, red below what
                            // a text needs
                            Rectangle {
                                id: contrastBadge
                                visible: roleRow.needed > 0
                                anchors.right: hexInput.left
                                anchors.rightMargin: root.px(8)
                                anchors.verticalCenter: parent.verticalCenter
                                width: visible ? badgeText.implicitWidth + root.px(12) : 0
                                height: root.px(20)
                                radius: height / 2
                                readonly property bool low: roleRow.ratio < roleRow.needed
                                color: low ? Qt.rgba(0.88, 0.31, 0.2, 0.22) : root.c("#202020", "#ababaa")
                                Text {
                                    id: badgeText
                                    anchors.centerIn: parent
                                    text: roleRow.ratio.toFixed(1) + ":1"
                                    color: contrastBadge.low ? root.c("#e15033", "#7a1414") : root.c("#969696")
                                    font.family: MainCtx.redesignMonoFontFamily
                                    font.pixelSize: root.px(11)
                                }
                            }
                            SettingsTextField {
                                id: hexInput
                                anchors.right: parent.right
                                anchors.rightMargin: root.px(6)
                                anchors.verticalCenter: parent.verticalCenter
                                width: root.px(96)
                                font.family: MainCtx.redesignMonoFontFamily
                                maximumLength: 9
                                Accessible.name: root.roleNames[roleRow.modelData]
                                inputMethodHints: Qt.ImhNoPredictiveText
                                // the theme's value, while it isn't being typed
                                Binding on text {
                                    value: roleRow.value
                                    when: !hexInput.activeFocus
                                    restoreMode: Binding.RestoreNone
                                }
                                function commit(threeDigits) {
                                    const t = text.trim()
                                    // (left as it was: the role stays out of the theme if it was)
                                    if (t.toLowerCase() === String(roleRow.value).toLowerCase())
                                        return
                                    const digits = threeDigits ? /^#?([0-9a-fA-F]{3}|[0-9a-fA-F]{6}|[0-9a-fA-F]{8})$/
                                                         : /^#?([0-9a-fA-F]{6}|[0-9a-fA-F]{8})$/
                                    if (digits.test(t))
                                        root.setRole(roleRow.modelData, t.startsWith("#") ? t : "#" + t)
                                }
                                // (#rgb only when done: typing #123456 passes by #123)
                                onTextEdited: commit(false)
                                onEditingFinished: commit(true)
                            }
                        }
                    }
                }
            }
        }

        // ---- the theme's code, always there under the visual side: it changes
        // as the visual side does (the line changed shown), and typed in, it
        // changes the interface. The divider between the two is dragged.
        Item {
            id: divider
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: codePage.top
            height: root.px(14)
            Rectangle {
                anchors.centerIn: parent
                width: root.px(40)
                height: root.px(3)
                radius: height / 2
                color: dividerArea.pressed || dividerArea.containsMouse ? VLCStyle.redesign.accent : root.c("#373737")
            }
            MouseArea {
                id: dividerArea
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.SizeVerCursor
                property real startY
                property real startHeight
                onPressed: (mouse) => {
                    startY = mapToItem(content, 0, mouse.y).y
                    startHeight = codePage.height
                }
                onPositionChanged: (mouse) => {
                    if (pressed)
                        root.codeHeight = Math.max(root.px(90), Math.min(content.height - root.px(240),
                                                   startHeight - (mapToItem(content, 0, mouse.y).y - startY)))
                }
            }
        }
        Item {
            id: codePage
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: footer.top
            anchors.leftMargin: root.px(12)
            anchors.rightMargin: root.px(12)
            height: Math.max(root.px(90), Math.min(root.codeHeight, content.height - root.px(240)))

            FontMetrics {
                id: codeMetrics
                font: codeArea.font
            }
            // The step from one line of the code to the next, as a text field
            // lays two lines out: a whole number of pixels, which the font's
            // own line spacing is not (17 against 16.92: the line numbers
            // would be a line off 200 lines down, and sooner at other sizes)
            TextEdit {
                id: codeStep
                visible: false
                enabled: false
                readOnly: true
                Accessible.ignored: true
                textFormat: TextEdit.PlainText
                font: codeArea.font
                text: "0\n0"
            }

            Rectangle {
                id: codeFrame
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: issueList.top
                anchors.bottomMargin: root.issues.length > 0 ? root.px(6) : 0
                radius: root.px(6)
                color: root.c("#090909")
                border.color: codeArea.activeFocus ? VLCStyle.redesign.accent : root.c("#373737")
                clip: true
                // (the code reads left to right in every language: its line
                // numbers stay on the left and keep their side, the scroll
                // bar and the count of a rule's elements stay on the right,
                // off the numbers)
                LayoutMirroring.enabled: false
                LayoutMirroring.childrenInherit: true

                Flickable {
                    id: codeFlick
                    anchors.fill: parent
                    anchors.margins: 1
                    boundsBehavior: Flickable.StopAtBounds
                    // (the code moved sideways stays off the frame's border)
                    clip: true
                    // (Qt's text field cuts its text to this view as it draws it,
                    // and draws it again when the view moves or the text changes,
                    // not when the view grows: the lines newly in view stayed
                    // blank until the code was scrolled, after the code's panel
                    // was made taller or the list of unread lines went)
                    function redrawCode() {
                        if (codeArea)
                            codeArea.update()
                    }
                    onWidthChanged: redrawCode()
                    onHeightChanged: redrawCode()
                    T.ScrollBar.vertical: Widgets.ScrollBarExt {
                        Theme.palette: VLCStyle.palette
                        policy: codeFlick.contentHeight > codeFlick.height ? T.ScrollBar.AlwaysOn : T.ScrollBar.AlwaysOff
                    }
                    T.ScrollBar.horizontal: Widgets.ScrollBarExt {
                        Theme.palette: VLCStyle.palette
                        policy: codeFlick.contentWidth > codeFlick.width ? T.ScrollBar.AlwaysOn : T.ScrollBar.AlwaysOff
                    }

                    TextArea.flickable: TextArea {
                        id: codeArea
                        horizontalAlignment: TextEdit.AlignLeft
                        wrapMode: TextEdit.NoWrap
                        textFormat: TextEdit.PlainText
                        selectByMouse: true
                        persistentSelection: true
                        leftPadding: gutter.width + root.px(10)
                        topPadding: root.px(10)
                        bottomPadding: root.px(10)
                        rightPadding: root.px(10)
                        font.family: MainCtx.redesignMonoFontFamily
                        font.pixelSize: root.px(13)
                        color: root.c("#eaeaea")
                        selectionColor: root.c(VLCStyle.redesign.accentBackground)
                        selectedTextColor: root.c("#eaeaea")
                        background: null
                        Accessible.name: qsTr("Code")
                        Component.onCompleted: controller.document = textDocument
                        onTextChanged: {
                            // (the visual side writing here: not a typed change)
                            if (root._syncing)
                                return
                            if (text !== root.text) {
                                root._userChanged = true
                                codeHover._at = -1
                                root.text = text
                                codeCheck.restart()
                                Qt.callLater(root.updateCompletions)
                            }
                        }
                        onCursorPositionChanged: {
                            if (!root._syncing && root.completions.length > 0)
                                Qt.callLater(root.updateCompletions)
                        }
                        onActiveFocusChanged: {
                            if (activeFocus)
                                root.refreshElementNames()
                            else
                                root.completions = []
                        }

                        // the completion's keys first: Down, Up, Enter or Tab
                        // (takes it), Escape (closes it); Ctrl+Space asks for it
                        Keys.onShortcutOverride: (event) => {
                            // (Escape while typing: never the editor closed
                            // with what was typed)
                            if (event.key === Qt.Key_Escape)
                                event.accepted = true
                        }
                        Keys.onPressed: (event) => {
                            // (Ctrl+Space; on a Mac Ctrl is the Command key, taken by
                            // the system with Space: the Control key there)
                            if (event.key === Qt.Key_Space && (event.modifiers & (Qt.ControlModifier | Qt.MetaModifier))) {
                                root.updateCompletions(true)
                                event.accepted = true
                                return
                            }
                            if (root.completions.length === 0) {
                                // Escape with no list: out of the code (a second one closes the editor)
                                if (event.key === Qt.Key_Escape) {
                                    applyButton.forceActiveFocus(Qt.TabFocusReason)
                                    event.accepted = true
                                }
                                return
                            }
                            const n = root.completions.length
                            if (event.key === Qt.Key_Down) {
                                root.completionIndex = (root.completionIndex + 1) % n
                            } else if (event.key === Qt.Key_Up) {
                                root.completionIndex = (root.completionIndex + n - 1) % n
                            } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                                root.acceptCompletion()
                            } else if (event.key === Qt.Key_Escape) {
                                root.completions = []
                            } else {
                                return
                            }
                            event.accepted = true
                        }
                        // (Tab has its own signal, told before the others: the
                        // completion's choice when it is open, four spaces else)
                        Keys.onTabPressed: (event) => {
                            if (root.completions.length > 0)
                                root.acceptCompletion()
                            else
                                codeArea.insert(codeArea.cursorPosition, "    ")
                            event.accepted = true
                        }

                        // the pointer on a rule: its elements shown in VLC, as
                        // a browser's inspector shows them
                        HoverHandler {
                            id: codeHover
                            property int _at: -1
                            onPointChanged: {
                                if (!hovered)
                                    return
                                const at = codeArea.positionAt(point.position.x, point.position.y)
                                if (at === _at)
                                    return
                                _at = at
                                root.hoveredSelector = root.selectorAt(at)
                            }
                            onHoveredChanged: {
                                if (!hovered) {
                                    _at = -1
                                    root.hoveredSelector = ""
                                }
                            }
                        }

                        // the line the visual side just changed
                        Rectangle {
                            id: flashLine
                            z: -1
                            x: gutter.width
                            width: Math.max(codeArea.width, codeFlick.width) - gutter.width
                            color: VLCStyle.redesign.accent
                            opacity: 0
                            NumberAnimation {
                                id: flashFade
                                target: flashLine
                                property: "opacity"
                                from: 0.3
                                to: 0
                                duration: 900
                            }
                        }

                        // The line numbers, a line the theme cannot read in red.
                        // They stay at the view's edge when the code is moved
                        // sideways (the code passes under them), and only the
                        // lines in view have one: a pasted text of half a
                        // million lines would make as many items.
                        Rectangle {
                            id: gutter
                            readonly property real line: Math.max(1, codeStep.contentHeight / 2)
                            // The lines in view and where the text has each:
                            // [number, baseline, number, baseline...]. Not a multiple
                            // of one line's height: a line with letters the
                            // code's font has not (a comment in Hebrew, an
                            // emoji) is drawn in another font and can be
                            // taller. Read again when the text is laid out
                            // anew, and once the controller has the text.
                            readonly property var lines: {
                                void (codeArea.contentHeight + codeArea.length)
                                if (!controller.document)
                                    return []
                                return controller.linesInView(codeFlick.contentY - codeArea.topPadding, codeFlick.height)
                            }
                            // (the lines the theme cannot read, by their number)
                            readonly property var wrongLines: {
                                const lines = {}
                                for (const issue of root.issues)
                                    lines[issue.line] = true
                                return lines
                            }
                            x: codeFlick.contentX
                            y: codeFlick.contentY
                            width: root.px(16) + codeMetrics.advanceWidth(String(Math.max(10, codeArea.lineCount)))
                            height: codeFlick.height
                            color: root.c("#090909")
                            // (inside the frame's rounded border, not over it)
                            topLeftRadius: Math.max(0, codeFrame.radius - codeFrame.border.width)
                            bottomLeftRadius: topLeftRadius
                            Repeater {
                                id: gutterRows
                                // As many as the view can show, with room for lines
                                // shorter than the code's own: typing a line makes none.
                                // Counted once the sizes settle: as the editor opens, its
                                // height and font change several times, and each new
                                // count makes every row anew.
                                readonly property int wanted: codeStep.contentHeight > 0
                                    ? Math.max(1, Math.ceil(codeFlick.height / (gutter.line * 0.75)) + 2) : 0
                                function settle() {
                                    model = wanted
                                }
                                onWantedChanged: Qt.callLater(settle)
                                Component.onCompleted: Qt.callLater(settle)
                                model: 0
                                Text {
                                    required property int index
                                    readonly property int number: gutter.lines[2 * index] ?? 0
                                    readonly property bool wrong: gutter.wrongLines[number] === true
                                    visible: number > 0
                                    Accessible.ignored: true
                                    // (on the line's baseline: a taller line has it lower)
                                    y: codeArea.topPadding + (gutter.lines[2 * index + 1] ?? 0) - baselineOffset
                                       - codeFlick.contentY
                                    width: gutter.width - root.px(6)
                                    height: gutter.line
                                    text: number
                                    horizontalAlignment: Text.AlignRight
                                    color: wrong ? root.c("#e15033", "#7a1414") : root.c("#404040")
                                    font: codeArea.font
                                }
                            }
                        }
                    }
                }
                Timer {
                    id: codeCheck
                    interval: 200
                    onTriggered: {
                        root.issues = controller.check(root.text)
                        root.preview()
                    }
                }

                // how many elements the rule under the pointer names now
                Rectangle {
                    visible: root.hoveredSelector.length > 0 && VLCStyle.themeHighlightCount >= 0
                    anchors.top: parent.top
                    anchors.right: parent.right
                    anchors.margins: root.px(6)
                    width: countText.implicitWidth + root.px(12)
                    height: root.px(20)
                    radius: height / 2
                    color: VLCStyle.themeHighlightCount > 0 ? root.c(VLCStyle.redesign.accentBackground) : root.c("#202020", "#ababaa")
                    Text {
                        id: countText
                        anchors.centerIn: parent
                        text: "● " + (VLCStyle.themeHighlightCount > 60 ? "60+" : Math.max(0, VLCStyle.themeHighlightCount))
                        color: VLCStyle.themeHighlightCount > 0 ? VLCStyle.redesign.onAccent : root.c("#6b6b6b", "#4d4d4d")
                        font.family: MainCtx.redesignMonoFontFamily
                        font.pixelSize: root.px(11)
                    }
                }
            }

            // what the theme cannot read: a line each, a click goes there
            Column {
                id: issueList
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                spacing: root.px(2)
                Repeater {
                    model: root.issues.slice(0, 2)
                    delegate: AbstractButton {
                        id: issueRow
                        required property var modelData
                        width: issueList.width
                        height: root.px(22)
                        onClicked: root.goToLine(modelData.line)
                        Accessible.name: issueText.text
                        background: Rectangle {
                            radius: root.px(3)
                            color: issueRow.hovered || issueRow.visualFocus ? root.c("#1b1b1b") : "transparent"
                        }
                        contentItem: Text {
                            id: issueText
                            textFormat: Text.PlainText
                            text: qsTr("Line %1").arg(issueRow.modelData.line) + "  ·  "
                                  + (issueRow.modelData.kind === "color" ? qsTr("Not a color")
                                     : issueRow.modelData.kind === "property" ? qsTr("Unknown property")
                                     : issueRow.modelData.kind === "unsafe" ? qsTr("Not allowed in a theme")
                                     : issueRow.modelData.kind === "large" ? qsTr("Too large")
                                     : qsTr("Cannot be read")) + "  ·  " + issueRow.modelData.text
                            color: root.c("#e15033", "#7a1414")
                            font.family: VLCStyle.redesign.fontFamily
                            font.pixelSize: root.px(12)
                            horizontalAlignment: Text.AlignLeft
                            verticalAlignment: Text.AlignVCenter
                            elide: Text.ElideRight
                        }
                    }
                }
            }
        }

        // the completion of the code: the elements of VLC by their names, an
        // element's own properties with their values now, the theme's roles
        Rectangle {
            id: completionBox
            visible: root.completions.length > 0 && codeArea.activeFocus
            z: 60
            readonly property point at: {
                void codeFlick.contentY
                void codeFlick.contentX
                void root.completions
                const r = codeArea.cursorRectangle
                return codeArea.mapToItem(content, r.x, r.y + r.height)
            }
            width: Math.min(content.width - root.px(16), root.px(300))
            height: completionColumn.implicitHeight + root.px(8)
            x: Math.max(root.px(8), Math.min(at.x, content.width - width - root.px(8)))
            // (under the cursor; over it when there is no room under)
            y: at.y + height + root.px(4) <= content.height ? at.y + root.px(2)
                                                            : at.y - codeArea.cursorRectangle.height - height - root.px(2)
            radius: root.px(6)
            color: root.c("#202020", "#ababaa")
            border.color: root.c("#373737")

            Column {
                id: completionColumn
                x: root.px(4)
                y: root.px(4)
                width: parent.width - root.px(8)
                Repeater {
                    model: root.completions
                    delegate: Rectangle {
                        id: completionRow
                        required property var modelData
                        required property int index
                        width: completionColumn.width
                        height: root.px(24)
                        radius: root.px(3)
                        color: index === root.completionIndex ? root.c(VLCStyle.redesign.accentBackground) : "transparent"
                        Text {
                            anchors.left: parent.left
                            anchors.leftMargin: root.px(8)
                            anchors.right: hintText.left
                            anchors.rightMargin: root.px(8)
                            anchors.verticalCenter: parent.verticalCenter
                            textFormat: Text.PlainText
                            text: completionRow.modelData.text
                            color: completionRow.index === root.completionIndex ? VLCStyle.redesign.onAccent : root.c("#eaeaea")
                            font.family: MainCtx.redesignMonoFontFamily
                            font.pixelSize: root.px(12)
                            elide: Text.ElideRight
                        }
                        Text {
                            id: hintText
                            anchors.right: parent.right
                            anchors.rightMargin: root.px(8)
                            anchors.verticalCenter: parent.verticalCenter
                            textFormat: Text.PlainText
                            text: completionRow.modelData.hint
                            color: root.c("#6b6b6b", "#4d4d4d")
                            font.family: MainCtx.redesignMonoFontFamily
                            font.pixelSize: root.px(11)
                        }
                        MouseArea {
                            anchors.fill: parent
                            // (the code keeps its focus)
                            onPressed: (mouse) => {
                                root.completionIndex = completionRow.index
                                root.acceptCompletion()
                                mouse.accepted = true
                            }
                        }
                    }
                }
            }
        }

        // Import, Export, Copy, Paste (a theme is shared as its text); Cancel, Apply
        Item {
            id: footer
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: shareButtons.height + root.px(72) + (messageText.visible ? messageText.height + root.px(6) : 0)

            Text {
                id: messageText
                visible: root.message.length > 0
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.leftMargin: root.px(12)
                anchors.rightMargin: root.px(12)
                textFormat: Text.PlainText
                text: root.message
                color: root.messageIsError ? root.c("#e15033", "#7a1414") : root.c("#969696")
                font.family: VLCStyle.redesign.fontFamily
                font.pixelSize: root.px(12)
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignLeft
            }
            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: shareButtons.top
                anchors.bottomMargin: root.px(10)
                height: 1
                color: root.c("#222222")
            }
            Flow {
                id: shareButtons
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: buttons.top
                anchors.leftMargin: root.px(12)
                anchors.rightMargin: root.px(12)
                anchors.bottomMargin: root.px(8)
                spacing: root.px(8)
                ActionButton { text: qsTr("Import…"); onClicked: root.importTheme() }
                ActionButton { text: qsTr("Export…"); onClicked: root.exportTheme() }
                ActionButton { objectName: "themeEditorCopy"; text: qsTr("Copy"); onClicked: root.copyTheme() }
                ActionButton { objectName: "themeEditorPaste"; text: qsTr("Paste"); onClicked: root.pasteTheme() }
            }
            Row {
                id: buttons
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.rightMargin: root.px(12)
                anchors.bottomMargin: root.px(14)
                spacing: root.px(8)
                // (the code reads left to right; the buttons follow the language)
                ActionButton { id: cancelButton; text: qsTr("Cancel"); onClicked: root.cancel() }
                ActionButton { id: applyButton; text: qsTr("Apply"); primary: true; onClicked: root.apply() }
            }
        }
    }
}
