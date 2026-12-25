/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
#pragma once

#include <QHash>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVariantList>

#include <functional>

#include "qt.hpp"
#include "player/subtitle_search.hpp"

class PlayerController;
class QSettings;
class SubtitlePreferences;

// Subtitles from the internet for the media playing: SubtitleSearch
// identifies the video (its file name read for the title, the year, the
// season and episode; IMDb's suggestions, else Wikidata, then Stremio's
// Cinemeta, give its IMDb id), asks the free services together
// (SubtitleProviders: OpenSubtitles, Wizdom for Hebrew, Addic7ed for series,
// YIFY for movies) and ranks their subtitles of every language, those made
// for this very file first (OpenSubtitles hash), each with the service it
// comes from. One loads in a click, unpacked and converted to UTF-8, kept
// in VLC's cache and remembered for the file. When a video starts without
// subtitles in the user's language (SubtitlePreferences), the best one
// loads by itself: of the default language, else of the second one.
class SubtitleFinder : public QObject
{
    Q_OBJECT
    Q_PROPERTY(State state READ state NOTIFY stateChanged FINAL)
    // "Home Sweet Home Alone (2021)", "Breaking Bad · S01E02"
    Q_PROPERTY(QString matchTitle READ matchTitle NOTIFY stateChanged FINAL)
    Q_PROPERTY(QString errorText READ errorText NOTIFY stateChanged FINAL)
    // { id, language, languageName, nativeName, release, exact, hearingImpaired }
    // by language, the best first in each
    Q_PROPERTY(QVariantList results READ results NOTIFY resultsChanged FINAL)
    // the result downloading, and the ones loaded for this media
    Q_PROPERTY(QString loadingId READ loadingId NOTIFY resultsChanged FINAL)
    Q_PROPERTY(QStringList loadedIds READ loadedIds NOTIFY resultsChanged FINAL)
    // titles found for findTitle(): { label, detail }
    Q_PROPERTY(QVariantList titleResults READ titleResults NOTIFY titleResultsChanged FINAL)
    Q_PROPERTY(bool titleBusy READ titleBusy NOTIFY titleResultsChanged FINAL)
    Q_PROPERTY(bool supported READ supported CONSTANT FINAL)
    // the services, in their order: { id, name, detail, enabled (its switch,
    // off while it lacks the credentials it needs), removed, asked (now: on,
    // with them, one of its languages to search), busy, count (-1: not asked
    // in this search), error; fields and required (of "key", "username",
    // "password", "email"), page (of its free key or account), account (the
    // page makes one), hasCredentials, status ("keyRefused", "loginRefused",
    // "busy" or ""), languages (its only ones), languageNames, languageOn }
    Q_PROPERTY(QVariantList services READ services NOTIFY providersChanged FINAL)

public:
    enum State {
        Idle,
        Identifying, // which video this is
        Searching,   // its subtitles
        Ready,
        NotFound,    // no subtitles, or the video wasn't identified
        Failed       // no connection, or an answer that couldn't be read
    };
    Q_ENUM(State)

    SubtitleFinder(qt_intf_t *intf, PlayerController *player, SubtitlePreferences *preferences,
                   QObject *parent = nullptr);
    ~SubtitleFinder() override;

    State state() const { return State(m_search->state()); }
    QString matchTitle() const { return m_search->matchTitle(); }
    QString errorText() const { return m_search->errorText(); }
    QVariantList results() const { return m_search->results(); }
    QString loadingId() const { return m_loadingId; }
    QStringList loadedIds() const { return m_loadedIds; }
    QVariantList titleResults() const { return m_titleResults; }
    bool titleBusy() const { return m_titleBusy; }
    bool supported() const;
    QVariantList services() const;
    bool serviceEnabled(const QString &id) const;
    // A search of the subtitles of another video, played or not (the Add
    // Subtitles dialog's, for each video of a folder): the user's languages
    // and services
    SubtitleSearch *newSearch(QObject *parent) const;
    SubtitlePreferences *preferences() const { return m_preferences; }
    QSettings *settings() const;
    // Searches without being asked (a video starts, the subtitles menu
    // opens): the user's setting, once the user was asked about it (the
    // first-run setup, the installer)
    Q_INVOKABLE bool searchesByItself() const;
    // The user's credentials of a service, for its fields: { key, username,
    // password, email } (kept by SubtitleSearch::setCredentials)
    Q_INVOKABLE QVariantMap serviceCredentials(const QString &id) const;
    Q_INVOKABLE void setServiceCredentials(const QString &id, const QVariantMap &credentials);
    // Test, Sign in: one cheap request with the credentials typed;
    // serviceChecked(id, result, who) with "works", "signedIn",
    // "keyRefused", "loginRefused", "busy" or "noAnswer"
    Q_INVOKABLE void checkService(const QString &id, const QVariantMap &credentials);

    // The name of a subtitle loaded from the internet (its release), for the
    // track VLC made of it ("<md5 of its MRL>/spu/0"); empty for the others
    static QString externalTitle(const char *trackId);
    // Where it comes from: { kind: "file" (found next to the video), "added"
    // (opened by the user) or "online"; name: of the file, or the release;
    // provider: the service it was found on; folder, path: where the file is };
    // empty for the tracks of the media itself and unknown files
    static QVariantMap externalSource(const char *trackId);
    // "Save File" of the subtitles menu (#399): a copy of a downloaded
    // subtitle where the user says, offered next to the video under its name
    Q_INVOKABLE void saveCopy(const QString &path);
    // the local file of an external track (empty when it isn't known)
    static QString externalPath(const char *trackId);
    // a subtitle file added to the media (its MRL as VLC has it)
    static void noteFile(const QString &mrl, const QString &kind, const QString &name,
                         const QString &provider = {});

public slots:
    // the subtitles of the media playing (again)
    void search();
    // titles for a name the user typed, when the video was taken for another
    void findTitle(const QString &query);
    // the subtitles of one of them, remembered for this file
    void useTitle(int index);
    // downloads one, adds it to the media and shows it
    void load(const QString &id);
    // the same, shown with the subtitle already shown (the secondary one)
    void loadAlongside(const QString &id);
    // a service asked or not (kept)
    void setServiceEnabled(const QString &id, bool enabled);
    // back to never switched (its default; a key that works turns it on)
    void forgetServiceSwitch(const QString &id);
    // a service removed from the list (never asked), or back in it
    void setServiceRemoved(const QString &id, bool removed);

signals:
    void stateChanged();
    void resultsChanged();
    void titleResultsChanged();
    // a subtitle loaded by itself (the player tells it): its language
    void autoLoaded(const QString &languageName);
    // what is known of where the tracks come from changed (externalSource)
    void sourcesChanged();
    void providersChanged();
    // a subtitle chosen could not be loaded: why
    void downloadFailed(const QString &error);
    // what checkService() found
    void serviceChecked(const QString &id, const QString &result, const QString &who);

private:
    void onInputChanged(bool hasInput);
    // the subtitle files next to the video (and in its subtitle folders)
    void scanFolder();
    void onStarted();
    // the media playing given to m_search (its name read, its file hashed),
    // then next()
    void prepareMedia(std::function<void()> next);
    void onSearchFinished();
    void autoPick();
    void attach(const QString &file, const QString &id, const QString &language, bool select,
                bool alongside = false);
    void download(const QString &id, bool alongside);
    // the first of m_queue, if any
    void downloadNext();
    // the secondary language shown too (SubtitlePreferences::showBoth)
    // (primaryHash: the file whose track was selected just now)
    void ensureSecondary(const QString &primaryHash = {});
    bool trackSaved() const;
    void preferPrimaryFile(const QString &primary);
    // the best one of the language the user picks most (learned), unless
    // the video has it (local) or one is loaded
    QVariantMap bestOfLearned(const QStringList &local) const;
    // the subtitle chosen for this file last time ({ file, id, language,
    // release, service }), if its file is still there
    QStringList rememberedChoice() const;
    bool hasTrackOf(const QString &file) const;
    // the tracks of the files just added, once VLC lists them: shown
    void selectOnceListed(const QString &uri, bool alongside);
    void selectAdded();
    QStringList localLanguages() const;
    bool loadedLanguage(const QString &language) const;
    // the media's length in minutes (0: not known)
    double lengthMinutes() const;
    // a file of the video's own subtitle folder in that language ("" if none)
    QString folderSubtitle(const QString &language) const;
    // the language of the file of that folder with that hash of its MRL (""
    // if none)
    QString folderLanguage(const QString &hash) const;
    // that file added to the media and shown (alongside: with the one shown)
    void attachFolderFile(const QString &path, bool alongside);
    void cancelServiceCheck(const QString &id);

    // the language files of the video's own subtitle folder (a release's "Subs"),
    // found by scanFolder()
    struct FolderSubtitle
    {
        QString path;
        QString language;
        bool hearingImpaired;
        int cues;
    };
    QList<FolderSubtitle> m_folderSubtitles;
    // onStarted() came before the picture (or a stream's length): it looks
    // again when that comes
    bool m_waitingForPicture = false;

    qt_intf_t *m_intf;
    PlayerController *m_player;
    SubtitlePreferences *m_preferences;
    // the media playing's: identified, its subtitles found and downloaded
    SubtitleSearch *m_search;
    QTimer m_startTimer;
    // the media playing (an answer for the one before is dropped)
    quint64 m_revision = 0;
    bool m_autoPending = false;
    QString m_loadingId;
    QStringList m_loadedIds;
    QVariantList m_titleResults;
    bool m_titleBusy = false;
    // the title search going on: the answers of one before it (another
    // name typed, another media, a title chosen) are dropped
    quint64 m_titleRevision = 0;
    // the files added whose tracks are to be shown, in the order VLC opens
    // them, until each is listed
    struct AddedFile
    {
        QString hash;
        bool alongside;
        bool listed;
    };
    QList<AddedFile> m_added;
    // the tracks shown when the primary one of them was chosen
    QSet<QString> m_shownBefore;
    // downloads waiting for the one going on: { id, alongside }
    QList<QPair<QString, bool>> m_queue;
    // in-flight credential checks, per service (cancelled when superseded or
    // when credentials change; destroyed with this on quit)
    QHash<QString, QObject *> m_checkScopes;
    QHash<QString, quint64> m_checkRevisions;
};
