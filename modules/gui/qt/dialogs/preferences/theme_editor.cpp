/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include "theme_editor.hpp"

#include "util/redesign_palette.hpp"

#include <QBuffer>
#include <QClipboard>
#include <QEvent>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QImage>
#include <QImageReader>
#include <QInputMethod>
#include <QAbstractTextDocumentLayout>
#include <QJSValue>
#include <QMetaProperty>
#include <QPainter>
#include <QQmlProperty>
#include <QQuickItem>
#include <QQuickRenderControl>
#include <QQuickTextDocument>
#include <QQuickWindow>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTextCharFormat>
#include <QTextDocument>
#include <QTextLayout>

// (as the other users of Qt Quick's private headers: a build without them
// still works, see ThemeItemWatcher)
#ifdef QT_QUICK_PRIVATE
#include <private/qqmldata_p.h>
#include <private/qquickitem_p.h>
#include <private/qquicktext_p_p.h>
#include <private/qquicktextedit_p_p.h>
#include <private/qquicktextinput_p_p.h>
#include <private/qquickwindow_p.h>
#endif

#include <algorithm>
#include <cmath>

namespace
{
// (a theme file is small: a larger one is not one)
// (a file's bytes for a theme's letters at their limit: three at most each)
constexpr qint64 maxThemeSize = 3 * RedesignPalette::maxThemeLength;

// #rrggbb, or #rrggbbaa as CSS writes it
QString hexOf(const QColor &color)
{
    return color.alpha() < 255 ? color.name() + QStringLiteral("%1").arg(color.alpha(), 2, 16, QLatin1Char('0'))
                               : color.name();
}
}

ThemeHighlighter::ThemeHighlighter(QTextDocument *document)
    : QObject(document)
    , m_document(document)
{
    connect(document, &QTextDocument::contentsChange, this, &ThemeHighlighter::contentsChanged);
}

void ThemeHighlighter::rehighlight()
{
    for (QTextBlock block = m_document->begin(); block.isValid(); block = block.next())
        highlight(block);
    redraw(0, m_document->characterCount());
}

void ThemeHighlighter::contentsChanged(int from, int removed, int added)
{
    Q_UNUSED(removed);
    if (m_redrawing)
        return;
    // the blocks changed, then the ones after them while a comment's state
    // changes (a "/*" typed colors the lines below it)
    QTextBlock block = m_document->findBlock(from);
    const int end = from + added;
    int last = from;
    while (block.isValid())
    {
        const int before = block.userState();
        highlight(block);
        last = block.position() + block.length();
        const bool changed = block.userState() != before;
        block = block.next();
        if (block.isValid() && block.position() > end && !changed)
            break;
    }
    redraw(m_document->findBlock(from).position(), last);
}

void ThemeHighlighter::redraw(int from, int to)
{
    m_redrawing = true;
    m_document->markContentsDirty(from, std::max(0, to - from));
    m_redrawing = false;
}

void ThemeHighlighter::highlight(const QTextBlock &block)
{
    const QString text = block.text();
    const int line = block.blockNumber() + 1;
    QList<QTextCharFormat> formats(text.length());
    const auto setFormat = [&formats](int start, int length, const QTextCharFormat &format) {
        for (int i = std::max(0, start); i < std::min<int>(int(formats.size()), start + length); ++i)
            formats[i] = format;
    };

    QTextCharFormat commentFormat;
    commentFormat.setForeground(comment);
    QTextCharFormat selectorFormat;
    selectorFormat.setForeground(selector);
    QTextCharFormat propertyFormat;
    propertyFormat.setForeground(property);
    QTextCharFormat valueFormat;
    valueFormat.setForeground(value);

    static const QRegularExpression selectors(QStringLiteral("(@media[^{]*|:root(\\.(dark|light))?|\\.(dark|light)|html)"));
    static const QRegularExpression properties(QStringLiteral("--[A-Za-z0-9-]+"));
    static const QRegularExpression values(QStringLiteral(":\\s*([^;}]+)"));
    for (QRegularExpressionMatchIterator it = selectors.globalMatch(text); it.hasNext();)
    {
        const QRegularExpressionMatch m = it.next();
        setFormat(int(m.capturedStart()), int(m.capturedLength()), selectorFormat);
    }
    for (QRegularExpressionMatchIterator it = properties.globalMatch(text); it.hasNext();)
    {
        const QRegularExpressionMatch m = it.next();
        setFormat(int(m.capturedStart()), int(m.capturedLength()), propertyFormat);
    }
    if (text.contains(QLatin1String("--")))
        for (QRegularExpressionMatchIterator it = values.globalMatch(text); it.hasNext();)
        {
            const QRegularExpressionMatch m = it.next();
            // (not the colon of a selector: ":root")
            if (m.captured(1).trimmed().startsWith(QLatin1String("root")))
                continue;
            setFormat(int(m.capturedStart(1)), int(m.capturedLength(1)), valueFormat);
        }

    // an element's rule: its selector on the line that opens it, and the
    // name of each of its properties (a line can hold the whole rule)
    static const QRegularExpression elementSelector(QStringLiteral("^\\s*([#A-Za-z_][^{};@]*)\\{"));
    static const QRegularExpression elementProperty(
        QStringLiteral("(?:^|[;{])\\s*([A-Za-z_][A-Za-z0-9_.]*)\\s*:(?!root)"));
    const QRegularExpressionMatch opened = elementSelector.match(text);
    if (opened.hasMatch())
        setFormat(int(opened.capturedStart(1)), int(opened.capturedLength(1)), selectorFormat);
    if (opened.hasMatch() || !text.contains(QLatin1Char('{')))
    {
        const qsizetype from = opened.hasMatch() ? opened.capturedEnd() - 1 : 0;
        for (QRegularExpressionMatchIterator it = elementProperty.globalMatch(text, from); it.hasNext();)
        {
            const QRegularExpressionMatch m = it.next();
            setFormat(int(m.capturedStart(1)), int(m.capturedLength(1)), propertyFormat);
        }
    }

    // comments, over a line or several (the state of the block before)
    const QTextBlock previous = block.previous();
    const bool inComment = previous.isValid() && previous.userState() == 1;
    int state = 0;
    int start = inComment ? 0 : int(text.indexOf(QLatin1String("/*")));
    bool continued = inComment;
    while (start >= 0)
    {
        const int end = int(text.indexOf(QLatin1String("*/"), continued ? start : start + 2));
        continued = false;
        int length;
        if (end < 0)
        {
            state = 1;
            length = int(text.length()) - start;
        }
        else
            length = end - start + 2;
        setFormat(start, length, commentFormat);
        start = int(text.indexOf(QLatin1String("/*"), start + length));
    }
    QTextBlock(block).setUserState(state);

    // a line the theme cannot read
    if (errorLines.contains(line))
        for (int i = 0; i < int(formats.size()); ++i)
        {
            if (text.at(i).isSpace())
                continue;
            formats[i].setUnderlineStyle(QTextCharFormat::WaveUnderline);
            formats[i].setUnderlineColor(error);
        }

    // the runs of one format
    QList<QTextLayout::FormatRange> ranges;
    for (int i = 0; i < int(formats.size());)
    {
        int j = i + 1;
        while (j < int(formats.size()) && formats[j] == formats[i])
            ++j;
        if (formats[i] != QTextCharFormat())
            ranges.append({ i, j - i, formats[i] });
        i = j;
    }
    if (QTextLayout *layout = block.layout())
        layout->setFormats(ranges);
}

ThemeEditorController::ThemeEditorController(QObject *parent)
    : QObject(parent)
    , m_comment(0x6B, 0x6B, 0x6B)
    , m_selector(0xD3, 0x79, 0x18)
    , m_property(0x8F, 0xB8, 0xE8)
    , m_value(0xEA, 0xEA, 0xEA)
    , m_error(0xE1, 0x50, 0x33)
{
}

void ThemeEditorController::setDocument(QQuickTextDocument *document)
{
    if (document == m_document)
        return;
    if (m_highlighter)
        delete m_highlighter.data();
    m_document = document;
    if (m_document && m_document->textDocument())
    {
        m_highlighter = new ThemeHighlighter(m_document->textDocument());
        restyle();
    }
    emit documentChanged();
}

void ThemeEditorController::restyle()
{
    if (!m_highlighter)
        return;
    m_highlighter->comment = m_comment;
    m_highlighter->selector = m_selector;
    m_highlighter->property = m_property;
    m_highlighter->value = m_value;
    m_highlighter->error = m_error;
    m_highlighter->rehighlight();
}

void ThemeEditorController::setCommentColor(const QColor &color) { m_comment = color; restyle(); }
void ThemeEditorController::setSelectorColor(const QColor &color) { m_selector = color; restyle(); }
void ThemeEditorController::setPropertyColor(const QColor &color) { m_property = color; restyle(); }
void ThemeEditorController::setValueColor(const QColor &color) { m_value = color; restyle(); }
void ThemeEditorController::setErrorColor(const QColor &color) { m_error = color; restyle(); }

QVariantList ThemeEditorController::check(const QString &text)
{
    QList<RedesignPalette::Issue> issues;
    RedesignPalette::parse(text, &issues);
    QVariantList list;
    QSet<int> lines;
    for (const RedesignPalette::Issue &issue : issues)
    {
        const char *kind = issue.kind == RedesignPalette::Issue::UnknownProperty ? "property"
                           : issue.kind == RedesignPalette::Issue::NotAColor ? "color"
                           : issue.kind == RedesignPalette::Issue::NotSafe ? "unsafe"
                           : issue.kind == RedesignPalette::Issue::TooLarge ? "large" : "syntax";
        list.append(QVariantMap { { QStringLiteral("line"), issue.line },
                                  { QStringLiteral("kind"), QString::fromLatin1(kind) },
                                  { QStringLiteral("text"), issue.text } });
        lines.insert(issue.line);
    }
    if (m_highlighter && lines != m_highlighter->errorLines)
    {
        m_highlighter->errorLines = lines;
        m_highlighter->rehighlight();
    }
    return list;
}

QString ThemeEditorController::withProperty(const QString &text, const QString &property, const QString &value,
                                           const QString &scheme) const
{
    return RedesignPalette::withProperty(text, property, value, scheme);
}

QString ThemeEditorController::withElementProperty(const QString &text, const QString &selector,
                                                   const QString &property, const QString &value) const
{
    return RedesignPalette::withElementProperty(text, selector, property, value);
}

QVariantMap ThemeEditorController::elementValues(const QString &text, const QString &selector, bool dark) const
{
    const RedesignPalette::Theme theme = RedesignPalette::parse(text);
    QVariantMap map;
    const QString wanted = RedesignPalette::normalizedSelector(selector);
    for (const RedesignPalette::ElementRule &rule : dark ? theme.darkElements : theme.lightElements)
        if (rule.selector == wanted && !rule.scoped)
            for (const auto &property : rule.properties)
                map.insert(property.first, property.second);
    return map;
}

QVariantMap ThemeEditorController::values(const QString &text, bool dark) const
{
    const RedesignPalette::Theme theme = RedesignPalette::parse(text);
    const RedesignPalette::Scheme &scheme = dark ? theme.dark : theme.light;
    QVariantMap map;
    for (const RedesignPalette::Role &role : RedesignPalette::roles())
    {
        const QRgb grey = dark ? role.dark : role.light;
        if (grey && scheme.roles.contains(grey))
            map.insert(QString::fromLatin1(role.name), hexOf(scheme.roles.value(grey)));
    }
    if (scheme.accent.isValid())
        map.insert(QStringLiteral("accent"), hexOf(scheme.accent));
    if (scheme.logo.isValid())
        map.insert(QStringLiteral("logo"), hexOf(scheme.logo));
    if (theme.tile.background.isValid())
        map.insert(QStringLiteral("logo-background"), hexOf(theme.tile.background));
    if (!theme.tile.shape.isEmpty())
        map.insert(QStringLiteral("logo-shape"), theme.tile.shape);
    map.insert(QStringLiteral("logo-size"), theme.tile.size);
    map.insert(QStringLiteral("logo-radius"), theme.tile.radius);
    if (theme.tile.gradient.isValid())
        map.insert(QStringLiteral("logo-gradient"), hexOf(theme.tile.gradient));
    map.insert(QStringLiteral("logo-gradient-angle"), theme.tile.angle);
    if (theme.tile.border.isValid())
        map.insert(QStringLiteral("logo-border"), hexOf(theme.tile.border));
    map.insert(QStringLiteral("logo-border-width"), theme.tile.borderWidth);
    return map;
}

QString ThemeEditorController::iconTile(const QString &text) const
{
    // ("rrggbb-" and the tile, or less: no tile)
    return RedesignPalette::iconLook(RedesignPalette::parse(text)).mid(7);
}

QString ThemeEditorController::designTile(const QVariantMap &design) const
{
    // (through the theme's own text: one reader, with its limits)
    QString text = QStringLiteral(":root {");
    static const QPair<const char *, const char *> names[] = {
        { "logo", "logo" }, { "background", "logo-background" }, { "shape", "logo-shape" }, { "size", "logo-size" },
        { "radius", "logo-radius" }, { "gradient", "logo-gradient" }, { "angle", "logo-gradient-angle" },
        { "border", "logo-border" }, { "borderWidth", "logo-border-width" },
    };
    for (const auto &name : names)
    {
        const QVariant value = design.value(QLatin1String(name.first));
        if (!value.isValid())
            continue;
        // (a value is one word: nothing of it ends the property or the block)
        QString word = value.toString();
        word.remove(QRegularExpression(QStringLiteral("[^#0-9A-Za-z.%-]")));
        text += QStringLiteral(" --%1: %2;").arg(QLatin1String(name.second), word);
    }
    return RedesignPalette::iconLook(RedesignPalette::parse(text + QStringLiteral(" }"))).mid(7);
}

QStringList ThemeEditorController::roleNames() const
{
    QStringList names;
    for (const RedesignPalette::Role &role : RedesignPalette::roles())
        names.append(QString::fromLatin1(role.name));
    return names;
}

QColor ThemeEditorController::roleGrey(const QString &role, bool dark) const
{
    for (const RedesignPalette::Role &r : RedesignPalette::roles())
        if (role == QLatin1String(r.name))
        {
            // (in light, the muted text is the text's grey)
            const QRgb grey = dark ? r.dark : (r.light ? r.light : 0xFF2E2E2E);
            return QColor::fromRgb(grey);
        }
    return {};
}

QString ThemeEditorController::roleOf(const QColor &grey, bool dark) const
{
    const QRgb rgb = grey.rgb() | 0xFF000000;
    for (const RedesignPalette::Role &role : RedesignPalette::roles())
        if ((dark ? role.dark : role.light) == rgb)
            return QString::fromLatin1(role.name);
    return {};
}

QVariantMap ThemeEditorController::themeInfo(const QString &text) const
{
    QVariantMap info;
    const qsizetype end = text.indexOf(QLatin1String("*/"));
    const QString head = text.left(end < 0 ? 2048 : end);
    static const QRegularExpression field(QStringLiteral("@(name|description|author)[ \\t]+([^\\n*]+)"));
    for (QRegularExpressionMatchIterator it = field.globalMatch(head); it.hasNext();)
    {
        const QRegularExpressionMatch m = it.next();
        info.insert(m.captured(1), m.captured(2).trimmed());
    }
    return info;
}

QVariantList ThemeEditorController::builtInThemes() const
{
    QVariantList list;
    const QDir dir(QStringLiteral(":/redesign/themes"));
    const auto sample = [](const RedesignPalette::Scheme &scheme, bool dark) {
        const auto drawn = [&scheme](QRgb grey) {
            return hexOf(RedesignPalette::apply(QColor::fromRgb(grey), scheme));
        };
        return QVariantMap {
            { QStringLiteral("background"), drawn(dark ? 0xFF0E0E0E : 0xFFC2C2C1) },
            { QStringLiteral("surface"), drawn(dark ? 0xFF191919 : 0xFFABABAA) },
            { QStringLiteral("text"), drawn(dark ? 0xFFEAEAEA : 0xFF2E2E2E) },
            { QStringLiteral("accent"), scheme.accent.isValid() ? hexOf(scheme.accent) : QString() },
        };
    };
    for (const QString &file : dir.entryList({ QStringLiteral("*.css") }, QDir::Files, QDir::Name))
    {
        QFile in(dir.filePath(file));
        if (!in.open(QIODevice::ReadOnly))
            continue;
        const QString text = QString::fromUtf8(in.readAll());
        const RedesignPalette::Theme theme = RedesignPalette::parse(text);
        QVariantMap entry = themeInfo(text);
        entry.insert(QStringLiteral("file"), file);
        entry.insert(QStringLiteral("text"), text);
        entry.insert(QStringLiteral("dark"), sample(theme.dark, true));
        entry.insert(QStringLiteral("light"), sample(theme.light, false));
        list.append(entry);
    }
    return list;
}

QString ThemeEditorController::readFile(const QString &path) const
{
    if (path.isEmpty())
        return {};
    const QFileInfo info(path);
    if (!info.isFile() || info.size() > maxThemeSize)
        return {};
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.isSequential())
        return {};
    const QByteArray bytes = file.read(maxThemeSize + 1);
    if (bytes.size() > maxThemeSize)
        return {};
    return QString::fromUtf8(bytes);
}

QString ThemeEditorController::iconData(const QString &path) const
{
    // (a picture the user chose on this computer: read here, once, and kept
    // in the theme as a small PNG; the theme itself never names a file)
    constexpr qint64 maxIconFileSize = 8 * 1024 * 1024;
    if (path.isEmpty())
        return {};
    const QFileInfo info(path);
    if (!info.isFile() || info.size() > maxIconFileSize)
        return {};
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || file.isSequential() || file.size() > maxIconFileSize)
        return {};
    QImageReader reader(&file);
    // (pictures made of pixels only: a drawing (SVG) can hold another file of
    // this computer, which would then be in a theme its user shares)
    static const QList<QByteArray> formats = { "png", "jpg", "jpeg", "bmp" };
    if (!formats.contains(reader.format().toLower()))
        return {};
    const QSize size = reader.size();
    if (!size.isValid() || size.isEmpty() || size.width() > 8192 || size.height() > 8192)
        return {};
    // (made smaller, never larger: a small icon stays sharp)
    const int side = 96;
    if (size.width() > side || size.height() > side)
        reader.setScaledSize(size.scaled(side, side, Qt::KeepAspectRatio).expandedTo(QSize(1, 1)));
    const QImage read = reader.read();
    if (read.isNull())
        return {};
    // Its pixels only, on a picture made here: the one read keeps what its
    // file said beside them (texts: the program, the author, a comment; a
    // color profile), which would go with the theme to whoever it is shared
    // with.
    QImage image(read.size(), QImage::Format_ARGB32);
    if (image.isNull())
        return {};
    // (the same density on every computer: a new picture takes the screen's,
    // which is written in the file)
    image.setDotsPerMeterX(3780);
    image.setDotsPerMeterY(3780);
    image.fill(Qt::transparent);
    {
        QPainter painter(&image);
        painter.setCompositionMode(QPainter::CompositionMode_Source);
        // (pixel for pixel: a file named "...@2x.png" is read as twice as
        // dense, and would be drawn at half its size in a corner)
        painter.drawImage(image.rect(), read, read.rect());
    }
    QByteArray png;
    QBuffer buffer(&png);
    if (!buffer.open(QIODevice::WriteOnly) || !image.save(&buffer, "PNG"))
        return {};
    const QString value = QStringLiteral("url(data:image/png;base64,%1)").arg(QString::fromLatin1(png.toBase64()));
    return RedesignPalette::safeIconValue(value) ? value : QString();
}

void ThemeEditorController::copyText(const QString &text) const
{
    if (QClipboard *clipboard = QGuiApplication::clipboard())
        clipboard->setText(text);
}

QString ThemeEditorController::clipboardText() const
{
    const QClipboard *clipboard = QGuiApplication::clipboard();
    if (!clipboard)
        return {};
    // A theme copied from a post with the lines of three backticks around it:
    // without them. Then one more than the limit at most: a text over it is
    // told as too large, not read cut.
    QString text = clipboard->text().left(4 * RedesignPalette::maxThemeLength);
    if (text.contains(QLatin1String("```")))
    {
        QStringList kept;
        const QStringList lines = text.split(QLatin1Char('\n'));
        for (const QString &line : lines)
            if (!line.trimmed().startsWith(QLatin1String("```")))
                kept.append(line);
        text = kept.join(QLatin1Char('\n'));
    }
    return text.left(RedesignPalette::maxThemeLength + 1);
}

QString ThemeEditorController::exportPath() const
{
    const QString folder = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    return folder.isEmpty() ? QStringLiteral("vlc-theme.css") : folder + QStringLiteral("/vlc-theme.css");
}

bool ThemeEditorController::writeFile(const QString &path, const QString &text) const
{
    if (path.isEmpty())
        return false;
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    file.write(text.toUtf8());
    return file.commit();
}

QVariantList ThemeEditorController::linesInView(qreal top, qreal height) const
{
    QVariantList lines;
    QTextDocument *const document = m_document ? m_document->textDocument() : nullptr;
    QAbstractTextDocumentLayout *const layout = document ? document->documentLayout() : nullptr;
    if (!layout || !(height > 0.))
        return lines;
    // the first line that ends under the top (the lines are one under another)
    int low = 0;
    int high = qMax(0, document->blockCount() - 1);
    while (low < high)
    {
        const int middle = low + (high - low) / 2;
        if (layout->blockBoundingRect(document->findBlockByNumber(middle)).bottom() > top)
            high = middle;
        else
            low = middle + 1;
    }
    // (a view shows a few dozen lines: never a list without an end)
    constexpr int most = 512;
    for (QTextBlock block = document->findBlockByNumber(low); block.isValid() && lines.size() < 2 * most;
         block = block.next())
    {
        const QRectF rect = layout->blockBoundingRect(block);
        if (rect.top() >= top + height)
            break;
        // (the baseline: a line with letters of another font has it lower
        // than a plain line, and its number sits on it with the code)
        const QTextLayout *const text = block.layout();
        const qreal ascent = text && text->lineCount() > 0 ? text->lineAt(0).ascent()
                                                            : QFontMetricsF(document->defaultFont()).ascent();
        lines.append(block.blockNumber() + 1);
        lines.append(rect.top() + ascent);
    }
    return lines;
}

// ---- ThemeItemWatcher

namespace
{
// The least time between two looks, in milliseconds, and the most the
// matching's cost can stretch it to: eight times what the last matching
// took, so an interface that keeps changing gives the rules an eighth of
// one core at the very most.
constexpr qint64 watchGapMin = 50;
constexpr qint64 watchGapMax = 1000;
// looked at this often whatever was marked (a window that draws nothing, an
// element's name changed); an interface in no window, which has no frame to
// look at, as often as the rules were matched before
constexpr int watchStill = 2000;
constexpr int watchStillNoWindow = 350;
// (deeper than any interface is)
constexpr int watchDepth = 256;

// (whether an item was made whole is the item's own to ask: asked through a
// type of its kind)
struct ItemAccess : QQuickItem
{
    static bool complete(const QQuickItem *item) { return (item->*(&ItemAccess::isComponentComplete))(); }
};
}

ThemeItemWatcher::ThemeItemWatcher(QObject *parent)
    : QObject(parent)
{
    m_clock.start();
    m_stir = staticMetaObject.method(staticMetaObject.indexOfSlot("stir()"));
    m_later.setSingleShot(true);
    connect(&m_later, &QTimer::timeout, this, &ThemeItemWatcher::later);
    m_still.setInterval(watchStillNoWindow);
    connect(&m_still, &QTimer::timeout, this, [this]() {
        // (the window minimized or in the tray: nothing is drawn to match, so
        // no walk through all its elements every 2 s; one look when it comes
        // back, see shownWindow)
        if (windowDown())
            return;
        if (m_seen && m_since.elapsed() >= m_gap)
            look();
    });
}

void ThemeItemWatcher::setScope(QQuickItem *scope)
{
    if (m_scope == scope)
        return;
    if (m_scope)
        disconnect(m_scope, &QQuickItem::windowChanged, this, &ThemeItemWatcher::watchWindow);
    m_scope = scope;
    forget();
    if (m_scope)
        connect(m_scope, &QQuickItem::windowChanged, this, &ThemeItemWatcher::watchWindow);
    watchWindow();
    emit scopeChanged();
}

QVariantList ThemeItemWatcher::skip() const
{
    QVariantList list;
    for (const QPointer<QQuickItem> &item : m_skip)
        if (item)
            list.append(QVariant::fromValue(item.data()));
    return list;
}

void ThemeItemWatcher::setSkip(const QVariantList &skip)
{
    QList<QPointer<QQuickItem>> items;
    for (const QVariant &value : skip)
        if (QQuickItem *const item = qobject_cast<QQuickItem *>(value.value<QObject *>()))
            items.append(item);
    if (items == m_skip)
        return;
    m_skip = items;
    forget();
    emit skipChanged();
}

void ThemeItemWatcher::setActive(bool active)
{
    if (m_active == active)
        return;
    m_active = active;
    if (m_active)
        m_still.start();
    else
    {
        m_still.stop();
        forget();
    }
    watchWindow();
    emit activeChanged();
}

bool ThemeItemWatcher::eventFilter(QObject *object, QEvent *event)
{
    // What the user does, as it reaches the window, not what Qt makes of it:
    // the hover Qt sends itself at a frame, when an element moved under a
    // still pointer, and the focus it moves from a hidden element, go to the
    // elements and their hover handlers, never to the window
    // (qquickdeliveryagent.cpp: flushFrameSynchronousEvents, sendHoverEvent).
    // Every compositor gives the window the user's input, X11's too
    // (CompositorX11UISurface::eventFilter).
    if (object != m_window)
        return false;
    switch (event->type())
    {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick:
    case QEvent::MouseMove:
    case QEvent::Wheel:
    case QEvent::KeyPress:
    case QEvent::KeyRelease:
    // (a key that is a shortcut: the window gets only this)
    case QEvent::ShortcutOverride:
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
    case QEvent::TouchCancel:
    case QEvent::TabletPress:
    case QEvent::TabletMove:
    case QEvent::TabletRelease:
    case QEvent::Enter:
    case QEvent::Leave:
    case QEvent::FocusIn:
    case QEvent::FocusOut:
        ++m_input;
        break;
    default:
        break;
    }
    return false;
}

void ThemeItemWatcher::watchWindow()
{
    QQuickWindow *const window = m_active && m_scope ? m_scope->window() : nullptr;
    if (window == m_window)
        return;
    if (m_window)
    {
        disconnect(m_window, &QQuickWindow::afterAnimating, this, &ThemeItemWatcher::frame);
        disconnect(m_window, &QQuickWindow::beforeSynchronizing, this, &ThemeItemWatcher::synced);
        m_window->removeEventFilter(this);
    }
    m_window = window;
    m_marks.store(0, std::memory_order_relaxed);
    m_still.setInterval(m_window ? watchStill : watchStillNoWindow);
    if (m_window)
    {
        // (on the interface's thread, before the frame's items are given to
        // the renderer: what the rules set then is drawn in that very frame;
        // what an element's new size moves around it, in the next one)
        connect(m_window, &QQuickWindow::afterAnimating, this, &ThemeItemWatcher::frame);
        // (the user's input, counted: see input() and eventFilter)
        m_window->installEventFilter(this);
#ifdef QT_QUICK_PRIVATE
        // (as they are given: called where it happens, see synced)
        connect(m_window, &QQuickWindow::beforeSynchronizing, this, &ThemeItemWatcher::synced, Qt::DirectConnection);
#endif
    }
    shownWindow();
}

// The window the user sees and minimizes: the items' own window on Windows;
// on X11 an offscreen one drawn into the real window, on macOS a child of it.
// Its showing again calls a look (what changed meanwhile)
QWindow *ThemeItemWatcher::shownWindow()
{
    QWindow *window = m_window ? QQuickRenderControl::renderWindowFor(m_window) : nullptr;
    if (!window)
        window = m_window;
    while (window && window->parent())
        window = window->parent();
    if (window != m_shown)
    {
        if (m_shown)
            disconnect(m_shown, &QWindow::visibilityChanged, this, &ThemeItemWatcher::stir);
        m_shown = window;
        if (m_shown)
            connect(m_shown, &QWindow::visibilityChanged, this, &ThemeItemWatcher::stir);
    }
    return window;
}

bool ThemeItemWatcher::windowDown()
{
    const QWindow *const window = shownWindow();
    return window && (!window->isVisible() || window->visibility() == QWindow::Minimized);
}

void ThemeItemWatcher::forget()
{
    m_root = Node();
    m_seen = false;
    m_stirred = false;
    m_unmade = false;
    m_waits = 0;
    m_later.stop();
}

// The next look in `wait` milliseconds, unless one is due sooner
void ThemeItemWatcher::soon(qint64 wait)
{
    const int time = int(qBound(qint64(0), wait, qint64(watchStill)));
    if (!m_later.isActive() || m_later.remainingTime() > time)
        m_later.start(time);
}

bool ThemeItemWatcher::hidden(QQuickItem *item) const
{
    if (!item)
        return true;
#ifdef QT_QUICK_PRIVATE
    const QQuickItemPrivate *const d = QQuickItemPrivate::get(item);
    return !d->explicitVisible || d->culled;
#else
    return !item->isVisible();
#endif
}

bool ThemeItemWatcher::unset(QQuickItem *item, const QString &property) const
{
    if (!item)
        return false;
#ifdef QT_QUICK_PRIVATE
    if (property == QLatin1String("width"))
        return !QQuickItemPrivate::get(item)->widthValid();
    if (property == QLatin1String("height"))
        return !QQuickItemPrivate::get(item)->heightValid();
    if (property == QLatin1String("horizontalAlignment"))
    {
        if (QQuickText *const text = qobject_cast<QQuickText *>(item))
            return QQuickTextPrivate::get(text)->hAlignImplicit;
        if (QQuickTextInput *const input = qobject_cast<QQuickTextInput *>(item))
            return QQuickTextInputPrivate::get(input)->hAlignImplicit;
        if (QQuickTextEdit *const edit = qobject_cast<QQuickTextEdit *>(item))
            return QQuickTextEditPrivate::get(edit)->hAlignImplicit;
    }
#else
    // (what can be told without them: a size that is the content's now, a
    // text's side that is the one its writing gives now. Not quite the same:
    // a width written equal to the content's, or a side written equal to the
    // writing's, is taken for one that follows it. The app's builds have the
    // headers.)
    if (property == QLatin1String("width"))
        return item->width() == item->implicitWidth();
    if (property == QLatin1String("height"))
        return item->height() == item->implicitHeight();
    if (property == QLatin1String("horizontalAlignment")
        && (item->inherits("QQuickText") || item->inherits("QQuickTextInput") || item->inherits("QQuickTextEdit")))
    {
        const int side = item->property("horizontalAlignment").toInt();
        // (a side of its own in a mirrored layout is drawn on the other side;
        // one that follows the writing never is)
        if (item->property("effectiveHorizontalAlignment").toInt() != side)
            return false;
        // (the writing of a rich text is not its text's first letters: taken
        // as a side of its own, as before)
        const QString text = item->property("text").toString();
        if (Qt::mightBeRichText(text))
            return false;
        const bool rightToLeft = text.isEmpty()
            ? QGuiApplication::inputMethod()->inputDirection() == Qt::RightToLeft
            : text.isRightToLeft();
        return side == int(rightToLeft ? Qt::AlignRight : Qt::AlignLeft);
    }
#endif
    return false;
}

void ThemeItemWatcher::follow(QQuickItem *item, const QString &property, const QVariant &themed) const
{
    if (!item)
        return;
    const bool wide = property == QLatin1String("width");
    if (wide || property == QLatin1String("height"))
    {
        // (the element's own binding, put back by the theme's Binding as it
        // let go: one that gives no value at times, "width: wide ? 300 :
        // undefined", reads as never set while it gives none)
        if (wide ? item->bindableWidth().hasBinding() : item->bindableHeight().hasBinding())
            return;
        if ((wide ? item->width() : item->height()) != themed.toReal())
            return;
        if (wide)
            item->resetWidth();
        else
            item->resetHeight();
        return;
    }
    const QQmlProperty own(item, property);
    if (!own.isValid() || !own.isResettable())
        return;
#ifdef QT_QUICK_PRIVATE
    const QQmlData *const data = QQmlData::get(item);
    if (data && data->hasBindingBit(own.index()))
        return;
#endif
    if (own.read().toInt() == themed.toInt())
        own.reset();
}

bool ThemeItemWatcher::complete(QQuickItem *item) const
{
    return item && ItemAccess::complete(item);
}

bool ThemeItemWatcher::skipped(const QQuickItem *item) const
{
    for (const QPointer<QQuickItem> &skip : m_skip)
        if (skip.data() == item)
            return true;
    return false;
}

// The index an element has as a list's row, and where "index" is among its
// properties (given when known, found when not; -1: it has none). A number
// from 0 up counts, anything else is no index: as ThemeStyler._indexOf.
double ThemeItemWatcher::indexOf(QQuickItem *item, int &at)
{
    const QMetaObject *const meta = item->metaObject();
    if (at < 0 || at >= meta->propertyCount() || qstrcmp(meta->property(at).name(), "index") != 0)
        at = meta->indexOfProperty("index");
    if (at < 0)
        return -1.;
    QVariant value = meta->property(at).read(item);
    if (value.userType() == qMetaTypeId<QJSValue>())
        value = value.value<QJSValue>().toVariant();
    switch (value.typeId())
    {
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::LongLong:
    case QMetaType::ULongLong:
    case QMetaType::Short:
    case QMetaType::UShort:
    case QMetaType::Float:
    case QMetaType::Double:
        break;
    default:
        return -1.;
    }
    const double number = value.toDouble();
    return std::isfinite(number) && number >= 0. ? number : -1.;
}

void ThemeItemWatcher::take(Node &node, QQuickItem *item, int depth)
{
    node.item = item;
    node.name = item->objectName();
    node.complete = ItemAccess::complete(item);
    if (!node.complete)
        m_unmade = true;
    node.indexAt = -1;
    node.index = indexOf(item, node.indexAt);
    if (node.indexAt >= 0)
    {
        // (once for an element, however often it is taken; gone with it)
        const QMetaProperty property = item->metaObject()->property(node.indexAt);
        if (property.hasNotifySignal())
            connect(item, property.notifySignal(), this, m_stir, Qt::UniqueConnection);
    }
    node.kids.clear();
    if (depth >= watchDepth || skipped(item))
        return;
    const QList<QQuickItem *> children = item->childItems();
    node.kids.resize(size_t(children.size()));
    for (qsizetype i = 0; i < children.size(); ++i)
        take(node.kids[size_t(i)], children.at(i), depth + 1);
}

// What changed under an element since it was last seen, each as its path
// from the scope, and seen as it is now. An element whose children are not
// the same ones in the same order is told whole; so is a child whose index
// or name changed, or which was not whole and now is. What is inside one
// that is told is not looked at apart.
void ThemeItemWatcher::compare(Node &node, QList<int> &path, QVariantList &paths, int depth)
{
    QQuickItem *const item = node.item.data();
    if (depth >= watchDepth || skipped(item))
        return;
    const QList<QQuickItem *> children = item->childItems();
    bool same = children.size() == qsizetype(node.kids.size());
    // (an element that left is null here: never taken for a new one made
    // where it was)
    for (qsizetype i = 0; same && i < children.size(); ++i)
        same = node.kids[size_t(i)].item.data() == children.at(i);
    // (a plain list of numbers for the QML side: a list in a list)
    const auto tell = [&path, &paths]() {
        QVariantList places;
        places.reserve(path.size());
        for (const int place : std::as_const(path))
            places.append(place);
        paths.append(QVariant(places));
    };
    if (!same)
    {
        take(node, item, depth);
        tell();
        return;
    }
    for (qsizetype i = 0; i < children.size(); ++i)
    {
        Node &kid = node.kids[size_t(i)];
        QQuickItem *const child = children.at(i);
        path.append(int(i));
        if ((kid.indexAt >= 0 && indexOf(child, kid.indexAt) != kid.index) || child->objectName() != kid.name
            || (!kid.complete && ItemAccess::complete(child)))
        {
            take(kid, child, depth + 1);
            tell();
        }
        else
        {
            if (!kid.complete)
                m_unmade = true;
            compare(kid, path, paths, depth + 1);
        }
        path.removeLast();
    }
}

void ThemeItemWatcher::seen()
{
    forget();
    if (!m_active || !m_scope)
        return;
    take(m_root, m_scope, 0);
    m_seen = true;
    m_gap = watchGapMin;
    m_since.start();
    if (m_unmade)
        soon(m_gap);
}

void ThemeItemWatcher::stir()
{
    m_stirred = true;
    if (m_active && m_seen)
        soon(m_gap - m_since.elapsed());
}

void ThemeItemWatcher::later()
{
    // (the window down: an unfinished element's next look waits for it to
    // come back, when stir() calls one)
    if (windowDown())
        return;
    // (the time to wait can have grown since: a matching in between)
    const qint64 wait = m_gap - m_since.elapsed();
    if (wait > 0 && m_active && m_seen)
        m_later.start(int(wait));
    else
        look();
}

// The children marks of the window's elements now, as one number (0: none):
// which elements are marked and how many children each has. Qt marks an
// element for the renderer when one of its children came or left, or their
// order changed, and takes the marks back as it gives the frame's elements
// to the renderer.
quint64 ThemeItemWatcher::marks() const
{
#ifdef QT_QUICK_PRIVATE
    const QQuickWindow *const window = m_window.data();
    if (!window)
        return 0;
    constexpr quint32 children = QQuickItemPrivate::ChildrenChanged | QQuickItemPrivate::ChildrenStackingChanged;
    quint64 sum = 0;
    bool any = false;
    for (QQuickItem *item = QQuickWindowPrivate::get(window)->dirtyItemList; item;
         item = QQuickItemPrivate::get(item)->nextDirtyItem)
    {
        const QQuickItemPrivate *const d = QQuickItemPrivate::get(item);
        if (d->dirtyAttributes & children)
        {
            any = true;
            // (its first and last child too: one taken away and one added
            // under an element marked already leave the count as it was.
            // Mixed for each element, so two of them that swap children
            // change the sum.)
            const auto mix = [](quint64 x) {
                x ^= x >> 31;
                return x * Q_UINT64_C(0x9E3779B97F4A7C15);
            };
            const quint64 first = d->childItems.isEmpty() ? 0 : quint64(quintptr(d->childItems.constFirst()));
            const quint64 last = d->childItems.isEmpty() ? 0 : quint64(quintptr(d->childItems.constLast()));
            quint64 h = mix(quint64(quintptr(item)) ^ quint64(d->childItems.size()));
            h = mix(h ^ first);
            sum += mix(h ^ last);
        }
    }
    return any ? (sum | 1) : 0;
#else
    return 0;
#endif
}

// A frame of the window: a reason to look when an element's children changed
// since the last frame (see marks); an interface that only moves has no
// mark, and is not looked at.
void ThemeItemWatcher::frame()
{
    if (!m_active || !m_seen)
        return;
#ifdef QT_QUICK_PRIVATE
    const quint64 marked = marks();
    m_marks.store(marked, std::memory_order_relaxed);
    if (marked != 0)
        m_stirred = true;
#else
    // (without Qt's marks any frame can hold a new element: looked at as
    // often as the gap lets, an eighth of the time at most; see look())
    m_stirred = true;
#endif
    if (!m_stirred)
        return;
    const qint64 wait = m_gap - m_since.elapsed();
    if (wait > 0)
    {
        // (too soon after the last look: once the time is up, frame or not)
        soon(wait);
        return;
    }
    look();
}

// The marks are about to be taken. What was marked since frame() read them
// would never be seen: an element a rule's own value made (a Loader on the
// size it set), one made in another answer to the frame, a picture of the
// window taken between two frames (no frame() comes before that one). Called
// on the thread that draws while this one waits for it, or on this one:
// nothing here is touched by both at once, and the look is asked for, not
// done.
void ThemeItemWatcher::synced()
{
    const quint64 now = marks();
    const quint64 before = m_marks.exchange(0, std::memory_order_relaxed);
    if (now != 0 && now != before)
        QMetaObject::invokeMethod(this, &ThemeItemWatcher::stir, Qt::QueuedConnection);
}

void ThemeItemWatcher::look()
{
    if (!m_active || !m_seen || m_looking)
        return;
    if (!m_scope || m_root.item.data() != m_scope.data())
    {
        forget();
        return;
    }
    m_looking = true;
    m_stirred = false;
    m_unmade = false;
    m_since.start();
    // (what the whole look takes, comparing and matching, sets how soon the
    // next one may come: never more than an eighth of the time)
    QElapsedTimer cost;
    cost.start();
    QList<int> path;
    QVariantList paths;
    if (!m_root.complete && ItemAccess::complete(m_scope))
    {
        take(m_root, m_scope, 0);
        paths.append(QVariant(QVariantList()));
    }
    else
    {
        if (!m_root.complete)
            m_unmade = true;
        compare(m_root, path, paths, 0);
    }
    if (!paths.isEmpty())
    {
        // (the rules are matched within the signal)
        emit changed(paths);
        m_since.start();
        m_waits = 0;
    }
    m_gap = qBound(watchGapMin, 8 * cost.elapsed(), watchGapMax);
    // An element that is not whole yet is told once it is, and no frame
    // says when: looked for, less often each time nothing came of it (a
    // row its view never finishes is no reason to look forever), every two
    // seconds at the least, as everything is.
    if (m_unmade)
    {
        soon(qMax(m_gap, watchGapMin) << qMin(m_waits, 6));
        ++m_waits;
    }
    else
        m_waits = 0;
    m_looking = false;
}
