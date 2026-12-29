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

#include "redesign_palette.hpp"

#include <QByteArray>
#include <QFile>
#include <QLinearGradient>
#include <QPainter>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QtMath>

#include <algorithm>
#include <cmath>

namespace
{
// Slate: the hue and the strength measured on cool dark interfaces (panels at
// OKLCH chroma 0.011 to 0.013, hue 268 to 280; texts near white at 0.008)
constexpr double slateHue = 278.0;
constexpr double slateStrength = 0.020;
// A color gives 0.3 of its chroma, at most this: a vivid color tints the
// panels clearly without turning them into its color
constexpr double colorScale = 0.30;
constexpr double maxStrength = 0.060;
// Below this a tint cannot be seen: the design's greys
constexpr double minStrength = 0.004;
// A grey of the design: its channels at most this far apart (#C2C2C1, the
// light theme's window, is one; #4C4A48, the warm window frame, is not)
constexpr int greySpread = 2;

double toLinear(double c)
{
    return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

double toGamma(double c)
{
    c = std::clamp(c, 0.0, 1.0);
    return c <= 0.0031308 ? 12.92 * c : 1.055 * std::pow(c, 1.0 / 2.4) - 0.055;
}

struct Lab
{
    double L, a, b;
};

// sRGB (linear) to OKLab and back (Björn Ottosson, 2020)
Lab toOklab(double r, double g, double b)
{
    const double l = std::cbrt(0.4122214708 * r + 0.5363325363 * g + 0.0514459929 * b);
    const double m = std::cbrt(0.2119034982 * r + 0.6806995451 * g + 0.1073969566 * b);
    const double s = std::cbrt(0.0883024619 * r + 0.2817188376 * g + 0.6299787005 * b);
    return { 0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s,
             1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s,
             0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s };
}

void fromOklab(const Lab &lab, double &r, double &g, double &b)
{
    const double l_ = lab.L + 0.3963377774 * lab.a + 0.2158037573 * lab.b;
    const double m_ = lab.L - 0.1055613458 * lab.a - 0.0638541728 * lab.b;
    const double s_ = lab.L - 0.0894841775 * lab.a - 1.2914855480 * lab.b;
    const double l = l_ * l_ * l_;
    const double m = m_ * m_ * m_;
    const double s = s_ * s_ * s_;
    r = 4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s;
    g = -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s;
    b = -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s;
}

Lab oklabOf(const QColor &color)
{
    const QColor rgb = color.toRgb();
    return toOklab(toLinear(rgb.redF()), toLinear(rgb.greenF()), toLinear(rgb.blueF()));
}

bool inGamut(double r, double g, double b)
{
    constexpr double e = 1e-4;
    return r >= -e && g >= -e && b >= -e && r <= 1 + e && g <= 1 + e && b <= 1 + e;
}

// A color of OKLab in sRGB: its chroma lowered until it fits (lightness kept)
QColor colorOf(Lab lab, double alpha)
{
    double r = 0, g = 0, b = 0;
    for (int i = 0; i < 14; ++i)
    {
        fromOklab(lab, r, g, b);
        if (inGamut(r, g, b))
            break;
        lab.a *= 0.7;
        lab.b *= 0.7;
    }
    QColor color = QColor::fromRgbF(static_cast<float>(toGamma(r)), static_cast<float>(toGamma(g)),
                                    static_cast<float>(toGamma(b)));
    color.setAlphaF(static_cast<float>(alpha));
    return color;
}

bool isDesignGrey(const QColor &rgb)
{
    const int high = std::max({ rgb.red(), rgb.green(), rgb.blue() });
    const int low = std::min({ rgb.red(), rgb.green(), rgb.blue() });
    return high - low <= greySpread;
}

// #rrggbb, or #rrggbbaa as CSS writes it (Qt's own puts the alpha first)
QString hex(const QColor &color)
{
    return color.alpha() < 255 ? color.name() + QStringLiteral("%1").arg(color.alpha(), 2, 16, QLatin1Char('0'))
                               : color.name();
}

// A color of CSS: #rgb, #rrggbb, #rrggbbaa (CSS puts the alpha last), rgb(),
// rgba(), hsl(), hsla(), or a name QColor knows
QColor parseColor(QString value)
{
    value = value.trimmed();
    if (value.startsWith(QLatin1Char('#')))
    {
        const QString digits = value.mid(1);
        static const QRegularExpression hexDigits(QStringLiteral("^[0-9A-Fa-f]+$"));
        if (!hexDigits.match(digits).hasMatch())
            return {};
        if (digits.size() == 3 || digits.size() == 6)
            return QColor::fromString(value);
        if (digits.size() == 8)
        {
            QColor color = QColor::fromString(QLatin1Char('#') + digits.left(6));
            color.setAlpha(digits.mid(6).toInt(nullptr, 16));
            return color;
        }
        return {};
    }
    static const QRegularExpression function(
        QStringLiteral("^(rgba?|hsla?)\\s*\\(([^)]*)\\)$"), QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch match = function.match(value);
    if (match.hasMatch())
    {
        const QString name = match.captured(1).toLower();
        QStringList parts = match.captured(2).split(QRegularExpression(QStringLiteral("[,\\s/]+")),
                                                    Qt::SkipEmptyParts);
        if (parts.size() < 3 || parts.size() > 4)
            return {};
        const auto number = [](const QString &part, double scale, bool *ok) {
            QString text = part.trimmed();
            const bool percent = text.endsWith(QLatin1Char('%'));
            if (percent)
                text.chop(1);
            else if (text.endsWith(QLatin1String("deg")))
                text.chop(3);
            const double v = text.toDouble(ok);
            // ("nan" and "inf" are numbers to the reader, and no part of a
            // color)
            if (!std::isfinite(v))
            {
                *ok = false;
                return 0.0;
            }
            return percent ? v / 100.0 : v / scale;
        };
        bool ok1 = false, ok2 = false, ok3 = false, ok4 = true;
        double alpha = 1.0;
        if (parts.size() == 4)
            alpha = number(parts[3], 1.0, &ok4);
        QColor color;
        if (name.startsWith(QLatin1String("rgb")))
            color = QColor::fromRgbF(static_cast<float>(std::clamp(number(parts[0], 255.0, &ok1), 0.0, 1.0)),
                                     static_cast<float>(std::clamp(number(parts[1], 255.0, &ok2), 0.0, 1.0)),
                                     static_cast<float>(std::clamp(number(parts[2], 255.0, &ok3), 0.0, 1.0)));
        else
        {
            double h = parts[0].trimmed().remove(QLatin1String("deg")).toDouble(&ok1);
            if (!std::isfinite(h))
            {
                ok1 = false;
                h = 0.0;
            }
            h = std::fmod(std::fmod(h, 360.0) + 360.0, 360.0) / 360.0;
            color = QColor::fromHslF(static_cast<float>(h),
                                     static_cast<float>(std::clamp(number(parts[1], 100.0, &ok2), 0.0, 1.0)),
                                     static_cast<float>(std::clamp(number(parts[2], 100.0, &ok3), 0.0, 1.0)));
        }
        if (!(ok1 && ok2 && ok3 && ok4))
            return {};
        color.setAlphaF(static_cast<float>(std::clamp(alpha, 0.0, 1.0)));
        return color;
    }
    return QColor::isValidColorName(value) ? QColor::fromString(value) : QColor();
}

const RedesignPalette::Role *roleNamed(const QString &name)
{
    for (const RedesignPalette::Role &role : RedesignPalette::roles())
        if (name == QLatin1String(role.name))
            return &role;
    return nullptr;
}
}

namespace RedesignPalette
{
QString originalChoice() { return QStringLiteral("original"); }
QString slateChoice() { return QStringLiteral("slate"); }
QString customChoice() { return QStringLiteral("custom"); }

bool isValidChoice(const QString &choice)
{
    return choice == originalChoice() || choice == slateChoice() || choice == customChoice();
}

const QList<Role> &roles()
{
    // The design's tokens (VLCStyle.redesign) and their light values (Figma
    // "Player - Light", VLCStyle.redesign._lightColors): in light, the muted
    // text is the text's grey
    static const QList<Role> list = {
        { "background",     0xFF0E0E0E, 0xFFC2C2C1 },
        { "surface",        0xFF191919, 0xFFABABAA },
        { "surface-hover",  0xFF222222, 0xFF9C9C9B },
        { "field",          0xFF090909, 0xFFDEDEDE },
        { "border",         0xFF373737, 0xFF8E8E8D },
        { "text",           0xFFEAEAEA, 0xFF2E2E2E },
        { "text-secondary", 0xFF969696, 0xFF4D4D4D },
        { "text-muted",     0xFF8F8F8F, 0 },
        { "text-disabled",  0xFF404040, 0xFF929291 },
    };
    return list;
}

Tint slateTint()
{
    return { slateHue, slateStrength };
}

Tint tintFrom(const QColor &color)
{
    if (!color.isValid())
        return {};
    const Lab lab = oklabOf(color);
    const double strength = std::min(std::hypot(lab.a, lab.b) * colorScale, maxStrength);
    if (strength < minStrength)
        return {};
    double hue = qRadiansToDegrees(std::atan2(lab.b, lab.a));
    if (hue < 0)
        hue += 360;
    return { hue, strength };
}

QColor slateAccent()
{
    return QColor(0x63, 0x66, 0xF1);
}

QColor apply(const QColor &color, const Tint &tint)
{
    if (tint.isNeutral() || !color.isValid())
        return color;
    const QColor rgb = color.toRgb();
    if (!isDesignGrey(rgb))
        return color;
    const double lightness = std::clamp(oklabOf(rgb).L, 0.0, 1.0);
    // most at mid lightness, none at black and at white
    const double chroma = tint.strength * std::pow(std::sin(M_PI * lightness), 0.6);
    const double hue = qDegreesToRadians(tint.hue);
    return colorOf({ lightness, chroma * std::cos(hue), chroma * std::sin(hue) }, rgb.alphaF());
}

QColor apply(const QColor &color, const Scheme &scheme)
{
    if (!color.isValid())
        return color;
    const QColor rgb = color.toRgb();
    const QRgb opaque = rgb.rgb() | 0xFF000000;
    // a color of the design the theme names
    const auto named = scheme.colors.constFind(opaque);
    if (named != scheme.colors.constEnd())
    {
        QColor result = named->toRgb();
        result.setAlphaF(rgb.alphaF() * result.alphaF());
        return result;
    }
    if (scheme.roles.isEmpty() || !isDesignGrey(rgb) || opaque == 0xFF000000 || opaque == 0xFFFFFFFF)
        return color;
    const auto role = scheme.roles.constFind(opaque);
    if (role != scheme.roles.constEnd())
    {
        QColor result = role->toRgb();
        result.setAlphaF(rgb.alphaF() * result.alphaF());
        return result;
    }

    // between the roles given, by the design's lightness: the two around it,
    // mixed in OKLab; beyond the last ones, their color, lighter or darker
    // by as much as the design's grey is (and fading to grey toward black
    // or white)
    struct Anchor { double design; Lab color; };
    QList<Anchor> anchors;
    anchors.reserve(scheme.roles.size());
    for (auto it = scheme.roles.constBegin(); it != scheme.roles.constEnd(); ++it)
        anchors.append({ oklabOf(QColor::fromRgb(it.key())).L, oklabOf(it.value()) });
    std::sort(anchors.begin(), anchors.end(), [](const Anchor &x, const Anchor &y) { return x.design < y.design; });
    const double L = oklabOf(rgb).L;
    Lab result;
    if (L <= anchors.first().design)
    {
        const Anchor &a = anchors.first();
        const double k = a.design > 0 ? std::clamp(L / a.design, 0.0, 1.0) : 0.0;
        result = { std::max(0.0, a.color.L - (a.design - L)), a.color.a * k, a.color.b * k };
    }
    else if (L >= anchors.last().design)
    {
        const Anchor &a = anchors.last();
        const double k = a.design < 1 ? std::clamp((1 - L) / (1 - a.design), 0.0, 1.0) : 0.0;
        result = { std::min(1.0, a.color.L + (L - a.design)), a.color.a * k, a.color.b * k };
    }
    else
    {
        int i = 0;
        while (i + 1 < anchors.size() && anchors[i + 1].design < L)
            ++i;
        const Anchor &lo = anchors[i];
        const Anchor &hi = anchors[i + 1];
        const double t = hi.design > lo.design ? (L - lo.design) / (hi.design - lo.design) : 0.0;
        result = { lo.color.L + (hi.color.L - lo.color.L) * t, lo.color.a + (hi.color.a - lo.color.a) * t,
                   lo.color.b + (hi.color.b - lo.color.b) * t };
    }
    return colorOf(result, rgb.alphaF());
}

const QStringList &elementProperties()
{
    static const QStringList names = {
        QStringLiteral("color"), QStringLiteral("opacity"), QStringLiteral("scale"), QStringLiteral("rotation"),
        QStringLiteral("visible"), QStringLiteral("radius"), QStringLiteral("topLeftRadius"),
        QStringLiteral("topRightRadius"), QStringLiteral("bottomLeftRadius"), QStringLiteral("bottomRightRadius"),
        QStringLiteral("border.width"), QStringLiteral("border.color"),
        QStringLiteral("font.pixelSize"), QStringLiteral("font.family"), QStringLiteral("font.bold"),
        QStringLiteral("font.italic"), QStringLiteral("font.underline"), QStringLiteral("font.weight"),
        QStringLiteral("font.letterSpacing"), QStringLiteral("font.wordSpacing"), QStringLiteral("lineHeight"),
        QStringLiteral("width"), QStringLiteral("height"), QStringLiteral("implicitWidth"),
        QStringLiteral("implicitHeight"), QStringLiteral("x"), QStringLiteral("y"), QStringLiteral("z"),
        QStringLiteral("spacing"), QStringLiteral("rowSpacing"), QStringLiteral("columnSpacing"),
        QStringLiteral("padding"), QStringLiteral("topPadding"), QStringLiteral("bottomPadding"),
        QStringLiteral("leftPadding"), QStringLiteral("rightPadding"), QStringLiteral("horizontalPadding"),
        QStringLiteral("verticalPadding"), QStringLiteral("topMargin"), QStringLiteral("bottomMargin"),
        QStringLiteral("leftMargin"), QStringLiteral("rightMargin"), QStringLiteral("topInset"),
        QStringLiteral("bottomInset"), QStringLiteral("leftInset"), QStringLiteral("rightInset"),
        QStringLiteral("clip"), QStringLiteral("smooth"), QStringLiteral("antialiasing"), QStringLiteral("source"),
        // (colors of VLC's own elements and of Qt's, by their names)
        QStringLiteral("backgroundColor"), QStringLiteral("borderColor"), QStringLiteral("textColor"),
        QStringLiteral("iconColor"), QStringLiteral("hoverColor"), QStringLiteral("selectionColor"),
        QStringLiteral("selectedTextColor"), QStringLiteral("placeholderTextColor"), QStringLiteral("styleColor"),
        QStringLiteral("icon.color"), QStringLiteral("icon.width"), QStringLiteral("icon.height"),
        QStringLiteral("font.strikeout"), QStringLiteral("font.capitalization"),
        QStringLiteral("horizontalAlignment"), QStringLiteral("verticalAlignment"), QStringLiteral("elide"),
        QStringLiteral("wrapMode"),
        QStringLiteral("anchors.margins"), QStringLiteral("anchors.topMargin"), QStringLiteral("anchors.bottomMargin"),
        QStringLiteral("anchors.leftMargin"), QStringLiteral("anchors.rightMargin"),
    };
    return names;
}

bool isElementProperty(const QString &name)
{
    static const QSet<QString> allowed(elementProperties().constBegin(), elementProperties().constEnd());
    // (any color of an element: a name of its own that ends in Color; the
    // styler sets it only where what it holds is a color)
    static const QRegularExpression color(QStringLiteral("^[A-Za-z_][A-Za-z0-9_]{0,60}Color$"));
    return allowed.contains(name) || color.match(name).hasMatch();
}

QString normalizedSelector(const QString &selector)
{
    static const QRegularExpression inside(QStringLiteral("\\s*>\\s*"));
    QString out = selector.simplified();
    out.replace(inside, QStringLiteral(" > "));
    return out;
}

bool safeIconValue(const QString &value)
{
    const QString v = value.trimmed();
    if (v.size() > maxIconValueLength)
        return false;
    // (one of VLC's icons: its name, and its state when not the plain one)
    static const QRegularExpression icon(QStringLiteral(
        "^icon\\(\\s*([A-Za-z0-9][A-Za-z0-9-]{0,63})(?:/([A-Za-z0-9][A-Za-z0-9-]{0,63}))?\\s*\\)$"));
    const QRegularExpressionMatch named = icon.match(v);
    if (named.hasMatch())
        return QFile::exists(QStringLiteral(":/redesign/icons/%1/%2.svg")
                                 .arg(named.captured(1),
                                      named.captured(2).isEmpty() ? QStringLiteral("default") : named.captured(2)));
    static const QRegularExpression data(QStringLiteral(
        "^(?:url\\(\\s*)?[\"']?data:image/png;base64,([A-Za-z0-9+/=]+)[\"']?(?:\\s*\\))?$"));
    const QRegularExpressionMatch match = data.match(v);
    if (!match.hasMatch())
        return false;
    const auto decoded = QByteArray::fromBase64Encoding(match.captured(1).toLatin1(),
                                                        QByteArray::AbortOnBase64DecodingErrors);
    if (decoded.decodingStatus != QByteArray::Base64DecodingStatus::Ok)
        return false;
    // a PNG, by its signature and its first chunk (IHDR: the width and the
    // height, read before anything decodes the picture)
    const QByteArray &png = decoded.decoded;
    static const char signature[] = { char(0x89), 'P', 'N', 'G', char(0x0D), char(0x0A), char(0x1A), char(0x0A) };
    if (png.size() < 33 || !png.startsWith(QByteArray::fromRawData(signature, 8))
        || png.mid(12, 4) != QByteArray("IHDR"))
        return false;
    const auto number = [&png](qsizetype at) {
        return (quint32(quint8(png.at(at))) << 24) | (quint32(quint8(png.at(at + 1))) << 16)
               | (quint32(quint8(png.at(at + 2))) << 8) | quint32(quint8(png.at(at + 3)));
    };
    const quint32 width = number(16);
    const quint32 height = number(20);
    if (number(8) != 13 || width < 1 || height < 1 || width > 512 || height > 512)
        return false;
    // (8 bits a sample at most: 16 would double what the decoder holds)
    if (quint8(png.at(24)) > 8)
        return false;
    // Then every chunk, by its length: the header, the palette and its
    // transparency, the pixels, the end, and the few small ones of a fixed
    // size that programs add (the density, the gamma...). Nothing else: the
    // others are texts, profiles and private data (some compressed: a few
    // bytes that unfold into megabytes in the decoder), none of which an
    // icon needs. The pixels unfold to the size the header gives, never more.
    struct Small
    {
        const char *type;
        quint32 most;
    };
    static const Small small[] = { { "pHYs", 9 }, { "gAMA", 4 }, { "sRGB", 1 }, { "cHRM", 32 },
                                   { "bKGD", 6 }, { "sBIT", 4 }, { "tIME", 7 } };
    bool pixels = false;
    bool ended = false;
    qsizetype at = 8;
    while (at + 12 <= png.size())
    {
        const quint32 length = number(at);
        if (length > quint32(png.size() - at - 12))
            return false;
        const QByteArray type = png.mid(at + 4, 4);
        if (type == "IHDR")
        {
            if (at != 8)
                return false;
        }
        else if (type == "IDAT")
            pixels = true;
        else if (type == "IEND")
        {
            // (it holds nothing)
            if (length != 0)
                return false;
            ended = true;
            at += 12;
            break;
        }
        else if (type == "PLTE")
        {
            // (256 colors of 3 bytes at most)
            if (length > 768 || length % 3 != 0)
                return false;
        }
        else if (type == "tRNS")
        {
            if (length > 256)
                return false;
        }
        else
        {
            bool known = false;
            for (const Small &one : small)
                known = known || (type == one.type && length <= one.most);
            if (!known)
                return false;
        }
        at += 12 + qsizetype(length);
    }
    // (nothing after the end: what follows it is not the picture's)
    return pixels && ended && at == png.size();
}

namespace
{

// The declarations of a block: cut at each ';' outside parentheses and
// quotes (url(data:image/png;base64,...) holds one). What a line opens and
// does not close (a font named Bob's Hand) ends with that line: its ';' cut
// after all, so one bad line never takes the next ones. One pass over the
// text, however it is written.
QStringList declarationsOf(const QString &body)
{
    QStringList parts;
    qsizetype start = 0;
    int depth = 0;
    QChar quote;
    // the first ';' passed over inside what this line opened
    qsizetype skipped = -1;
    const qsizetype n = body.size();
    for (qsizetype i = 0; i <= n; ++i)
    {
        if (i == n || body.at(i) == QLatin1Char('\n'))
        {
            if ((depth > 0 || !quote.isNull()) && skipped >= 0)
            {
                // never closed: every ';' from there to the line's end cuts
                // (never from before the last cut)
                for (qsizetype k = std::max(skipped, start); k < i; ++k)
                    if (body.at(k) == QLatin1Char(';'))
                    {
                        parts.append(body.mid(start, k - start));
                        start = k + 1;
                    }
            }
            depth = 0;
            quote = QChar();
            skipped = -1;
            continue;
        }
        const QChar ch = body.at(i);
        if (!quote.isNull())
        {
            if (ch == quote)
            {
                quote = QChar();
                // (closed: the ';' it held was its own, not a cut)
                if (depth == 0)
                    skipped = -1;
            }
            else if (ch == QLatin1Char(';') && skipped < 0)
                skipped = i;
        }
        else if (ch == QLatin1Char('"') || ch == QLatin1Char('\''))
            quote = ch;
        else if (ch == QLatin1Char('('))
            ++depth;
        else if (ch == QLatin1Char(')'))
        {
            depth = std::max(0, depth - 1);
            if (depth == 0)
                skipped = -1;
        }
        else if (ch == QLatin1Char(';'))
        {
            if (depth == 0)
            {
                parts.append(body.mid(start, i - start));
                start = i + 1;
            }
            else if (skipped < 0)
                skipped = i;
        }
    }
    parts.append(body.mid(start));
    return parts;
}

// Where a declaration that starts at `from` ends in a block: its ';' (not
// one inside parentheses or quotes, unless its line never closes them), or
// `limit`
qsizetype declarationEnd(const QString &text, qsizetype from, qsizetype limit)
{
    int depth = 0;
    QChar quote;
    qsizetype skipped = -1;
    for (qsizetype i = from; i <= limit; ++i)
    {
        if (i == limit || text.at(i) == QLatin1Char('\n'))
        {
            if ((depth > 0 || !quote.isNull()) && skipped >= 0)
                return skipped;
            depth = 0;
            quote = QChar();
            skipped = -1;
            continue;
        }
        const QChar ch = text.at(i);
        if (!quote.isNull())
        {
            if (ch == quote)
            {
                quote = QChar();
                // (closed: the ';' it held was its own, not a cut)
                if (depth == 0)
                    skipped = -1;
            }
            else if (ch == QLatin1Char(';') && skipped < 0)
                skipped = i;
        }
        else if (ch == QLatin1Char('"') || ch == QLatin1Char('\''))
            quote = ch;
        else if (ch == QLatin1Char('('))
            ++depth;
        else if (ch == QLatin1Char(')'))
        {
            depth = std::max(0, depth - 1);
            if (depth == 0)
                skipped = -1;
        }
        else if (ch == QLatin1Char(';'))
        {
            if (depth == 0)
                return i;
            if (skipped < 0)
                skipped = i;
        }
    }
    return limit;
}

} // namespace

Theme parse(const QString &text, QList<Issue> *issues)
{
    Theme theme;
    // (what is wrong, told up to a count: a text of nothing but mistakes)
    int told = 0;
    const auto issue = [issues, &told](int line, Issue::Kind kind, const QString &what) {
        if (!issues)
            return;
        if (told < maxIssues)
            issues->append({ line, kind, what });
        else if (told == maxIssues)
            issues->append({ line, Issue::TooLarge, QStringLiteral("...") });
        ++told;
    };
    // (a text over the limit: not read at all)
    if (text.size() > maxThemeLength)
    {
        issue(1, Issue::TooLarge, QString::number(text.size()));
        return theme;
    }

    // Comments out (their line breaks kept: the lines stay where they are)
    QString source = text;
    for (qsizetype start = source.indexOf(QLatin1String("/*")); start >= 0;
         start = source.indexOf(QLatin1String("/*"), start))
    {
        qsizetype end = source.indexOf(QLatin1String("*/"), start + 2);
        end = end < 0 ? source.size() : end + 2;
        for (qsizetype k = start; k < end; ++k)
            if (source[k] != QLatin1Char('\n'))
                source[k] = QLatin1Char(' ');
        start = end;
    }

    // the line of a position (from 1): where each line starts, found once
    QList<qsizetype> lineStarts { 0 };
    for (qsizetype k = 0; k < source.size(); ++k)
        if (source.at(k) == QLatin1Char('\n'))
            lineStarts.append(k + 1);
    const auto lineAt = [&lineStarts](qsizetype position) {
        return int(std::upper_bound(lineStarts.cbegin(), lineStarts.cend(), position) - lineStarts.cbegin());
    };
    // where the text of a part starts (after its blank lines and spaces)
    const auto firstVisible = [](const QString &part) {
        qsizetype k = 0;
        while (k < part.size() && part.at(k).isSpace())
            ++k;
        return k;
    };

    // The blocks: a selector, then its declarations; an @media gives the
    // scheme of the blocks inside it
    QList<QString> media;
    qsizetype i = 0;
    const qsizetype n = source.size();
    int blocks = 0;
    while (i < n)
    {
        // (read letter by letter: a search by a pattern checks the text to
        // its end each time, a minute for a text of nothing but braces)
        qsizetype brace = i;
        while (brace < n && source.at(brace) != QLatin1Char('{') && source.at(brace) != QLatin1Char('}'))
            ++brace;
        if (brace == n)
            brace = -1;
        if (brace >= 0 && ++blocks > maxBlocks)
        {
            issue(lineAt(brace), Issue::TooLarge, QString::number(maxBlocks));
            break;
        }
        if (brace < 0)
        {
            const QString rest = source.mid(i);
            if (!rest.trimmed().isEmpty())
                issue(lineAt(i + firstVisible(rest)), Issue::Syntax, rest.trimmed().left(40));
            break;
        }
        if (source[brace] == QLatin1Char('}'))
        {
            // the end of an @media
            if (!media.isEmpty())
                media.removeLast();
            else
                issue(lineAt(brace), Issue::Syntax, QStringLiteral("}"));
            i = brace + 1;
            continue;
        }

        const QString head = source.mid(i, brace - i);
        const QString selector = normalizedSelector(head);
        const QString lower = selector.toLower();
        if (lower.startsWith(QLatin1String("@media")))
        {
            media.append(lower.contains(QLatin1String("light")) ? QStringLiteral("light")
                         : lower.contains(QLatin1String("dark")) ? QStringLiteral("dark") : QString());
            i = brace + 1;
            continue;
        }
        // the scheme of the block: "dark", "light", "" (both); an unknown
        // selector's block is left out
        QString scheme;
        bool known = true;
        bool element = false;
        // steps (a type or a #name, with :nth(n) or :index(n), and the
        // states it must be in: :hover...) one inside another (a space) or
        // directly inside (" > ")
        static const QString step = QStringLiteral(
            "#?[A-Za-z_][A-Za-z0-9_]*(?::(?:nth|index)\\(\\d{1,6}\\)|:(?:hover|pressed|focus|checked|selected|disabled))*");
        static const QRegularExpression elementSelector(QStringLiteral("^%1(?:(?: > | )%1)*$").arg(step));
        if (lower == QLatin1String(":root") || lower == QLatin1String("html"))
            scheme = media.isEmpty() ? QString() : media.last();
        else if (lower == QLatin1String(":root.dark") || lower == QLatin1String(".dark"))
            scheme = QStringLiteral("dark");
        else if (lower == QLatin1String(":root.light") || lower == QLatin1String(".light"))
            scheme = QStringLiteral("light");
        else if (selector.size() <= 1024 && elementSelector.match(selector).hasMatch())
        {
            // an element's rule: its properties as they are written
            element = true;
            scheme = media.isEmpty() ? QString() : media.last();
            // (the limits of a shared file: the rule is left out over them)
            QString steps = selector;
            if (steps.replace(QStringLiteral(" > "), QStringLiteral(" ")).count(QLatin1Char(' ')) + 1 > maxSelectorSteps
                || theme.darkElements.size() >= maxElementRules || theme.lightElements.size() >= maxElementRules)
            {
                known = false;
                issue(lineAt(i + firstVisible(head)), Issue::TooLarge, selector.left(40));
            }
        }
        else
        {
            known = false;
            issue(lineAt(i + firstVisible(head)), Issue::Syntax, selector.left(40));
        }
        ElementRule rule;
        rule.selector = selector;
        rule.scoped = !media.isEmpty();

        const qsizetype open = brace + 1;
        const qsizetype close = source.indexOf(QLatin1Char('}'), open);
        const qsizetype end = close < 0 ? n : close;
        qsizetype at = open;
        for (const QString &declaration : declarationsOf(source.mid(open, end - open)))
        {
            const qsizetype here = at;
            at += declaration.size() + 1;
            if (!known || declaration.trimmed().isEmpty())
                continue;
            const int line = lineAt(here + firstVisible(declaration));
            const qsizetype colon = declaration.indexOf(QLatin1Char(':'));
            if (colon < 0)
            {
                issue(line, Issue::Syntax, declaration.trimmed().left(40));
                continue;
            }
            if (element)
            {
                static const QRegularExpression propertyName(QStringLiteral("^[A-Za-z_][A-Za-z0-9_.]*$"));
                const QString name = declaration.left(colon).trimmed();
                const QString given = declaration.mid(colon + 1).trimmed();
                if (!propertyName.match(name).hasMatch() || given.isEmpty() || name.size() > 64)
                    issue(line, Issue::Syntax, declaration.trimmed().left(40));
                // (only what a look is made of: see elementProperties)
                else if (!isElementProperty(name))
                    issue(line, Issue::NotSafe, name);
                else if (rule.properties.size() >= maxRuleProperties)
                    issue(line, Issue::TooLarge, name);
                // (an icon's picture: one of VLC's or a small PNG in the
                // theme; any other value: short, a number, a color, a name)
                else if (name == QLatin1String("source") ? !safeIconValue(given) : given.size() > 256)
                    issue(line, Issue::NotSafe, declaration.trimmed().left(40));
                else
                    rule.properties.append({ name, given });
                continue;
            }
            const QString property = declaration.left(colon).trimmed().toLower();
            const QString value = declaration.mid(colon + 1).trimmed();
            // (the side bar translucent: not a color)
            if (property == QLatin1String("--glass"))
            {
                const QString on = value.toLower();
                theme.glass = on == QLatin1String("on") || on == QLatin1String("true") || on == QLatin1String("1")
                              || on == QLatin1String("yes");
                continue;
            }
            if (!property.startsWith(QLatin1String("--")))
            {
                issue(line, Issue::UnknownProperty, property);
                continue;
            }
            const QString name = property.mid(2);
            // (the app has one icon: what is behind the logo is of no scheme)
            if (name.startsWith(QLatin1String("logo-")) && !scheme.isEmpty())
            {
                issue(line, Issue::UnknownProperty, property);
                continue;
            }
            if (name == QLatin1String("logo-shape"))
            {
                const QString shape = value.toLower();
                if (QStringList{ QStringLiteral("none"), QStringLiteral("circle"), QStringLiteral("rounded"),
                                 QStringLiteral("square") }.contains(shape))
                    theme.tile.shape = shape;
                else
                    issue(line, Issue::Syntax, value.left(40));
                continue;
            }
            if (name == QLatin1String("logo-size"))
            {
                bool number;
                const int size = (value.endsWith(QLatin1Char('%')) ? value.chopped(1) : value).toInt(&number);
                if (number && size >= minLogoSize && size <= maxLogoSize)
                    theme.tile.size = size;
                else
                    issue(line, Issue::Syntax, value.left(40));
                continue;
            }
            const bool isRadius = name == QLatin1String("logo-radius");
            const bool isAngle = name == QLatin1String("logo-gradient-angle");
            if (isRadius || isAngle || name == QLatin1String("logo-border-width"))
            {
                // (with its unit or without: 30%, 135deg)
                QString digits = value.toLower();
                if (digits.endsWith(isAngle ? QLatin1String("deg") : QLatin1String("%")))
                    digits.chop(isAngle ? 3 : 1);
                bool number;
                const int given = digits.trimmed().toInt(&number);
                const int most = isRadius ? maxLogoRadius : isAngle ? 359 : maxLogoBorder;
                if (!number || given < 0 || given > most)
                    issue(line, Issue::Syntax, value.left(40));
                else if (isRadius)
                    theme.tile.radius = given;
                else if (isAngle)
                    theme.tile.angle = given;
                else
                    theme.tile.borderWidth = given;
                continue;
            }
            // (taken back: one color again, the frame in the logo's color)
            if ((name == QLatin1String("logo-gradient") || name == QLatin1String("logo-border"))
                && value.compare(QLatin1String("none"), Qt::CaseInsensitive) == 0)
            {
                (name == QLatin1String("logo-gradient") ? theme.tile.gradient : theme.tile.border) = QColor();
                continue;
            }
            const QColor color = parseColor(value);
            if (!color.isValid())
            {
                issue(line, Issue::NotAColor, value.left(40));
                continue;
            }
            if (name == QLatin1String("logo-gradient"))
            {
                theme.tile.gradient = color;
                continue;
            }
            if (name == QLatin1String("logo-border"))
            {
                theme.tile.border = color;
                continue;
            }
            const bool dark = scheme.isEmpty() || scheme == QLatin1String("dark");
            const bool light = scheme.isEmpty() || scheme == QLatin1String("light");
            if (name == QLatin1String("accent"))
            {
                if (dark)
                    theme.dark.accent = color;
                if (light)
                    theme.light.accent = color;
                continue;
            }
            if (name == QLatin1String("logo-background"))
            {
                theme.tile.background = color;
                continue;
            }
            if (name == QLatin1String("logo"))
            {
                if (dark)
                    theme.dark.logo = color;
                if (light)
                    theme.light.logo = color;
                continue;
            }
            if (name.startsWith(QLatin1String("design-")))
            {
                const QColor design = name.size() == 13 ? parseColor(QLatin1Char('#') + name.mid(7)) : QColor();
                if (!design.isValid())
                {
                    issue(line, Issue::UnknownProperty, property);
                    continue;
                }
                const QRgb key = design.rgb() | 0xFF000000;
                if (dark)
                    theme.dark.colors.insert(key, color);
                if (light)
                    theme.light.colors.insert(key, color);
                continue;
            }
            const Role *role = roleNamed(name);
            if (!role)
            {
                issue(line, Issue::UnknownProperty, property);
                continue;
            }
            if (dark)
                theme.dark.roles.insert(role->dark, color);
            if (light && role->light)
                theme.light.roles.insert(role->light, color);
        }
        if (element && !rule.properties.isEmpty())
        {
            if (scheme.isEmpty() || scheme == QLatin1String("dark"))
                theme.darkElements.append(rule);
            if (scheme.isEmpty() || scheme == QLatin1String("light"))
                theme.lightElements.append(rule);
        }
        if (close < 0)
            issue(lineAt(n), Issue::Syntax, QStringLiteral("{"));
        i = close < 0 ? n : close + 1;
    }
    for (int k = 0; k < media.size(); ++k)
        issue(lineAt(n), Issue::Syntax, QStringLiteral("{"));
    return theme;
}

QString themeText(const Tint &tint, const QColor &accent)
{
    const auto block = [&tint](bool dark) {
        QString out;
        for (const Role &role : roles())
        {
            const QRgb grey = dark ? role.dark : role.light;
            if (!grey)
                continue;
            out += QStringLiteral("    --%1: %2;\n").arg(QLatin1String(role.name),
                                                           hex(apply(QColor::fromRgb(grey), tint)));
        }
        return out;
    };
    QString text = QStringLiteral(
        "/* A theme of VLC Media Player Redesign.\n"
        "   Each line gives a part of the interface a color: the backgrounds, the\n"
        "   lines and the texts; the shades between them follow by themselves.\n"
        "   Any single color of the design can be set too: --design-191919: #20232a;\n"
        "   Colors: #rgb, #rrggbb, #rrggbbaa, rgb(), hsl() or a name.\n"
        "   Any element can be changed too (Pick writes its rule), any of its\n"
        "   properties:   PlayButton { scale: 1.2; opacity: 90%; }\n"
        "                 Sidebar Text { font.pixelSize: 15px; }\n"
        "   One element alone: A > B (directly inside), :nth(2) (the second of its\n"
        "   type there, a list's rows not counted), :index(0) (a row of a list).\n"
        "   An icon: source: icon(play);\n"
        "   While it is in a state: PlayButton:hover { scale: 1.3; }  (:hover,\n"
        "   :pressed, :focus, :checked, :selected, :disabled)\n"
        "   --glass: on;  makes the side bar translucent where the system can.\n"
        "   A theme only sets numbers, colors, fonts and icons: it is safe to share.\n"
        "   What VLC asks (to delete a file, a password, an update) takes a theme's\n"
        "   colors and none of its rules.\n"
        "   Ctrl+Alt+Shift+T puts VLC's own look back if a theme hides something. */\n\n");
    text += QStringLiteral(":root {\n    --accent: %1;\n}\n\n").arg(hex(accent.isValid() ? accent : QColor(0xD3, 0x79, 0x18)));
    text += QStringLiteral("@media (prefers-color-scheme: dark) {\n  :root {\n") + block(true)
            + QStringLiteral("  }\n}\n\n");
    text += QStringLiteral("@media (prefers-color-scheme: light) {\n  :root {\n") + block(false)
            + QStringLiteral("  }\n}\n");
    return text;
}

QString withElementProperty(const QString &text, const QString &selector, const QString &property,
                            const QString &value)
{
    const QString wanted = normalizedSelector(selector);
    if (wanted.isEmpty() || property.trimmed().isEmpty())
        return text;
    const QString name = property.trimmed();
    const QString declaration = QStringLiteral("%1: %2;").arg(name, value.trimmed());

    // the text with its comments blanked (the same length: positions match)
    QString plain = text;
    for (qsizetype start = plain.indexOf(QLatin1String("/*")); start >= 0;
         start = plain.indexOf(QLatin1String("/*"), start))
    {
        qsizetype end = plain.indexOf(QLatin1String("*/"), start + 2);
        end = end < 0 ? plain.size() : end + 2;
        for (qsizetype k = start; k < end; ++k)
            if (plain[k] != QLatin1Char('\n'))
                plain[k] = QLatin1Char(' ');
        start = end;
    }

    // the element's blocks, outside any @media
    QList<QPair<qsizetype, qsizetype>> blocks;
    int depth = 0;
    qsizetype from = 0;
    for (qsizetype i = 0; i < plain.size(); ++i)
    {
        const QChar ch = plain.at(i);
        if (ch == QLatin1Char('}'))
        {
            depth = std::max(0, depth - 1);
            from = i + 1;
        }
        else if (ch == QLatin1Char('{'))
        {
            const QString head = normalizedSelector(plain.mid(from, i - from));
            from = i + 1;
            if (head.startsWith(QLatin1String("@media"), Qt::CaseInsensitive))
            {
                ++depth;
                continue;
            }
            const qsizetype close = plain.indexOf(QLatin1Char('}'), i);
            if (close < 0)
                break;
            if (depth == 0 && head == wanted)
                blocks.append({ i, close });
            i = close;
            from = close + 1;
        }
    }

    QString source = text;
    const bool remove = value.trimmed().isEmpty();
    if (blocks.isEmpty())
    {
        if (remove)
            return source;
        if (!source.isEmpty() && !source.endsWith(QLatin1Char('\n')))
            source += QLatin1Char('\n');
        source += QStringLiteral("\n%1 {\n    %2\n}\n").arg(wanted, declaration);
        return source;
    }

    const QRegularExpression named(QStringLiteral("%1\\s*:").arg(QRegularExpression::escape(name)));
    // (a declaration of its own: first in the block or after a ';', not the end
    // of a longer name, width in implicitWidth, nor words in another's value)
    const auto startsDeclaration = [](const QString& body, qsizetype at) {
        qsizetype k = at - 1;
        while (k >= 0 && body.at(k).isSpace())
            --k;
        return k < 0 || body.at(k) == QLatin1Char(';');
    };
    if (remove)
    {
        bool removedBlock = false;
        for (qsizetype b = blocks.size() - 1; b >= 0; --b)
        {
            const qsizetype bOpen = blocks.at(b).first;
            qsizetype bClose = blocks.at(b).second;
            const QString body = plain.mid(bOpen + 1, bClose - bOpen - 1);
            QList<qsizetype> matches;
            for (QRegularExpressionMatchIterator it = named.globalMatch(body); it.hasNext();)
            {
                const qsizetype at = it.next().capturedStart();
                if (!startsDeclaration(body, at))
                    continue;
                matches.append(at);
            }
            if (matches.isEmpty())
                continue;
            for (qsizetype m = matches.size() - 1; m >= 0; --m)
            {
                qsizetype start = bOpen + 1 + matches.at(m);
                qsizetype end = declarationEnd(plain, start, bClose);
                if (end < bClose)
                    ++end;
                else
                    while (end > start && plain.at(end - 1).isSpace())
                        --end;
                // its line with it (the spaces before it, the line break after it)
                while (start > bOpen + 1 && (plain.at(start - 1) == QLatin1Char(' ') || plain.at(start - 1) == QLatin1Char('\t')))
                    --start;
                if (end < source.size() && source.at(end) == QLatin1Char('\n'))
                    ++end;
                source.remove(start, end - start);
                plain.remove(start, end - start);
                bClose -= (end - start);
            }
            // the block left empty goes too
            if (bClose > bOpen && source.mid(bOpen + 1, bClose - bOpen - 1).trimmed().isEmpty())
            {
                qsizetype headStart = bOpen;
                while (headStart > 0 && source.at(headStart - 1) != QLatin1Char('}')
                       && source.at(headStart - 1) != QLatin1Char('/'))
                    --headStart;
                qsizetype tail = bClose + 1;
                if (tail < source.size() && source.at(tail) == QLatin1Char('\n'))
                    ++tail;
                source.remove(headStart, tail - headStart);
                plain.remove(headStart, tail - headStart);
                removedBlock = true;
            }
        }
        if (removedBlock)
            while (source.endsWith(QLatin1String("\n\n")))
                source.chop(1);
        return source;
    }

    const qsizetype blockOpen = blocks.last().first;
    const qsizetype blockClose = blocks.last().second;
    // the property where the block has it (its last time)
    const QString body = plain.mid(blockOpen + 1, blockClose - blockOpen - 1);
    qsizetype found = -1;
    for (QRegularExpressionMatchIterator it = named.globalMatch(body); it.hasNext();)
    {
        const qsizetype at = it.next().capturedStart();
        if (!startsDeclaration(body, at))
            continue;
        found = at;
    }
    if (found >= 0)
    {
        qsizetype start = blockOpen + 1 + found;
        qsizetype end = declarationEnd(plain, start, blockClose);
        if (end < blockClose)
            ++end;
        else
            while (end > start && plain.at(end - 1).isSpace())
                --end;
        source.replace(start, end - start, declaration);
        return source;
    }

    // added at the block's end, indented as its declarations
    static const QRegularExpression indentOf(QStringLiteral("\\n([ \\t]*)[A-Za-z_-]"));
    QString indent = QStringLiteral("    ");
    for (QRegularExpressionMatchIterator it = indentOf.globalMatch(body); it.hasNext();)
        indent = it.next().captured(1);
    qsizetype last = blockClose;
    while (last > blockOpen + 1 && plain.at(last - 1).isSpace())
        --last;
    const bool needsSemicolon = last > blockOpen + 1 && plain.at(last - 1) != QLatin1Char(';');
    QString insert = (needsSemicolon ? QStringLiteral(";") : QString()) + QLatin1Char('\n') + indent + declaration;
    if (last == blockClose)
        insert += QLatin1Char('\n');
    source.insert(last, insert);
    return source;
}

QString iconTile(const Theme &theme, const QColor &logo)
{
    const IconTile &tile = theme.tile;
    if (tile.background.alpha() == 0 || !tile.background.isValid() || tile.shape == QLatin1String("none"))
        return QString();
    const QChar shape = tile.shape.isEmpty() ? QLatin1Char('r') : tile.shape.at(0);
    const auto hex = [](const QColor &color) { return color.name(QColor::HexRgb).mid(1); };
    const auto digits = [](int value, int width) {
        return QStringLiteral("%1").arg(value, width, 10, QLatin1Char('0'));
    };
    QString text = hex(tile.background) + QLatin1Char('-') + shape + digits(tile.size, 2);
    if (shape == QLatin1Char('r') && tile.radius != defaultLogoRadius)
        text += QStringLiteral("-q") + digits(tile.radius, 2);
    if (tile.gradient.isValid() && tile.gradient.alpha() != 0 && tile.gradient.rgb() != tile.background.rgb())
        text += QStringLiteral("-g") + hex(tile.gradient) + digits(tile.angle, 3);
    if (tile.borderWidth > 0)
    {
        const QColor border = tile.border.isValid() && tile.border.alpha() != 0 ? tile.border
                              : logo.isValid() ? logo : QColor(0xD3, 0x79, 0x18);
        text += QStringLiteral("-f") + hex(border) + digits(tile.borderWidth, 2);
    }
    return text;
}

bool readTile(const QString &tile, TileLook &look)
{
    // (\z: the very end, where $ would also take a line end before it)
    static const QRegularExpression form(QStringLiteral(
        "^([0-9a-f]{6})-([crs])([0-9]{2})(?:-q([0-9]{2}))?(?:-g([0-9a-f]{6})([0-9]{3}))?(?:-f([0-9a-f]{6})([0-9]{2}))?\\z"));
    const QRegularExpressionMatch match = form.match(tile);
    if (!match.hasMatch())
        return false;
    const auto color = [&match](int group) { return QColor(QLatin1Char('#') + match.captured(group)); };
    TileLook read;
    read.background = color(1);
    read.shape = match.captured(2).at(0);
    read.size = match.captured(3).toInt();
    if (read.size < minLogoSize || read.size > maxLogoSize)
        return false;
    if (!match.captured(4).isEmpty())
    {
        read.radius = match.captured(4).toInt();
        if (read.shape != QLatin1Char('r') || read.radius > maxLogoRadius)
            return false;
    }
    if (!match.captured(5).isEmpty())
    {
        read.gradient = color(5);
        read.angle = match.captured(6).toInt();
        if (read.angle > 359)
            return false;
    }
    if (!match.captured(7).isEmpty())
    {
        read.border = color(7);
        read.borderWidth = match.captured(8).toInt();
        if (read.borderWidth < 1 || read.borderWidth > maxLogoBorder)
            return false;
    }
    look = read;
    return true;
}

QImage tileImage(const QImage &logo, const QSize &whole, const TileLook &look)
{
    QImage image(whole, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    const QRectF outer(QPointF(0, 0), QSizeF(whole));
    const double side = whole.width();
    const double radius = side * (look.shape == QLatin1Char('c') ? .5
                                  : look.shape == QLatin1Char('r') ? look.radius / 100. : 0);
    // (a frame is a pixel at least: thinner, the small sizes lose it)
    const double frame = look.borderWidth ? qMax(1., side * look.borderWidth / 100.) : 0;
    if (frame > 0)
    {
        painter.setBrush(look.border);
        painter.drawRoundedRect(outer, radius, radius);
    }
    if (look.gradient.isValid())
    {
        // (as CSS draws linear-gradient: a line through the middle, as long
        // as the corners need)
        const double angle = qDegreesToRadians(double(look.angle));
        const QPointF way(std::sin(angle), -std::cos(angle));
        const double length = std::abs(way.x()) * whole.width() + std::abs(way.y()) * whole.height();
        QLinearGradient gradient(outer.center() - way * length / 2, outer.center() + way * length / 2);
        gradient.setColorAt(0, look.background);
        gradient.setColorAt(1, look.gradient);
        painter.setBrush(gradient);
    }
    else
        painter.setBrush(look.background);
    const double inner = qMax(0., radius - frame);
    painter.drawRoundedRect(outer.adjusted(frame, frame, -frame, -frame), inner, inner);
    if (!logo.isNull())
        painter.drawImage((whole.width() - logo.width()) / 2, (whole.height() - logo.height()) / 2, logo);
    painter.end();
    return image;
}

QByteArray tileSvg(const QByteArray &logoSvg, const QString &look)
{
    static const QRegularExpression hex(QStringLiteral("^[0-9a-f]{6}\\z"));
    TileLook tile;
    const bool tiled = look.size() > 7 && look.at(6) == QLatin1Char('-') && readTile(look.mid(7), tile);
    if (!hex.match(look.left(6)).hasMatch() || (look.size() != 6 && !tiled))
        return QByteArray();
    QByteArray logo = logoSvg;
    logo.replace("#D37918", QByteArray("#").append(look.left(6).toLatin1()));
    if (!tiled)
        return logo;
    // the logo's own drawing goes inside as it is: what is between its
    // <svg ...> and </svg>, in the units of its view box
    static const QRegularExpression box(QStringLiteral(
        "viewBox=\"\\s*([-0-9.]+)[\\s,]+([-0-9.]+)[\\s,]+([0-9.]+)[\\s,]+([0-9.]+)\\s*\""));
    const qsizetype open = logo.indexOf("<svg"), inside = open < 0 ? -1 : logo.indexOf('>', open);
    // (its last </svg>, looked for forwards: QByteArray::lastIndexOf of
    // Qt 6.4 reads outside a text that is shorter than what it looks for)
    qsizetype close = -1;
    for (qsizetype next = inside; next >= 0 && (next = logo.indexOf("</svg>", next + 1)) >= 0;)
        close = next;
    if (inside < 0 || close < inside)
        return QByteArray();
    const QString root = QString::fromUtf8(logo.mid(open, inside - open));
    const QRegularExpressionMatch view = box.match(root);
    const double wide = view.captured(3).toDouble(), high = view.captured(4).toDouble();
    if (!view.hasMatch() || wide <= 0 || high <= 0)
        return QByteArray();
    const auto n = [](double value) { return QByteArray::number(qRound(value * 1000) / 1000.); };
    const auto color = [](const QColor &c) { return c.name(QColor::HexRgb).toLatin1(); };
    const double percent = logoPercent(tile), margin = (100 - percent) / 2.;
    const double radius = tile.shape == QLatin1Char('c') ? 50 : tile.shape == QLatin1Char('r') ? tile.radius : 0;
    const double frame = tile.borderWidth;
    QByteArray svg = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"256\" height=\"256\""
                     " viewBox=\"0 0 100 100\">\n";
    if (tile.gradient.isValid())
    {
        // (the line of tileImage, in these units)
        const double angle = qDegreesToRadians(double(tile.angle));
        const double x = std::sin(angle), y = -std::cos(angle), half = (std::abs(x) + std::abs(y)) * 50;
        svg += "<defs><linearGradient id=\"background\" gradientUnits=\"userSpaceOnUse\" x1=\"" + n(50 - x * half)
               + "\" y1=\"" + n(50 - y * half) + "\" x2=\"" + n(50 + x * half) + "\" y2=\"" + n(50 + y * half)
               + "\"><stop offset=\"0\" stop-color=\"" + color(tile.background) + "\"/><stop offset=\"1\" stop-color=\""
               + color(tile.gradient) + "\"/></linearGradient></defs>\n";
    }
    if (frame > 0)
        svg += "<rect width=\"100\" height=\"100\" rx=\"" + n(radius) + "\" fill=\"" + color(tile.border) + "\"/>\n";
    svg += "<rect x=\"" + n(frame) + "\" y=\"" + n(frame) + "\" width=\"" + n(100 - 2 * frame) + "\" height=\""
           + n(100 - 2 * frame) + "\" rx=\"" + n(qMax(0., radius - frame)) + "\" fill=\""
           + (tile.gradient.isValid() ? QByteArray("url(#background)") : color(tile.background)) + "\"/>\n";
    const double kx = percent / wide, ky = percent / high;
    svg += "<g transform=\"translate(" + n(margin - view.captured(1).toDouble() * kx) + ' '
           + n(margin - view.captured(2).toDouble() * ky) + ") scale(" + n(kx) + ' ' + n(ky) + ")\""
           + (root.contains(QLatin1String("fill=\"none\"")) ? QByteArray(" fill=\"none\"") : QByteArray()) + '>'
           + logo.mid(inside + 1, close - inside - 1) + "</g>\n</svg>\n";
    return svg;
}

QString iconLook(const Theme &theme)
{
    // (one icon for both schemes: the dark one's logo, the design's own)
    QColor logo = theme.dark.logo.isValid() ? theme.dark.logo : theme.light.logo;
    const QColor design(0xD3, 0x79, 0x18);
    if (!logo.isValid())
        logo = design;
    const QString tile = iconTile(theme, logo);
    if (tile.isEmpty() && logo.rgb() == design.rgb())
        return QString();
    const QString color = logo.name(QColor::HexRgb).mid(1);
    return tile.isEmpty() ? color : color + QLatin1Char('-') + tile;
}

QString withProperty(const QString &text, const QString &property, const QString &value, const QString &scheme)
{
    const QString declaration = QStringLiteral("--%1: %2;").arg(property, value);

    // the text with its comments blanked (the same length: positions match),
    // so a property commented out is never the one changed
    QString plain = text;
    for (qsizetype start = plain.indexOf(QLatin1String("/*")); start >= 0;
         start = plain.indexOf(QLatin1String("/*"), start))
    {
        qsizetype end = plain.indexOf(QLatin1String("*/"), start + 2);
        end = end < 0 ? plain.size() : end + 2;
        for (qsizetype k = start; k < end; ++k)
            if (plain[k] != QLatin1Char('\n'))
                plain[k] = QLatin1Char(' ');
        start = end;
    }

    // where a block sets the property (its last time, counted from the
    // block's start): -1 when it does not
    const QRegularExpression name(QStringLiteral("--%1\\s*:").arg(QRegularExpression::escape(property)),
                                  QRegularExpression::CaseInsensitiveOption);
    const auto setIn = [&plain, &name](qsizetype open, qsizetype close) {
        const QString body = plain.mid(open + 1, close - open - 1);
        qsizetype found = -1;
        for (QRegularExpressionMatchIterator it = name.globalMatch(body); it.hasNext();)
        {
            const QRegularExpressionMatch m = it.next();
            // (a property's own name, not the end of a longer one: --text-muted
            // for --muted)
            const qsizetype at = m.capturedStart();
            if (at > 0 && (body.at(at - 1).isLetterOrNumber() || body.at(at - 1) == QLatin1Char('-')))
                continue;
            found = at;
        }
        return found;
    };

    // the blocks of the scheme: a :root at the top (both schemes), or one in
    // an @media of the scheme, or a :root.dark / :root.light; the last one
    // wins, as in parse()
    qsizetype blockOpen = -1;
    qsizetype blockClose = -1;
    QList<QString> media;
    qsizetype from = 0;
    for (qsizetype i = 0; i < plain.size(); ++i)
    {
        const QChar ch = plain.at(i);
        if (ch == QLatin1Char(';'))
            from = i + 1;
        else if (ch == QLatin1Char('}'))
        {
            if (!media.isEmpty())
                media.removeLast();
            from = i + 1;
        }
        else if (ch == QLatin1Char('{'))
        {
            const QString selector = plain.mid(from, i - from).simplified().toLower();
            from = i + 1;
            if (selector.startsWith(QLatin1String("@media")))
            {
                media.append(selector.contains(QLatin1String("light")) ? QStringLiteral("light")
                             : selector.contains(QLatin1String("dark")) ? QStringLiteral("dark") : QString());
                continue;
            }
            const qsizetype close = plain.indexOf(QLatin1Char('}'), i);
            if (close < 0)
                break;
            QString of;
            bool root = true;
            if (selector == QLatin1String(":root") || selector == QLatin1String("html"))
                of = media.isEmpty() ? QString() : media.last();
            else if (selector == QLatin1String(":root.dark") || selector == QLatin1String(".dark"))
                of = QStringLiteral("dark");
            else if (selector == QLatin1String(":root.light") || selector == QLatin1String(".light"))
                of = QStringLiteral("light");
            else
                root = false;
            if (root && of == scheme)
            {
                blockOpen = i;
                blockClose = close;
            }
            // A block of both schemes that sets the property hides the
            // scheme's blocks before it (the last one wins, parse()): an
            // edit made in one of them changed nothing that is read. They
            // are passed over, and the edit goes to a block of the scheme
            // after this one, a new one at the end when there is none (this
            // block stays as it is: the other scheme reads it too)
            else if (root && of.isEmpty() && setIn(i, close) >= 0)
                blockOpen = blockClose = -1;
            // (its declarations: no block inside)
            i = close;
            from = close + 1;
        }
    }

    QString source = text;
    if (blockOpen < 0)
    {
        // the block added at the end
        if (!source.isEmpty() && !source.endsWith(QLatin1Char('\n')))
            source += QLatin1Char('\n');
        if (scheme.isEmpty())
            source += QStringLiteral("\n:root {\n    %1\n}\n").arg(declaration);
        else
            source += QStringLiteral("\n@media (prefers-color-scheme: %1) {\n  :root {\n    %2\n  }\n}\n")
                          .arg(scheme, declaration);
        return source;
    }

    // the property where the block has it (its last time), else added at
    // the block's end
    const QString body = plain.mid(blockOpen + 1, blockClose - blockOpen - 1);
    const qsizetype found = setIn(blockOpen, blockClose);
    if (found >= 0)
    {
        const qsizetype start = blockOpen + 1 + found;
        qsizetype end = start;
        while (end < blockClose && plain.at(end) != QLatin1Char(';'))
            ++end;
        // (its ";" too; a last one without it ends before the "}" and its
        // blank space)
        if (end < blockClose)
            ++end;
        else
            while (end > start && plain.at(end - 1).isSpace())
                --end;
        source.replace(start, end - start, declaration);
        return source;
    }

    // indented as the block's declarations
    static const QRegularExpression indentOf(QStringLiteral("\\n([ \\t]*)--"));
    QString indent = QStringLiteral("    ");
    for (QRegularExpressionMatchIterator it = indentOf.globalMatch(body); it.hasNext();)
        indent = it.next().captured(1);
    // after the last thing in the block, with the ";" a last declaration
    // may have left out
    qsizetype last = blockClose;
    while (last > blockOpen + 1 && plain.at(last - 1).isSpace())
        --last;
    const bool needsSemicolon = last > blockOpen + 1 && plain.at(last - 1) != QLatin1Char(';');
    QString insert = (needsSemicolon ? QStringLiteral(";") : QString()) + QLatin1Char('\n') + indent + declaration;
    if (last == blockClose)
        insert += QLatin1Char('\n');
    source.insert(last, insert);
    return source;
}
}
