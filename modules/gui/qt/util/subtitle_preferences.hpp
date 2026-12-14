/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>

#include "qt.hpp"

// The subtitle languages of the user: a default one and a second one, used
// when there are no subtitles in the first (in the video, next to it, or
// online), asked by the setup and in Settings. VLC picks the tracks of a
// media in this order (its sub-language option, kept in step), and the
// online search (SubtitleFinder) looks for them. With the list of the languages
// (every ISO 639-1 language, some more that subtitles use, and regional
// variants), their names in English and in their own language.
class SubtitlePreferences : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString primary READ primary NOTIFY changed FINAL)
    Q_PROPERTY(QString secondary READ secondary NOTIFY changed FINAL)
    // find subtitles online when a video has none in these languages
    Q_PROPERTY(bool autoSearch READ autoSearch NOTIFY changed FINAL)
    // the second language shown at the same time, above (dual subtitles;
    // off: it is only used when there are none in the first)
    Q_PROPERTY(bool showBoth READ showBoth NOTIFY changed FINAL)
    // whether the user chose them (setup or Settings), not the defaults
    Q_PROPERTY(bool chosen READ chosen NOTIFY changed FINAL)
    // { code, name, native }, by name
    Q_PROPERTY(QVariantList languages READ languages CONSTANT FINAL)
    // how much the user picks each language by hand ({ code: score }), and
    // the one picked often enough to be chosen by itself after the default
    // and the second one ("" when none)
    Q_PROPERTY(QVariantMap usage READ usage NOTIFY changed FINAL)
    Q_PROPERTY(QString learned READ learned NOTIFY changed FINAL)
    // The languages to search online (Settings), in the order of the
    // results: { code, on }; the default one always there and on, the
    // second one, and those the user picked by hand (off until turned on)
    Q_PROPERTY(QVariantList searchLanguages READ searchLanguages NOTIFY changed FINAL)
    // the services asked for every other language too (off: only those on,
    // a faster search)
    Q_PROPERTY(bool everyLanguage READ everyLanguage NOTIFY changed FINAL)

public:
    explicit SubtitlePreferences(qt_intf_t *intf, QObject *parent = nullptr);

    QString primary() const;
    QString secondary() const;
    bool autoSearch() const;
    bool showBoth() const;
    bool chosen() const;
    QVariantList languages() const;

    // The code of a language as kept here ("he", "pt-BR", "ast"): from an
    // ISO 639 code (1, 2/T, 2/B), an OpenSubtitles one ("pob", "zht"), a
    // tag with a region ("en-US") or an English name; empty when unknown
    Q_INVOKABLE static QString normalize(const QString &code);
    // the name in English, translated
    Q_INVOKABLE QString name(const QString &code) const;
    // the name in the language itself ("עברית"), empty when unknown
    Q_INVOKABLE QString nativeName(const QString &code) const;
    // the language of the system, the default of the setup
    Q_INVOKABLE QString systemLanguage() const;
    // the languages to look for, the default first, then the second one and
    // the one the user picks most
    QStringList wanted() const;
    QVariantMap usage() const;
    QString learned() const;
    QVariantList searchLanguages() const;
    bool everyLanguage() const;
    // the languages on, in their order: what the services are asked
    QStringList searched() const;
    // rows: { code, on } in their order
    Q_INVOKABLE void setSearch(const QVariantList &rows, bool everyLanguage);
    // a subtitle of this language picked by hand
    Q_INVOKABLE void recordUse(const QString &code);

    Q_INVOKABLE void set(const QString &primary, const QString &secondary,
                         bool autoSearch, bool showBoth);

    // ISO 639-2/T, what VLC's sub-language option and the tracks use
    static QString iso639_2(const QString &code);

signals:
    void changed();

private:
    void syncCore();
    // the chosen languages as the player takes them (ISO 639-2, a comma between)
    QByteArray wantedIso() const;

    qt_intf_t *m_intf;
};
