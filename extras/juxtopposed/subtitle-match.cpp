// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later

// "Add subtitles..." of the library: which file goes to which video
// (MLSubtitleAssociations::match() and assign(), cut out of the class as
// they stand there by the script). A file unchecked by hand stays unchecked
// when another file is added.
#include <QFileInfo>
#include <QHash>
#include <QString>
#include <QUrl>
#include <QVector>
#include <QObject>

#include <cstdio>

namespace {
#include "subtitle-match-names.h"
}

class MLSubtitleAssociations
{
public:
#include "subtitle-match-structs.h"
    static QString tr(const char *text) { return QString::fromUtf8(text); }
    void changed() {}
    void match();
    void assign(int sourceIndex, int destinationIndex);

    QVector<Destination> m_destinations;
    QVector<Source> m_sources;
    QString m_error;
    bool m_busy = false;

    void video(const char *name) { m_destinations.push_back({0, QUrl::fromLocalFile(QString("/v/") + name), name}); }
    void file(const char *name, bool scanned)
    {
        Source source;
        source.url = QUrl::fromLocalFile(QString("/v/") + name);
        source.label = name;
        source.scanned = scanned;
        m_sources.push_back(source);
    }
};

#include "subtitle-match-code.h"

static int failures = 0;

static void expect(const char *what, const MLSubtitleAssociations &a, std::initializer_list<int> want)
{
    int i = 0;
    for (int destination : want)
    {
        if (a.m_sources[i].destination != destination)
        {
            printf("%s: file %d goes to %d, expected %d\n", what, i, a.m_sources[i].destination, destination);
            ++failures;
        }
        ++i;
    }
}

int main()
{
    // one video: the file found beside it and a chosen one are both checked
    MLSubtitleAssociations one;
    one.video("film.mkv");
    one.file("film.srt", true);
    one.file("other.srt", false);
    one.match();
    expect("one video", one, {0, 0});

    // both unchecked by hand, then a third file is added
    one.assign(0, -1);
    one.assign(1, -1);
    one.file("third.srt", false);
    one.match();
    expect("a file added after two were unchecked", one, {-1, -1, 0});

    // checked again by hand: it is a choice like any other
    one.assign(0, 0);
    one.match();
    expect("checked again by hand", one, {0, -1, 0});

    // two videos: the name decides; an unchecked file gets no "choose" line
    MLSubtitleAssociations two;
    two.video("a.mkv");
    two.video("b.mkv");
    two.file("b.srt", false);
    two.file("c.srt", false);
    two.match();
    expect("two videos", two, {1, -1});
    if (two.m_sources[1].issue.isEmpty())
    {
        puts("two videos: a file with no video of its name has no line saying so");
        ++failures;
    }
    two.assign(0, -1);
    two.match();
    expect("two videos, one file unchecked", two, {-1, -1});
    if (!two.m_sources[0].issue.isEmpty())
    {
        puts("two videos: the file unchecked by hand is asked for a video");
        ++failures;
    }

    if (failures == 0)
        puts("subtitle files and their videos: all passed");
    return failures == 0 ? 0 : 1;
}
