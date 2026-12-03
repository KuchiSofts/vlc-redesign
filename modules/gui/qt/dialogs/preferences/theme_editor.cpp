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
#include <QDir>
#include <QFile>
#include <QGuiApplication>
#include <QImage>
#include <QImageReader>
#include <QQuickTextDocument>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTextCharFormat>
#include <QTextDocument>
#include <QTextLayout>

#include <algorithm>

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
    return map;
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
    QFile file(path);
    if (path.isEmpty() || file.size() > maxThemeSize || !file.open(QIODevice::ReadOnly))
        return {};
    return QString::fromUtf8(file.readAll());
}

QString ThemeEditorController::iconData(const QString &path) const
{
    // (a picture the user chose on this computer: read here, once, and kept
    // in the theme as a small PNG; the theme itself never names a file)
    QFile file(path);
    if (path.isEmpty() || file.size() > 8 * 1024 * 1024)
        return {};
    QImageReader reader(path);
    // (pictures made of pixels only: a drawing (SVG) can hold another file of
    // this computer, which would then be in a theme its user shares)
    static const QList<QByteArray> formats = { "png", "jpg", "jpeg", "bmp" };
    const QSize size = reader.size();
    if (!formats.contains(reader.format().toLower()) || !size.isValid() || size.isEmpty()
        || size.width() > 8192 || size.height() > 8192)
        return {};
    // (made smaller, never larger: a small icon stays sharp)
    const int side = 96;
    if (size.width() > side || size.height() > side)
        reader.setScaledSize(size.scaled(side, side, Qt::KeepAspectRatio).expandedTo(QSize(1, 1)));
    const QImage image = reader.read();
    if (image.isNull())
        return {};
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
