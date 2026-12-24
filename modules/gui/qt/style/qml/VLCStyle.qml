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
pragma Singleton
import QtQuick

import VLC.MainInterface
import VLC.Style

QtObject {
    id: vlc_style

    readonly property real scale: MainCtx.intfScaleFactor

    // Dark reference: Player 187:328 and library shell 970:2703.
    // Light chrome values measured from the full exported Player - Light frame.
    readonly property QtObject redesign: QtObject {
        // (?.: at quit the main context, which owns the palette, goes first)
        readonly property bool highContrast: vlc_style.palette?.highContrast ?? false
        // (Theme is only attached: to an object outside the items, with its
        // palette given, as it finds no parent to inherit from)
        readonly property QtObject _contrastView: QtObject {
            Theme.palette: vlc_style.palette
            Theme.colorSet: Theme.View
        }
        readonly property QtObject _contrastButton: QtObject {
            Theme.palette: vlc_style.palette
            Theme.colorSet: Theme.ButtonStandard
        }
        readonly property QtObject _contrastDisabled: QtObject {
            Theme.palette: vlc_style.palette
            Theme.colorSet: Theme.View
            Theme.enabled: false
        }
        readonly property color buttonBackground: _contrastButton.Theme.bg.primary
        readonly property color buttonText: _contrastButton.Theme.fg.primary
        readonly property color highlightedText: _contrastView.Theme.fg.highlight
        readonly property color linkColor: highContrast ? _contrastView.Theme.fg.link : accent

        // Inter 3.19 (variable, SIL OFL): the build Figma lays the design out
        // with (its text boxes are the advances of 3.19 rounded up), loaded
        // once in C++ (RedesignMenuStyle::fontFamily). DM Mono is loaded on
        // first use via MainCtx.redesignMonoFontFamily so startup does not
        // register a font only the Shortcuts and Theme Editor dialogs use.
        readonly property string fontFamily: MainCtx.redesignFontFamily
        // Inter as the design lays it out: a line is 1.2109 em (ascender
        // 0.96875, descender 0.2412) centred in a text box of whole pixels
        // (17 px for 14 px text), the box itself on whole pixels. Placing
        // the baselines with these keeps the text where the design draws
        // it, whatever line metrics Qt uses.
        readonly property real ascender: 0.96875
        // An SVG drawn at the size it is shown (sourceSize = its size) is a
        // texture of exactly its device pixels when that size times the
        // device pixel ratio is whole: drawn without filtering (smooth:
        // false) it lands 1:1 on whole device pixels wherever its item
        // lands, as sharp as Qt draws the SVG. Filtered from a fractional
        // position (x * 1.25, x * 1.5) its 1.5 px strokes spread over 3-5
        // soft rows. Only for an image whose URL as written is a qrc:/file:
        // SVG: Qt draws other images (PNG, covers, image://svgcolor) at
        // sourceSize without the ratio, and they stay filtered, as does a
        // size that does not divide (zoom 1.3 at 125 %).
        //   smooth: !VLCStyle.redesign.svgExact(width, height, Screen.devicePixelRatio)
        // (The source is not an argument: an IconImage's `source` read in
        // its own binding is not followed when it changes after the
        // binding first ran (RedesignIconButton's required iconSource): the
        // icons of the bar stayed filtered.)
        function svgExact(w, h, dpr) {
            if (!(dpr > 0))
                return false
            // (sourceSize is a QSize: whole logical pixels too)
            const exact = v => v > 0 && v === Math.round(v)
                               && Math.abs(v * dpr - Math.round(v * dpr)) < 0.01
            return exact(w) && exact(h)
        }
        // Baseline of a text box of the design whose top is at top
        function textBaseline(top, pixelSize) {
            const line = 1.2109375 * pixelSize
            return top + (Math.round(line) - line) / 2 + 0.96875 * pixelSize
        }
        // Baseline of a text box centred in a box (of an even height unless
        // given), from the middle of that box
        function centeredBaseline(pixelSize, boxHeight) {
            const box = boxHeight !== undefined ? boxHeight : 0
            const top = Math.round((box - Math.round(1.2109375 * pixelSize)) / 2) - box / 2
            return textBaseline(top, pixelSize)
        }
        // The colors of the onboarding of the design when chosen (the others
        // show at half opacity)
        readonly property var accentChoices: ["#d37918", "#e15033", "#c49d24", "#18a235", "#18aad3", "#185dd4", "#8e41ff", "#f051b5", "#afafaf"]
        // (a theme can give the logo a color: --logo, issue #397)
        readonly property color logoColor: highContrast || !MainCtx.paletteLogo.valid ? "#D37918" : MainCtx.paletteLogo
        readonly property string logoTile: highContrast ? "" : MainCtx.paletteLogoTile
        // The accent chosen (redesign/accent): one of accentChoices, or
        // "system" (Follow the Windows accent color, Settings): the color of the
        // system as MainCtx.systemAccent gives it, made as readable as the
        // others (RedesignAccent) and followed while VLC runs. Settings and
        // the onboarding set accentChoice to show a choice at once.
        readonly property string systemAccentChoice: "system"
        property string accentChoice: MainCtx.settingValue("redesign/accent", "#D37918")
        readonly property bool followsSystemAccent: accentChoice === systemAccentChoice
        readonly property color systemAccent: MainCtx.systemAccent
        readonly property color accent: highContrast ? _contrastView.Theme.accent
                                                     : followsSystemAccent ? systemAccent
                                                                           : MainCtx.readableAccent(accentChoice)
        // The color a choice stands for (a custom one made as readable as
        // the design's, which come out as they are: RedesignAccent)
        function accentOf(choice) {
            return choice === systemAccentChoice ? systemAccent : MainCtx.readableAccent(choice)
        }

        // The palette of the surfaces and texts (Settings > General >
        // Appearance > Colors; RedesignPalette, MainCtx): the greys of the
        // design given a hue, each keeping its lightness. tinted() draws a
        // grey in it (a binding that calls it follows the palette); color()
        // does it for what it gives. Anything that is not a grey of the
        // design comes out as it is.
        function tinted(value) {
            return MainCtx.paletteTinted && !highContrast ? MainCtx.paletteColor(value) : value
        }
        // in the dark or the light scheme
        function _tint(value, isDark) {
            return MainCtx.paletteTinted && !highContrast ? MainCtx.paletteColorFor(value, isDark) : value
        }
        // the tokens below: greys of the dark design, drawn in the dark scheme
        // (where color() tells them back to their grey)
        // (in the light theme, as they are: color() maps them by their grey,
        // and two roles of one dark color can't be mixed up then)
        function _token(value) {
            // (no palette yet while the style starts: the dark one)
            return (vlc_style.palette?.isDark ?? true) ? _tint(value, true) : value
        }
        // (a grey already drawn in the palette, a token passed to color():
        // its grey of the design, for the maps of the light theme and of
        // "Increase text contrast")
        function _designGrey(value) {
            // (a literal is a grey of the design already: only a token, a
            // color, is told back)
            return MainCtx.paletteTinted && !highContrast && value !== undefined && typeof value !== "string"
                   ? MainCtx.paletteDesignColor(value) : value
        }
        readonly property Connections accentSettingsSync: Connections {
            target: MainCtx
            function onSettingValueChanged(key) {
                if (key === "redesign/accent")
                    vlc_style.redesign.accentChoice = MainCtx.settingValue("redesign/accent", "#D37918")
            }
        }
        readonly property Connections profileAppearanceSync: Connections {
            target: MainCtx.controlbarProfileModel
            function onSelectedProfileChanged() {
                vlc_style.redesign.accentChoice = MainCtx.controlbarProfileModel.profileAccent
            }
        }
        // Accent Dim and Accent Bright of the design (#AB6314 and #371F06 for
        // the default accent: 0.81 and 0.26 of it)
        readonly property color accentDim: highContrast ? accent
                                           : Qt.colorEqual(accent, "#D37918") ? "#AB6314"
                                           : Qt.rgba(accent.r * 0.81, accent.g * 0.81, accent.b * 0.81, 1)
        readonly property color accentBackground: highContrast ? buttonBackground
                                                  : Qt.colorEqual(accent, "#D37918") ? "#371F06"
                                                  : Qt.rgba(accent.r * 0.26, accent.g * 0.26, accent.b * 0.26, 1)
        // The accent as a text on the tint of it (the ON word of a toggle):
        // darkened in the light theme, where it reads 1.8:1 on the pale tint,
        // as the Widgets theme does (onAccent, redesign_widget_theme.cpp)
        readonly property color onAccent: vlc_style.palette.isDark ? accent : Qt.darker(accent, 2.2)
        // The images drawn in the default accent are shown as they are with
        // it, a ColorImage tints them with the others (transparent: no tint)
        readonly property bool defaultAccent: !highContrast && Qt.colorEqual(accent, "#D37918")
        readonly property color accentTint: defaultAccent ? "transparent" : accent
        readonly property color windowBackground: highContrast ? _contrastView.Theme.bg.primary : _token("#0E0E0E")
        readonly property color sidebarBackground: highContrast ? windowBackground : _token("#191919")
        readonly property color controlBackground: highContrast ? buttonBackground : _token("#191919")
        readonly property color playerControlBackground: highContrast ? windowBackground : _token("#1B1B1B")
        readonly property color playerTopbarBackground: highContrast ? windowBackground : _token("#1B1B1B")
        readonly property color controlHoverBackground: highContrast ? buttonBackground : _token("#222222")
        readonly property color selectionBackground: highContrast ? _contrastView.Theme.bg.highlight : accentBackground
        readonly property color textPrimary: highContrast ? _contrastView.Theme.fg.primary : _token("#EAEAEA")
        readonly property color textSecondary: highContrast ? _contrastView.Theme.fg.secondary : _token("#969696")
        readonly property color textMuted: highContrast ? textSecondary : _token("#8F8F8F")
        readonly property color textDisabled: highContrast ? _contrastDisabled.Theme.fg.primary : _token("#404040")
        readonly property color separator: highContrast ? _contrastView.Theme.separator : _token("#222222")
        readonly property color border: highContrast ? _contrastView.Theme.border : _token("#373737")
        // The 1 px frame of a window (the main window's, which the system
        // draws: RedesignMenuStyle::windowBorder), around every dialog, menu
        // and card opened over the interface (Widgets.RedesignWindowBorder)
        readonly property color windowBorder: highContrast ? border : "#4C4A48"
        readonly property color focusColor: highContrast ? _contrastView.Theme.visualFocus : accent
        readonly property int topbarHeight: MainCtx.dp(40, vlc_style.scale)
        readonly property int sidebarWidth: MainCtx.dp(217, vlc_style.scale)
        readonly property int navigationRowHeight: MainCtx.dp(46, vlc_style.scale)
        readonly property int iconSize: MainCtx.dp(24, vlc_style.scale)
        readonly property int controlRadius: MainCtx.dp(6, vlc_style.scale)
        readonly property int fontSmall: MainCtx.dp(12, vlc_style.scale)
        readonly property int fontNormal: MainCtx.dp(14, vlc_style.scale)
        readonly property int fontMedium: MainCtx.dp(15, vlc_style.scale)
        readonly property int fontControl: fontMedium
        readonly property int controlHeight: MainCtx.dp(54, vlc_style.scale)
        readonly property int controlPadding: MainCtx.dp(20, vlc_style.scale)
        readonly property int controlSpacing: MainCtx.dp(20, vlc_style.scale)
        readonly property int controlInnerSpacing: MainCtx.dp(8, vlc_style.scale)
        readonly property int playWidth: MainCtx.dp(54, vlc_style.scale)
        readonly property int playHeight: MainCtx.dp(28, vlc_style.scale)
        readonly property int seekHeight: MainCtx.dp(28, vlc_style.scale)
        readonly property int seekHandleWidth: MainCtx.dp(8, vlc_style.scale)
        readonly property int seekInset: MainCtx.dp(2, vlc_style.scale)
        readonly property color seekBackground: highContrast ? _contrastView.Theme.bg.secondary : _token("#090909")
        readonly property color seekFill: highContrast ? accent : accentBackground
        readonly property int volumeWidth: MainCtx.dp(88, vlc_style.scale)
        readonly property int volumeHeight: MainCtx.dp(28, vlc_style.scale)
        readonly property int timeWidth: MainCtx.dp(76, vlc_style.scale)

        // Figma "Player - Light": the muted texts and icons (#8F8F8F)
        // read #2E2E2E, the dimmed ones (#6B6B6B) stay (made once, color()
        // is called by every binding of the light theme)
        readonly property var _lightColors: ({
            "#0e0e0e": "#c2c2c1", "#0f0f0f": "#c2c2c1", "#191919": "#ababaa", "#1b1b1b": "#ababaa",
            "#222222": "#9c9c9b", "#eaeaea": "#2e2e2e", "#969696": "#4d4d4d",
            "#8f8f8f": "#2e2e2e", "#404040": "#929291", "#373737": "#8e8e8d",
            "#090909": "#dedede", "#151515": "#b5b5b4", "#6b6b6b": "#6b6b6b",
            "#c6c6c6": "#2e2e2e", "#4c4a48": "#4c4a48",
            // (#266: BG/A2, the row chosen in a list of Settings, the equalizer
            // and the video options, stayed near black, its text unreadable:
            // the menus' light grey, as their rows give it)
            "#1f1f1f": "#9c9c9b"
        })

        // "Increase text contrast" (Interface > Accessibility): the dim texts
        // of the design brighter (darker in the light theme), to the 4.5:1 of
        // WCAG AA on every panel, and the info icons to the 3:1 of icons
        readonly property bool increaseContrast: MainCtx.increaseContrast
        readonly property var _contrastDark: ({
            "#7d7d7d": "#8a8a8a", "#7c7c7b": "#8a8a8a", "#6f6f6f": "#8a8a8a", "#6b6b6b": "#8a8a8a",
            "#676767": "#8a8a8a", "#666666": "#8a8a8a", "#636363": "#8a8a8a", "#5f5f5f": "#8a8a8a",
            "#555555": "#8a8a8a", "#404040": "#707070"
        })
        readonly property var _contrastLight: ({
            "#7c7c7b": "#333333", "#6b6b6b": "#333333", "#666666": "#333333", "#5a5a59": "#333333",
            "#5a5a5a": "#333333", "#4d4d4d": "#333333", "#929291": "#575756", "#8f8f8f": "#333333"
        })

        // Legacy literals passed to color() share a small set of design
        // swatches. Resolve their usual roles without deriving new shades from
        // the user's contrast palette. Use explicit tokens where roles overlap.
        readonly property var _highContrastColors: ({
            "#090909": seekBackground, "#0e0e0e": windowBackground, "#0f0f0f": windowBackground,
            "#101010": seekBackground, "#121212": windowBackground, "#141414": windowBackground,
            "#151515": windowBackground, "#161616": windowBackground, "#171717": windowBackground,
            "#191919": sidebarBackground, "#1b1b1b": playerControlBackground, "#1c1c1c": buttonBackground,
            "#1e1e1e": seekBackground, "#1f1f1f": controlHoverBackground, "#202020": buttonBackground,
            "#212121": separator, "#222222": controlHoverBackground, "#232323": seekBackground,
            "#252525": controlHoverBackground, "#262626": controlHoverBackground, "#292929": controlHoverBackground,
            "#2a2a2a": controlHoverBackground, "#2c2c2c": controlHoverBackground, "#2d2d2d": controlHoverBackground,
            "#2e2e2e": controlHoverBackground, "#303030": controlHoverBackground, "#343434": border,
            "#353535": border, "#373737": border, "#383838": border, "#404040": textDisabled,
            "#4c4a48": windowBorder, "#4c4c4c": border, "#555555": textSecondary, "#5a5a5a": textSecondary,
            "#5f5f5f": textSecondary, "#636363": textSecondary, "#666666": textSecondary,
            "#676767": textSecondary, "#6b6b6b": textSecondary, "#6f6f6f": textSecondary,
            "#707070": border, "#7c7c7b": textSecondary, "#7d7d7d": textSecondary, "#8a8a8a": textSecondary,
            "#8f8f8f": textSecondary, "#969696": textSecondary, "#aaaaaa": textPrimary,
            "#b4b4b4": textPrimary, "#b8b8b8": textPrimary, "#bdbdbd": textPrimary,
            "#c6c6c6": textPrimary, "#cecece": textPrimary, "#d0d0d0": textPrimary,
            "#dddddd": textPrimary, "#eaeaea": textPrimary, "#e15032": textPrimary,
            "#e15033": textPrimary, "#e4a580": textPrimary, "#e57373": textPrimary, "#ff8989": textPrimary
        })

        // color(dark[, light[, isDark]]): the light value a component gives
        // is the one drawn in the light theme; without one, the map above
        // turns the dark value into its light one (a dark value the map does
        // not know stays as it is). design/light-theme.md lists the decisions.
        // The width of a card of a row that fills the page (shared with the
        // Android and the TV apps): the design's size grown to the room of
        // the row, by 1.35 at most. At the design's own page width (1660 of
        // a 1920 window) the design's size wins, a row that has room left
        // too; the growth comes in with the distance from that width, over
        // 200: no jump of the cards one pixel beside it.
        readonly property real cardMaxGrowth: 1.35
        // the size of the cards chosen in "View Options" (discussion #300)
        readonly property real gridScale: [0.7, 1, 1.5][MainCtx.gridSize] ?? 1
        // (a larger card never wider than the page)
        function gridBase(base, pageWidth) {
            const scaled = Math.round(base * gridScale)
            return gridScale > 1 ? Math.max(base, Math.min(scaled, Math.floor(pageWidth))) : scaled
        }
        function cardWidth(base, filled, pageWidth) {
            const grown = Math.max(base, Math.min(filled, Math.round(base * cardMaxGrowth)))
            const away = Math.abs(pageWidth - vlc_style.dp(1660, vlc_style.scale))
            const share = Math.min(1, away / vlc_style.dp(200, vlc_style.scale))
            return Math.round(base + (grown - base) * share)
        }

        // The width of a card of a grid whose cells are `base + gap` wide in
        // the design, in a view `width` wide (the last gap is the margin at
        // the row's end): whole cards only, grown to fill the row.
        function gridCardWidth(base, gap, width) {
            const columns = Math.max(1, Math.floor(width / (base + gap)))
            return Math.max(base, Math.min(Math.floor(width / columns) - gap, Math.round(base * cardMaxGrowth)))
        }

        function color(darkValue, lightValue, isDark = vlc_style.palette.isDark) {
            if (highContrast) {
                const shade = darkValue.toString().toLowerCase()
                if (shade === "transparent" || (shade.length === 9 && shade.startsWith("#00")))
                    return darkValue
                // A color token may already contain a system color, even one
                // whose RGB matches a legacy literal for a different role.
                if (typeof darkValue !== "string"
                    && [windowBackground, seekBackground, textPrimary, textSecondary, textDisabled,
                        buttonBackground, buttonText, border, separator, focusColor, accent,
                        highlightedText, linkColor].some(role => Qt.colorEqual(darkValue, role)))
                    return darkValue
                // The same panel swatches are also used with alpha for
                // backdrops. Use the opaque palette role for readability.
                const rgb = shade.length === 9 && shade[0] === "#" ? "#" + shade.slice(3) : shade
                const role = _highContrastColors[rgb]
                if (role !== undefined)
                    return role
            }
            const value = _themed(isDark ? _designGrey(darkValue) : darkValue,
                                  isDark ? _designGrey(lightValue) : lightValue, isDark)
            // (the light value itself, given as a color and not a text: a
            // Theme's, drawn in the palette already)
            if (!isDark && lightValue !== undefined && typeof lightValue !== "string" && value === lightValue)
                return value
            if (!increaseContrast)
                return _tint(value, isDark)
            return _tint((isDark ? _contrastDark : _contrastLight)[value.toString().toLowerCase()] ?? value, isDark)
        }
        function _themed(darkValue, lightValue, isDark) {
            if (isDark) return darkValue
            // Nothing drawn stays so in both themes (idle button backgrounds)
            if (Qt.colorEqual(darkValue, "transparent")) return darkValue
            if (Qt.colorEqual(darkValue, accent)) return accent
            if (Qt.colorEqual(darkValue, accentDim)) return accentDim
            if (Qt.colorEqual(darkValue, accentBackground))
                return Qt.tint(_tint("#dedede", false), Qt.rgba(accent.r, accent.g, accent.b, 0.35))
            if (lightValue !== undefined) return lightValue
            return _lightColors[darkValue.toString().toLowerCase()] || darkValue
        }
    }

    readonly property FontMetrics fontMetrics_xxsmall  : FontMetrics { font.pixelSize: MainCtx.dp(6, scale);  }
    readonly property FontMetrics fontMetrics_xsmall   : FontMetrics { font.pixelSize: MainCtx.dp(8, scale);  }
    readonly property FontMetrics fontMetrics_small    : FontMetrics { font.pixelSize: MainCtx.dp(10, scale); }
    readonly property FontMetrics fontMetrics_normal   : FontMetrics { font.pixelSize: MainCtx.dp(12, scale); }
    readonly property FontMetrics fontMetrics_large    : FontMetrics { font.pixelSize: MainCtx.dp(14, scale); }
    readonly property FontMetrics fontMetrics_xlarge   : FontMetrics { font.pixelSize: MainCtx.dp(16, scale); }
    readonly property FontMetrics fontMetrics_xxlarge  : FontMetrics { font.pixelSize: MainCtx.dp(20, scale); }
    readonly property FontMetrics fontMetrics_xxxlarge : FontMetrics { font.pixelSize: MainCtx.dp(24, scale); }

    readonly property SystemPalette palette: MainCtx.stylePalette

    readonly property SystemPalette darkPalette: SystemPalette {
        objectName: "darkPalette"
        source: ColorSchemeModel.Night
        ctx: MainCtx
    }

    readonly property real highPixelDensityThreshold: 5.9 // 150 dpi (dpmm)

    // Sizes
    readonly property double margin_xxxsmall: MainCtx.dp(2, scale);
    readonly property double margin_xxsmall: MainCtx.dp(4, scale);
    readonly property double margin_xsmall: MainCtx.dp(8, scale);
    readonly property double margin_small: MainCtx.dp(12, scale);
    readonly property double margin_normal: MainCtx.dp(16, scale);
    readonly property double margin_large: MainCtx.dp(24, scale);
    readonly property double margin_xlarge: MainCtx.dp(32, scale);
    readonly property double margin_xxlarge: MainCtx.dp(36, scale);

    // (8 dp: the gap beside the sidebar's card, easy to take; 4 was hard to find)
    readonly property real resizeHandleWidth: scrollBarInteractingSize

    readonly property real touchHandlerMargin: margin_large

    // Borders
    readonly property int border: MainCtx.dp(1, scale)
    readonly property int focus_border: border

    readonly property int fontSize_xsmall: fontMetrics_xsmall.font.pixelSize
    readonly property int fontSize_small:  fontMetrics_small.font.pixelSize
    readonly property int fontSize_normal: fontMetrics_normal.font.pixelSize
    readonly property int fontSize_large:  fontMetrics_large.font.pixelSize
    readonly property int fontSize_xlarge: fontMetrics_xlarge.font.pixelSize
    readonly property int fontSize_xxlarge: fontMetrics_xxlarge.font.pixelSize
    readonly property int fontSize_xxxlarge: fontMetrics_xxxlarge.font.pixelSize

    readonly property int fontHeight_xsmall: Math.ceil(fontMetrics_xsmall.lineSpacing)
    readonly property int fontHeight_small:  Math.ceil(fontMetrics_small.lineSpacing)
    readonly property int fontHeight_normal: Math.ceil(fontMetrics_normal.lineSpacing)
    readonly property int fontHeight_large:  Math.ceil(fontMetrics_large.lineSpacing)
    readonly property int fontHeight_xlarge: Math.ceil(fontMetrics_xlarge.lineSpacing)
    readonly property int fontHeight_xxlarge: Math.ceil(fontMetrics_xxlarge.lineSpacing)
    readonly property int fontHeight_xxxlarge: Math.ceil(fontMetrics_xxxlarge.lineSpacing)


    readonly property int heightAlbumCover_xsmall: MainCtx.dp(32, scale);
    readonly property int heightAlbumCover_small: MainCtx.dp(64, scale);
    readonly property int heightAlbumCover_normal: MainCtx.dp(128, scale);
    readonly property int heightAlbumCover_large: MainCtx.dp(255, scale);
    readonly property int heightAlbumCover_xlarge: MainCtx.dp(512, scale);

    readonly property int listAlbumCover_height: MainCtx.dp(32, scale)
    readonly property int listAlbumCover_width: listAlbumCover_height * 16.0/9
    readonly property int listAlbumCover_radius: MainCtx.dp(3, scale)
    readonly property int trackListAlbumCover_width: MainCtx.dp(32, scale)
    readonly property int trackListAlbumCover_heigth: MainCtx.dp(32, scale)
    readonly property int trackListAlbumCover_radius: MainCtx.dp(3, scale)

    readonly property int tableCoverRow_height: Math.max(listAlbumCover_height, fontHeight_normal) + margin_xsmall * 2
    readonly property int tableRow_height: fontHeight_normal + margin_small * 2

    readonly property int icon_xsmall: MainCtx.dp(8, scale);
    readonly property int icon_small: MainCtx.dp(12, scale);
    readonly property int icon_normal: MainCtx.dp(24, scale);
    readonly property int icon_medium: MainCtx.dp(48, scale);
    readonly property int icon_large: MainCtx.dp(64, scale);
    readonly property int icon_xlarge: MainCtx.dp(128, scale);

    readonly property int icon_dragItem: MainCtx.dp(32, scale);
    readonly property int icon_topbar: icon_normal
    readonly property int icon_toolbar: icon_normal
    readonly property int icon_audioPlayerButton: MainCtx.dp(32, scale)
    readonly property int icon_playlist: icon_normal
    readonly property int icon_track: icon_normal
    readonly property int icon_tableHeader: icon_normal
    readonly property int icon_playlistHeader: icon_normal
    readonly property int icon_banner: MainCtx.dp(28, scale)
    readonly property int icon_play: MainCtx.dp(28, scale)
    readonly property int icon_addressBar: icon_normal
    readonly property int icon_actionButton: icon_normal
    readonly property int icon_PIP: icon_normal
    readonly property int icon_CSD: icon_small
    readonly property int icon_playlistArt: MainCtx.dp(32, scale)

    readonly property int play_cover_small: MainCtx.dp(24, scale)
    readonly property int play_cover_normal: MainCtx.dp(48, scale)

    readonly property int cover_xxsmall: MainCtx.dp(32, scale);
    readonly property int cover_xsmall: MainCtx.dp(64, scale);
    readonly property int cover_small: MainCtx.dp(96, scale);
    readonly property int cover_normal: MainCtx.dp(128, scale);
    readonly property int cover_large: MainCtx.dp(160, scale);
    readonly property int cover_xlarge: MainCtx.dp(192, scale);

    readonly property int heightBar_xxxsmall: MainCtx.dp(2, scale);
    readonly property int heightBar_xxsmall: MainCtx.dp(4, scale);
    readonly property int heightBar_xsmall: MainCtx.dp(8, scale);
    readonly property int heightBar_small: MainCtx.dp(16, scale);
    readonly property int heightBar_normal: MainCtx.dp(32, scale);
    readonly property int heightBar_medium: MainCtx.dp(48, scale);
    readonly property int heightBar_large: MainCtx.dp(64, scale);
    readonly property int heightBar_xlarge: MainCtx.dp(128, scale);
    readonly property int heightBar_xxlarge: MainCtx.dp(256, scale);

    readonly property int minWindowWidth: MainCtx.dp(500, scale);
    readonly property int maxWidthPlaylist: MainCtx.dp(400, scale);
    readonly property int defaultWidthPlaylist: MainCtx.dp(300, scale);
    readonly property int closedWidthPlaylist: MainCtx.dp(20, scale);

    readonly property int expandNavigationPaneWidth: redesign.sidebarWidth;
    readonly property int buttonHeightNavigationPane: redesign.navigationRowHeight;

    readonly property int widthSearchInput: MainCtx.dp(200, scale);
    readonly property int widthSortBox: MainCtx.dp(150, scale);
    readonly property int widthTeletext: MainCtx.dp(280, scale);
    readonly property int widthExtendedSpacer: MainCtx.dp(128, scale);
    readonly property int heightInput: MainCtx.dp(22, scale);

    readonly property real network_normal: MainCtx.dp(100, scale)

    readonly property int expandAlbumTracksHeight: MainCtx.dp(200, scale)

    //combobox
    readonly property int combobox_width_small: MainCtx.dp(64, scale)
    readonly property int combobox_width_normal: MainCtx.dp(96, scale)
    readonly property int combobox_width_large: MainCtx.dp(128, scale)

    readonly property int combobox_height_small: MainCtx.dp(16, scale)
    readonly property int combobox_height_normal: MainCtx.dp(24, scale)
    readonly property int combobox_height_large: MainCtx.dp(30, scale)

    //button
    readonly property int button_width_small: MainCtx.dp(64, scale)
    readonly property int button_width_normal: MainCtx.dp(96, scale)
    readonly property int button_width_large: MainCtx.dp(128, scale)

    readonly property real button_radius: MainCtx.dp(4, scale)

    readonly property int contextButton_width: icon_normal
    readonly property int contextButton_margin: margin_xxsmall

    // The ON / OFF toggle of the design
    readonly property int checkButton_width: MainCtx.dp(68, scale)
    readonly property int checkButton_height: MainCtx.dp(32, scale)

    readonly property int checkButton_margins: MainCtx.dp(4, scale)
    readonly property int checkButton_handle_margins: MainCtx.dp(2, scale)

    readonly property int navBoxButton_radius: MainCtx.dp(8, scale)

    readonly property int table_section_width: MainCtx.dp(32, scale)
    readonly property int table_section_text_margin: MainCtx.dp(10, scale)

    readonly property int gridCover_network_width: colWidth(1)
    readonly property int gridCover_network_height: gridCover_network_width
    readonly property int gridCover_network_border: MainCtx.dp(3, scale)

    readonly property int gridCover_music_width: colWidth(1)
    readonly property int gridCover_music_height: gridCover_music_width
    readonly property int gridCover_music_border: MainCtx.dp(3, scale)

    readonly property int gridCover_video_width: colWidth(2)
    readonly property int gridCover_video_height: ( gridCover_video_width * 10.0 ) / 16
    readonly property int gridCover_video_border: MainCtx.dp(4, scale)

    readonly property int gridCover_radius: MainCtx.dp(4, scale)

    readonly property int expandCover_music_height: MainCtx.dp(171, scale)
    readonly property int expandCover_music_width: MainCtx.dp(171, scale)
    readonly property int expandCover_music_radius: gridCover_radius
    readonly property int expandDelegate_border: MainCtx.dp(1, scale)

    readonly property int artistGridCover_radius: MainCtx.dp(90, scale)

    readonly property real mainView_topLeftRadius: MainCtx.dp(8, scale)

    //GridItem
    readonly property int gridItemTitle_topMargin: margin_xsmall + margin_xxxsmall
    readonly property int gridItemTitle_height: fontHeight_normal

    readonly property int gridItemSubtitle_topMargin: margin_xsmall - margin_xxxsmall
    readonly property int gridItemSubtitle_height: fontHeight_normal

    readonly property int gridItemSelectedBorder: MainCtx.dp(8, scale)

    readonly property int gridItem_newIndicator: MainCtx.dp(8, scale)

    readonly property int column_width: MainCtx.dp(114, scale)

    // NOTE: This property should be applied on ExpandGridView and TableView. We should provision
    //       enough space to fit the TableView section labels and 'contextButton'.
    readonly property int column_margin: MainCtx.dp(32, scale)
    readonly property int column_spacing: column_margin

    // NOTE: For the grid layout, there is an additional spacing, defined by the verticalSpacing of the ExpandGridView
    readonly property int gridView_spacing: margin_small + margin_xxxsmall
    readonly property int tableView_spacing: gridView_spacing + margin_large

    readonly property int gridView_maxNbItemPerRow_wide: 6
    readonly property int gridView_maxNbItemPerRow_square: 10

    readonly property int layoutTitle_top_padding: margin_large
    readonly property int layoutTitle_bottom_padding: margin_normal + margin_xxxsmall

    readonly property int layout_left_margin: margin_normal
    readonly property int layout_right_margin: layout_left_margin

    readonly property int table_cover_border: MainCtx.dp(2, scale)

    readonly property int tableHeaderText_height: fontHeight_normal

    readonly property int artistBanner_height: MainCtx.dp(200, scale)

    //global application size, updated by the root widget
    property int appWidth: 0
    property int appHeight: 0

    readonly property int smallWidth: MainCtx.dp(600, scale)
    readonly property int mediumWidth: MainCtx.dp(1000, scale)

    // the player is being customized (Figma "Player - customize")
    property bool customizing: false
    // Customize Player asked from the library: the player's dialogs open the
    // editor once the player is shown (the library's go away with it)
    property bool customizeRequested: false
    // ... and closing the editor goes back to the library
    property bool customizeFromLibrary: false
    // the bar Customize Player edits (PlayerControlbarModel's identifier:
    // the player view's), and a control of it being dragged
    property int customizedBar: -1
    property bool customizeDragging: false
    // The theme editor, a window beside the main one (ThemeEditor.qml, made
    // by MainInterface when asked), and its element picker over the
    // interface while it picks (ThemeElementPicker.qml)
    signal themeEditorRequested()
    // the width the editor takes of the main window's side when there is no
    // room beside it (MainInterface leaves it free), and which side
    property real themeEditorInset: 0
    property bool themeEditorInsetOnLeft: false
    property bool themePicking: false
    signal themeElementPicked(var element)
    // the theme's element rules applied to the interface (ThemeStyler.qml):
    // what a selector names, an element's own selector and properties
    property var themeStyler: null
    // a selector whose elements are shown in the interface (the editor's
    // pointer on a rule of its code, ThemeHighlight.qml), and how many it
    // names (-1: none asked)
    property string themeHighlight: ""
    property int themeHighlightCount: -1

    readonly property bool isScreenSmall: appWidth <= smallWidth
    readonly property bool isScreenReallySmall: appWidth <= MainCtx.dp(380, scale)

    //global application margin "safe area"
    readonly property int applicationHorizontalMargin: MainCtx.safeArea * appWidth / 100
    readonly property int applicationVerticalMargin: MainCtx.safeArea * appHeight / 100

    readonly property int globalToolbar_height: MainCtx.dp(40, scale)
    readonly property int localToolbar_height: MainCtx.dp(48, scale)

    readonly property int bannerTabButton_width_small: icon_banner
    readonly property int bannerTabButton_width_large: column_width

    readonly property int bannerButton_height: icon_banner
    readonly property int bannerButton_width: icon_banner

    // Drag and drop

    readonly property int dragDelta: MainCtx.dp(12, scale)

    // durations. Values are aligned on Kirigami

    //should be used for animation that benefits from a longer animation than duration_long
    readonly property int duration_veryLong: 400

    //should be used for longer animation (opening/closing panes & dialogs)
    readonly property int duration_long: 200

    //should be used for short animations (hovering, accuenting UI event)
    readonly property int duration_short: 100

    //should be used for near instant animations
    readonly property int duration_veryShort: 50

    /* human time reaction, how much time before the user should be informed that something
     * is going on, or before something should be automatically automated,
     * this should not be used for animations
     *
     * Some examples:
     *
     * - When the user types text in a search field, wait no longer than this duration after
     *   the user completes typing before starting the search
     * - When loading data which would commonly arrive rapidly enough to not require interaction,
     *   wait this long before showing a spinner
     */
    readonly property int duration_humanMoment: 2000

    //timing before showing up a tooltip
    readonly property int delayToolTipAppear: (Application?.styleHints?.toolTipWakeUpDelayAsMSec ?? 700)

    //timing for the progressbar/scanbar bouncing animation, explicitly very long
    readonly property int durationSliderBouncing: 2000

    //default arts
    readonly property url noArtAlbum: "qrc:///placeholder/noart_album.svg";
    readonly property url noArtArtist: "qrc:///placeholder/noart_artist.svg";
    readonly property url noArtArtistSmall: "qrc:///placeholder/noart_artist_small.svg";
    // (dark in the dark theme: a light square stood out of the design)
    readonly property url noArtAlbumCover: (palette?.isDark ?? true) ? "qrc:///placeholder/noart_albumCover_dark.svg"
                                                          : "qrc:///placeholder/noart_albumCover.svg";
    readonly property url noArtArtistCover: (palette?.isDark ?? true) ? "qrc:///placeholder/noart_artistCover_dark.svg"
                                                           : "qrc:///placeholder/noart_artistCover.svg";
    readonly property url noArtVideoCover: (palette?.isDark ?? true) ? "qrc:///placeholder/noart_videoCover_dark.svg"
                                                          : "qrc:///placeholder/noart_videoCover.svg";

    // New indicator
    readonly property url newIndicator: "qrc:///misc/new_indicator.svg";

    // ControlBar

    readonly property int controlBarBookmarksHeight: icon_xsmall * 0.9

    // Player control layout
    readonly property int controlLayoutHeight: MainCtx.dp(64, scale)
    readonly property int controlLayoutHeightPinned: MainCtx.dp(32, scale)

    // Scroll bar (size means width or height, depending on the orientation):
    readonly property real scrollBarInteractingSize: MainCtx.dp(8, scale)
    readonly property real scrollBarNonInteractingSize: MainCtx.dp(2, scale)

    function dp(size: real, scale: real) : real {
        if (!scale)
            return MainCtx.dp(size, MainCtx.intfScaleFactor)
        return MainCtx.dp(size, scale)
    }

    function colWidth(nb: int) : real {
      return nb * VLCStyle.column_width + ( nb - 1 ) * VLCStyle.column_spacing;
    }

    //dynamic margins based on screen width
    function dynamicAppMargins(width : int) : int {
        if (width < smallWidth)
            return margin_normal;
        else if(width > mediumWidth)
            return margin_large;
        else
            return margin_normal + (width - smallWidth) * (margin_large - margin_normal) /
                    (mediumWidth - smallWidth);
    }
}
