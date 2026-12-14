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

#include "subtitle_preferences.hpp"
#include "maininterface/mainctx.hpp"
#include "player/subtitle_services.hpp"
#include "util/language_change.hpp"

#include <QCollator>
#include <QHash>
#include <QLocale>
#include <QSet>
#include <QSettings>

#include <algorithm>

#include <vlc_common.h>
#include <vlc_configuration.h>
#include <vlc_iso_lang.h>
#include <vlc_player.h>

// VLC's table of the ISO 639 languages (p_languages), for the whole list:
// vlc_find_iso639 only looks one up
#include "../../../../src/text/iso-639_def.h"

namespace {

const char keyPrimary[] = "redesign/subtitle-primary";
const char keySecondary[] = "redesign/subtitle-secondary";
const char keyAutoSearch[] = "redesign/subtitle-auto-search";
// (a new name: "show both" was asked by the setup, and taken for the way
// the second language works; it is the fallback now, both at once a choice)
const char keyShowBoth[] = "redesign/subtitle-dual";
// how much the user picks each language by hand: { code: score }, each
// choice adds 1 after the others fade (x 0.9), so the recent ones weigh most
const char keyUsage[] = "redesign/subtitle-usage";
// the languages to search online, in their order ("he", "-fr": off), and
// every other one too or not
const char keySearch[] = "redesign/subtitle-search";
const char keySearchEvery[] = "redesign/subtitle-search-every";
// the score from which a language is chosen by itself, after the default
// and the second one: about three choices
constexpr double learnedScore = 2.5;
constexpr double usageFade = 0.9;

struct Language
{
    QString code;
    QString english; // untranslated, for qtr
    QString native;
};

// Languages of subtitles without an ISO 639-1 code, and the regional
// variants OpenSubtitles keeps apart
const struct { const char *code, *english, *native; } extraLanguages[] = {
    { "ast", N_("Asturian"), "Asturianu" },
    { "ceb", N_("Cebuano"), "Cebuano" },
    { "ckb", N_("Central Kurdish"), "کوردیی ناوەندی" },
    { "cnr", N_("Montenegrin"), "Crnogorski" },
    { "haw", N_("Hawaiian"), "ʻŌlelo Hawaiʻi" },
    { "hmn", N_("Hmong"), "Hmoob" },
    { "mni", N_("Manipuri"), "মৈতৈলোন্" },
    { "prs", N_("Dari"), "دری" },
    { "syr", N_("Syriac"), "ܣܘܪܝܝܐ" },
    { "yue", N_("Cantonese"), "粵語" },
    { "zgh", N_("Standard Moroccan Tamazight"), "ⵜⴰⵎⴰⵣⵉⵖⵜ" },
    { "pt-BR", N_("Portuguese (Brazil)"), "Português (Brasil)" },
    { "zh-TW", N_("Chinese (Traditional)"), "中文（繁體）" },
    { "es-419", N_("Spanish (Latin America)"), "Español (Latinoamérica)" },
};

QString nativeOf(const QString &code)
{
    const QLocale::Language language = QLocale::codeToLanguage(code);
    if (language == QLocale::AnyLanguage || language == QLocale::C)
        return {};
    // English: its default locale says "American English"
    if (language == QLocale::English)
        return QStringLiteral("English");
    // a language Qt has no locale data for gets the default locale, and
    // with it "American English" as its own name (Herero, Haitian, Hiri Motu)
    const QLocale locale(language);
    if (locale.language() != language)
        return {};
    const QString name = locale.nativeLanguageName();
    // the locale's own capitalisation: "עברית", "français" -> "Français"
    return name.isEmpty() ? name : name.left(1).toUpper() + name.mid(1);
}

const QList<Language> &allLanguages()
{
    static const QList<Language> list = [] {
        QList<Language> result;
        QSet<QString> seen;
        for (const iso639_lang_t *l = p_languages; l->psz_eng_name != nullptr; ++l)
        {
            const QString code = QString::fromLatin1(l->psz_iso639_1);
            // VLC's own entries: osd, and iw (the old code of Hebrew)
            if (code.size() != 2 || code == QLatin1String("od") || code == QLatin1String("iw")
                || seen.contains(code))
                continue;
            seen.insert(code);
            // "Adyghe; Adygei": the first name
            const QString english = QString::fromUtf8(l->psz_eng_name).section(';', 0, 0).trimmed();
            result.append({ code, english, nativeOf(code) });
        }
        for (const auto &extra : extraLanguages)
        {
            const QString code = QString::fromLatin1(extra.code);
            if (seen.contains(code))
                continue;
            seen.insert(code);
            result.append({ code, QString::fromUtf8(extra.english), QString::fromUtf8(extra.native) });
        }
        return result;
    }();
    return list;
}

const Language *findLanguage(const QString &code)
{
    for (const Language &language : allLanguages())
        if (language.code == code)
            return &language;
    return nullptr;
}

} // namespace

SubtitlePreferences::SubtitlePreferences(qt_intf_t *intf, QObject *parent)
    : QObject(parent)
    , m_intf(intf)
{
    if (m_intf && m_intf->p_mi)
    {
        connect(m_intf->p_mi, &MainCtx::settingValueChanged, this, [this](const QString &key) {
            if (key != QLatin1String(keyPrimary))
                return;
            if (m_intf->p_player)
            {
                QByteArray iso;
                if (chosen())
                {
                    QStringList codes;
                    for (const QString &code : wanted())
                    {
                        const QString c = iso639_2(code);
                        if (!c.isEmpty() && !codes.contains(c))
                            codes.append(c);
                    }
                    iso = codes.join(',').toUtf8();
                }
                else if (systemLanguage() != QLatin1String("en"))
                {
                    iso = iso639_2(systemLanguage()).toUtf8();
                }
                vlc_player_Lock(m_intf->p_player);
                vlc_player_SelectSubtitleLanguage(m_intf->p_player, iso.constData());
                vlc_player_Unlock(m_intf->p_player);
            }
            emit changed();
        });
    }

    // Not chosen yet: the subtitle track of a film in the language of the
    // computer is shown already, as the online search looks for it (not
    // English: an English film would always show its English subtitles). A
    // sub-language set in the classic settings stays; nothing is saved
    if (chosen() || m_intf->p_player == nullptr || systemLanguage() == QLatin1String("en"))
        return;
    char *configured = config_GetPsz("sub-language");
    const bool none = configured == nullptr || *configured == '\0';
    free(configured);
    const QByteArray iso = iso639_2(systemLanguage()).toUtf8();
    if (!none || iso.isEmpty())
        return;
    vlc_player_Lock(m_intf->p_player);
    vlc_player_SelectSubtitleLanguage(m_intf->p_player, iso.constData());
    vlc_player_Unlock(m_intf->p_player);
}

QString SubtitlePreferences::normalize(const QString &input)
{
    QString code = input.trimmed().toLower();
    code.replace('_', '-');
    if (code.isEmpty())
        return {};
    // OpenSubtitles' own codes, old codes and the regions kept apart
    static const QHash<QString, QString> special = {
        { "pob", "pt-BR" }, { "pb", "pt-BR" }, { "pt-br", "pt-BR" },
        { "zht", "zh-TW" }, { "cht", "zh-TW" }, { "zh-tw", "zh-TW" }, { "zh-hk", "zh-TW" },
        { "zh-mo", "zh-TW" }, { "zh-hant", "zh-TW" },
        { "zhs", "zh" }, { "chs", "zh" }, { "zhe", "zh" }, { "ze", "zh" }, { "zh-cn", "zh" },
        { "zh-sg", "zh" }, { "zh-hans", "zh" },
        { "spl", "es-419" }, { "ea", "es-419" }, { "es-419", "es-419" }, { "es-la", "es-419" },
        { "es-mx", "es-419" }, { "es-ar", "es-419" }, { "es-co", "es-419" }, { "spn", "es" },
        { "scc", "sr" }, { "scr", "hr" }, { "mne", "cnr" }, { "me", "cnr" },
        { "iw", "he" }, { "in", "id" }, { "ji", "yi" }, { "jw", "jv" }, { "mo", "ro" }, { "mol", "ro" },
        { "nb", "no" }, { "nob", "no" }, { "nn", "no" }, { "nno", "no" },
        { "fil", "tl" }, { "ma", "mni" }, { "sy", "syr" }, { "at", "ast" }, { "pr", "prs" },
        { "ku-ckb", "ckb" }, { "sdh", "ckb" },
    };
    const auto it = special.constFind(code);
    if (it != special.constEnd())
        return it.value();
    // a tag with a region or a script: its language
    if (code.contains('-'))
        return normalize(code.section('-', 0, 0));
    if (findLanguage(code))
        return code;
    const iso639_lang_t *l = vlc_find_iso639(qtu(code), true);
    if (l == nullptr || !strcmp(l->psz_iso639_2T, "osd") || !strcmp(l->psz_iso639_2T, "qaa"))
        return {};
    if (!strcmp(l->psz_iso639_1, "iw"))
        return QStringLiteral("he");
    return *l->psz_iso639_1 ? QString::fromLatin1(l->psz_iso639_1)
                            : QString::fromLatin1(l->psz_iso639_2T);
}

QString SubtitlePreferences::iso639_2(const QString &code)
{
    if (code == QLatin1String("pt-BR"))
        return QStringLiteral("por");
    if (code == QLatin1String("zh-TW"))
        return QStringLiteral("zho");
    if (code == QLatin1String("es-419"))
        return QStringLiteral("spa");
    if (code.size() == 3)
    {
        // (three letters, nothing else: the code is part of a saved
        // subtitle's file name, and a service may answer anything)
        for (const QChar c : code)
        {
            // (the letter as it is: some signs of other alphabets become
            // one of these when made small)
            const char16_t letter = c.unicode();
            if (!((letter >= u'a' && letter <= u'z') || (letter >= u'A' && letter <= u'Z')))
                return QString();
        }
        return code;
    }
    const iso639_lang_t *l = vlc_find_iso639(qtu(code), false);
    return l ? QString::fromLatin1(l->psz_iso639_2T) : QString();
}

QString SubtitlePreferences::name(const QString &code) const
{
    // in another language of the interface, the bindings asking are made again
    markTranslationBinding(this);
    const QString normalized = normalize(code);
    if (const Language *language = findLanguage(normalized))
        return qtr(qtu(language->english));
    const iso639_lang_t *l = normalized.isEmpty() ? nullptr : vlc_find_iso639(qtu(normalized), false);
    return l ? qtr(l->psz_eng_name).section(';', 0, 0).trimmed() : code;
}

QString SubtitlePreferences::nativeName(const QString &code) const
{
    const Language *language = findLanguage(normalize(code));
    return language ? language->native : QString();
}

QVariantList SubtitlePreferences::languages() const
{
    markTranslationBinding(this);
    QList<QVariantMap> entries;
    for (const Language &language : allLanguages())
        entries.append({ { QStringLiteral("code"), language.code },
                         { QStringLiteral("name"), qtr(qtu(language.english)) },
                         { QStringLiteral("native"), language.native } });
    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::sort(entries.begin(), entries.end(), [&](const QVariantMap &a, const QVariantMap &b) {
        return collator.compare(a.value(QStringLiteral("name")).toString(),
                                b.value(QStringLiteral("name")).toString()) < 0;
    });
    QVariantList result;
    for (const QVariantMap &entry : entries)
        result.append(entry);
    return result;
}

QString SubtitlePreferences::systemLanguage() const
{
    const QString code = normalize(QLocale::system().name());
    return code.isEmpty() ? QStringLiteral("en") : code;
}

QString SubtitlePreferences::primary() const
{
    const QString value = normalize(m_intf->mainSettings->value(keyPrimary).toString());
    return value.isEmpty() ? systemLanguage() : value;
}

QString SubtitlePreferences::secondary() const
{
    const QVariant stored = m_intf->mainSettings->value(keySecondary);
    if (stored.isValid())
        return normalize(stored.toString());   // "" when the user chose none
    // English as the second choice, unless it is the first
    return primary() == QLatin1String("en") ? QString() : QStringLiteral("en");
}

bool SubtitlePreferences::autoSearch() const
{
    return m_intf->mainSettings->value(keyAutoSearch, true).toBool();
}

bool SubtitlePreferences::showBoth() const
{
    return m_intf->mainSettings->value(keyShowBoth, false).toBool();
}

bool SubtitlePreferences::chosen() const
{
    return m_intf->mainSettings->contains(keyPrimary);
}

QStringList SubtitlePreferences::wanted() const
{
    QStringList result = { primary() };
    const QString second = secondary();
    if (!second.isEmpty() && second != result.first())
        result.append(second);
    const QString third = learned();
    if (!third.isEmpty() && !result.contains(third))
        result.append(third);
    return result;
}

// ("code" on, "-code" off, in their order)
QVariantList SubtitlePreferences::searchLanguages() const
{
    const QString first = primary();
    const QString second = secondary();
    QList<QPair<QString, bool>> rows;
    const auto has = [&rows](const QString &code) {
        return std::any_of(rows.cbegin(), rows.cend(), [&code](const auto &row) { return row.first == code; });
    };
    QSettings *settings = m_intf->mainSettings;
    if (settings->contains(keySearch))
    {
        for (const QString &entry : settings->value(keySearch).toStringList())
        {
            const bool on = !entry.startsWith(QLatin1Char('-'));
            const QString code = normalize(on ? entry : entry.mid(1));
            if (!code.isEmpty() && !has(code))
                rows.append({ code, on });
        }
    }
    else
    {
        // at first: the default and the second one on, those picked by hand
        // off, the most picked first
        QVariantMap scores = usage();
        QStringList picked = scores.keys();
        std::sort(picked.begin(), picked.end(), [&scores](const QString &a, const QString &b) {
            return scores.value(a).toDouble() > scores.value(b).toDouble();
        });
        for (const QString &code : picked)
        {
            const QString language = normalize(code);
            if (!language.isEmpty() && language != first && language != second && !has(language)
                && scores.value(code).toDouble() >= 1.)
                rows.append({ language, false });
        }
    }
    // the default one and the second one, always there (the default on)
    if (!second.isEmpty() && !has(second))
        rows.prepend({ second, true });
    if (!has(first))
        rows.prepend({ first, true });
    QVariantList result;
    for (const auto &row : rows)
        result.append(QVariantMap{ { QStringLiteral("code"), row.first },
                                   { QStringLiteral("on"), row.second || row.first == first } });
    return result;
}

bool SubtitlePreferences::everyLanguage() const
{
    return m_intf->mainSettings->value(keySearchEvery, false).toBool();
}

QStringList SubtitlePreferences::searched() const
{
    QStringList codes;
    for (const QVariant &row : searchLanguages())
    {
        const QVariantMap map = row.toMap();
        if (map.value(QStringLiteral("on")).toBool())
            codes.append(map.value(QStringLiteral("code")).toString());
    }
    return codes;
}

void SubtitlePreferences::setSearch(const QVariantList &rows, bool everyLanguage)
{
    QStringList entries;
    for (const QVariant &row : rows)
    {
        const QVariantMap map = row.toMap();
        const QString code = normalize(map.value(QStringLiteral("code")).toString());
        if (code.isEmpty() || entries.contains(code) || entries.contains(QLatin1Char('-') + code))
            continue;
        entries.append(map.value(QStringLiteral("on")).toBool() ? code : QLatin1Char('-') + code);
    }
    QSettings *settings = m_intf->mainSettings;
    if (entries == settings->value(keySearch).toStringList() && everyLanguage == this->everyLanguage()
        && settings->contains(keySearch))
        return;
    settings->setValue(keySearch, entries);
    settings->setValue(keySearchEvery, everyLanguage);
    settings->sync();
    emit changed();
}

QVariantMap SubtitlePreferences::usage() const
{
    return m_intf->mainSettings->value(keyUsage).toMap();
}

// The language the user picks most, when it is neither the default nor the
// second one and was picked often enough
QString SubtitlePreferences::learned() const
{
    const QVariantMap scores = usage();
    const QString first = primary();
    const QString second = secondary();
    QString best;
    double bestScore = learnedScore;
    for (auto it = scores.cbegin(); it != scores.cend(); ++it)
    {
        const double score = it.value().toDouble();
        if (score >= bestScore && it.key() != first && it.key() != second)
        {
            best = it.key();
            bestScore = score;
        }
    }
    return best;
}

void SubtitlePreferences::recordUse(const QString &code)
{
    const QString language = normalize(code);
    if (language.isEmpty())
        return;
    const QString before = learned();
    QVariantMap scores = usage();
    for (auto it = scores.begin(); it != scores.end(); )
    {
        const double score = it.value().toDouble() * usageFade;
        // (forgotten in the end: the list stays short)
        if (score < 0.05)
            it = scores.erase(it);
        else
            *it++ = score;
    }
    scores[language] = scores.value(language).toDouble() + 1;
    QSettings *settings = m_intf->mainSettings;
    settings->setValue(keyUsage, scores);
    settings->sync();
    // a new language chosen by itself: VLC's sub-language follows
    if (learned() != before)
        syncCore();
    emit changed();
}

void SubtitlePreferences::set(const QString &primary, const QString &secondary,
                              bool autoSearch, bool showBoth)
{
    const QString first = normalize(primary);
    QString second = normalize(secondary);
    if (second == first)
        second.clear();
    const QString wasFirst = this->primary();
    const QString wasSecond = this->secondary();
    QSettings *settings = m_intf->mainSettings;
    settings->setValue(keyPrimary, first.isEmpty() ? systemLanguage() : first);
    settings->setValue(keySecondary, second);
    // a language just chosen is searched, the preferred first (Languages to
    // search kept a second language turned off there, off, and a preferred
    // one where it was)
    const QString nowFirst = this->primary();
    const QString nowSecond = this->secondary();
    if (settings->contains(keySearch) && (nowFirst != wasFirst || nowSecond != wasSecond))
        settings->setValue(keySearch, SubtitleProviders::withChosenLanguagesFirst(
                                          settings->value(keySearch).toStringList(), nowFirst, nowSecond));
    settings->setValue(keyAutoSearch, autoSearch);
    settings->setValue(keyShowBoth, showBoth);
    settings->sync();
    syncCore();
    emit changed();
}

// VLC picks the tracks of a media in these languages: its sub-language
// option, for the next start, and the player's, at once
void SubtitlePreferences::syncCore()
{
    QStringList codes;
    for (const QString &code : wanted())
    {
        const QString iso = iso639_2(code);
        if (!iso.isEmpty() && !codes.contains(iso))
            codes.append(iso);
    }
    const QByteArray value = codes.join(',').toUtf8();
    config_PutPsz("sub-language", value.constData());
    config_SaveConfigFile(m_intf);
    if (m_intf->p_player)
    {
        vlc_player_Lock(m_intf->p_player);
        vlc_player_SelectSubtitleLanguage(m_intf->p_player, value.constData());
        vlc_player_Unlock(m_intf->p_player);
    }
}
