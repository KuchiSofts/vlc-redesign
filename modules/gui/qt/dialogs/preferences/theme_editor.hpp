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
#include <QElapsedTimer>
#include <QList>
#include <QMetaMethod>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QTextBlock>
#include <QTextCharFormat>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

#include <QQuickItem>
#include <QQuickTextDocument>
#include <QQuickWindow>

#include <vector>

class QTextDocument;

// The colors of a theme's text in the theme editor: comments, selectors and
// @media, property names, values, and a wavy line under a line it cannot read.
// (VLC's Qt is built without QSyntaxHighlighter: the formats are set on each
// block's layout, as it does, and the document told to draw them again.)
class ThemeHighlighter : public QObject
{
    Q_OBJECT

public:
    explicit ThemeHighlighter(QTextDocument *document);

    QColor comment, selector, property, value, error;
    QSet<int> errorLines; // from 1

    void rehighlight();

private:
    void contentsChanged(int from, int removed, int added);
    // the block's formats; its state: 1 when a comment goes on after it
    void highlight(const QTextBlock &block);
    void redraw(int from, int to);

    QTextDocument *m_document;
    bool m_redrawing = false;
};

// The theme editor of Settings > Appearance > Colors (ThemeEditor.qml): the
// text of a theme checked, a property set in it (the visual side writes the
// text), the values a scheme has, and the text read from and written to a
// file. The palette itself is previewed and saved by MainCtx.
class ThemeEditorController : public QObject
{
    Q_OBJECT

    // the editor's text, colored as it is typed
    Q_PROPERTY(QQuickTextDocument *document READ document WRITE setDocument NOTIFY documentChanged FINAL)
    Q_PROPERTY(QColor commentColor MEMBER m_comment WRITE setCommentColor FINAL)
    Q_PROPERTY(QColor selectorColor MEMBER m_selector WRITE setSelectorColor FINAL)
    Q_PROPERTY(QColor propertyColor MEMBER m_property WRITE setPropertyColor FINAL)
    Q_PROPERTY(QColor valueColor MEMBER m_value WRITE setValueColor FINAL)
    Q_PROPERTY(QColor errorColor MEMBER m_error WRITE setErrorColor FINAL)

public:
    explicit ThemeEditorController(QObject *parent = nullptr);

    QQuickTextDocument *document() const { return m_document; }
    void setDocument(QQuickTextDocument *document);
    void setCommentColor(const QColor &color);
    void setSelectorColor(const QColor &color);
    void setPropertyColor(const QColor &color);
    void setValueColor(const QColor &color);
    void setErrorColor(const QColor &color);

    // What the text says wrong: [{ line, kind ("syntax", "property",
    // "color"), text }], its lines underlined
    Q_INVOKABLE QVariantList check(const QString &text);
    // The text with --property: value; in the block of a scheme ("dark",
    // "light", or "" for :root)
    Q_INVOKABLE QString withProperty(const QString &text, const QString &property, const QString &value,
                                    const QString &scheme) const;
    // The text with a property of an element's rule set, or taken out (an
    // empty value), and what the text gives an element: { property: value }
    Q_INVOKABLE QString withElementProperty(const QString &text, const QString &selector, const QString &property,
                                            const QString &value) const;
    Q_INVOKABLE QVariantMap elementValues(const QString &text, const QString &selector, bool dark) const;
    // The colors a scheme of the text gives: { role name: "#rrggbb" (or
    // "#rrggbbaa"), accent }
    // (a role it leaves out is not there)
    Q_INVOKABLE QVariantMap values(const QString &text, bool dark) const;
    // The roles' names, in the editor's order
    Q_INVOKABLE QStringList roleNames() const;
    // The design's grey of a role in a scheme (for what the palette shown
    // draws it as, MainCtx.paletteColor)
    Q_INVOKABLE QColor roleGrey(const QString &role, bool dark) const;
    // The role a grey of the design draws in a scheme ("" for none)
    Q_INVOKABLE QString roleOf(const QColor &grey, bool dark) const;

    // The themes that come with VLC (themes/*.css in the resources), in
    // their order: { file, name, description, author, text, dark, light },
    // dark and light: { background, surface, text, accent } to draw a card
    Q_INVOKABLE QVariantList builtInThemes() const;
    // A theme's name, description and author (its first comment: @name...)
    Q_INVOKABLE QVariantMap themeInfo(const QString &text) const;

    // A picture file of the user's (PNG, JPEG, BMP: pixels only) as an icon a theme can carry:
    // url(data:image/png;base64,...), drawn at 96 pixels at most; "" when it
    // cannot be read
    Q_INVOKABLE QString iconData(const QString &path) const;
    // The theme to and from the clipboard (how themes are shared: pasted in
    // a post, copied from one); what is read is cut at a theme's limit
    Q_INVOKABLE void copyText(const QString &text) const;
    Q_INVOKABLE QString clipboardText() const;

    // A theme file read (empty and false on an error), and written; where
    // Export offers to save it (Documents)
    Q_INVOKABLE QString readFile(const QString &path) const;
    Q_INVOKABLE QString exportPath() const;
    Q_INVOKABLE bool writeFile(const QString &path, const QString &text) const;

signals:
    void documentChanged();

private:
    void restyle();

    QPointer<QQuickTextDocument> m_document;
    QPointer<ThemeHighlighter> m_highlighter;
    QColor m_comment, m_selector, m_property, m_value, m_error;
};

// The interface watched for ThemeStyler.qml, which gives a theme's rules to
// the elements: tells which elements changed (one came or left, a list's row
// got another index), so the rules are matched again there and only then.
// It looks when the window draws a frame (what changes is drawn), never more
// often than what the last matching cost allows, and every two seconds
// besides (a window that draws nothing). A still interface costs nothing.
//
// It keeps the interface as it last saw it, a tree beside the items' own:
// an element is known again by its place among its parent's children, and
// one that left is not taken for another made at its address.
class ThemeItemWatcher : public QObject
{
    Q_OBJECT

    // the item whose children (at any depth) are watched
    Q_PROPERTY(QQuickItem *scope READ scope WRITE setScope NOTIFY scopeChanged FINAL)
    // the items never looked into (the theme editor's own layers)
    Q_PROPERTY(QVariantList skip READ skip WRITE setSkip NOTIFY skipChanged FINAL)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged FINAL)

public:
    explicit ThemeItemWatcher(QObject *parent = nullptr);

    QQuickItem *scope() const { return m_scope; }
    void setScope(QQuickItem *scope);
    QVariantList skip() const;
    void setSkip(const QVariantList &skip);
    bool active() const { return m_active; }
    void setActive(bool active);

    // The interface as it is now taken as seen: called at the start of a
    // matching of everything, so that what changes after it is told.
    // Nothing is told before the first call.
    Q_INVOKABLE void seen();

signals:
    void scopeChanged();
    void skipChanged();
    void activeChanged();
    // The elements to match again, each with what is inside it: [[place
    // among the scope's children, place among that one's children...]],
    // an empty one for the scope itself. None is inside another.
    void changed(const QVariantList &paths);

private slots:
    // a row was given another index: nothing is drawn for that alone, so
    // it is itself a reason to look
    void stir();

private:
    struct Node
    {
        QPointer<QQuickItem> item;
        // a list's row: where "index" is among its properties (-1: it has
        // none) and the index it had (-1: none), as ThemeStyler._indexOf
        int indexAt = -1;
        double index = -1.;
        std::vector<Node> kids;
    };

    void watchWindow();
    void frame();
    void look();
    void forget();
    bool skipped(const QQuickItem *item) const;
    static double indexOf(QQuickItem *item, int &at);
    void take(Node &node, QQuickItem *item, int depth);
    void compare(Node &node, QList<int> &path, QVariantList &paths, int depth);

    QPointer<QQuickItem> m_scope;
    QList<QPointer<QQuickItem>> m_skip;
    bool m_active = false;
    QPointer<QQuickWindow> m_window;
    Node m_root;
    bool m_seen = false;
    bool m_looking = false;
    // (a window that never said it drew a frame is looked at as often as
    // the rules used to be matched)
    bool m_framed = false;
    QElapsedTimer m_since;
    qint64 m_gap = 0;
    QTimer m_later;
    QTimer m_still;
    QMetaMethod m_stir;
};
