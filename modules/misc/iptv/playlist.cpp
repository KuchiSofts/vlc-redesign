/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
#include "playlist.hpp"

#include <QHash>
#include <QLocale>
#include <QRegularExpression>
#include <QSet>
#include <QTimeZone>
#include <QUrl>
#include <QUrlQuery>

#include <cmath>
#include <cstring>
#ifdef _WIN32
# include <windows.h>
#else
# include <iconv.h>
#endif

namespace iptv {

namespace {

// key="value" pairs of an #EXTINF line, and the title after the comma that
// ends them (a comma inside quotes belongs to a value)
struct ExtInf
{
    QHash<QString, QString> attrs;
    QString title;
};

ExtInf parseExtInf(QStringView line)
{
    ExtInf out;
    // skip "#EXTINF:" and the duration
    qsizetype i = line.indexOf(u':');
    if (i < 0)
        return out;
    ++i;
    const qsizetype n = line.size();
    while (i < n && (line[i].isDigit() || line[i] == u'-' || line[i] == u'.'))
        ++i;
    while (i < n)
    {
        while (i < n && line[i].isSpace())
            ++i;
        if (i >= n)
            break;
        if (line[i] == u',')
        {
            out.title = line.mid(i + 1).trimmed().toString();
            break;
        }
        // a key: up to '=' (or a bare word)
        const qsizetype keyStart = i;
        while (i < n && line[i] != u'=' && line[i] != u',' && !line[i].isSpace())
            ++i;
        const QString key = line.mid(keyStart, i - keyStart).toString().toLower();
        if (i < n && line[i] == u'=')
        {
            ++i;
            QString value;
            if (i < n && (line[i] == u'"' || line[i] == u'\''))
            {
                const QChar quote = line[i++];
                const qsizetype valueStart = i;
                while (i < n && line[i] != quote)
                    ++i;
                value = line.mid(valueStart, i - valueStart).toString();
                if (i < n)
                    ++i;
            }
            else
            {
                const qsizetype valueStart = i;
                while (i < n && line[i] != u',' && !line[i].isSpace())
                    ++i;
                value = line.mid(valueStart, i - valueStart).toString();
            }
            if (!key.isEmpty())
                out.attrs.insert(key, value.trimmed());
        }
    }
    return out;
}

QString resolve(const QString& address, const QString& base)
{
    if (base.isEmpty() || address.isEmpty())
        return address;
    const QUrl url(address);
    if (!url.isRelative())
        return address;
    return QUrl(base).resolved(url).toString();
}

// Some providers write "catchup-type" for "catchup": kept under the one name
void nameCatchup(QHash<QString, QString>& attrs)
{
    const QString type = attrs.take("catchup-type");
    if (!type.isEmpty() && attrs.value("catchup").isEmpty())
        attrs.insert("catchup", type);
}

CatchupMode modeOf(const QString& type)
{
    const QString t = type.toLower();
    if (t == "default" || t == "append")
        return CatchupMode::Append;
    if (t == "shift")
        return CatchupMode::Append;
    if (t == "flussonic" || t == "flussonic-hls" || t == "flussonic-ts" || t == "fs")
        return CatchupMode::Flussonic;
    if (t == "xc")
        return CatchupMode::Xtream;
    return CatchupMode::None;
}

// A Flussonic stream: its last path element is "<name>.m3u8" (mono, index,
// video, tracks-v1a1...) or "mpegts"
bool looksFlussonic(const QString& url)
{
    const QString path = QUrl(url).path();
    const QString last = path.section(u'/', -1);
    if (last == QLatin1String("mpegts"))
        return true;
    if (!last.endsWith(QLatin1String(".m3u8")))
        return false;
    const QString name = last.chopped(5);
    return name == QLatin1String("mono") || name == QLatin1String("index") || name == QLatin1String("video")
           || (name.startsWith(QLatin1String("tracks-")) && name.size() > 7);
}

// "https://...", "rtsp://...": an address of its own, not the end of one
bool wholeAddress(const QString& source)
{
    static const QRegularExpression scheme(QStringLiteral("^[a-z][a-z0-9+.-]*://"),
                                           QRegularExpression::CaseInsensitiveOption);
    return scheme.match(source).hasMatch();
}

// The longest catchup-source kept: an address with its placeholders (one of
// megabytes took minutes to fill in)
const qsizetype kMaxTemplate = 4096;

QString fillTemplate(QString tpl, const QDateTime& start, int duration, const QDateTime& now)
{
    if (tpl.size() > kMaxTemplate)
        return QString();
    const QDateTime end = start.addSecs(duration);
    const QDateTime utc = start.toUTC();
    const auto num = [](qint64 v) { return QString::number(v); };
    // {duration:60} -> minutes, {offset:1} -> seconds ago; in one pass, each
    // looked for after the last (from the start each time, it was quadratic)
    for (const QLatin1String name : { QLatin1String("{duration:"), QLatin1String("{offset:") })
    {
        QString out;
        out.reserve(tpl.size());
        qsizetype pos = 0;
        for (;;)
        {
            const qsizetype at = tpl.indexOf(name, pos);
            const qsizetype close = at < 0 ? -1 : tpl.indexOf(u'}', at);
            if (close < 0)
            {
                out += QStringView(tpl).mid(pos);
                break;
            }
            const QStringView digits = QStringView(tpl).mid(at + name.size(), close - at - name.size());
            bool ok = false;
            const qint64 divisor = qMax<qint64>(1, digits.toLongLong(&ok));
            if (!ok)
            {
                // (not one: kept as it is, the next one looked for after it)
                out += QStringView(tpl).mid(pos, at + name.size() - pos);
                pos = at + name.size();
                continue;
            }
            const qint64 value = name == QLatin1String("{duration:") ? duration : start.secsTo(now);
            out += QStringView(tpl).mid(pos, at - pos);
            out += num(value / divisor);
            pos = close + 1;
        }
        tpl = out;
    }
    // (the ones with a '$' first: "{duration}" is also the end of "${duration}",
    // and replaced first it left the '$' in the address)
    const QList<QPair<QString, QString>> keys = {
        { "${start}", num(start.toSecsSinceEpoch()) },
        { "${end}", num(end.toSecsSinceEpoch()) },
        { "${now}", num(now.toSecsSinceEpoch()) },
        { "${timestamp}", num(now.toSecsSinceEpoch()) },
        { "${duration}", num(duration) },
        { "${offset}", num(start.secsTo(now)) },
        { "{utc}", num(start.toSecsSinceEpoch()) },
        { "{start}", num(start.toSecsSinceEpoch()) },
        { "{timestamp}", num(start.toSecsSinceEpoch()) },
        { "{utcend}", num(end.toSecsSinceEpoch()) },
        { "{end}", num(end.toSecsSinceEpoch()) },
        { "{lutc}", num(now.toSecsSinceEpoch()) },
        { "{now}", num(now.toSecsSinceEpoch()) },
        { "{duration}", num(duration) },
        { "{offset}", num(start.secsTo(now)) },
        { "{Y}", utc.toString("yyyy") }, { "{m}", utc.toString("MM") },
        { "{d}", utc.toString("dd") }, { "{H}", utc.toString("HH") },
        { "{M}", utc.toString("mm") }, { "{S}", utc.toString("ss") },
    };
    for (const auto& [key, value] : keys)
        tpl.replace(key, value);
    return tpl;
}

}

namespace {

// The Windows code page of the lists in this language that aren't in UTF-8
// (the pages of subtitle_providers.cpp)
unsigned codePageOf(const QLocale& language)
{
    static const QHash<QString, unsigned> pages = {
        { "he", 1255 }, { "yi", 1255 },
        { "ar", 1256 }, { "fa", 1256 }, { "ur", 1256 }, { "ckb", 1256 },
        { "ru", 1251 }, { "uk", 1251 }, { "bg", 1251 }, { "be", 1251 }, { "mk", 1251 },
        { "sr", 1251 }, { "kk", 1251 }, { "ky", 1251 }, { "tg", 1251 }, { "mn", 1251 },
        { "el", 1253 }, { "tr", 1254 }, { "az", 1254 },
        { "cs", 1250 }, { "sk", 1250 }, { "pl", 1250 }, { "hu", 1250 }, { "ro", 1250 },
        { "hr", 1250 }, { "sl", 1250 }, { "bs", 1250 }, { "sq", 1250 },
        { "lt", 1257 }, { "lv", 1257 }, { "et", 1257 }, { "vi", 1258 }, { "th", 874 },
        { "ja", 932 }, { "zh", 936 }, { "ko", 949 },
    };
    const QString locale = language.name();
    if (locale == QLatin1String("zh_TW") || locale == QLatin1String("zh_HK"))
        return 950;
    return pages.value(locale.section(u'_', 0, 0), 1252);
}

QString decodePage(const QByteArray& data, unsigned page)
{
#ifdef _WIN32
    const int length = MultiByteToWideChar(page, 0, data.constData(), int(data.size()), nullptr, 0);
    if (length > 0)
    {
        QString text(length, Qt::Uninitialized);
        MultiByteToWideChar(page, 0, data.constData(), int(data.size()), reinterpret_cast<wchar_t*>(text.data()), length);
        return text;
    }
#else
    const iconv_t cd = iconv_open("UTF-8", ("CP" + QByteArray::number(page)).constData());
    if (cd != iconv_t(-1))
    {
        QByteArray out(data.size() * 4 + 16, Qt::Uninitialized);
        char* src = const_cast<char*>(data.constData());
        char* dst = out.data();
        size_t srcLeft = size_t(data.size()), dstLeft = size_t(out.size());
        while (iconv(cd, &src, &srcLeft, &dst, &dstLeft) == size_t(-1) && srcLeft > 0 && dstLeft >= 3)
        {
            // (a byte the page does not have)
            ++src;
            --srcLeft;
            memcpy(dst, "\xEF\xBF\xBD", 3);
            dst += 3;
            dstLeft -= 3;
        }
        // (the last letter: glibc holds it back for the marks that may follow)
        iconv(cd, nullptr, nullptr, &dst, &dstLeft);
        iconv_close(cd);
        return QString::fromUtf8(out.constData(), out.size() - qsizetype(dstLeft));
    }
#endif
    return QString::fromLatin1(data);
}

// The text of a list: UTF-8, and a line that is not in the code page of the
// interface's language (a list may be put together from several)
QString decodeList(const QByteArray& data, const QLocale& language)
{
    const QString text = QString::fromUtf8(data);
    if (!text.contains(QChar::ReplacementCharacter))
        return text;
    const unsigned page = codePageOf(language);
    QString out;
    out.reserve(text.size());
    qsizetype at = 0;
    while (at < data.size())
    {
        const qsizetype end = data.indexOf('\n', at);
        const qsizetype next = end < 0 ? data.size() : end + 1;
        const QByteArray line = data.mid(at, next - at);
        const QString utf8 = QString::fromUtf8(line);
        // (more letters broken than read: a UTF-8 name cut in the middle of
        // its last letter stays one)
        qsizetype broken = 0, letters = 0;
        for (const QChar c : utf8)
        {
            broken += c == QChar::ReplacementCharacter ? 1 : 0;
            letters += c.unicode() >= 0x80 ? 1 : 0;
        }
        out += !line.isValidUtf8() && broken * 2 > letters ? decodePage(line, page) : utf8;
        at = next;
    }
    return out;
}

}

bool isChannelList(const QByteArray& data)
{
    const QByteArray head = data.left(64 * 1024);
    if (head.contains("#EXT-X-TARGETDURATION") || head.contains("#EXT-X-STREAM-INF")
        || head.contains("#EXT-X-MEDIA-SEQUENCE"))
        return false;
    return head.contains("#EXTINF");
}

Playlist parseM3u(const QByteArray& data, const QString& base, const QLocale& language)
{
    Playlist out;
    QString text = decodeList(data, language);
    if (text.startsWith(QChar(0xFEFF)))
        text.remove(0, 1);
    if (!text.trimmed().startsWith(QLatin1String("#EXTM3U"), Qt::CaseInsensitive)
        && !text.contains(QLatin1String("#EXTINF"), Qt::CaseInsensitive))
    {
        out.error = QStringLiteral("not an M3U playlist");
        return out;
    }

    // the attributes of the header that stand for every channel: some
    // providers name the catch-up or the guide shift once
    QHash<QString, QString> defaults;
    Channel pending;
    bool havePending = false;
    bool pendingHasTitle = false;
    QString pendingGroup;
    // the guides named, once each and 32 at most (thousands were each looked
    // for in the list: quadratic)
    QSet<QString> guidesNamed;
    const qsizetype maxGuides = 32;
    const auto lines = QStringView(text).split(u'\n');
    for (QStringView raw : lines)
    {
        const QStringView line = raw.trimmed();
        if (line.isEmpty())
            continue;
        if (line.startsWith(u"#EXTM3U", Qt::CaseInsensitive))
        {
            ExtInf header = parseExtInf(QString(QStringLiteral("#EXTM3U:0 ") + line.mid(7).toString()));
            nameCatchup(header.attrs);
            for (const char* key : { "url-tvg", "x-tvg-url", "tvg-url" })
                for (const QString& u : header.attrs.value(key).split(u',', Qt::SkipEmptyParts))
                {
                    const QString guide = u.trimmed();
                    if (out.guideUrls.size() >= maxGuides)
                        break;
                    if (!guide.isEmpty() && !guidesNamed.contains(guide))
                    {
                        guidesNamed.insert(guide);
                        out.guideUrls << guide;
                    }
                }
            for (const char* key : { "catchup", "catchup-source", "catchup-days", "tvg-shift" })
                if (header.attrs.contains(key))
                    defaults.insert(key, header.attrs.value(key));
            continue;
        }
        if (line.startsWith(u"#EXTINF", Qt::CaseInsensitive))
        {
            ExtInf inf = parseExtInf(line);
            // (before the header's: the channel's own goes first)
            nameCatchup(inf.attrs);
            for (auto it = defaults.cbegin(); it != defaults.cend(); ++it)
                if (!inf.attrs.contains(it.key()))
                    inf.attrs.insert(it.key(), it.value());
            pending = Channel{};
            havePending = true;
            const auto& a = inf.attrs;
            pending.name = inf.title.isEmpty() ? a.value("tvg-name") : inf.title;
            pending.tvgId = a.value("tvg-id");
            pending.tvgName = a.value("tvg-name");
            pending.logo = resolve(a.value("tvg-logo", a.value("logo")), base);
            pending.group = a.value("group-title");
            pending.number = a.value("tvg-chno", a.value("channel-number")).toInt();
            // (hours, two days at most either way: "1e9" or "inf" is no shift
            // to make an int of)
            const double shiftHours = a.value("tvg-shift").toDouble();
            pending.guideShiftSecs = std::isfinite(shiftHours) ? int(qBound(-48.0, shiftHours, 48.0) * 3600) : 0;
            pendingHasTitle = !pending.group.isEmpty();
            if (!pendingHasTitle)
                pending.group = pendingGroup;
            pending.radio = a.value("radio").compare("true", Qt::CaseInsensitive) == 0;
            pending.catchup = modeOf(a.value("catchup"));
            // (an address with its placeholders: one of more than 4 KB is none)
            pending.catchupSource = a.value("catchup-source");
            if (pending.catchupSource.size() > kMaxTemplate)
                pending.catchupSource.clear();
            if (!pending.catchupSource.isEmpty() && pending.catchup != CatchupMode::Xtream)
                // (a whole address is none to append)
                pending.catchup = a.value("catchup").compare("append", Qt::CaseInsensitive) == 0
                                          && !wholeAddress(pending.catchupSource)
                                      ? CatchupMode::Append : CatchupMode::Template;
            pending.catchupDays = a.value("catchup-days", a.value("tvg-rec", a.value("timeshift"))).toInt();
            if (pending.catchupDays > 0 && pending.catchup == CatchupMode::None)
                pending.catchup = CatchupMode::Flussonic;   // checked against the address below
            if (!a.value("user-agent").isEmpty())
                pending.options << QStringLiteral(":http-user-agent=") + a.value("user-agent");
            if (!a.value("http-referrer").isEmpty())
                pending.options << QStringLiteral(":http-referrer=") + a.value("http-referrer");
            continue;
        }
        if (line.startsWith(u"#EXTGRP:", Qt::CaseInsensitive))
        {
            pendingGroup = line.mid(8).trimmed().toString();
            // after its #EXTINF it names the entry's group (before it, the
            // group of the entries that follow)
            if (havePending && !pendingHasTitle)
                pending.group = pendingGroup;
            continue;
        }
        if (line.startsWith(u"#EXTVLCOPT:", Qt::CaseInsensitive))
        {
            if (havePending)
                pending.options << QStringLiteral(":") + line.mid(11).trimmed().toString();
            continue;
        }
        if (line.startsWith(u'#'))
            continue;

        // the address of the pending entry (or a bare address)
        Channel channel = havePending ? pending : Channel{};
        channel.url = resolve(line.toString(), base);
        if (channel.name.isEmpty())
            channel.name = QUrl(channel.url).fileName();
        if (channel.catchup == CatchupMode::Flussonic && !looksFlussonic(channel.url))
            channel.catchup = channel.catchupDays > 0 ? CatchupMode::Append : CatchupMode::None;
        if (channel.catchup != CatchupMode::None && channel.catchupDays <= 0)
            channel.catchupDays = 7;
        channel.adult = looksAdult(channel.group, channel.name);
        out.channels.append(std::move(channel));
        havePending = false;
    }
    if (out.channels.isEmpty())
        out.error = QStringLiteral("no channels");
    return out;
}

QString catchupUrl(const Channel& channel, const QDateTime& start, int durationSecs,
                   const QDateTime& now)
{
    if (channel.catchup == CatchupMode::None || durationSecs <= 0)
        return QString();
    if (start.secsTo(now) > qint64(channel.catchupDays) * 86400 || start >= now)
        return QString();
    const qint64 utc = start.toSecsSinceEpoch();
    switch (channel.catchup)
    {
    case CatchupMode::Template:
        return fillTemplate(channel.catchupSource, start, durationSecs, now);
    case CatchupMode::Append:
    {
        if (!channel.catchupSource.isEmpty())
            return channel.url + fillTemplate(channel.catchupSource, start, durationSecs, now);
        QUrl url(channel.url);
        QUrlQuery query(url);
        query.addQueryItem("utc", QString::number(utc));
        query.addQueryItem("lutc", QString::number(now.toSecsSinceEpoch()));
        url.setQuery(query);
        return url.toString();
    }
    case CatchupMode::Flussonic:
    {
        QUrl url(channel.url);
        QString path = url.path();
        const qsizetype slash = path.lastIndexOf(u'/');
        const QString last = path.mid(slash + 1);
        if (last == QLatin1String("mpegts"))
            path = path.left(slash + 1) + QStringLiteral("timeshift_abs-%1.ts").arg(utc);
        else if (last.endsWith(QLatin1String(".m3u8")))
        {
            QString name = last.chopped(5);
            // index.m3u8 of a multi-bitrate stream: its archive is "archive"
            if (name == QLatin1String("index"))
                name = QStringLiteral("archive");
            path = path.left(slash + 1)
                   + QStringLiteral("%1-%2-%3.m3u8").arg(name, QString::number(utc), QString::number(durationSecs));
        }
        else
            return QString();
        url.setPath(path);
        return url.toString();
    }
    case CatchupMode::Xtream:
    {
        // .../live/<user>/<pass>/<id>.<ext> -> .../timeshift/<user>/<pass>/<minutes>/<Y-m-d:H-M>/<id>.ts
        QUrl url(channel.url);
        const QStringList parts = url.path(QUrl::FullyEncoded).split(u'/', Qt::SkipEmptyParts);
        if (parts.size() < 3)
            return QString();
        const QString id = parts.last().section(u'.', 0, 0);
        const QString user = parts.at(parts.size() - 3);
        const QString pass = parts.at(parts.size() - 2);
        // in the provider's local time: Xtream panels take the server's zone
        // (at the programme's start: the hour may have changed since)
        // (an empty name would be this computer's zone)
        const QTimeZone zone = channel.timeZone.isEmpty() ? QTimeZone() : QTimeZone(channel.timeZone);
        const QDateTime local = start.toUTC().addSecs(zone.isValid() ? zone.offsetFromUtc(start) : channel.timeOffsetSecs);
        // (all at once: one after the other, the minutes went into the "%2B" of a password;
        // counted in qint64: near INT_MAX they overflowed)
        url.setPath(QStringLiteral("/timeshift/%1/%2/%3/%4/%5.ts")
                        .arg(user, pass, QString::number((qint64(durationSecs) + 59) / 60),
                             local.toString("yyyy-MM-dd:HH-mm"), id),
                    QUrl::TolerantMode);
        url.setQuery(QString());
        return url.toString();
    }
    case CatchupMode::None:
        break;
    }
    return QString();
}

QString displayGroup(const QString& group)
{
    // "1. Israel", "02) News": the number and its mark
    const QString g = group.trimmed();
    qsizetype i = 0;
    while (i < g.size() && i < 4 && g[i].isDigit())
        ++i;
    if (i == 0 || i > 3)
        return g;
    qsizetype j = i;
    while (j < g.size() && g[j].isSpace())
        ++j;
    if (j < g.size() && (g[j] == u'.' || g[j] == u')' || g[j] == u'-' || g[j] == u':'))
        return g.mid(j + 1).trimmed();
    return g;
}

namespace {
bool adultText(const QString& text)
{
    const QString t = text.toLower();
    // the words, of letters and digits
    QStringList words;
    QString word;
    for (const QChar c : t)
    {
        if (c.isLetterOrNumber())
            word += c;
        else if (!word.isEmpty())
        {
            words << word;
            word.clear();
        }
    }
    if (!word.isEmpty())
        words << word;
    for (qsizetype i = 0; i < words.size(); ++i)
    {
        const QString& w = words[i];
        if (w == QLatin1String("xxx") || w == QLatin1String("adult") || w == QLatin1String("adults")
            || w.startsWith(QLatin1String("porn")) || w.startsWith(QLatin1String("erotic"))
            || w == QLatin1String("eroluxe") || w.startsWith(QLatin1String("erox"))
            || w == QLatin1String("hustler") || w == QLatin1String("playboy") || w == QLatin1String("brazzers")
            || w == QLatin1String("privatetv") || w == QLatin1String("redlight") || w == QLatin1String("dorcel")
            || w == QLatin1String("vivid")
            || (w == QLatin1String("private") && i + 1 < words.size() && words[i + 1] == QLatin1String("tv")))
            return true;
    }
    // "18+" or "+18" alone (not "118+", not "18+1")
    for (const QLatin1String mark : { QLatin1String("18+"), QLatin1String("+18") })
    {
        qsizetype at = 0;
        while ((at = t.indexOf(mark, at)) >= 0)
        {
            const bool before = at == 0 || !(t[at - 1].isLetterOrNumber() || t[at - 1] == u'+');
            const qsizetype after = at + mark.size();
            const bool afterOk = after >= t.size() || !(t[after].isLetterOrNumber() || t[after] == u'+');
            if (before && afterOk)
                return true;
            at = after;
        }
    }
    return false;
}
}

bool looksAdult(const QString& group, const QString& name)
{
    return adultText(group) || adultText(name);
}

QString guideAddress(const QString& address, bool localList, bool windowsPaths)
{
    const QString a = address.trimmed();
    // (a path written as it is: "C:\TV\guide.xml", "/home/me/guide.xml")
    const QUrl url = a.contains(QLatin1String("://"))
                         ? QUrl(a)
                         : QUrl::fromLocalFile(QString(a).replace(QLatin1Char('\\'), QLatin1Char('/')));
    if (!url.isValid())
        return {};
    const QString scheme = url.scheme().toLower();
    if (scheme == QLatin1String("http") || scheme == QLatin1String("https"))
        return url.host().isEmpty() ? QString() : url.toString(QUrl::FullyEncoded);
    if (!localList || !url.isLocalFile() || !url.authority().isEmpty())
        return {};
    // what VLC reads: the decoded path, either separator
    QString path = url.path(QUrl::FullyDecoded);
    path.replace(QLatin1Char('\\'), QLatin1Char('/'));
    const bool full = windowsPaths
        ? path.size() >= 4 && path[0] == QLatin1Char('/') && path[1].isLetter() && path[1].unicode() < 128
              && path[2] == QLatin1Char(':') && path[3] == QLatin1Char('/')
        : path.startsWith(QLatin1Char('/')) && !path.startsWith(QLatin1String("//"));
    if (!full)
        return {};
    if (windowsPaths)
    {
        // (a name Windows keeps for a device in any folder, COM1, NUL,
        // "con.xml", "COM3:": the guide's reading would wait on the device)
        QString name = path.mid(path.lastIndexOf(QLatin1Char('/')) + 1);
        for (int i = 0; i < name.size(); ++i)
            if (name[i] == QLatin1Char('.') || name[i] == QLatin1Char(':'))
            {
                name.truncate(i);
                break;
            }
        name = name.trimmed().toUpper();
        // (no regular expressions in this plugin: their per-thread JIT stacks
        // of the plugin's static Qt crashed VLC when the threads ended; see guide.cpp)
        const bool isDevice =
            name == QLatin1String("CON") || name == QLatin1String("PRN")
            || name == QLatin1String("AUX") || name == QLatin1String("NUL")
            || name == QLatin1String("CONIN$") || name == QLatin1String("CONOUT$")
            || (name.size() == 4
                && (name.startsWith(QLatin1String("COM")) || name.startsWith(QLatin1String("LPT")))
                && ((name[3].unicode() >= u'0' && name[3].unicode() <= u'9')
                    || name[3].unicode() == 0x00B9 || name[3].unicode() == 0x00B2
                    || name[3].unicode() == 0x00B3));
        if (isDevice)
            return {};
    }
    // (what is opened is the address checked, written out the same way)
    return url.toString(QUrl::FullyEncoded);
}

}
