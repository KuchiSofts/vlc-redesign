/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
#pragma once

#include <QColor>
#include <QHash>
#include <QList>
#include <QString>

// The palette of the redesign's surfaces and texts (Settings > General >
// Appearance > Colors). The design draws them in neutral greys: Juxtopposed's
// own palette ("original", the default) leaves them so. Every color of the
// interface is drawn through this (VLCStyle.redesign.color() and tinted() in
// QML, the native dialogs, the menus), so a palette reaches all of it:
//
//  - "slate": each grey given a cool blue-violet hue, its perceived lightness
//    (OKLab L) kept: every text keeps its contrast on every panel;
//  - "custom": a theme, written as CSS custom properties (a theme file the
//    user edits in Settings' theme editor, imports or exports): the roles of
//    the interface (--background, --surface, --text...) in the colors given,
//    the greys between them in between (by the design's lightness, in OKLab),
//    and any single color of the design in its own (--design-rrggbb).
//
// What is not a grey of the design (the accent, covers, the video, the warm
// grey of the window frame) is never changed unless a theme names it. A
// system contrast theme bypasses all of it.
//
//   redesign/palette  "original", "slate" or "custom"
//   redesign/theme    the custom theme's text
namespace RedesignPalette
{
// A hue for every grey (Slate, and the editor's "from one color")
struct Tint
{
    // OKLCH hue, in degrees
    double hue = 0;
    // the chroma at mid lightness; 0 is the design's own greys
    double strength = 0;

    bool isNeutral() const { return strength <= 0; }
    bool operator==(const Tint &other) const
    {
        return hue == other.hue && strength == other.strength;
    }
    bool operator!=(const Tint &other) const { return !(*this == other); }
};

// A role of the interface a theme gives a color: its name in a theme
// (without "--"), and the grey of the design that draws it in the dark and
// in the light theme (light: 0 when it is the grey of another role there)
struct Role
{
    const char *name;
    QRgb dark;
    QRgb light;
};
const QList<Role> &roles();

// One theme of a scheme (dark or light): the roles given, by the grey of the
// design each stands for; single colors of the design; the accent; the logo
// (apart: its orange is the default accent's too)
struct Scheme
{
    QHash<QRgb, QColor> roles;
    QHash<QRgb, QColor> colors;
    QColor accent;
    QColor logo;

    bool isEmpty() const { return roles.isEmpty() && colors.isEmpty() && !accent.isValid() && !logo.isValid(); }
};

// A rule for the elements of the interface: a selector (a QML type's name,
// "PlayButton", or an object's name, "#name"; several: an element inside
// others, "SideNavigationPane Text"), and properties of those elements with
// the values the theme gives them (any property: radius, opacity, scale,
// width, visible, font.pixelSize, border.width...). ThemeStyler.qml applies
// them.
struct ElementRule
{
    QString selector;
    QList<QPair<QString, QString>> properties;
    // inside an @media (a scheme's only): the editor edits the others
    bool scoped = false;
};

// The app's icon: a background behind the logo (--logo-background, a color;
// --logo-shape: none, circle, rounded or square; --logo-size: the logo in
// it, in percent). One for both schemes.
struct IconTile
{
    QColor background;
    QString shape;
    int size = 76;
};
constexpr int minLogoSize = 40;
constexpr int maxLogoSize = 85;

struct Theme
{
    Scheme dark;
    Scheme light;
    IconTile tile;
    // the element rules of each scheme (one outside an @media: in both)
    QList<ElementRule> darkElements;
    QList<ElementRule> lightElements;
    // --glass: on (the side bar translucent, where the system can)
    bool glass = false;

    // (its colors: the elements and the glass apart)
    bool isEmpty() const { return dark.isEmpty() && light.isEmpty() && !tile.background.isValid(); }
    bool hasElements() const { return !darkElements.isEmpty() || !lightElements.isEmpty(); }
};

// What a theme's text says wrong: the line (from 1), and what
struct Issue
{
    // (NotSafe: a value a shared theme may not carry; TooLarge: over a limit)
    enum Kind { Syntax, UnknownProperty, NotAColor, NotSafe, TooLarge };
    int line;
    Kind kind;
    QString text;
};

QString originalChoice();
QString slateChoice();
QString customChoice();
bool isValidChoice(const QString &choice);

Tint slateTint();
// a hue and a strength from a color (how colorful it is)
Tint tintFrom(const QColor &color);
// The accent Slate is shown with when it is chosen over the default accent
QColor slateAccent();

// A color in a tint: a grey of the design tinted, alpha kept; anything else
// as it is
QColor apply(const QColor &color, const Tint &tint);
// A color in a theme's scheme: a color of the design the theme names in its
// own; a grey of the design between the roles given in between them;
// anything else (and black and white unless named) as it is; alpha kept
QColor apply(const QColor &color, const Scheme &scheme);

// The app's icon of a theme as extras/juxtopposed/updater/logo-icons.c reads
// it: "rrggbb", "rrggbb-rrggbb-r76", or nothing for the design's own
QString iconLook(const Theme &theme);
// what is behind its logo: "rrggbb-r76", or nothing
QString iconTile(const Theme &theme);

// A theme from its text: :root (both schemes), :root.dark / :root.light, or
// @media (prefers-color-scheme: dark|light) { :root { } }; properties
// --<role>, --accent, --design-rrggbb; colors as #rgb, #rrggbb, #rrggbbaa,
// rgb(), rgba(), hsl(), hsla() or a name. What it cannot read is left out
// (and said in issues); the rest applies.
Theme parse(const QString &text, QList<Issue> *issues = nullptr);

// A theme's text that draws every role as the tint (the design's greys for a
// neutral one) does, in both schemes, with the accent given (one for both:
// a theme's --accent of :root; an --accent of a scheme is read, but the
// interface shows the accent of the scheme the theme was applied in)
QString themeText(const Tint &tint, const QColor &accent);

// A theme is a file people share: what it may hold at most. A text over
// maxThemeLength is not read at all; the rules and the properties over the
// limits are left out (and told as issues).
constexpr qsizetype maxThemeLength = 512 * 1024;
constexpr int maxElementRules = 300;
constexpr int maxRuleProperties = 48;
constexpr int maxSelectorSteps = 16;
// (every block, read or not: a text of nothing but blocks is not a theme)
constexpr int maxBlocks = 4000;
constexpr int maxIssues = 200;
// (an icon's picture as its value: ThemeStyler.qml holds the same number)
constexpr qsizetype maxIconValueLength = 130000;

// What a rule may set of an element: what its look is made of (colors,
// sizes, places, fonts, its icon). Never what an element does or holds
// (checked, value, text, currentIndex...): setting those would act on VLC,
// not draw it, and a shared theme must not change a setting or the playback.
const QStringList &elementProperties();
// (those, and any name of an element's own that ends in Color)
bool isElementProperty(const QString &name);

// An element selector as it is compared: one space between its steps,
// " > " for "directly inside" ("A>B" and "A  >  B" are "A > B")
QString normalizedSelector(const QString &selector);

// Whether a value is one a theme may give an icon's source: one of VLC's own
// icons by its name, icon(play), or icon(play/active) for one of its states,
// or a PNG written in the theme itself,
// url(data:image/png;base64,...), of 512 x 512 pixels at most. Never a file
// or an address: a theme cannot make the interface load anything.
bool safeIconValue(const QString &value);

// The text with a property of an element's rule set (the rule added if it
// is missing), or taken out (an empty value; the rule with its last one)
QString withElementProperty(const QString &text, const QString &selector, const QString &property,
                            const QString &value);

// The text with a property set in the block of a scheme (dark, light, or
// both: the :root block), the block added if it is missing
QString withProperty(const QString &text, const QString &property, const QString &value, const QString &scheme);
}
