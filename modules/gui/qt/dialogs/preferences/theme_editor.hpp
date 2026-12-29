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

#include <atomic>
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
    // What is behind the logo in the app's icon, as the one who draws it
    // reads it (RedesignPalette::iconLook's tile): of a theme's text, and of a
    // design to start from ({ logo, background, shape, size, radius,
    // gradient, angle, border, borderWidth }, each one optional)
    Q_INVOKABLE QString iconTile(const QString &text) const;
    Q_INVOKABLE QString designTile(const QVariantMap &design) const;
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

    // The lines of the code between two heights of the text, for their
    // numbers: [number (from 1), baseline, number, baseline...], each where
    // the text itself has the line. (Not a multiple of one line's height: a
    // line with letters the code's font has not, a comment in Hebrew, is
    // drawn in another font and can be taller, its baseline lower.)
    Q_INVOKABLE QVariantList linesInView(qreal top, qreal height) const;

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
// It looks at a frame of the window in which an element's children changed
// (Qt marks such an element for the renderer: read here, before the renderer
// takes the marks, and once more as it takes them, for what was marked in
// between), and when a row's index changes; never more often than what the
// last matching cost allows, and every two seconds besides (a window that
// draws nothing, an element's name changed). An interface whose elements
// stay the same ones costs nothing, still or moving.
// (Without Qt's private headers it looks at the frames that are drawn, as
// often as the last look's cost allows.)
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

    // What QML cannot read of an element.
    // Hidden itself (not by what holds it), or kept by its view without
    // being drawn: a row a list keeps to use again has the place and the
    // index it had, and reads as visible.
    Q_INVOKABLE bool hidden(QQuickItem *item) const;
    // The property has no value of its own and follows something: a width
    // or a height never set (the content's), a text's side never set (its
    // writing's direction). Given a value and given it back, it must follow
    // again: its old number written back would be a value of its own.
    Q_INVOKABLE bool unset(QQuickItem *item, const QString &property) const;
    // A property that was unset() when a theme took it, given back just
    // now, follows again. Not when the element's own binding is back on it
    // (it had one, with no value at that moment), nor when the interface
    // gave it another value since: `themed` is what the theme had set.
    Q_INVOKABLE void follow(QQuickItem *item, const QString &property, const QVariant &themed) const;
    // Made whole. A view makes a row beyond its edge over several frames:
    // it is among its parent's children before its own bindings are on it,
    // and Qt drops for good the binding of a property written before then.
    // Such an element is not to be given anything; it is told again, by
    // changed(), once it is whole.
    // (Known limit: Qt says whole before the element's onCompleted has run.
    // One made in steps that is stopped just there, and whose onCompleted
    // then writes a binding over a property a rule gives, loses that binding
    // when the rule goes. None of VLC's elements is made that way.)
    Q_INVOKABLE bool complete(QQuickItem *item) const;
    // one of the elements last seen is not whole yet
    Q_INVOKABLE bool unmade() const { return m_unmade; }
    // How many times the user has used the mouse, a key, the wheel or a touch
    // screen in the window: a state that changes with no new input since the
    // theme's last value was given is that value's doing (a :hover value that
    // moves the element from under a still pointer)
    Q_INVOKABLE double input() const { return double(m_input); }
    // a clock that only goes forward, in milliseconds
    Q_INVOKABLE double clock() const { return double(m_clock.elapsed()); }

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
    void later();
    // the window gives its elements to the renderer (on the thread that
    // draws, this one waiting)
    void synced();

private:
    struct Node
    {
        QPointer<QQuickItem> item;
        // a list's row: where "index" is among its properties (-1: it has
        // none) and the index it had (-1: none), as ThemeStyler._indexOf
        int indexAt = -1;
        double index = -1.;
        // its object name (a rule can name an element by it)
        QString name;
        // made whole when seen (see complete)
        bool complete = true;
        std::vector<Node> kids;
    };

    bool eventFilter(QObject *object, QEvent *event) override;
    void watchWindow();
    void frame();
    void look();
    void forget();
    void soon(qint64 wait);
    quint64 marks() const;
    bool skipped(const QQuickItem *item) const;
    static double indexOf(QQuickItem *item, int &at);
    void take(Node &node, QQuickItem *item, int depth);
    void compare(Node &node, QList<int> &path, QVariantList &paths, int depth);

    QPointer<QQuickItem> m_scope;
    QList<QPointer<QQuickItem>> m_skip;
    bool m_active = false;
    QPointer<QQuickWindow> m_window;
    QPointer<QWindow> m_shown; // the window the user sees (see shownWindow)
    QWindow *shownWindow();
    bool windowDown();
    Node m_root;
    bool m_seen = false;
    bool m_looking = false;
    // something may have changed since the last look
    bool m_stirred = false;
    // an element seen is not whole yet, and for how many looks in a row
    bool m_unmade = false;
    int m_waits = 0;
    // the marks read at the last frame (0: none, or taken since)
    std::atomic<quint64> m_marks { 0 };
    QElapsedTimer m_since;
    QElapsedTimer m_clock;
    quint64 m_input = 0;
    qint64 m_gap = 0;
    QTimer m_later;
    QTimer m_still;
    QMetaMethod m_stir;
};
