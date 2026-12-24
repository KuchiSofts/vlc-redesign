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

#include "iptv_addon.hpp"
#include "iptv_channel_rows.hpp"

#include <QDateTime>
#include <algorithm>
#include <QImage>
#include <QImageReader>
#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocale>
#include <QQmlEngine>
#include <QQuickTextureFactory>
#include <QRegularExpression>
#include <QSettings>
#include <QUrl>
#include <QUrlQuery>

#include <vlc_common.h>
#include <vlc_configuration.h>
#include <vlc_iptv.h>
#include <vlc_modules.h>
#include <vlc_objects.h>

#include "maininterface/mainctx.hpp"
#include "playlist/media.hpp"
#include "playlist/playlist_controller.hpp"
#include "playlist/playlist_item.hpp"
#include "util/imagehelper.hpp"

#include <algorithm>
#include <mutex>

namespace {

// Settings > TV (the interface's settings, Settings writes them)
const char* const kRefresh = "redesign/iptv-refresh";
const char* const kGuideDays = "redesign/iptv-guide-days";
const char* const kGuideHours = "redesign/iptv-guide-hours";
const char* const kBanner = "redesign/iptv-banner";
const char* const kDescriptions = "redesign/iptv-descriptions";
const char* const kProgress = "redesign/iptv-progress";
const char* const kNext = "redesign/iptv-next";
const char* const kLanguages = "redesign/iptv-languages";
const char* const kStartLast = "redesign/iptv-start-last";
const char* const kAdult = "redesign/iptv-adult";
// what the interface keeps of the TV
const char* const kLastChannel = "iptv/last-channel";
const char* const kFavorites = "iptv/favorites";
const char* const kRecent = "iptv/recent";
const char* const kReminders = "iptv/reminders";
// (a reason of modules/misc/iptv: the secrets of a source were not read)
const QLatin1String kKeystoreClosed("the keystore is not open yet");

// "Never|Every 6 hours|Every 12 hours|Every day|Every week" of Settings
int refreshHoursOf(int choice)
{
    static const int hours[] = { 0, 6, 12, 24, 168 };
    return hours[qBound(0, choice, 4)];
}

const vlc_iptv_owner_cbs ownerCallbacks = {
    [](vlc_iptv_t*, const char* json, void* data) {
        auto* addon = static_cast<IptvAddon*>(data);
        // read on the interface's thread: this one is the module's
        const QByteArray text(json);
        // to the interface's thread (the object goes away after the module)
        QMetaObject::invokeMethod(addon, [addon, text]() {
            const QJsonObject event = QJsonDocument::fromJson(text).object();
            addon->onEvent(event);
        }, Qt::QueuedConnection);
    }
};

}

QJsonObject IptvBridge::call(const QJsonObject& request)
{
    QReadLocker guard(&lock);
    if (!object || !object->request)
        return QJsonObject();
    char* answer = object->request(object, QJsonDocument(request).toJson(QJsonDocument::Compact).constData());
    if (!answer)
        return QJsonObject();
    const QJsonObject out = QJsonDocument::fromJson(QByteArray(answer)).object();
    free(answer);
    return out;
}

/* The channels */

IptvChannelModel::IptvChannelModel(IptvAddon* addon, bool)
    : QAbstractListModel(addon)
    , m_addon(addon)
{
}

int IptvChannelModel::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : int(m_rows.size());
}

QHash<int, QByteArray> IptvChannelModel::roleNames() const
{
    return {
        { KeyRole, "key" }, { NameRole, "name" }, { NumberRole, "number" }, { GroupRole, "group" },
        { LogoRole, "logo" }, { CatchupDaysRole, "catchupDays" }, { FavoriteRole, "favorite" },
        { CurrentRole, "current" }, { HasGuideRole, "hasGuide" }, { NowTitleRole, "nowTitle" },
        { NowStartRole, "nowStart" }, { NowStopRole, "nowStop" }, { NowDescriptionRole, "nowDescription" },
        { NowArchivedRole, "nowArchived" }, { NextTitleRole, "nextTitle" }, { NextStartRole, "nextStart" },
        { SourceRole, "source" },
    };
}

QVariant IptvChannelModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return QVariant();
    const IptvChannelModel::Item& item = m_addon->channels().at(m_rows[index.row()]);
    switch (role)
    {
    case KeyRole: return item.key;
    case NameRole: return item.name;
    case NumberRole: return item.number;
    case GroupRole: return item.group;
    case LogoRole:
        return item.logo.isEmpty() ? QString()
                                   : QStringLiteral("image://iptvlogo/")
                                         + QString::fromLatin1(QUrl::toPercentEncoding(item.logo));
    case CatchupDaysRole: return item.catchupDays;
    case FavoriteRole: return m_addon->isFavorite(item.key);
    case CurrentRole: return item.key == m_addon->currentKey();
    case HasGuideRole: return item.hasGuide;
    case SourceRole: return item.source;
    default:
        break;
    }
    // what is on: asked for the rows the view shows only
    if (!item.hasGuide)
        return role == NowStartRole || role == NowStopRole || role == NextStartRole ? QVariant(0)
                                                                                     : QVariant(QString());
    const QVariantMap nn = m_addon->nowNextOf(item.key);
    const QVariantMap now = nn.value(QStringLiteral("now")).toMap();
    const QVariantMap next = nn.value(QStringLiteral("next")).toMap();
    switch (role)
    {
    case NowTitleRole: return now.value(QStringLiteral("title")).toString();
    case NowStartRole: return now.value(QStringLiteral("start")).toLongLong();
    case NowStopRole: return now.value(QStringLiteral("stop")).toLongLong();
    case NowDescriptionRole: return now.value(QStringLiteral("description")).toString();
    case NowArchivedRole: return item.catchupDays > 0 && !now.isEmpty();
    case NextTitleRole: return next.value(QStringLiteral("title")).toString();
    case NextStartRole: return next.value(QStringLiteral("start")).toLongLong();
    default: return QVariant();
    }
}

void IptvChannelModel::setGroup(const QString& group)
{
    if (group == m_group)
        return;
    m_group = group;
    refilter();
    emit filterChanged();
}

void IptvChannelModel::setSearch(const QString& search)
{
    if (search == m_search)
        return;
    m_search = search;
    refilter();
    emit filterChanged();
}

void IptvChannelModel::refilter()
{
    resetRows(filteredRows(IptvChannelSearch(m_search)));
}

QVector<int> IptvChannelModel::filteredRows(const IptvChannelSearch& search) const
{
    QStringList keys;
    if (m_group == QLatin1String("recent"))
        keys = m_addon->recent();
    else if (m_group == QLatin1String("favorites"))
        keys = m_addon->favorites();
    return iptvChannelRows(m_addon->channels(), m_group, keys, search, m_addon->showAdult(),
                           [this](const QString& key) { return m_addon->channelIndex(key); });
}

void IptvChannelModel::resetRows(QVector<int> rows)
{
    beginResetModel();
    m_rows = std::move(rows);
    endResetModel();
    emit countChanged();
    emit currentIndexChanged();
}

void IptvChannelModel::channelDataChanged(bool numbersChanged)
{
    // A renumbered channel can enter or leave a search without changing its key.
    if (numbersChanged)
    {
        const IptvChannelSearch search(m_search);
        auto rows = search.rowsAfterRenumbering(m_rows, [this, &search]() { return filteredRows(search); });
        if (rows)
        {
            resetRows(std::move(*rows));
            return;
        }
    }
    nowNextChanged({});
}

void IptvChannelModel::nowNextChanged(const QSet<QString>& keys)
{
    if (m_rows.isEmpty())
        return;
    if (keys.isEmpty())
    {
        emit dataChanged(index(0), index(int(m_rows.size()) - 1));
        return;
    }
    // A batch names a few channels of a lineup that can have 20,000: compare
    // channel indexes, not keys, and tell only the roles of what is on, by
    // runs of rows (the delegates keep their logo, name and number bindings)
    QSet<int> changed;
    changed.reserve(keys.size());
    for (const QString& key : keys)
    {
        const int channel = m_addon->channelIndex(key);
        if (channel >= 0)
            changed.insert(channel);
    }
    if (changed.isEmpty())
        return;
    static const QList<int> roles = {
        NowTitleRole, NowStartRole, NowStopRole, NowDescriptionRole,
        NowArchivedRole, NextTitleRole, NextStartRole,
    };
    int first = -1;
    for (int row = 0; row <= m_rows.size(); ++row)
    {
        const bool hit = row < m_rows.size() && changed.contains(m_rows[row]);
        if (hit && first < 0)
            first = row;
        else if (!hit && first >= 0)
        {
            emit dataChanged(index(first), index(row - 1), roles);
            first = -1;
        }
    }
}

int IptvChannelModel::currentIndex() const
{
    return indexOfKey(m_addon->currentKey());
}

QString IptvChannelModel::keyAt(int row) const
{
    if (row < 0 || row >= m_rows.size())
        return QString();
    return m_addon->channels().at(m_rows[row]).key;
}

int IptvChannelModel::indexOfKey(const QString& key) const
{
    const int i = m_addon->channelIndex(key);
    return i < 0 ? -1 : int(m_rows.indexOf(i));
}

QVariantMap IptvChannelModel::get(int row) const
{
    QVariantMap out;
    if (row < 0 || row >= m_rows.size())
        return out;
    const QModelIndex i = index(row);
    const auto names = roleNames();
    for (auto it = names.cbegin(); it != names.cend(); ++it)
        out.insert(QString::fromLatin1(it.value()), data(i, it.key()));
    return out;
}

QStringList IptvChannelModel::keys() const
{
    QStringList out;
    out.reserve(m_rows.size());
    for (int i : m_rows)
        out << m_addon->channels().at(i).key;
    return out;
}

/* The add-on */

IptvAddon::IptvAddon(qt_intf_t* intf, QObject* parent)
    : QObject(parent)
    , m_intf(intf)
    , m_bridge(std::make_shared<IptvBridge>())
{
    // the plugin file is there (looked up by name: nothing is loaded, no
    // message when it is missing)
    m_available = module_exists("iptv");
    m_pool.setMaxThreadCount(2);
    m_channelModel = new IptvChannelModel(this);
    m_playerModel = new IptvChannelModel(this);
    m_now = QDateTime::currentSecsSinceEpoch();

    QSettings* settings = m_intf->mainSettings;
    m_favorites = settings->value(kFavorites).toStringList();
    m_favoriteSet = QSet<QString>(m_favorites.cbegin(), m_favorites.cend());
    m_recent = settings->value(kRecent).toStringList();
    m_currentKey = settings->value(kLastChannel).toString();
    m_reminders = QJsonDocument::fromJson(settings->value(kReminders).toByteArray()).array().toVariantList();

    // what is on, for the rows shown: gathered for a moment, asked at once
    m_nowNextTimer.setSingleShot(true);
    m_nowNextTimer.setInterval(40);
    connect(&m_nowNextTimer, &QTimer::timeout, this, &IptvAddon::fetchNowNext);
    // how much of a download came, shown four times a second at most
    m_sourcesSoon.setSingleShot(true);
    m_sourcesSoon.setInterval(250);
    connect(&m_sourcesSoon, &QTimer::timeout, this, &IptvAddon::sourcesChanged);
    // the progress of the programmes, their ends, the reminders
    m_clock.setInterval(30000);
    connect(&m_clock, &QTimer::timeout, this, [this]() {
        m_now = QDateTime::currentSecsSinceEpoch();
        emit nowChanged();
        // the programmes over: asked again
        QSet<QString> ended;
        for (auto it = m_nowNext.begin(); it != m_nowNext.end();)
        {
            const qint64 stop = it->data.value(QStringLiteral("now")).toMap().value(QStringLiteral("stop")).toLongLong();
            const qint64 nextStart = it->data.value(QStringLiteral("next")).toMap().value(QStringLiteral("start")).toLongLong();
            if ((stop > 0 && stop <= m_now) || (stop == 0 && nextStart > 0 && nextStart <= m_now))
            {
                ended.insert(it.key());
                it = m_nowNext.erase(it);
            }
            else
                ++it;
        }
        if (!ended.isEmpty())
        {
            m_channelModel->nowNextChanged(ended);
            m_playerModel->nowNextChanged(ended);
        }
        checkReminders();
    });

    if (m_intf->p_mainPlaylistController)
        connect(m_intf->p_mainPlaylistController, &vlc::playlist::PlaylistController::currentItemChanged,
                this, &IptvAddon::checkPlaying);
    if (m_intf->p_mi)
    {
        connect(m_intf->p_mi, &MainCtx::settingValueChanged, this, [this](const QString& key) {
            if (key.startsWith(QLatin1String("redesign/iptv-")))
                reloadSettings();
        });
        // (nothing is sent while it is off: call)
        connect(m_intf->p_mi, &MainCtx::interfaceLanguageChanged, this, &IptvAddon::sendOptions);
    }
    reloadSettings();
}

IptvAddon::~IptvAddon()
{
    unload();
}

void IptvAddon::reloadSettings()
{
    QSettings* s = m_intf->mainSettings;
    const int banner = s->value(kBanner, 0).toInt();
    const bool descriptions = s->value(kDescriptions, true).toBool();
    const bool progress = s->value(kProgress, true).toBool();
    const bool next = s->value(kNext, true).toBool();
    const int hours = qBound(1, s->value(kGuideHours, 3).toInt(), 12);
    const bool adult = s->value(kAdult, false).toBool();
    m_startOnLast = s->value(kStartLast, false).toBool();
    const bool optionsDiffer = banner != m_bannerMode || descriptions != m_showDescriptions
                               || progress != m_showProgress || next != m_showNext
                               || hours != m_guideHours || adult != m_showAdult;
    const bool refilter = adult != m_showAdult;
    const bool refetch = descriptions != m_showDescriptions;
    m_bannerMode = banner;
    m_showDescriptions = descriptions;
    m_showProgress = progress;
    m_showNext = next;
    m_guideHours = hours;
    m_showAdult = adult;
    if (optionsDiffer)
        emit optionsChanged();
    if (refilter)
    {
        m_channelModel->refilter();
        m_playerModel->refilter();
        if (m_channelsLoaded)
        {
            // "All" and the groups count what the list shows
            countGroups();
            emit channelsChanged();
        }
    }
    if (refetch)
    {
        m_nowNext.clear();
        m_channelModel->nowNextChanged({});
        m_playerModel->nowNextChanged({});
    }

    const bool enabled = m_available && var_InheritBool(m_intf, "iptv-enabled");
    if (enabled != m_enabled)
    {
        m_enabled = enabled;
        if (enabled)
            load();
        else
            unload();
        emit enabledChanged();
    }
    else if (enabled)
        sendOptions();
}

void IptvAddon::load()
{
    {
        QWriteLocker guard(&m_bridge->lock);
        if (m_bridge->object)
            return;
        auto* obj = static_cast<vlc_iptv_t*>(vlc_object_create(m_intf, sizeof(vlc_iptv_t)));
        if (!obj)
            return;
        obj->owner_cbs = &ownerCallbacks;
        obj->owner_data = this;
        obj->request = nullptr;
        module_t* module = module_need(obj, "iptv", "iptv", true);
        if (!module)
        {
            vlc_object_delete(obj);
            return;
        }
        m_bridge->object = obj;
        m_module = module;
    }
    m_loadTime.start();
    sendOptions();
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("start") } }, nullptr);
    loadStatus();
    loadChannels();
    m_clock.start();
}

void IptvAddon::unload()
{
    m_clock.stop();
    m_nowNextTimer.stop();
    m_sourcesSoon.stop();
    // the requests on their way end first: stopped (a download or a call of
    // a server would run to its timeout, or hang), then waited for
    {
        QReadLocker guard(&m_bridge->lock);
        if (m_bridge->object && m_bridge->object->stop)
            m_bridge->object->stop(m_bridge->object);
    }
    m_pool.waitForDone();
    m_nowNext.clear();
    m_nowNextWanted.clear();
    m_answers.clear();
    QWriteLocker guard(&m_bridge->lock);
    if (!m_bridge->object)
        return;
    module_unneed(m_bridge->object, static_cast<module_t*>(m_module));
    vlc_object_delete(m_bridge->object);
    m_bridge->object = nullptr;
    m_module = nullptr;
}

void IptvAddon::sendOptions()
{
    QSettings* s = m_intf->mainSettings;
    QJsonObject r;
    r.insert(QLatin1String("op"), QStringLiteral("setOptions"));
    r.insert(QLatin1String("guideDays"), qBound(1, s->value(kGuideDays, 7).toInt(), 14));
    r.insert(QLatin1String("refreshHours"), refreshHoursOf(s->value(kRefresh, 3).toInt()));
    const QStringList languages = s->value(kLanguages).toString().split(QRegularExpression(QStringLiteral("[,; ]+")),
                                                                         Qt::SkipEmptyParts);
    r.insert(QLatin1String("languages"), QJsonArray::fromStringList(languages));
    // (the interface's language: the encoding of a list that is not in UTF-8)
    r.insert(QLatin1String("language"), QLocale().name());
    call(r, nullptr);
}

void IptvAddon::call(const QJsonObject& request, std::function<void(const QJsonObject&)> done)
{
    if (!m_enabled)
        return;
    QPointer<IptvAddon> self(this);
    std::shared_ptr<IptvBridge> bridge = m_bridge;
    // The function to call with the answer stays on this thread, kept by a
    // number: it often holds JavaScript values (QJSValue), which the engine
    // lets no other thread copy or free. Copied and freed on the worker,
    // they crashed the interface while the guide scrolled.
    quint64 id = 0;
    if (done)
    {
        id = ++m_lastCall;
        m_answers.insert(id, std::move(done));
    }
    m_pool.start([self, bridge, request, id]() {
        const QJsonObject answer = bridge->call(request);
        if (!id || !self)
            return;
        QMetaObject::invokeMethod(self.data(), [self, id, answer]() {
            if (!self)
                return;
            const auto done = self->m_answers.take(id);
            if (done)
                done(answer);
        }, Qt::QueuedConnection);
    });
}

void IptvAddon::onEvent(const QJsonObject& event)
{
    const QString kind = event.value(QLatin1String("event")).toString();
    if (kind == QLatin1String("progress"))
    {
        // the status of the source (its stage and how much came)
        const QString id = event.value(QLatin1String("id")).toString();
        const QString stage = event.value(QLatin1String("stage")).toString();
        bool stageChanged = false;
        for (QVariant& v : m_sources)
        {
            QVariantMap s = v.toMap();
            if (s.value(QStringLiteral("id")).toString() != id)
                continue;
            stageChanged = stageChanged || s.value(QStringLiteral("stage")).toString() != stage;
            s.insert(QStringLiteral("stage"), stage);
            s.insert(QStringLiteral("received"), event.value(QLatin1String("received")).toDouble());
            s.insert(QStringLiteral("total"), event.value(QLatin1String("total")).toDouble());
            s.insert(QStringLiteral("busy"), !stage.isEmpty());
            v = s;
        }
        m_busy = std::any_of(m_sources.cbegin(), m_sources.cend(),
                             [](const QVariant& v) { return v.toMap().value(QStringLiteral("busy")).toBool(); });
        // A download tells how much came many times a second, and each
        // sourcesChanged makes every binding on the sources (the dialog, its
        // catalog, the TV page) be evaluated again: the bytes are shown four
        // times a second at most, a stage that starts or ends at once
        if (stageChanged)
        {
            m_sourcesSoon.stop();
            emit sourcesChanged();
        }
        else if (!m_sourcesSoon.isActive())
            m_sourcesSoon.start();
        return;
    }
    if (kind == QLatin1String("guideFound"))
    {
        msg_Dbg(m_intf, "TV: the automatic guide: %d of %d channels with a guide (%d before)",
                event.value(QLatin1String("found")).toInt(), event.value(QLatin1String("total")).toInt(),
                event.value(QLatin1String("before")).toInt());
        emit guideFound(event.toVariantMap());
        return;
    }
    if (kind != QLatin1String("changed"))
        return;
    const QString what = event.value(QLatin1String("what")).toString();
    loadStatus();
    if (what == QLatin1String("channels") || what == QLatin1String("guide"))
        loadChannels();
    if (what == QLatin1String("guide"))
    {
        m_nowNext.clear();
        ++m_guideRevision;
        emit guideChanged();
        m_channelModel->nowNextChanged({});
        m_playerModel->nowNextChanged({});
    }
}

void IptvAddon::loadStatus()
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("status") } }, [this](const QJsonObject& answer) {
        m_sources = answer.value(QLatin1String("sources")).toArray().toVariantList();
        m_busy = answer.value(QLatin1String("busy")).toBool();
        m_guideLanguages.clear();
        for (const QJsonValue& v : answer.value(QLatin1String("languages")).toArray())
            m_guideLanguages << v.toString();
        emit sourcesChanged();
    });
}

void IptvAddon::loadChannels()
{
    // one reading at a time; one more after it when asked meanwhile
    if (m_channelsLoading)
    {
        m_channelsAgain = true;
        return;
    }
    if (!m_enabled)
        return;
    m_channelsLoading = true;
    QPointer<IptvAddon> self(this);
    std::shared_ptr<IptvBridge> bridge = m_bridge;
    // read and sorted out on the worker: 20 000 channels take a moment
    m_pool.start([self, bridge]() {
        const QJsonObject answer = bridge->call(QJsonObject { { QStringLiteral("op"), QStringLiteral("channels") } });
        auto items = std::make_shared<QVector<IptvChannelModel::Item>>();
        const QJsonArray list = answer.value(QLatin1String("channels")).toArray();
        items->reserve(list.size());
        for (const QJsonValue& v : list)
        {
            const QJsonObject o = v.toObject();
            IptvChannelModel::Item item;
            item.key = o.value(QLatin1String("key")).toString();
            item.source = o.value(QLatin1String("source")).toString();
            item.name = o.value(QLatin1String("name")).toString();
            item.nameFolded = item.name.toCaseFolded();
            item.number = o.value(QLatin1String("number")).toInt();
            item.group = o.value(QLatin1String("group")).toString();
            item.logo = o.value(QLatin1String("logo")).toString();
            item.catchupDays = o.value(QLatin1String("catchupDays")).toInt();
            item.radio = o.value(QLatin1String("radio")).toBool();
            item.adult = o.value(QLatin1String("adult")).toBool();
            item.hasGuide = o.value(QLatin1String("guide")).toBool();
            items->append(std::move(item));
        }
        const int revision = answer.value(QLatin1String("revision")).toInt(-1);
        const bool ok = answer.contains(QLatin1String("channels"));
        if (!self)
            return;
        QMetaObject::invokeMethod(self.data(), [self, items, revision, ok]() {
            if (!self)
                return;
            IptvAddon* a = self.data();
            a->m_channelsLoading = false;
            if (ok && revision != a->m_channelsRevision)
            {
                a->m_channelsRevision = revision;
                // the same rows (the guide came, a refresh changed nothing
                // shown): kept, the lists keep their place and delegates
                const bool sameRows = a->m_channelsLoaded && a->m_channels.size() == items->size()
                    && std::equal(a->m_channels.cbegin(), a->m_channels.cend(), items->cbegin(),
                                  [](const IptvChannelModel::Item& x, const IptvChannelModel::Item& y) {
                                      return x.key == y.key && x.group == y.group && x.adult == y.adult
                                             && x.name == y.name;
                                  });
                const bool numbersChanged = sameRows
                    && !std::equal(a->m_channels.cbegin(), a->m_channels.cend(), items->cbegin(),
                                   [](const IptvChannelModel::Item& x, const IptvChannelModel::Item& y) {
                                       return x.number == y.number;
                                   });
                a->m_channels = std::move(*items);
                if (a->m_loadTime.isValid() && !a->m_channels.isEmpty())
                {
                    msg_Dbg(a->m_intf, "Live TV: %d channels shown %lld ms after the add-on started",
                            int(a->m_channels.size()), (long long)a->m_loadTime.elapsed());
                    a->m_loadTime.invalidate();
                }
                if (sameRows)
                {
                    a->m_channelModel->channelDataChanged(numbersChanged);
                    a->m_playerModel->channelDataChanged(numbersChanged);
                    emit a->currentChannelChanged();
                    if (a->m_channelsAgain)
                    {
                        a->m_channelsAgain = false;
                        a->loadChannels();
                    }
                    return;
                }
                a->m_channelIndex.clear();
                for (int i = 0; i < a->m_channels.size(); ++i)
                    a->m_channelIndex.insert(a->m_channels[i].key, i);
                a->countGroups();
                a->m_channelsLoaded = true;
                // a channel VLC put back in the queue at its start: TV again
                if (!a->m_playing && a->m_intf->p_mainPlaylistController)
                    a->checkPlaying();
                a->m_channelModel->refilter();
                a->m_playerModel->refilter();
                emit a->channelsChanged();
                emit a->currentChannelChanged();
                // the last channel at startup, unless a selection was already made
                if (a->m_startOnLast && !a->m_tuneRequests.hasSelection() && !a->m_currentKey.isEmpty()
                    && a->m_channelIndex.contains(a->m_currentKey) && a->m_intf->p_mainPlaylistController
                    && a->m_intf->p_mainPlaylistController->isEmpty())
                    a->play(a->m_currentKey);
            }
            if (a->m_channelsAgain)
            {
                a->m_channelsAgain = false;
                a->loadChannels();
            }
        }, Qt::QueuedConnection);
    });
}

QVariantMap IptvAddon::nowNextOf(const QString& key)
{
    auto it = m_nowNext.find(key);
    if (it != m_nowNext.end())
    {
        it->touched = ++m_nowNextUse;
        return it->data;
    }
    if (m_enabled && !m_nowNextWanted.contains(key))
    {
        m_nowNextWanted.insert(key);
        if (!m_nowNextTimer.isActive())
            m_nowNextTimer.start();
    }
    return QVariantMap();
}

void IptvAddon::countGroups()
{
    QVariantList groups;
    QHash<QString, int> counts;
    QStringList order;
    int shown = 0;
    for (const auto& c : std::as_const(m_channels))
    {
        if (c.adult && !m_showAdult)
            continue;
        ++shown;
        if (!c.group.isEmpty() && !counts.contains(c.group))
            order << c.group;
        ++counts[c.group];
    }
    for (const QString& g : std::as_const(order))
        groups.append(QVariantMap { { QStringLiteral("name"), g }, { QStringLiteral("count"), counts.value(g) } });
    m_groups = groups;
    m_shownCount = shown;
}

void IptvAddon::fetchNowNext()
{
    if (m_nowNextWanted.isEmpty())
        return;
    const QStringList keys(m_nowNextWanted.cbegin(), m_nowNextWanted.cend());
    m_nowNextWanted.clear();
    QJsonObject r;
    r.insert(QLatin1String("op"), QStringLiteral("nowNext"));
    r.insert(QLatin1String("keys"), QJsonArray::fromStringList(keys));
    r.insert(QLatin1String("descriptions"), m_showDescriptions);
    call(r, [this, keys](const QJsonObject& answer) {
        const QJsonObject channels = answer.value(QLatin1String("channels")).toObject();
        QSet<QString> changed;
        for (const QString& key : keys)
        {
            // known now, even when nothing is on (no question again)
            m_nowNext.insert(key, { channels.value(key).toObject().toVariantMap(), ++m_nowNextUse });
            changed.insert(key);
        }
        // Keep the cache bounded when scrolling through large playlists,
        // evicting the least recently used entries while keeping the active channel.
        constexpr int maxNowNextEntries = 2048;
        if (m_nowNext.size() > maxNowNextEntries)
        {
            constexpr int target = maxNowNextEntries * 3 / 4;
            QVector<quint64> ages;
            ages.reserve(m_nowNext.size());
            for (auto it = m_nowNext.cbegin(); it != m_nowNext.cend(); ++it)
                ages.append(it->touched);
            const qsizetype cutIndex = ages.size() - target;
            std::nth_element(ages.begin(), ages.begin() + cutIndex, ages.end());
            const quint64 cutoff = ages.at(cutIndex);
            // (never the current channel nor what was just fetched; a row
            // still on screen is told, asks again and is fetched again)
            for (auto it = m_nowNext.begin(); it != m_nowNext.end();)
            {
                if (it->touched < cutoff && it.key() != m_currentKey && !changed.contains(it.key()))
                {
                    changed.insert(it.key());
                    it = m_nowNext.erase(it);
                }
                else
                    ++it;
            }
        }
        m_channelModel->nowNextChanged(changed);
        m_playerModel->nowNextChanged(changed);
        if (changed.contains(m_currentKey))
            emit currentChannelChanged();
    });
}

QVariantMap IptvAddon::currentChannel() const
{
    const int i = m_channelIndex.value(m_currentKey, -1);
    if (i < 0)
        return QVariantMap();
    const auto& c = m_channels[i];
    QVariantMap out;
    out.insert(QStringLiteral("key"), c.key);
    out.insert(QStringLiteral("name"), c.name);
    out.insert(QStringLiteral("number"), c.number);
    out.insert(QStringLiteral("group"), c.group);
    out.insert(QStringLiteral("logo"), c.logo.isEmpty() ? QString()
                                                         : QStringLiteral("image://iptvlogo/")
                                                               + QString::fromLatin1(QUrl::toPercentEncoding(c.logo)));
    out.insert(QStringLiteral("catchupDays"), c.catchupDays);
    out.insert(QStringLiteral("favorite"), isFavorite(c.key));
    out.insert(QStringLiteral("hasGuide"), c.hasGuide);
    const QVariantMap nn = const_cast<IptvAddon*>(this)->nowNextOf(c.key);
    out.insert(QStringLiteral("now"), nn.value(QStringLiteral("now")));
    out.insert(QStringLiteral("next"), nn.value(QStringLiteral("next")));
    return out;
}

void IptvAddon::callJs(const QJSValue& callback, const QVariant& value)
{
    if (!callback.isCallable())
        return;
    QJSEngine* engine = qjsEngine(this);
    QJSValue f = callback;
    f.call({ engine ? engine->toScriptValue(value) : QJSValue() });
}

/* Sources */

void IptvAddon::testSource(const QVariantMap& source, const QString& id, const QJSValue& done)
{
    QJsonObject r;
    r.insert(QLatin1String("op"), QStringLiteral("testSource"));
    r.insert(QLatin1String("source"), QJsonObject::fromVariantMap(source));
    r.insert(QLatin1String("id"), id);
    call(r, [this, done](const QJsonObject& answer) {
        msg_Dbg(m_intf, "TV: a source checked: %s", qtu(answer.value(QLatin1String("result")).toString()));
        callJs(done, answer.toVariantMap());
    });
}

void IptvAddon::discover(const QJSValue& done)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("discover") } }, [this, done](const QJsonObject& answer) {
        const QJsonArray found = answer.value(QLatin1String("found")).toArray();
        msg_Dbg(m_intf, "TV: %lld found on the network", (long long)found.size());
        callJs(done, found.toVariantList());
    });
}

void IptvAddon::findGuide(const QString& id)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("findGuide") }, { QStringLiteral("id"), id } },
         [](const QJsonObject&) {});
}

void IptvAddon::signOut(const QString& id, const QJSValue& done)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("signOut") }, { QStringLiteral("id"), id } },
         [this, done](const QJsonObject& answer) {
             callJs(done, answer.toVariantMap());
             loadStatus();
         });
}

void IptvAddon::removeAutoGuide(const QString& id)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("removeAutoGuide") }, { QStringLiteral("id"), id } },
         [this](const QJsonObject&) { loadStatus(); });
}

void IptvAddon::setGuideEnabled(const QString& id, const QString& guide, bool enabled)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("setGuideEnabled") }, { QStringLiteral("id"), id },
                       { QStringLiteral("guide"), guide }, { QStringLiteral("enabled"), enabled } },
         [this](const QJsonObject&) { loadStatus(); });
}

void IptvAddon::removeGuide(const QString& id, const QString& guide)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("removeGuide") }, { QStringLiteral("id"), id },
                       { QStringLiteral("guide"), guide } },
         [this](const QJsonObject&) { loadStatus(); });
}

void IptvAddon::channelGuide(const QString& key, const QJSValue& done)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("channelGuide") }, { QStringLiteral("key"), key } },
         [this, done](const QJsonObject& answer) { callJs(done, answer.toVariantMap()); });
}

void IptvAddon::setChannelGuide(const QString& key, const QString& guideId)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("setChannelGuide") }, { QStringLiteral("key"), key },
                       { QStringLiteral("guideId"), guideId } },
         [](const QJsonObject&) {});
}

void IptvAddon::addSource(const QVariantMap& source, const QJSValue& done)
{
    QJsonObject r;
    r.insert(QLatin1String("op"), QStringLiteral("addSource"));
    r.insert(QLatin1String("source"), QJsonObject::fromVariantMap(source));
    call(r, [this, done](const QJsonObject& answer) {
        callJs(done, answer.toVariantMap());
        loadStatus();
    });
}

void IptvAddon::updateSource(const QString& id, const QVariantMap& source, const QJSValue& done)
{
    QJsonObject r;
    r.insert(QLatin1String("op"), QStringLiteral("updateSource"));
    r.insert(QLatin1String("id"), id);
    r.insert(QLatin1String("source"), QJsonObject::fromVariantMap(source));
    call(r, [this, done](const QJsonObject& answer) {
        callJs(done, answer.toVariantMap());
        loadStatus();
    });
}

void IptvAddon::getSource(const QString& id, const QJSValue& done)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("getSource") }, { QStringLiteral("id"), id } },
         [this, done](const QJsonObject& answer) {
             QVariantMap source = answer.value(QLatin1String("source")).toObject().toVariantMap();
             if (answer.contains(QLatin1String("error")))
                 source.insert(QStringLiteral("error"), answer.value(QLatin1String("error")).toString());
             source.insert(QStringLiteral("inKeystore"), answer.value(QLatin1String("inKeystore")).toBool());
             callJs(done, source);
         });
}

void IptvAddon::keystore(const QJSValue& done)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("keystore") } }, [this, done](const QJsonObject& answer) {
        callJs(done, answer.value(QLatin1String("keystore")).toBool());
    });
}

void IptvAddon::removeSource(const QString& id)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("removeSource") }, { QStringLiteral("id"), id } },
         [this](const QJsonObject&) { loadStatus(); });
}

void IptvAddon::moveSource(const QString& id, int index)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("moveSource") }, { QStringLiteral("id"), id },
                       { QStringLiteral("index"), index } },
         [this](const QJsonObject&) { loadStatus(); });
}

void IptvAddon::setSourceEnabled(const QString& id, bool enabled)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("enableSource") }, { QStringLiteral("id"), id },
                       { QStringLiteral("enabled"), enabled } },
         [this](const QJsonObject&) { loadStatus(); });
}

void IptvAddon::refresh(const QString& id)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("refresh") }, { QStringLiteral("id"), id } },
         [this](const QJsonObject&) { loadStatus(); });
}

void IptvAddon::catalog(const QJSValue& done)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("catalog") } }, [this, done](const QJsonObject& answer) {
        callJs(done, answer.value(QLatin1String("catalog")).toObject().toVariantMap());
    });
}

QString IptvAddon::errorText(const QString& reason, bool sentence) const
{
    // (the reasons of modules/misc/iptv; one it does not know is shown as
    // it is)
    static const QRegularExpression answered(QStringLiteral("^the server answered (\\d\\d\\d)$"));
    static const QHash<QString, const char*> texts {
        { QStringLiteral("no answer"), N_("the server did not answer") },
        { QStringLiteral("cannot be reached"), N_("the server could not be reached") },
        { QStringLiteral("cancelled"), N_("cancelled") },
        { QStringLiteral("too large"), N_("it is too large") },
        { QStringLiteral("empty answer"), N_("the server sent nothing") },
        { QStringLiteral("cut short"), N_("it came cut short") },
        { QStringLiteral("cannot be saved"), N_("it cannot be saved on this device") },
        { QStringLiteral("the guide could not be written"), N_("it cannot be saved on this device") },
        { QStringLiteral("not an M3U playlist"), N_("it is not an M3U playlist") },
        { QStringLiteral("no channels"), N_("it has no channels") },
        { QStringLiteral("the playlist is empty"), N_("it has no channels") },
        { QStringLiteral("the server has no TV channels"), N_("it has no channels") },
        { QStringLiteral("the guide could not be read"), N_("the guide could not be read") },
        { QStringLiteral("a text of the guide is too long"), N_("the guide could not be read") },
        { QStringLiteral("the list of channels could not be read"), N_("the list of channels could not be read") },
        { QStringLiteral("this link is a single stream, not a list of channels"),
          N_("this link is a single stream, not a list of channels") },
        // (said with texts translated already: they showed in English)
        { QStringLiteral("sign-in refused"), N_("Wrong user name or password") },
        { QStringLiteral("wrong user name or password"), N_("Wrong user name or password") },
        { QStringLiteral("no channels yet"), N_("it has no channels") },
        { QStringLiteral("no guide yet"), N_("No guide") },
        { QStringLiteral("the keystore is not open yet"),
          N_("its link and password cannot be read: unlock the keystore, or enter them again") },
    };
    QString text = reason;
    const QRegularExpressionMatch m = answered.match(reason);
    if (m.hasMatch())
    {
        const int code = m.captured(1).toInt();
        text = (code == 401 || code == 403) ? qtr("the server refused access (%1)").arg(code)
             : (code == 404 || code == 410) ? qtr("nothing was found at this address (%1)").arg(code)
                                            : qtr("the server answered with an error (%1)").arg(code);
    }
    else if (const auto it = texts.constFind(reason); it != texts.constEnd())
        text = qtr(it.value());
    if (sentence && !text.isEmpty())
        text[0] = text[0].toUpper();
    return text;
}

QString IptvAddon::countryName(const QString& code) const
{
    // (in English: Qt names a country in another language only where that
    // language is spoken, and a list half in one language, half in another,
    // can't be read in order)
    const QString upper = code.trimmed().toUpper();
    const QLocale::Territory territory = QLocale::codeToTerritory(upper);
    return territory == QLocale::AnyTerritory ? upper : QLocale::territoryToString(territory);
}

QString IptvAddon::suggestionUrl() const
{
    // as "Suggest an idea" (RedesignFeedback): a new discussion of the
    // project, its fields filled in; nothing is sent by VLC itself
    QUrl url(QStringLiteral("https://github.com/KuchiSofts/vlc-redesign/discussions/new"));
    const QString body = QStringLiteral(
        "**Name:** \n\n**Website:** \n\n**M3U playlist link:** \n\n**EPG (XMLTV) link:** \n\n"
        "**Languages / countries:** \n\n**Catch-up (how many days back):** \n\n**Films / series (VOD):** \n\n"
        "**Free or paid:** \n\n**Why it belongs in the catalog (and that it is legal):** \n");
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("category"), QStringLiteral("ideas"));
    query.addQueryItem(QStringLiteral("title"), QStringLiteral("IPTV source: "));
    query.addQueryItem(QStringLiteral("body"), body);
    url.setQuery(query);
    return url.toString(QUrl::FullyEncoded);
}

/* Watching */

namespace {
// the address of the channel playing, read by SubtitleFinder on its thread
std::mutex s_tvUrlLock;
QString s_tvUrl;
bool s_live = false;   // (not a programme of its archive)
void setTvUrl(const QString& url, bool live = true)
{
    std::lock_guard<std::mutex> guard(s_tvUrlLock);
    s_tvUrl = url;
    s_live = live;
}
}

bool IptvAddon::isTvUrl(const QString& url)
{
    std::lock_guard<std::mutex> guard(s_tvUrlLock);
    return !s_tvUrl.isEmpty() && QUrl(url) == QUrl(s_tvUrl);
}

bool IptvAddon::isLiveUrl(const QString& url)
{
    const bool tv = isTvUrl(url);
    std::lock_guard<std::mutex> guard(s_tvUrlLock);
    return tv && s_live;
}

void IptvAddon::startMedia(const QString& url, const QString& name, const QStringList& options)
{
    if (!m_intf->p_mainPlaylistController)
        return;
    // the channel alone in the queue, as a TV switches channels; not kept
    // in the history nor in the library (no entry for every channel zapped)
    vlc::playlist::Media media(url, name, { QStringLiteral(":no-save-recentplay") });
    // the playlist's own options (#EXTVLCOPT, its user agent and referrer) come
    // from the provider: added untrusted, so VLC takes only its safe ones (an
    // option like :sout could have written the stream to any file)
    if (media)
        for (const QString& option : options)
            input_item_AddOption(media.raw(), qtu(option), 0);
    m_currentUrl = url;
    // the item itself tells the channel playing from another media
    m_currentMedia.reset(media.raw());
    setTvUrl(url, m_catchup.isEmpty());
    m_switchTime.start();
    if (!m_playing)
    {
        m_playing = true;
        msg_Dbg(m_intf, "Live TV: a channel plays");
        emit playingChanged();
    }
    m_intf->p_mainPlaylistController->clear();
    m_intf->p_mainPlaylistController->append(QVector<vlc::playlist::Media> { media }, true);
}

void IptvAddon::play(const QString& key)
{
    if (key.isEmpty())
        return;
    // the channel asked for: a zap made before the answer goes on from it
    m_pendingKey = key;
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("play") }, { QStringLiteral("key"), key } },
         m_tuneRequests.forNextTune([this, key](const QJsonObject& answer) {
             const QString url = answer.value(QLatin1String("url")).toString();
             if (url.isEmpty())
             {
                 // (the next zap goes on past it)
                 const QString error = answer.value(QLatin1String("error")).toString();
                 emit message(error == kKeystoreClosed ? errorText(error, true) : qtr("This channel cannot be played"));
                 return;
             }
             m_pendingKey.clear();
             QStringList options;
             for (const QJsonValue& o : answer.value(QLatin1String("options")).toArray())
                 options << o.toString();
             if (key != m_currentKey)
                 m_previousKey = m_currentKey;
             m_currentKey = key;
             m_catchup.clear();
             m_intf->mainSettings->setValue(kLastChannel, key);
             m_recent.removeAll(key);
             m_recent.prepend(key);
             while (m_recent.size() > 30)
                 m_recent.removeLast();
             m_intf->mainSettings->setValue(kRecent, m_recent);
             if (m_channelModel->group() == QLatin1String("recent"))
                 m_channelModel->refilter();
             startMedia(url, answer.value(QLatin1String("name")).toString(), options);
             emit currentChannelChanged();
             emit m_channelModel->currentIndexChanged();
             emit m_playerModel->currentIndexChanged();
             m_channelModel->nowNextChanged({});
             m_playerModel->nowNextChanged({});
             emit channelSwitched();
         }));
}

void IptvAddon::playCatchup(const QString& key, qint64 start, qint64 stop, const QString& title)
{
    QJsonObject r;
    r.insert(QLatin1String("op"), QStringLiteral("catchup"));
    r.insert(QLatin1String("key"), key);
    r.insert(QLatin1String("start"), double(start));
    r.insert(QLatin1String("stop"), double(stop));
    m_pendingKey.clear();
    call(r, m_tuneRequests.forNextTune([this, key, start, stop, title](const QJsonObject& answer) {
        const QString url = answer.value(QLatin1String("url")).toString();
        if (url.isEmpty())
        {
            const QString error = answer.value(QLatin1String("error")).toString();
            emit message(error == QLatin1String("too old") ? qtr("This programme is older than the channel's archive")
                         : error == QLatin1String("not yet") ? qtr("This programme has not started yet")
                         : error == kKeystoreClosed ? errorText(error, true)
                                                    : qtr("This channel has no archive: past programmes cannot be played"));
            return;
        }
        QStringList options;
        for (const QJsonValue& o : answer.value(QLatin1String("options")).toArray())
            options << o.toString();
        if (key != m_currentKey)
            m_previousKey = m_currentKey;
        m_currentKey = key;
        m_catchup = QVariantMap { { QStringLiteral("key"), key }, { QStringLiteral("start"), start },
                                  { QStringLiteral("stop"), stop }, { QStringLiteral("title"), title } };
        startMedia(url, title.isEmpty() ? answer.value(QLatin1String("name")).toString()
                                        : answer.value(QLatin1String("name")).toString() + QStringLiteral(" – ") + title,
                   options);
        emit currentChannelChanged();
        emit channelSwitched();
    }));
}

void IptvAddon::playFromStart()
{
    const QVariantMap now = nowNextOf(m_currentKey).value(QStringLiteral("now")).toMap();
    if (now.isEmpty())
    {
        emit message(qtr("The guide does not say what is on"));
        return;
    }
    playCatchup(m_currentKey, now.value(QStringLiteral("start")).toLongLong(),
                now.value(QStringLiteral("stop")).toLongLong(), now.value(QStringLiteral("title")).toString());
}

void IptvAddon::backToLive()
{
    play(m_currentKey);
}

void IptvAddon::zap(int step)
{
    // through the list the channel was chosen in (a group, the favourites),
    // all the channels when it is not in it
    QStringList keys = m_playerModel->keys();
    if (!keys.contains(m_currentKey))
        keys = m_channelModel->keys();
    if (!keys.contains(m_currentKey))
    {
        keys.clear();
        for (const auto& c : std::as_const(m_channels))
            if (!c.adult || m_showAdult)
                keys << c.key;
    }
    if (keys.isEmpty())
        return;
    // presses quicker than the answers each move one channel on
    const QString from = m_pendingKey.isEmpty() ? m_currentKey : m_pendingKey;
    const int i = int(keys.indexOf(from));
    const int next = i < 0 ? 0 : int((i + step + keys.size()) % keys.size());
    play(keys[next]);
}

void IptvAddon::channelUp() { zap(1); }
void IptvAddon::channelDown() { zap(-1); }

void IptvAddon::previousChannel()
{
    if (!m_previousKey.isEmpty() && m_channelIndex.contains(m_previousKey))
        play(m_previousKey);
}

bool IptvAddon::playNumber(int number)
{
    for (const auto& c : std::as_const(m_channels))
        if (c.number == number && (!c.adult || m_showAdult))
        {
            play(c.key);
            return true;
        }
    emit message(qtr("No channel %1").arg(number));
    return false;
}

void IptvAddon::playUrl(const QString& url, const QString& title)
{
    m_tuneRequests.advance();
    m_pendingKey.clear();
    m_catchup.clear();
    startMedia(url, title, {});
    // a film or an episode: no channel, no keys of the TV
    setTvUrl(QString());
    m_currentMedia.reset();
    if (m_playing)
    {
        m_playing = false;
        emit playingChanged();
    }
}

void IptvAddon::checkPlaying()
{
    const PlaylistItem item = m_intf->p_mainPlaylistController->getCurrentItem();
    // (none for a moment while a channel is switched to: nothing changes;
    // none later, the queue was emptied or ended)
    if (!item && m_switchTime.isValid() && m_switchTime.elapsed() < 3000)
        return;
    const bool playing = item && m_currentMedia && item.inputItem() == m_currentMedia.get();
    if (playing != m_playing)
    {
        m_playing = playing;
        msg_Dbg(m_intf, "Live TV: a channel %s", playing ? "plays" : "no longer plays");
        emit playingChanged();
    }
    // another item: a channel all the same (the queue VLC restored at its
    // start, a playlist opened elsewhere)? It is then watched as TV
    if (item && !playing && m_enabled)
    {
        const SharedInputItem media(item.inputItem());
        // (the address as VLC keeps it: the URL classes would re-encode it)
        char* uri = input_item_GetURI(item.inputItem());
        const QString url = uri ? QString::fromUtf8(uri) : QString();
        free(uri);
        call(QJsonObject { { QStringLiteral("op"), QStringLiteral("channelOfUrl") }, { QStringLiteral("url"), url } },
             [this, media, url](const QJsonObject& answer) {
                 const QString key = answer.value(QLatin1String("key")).toString();
                 const PlaylistItem now = m_intf->p_mainPlaylistController->getCurrentItem();
                 if (key.isEmpty() || !now || now.inputItem() != media.get())
                     return;
                 m_currentMedia = media;
                 setTvUrl(url);
                 m_currentKey = key;
                 m_catchup.clear();
                 m_playing = true;
                 msg_Dbg(m_intf, "Live TV: a channel plays");
                 emit playingChanged();
                 emit currentChannelChanged();
                 emit channelSwitched();
             });
    }
}

void IptvAddon::toggleFavorite(const QString& key)
{
    if (m_favoriteSet.contains(key))
    {
        m_favoriteSet.remove(key);
        m_favorites.removeAll(key);
    }
    else
    {
        m_favoriteSet.insert(key);
        m_favorites.append(key);
    }
    saveFavorites();
}

void IptvAddon::saveFavorites()
{
    m_intf->mainSettings->setValue(kFavorites, m_favorites);
    emit favoritesChanged();
    if (m_channelModel->group() == QLatin1String("favorites"))
        m_channelModel->refilter();
    else
        m_channelModel->nowNextChanged({});
    // (the heart of the rows of the list over the video and of the library
    // next to it, too)
    if (m_playerModel->group() == QLatin1String("favorites"))
        m_playerModel->refilter();
    else
        m_playerModel->nowNextChanged({});
    emit currentChannelChanged();
}

/* The guide */

void IptvAddon::programmes(const QStringList& keys, qint64 from, qint64 to, const QJSValue& done)
{
    QJsonObject r;
    r.insert(QLatin1String("op"), QStringLiteral("programmes"));
    r.insert(QLatin1String("keys"), QJsonArray::fromStringList(keys));
    r.insert(QLatin1String("from"), double(from));
    r.insert(QLatin1String("to"), double(to));
    call(r, [this, done](const QJsonObject& answer) {
        callJs(done, answer.value(QLatin1String("programmes")).toObject().toVariantMap());
    });
}

void IptvAddon::description(const QString& key, qint64 start, const QJSValue& done)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("description") }, { QStringLiteral("key"), key },
                       { QStringLiteral("start"), double(start) } },
         [this, done](const QJsonObject& answer) {
             callJs(done, answer.value(QLatin1String("description")).toString());
         });
}

void IptvAddon::library(const QString& id, const QString& kind, const QJSValue& done)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("vod") }, { QStringLiteral("id"), id },
                       { QStringLiteral("kind"), kind } },
         [this, done](const QJsonObject& answer) {
             callJs(done, answer.value(QLatin1String("items")).toArray().toVariantList());
         });
}

void IptvAddon::seriesInfo(const QString& id, const QString& series, const QJSValue& done)
{
    call(QJsonObject { { QStringLiteral("op"), QStringLiteral("seriesInfo") }, { QStringLiteral("id"), id },
                       { QStringLiteral("series"), series } },
         [this, done](const QJsonObject& answer) { callJs(done, answer.toVariantMap()); });
}

/* Reminders */

void IptvAddon::addReminder(const QString& key, qint64 start, const QString& title)
{
    if (hasReminder(key, start))
        return;
    const int i = m_channelIndex.value(key, -1);
    m_reminders.append(QVariantMap { { QStringLiteral("key"), key }, { QStringLiteral("start"), start },
                                     { QStringLiteral("title"), title },
                                     { QStringLiteral("channel"), i >= 0 ? m_channels[i].name : QString() } });
    m_intf->mainSettings->setValue(kReminders, QJsonDocument(QJsonArray::fromVariantList(m_reminders)).toJson(QJsonDocument::Compact));
    emit remindersChanged();
}

void IptvAddon::removeReminder(const QString& key, qint64 start)
{
    for (int i = 0; i < m_reminders.size(); ++i)
    {
        const QVariantMap r = m_reminders[i].toMap();
        if (r.value(QStringLiteral("key")).toString() == key && r.value(QStringLiteral("start")).toLongLong() == start)
        {
            m_reminders.removeAt(i);
            break;
        }
    }
    m_intf->mainSettings->setValue(kReminders, QJsonDocument(QJsonArray::fromVariantList(m_reminders)).toJson(QJsonDocument::Compact));
    emit remindersChanged();
}

bool IptvAddon::hasReminder(const QString& key, qint64 start) const
{
    return std::any_of(m_reminders.cbegin(), m_reminders.cend(), [&](const QVariant& v) {
        const QVariantMap r = v.toMap();
        return r.value(QStringLiteral("key")).toString() == key && r.value(QStringLiteral("start")).toLongLong() == start;
    });
}

void IptvAddon::checkReminders()
{
    // a minute before the start; the ones missed (VLC was closed) go quietly
    QVariantList due;
    bool removed = false;
    for (int i = int(m_reminders.size()) - 1; i >= 0; --i)
    {
        const QVariantMap r = m_reminders[i].toMap();
        const qint64 start = r.value(QStringLiteral("start")).toLongLong();
        if (start - 60 <= m_now)
        {
            if (m_now - start < 600)
                due.prepend(r);
            m_reminders.removeAt(i);
            removed = true;
        }
    }
    // (nothing past: nothing saved; counting the saved text's "{" counted the
    // ones of a title too, and saved the list every 30 seconds)
    if (!removed)
        return;
    m_intf->mainSettings->setValue(kReminders, QJsonDocument(QJsonArray::fromVariantList(m_reminders)).toJson(QJsonDocument::Compact));
    emit remindersChanged();
    for (const QVariant& r : std::as_const(due))
        emit reminderDue(r.toMap());
}

/* Texts */

QString IptvAddon::timeText(qint64 secs) const
{
    return QLocale().toString(QDateTime::fromSecsSinceEpoch(secs).time(), QLocale::ShortFormat);
}

QString IptvAddon::durationText(qint64 secs) const
{
    const qint64 minutes = qMax<qint64>(0, (secs + 59) / 60);
    if (minutes < 60)
        return qtr("%1 min", "%1 min", int(minutes)).arg(minutes);
    const qint64 hours = minutes / 60;
    const qint64 rest = minutes % 60;
    return rest == 0 ? qtr("%1 h", "%1 h", int(hours)).arg(hours) : qtr("%1 h %2 min").arg(hours).arg(rest);
}

QString IptvAddon::dayText(qint64 secs) const
{
    const QDate day = QDateTime::fromSecsSinceEpoch(secs).date();
    const QDate today = QDate::currentDate();
    if (day == today)
        return qtr("Today");
    if (day == today.addDays(1))
        return qtr("Tomorrow");
    if (day == today.addDays(-1))
        return qtr("Yesterday");
    return QLocale().toString(day, QStringLiteral("ddd d MMM"));
}

/* Logos */

namespace {

class LogoResponse : public QQuickImageResponse
{
public:
    void finish(const QImage& image, const QString& error)
    {
        m_image = image;
        m_error = error;
        emit finished();
    }
    QQuickTextureFactory* textureFactory() const override
    {
        return m_image.isNull() ? nullptr : QQuickTextureFactory::textureFactoryForImage(m_image);
    }
    QString errorString() const override { return m_error; }

private:
    QImage m_image;
    QString m_error;
};

}

QQuickImageResponse* IptvLogoProvider::requestImageResponse(const QString& id, const QSize& requestedSize)
{
    auto* response = new LogoResponse;
    const QString url = QUrl::fromPercentEncoding(id.toLatin1());
    std::shared_ptr<IptvBridge> bridge = m_bridge;
    m_pool.start([response, url, requestedSize, bridge]() {
        const QJsonObject answer = bridge->call(QJsonObject { { QStringLiteral("op"), QStringLiteral("logo") },
                                                              { QStringLiteral("url"), url } });
        const QString path = answer.value(QLatin1String("path")).toString();
        QImage image;
        if (!path.isEmpty())
        {
            QImageReader reader(path);
            if (ImageHelper::isRaster(reader))
            {
                reader.setAutoTransform(true);
                const QSize size = reader.size();
                // the size shown, the logo's proportions kept
                if (requestedSize.isValid() && size.isValid())
                    reader.setScaledSize(size.scaled(requestedSize, Qt::KeepAspectRatio));
                image = reader.read();
            }
        }
        // A channel without a logo (or one that can't be fetched) is no
        // error: an empty pixel, and TvLogo shows the initials (an error
        // string put a warning in the log for every such channel)
        if (image.isNull())
        {
            image = QImage(1, 1, QImage::Format_ARGB32_Premultiplied);
            image.fill(Qt::transparent);
        }
        response->finish(image, QString());
    });
    return response;
}
