// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later

// SubtitleSearch::prepare(), cut out of the class as it stands there by the
// script: the key of the media (the hash of its file) is read once, and the
// ones that ask for it meanwhile get their answer with the first. The file
// is "read" here by a stand-in that keeps the answer until the test lets it
// come, as the worker thread does.
#include <QByteArray>
#include <QList>
#include <QObject>
#include <QPair>
#include <QString>
#include <QThread>
#include <QUrl>

#include <cstdio>
#include <functional>
#include <vector>

struct HttpRequest
{
    QUrl url;
    QList<QPair<QByteArray, QByteArray>> headers;
    qint64 maxBytes = 0;
    int timeoutMs = 0;
    int deadlineMs = 0;
};
struct HttpResponse
{
    QString error;
    int status = 0;
    QByteArray body;
    QByteArray header(const char *) const { return {}; }
};
namespace SubtitleProviders {
qint64 contentRangeTotal(const QByteArray &) { return 0; }
QString openSubtitlesHashOf(qint64, const QByteArray &, const QByteArray &) { return {}; }
}

static int hashed = 0;
static std::vector<std::function<void()>> onTheirWay;

static QString openSubtitlesHash(const QString &, qint64 *size)
{
    ++hashed;
    *size = 1000;
    return QStringLiteral("0123456789abcdef");
}
static bool httpRequestSupported() { return false; }
template <typename Work, typename Done>
static void runInBackground(QObject *, Work work, Done done)
{
    work();
    onTheirWay.push_back(done);
}
template <typename Done>
static void httpRequestAsync(QObject *, const HttpRequest &, Done) {}

class SubtitleSearch : public QObject
{
public:
    struct
    {
        QString key, hash, path;
        qint64 size = 0;
    } m_media;
    QUrl m_url;
    quint64 m_revision = 0;
    QObject *m_identifyScope = nullptr;
    std::vector<std::function<void()>> m_prepareWaiting;
    quint64 m_prepareRevision = 0;

    QObject *scopeOf(QObject *&scope) { return scope; }
#include "subtitle-prepare-is.h"
    void prepare(std::function<void()> next);
    // another media (setMedia() does this before anything else)
    void another()
    {
        ++m_revision;
        m_media.key.clear();
    }
};

#include "subtitle-prepare-code.h"

static int failures = 0;

static void expect(const char *what, const QString &got, const char *want)
{
    if (got == QLatin1String(want))
        return;
    printf("%s: \"%s\", expected \"%s\"\n", what, qPrintable(got), want);
    ++failures;
}

static void answers()
{
    const auto now = std::move(onTheirWay);
    onTheirWay.clear();
    for (const auto &answer : now)
        answer();
}

int main()
{
    SubtitleSearch search;
    search.m_media.path = QStringLiteral("/v/film.mkv");
    QString called;
    const auto says = [&called](const char *name) { return [&called, name]() { called += QLatin1String(name); }; };

    // asked twice while the file is read: read once, both answered, in order
    search.prepare(says("A"));
    search.prepare(says("B"));
    expect("before the answer", called, "");
    answers();
    expect("asked twice while the file is read", called, "AB");
    expect("times the file was read", QString::number(hashed), "1");

    // the key is there: at once, nothing read
    search.prepare(says("C"));
    expect("asked when the key is there", called, "ABC");
    expect("times the file was read", QString::number(hashed), "1");

    // another media while two wait: their answer is dropped, the next one reads again
    called.clear();
    search.another();
    search.prepare(says("D"));
    search.prepare(says("E"));
    search.another();
    answers();
    expect("another media while two wait", called, "");
    search.prepare(says("F"));
    answers();
    expect("asked after that", called, "F");

    // the first one sets another media: the second waited for this one
    called.clear();
    search.another();
    search.prepare([&]() { called += QLatin1Char('G'); search.another(); });
    search.prepare(says("H"));
    answers();
    expect("the first sets another media", called, "G");

    if (failures == 0)
        puts("the key of a media for its subtitles: all passed");
    return failures == 0 ? 0 : 1;
}
