/* Copyright (C) 2026 VLC authors and VideoLAN. GPL version 2 or later.
 *
 * Live TV: the service (modules/misc/iptv/service.cpp) with a host that
 * plays the network: the most each download may keep, a job that throws,
 * thousands of entries of one name, the back-off of failed refreshes, answers
 * cut short never replacing the ones kept, files written by several threads
 * at once, the automatic guide not undoing a removal made while it looked,
 * the sources removed, the programmes of a list whose ends are not in order,
 * and the tuners asked once each. On Linux, from the root of the tree:
 *   g++ -std=c++17 -O1 -Wall -Wextra -fPIC -DHAVE_ZLIB -DHAVE_GCRYPT -I. $(pkg-config --cflags Qt6Core libgcrypt) \
 *       extras/juxtopposed/iptv-service.cpp modules/misc/iptv/service.cpp modules/misc/iptv/servers.cpp \
 *       modules/misc/iptv/autoguide.cpp modules/misc/iptv/playlist.cpp modules/misc/iptv/guide.cpp \
 *       modules/misc/iptv/xtream.cpp $(pkg-config --libs Qt6Core libgcrypt) -lz -o iptv-service && ./iptv-service
 */
#include "modules/misc/iptv/seal.hpp"
#include "modules/misc/iptv/servers.hpp"
#include "modules/misc/iptv/service.hpp"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSet>
#include <QTemporaryDir>
#include <QTimeZone>
#include <QUrl>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <thread>
#include <zlib.h>

static std::atomic<int> checks { 0 };
static std::atomic<int> failures { 0 };
#define CHECK(condition) do { ++checks; if (!(condition)) { \
    std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); ++failures; } } while (0)

namespace {

using iptv::Datagram;
using iptv::HttpCall;
using iptv::HttpReply;

bool writeFile(const QString& path, const QByteArray& data)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

// The network, as each test wants it (its functions may be called from
// several threads at once)
class FakeHost : public iptv::Host
{
public:
    std::function<bool(const QString& url, const QString& path)> onDownload;
    std::function<QByteArray(const QString& url)> onFetch;
    std::function<HttpReply(const HttpCall&)> onCall;
    std::function<QVector<Datagram>(quint16 port)> onBroadcast;

    // a download that fails as VLC's host fails it (its idle time passed:
    // "no answer"), the error for a URL, or none
    std::function<QString(const QString& url)> downloadError;

    struct Download
    {
        QString url;
        qint64 limit;
        int idleSecs;
    };

    bool download(const QString& url, const QString& path, QString* error, qint64 limit, int idleSecs,
                  const std::function<void(qint64, qint64)>&) override
    {
        {
            std::lock_guard<std::mutex> guard(m_lock);
            m_downloads.append({ url, limit, idleSecs });
        }
        const QString failure = downloadError ? downloadError(url) : QString();
        if (!failure.isEmpty())
        {
            if (error)
                *error = failure;
            return false;
        }
        if (onDownload && onDownload(url, path))
            return true;
        if (error)
            *error = QStringLiteral("none here");
        return false;
    }
    QByteArray fetch(const QString& url, QString* error, qint64 limit, int idleSecs,
                     const std::function<void(qint64, qint64)>& progress) override
    {
        {
            std::lock_guard<std::mutex> guard(m_lock);
            m_fetches << url;
            m_fetchIdle << idleSecs;
        }
        const QByteArray answer = onFetch ? onFetch(url) : QByteArray();
        // (a list is read into memory: what a test's onDownload saves)
        if (answer.isEmpty() && (onDownload || downloadError))
        {
            const QTemporaryDir tmp;
            QFile file(tmp.filePath(QStringLiteral("list")));
            return download(url, file.fileName(), error, limit, idleSecs, progress) && file.open(QIODevice::ReadOnly) ? file.readAll()
                                                                                                                       : QByteArray();
        }
        if (answer.isEmpty() && error)
            *error = QStringLiteral("none here");
        return answer;
    }

    // The keystore: its secrets by id, none when absent; each call kept
    // with its thread and whether the service's lock was free then
    bool hasKeystore = false;
    std::atomic<bool> refusesStores { false };
    // its entries are there, not given (a keyring's prompt cancelled)
    std::atomic<bool> locked { false };
    // before a secret is stored (out of the locks)
    std::function<void(const QString& id)> onStore;
    struct SecretCall
    {
        QString op;
        QString id;
        QByteArray data;
        std::thread::id thread;
        bool lockFree;
    };
    // the service the lock is probed of (set once it is made)
    std::atomic<iptv::Service*> probed { nullptr };
    // the reads of the keystore wait until opened (a keyring to unlock)
    void holdKeystore()
    {
        std::lock_guard<std::mutex> guard(m_gateLock);
        m_keystoreHeld = true;
    }
    void openKeystore()
    {
        std::lock_guard<std::mutex> guard(m_gateLock);
        m_keystoreHeld = false;
        m_gate.notify_all();
    }

    // (KWallet: one that did not open is no keystore)
    bool isWallet = false;
    bool canStoreSecrets() override { return hasKeystore && !(isWallet && locked); }
    Stored storeSecret(const QString& id, const QByteArray& secret) override
    {
        recordSecret(QStringLiteral("store"), id, secret);
        if (onStore)
            onStore(id);
        std::lock_guard<std::mutex> guard(m_lock);
        if (!hasKeystore || refusesStores)
            return hasKeystore ? Stored::Refused : Stored::NoKeystore;
        m_keystore.insert(id, secret);
        return Stored::Yes;
    }
    QJsonObject secretOf(const QString& id)
    {
        std::lock_guard<std::mutex> guard(m_lock);
        return QJsonDocument::fromJson(m_keystore.value(id)).object();
    }
    Secrets loadSecret(const QString& id, QByteArray* secret, bool again) override
    {
        {
            // (3 s at most: a service that read it as it was made fails the
            // test rather than hang it)
            std::unique_lock<std::mutex> guard(m_gateLock);
            m_gate.wait_for(guard, std::chrono::seconds(3), [this]() { return !m_keystoreHeld; });
        }
        recordSecret(again ? QStringLiteral("again") : QStringLiteral("load"), id, {});
        std::lock_guard<std::mutex> guard(m_lock);
        if (!hasKeystore || (locked && m_keystore.contains(id)))
            return Secrets::Locked;
        *secret = m_keystore.value(id);
        return m_keystore.contains(id) ? Secrets::Read : Secrets::Missing;
    }
    void removeSecret(const QString& id) override
    {
        recordSecret(QStringLiteral("remove"), id, {});
        std::lock_guard<std::mutex> guard(m_lock);
        m_keystore.remove(id);
    }
    void putSecret(const QString& id, const QByteArray& secret)
    {
        std::lock_guard<std::mutex> guard(m_lock);
        m_keystore.insert(id, secret);
    }
    QVector<SecretCall> secretCalls(const QString& op = QString())
    {
        std::lock_guard<std::mutex> guard(m_lock);
        QVector<SecretCall> out;
        for (const SecretCall& c : std::as_const(m_secretCalls))
            if (op.isEmpty() || c.op == op)
                out.append(c);
        return out;
    }
    QList<int> fetchIdle()
    {
        std::lock_guard<std::mutex> guard(m_lock);
        return m_fetchIdle;
    }
    // (before the service goes: the probes ask it)
    void joinProbes()
    {
        std::vector<std::thread> probes;
        {
            std::lock_guard<std::mutex> guard(m_lock);
            probes.swap(m_probes);
        }
        for (std::thread& t : probes)
            t.join();
    }
    void notify(const QJsonObject&) override {}
    void log(const QString& message) override
    {
        std::lock_guard<std::mutex> guard(m_lock);
        m_logs << message;
    }
    void debug(const QString&) override {}
    void enterWorker() override {}
    void killWorker() override {}
    HttpReply call(const HttpCall& request) override
    {
        {
            std::lock_guard<std::mutex> guard(m_lock);
            m_calls.append(request);
        }
        return onCall ? onCall(request) : HttpReply();
    }
    QVector<Datagram> broadcast(quint16 port, const QByteArray&, int, const QString&) override
    {
        return onBroadcast ? onBroadcast(port) : QVector<Datagram>();
    }
    QString deviceId() override { return QStringLiteral("test"); }

    QVector<Download> downloads()
    {
        std::lock_guard<std::mutex> guard(m_lock);
        return m_downloads;
    }
    qint64 limitOf(const QString& part)
    {
        for (const Download& d : downloads())
            if (d.url.contains(part))
                return d.limit;
        return -1;
    }
    int idleOf(const QString& part)
    {
        for (const Download& d : downloads())
            if (d.url.contains(part))
                return d.idleSecs;
        return -1;
    }
    int downloadsOf(const QString& part)
    {
        int n = 0;
        for (const Download& d : downloads())
            n += d.url.contains(part) ? 1 : 0;
        return n;
    }
    int fetchesOf(const QString& part)
    {
        std::lock_guard<std::mutex> guard(m_lock);
        int n = 0;
        for (const QString& url : std::as_const(m_fetches))
            n += url.contains(part) ? 1 : 0;
        return n;
    }
    QVector<HttpCall> calls()
    {
        std::lock_guard<std::mutex> guard(m_lock);
        return m_calls;
    }
    QStringList logs()
    {
        std::lock_guard<std::mutex> guard(m_lock);
        return m_logs;
    }

private:
    // Whether the service's lock is free: a request that takes it, from
    // another thread, answered within half a second (it waits for us when
    // the thread calling us holds it)
    bool lockFree()
    {
        iptv::Service* const service = probed.load();
        if (!service)
            return true;
        auto done = std::make_shared<std::atomic<bool>>(false);
        std::thread probe([service, done]() {
            service->request(QJsonObject { { QStringLiteral("op"), QStringLiteral("status") } });
            done->store(true);
        });
        for (int i = 0; i < 50 && !done->load(); ++i)
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        const bool free = done->load();
        std::lock_guard<std::mutex> guard(m_lock);
        m_probes.push_back(std::move(probe));
        return free;
    }
    void recordSecret(const QString& op, const QString& id, const QByteArray& data)
    {
        const bool free = lockFree();
        std::lock_guard<std::mutex> guard(m_lock);
        m_secretCalls.append({ op, id, data, std::this_thread::get_id(), free });
    }

    std::mutex m_lock;
    QVector<Download> m_downloads;
    QStringList m_fetches;
    QList<int> m_fetchIdle;
    QVector<HttpCall> m_calls;
    QStringList m_logs;
    QHash<QString, QByteArray> m_keystore;
    QVector<SecretCall> m_secretCalls;
    std::vector<std::thread> m_probes;
    std::mutex m_gateLock;
    std::condition_variable m_gate;
    bool m_keystoreHeld = false;
};

bool waitFor(const std::function<bool()>& done, int ms = 10000)
{
    for (int waited = 0; waited < ms; waited += 10)
    {
        if (done())
            return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return done();
}

// (the key of a list a source has already: none is made, nor stored)
const QByteArray kSeal = "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA=";
const QByteArray kCatalog = R"({"version":1,"updated":"2026-01-01","sources":[
    {"id":"epg-gb","kind":"epg","url":"https://iptv-epg.org/files/epg-gb.xml.gz","countries":["GB"]}]})";

struct Tv
{
    FakeHost& host;
    QString dir;
    std::shared_ptr<iptv::Service> service;

    Tv(FakeHost& h, const QString& d)
        : host(h), dir(d), service(std::make_shared<iptv::Service>(h, d + QStringLiteral("/data"), d + QStringLiteral("/cache"), kCatalog))
    {
        ask({ { QStringLiteral("op"), QStringLiteral("start") } });
    }
    // (its worker still busy: let go of, as the module does, never destroyed
    // under it. A minute: 30,000 channels on a busy machine take more than
    // the module's 5 seconds, and the host of the test is gone after it)
    ~Tv()
    {
        const bool stopped = service->waitStopped(60000);
        CHECK(stopped);
        if (!stopped)
            new std::shared_ptr<iptv::Service>(service);
    }

    QJsonObject ask(const QJsonObject& r) { return service->request(r); }
    QString add(const QJsonObject& source)
    {
        return ask({ { QStringLiteral("op"), QStringLiteral("addSource") }, { QStringLiteral("source"), source } })
            .value(QLatin1String("id")).toString();
    }
    QJsonArray channels()
    {
        return ask({ { QStringLiteral("op"), QStringLiteral("channels") } }).value(QLatin1String("channels")).toArray();
    }
    QJsonObject status(const QString& id)
    {
        for (const QJsonValue& v : ask({ { QStringLiteral("op"), QStringLiteral("status") } })
                                       .value(QLatin1String("sources")).toArray())
            if (v.toObject().value(QLatin1String("id")).toString() == id)
                return v.toObject();
        return {};
    }
    QString sourceDir(const QString& id) const { return dir + QStringLiteral("/cache/sources/") + id; }
};

QJsonObject m3uSource(const QString& url = QStringLiteral("https://lists.example/list.m3u"))
{
    return { { QStringLiteral("kind"), QStringLiteral("m3u") }, { QStringLiteral("url"), url } };
}

QJsonObject opOf(const char* op, const char* id, const QJsonObject& more = {})
{
    QJsonObject r = more;
    r.insert(QLatin1String("op"), QLatin1String(op));
    r.insert(QLatin1String("id"), QLatin1String(id));
    return r;
}

QJsonObject updateOf(const char* id, const QJsonObject& source)
{
    return opOf("updateSource", id, { { QStringLiteral("source"), source } });
}

QByteArray fileOf(const QString& path)
{
    QFile file(path);
    CHECK(file.open(QIODevice::ReadOnly));
    return file.readAll();
}

QByteArray xmltvTime(qint64 secs)
{
    return QDateTime::fromSecsSinceEpoch(secs, QTimeZone::utc()).toString(QStringLiteral("yyyyMMddHHmmss")).toLatin1()
           + " +0000";
}

// 1: each download asked to keep its most: a playlist, a guide, a logo
void testLimits(const QString& dir)
{
    FakeHost host;
    host.onDownload = [](const QString& url, const QString& path) {
        if (!url.endsWith(QLatin1String("/list.m3u")))
            return false;
        return writeFile(path, "#EXTM3U url-tvg=\"https://epg.example/g.xml\"\n"
                               "#EXTINF:-1 tvg-id=\"a.uk\" tvg-logo=\"https://logo.example/a.png\",A\nhttp://s/a\n");
    };
    Tv tv(host, dir);
    tv.add(m3uSource());
    CHECK(waitFor([&]() { return host.limitOf(QStringLiteral("epg.example/g.xml")) >= 0; }));
    tv.ask({ { QStringLiteral("op"), QStringLiteral("logo") }, { QStringLiteral("url"), QStringLiteral("https://logo.example/a.png") } });
    CHECK(host.limitOf(QStringLiteral("/list.m3u")) == iptv::kPlaylistMaxBytes);
    CHECK(host.limitOf(QStringLiteral("epg.example/g.xml")) == iptv::kGuideMaxBytes);
    CHECK(host.limitOf(QStringLiteral("logo.example/a.png")) == iptv::kLogoMaxBytes);
    CHECK(iptv::kPlaylistMaxBytes == 512LL << 20 && iptv::kGuideMaxBytes == 2LL << 30
          && iptv::kLogoMaxBytes == 2LL << 20);
    // (b) and the silence each waits for at most: 30 s, a logo 15 s
    CHECK(host.idleOf(QStringLiteral("/list.m3u")) == iptv::kIdleSecs);
    CHECK(host.idleOf(QStringLiteral("epg.example/g.xml")) == iptv::kIdleSecs);
    CHECK(host.idleOf(QStringLiteral("logo.example/a.png")) == iptv::kLogoIdleSecs);
    CHECK(iptv::kIdleSecs == 30 && iptv::kLogoIdleSecs == 15);
}

// (b) a download that stalls, stopped by VLC's host ("no answer"): the
// channels and the playlist kept stay, the source waits longer each time
void testNoAnswer(const QString& dir)
{
    const QByteArray m3u = "#EXTM3U\n#EXTINF:-1,A\nhttp://s/a\n#EXTINF:-1,B\nhttp://s/b\n";
    FakeHost host;
    std::atomic<bool> stalls { false };
    host.onDownload = [&](const QString& url, const QString& path) {
        return url.endsWith(QLatin1String("/list.m3u")) && writeFile(path, m3u);
    };
    host.downloadError = [&](const QString& url) {
        return stalls && url.endsWith(QLatin1String("/list.m3u")) ? QStringLiteral("no answer") : QString();
    };
    Tv tv(host, dir);
    const QString id = tv.add(m3uSource());
    CHECK(waitFor([&]() { return tv.channels().size() == 2; }));
    CHECK(waitFor([&]() { return !tv.status(id).value(QLatin1String("busy")).toBool(); }));
    CHECK(tv.status(id).value(QLatin1String("failures")).toInt() == 0);
    stalls = true;
    for (int round = 1; round <= 2; ++round)
    {
        const int before = host.downloadsOf(QStringLiteral("/list.m3u"));
        tv.ask({ { QStringLiteral("op"), QStringLiteral("refresh") }, { QStringLiteral("id"), id } });
        CHECK(waitFor([&]() { return host.downloadsOf(QStringLiteral("/list.m3u")) > before; }));
        CHECK(waitFor([&]() {
            const QJsonObject s = tv.status(id);
            return !s.value(QLatin1String("busy")).toBool() && s.value(QLatin1String("failures")).toInt() == round;
        }));
        const QJsonObject s = tv.status(id);
        CHECK(s.value(QLatin1String("error")).toString() == QStringLiteral("no answer"));
        CHECK(tv.channels().size() == 2);
        QFile kept(tv.sourceDir(id) + QStringLiteral("/playlist.m3u"));
        CHECK(kept.open(QIODevice::ReadOnly) && kept.readAll() == m3u);
    }
    // (the log says why and when again, with the host only)
    const QStringList said = host.logs().filter(QStringLiteral("could not be refreshed"));
    CHECK(said.size() == 2);
    CHECK(said.value(0) == QStringLiteral("Live TV: lists.example could not be refreshed (no answer), again in 15 min"));
    CHECK(said.value(1).endsWith(QStringLiteral("again in 30 min")));
    // and the next refresh by itself: not before then
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    CHECK(!iptv::refreshDue(now + 60, 1, now, 2, 24));
    CHECK(iptv::refreshDue(now + 1800, 1, now, 2, 24));
}

// (d) the keystore: read on the worker after the start, never as the
// service is made (the interface's thread: a locked keyring's prompt froze
// it) nor with the service's lock held; a change stores the secrets of its
// source alone, out of the lock; what changes no secret stores none
void testKeystore(const QString& dir)
{
    QDir().mkpath(dir + QStringLiteral("/data"));
    CHECK(writeFile(dir + QStringLiteral("/data/sources.json"), R"({"version":1,"sources":[
        {"id":"s1","kind":"m3u","name":"One","keystore":true},
        {"id":"s2","kind":"xtream","name":"Two","server":"http://panel.example","username":"me","keystore":true},
        {"id":"s3","kind":"m3u","name":"Three","keystore":true}],"options":{"catalogChecked":0}})"));
    FakeHost host;
    host.hasKeystore = true;
    host.putSecret(QStringLiteral("s1"), R"({"url":"https://lists.example/1.m3u?token=t1","password":"","key":"","seal":")" + kSeal + R"("})");
    host.putSecret(QStringLiteral("s2"), R"({"url":"","password":"p2","key":""})");
    host.putSecret(QStringLiteral("s3"), R"({"url":"https://lists.example/3.m3u?token=t3","password":"","key":"","seal":")" + kSeal + R"("})");
    host.onDownload = [](const QString& url, const QString& path) {
        return url.contains(QLatin1String("lists.example")) && writeFile(path, "#EXTM3U\n#EXTINF:-1,A\nhttp://s/a\n");
    };
    host.holdKeystore();
    const std::thread::id caller = std::this_thread::get_id();
    QElapsedTimer took;
    took.start();
    {
        Tv tv(host, dir);
        // made at once, nothing read of the keystore yet (it was, here, on
        // the thread that makes the service)
        CHECK(took.elapsed() < 2000);
        CHECK(host.secretCalls(QStringLiteral("load")).isEmpty());
        host.probed = tv.service.get();
        // answered meanwhile; what needs a secret waits for it
        CHECK(tv.status(QStringLiteral("s1")).value(QLatin1String("name")).toString() == QStringLiteral("One"));
        QJsonObject got;
        std::thread asking([&]() {
            got = tv.ask({ { QStringLiteral("op"), QStringLiteral("getSource") }, { QStringLiteral("id"), QStringLiteral("s1") } });
        });
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        host.openKeystore();
        asking.join();
        CHECK(got.value(QLatin1String("source")).toObject().value(QLatin1String("url")).toString()
              == QStringLiteral("https://lists.example/1.m3u?token=t1"));
        CHECK(waitFor([&]() { return host.secretCalls(QStringLiteral("load")).size() == 3; }));
        for (const FakeHost::SecretCall& c : host.secretCalls(QStringLiteral("load")))
        {
            CHECK(c.thread != caller);
            CHECK(c.lockFree);
        }
        CHECK(waitFor([&]() { return tv.channels().size() == 2; }));
        // one source changed: a guide of its own (its password left empty:
        // the one kept)
        QJsonObject two { { QStringLiteral("kind"), QStringLiteral("xtream") }, { QStringLiteral("name"), QStringLiteral("Two") },
                          { QStringLiteral("server"), QStringLiteral("http://panel.example") }, { QStringLiteral("username"), QStringLiteral("me") },
                          { QStringLiteral("epg"), QJsonArray { QStringLiteral("https://epg.example/2.xml?token=t2") } } };
        tv.ask(updateOf("s2", two));
        QVector<FakeHost::SecretCall> stores = host.secretCalls(QStringLiteral("store"));
        CHECK(stores.size() == 1);
        CHECK(stores.value(0).id == QStringLiteral("s2") && stores.value(0).lockFree);
        CHECK(QJsonDocument::fromJson(stores.value(0).data).object().value(QLatin1String("password")).toString()
              == QStringLiteral("p2"));
        // what changes no secret stores none: its name, its order, on or
        // off, the automatic guide, the catalog's date
        two.insert(QStringLiteral("name"), QStringLiteral("Two again"));
        tv.ask(updateOf("s2", two));
        tv.ask({ { QStringLiteral("op"), QStringLiteral("enableSource") }, { QStringLiteral("id"), QStringLiteral("s3") },
                 { QStringLiteral("enabled"), false } });
        tv.ask({ { QStringLiteral("op"), QStringLiteral("moveSource") }, { QStringLiteral("id"), QStringLiteral("s1") },
                 { QStringLiteral("index"), 2 } });
        tv.ask({ { QStringLiteral("op"), QStringLiteral("removeAutoGuide") }, { QStringLiteral("id"), QStringLiteral("s1") } });
        tv.ask({ { QStringLiteral("op"), QStringLiteral("catalog") } });
        CHECK(waitFor([&]() { return host.fetchesOf(QStringLiteral("/catalog.json")) >= 1; }));
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        CHECK(host.secretCalls(QStringLiteral("store")).size() == 1);
        // the file: no secret in it, each source's in the keystore
        QFile file(dir + QStringLiteral("/data/sources.json"));
        CHECK(file.open(QIODevice::ReadOnly));
        const QByteArray saved = file.readAll();
        CHECK(!saved.contains("token=t") && !saved.contains("\"p2\""));
        CHECK(saved.count("\"keystore\": true") == 3);
        CHECK(saved.contains("Two again"));
        // signing out: its secrets stored again (forgotten), out of the lock
        tv.ask({ { QStringLiteral("op"), QStringLiteral("signOut") }, { QStringLiteral("id"), QStringLiteral("s2") } });
        stores = host.secretCalls(QStringLiteral("store"));
        CHECK(stores.size() == 2 && stores.value(1).id == QStringLiteral("s2") && stores.value(1).lockFree);
        CHECK(QJsonDocument::fromJson(stores.value(1).data).object().value(QLatin1String("password")).toString().isEmpty());
        // removed: its secrets too
        tv.ask({ { QStringLiteral("op"), QStringLiteral("removeSource") }, { QStringLiteral("id"), QStringLiteral("s1") } });
        const QVector<FakeHost::SecretCall> removes = host.secretCalls(QStringLiteral("remove"));
        CHECK(removes.size() == 1 && removes.value(0).id == QStringLiteral("s1") && removes.value(0).lockFree);
        host.probed = nullptr;
        host.joinProbes();
    }
    // no keystore: a new source's secrets in the file, as before
    FakeHost bare;
    const QString dir2 = dir + QStringLiteral("-bare");
    Tv tv(bare, dir2);
    tv.add(m3uSource(QStringLiteral("https://lists.example/x.m3u?token=secret2")));
    CHECK(bare.secretCalls(QStringLiteral("store")).size() == 1);
    QFile file(dir2 + QStringLiteral("/data/sources.json"));
    CHECK(file.open(QIODevice::ReadOnly));
    const QByteArray saved = file.readAll();
    CHECK(saved.contains("token=secret2") && !saved.contains("\"keystore\": true"));
    // (and the dialog doesn't say they are in it)
    const auto kept = [](Tv& of) {
        return of.ask({ { QStringLiteral("op"), QStringLiteral("keystore") } }).value(QLatin1String("keystore"));
    };
    CHECK(kept(tv) == QJsonValue(false));
    bare.hasKeystore = true;
    CHECK(kept(tv) == QJsonValue(true));
}

// The files kept that have one of these in them, as it is or as VLC may write
// it: for an address, in base64 (Basic), as a QDataStream writes a QString
QStringList filesWith(const QString& dir, const QByteArrayList& secrets)
{
    QStringList found;
    int files = 0;
    QDirIterator it(dir, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext())
    {
        QFile file(it.next());
        CHECK(file.open(QIODevice::ReadOnly));
        const QByteArray data = file.readAll();
        ++files;
        for (const QByteArray& secret : secrets)
        {
            QByteArray wide;
            for (const char c : secret)
                wide.append('\0').append(c);
            for (const QByteArray& form : { secret, secret.toPercentEncoding(), secret.toPercentEncoding("+"), ("me:" + secret).toBase64(), wide })
                if (data.contains(form))
                {
                    found << QDir(dir).relativeFilePath(file.fileName()) + QStringLiteral(": ") + QString::fromUtf8(form);
                    break;
                }
        }
    }
    CHECK(files > 0);
    for (const QString& f : std::as_const(found))
        std::printf("kept in clear: %s\n", qPrintable(f));
    return found;
}

QByteArray answerOf(const QString& fixtures, const QString& name)
{
    QFile file(fixtures + QStringLiteral("/iptv-servers/") + name + QStringLiteral(".json"));
    CHECK(file.open(QIODevice::ReadOnly));
    return file.readAll();
}

// No password, token, key or session of any kind of source is kept on the
// disk in clear, a guide turned off included; it plays with them all the
// same, after a restart too; nothing is kept of an account signed out of.
// (A provider's own playlist is kept as it is: this one has no token in it)
void testNoSecretKept(const QString& dir, const QString& fixtures)
{
    const QString password = QStringLiteral("s3cret+pw/1");
    const QByteArrayList secrets = { password.toUtf8(), "t0ken-1234", "made-up-access-token", "made-up-sid", "made-up-token-0001",
                                     "made-up-device-auth", iptv::servers::sdPasswordHash(password).toUtf8() };
    FakeHost host;
    host.hasKeystore = true;
    host.onFetch = [](const QString& url) -> QByteArray {
        if (url.contains(QLatin1String("action=get_live_streams")))
            return R"([{"stream_id":1,"name":"One","category_id":"3"}])";
        if (url.contains(QLatin1String("action=")))
            return "[]";
        return url.contains(QLatin1String("/player_api.php"))
                   ? R"({"user_info":{"username":"me","password":"s3cret+pw/1","auth":1,"status":"Active","exp_date":"1893456000"},"server_info":{}})"
                   : "";
    };
    const QByteArray list = "#EXTM3U\n#EXTINF:-1,Two\nhttp://tv.example:9981/stream/channelid/2\n";
    host.onDownload = [](const QString& url, const QString& path) {
        return url.contains(QLatin1String("epg.example")) && writeFile(path, "<tv></tv>");
    };
    host.onCall = [&](const HttpCall& c) {
        const QList<QPair<QString, QByteArray>> answers = {
            { QStringLiteral("lists.example"), list }, { QStringLiteral("/playlist/"), list }, { QStringLiteral("/channels.m3u"), list },
            { QStringLiteral("/xmltv"), "<tv></tv>" },
            { QStringLiteral("/AuthenticateByName"), answerOf(fixtures, QStringLiteral("jellyfin-login")) },
            { QStringLiteral("/PlaybackInfo"), answerOf(fixtures, QStringLiteral("jellyfin-playbackinfo-transcode")) },
            { QStringLiteral("/LiveTv/Channels"), answerOf(fixtures, QStringLiteral("jellyfin-channels")) },
            { QStringLiteral("/LiveTv/Programs"), answerOf(fixtures, QStringLiteral("jellyfin-programs")) },
            { QStringLiteral("session.initiate"), answerOf(fixtures, QStringLiteral("nextpvr-initiate")) },
            { QStringLiteral("session.login"), answerOf(fixtures, QStringLiteral("nextpvr-login-ok")) },
            { QStringLiteral("channel.list&"), answerOf(fixtures, QStringLiteral("nextpvr-channels")) },
            { QStringLiteral("channel.listings"), answerOf(fixtures, QStringLiteral("nextpvr-listings")) },
            { QStringLiteral("/discover.json"), answerOf(fixtures, QStringLiteral("hdhr-discover")) },
            { QStringLiteral("/lineup.json"), answerOf(fixtures, QStringLiteral("hdhr-lineup")) },
            { QStringLiteral("hdhomerun.com"), answerOf(fixtures, QStringLiteral("hdhr-guide")) },
            { QStringLiteral("/20141201/token"), answerOf(fixtures, QStringLiteral("sd-token-ok")) },
            { QStringLiteral("/20141201/lineups/"), answerOf(fixtures, QStringLiteral("sd-lineup")) },
            { QStringLiteral("/20141201/lineups"), answerOf(fixtures, QStringLiteral("sd-lineups")) },
            { QStringLiteral("/20141201/schedules"), answerOf(fixtures, QStringLiteral("sd-schedules")) },
            { QStringLiteral("/20141201/programs"), answerOf(fixtures, QStringLiteral("sd-programs")) } };
        HttpReply reply;
        for (const auto& [part, body] : answers)
            if (reply.status == 0 && c.url.contains(part))
            {
                reply.status = 200;
                reply.body = body;
            }
        return reply;
    };
    const auto op = [](const char* name, const QString& id) {
        return QJsonObject { { QStringLiteral("op"), QLatin1String(name) }, { QStringLiteral("id"), id } };
    };
    // what the channel plays with has its secret (none: no login of its own)
    struct Kind { const char* name; const char* plays; };
    for (const Kind& kind : { Kind { "m3u", "" }, Kind { "xtream", "s3cret%2Bpw%2F1" }, Kind { "tvheadend", "s3cret+pw%2F1" },
                              Kind { "jellyfin", "made-up-access-token" }, Kind { "emby", "made-up-access-token" },
                              Kind { "nextpvr", "made-up-sid" }, Kind { "channels", "" }, Kind { "hdhomerun", "" },
                              Kind { "schedulesdirect", nullptr } })
    {
        const QString name = QLatin1String(kind.name), d = dir + u'/' + name;
        QString id, off;
        for (const bool restarted : { false, true })
        {
            Tv tv(host, d);
            if (!restarted)
                id = tv.add({ { QStringLiteral("kind"), name }, { QStringLiteral("url"), QStringLiteral("https://lists.example/list.m3u?token=t0ken-1234") },
                              { QStringLiteral("server"), QStringLiteral("http://gate:t0ken-1234@tv.example:9981/get.php?key=t0ken-1234") },
                              { QStringLiteral("username"), QStringLiteral("me") }, { QStringLiteral("password"), password },
                              { QStringLiteral("key"), QStringLiteral("t0ken-1234") },
                              { QStringLiteral("epg"), QJsonArray { QStringLiteral("https://epg.example/a.xml?token=t0ken-1234"),
                                                                    QStringLiteral("https://epg.example/b.xml?p=s3cret%2Bpw%2F1") } } });
            const auto guides = [&]() { return tv.status(id).value(QLatin1String("guides")).toArray(); };
            // (the user's two and, but for an M3U that names none, its own)
            const int own = name == QLatin1String("m3u") ? 0 : 1;
            CHECK(waitFor([&]() { return (!kind.plays || !tv.channels().isEmpty()) && guides().size() == 2 + own; }));
            CHECK(waitFor([&]() { return !tv.status(id).value(QLatin1String("busy")).toBool(); }));
            // every guide of it turned off: they stay so
            for (const QJsonValue& g : guides())
                if (!restarted)
                    tv.ask({ { QStringLiteral("op"), QStringLiteral("setGuideEnabled") }, { QStringLiteral("id"), id },
                             { QStringLiteral("guide"), g.toObject().value(QLatin1String("id")) }, { QStringLiteral("enabled"), false } });
            for (const QJsonValue& g : guides())
                CHECK(!g.toObject().value(QLatin1String("enabled")).toBool());
            if (kind.plays)
            {
                const QJsonObject played = tv.ask({ { QStringLiteral("op"), QStringLiteral("play") },
                                                    { QStringLiteral("key"), tv.channels().at(0).toObject().value(QLatin1String("key")) } });
                const QString url = played.value(QLatin1String("url")).toString();
                CHECK(!url.isEmpty() && url.contains(QLatin1String(kind.plays)));
                if (name == QLatin1String("nextpvr"))
                    CHECK(!tv.ask({ { QStringLiteral("op"), QStringLiteral("channelOfUrl") }, { QStringLiteral("url"), url } }).isEmpty());
            }
            // the dialog of the source has it all, as it was given
            const QJsonObject source = tv.ask(op("getSource", id)).value(QLatin1String("source")).toObject();
            CHECK(source.value(QLatin1String("epg")).toArray().size() == 2);
            CHECK(source.value(QLatin1String("server")).toString().endsWith(QLatin1String("?key=t0ken-1234")));
            CHECK(filesWith(d, secrets).isEmpty());
            if (!restarted)
                continue;
            tv.ask(op("signOut", id));
            const QDir kept(tv.sourceDir(id));
            CHECK(waitFor([&]() { return !kept.exists() && tv.channels().isEmpty(); }));
        }
    }
}

// What 0.9.15 kept of a source with its secrets is cleaned at the next start,
// of one that is off (signed out) too
void testOldKeptCleaned(const QString& dir)
{
    const struct { const char* kind; const char* file; QByteArray kept, clean; } olds[] = {
        { "xtream", "account.json", R"({"user_info":{"username":"me","password":"s3cret","auth":1}})", "\"auth\": 1" },
        { "tvheadend", "playlist.m3u", "#EXTM3U\n#EXTINF:-1,A@B\nhttp://me:s3cret@tvh.example/stream/channelid/2\n",
          "#EXTM3U\n#EXTINF:-1,A@B\nhttp://tvh.example/stream/channelid/2\n" },
        { "nextpvr", "playlist.m3u", "#EXTM3U\n#EXTINF:-1,A\nhttp://pvr.example/live?channeloid=7&client=x&sid=s3cret\n",
          "#EXTM3U\n#EXTINF:-1,A\nhttp://pvr.example/live?channeloid=7&client=x\n" } };
    CHECK(QDir().mkpath(dir + QStringLiteral("/data")));
    QByteArray sources;
    for (const auto& old : olds)
    {
        const QString d = dir + QStringLiteral("/cache/sources/") + QLatin1String(old.kind);
        CHECK(QDir().mkpath(d) && writeFile(d + u'/' + QLatin1String(old.file), old.kept));
        sources += (sources.isEmpty() ? "" : ",") + QByteArray(R"({"id":")") + old.kind + R"(","kind":")" + old.kind
                   + R"(","name":"x","server":"http://tv.example","username":"me","enabled":false})";
    }
    // (the list itself, kept as the logo of a channel without one)
    const QByteArray link = "http://tv.example/get.php?username=me&password=s3cret";
    const QString list = dir + QStringLiteral("/cache/sources/list"), logos = dir + QStringLiteral("/cache/logos/");
    const QString logo = logos + QString::fromLatin1(QCryptographicHash::hash(link, QCryptographicHash::Sha1).toHex().left(16));
    CHECK(QDir().mkpath(list) && writeFile(list + QStringLiteral("/playlist.m3u"), "#EXTM3U\n#EXTINF:-1,A\nhttp://a/b\n"));
    CHECK(QDir().mkpath(logos) && writeFile(logo, "#EXTM3U\n#EXTINF:-1,A\nhttp://a/b\n"));
    sources += R"(,{"id":"list","kind":"m3u","name":"x","enabled":false,"url":")" + link + "\"}";
    CHECK(writeFile(dir + QStringLiteral("/data/sources.json"), R"({"version":1,"sources":[)" + sources + "]}"));
    FakeHost host;
    Tv tv(host, dir);
    CHECK(waitFor([&]() { return !QFileInfo::exists(logo); }));
    for (const auto& old : olds)
        CHECK(waitFor([&]() {
            QFile file(dir + QStringLiteral("/cache/sources/") + QLatin1String(old.kind) + u'/' + QLatin1String(old.file));
            const QByteArray data = file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
            return data.contains(old.clean) && !data.contains("s3cret");
        }));
}

// The guides' links and a server's login written in the file before 0.9.16 go
// to the keystore, once, and leave the file only when they are there; nothing
// is lost, nor stored over, when it doesn't open or doesn't store them
void testGuidesToKeystore(const QString& dir)
{
    const QByteArray old = R"({"version":1,"sources":[
        {"id":"s1","kind":"m3u","name":"One","keystore":true,
         "epg":["https://epg.example/a.xml?token=t0ken-1234","https://epg.example/b.xml?token=t0ken-1234"],
         "epgOff":["https://epg.example/b.xml?token=t0ken-1234"]},
        {"id":"s2","kind":"xtream","name":"Two","server":"http://gate:t0ken-1234@panel.example","username":"me","keystore":true},
        {"id":"s3","kind":"m3u","name":"Three","keystore":true}],"options":{"catalogChecked":0}})";
    enum Keystore { Opens, Locked, Refuses };
    for (const Keystore keystore : { Opens, Locked, Refuses })
    {
        const QString d = dir + u'/' + QString::number(keystore), path = d + QStringLiteral("/data/sources.json");
        CHECK(QDir().mkpath(d + QStringLiteral("/data")) && writeFile(path, old));
        const auto file = [&]() {
            QFile f(path);
            CHECK(f.open(QIODevice::ReadOnly));
            return f.readAll();
        };
        FakeHost host;
        host.hasKeystore = keystore != Locked;
        host.refusesStores = keystore == Refuses;
        host.putSecret(QStringLiteral("s1"), R"({"url":"https://lists.example/1.m3u?token=t1","password":"","key":"","seal":")" + kSeal + R"("})");
        host.putSecret(QStringLiteral("s2"), R"({"url":"","password":"p2","key":""})");
        host.putSecret(QStringLiteral("s3"), R"({"url":"https://lists.example/3.m3u?token=t3","password":"","key":"","seal":")" + kSeal + R"("})");
        const auto guidesOf = [](Tv& tv) {
            QStringList out;
            for (const QJsonValue& g : tv.status(QStringLiteral("s1")).value(QLatin1String("guides")).toArray())
                out << g.toObject().value(QLatin1String("id")).toString()
                           + (g.toObject().value(QLatin1String("enabled")).toBool() ? QStringLiteral(" on") : QStringLiteral(" off"));
            return out;
        };
        const auto idOf = [](const char* url) {
            return QString::fromLatin1(QCryptographicHash::hash(url, QCryptographicHash::Sha1).toHex().left(16));
        };
        const QString a = idOf("https://epg.example/a.xml?token=t0ken-1234"), b = idOf("https://epg.example/b.xml?token=t0ken-1234");
        const QJsonObject removeB { { QStringLiteral("op"), QStringLiteral("removeGuide") }, { QStringLiteral("id"), QStringLiteral("s1") },
                                    { QStringLiteral("guide"), b } };
        {
            Tv tv(host, d);
            CHECK(waitFor([&]() { return guidesOf(tv) == QStringList({ a + QStringLiteral(" on"), b + QStringLiteral(" off") }); }));
            // (getSource: once the keystore was read)
            tv.ask({ { QStringLiteral("op"), QStringLiteral("getSource") }, { QStringLiteral("id"), QStringLiteral("s1") } });
            if (keystore == Opens)
            {
                CHECK(waitFor([&]() { return !file().contains("t0ken-1234"); }));
                CHECK(host.secretCalls(QStringLiteral("store")).size() == 2);
                CHECK(host.secretOf(QStringLiteral("s1")).value(QLatin1String("epg")).toArray().size() == 2);
                CHECK(host.secretOf(QStringLiteral("s1")).value(QLatin1String("url")).toString().endsWith(QLatin1String("t1")));
                CHECK(host.secretOf(QStringLiteral("s2")).value(QLatin1String("password")).toString() == QStringLiteral("p2"));
            }
            else
            {
                // (one that refuses is asked once: not again for the other source)
                CHECK(waitFor([&]() { return keystore == Locked || host.secretCalls(QStringLiteral("store")).size() == 1; }));
                // (another change saved: they are in the file still, the rest
                // is not written into it)
                tv.ask({ { QStringLiteral("op"), QStringLiteral("moveSource") }, { QStringLiteral("id"), QStringLiteral("s3") },
                         { QStringLiteral("index"), 0 } });
                CHECK(file().count("t0ken-1234") == 3 && file().contains("panel.example"));
            }
            CHECK(guidesOf(tv) == QStringList({ a + QStringLiteral(" on"), b + QStringLiteral(" off") }));
            CHECK(!tv.ask(removeB).contains(QLatin1String("error")));
            CHECK(guidesOf(tv) == QStringList { a + QStringLiteral(" on") });
        }
        if (keystore == Locked)
            CHECK(host.secretCalls(QStringLiteral("store")).isEmpty());
        CHECK(!file().contains("token=t1") && !file().contains("\"p2\"") && file().count("\"keystore\": true") == 3);
        CHECK(host.secretOf(QStringLiteral("s1")).value(QLatin1String("url")).toString().endsWith(QLatin1String("t1")));
        // the next start: as it was left, and the keystore not written again
        const int stores = int(host.secretCalls(QStringLiteral("store")).size());
        host.hasKeystore = true;
        host.refusesStores = false;
        Tv tv(host, d);
        CHECK(waitFor([&]() { return guidesOf(tv) == QStringList { a + QStringLiteral(" on") }; }));
        CHECK(waitFor([&]() { return !file().contains("t0ken-1234"); }));
        CHECK(tv.ask({ { QStringLiteral("op"), QStringLiteral("getSource") }, { QStringLiteral("id"), QStringLiteral("s2") } })
                  .value(QLatin1String("source")).toObject().value(QLatin1String("server")).toString()
              == QStringLiteral("http://gate:t0ken-1234@panel.example"));
        if (keystore == Opens)
            CHECK(host.secretCalls(QStringLiteral("store")).size() == stores);
    }
}

// What the keystore did not give at the start (a keyring's prompt cancelled,
// a folder opened on another computer) is never stored over with blanks: it is
// asked for again when it is needed, and all is there once the keystore opens
void testUnreadKept(const QString& dir)
{
    const QByteArray x1 = R"({"epg":["https://epg.example/a.xml?token=t1"],"key":"","password":"p1","server":"http://gate:g1@panel.example","url":""})";
    const QByteArray m1 = R"({"epg":["https://epg.example/b.xml?token=t2"],"key":"","password":"","server":"","url":"https://lists.example/1.m3u?token=t3"})";
    const QJsonObject account { { QStringLiteral("kind"), QStringLiteral("xtream") }, { QStringLiteral("name"), QStringLiteral("Renamed") },
                                { QStringLiteral("server"), QStringLiteral("http://panel.example") },
                                { QStringLiteral("username"), QStringLiteral("me") }, { QStringLiteral("password"), QString() },
                                { QStringLiteral("epg"), QJsonArray() } };
    QJsonObject withGuide = account, withPassword = account;
    withGuide.insert(QStringLiteral("epg"), QJsonArray { QStringLiteral("https://epg.example/c.xml?token=t4") });
    withPassword.insert(QStringLiteral("password"), QStringLiteral("typed"));
    enum State { Locked, NoKeystore, Gone };
    for (const State state : { Locked, NoKeystore, Gone })
    {
        const QString d = dir + u'/' + QString::number(state), path = d + QStringLiteral("/data/sources.json");
        CHECK(QDir().mkpath(d + QStringLiteral("/data")) && writeFile(path, R"({"version":1,"sources":[
            {"id":"x1","kind":"xtream","name":"One","server":"http://panel.example","username":"me","keystore":true},
            {"id":"m1","kind":"m3u","name":"Two","keystore":true}]})"));
        FakeHost host;
        host.hasKeystore = state != NoKeystore;
        host.locked = state == Locked;
        if (state != Gone)
        {
            host.putSecret(QStringLiteral("x1"), x1);
            host.putSecret(QStringLiteral("m1"), m1);
        }
        const auto errorOf = [](const QJsonObject& answer) { return answer.value(QLatin1String("error")).toString(); };
        const QString closed = QStringLiteral("the keystore is not open yet");
        {
            Tv tv(host, d);
            // (what is known of it, and why the rest is blank)
            const QJsonObject got = tv.ask(opOf("getSource", "x1"));
            CHECK(got.value(QLatin1String("source")).toObject().value(QLatin1String("name")).toString() == QStringLiteral("One"));
            CHECK(errorOf(got) == closed);
            CHECK(host.secretCalls(QStringLiteral("again")).size() == 1);
            // a new name is saved, and nothing stored: the rest is not known
            CHECK(errorOf(tv.ask(updateOf("x1", account))).isEmpty());
            CHECK(tv.status(QStringLiteral("x1")).value(QLatin1String("name")).toString() == QStringLiteral("Renamed"));
            // a guide added to it is not: it would be all of its entry
            CHECK(errorOf(tv.ask(updateOf("x1", withGuide))) == closed);
            CHECK(errorOf(tv.ask(opOf("testSource", "x1", { { QStringLiteral("source"), account } }))) == closed);
            CHECK(!tv.ask(opOf("testSource", "x1", { { QStringLiteral("source"), withPassword } })).contains(QLatin1String("error")));
            if (state != Gone)
                CHECK(errorOf(tv.ask(opOf("signOut", "x1"))) == closed);
            // (the row says why)
            CHECK(waitFor([&]() { return errorOf(tv.status(QStringLiteral("m1"))) == closed; }));
            CHECK(host.secretCalls(QStringLiteral("store")).isEmpty());
            CHECK(fileOf(path).replace(": ", ":").count("\"keystore\":true") == 2 && !fileOf(path).contains("t4"));
            if (state == NoKeystore)
                host.hasKeystore = true;
            host.locked = false;
            // unlocked meanwhile: the next edit has it all
            if (state != Gone)
                CHECK(tv.ask(opOf("getSource", "x1")).value(QLatin1String("source")).toObject().value(QLatin1String("server")).toString()
                      == QStringLiteral("http://gate:g1@panel.example"));
        }
        if (state != Gone)
        {
            Tv tv(host, d);
            for (const auto& [id, was] : { std::pair("x1", x1), std::pair("m1", m1) })
            {
                const QJsonObject now = tv.ask(opOf("getSource", id)).value(QLatin1String("source")).toObject(), then = QJsonDocument::fromJson(was).object();
                for (const char* key : { "url", "password", "epg", "server" })
                    CHECK(now.value(QLatin1String(key)) == then.value(QLatin1String(key)));
            }
        }
        // typed again while they cannot be read: from then on it is what was
        // typed, in the file where the keystore still doesn't take it
        host.locked = host.refusesStores = state == Locked;
        host.hasKeystore = state != NoKeystore;
        for (const bool typed : { false, true })
        {
            Tv tv(host, d);
            if (!typed)
                CHECK(errorOf(tv.ask(updateOf("x1", withPassword))).isEmpty());
            const QJsonObject now = tv.ask(opOf("getSource", "x1"));
            CHECK(errorOf(now).isEmpty() && now.value(QLatin1String("source")).toObject().value(QLatin1String("password")).toString() == QStringLiteral("typed"));
            CHECK(fileOf(path).contains("typed") == (state != Gone));
        }
    }
}

// A keyring whose prompt was cancelled is not asked again for each of the other
// sources as VLC starts: they wait until they are needed
void testOnePromptAtStart(const QString& dir)
{
    CHECK(QDir().mkpath(dir + QStringLiteral("/data")) && writeFile(dir + QStringLiteral("/data/sources.json"), R"({"version":1,"sources":[
        {"id":"m1","kind":"m3u","name":"One","keystore":true},{"id":"m2","kind":"m3u","name":"Two","keystore":true},
        {"id":"x1","kind":"xtream","name":"Three","server":"http://panel.example","username":"me","keystore":true}]})"));
    FakeHost host;
    host.hasKeystore = host.locked = true;
    for (const char* id : { "m1", "m2", "x1" })
        host.putSecret(QLatin1String(id), R"({"url":"https://lists.example/1.m3u?token=t1","password":"p1","key":""})");
    Tv tv(host, dir);
    for (const char* id : { "m1", "m2", "x1" })
        CHECK(waitFor([&]() { return tv.status(QLatin1String(id)).value(QLatin1String("error")).toString() == QStringLiteral("the keystore is not open yet"); }));
    CHECK(host.secretCalls(QStringLiteral("load")).size() == 1 && host.secretCalls(QStringLiteral("again")).isEmpty());
    host.locked = false;
    for (const char* id : { "m1", "m2", "x1" })
        CHECK(tv.ask(opOf("getSource", id)).value(QLatin1String("source")).toObject().value(QLatin1String("password")).toString() == QStringLiteral("p1"));
}

// A page filled before the keystore gave its source (a keyring's prompt still
// open) saves none of its blanks over what was read meanwhile: the guides and
// the server's login stay, and a guide typed on it is one more
void testFilledUnread(const QString& dir)
{
    CHECK(QDir().mkpath(dir + QStringLiteral("/data")) && writeFile(dir + QStringLiteral("/data/sources.json"), R"({"version":1,"sources":[
        {"id":"x1","kind":"xtream","name":"One","server":"http://panel.example","username":"me","keystore":true}]})"));
    FakeHost host;
    host.hasKeystore = host.locked = true;
    host.putSecret(QStringLiteral("x1"), R"({"epg":["https://epg.example/a.xml?token=t1"],"key":"","password":"p1","server":"http://gate:g1@panel.example","url":""})");
    const QString a = QStringLiteral("https://epg.example/a.xml?token=t1"), c = QStringLiteral("https://epg.example/c.xml?token=t4");
    const QJsonObject page { { QStringLiteral("kind"), QStringLiteral("xtream") }, { QStringLiteral("name"), QStringLiteral("Renamed") },
                             { QStringLiteral("server"), QStringLiteral("http://panel.example") }, { QStringLiteral("username"), QStringLiteral("me") },
                             { QStringLiteral("password"), QString() }, { QStringLiteral("epg"), QJsonArray() } };
    QJsonObject unread = page, withGuide = page;
    unread.insert(QStringLiteral("unread"), true);
    withGuide.insert(QStringLiteral("unread"), true);
    withGuide.insert(QStringLiteral("epg"), QJsonArray { c });
    const auto source = [](Tv& tv) { return tv.ask(opOf("getSource", "x1")).value(QLatin1String("source")).toObject(); };
    Tv tv(host, dir);
    CHECK(tv.ask(opOf("getSource", "x1")).contains(QLatin1String("error")));
    // the keyring opens while the page is filled
    host.locked = false;
    CHECK(!tv.ask(updateOf("x1", unread)).contains(QLatin1String("error")));
    CHECK(source(tv).value(QLatin1String("name")).toString() == QStringLiteral("Renamed"));
    CHECK(source(tv).value(QLatin1String("epg")).toArray() == QJsonArray { a });
    CHECK(source(tv).value(QLatin1String("server")).toString() == QStringLiteral("http://gate:g1@panel.example"));
    CHECK(source(tv).value(QLatin1String("password")).toString() == QStringLiteral("p1"));
    CHECK(!tv.ask(updateOf("x1", withGuide)).contains(QLatin1String("error")));
    CHECK((source(tv).value(QLatin1String("epg")).toArray() == QJsonArray { a, c }));
    CHECK(host.secretOf(QStringLiteral("x1")).value(QLatin1String("epg")).toArray().size() == 2
          && host.secretOf(QStringLiteral("x1")).value(QLatin1String("server")).toString().contains(QLatin1String("gate:g1@")));
    // (a page that showed them takes away what its user removed there)
    CHECK(!tv.ask(updateOf("x1", page)).contains(QLatin1String("error")));
    CHECK(source(tv).value(QLatin1String("epg")).toArray().isEmpty()
          && source(tv).value(QLatin1String("server")).toString() == QStringLiteral("http://panel.example"));
}

// An edit that changes no secret asks nothing of the keystore; one it refuses
// takes nothing it holds into the file: the guides and the server's login of
// the edit wait there, and are the ones at the next start
void testRefusedEdit(const QString& dir)
{
    const QString path = dir + QStringLiteral("/data/sources.json");
    CHECK(QDir().mkpath(dir + QStringLiteral("/data")) && writeFile(path, R"({"version":1,"sources":[
        {"id":"x1","kind":"xtream","name":"One","server":"http://panel.example","username":"me","keystore":true}]})"));
    FakeHost host;
    host.hasKeystore = true;
    host.putSecret(QStringLiteral("x1"), R"({"epg":["https://epg.example/a.xml?token=t1"],"key":"","password":"p1","seal":"","server":"http://gate:g1@panel.example","url":""})");
    const QString a = QStringLiteral("https://epg.example/a.xml?token=t1"), c = QStringLiteral("https://epg.example/c.xml?token=t4");
    const auto hash = [](const QString& url) { return QString::fromLatin1(QCryptographicHash::hash(url.toUtf8(), QCryptographicHash::Sha1).toHex().left(16)); };
    const auto got = [](Tv& tv) { return tv.ask(opOf("getSource", "x1")); };
    const auto source = [&](Tv& tv) { return got(tv).value(QLatin1String("source")).toObject(); };
    const auto stores = [&]() { return host.secretCalls(QStringLiteral("store")).size(); };
    const auto file = [&]() { return fileOf(path).replace(": ", ":"); };
    QJsonObject page { { QStringLiteral("kind"), QStringLiteral("xtream") }, { QStringLiteral("name"), QStringLiteral("Renamed") },
                       { QStringLiteral("server"), QStringLiteral("http://gate:g1@panel.example") }, { QStringLiteral("username"), QStringLiteral("me") },
                       { QStringLiteral("password"), QString() }, { QStringLiteral("epg"), QJsonArray { a } } };
    {
        Tv tv(host, dir);
        CHECK(source(tv).value(QLatin1String("password")).toString() == QStringLiteral("p1") && got(tv).value(QLatin1String("inKeystore")).toBool());
        const auto before = stores();
        host.refusesStores = true;
        // a new name: nothing to ask
        CHECK(!tv.ask(updateOf("x1", page)).contains(QLatin1String("error")));
        CHECK(stores() == before);
        CHECK(file().contains("Renamed") && !file().contains("p1") && !file().contains("token=") && !file().contains("gate:g1@"));
        // a guide added, refused: the guides and the login wait in the file, the password where it was
        page.insert(QStringLiteral("epg"), QJsonArray { a, c });
        CHECK(!tv.ask(updateOf("x1", page)).contains(QLatin1String("error")));
        CHECK(file().contains("token=t4") && file().contains("token=t1") && file().contains("gate:g1@") && !file().contains("p1"));
        CHECK(file().count("\"keystore\":true") == 1);
        // (its page no longer says that all of it is in the keystore)
        CHECK(!got(tv).value(QLatin1String("inKeystore")).toBool());
    }
    {
        // the next start, refused still: the file's guides, the keystore's password
        Tv tv(host, dir);
        CHECK((source(tv).value(QLatin1String("epg")).toArray() == QJsonArray { a, c }) && source(tv).value(QLatin1String("password")).toString() == QStringLiteral("p1")
              && source(tv).value(QLatin1String("server")).toString().contains(QLatin1String("gate:g1@")));
        // every guide removed: none comes back from the keystore's older entry
        for (const QString& url : { a, c })
            CHECK(!tv.ask(opOf("removeGuide", "x1", { { QStringLiteral("guide"), hash(url) } })).contains(QLatin1String("error")));
    }
    {
        Tv tv(host, dir);
        CHECK(source(tv).value(QLatin1String("epg")).toArray().isEmpty());
        host.refusesStores = false;
    }
    {
        // it takes them again: moved at the next start
        Tv tv(host, dir);
        CHECK(waitFor([&]() { return !file().contains("gate:g1@"); }));
        CHECK(host.secretOf(QStringLiteral("x1")).value(QLatin1String("epg")).toArray().isEmpty()
              && host.secretOf(QStringLiteral("x1")).value(QLatin1String("server")).toString().contains(QLatin1String("gate:g1@"))
              && host.secretOf(QStringLiteral("x1")).value(QLatin1String("password")).toString() == QStringLiteral("p1"));
        CHECK(got(tv).value(QLatin1String("inKeystore")).toBool());
        // a guide removed while it refuses: not back at the next start
        page.insert(QStringLiteral("epg"), QJsonArray { a });
        CHECK(!tv.ask(updateOf("x1", page)).contains(QLatin1String("error")) && host.secretOf(QStringLiteral("x1")).value(QLatin1String("epg")).toArray().size() == 1);
        host.refusesStores = true;
        CHECK(!tv.ask(opOf("removeGuide", "x1", { { QStringLiteral("guide"), hash(a) } })).contains(QLatin1String("error")));
    }
    Tv tv(host, dir);
    CHECK(source(tv).value(QLatin1String("epg")).toArray().isEmpty() && source(tv).value(QLatin1String("password")).toString() == QStringLiteral("p1"));
}

// What an older version left in the file moves to the keystore once the
// channels of the cache show: a wallet's prompt holds nothing back
void testMoveAfterCache(const QString& dir)
{
    CHECK(QDir().mkpath(dir + QStringLiteral("/data")) && QDir().mkpath(dir + QStringLiteral("/cache/sources/m1"))
          && writeFile(dir + QStringLiteral("/data/sources.json"), R"({"version":1,"sources":[
        {"id":"m1","kind":"m3u","name":"One","url":"https://lists.example/1.m3u?token=t1","epg":[],"password":"","key":""}]})")
          && writeFile(dir + QStringLiteral("/cache/sources/m1/playlist.m3u"), "#EXTM3U\n#EXTINF:-1,A\nhttp://s/a\n"));
    FakeHost host;
    host.hasKeystore = true;
    std::atomic<bool> answered { false };
    host.onStore = [&](const QString&) { waitFor([&]() { return answered.load(); }, 5000); };
    Tv tv(host, dir);
    CHECK(waitFor([&]() { return !host.secretCalls(QStringLiteral("store")).isEmpty(); }));
    CHECK(tv.channels().size() == 1);
    answered = true;
}

// VLC ending while the keystore is asked (its prompt still open) is no refusal:
// what was to move stays in the file unmarked, and no other source is asked
void testQuitWhileStoring(const QString& dir)
{
    const QString path = dir + QStringLiteral("/data/sources.json");
    CHECK(QDir().mkpath(dir + QStringLiteral("/data")) && writeFile(path, R"({"version":1,"sources":[
        {"id":"m1","kind":"m3u","name":"One","url":"https://lists.example/1.m3u?token=t1","epg":[],"password":"","key":""},
        {"id":"m2","kind":"m3u","name":"Two","url":"https://lists.example/2.m3u?token=t1","epg":[],"password":"","key":""}]})"));
    FakeHost host;
    host.hasKeystore = host.refusesStores = true;
    std::atomic<iptv::Service*> service { nullptr };
    host.onStore = [&](const QString&) {
        CHECK(waitFor([&]() { return service.load() != nullptr; }));
        service.load()->stop();
    };
    {
        Tv tv(host, dir);
        service = tv.service.get();
        CHECK(waitFor([&]() { return !host.secretCalls(QStringLiteral("store")).isEmpty(); }));
    }
    CHECK(host.secretCalls(QStringLiteral("store")).size() == 1);
    CHECK(!fileOf(path).contains("\"keystore\"") && fileOf(path).count("token=t1") == 2);
}

// A keyring's prompt dismissed is the answer for what was asked: not one more
// for each other source of a refresh or of the move, nor a second one to
// store what was typed in its place
void testOnePromptPerAction(const QString& dir)
{
    const QString path = dir + QStringLiteral("/data/sources.json"), closed = QStringLiteral("the keystore is not open yet");
    CHECK(QDir().mkpath(dir + QStringLiteral("/data")) && writeFile(path, R"({"version":1,"sources":[
        {"id":"m1","kind":"m3u","name":"One","keystore":true},{"id":"m2","kind":"m3u","name":"Two","keystore":true},
        {"id":"x1","kind":"xtream","name":"Three","server":"http://panel.example","username":"me","keystore":true}]})"));
    {
        FakeHost host;
        host.hasKeystore = host.locked = host.refusesStores = true;
        for (const char* id : { "m1", "m2", "x1" })
            host.putSecret(QLatin1String(id), R"({"url":"https://lists.example/1.m3u?token=t1","password":"p1","key":""})");
        const auto again = [&]() { return host.secretCalls(QStringLiteral("again")).size(); };
        Tv tv(host, dir);
        for (const char* id : { "m1", "m2", "x1" })
            CHECK(waitFor([&]() { return tv.status(QLatin1String(id)).value(QLatin1String("error")).toString() == closed; }));
        // every source refreshed by the user: asked once
        const int failed = tv.status(QStringLiteral("x1")).value(QLatin1String("failures")).toInt();
        tv.ask(opOf("refresh", ""));
        CHECK(waitFor([&]() { return tv.status(QStringLiteral("x1")).value(QLatin1String("failures")).toInt() > failed; }));
        CHECK(again() == 1);
        // its password typed again and saved: asked once to read the old one, not again to store the new
        const QJsonObject typed { { QStringLiteral("kind"), QStringLiteral("xtream") }, { QStringLiteral("name"), QStringLiteral("Three") },
                                  { QStringLiteral("server"), QStringLiteral("http://panel.example") }, { QStringLiteral("username"), QStringLiteral("me") },
                                  { QStringLiteral("password"), QStringLiteral("typed") } };
        CHECK(!tv.ask(updateOf("x1", typed)).contains(QLatin1String("error")));
        CHECK(again() == 2 && host.secretCalls(QStringLiteral("store")).isEmpty());
        CHECK(fileOf(path).contains("typed") && fileOf(path).contains("guidesUnread"));
        // two guides of it typed again too, then removed, one on its page: the keystore has both still
        QJsonObject guided = typed;
        guided.insert(QStringLiteral("epg"), QJsonArray { QStringLiteral("https://epg.example/x.xml?token=t7"), QStringLiteral("https://epg.example/y.xml?token=t8") });
        CHECK(!tv.ask(updateOf("x1", guided)).contains(QLatin1String("error")));
        CHECK(!tv.ask(opOf("removeGuide", "x1", { { QStringLiteral("guide"), QString::fromLatin1(QCryptographicHash::hash("https://epg.example/x.xml?token=t7", QCryptographicHash::Sha1).toHex().left(16)) } })).contains(QLatin1String("error")));
        guided.insert(QStringLiteral("epg"), QJsonArray());
        CHECK(!tv.ask(updateOf("x1", guided)).contains(QLatin1String("error")));
        CHECK(!fileOf(path).contains("token=t7") && !fileOf(path).contains("token=t8") && fileOf(path).contains("epgGone"));
        // one more removed, and typed again: kept
        for (const bool there : { true, false, true })
        {
            guided.insert(QStringLiteral("epg"), there ? QJsonArray { QStringLiteral("https://epg.example/z.xml?token=t6") } : QJsonArray());
            CHECK(!tv.ask(updateOf("x1", guided)).contains(QLatin1String("error")));
        }
    }
    // the keystore opens at a later start: its guides and its server's login are still that source's
    {
        FakeHost host;
        host.hasKeystore = true;
        host.putSecret(QStringLiteral("x1"), R"({"url":"","password":"p1","key":"","epg":["https://epg.example/x.xml?token=t7","https://epg.example/g.xml?token=t9","https://epg.example/y.xml?token=t8","https://epg.example/z.xml?token=t6"],"server":"http://a:b@panel.example"})");
        Tv tv(host, dir);
        CHECK(waitFor([&]() { return !fileOf(path).contains("typed"); }));
        const QJsonObject s = tv.ask(opOf("getSource", "x1")).value(QLatin1String("source")).toObject();
        CHECK(s.value(QLatin1String("password")).toString() == QLatin1String("typed") && s.value(QLatin1String("server")).toString().contains(QLatin1String("a:b@")));
        CHECK(QJsonDocument(s).toJson().contains("token=t9") && !fileOf(path).contains("guidesUnread") && !fileOf(path).contains("token=t9"));
        // (those removed meanwhile stay removed, in the keystore too)
        CHECK(s.value(QLatin1String("epg")).toArray().size() == 2 && !fileOf(path).contains("epgGone"));
        CHECK(QJsonDocument(s).toJson().contains("token=t6"));
        CHECK(host.secretOf(QStringLiteral("x1")).value(QLatin1String("epg")).toArray().size() == 2);
    }
    // signed out of while the keystore is locked, its password typed again
    // before: the login inside the address, which the keystore's entry has
    // still, is not taken back when the keystore opens and the account signs
    // in again
    {
        const QString own = dir + QStringLiteral("/signedout"), file = own + QStringLiteral("/data/sources.json");
        CHECK(QDir().mkpath(own + QStringLiteral("/data")) && writeFile(file, R"({"version":1,"sources":[
            {"id":"x1","kind":"xtream","name":"Three","server":"http://panel.example","username":"me","keystore":true}]})"));
        const char* const kept = R"({"url":"","password":"p1","key":"","server":"http://a:b@panel.example"})";
        QJsonObject typed { { QStringLiteral("kind"), QStringLiteral("xtream") }, { QStringLiteral("name"), QStringLiteral("Three") },
                            { QStringLiteral("server"), QStringLiteral("http://panel.example") }, { QStringLiteral("username"), QStringLiteral("me") },
                            { QStringLiteral("password"), QStringLiteral("typed") } };
        {
            FakeHost host;
            host.hasKeystore = host.locked = host.refusesStores = true;
            host.putSecret(QStringLiteral("x1"), kept);
            Tv tv(host, own);
            CHECK(waitFor([&]() { return tv.status(QStringLiteral("x1")).value(QLatin1String("error")).toString() == closed; }));
            CHECK(!tv.ask(updateOf("x1", typed)).contains(QLatin1String("error")));
            CHECK(fileOf(file).contains("typed") && fileOf(file).contains("guidesUnread"));
            CHECK(!tv.ask(opOf("signOut", "x1")).contains(QLatin1String("error")));
            CHECK(!fileOf(file).contains("typed") && fileOf(file).contains("loginGone"));
        }
        {
            FakeHost host;
            host.hasKeystore = true;
            host.putSecret(QStringLiteral("x1"), kept);
            Tv tv(host, own);
            typed.insert(QStringLiteral("password"), QStringLiteral("again"));
            CHECK(!tv.ask(updateOf("x1", typed)).contains(QLatin1String("error")));
            CHECK(waitFor([&]() { return !fileOf(file).contains("again") && !fileOf(file).contains("guidesUnread"); }));
            const QJsonObject s = tv.ask(opOf("getSource", "x1")).value(QLatin1String("source")).toObject();
            CHECK(s.value(QLatin1String("server")).toString() == QLatin1String("http://panel.example"));
            CHECK(s.value(QLatin1String("password")).toString() == QLatin1String("again"));
            CHECK(host.secretOf(QStringLiteral("x1")).value(QLatin1String("server")).toString() == QLatin1String("http://panel.example"));
            CHECK(!fileOf(file).contains("loginGone") && !fileOf(file).contains("a:b"));
        }
    }
    // the last guide of a file an older version wrote, removed while the
    // keystore is locked: not back after two more starts, one of them locked too
    {
        const QString own = dir + QStringLiteral("/older"), file = own + QStringLiteral("/data/sources.json");
        const QByteArray guide = "https://epg.example/x.xml?token=t7";
        const auto remove = [&](Tv& tv) {
            return !tv.ask(opOf("removeGuide", "m1", { { QStringLiteral("guide"), QString::fromLatin1(QCryptographicHash::hash(guide, QCryptographicHash::Sha1).toHex().left(16)) } })).contains(QLatin1String("error"));
        };
        CHECK(QDir().mkpath(own + QStringLiteral("/data")) && writeFile(file, R"({"version":1,"sources":[{"id":"m1","kind":"m3u","name":"One","keystore":true,"epg":[")" + guide + R"("]}]})"));
        const QByteArray kept = R"({"url":"https://lists.example/1.m3u?token=t1","password":"","key":"","epg":[")" + guide + R"("]})";
        for (int start = 0; start < 2; ++start)
        {
            FakeHost host;
            host.hasKeystore = host.locked = host.refusesStores = true;
            host.putSecret(QStringLiteral("m1"), kept);
            Tv tv(host, own);
            CHECK(waitFor([&]() { return tv.status(QStringLiteral("m1")).value(QLatin1String("error")).toString() == closed; }));
            if (start == 0)
                CHECK(remove(tv));
            CHECK(!tv.ask(opOf("enableSource", "m1", { { QStringLiteral("enabled"), start == 0 } })).contains(QLatin1String("error")));
            CHECK(!fileOf(file).contains("token=t7") && fileOf(file).contains("epgGone"));
        }
        FakeHost host;
        host.hasKeystore = true;
        host.putSecret(QStringLiteral("m1"), kept);
        Tv tv(host, own);
        CHECK(waitFor([&]() { return host.secretOf(QStringLiteral("m1")).value(QLatin1String("epg")).toArray().isEmpty() && !fileOf(file).contains("epgGone"); }, 4000));
        const QJsonObject s = tv.ask(opOf("getSource", "m1")).value(QLatin1String("source")).toObject();
        CHECK(s.value(QLatin1String("url")).toString().endsWith(QLatin1String("token=t1")) && s.value(QLatin1String("epg")).toArray().isEmpty());
    }
    // the same with a wallet (KWallet: closed, it is no keystore at all): one dialog
    {
        const QString own = dir + QStringLiteral("/wallet"), file = own + QStringLiteral("/data/sources.json");
        CHECK(QDir().mkpath(own + QStringLiteral("/data")) && writeFile(file, R"({"version":1,"sources":[{"id":"m1","kind":"m3u","name":"One","keystore":true}]})"));
        FakeHost host;
        host.hasKeystore = host.locked = host.refusesStores = host.isWallet = true;
        host.putSecret(QStringLiteral("m1"), R"({"url":"https://lists.example/1.m3u?token=t1","password":"","key":""})");
        Tv tv(host, own);
        CHECK(waitFor([&]() { return tv.status(QStringLiteral("m1")).value(QLatin1String("error")).toString() == closed; }));
        const int asked = int(host.secretCalls(QStringLiteral("again")).size());
        CHECK(!tv.ask(updateOf("m1", { { QStringLiteral("kind"), QStringLiteral("m3u") }, { QStringLiteral("name"), QStringLiteral("One") },
                                       { QStringLiteral("url"), QStringLiteral("https://lists.example/1.m3u?token=t5") } })).contains(QLatin1String("error")));
        CHECK(host.secretCalls(QStringLiteral("again")).size() == asked + 1);
        CHECK(fileOf(file).contains("token=t5") && fileOf(file).contains("guidesUnread"));
    }
    // marked as not read, and the keystore has nothing of it: refused once, it is not asked at every start
    {
        const QString own = dir + QStringLiteral("/marked"), file = own + QStringLiteral("/data/sources.json");
        const QByteArray marked = R"({"version":1,"sources":[{"id":"m1","kind":"m3u","name":"One","guidesUnread":true,
            "url":"https://lists.example/1.m3u?token=t1","password":"","key":"","epg":["https://epg.example/a.xml?token=t1","https://epg.example/b.xml?token=t2"]}]})";
        CHECK(QDir().mkpath(own + QStringLiteral("/data")) && writeFile(file, marked));
        FakeHost host;
        host.hasKeystore = host.refusesStores = true;
        for (int start = 0; start < 2; ++start)
        {
            Tv tv(host, own);
            CHECK(waitFor([&]() { return host.secretCalls(QStringLiteral("store")).size() > 0 && fileOf(file).replace(": ", ":").contains("\"keystore\":false"); }, 4000));
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        }
        CHECK(host.secretCalls(QStringLiteral("store")).size() == 1);
        // a guide removed while the keystore is being asked stays removed
        host.refusesStores = false;
        CHECK(writeFile(file, marked));
        Tv* running = nullptr;
        std::atomic<bool> once { false }, go { false };
        host.onStore = [&](const QString&) {
            waitFor([&]() { return go.load(); }, 3000);
            if (!once.exchange(true))
                CHECK(!running->ask(opOf("removeGuide", "m1", { { QStringLiteral("guide"), QString::fromLatin1(QCryptographicHash::hash("https://epg.example/a.xml?token=t1", QCryptographicHash::Sha1).toHex().left(16)) } })).contains(QLatin1String("error")));
        };
        Tv tv(host, own);
        running = &tv;
        go = true;
        CHECK(waitFor([&]() { return once.load() && host.secretOf(QStringLiteral("m1")).value(QLatin1String("epg")).toArray().size() == 1; }, 4000));
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        CHECK(host.secretOf(QStringLiteral("m1")).value(QLatin1String("epg")).toArray().size() == 1);
        CHECK(tv.ask(opOf("getSource", "m1")).value(QLatin1String("source")).toObject().value(QLatin1String("epg")).toArray().size() == 1);
    }
    // the move of two sources an older version left in the file: asked once
    const QString moved = dir + QStringLiteral("/move"), file = moved + QStringLiteral("/data/sources.json");
    CHECK(QDir().mkpath(moved + QStringLiteral("/data")) && writeFile(file, R"({"version":1,"sources":[
        {"id":"m1","kind":"m3u","name":"One","url":"https://lists.example/1.m3u?token=t1","epg":[],"password":"","key":""},
        {"id":"m2","kind":"m3u","name":"Two","url":"https://lists.example/2.m3u?token=t1","epg":[],"password":"","key":""}]})"));
    FakeHost host;
    host.hasKeystore = host.refusesStores = true;
    {
        Tv tv(host, moved);
        CHECK(waitFor([&]() { return fileOf(file).replace(": ", ":").count("\"keystore\":false") == 2; }));
    }
    CHECK(host.secretCalls(QStringLiteral("store")).size() == 1);
}

// A new source is in the file only once its link is somewhere: VLC ending
// while the keystore is asked leaves no source without it, whatever else is
// saved meanwhile
void testNewSourceSaved(const QString& dir)
{
    const QString path = dir + QStringLiteral("/data/sources.json");
    // (what the store's callback uses outlives the service: its worker may
    // still be in it)
    std::atomic<int> asked { 0 };
    std::atomic<bool> renamed { false };
    std::thread other;
    QString first;
    FakeHost host;
    host.hasKeystore = true;
    Tv tv(host, dir);
    host.onStore = [&](const QString&) {
        // (as the keystore is asked: nothing of the new one in the file yet)
        const QByteArray file = QFile::exists(path) ? fileOf(path) : QByteArray();
        const int before = asked++;
        if (before == 0)
            CHECK(!file.contains("lists.example"));
        if (before != 1)
            return;
        // (from another thread: one that needed the keystore would wait for this store)
        other = std::thread([&]() {
            const QJsonObject page { { QStringLiteral("kind"), QStringLiteral("m3u") }, { QStringLiteral("name"), QStringLiteral("Renamed") },
                                     { QStringLiteral("url"), QStringLiteral("https://lists.example/1.m3u?token=t1") }, { QStringLiteral("epg"), QJsonArray() } };
            CHECK(!tv.ask(updateOf(first.toLatin1().constData(), page)).contains(QLatin1String("error")));
            renamed = true;
        });
        CHECK(waitFor([&]() { return renamed.load(); }, 3000));
        CHECK(fileOf(path).contains("Renamed") && !fileOf(path).contains("other.example"));
    };
    first = tv.add(m3uSource(QStringLiteral("https://lists.example/1.m3u?token=t1")));
    CHECK(asked == 1 && fileOf(path).contains(first.toLatin1()) && fileOf(path).replace(": ", ":").contains("\"keystore\":true")
          && !fileOf(path).contains("token=t1"));
    const QString second = tv.add(m3uSource(QStringLiteral("https://other.example/2.m3u?token=t2")));
    other.join();
    CHECK(asked >= 2 && fileOf(path).contains("other.example") && !fileOf(path).contains("token=t2"));
}

// The secrets are in the file or in the keystore at every moment (VLC may end
// there); a source of 0.9.15 changed before they were moved, a guide removed
// while they are, an account of a server saved by its page without guides
void testNeverNowhere(const QString& dir)
{
    const QString path = dir + QStringLiteral("/data/sources.json");
    const auto source = [](Tv& tv, const char* id) { return tv.ask(opOf("getSource", id)).value(QLatin1String("source")).toObject(); };
    CHECK(QDir().mkpath(dir + QStringLiteral("/data")) && writeFile(path, R"({"version":1,"sources":[
        {"id":"j1","kind":"jellyfin","name":"One","server":"http://gate:g1@tv.example","username":"me","keystore":true,
         "epg":["https://epg.example/a.xml?token=t1","https://epg.example/b.xml?token=t1"]}]})"));
    FakeHost host;
    host.hasKeystore = true;
    host.refusesStores = true;
    host.putSecret(QStringLiteral("j1"), R"({"url":"","password":"p1","key":""})");
    const auto somewhere = [&](const QString& id) {
        const QByteArray file = fileOf(path);
        CHECK(file.contains("token=t1") || !host.secretOf(id).value(QLatin1String("epg")).toArray().isEmpty());
        CHECK(file.contains("gate:g1@") || host.secretOf(id).value(QLatin1String("server")).toString().contains(QLatin1String("gate:g1@")));
    };
    host.onStore = somewhere;
    const QJsonObject page { { QStringLiteral("kind"), QStringLiteral("jellyfin") }, { QStringLiteral("name"), QStringLiteral("Again") },
                             { QStringLiteral("server"), QStringLiteral("http://gate:g1@tv.example") }, { QStringLiteral("username"), QStringLiteral("me") },
                             { QStringLiteral("password"), QString() }, { QStringLiteral("key"), QString() } };
    {
        Tv tv(host, dir);
        CHECK(source(tv, "j1").value(QLatin1String("epg")).toArray().size() == 2);
        host.refusesStores = false;
        CHECK(!tv.ask(updateOf("j1", page)).contains(QLatin1String("error")));
        CHECK(source(tv, "j1").value(QLatin1String("epg")).toArray().size() == 2);
        CHECK(host.secretOf(QStringLiteral("j1")).value(QLatin1String("password")).toString() == QStringLiteral("p1"));
        CHECK(!fileOf(path).contains("token=t1") && !fileOf(path).contains("gate:g1@"));
    }
    // as 0.9.15 left it again: a guide removed while the start moves them
    CHECK(writeFile(path, R"({"version":1,"sources":[{"id":"j1","kind":"jellyfin","name":"One","server":"http://gate:g1@tv.example",
        "username":"me","keystore":true,"epg":["https://epg.example/a.xml?token=t1","https://epg.example/b.xml?token=t1"]}]})"));
    host.putSecret(QStringLiteral("j1"), R"({"url":"","password":"p1","key":""})");
    const QString b = QString::fromLatin1(QCryptographicHash::hash("https://epg.example/b.xml?token=t1", QCryptographicHash::Sha1).toHex().left(16));
    std::atomic<iptv::Service*> service { nullptr };
    std::atomic<bool> removed { false };
    host.onStore = [&](const QString& id) {
        somewhere(id);
        CHECK(waitFor([&]() { return service.load() != nullptr; }));
        if (!removed.exchange(true))
            CHECK(!service.load()->request(opOf("removeGuide", "j1", { { QStringLiteral("guide"), b } })).contains(QLatin1String("error")));
    };
    {
        Tv tv(host, dir);
        service = tv.service.get();
        CHECK(waitFor([&]() { return removed && !fileOf(path).contains("token=t1"); }));
        CHECK(host.secretOf(QStringLiteral("j1")).value(QLatin1String("epg")).toArray() == QJsonArray { QStringLiteral("https://epg.example/a.xml?token=t1") });
    }
    host.onStore = {};

    // signed out: only once the keystore forgot the password; its channels too
    host.onCall = [](const HttpCall&) { return HttpReply(); };
    Tv tv(host, dir);
    CHECK(source(tv, "j1").value(QLatin1String("password")).toString() == QStringLiteral("p1"));
    host.refusesStores = true;
    CHECK(tv.ask(opOf("signOut", "j1")).contains(QLatin1String("error")));
    CHECK(source(tv, "j1").value(QLatin1String("password")).toString() == QStringLiteral("p1"));
    CHECK(source(tv, "j1").value(QLatin1String("server")).toString() == QStringLiteral("http://gate:g1@tv.example"));
    CHECK(tv.status(QStringLiteral("j1")).value(QLatin1String("enabled")).toBool());
    host.refusesStores = false;
    CHECK(!tv.ask(opOf("signOut", "j1")).contains(QLatin1String("error")));
    CHECK(source(tv, "j1").value(QLatin1String("password")).toString().isEmpty());
    CHECK(source(tv, "j1").value(QLatin1String("epg")).toArray().size() == 1);
    CHECK(host.secretOf(QStringLiteral("j1")).value(QLatin1String("password")).toString().isEmpty());
    CHECK(!tv.status(QStringLiteral("j1")).value(QLatin1String("enabled")).toBool());
    // (and the login typed inside its address, a password as well: gone from
    // the source, from the keystore and from the file)
    CHECK(source(tv, "j1").value(QLatin1String("server")).toString() == QStringLiteral("http://tv.example"));
    CHECK(host.secretOf(QStringLiteral("j1")).value(QLatin1String("server")).toString() == QStringLiteral("http://tv.example"));
    CHECK(!fileOf(path).contains("g1"));
}

// A server's playlist that starts with a byte-order mark: its header is the
// header still (it came out as one more channel, under a second header)
void testServerListWithMark(const QString& dir)
{
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    const QByteArray list = "#EXTM3U\n#EXTINF:-1 tvg-id=\"a.uk\",A\nhttp://tv.example.com/stream/1\n"
                            "#EXTINF:-1 tvg-id=\"b.uk\",B\nhttp://tv.example.com/stream/2\n";
    const QByteArray guide = "<tv><channel id=\"a.uk\"><display-name>A</display-name></channel><programme start=\""
                             + xmltvTime(now - 3600) + "\" stop=\"" + xmltvTime(now + 3600)
                             + "\" channel=\"a.uk\"><title>T</title></programme></tv>";
    for (const char* const kind : { "tvheadend", "channels" })
        for (const bool marked : { true, false })
        {
            FakeHost host;
            host.onCall = [&](const HttpCall& c) {
                if (c.url.contains(QLatin1String("/xmltv")))
                    return HttpReply { 200, guide, {} };
                return HttpReply { 200, marked ? "\xEF\xBB\xBF" + list : list, {} };
            };
            Tv tv(host, dir + u'/' + QLatin1String(kind) + QLatin1String(marked ? "-marked" : ""));
            const QString id = tv.add({ { QStringLiteral("kind"), QLatin1String(kind) },
                                        { QStringLiteral("server"), QStringLiteral("http://tv.example.com") } });
            CHECK(waitFor([&]() { return !tv.channels().isEmpty() && !tv.status(id).value(QLatin1String("busy")).toBool(); }));
            QStringList names;
            for (const QJsonValue& v : tv.channels())
                names << v.toObject().value(QLatin1String("name")).toString();
            CHECK(names == QStringList({ QStringLiteral("A"), QStringLiteral("B") }));
            // (the list kept: one header, the one that names the guide)
            const QByteArray kept = fileOf(tv.sourceDir(id) + QStringLiteral("/playlist.m3u"));
            CHECK(kept.startsWith("#EXTM3U url-tvg=\"") && kept.count("#EXTM3U") == 1 && !kept.contains("\xEF\xBB\xBF"));
        }
}

// Signed out, a source turned on again shows nothing of before until it has
// its channels again
void testSignedOutForgotten(const QString& dir)
{
    FakeHost host;
    host.hasKeystore = true;
    std::atomic<bool> online { true };
    host.onDownload = [&](const QString& url, const QString& path) {
        return online && url.contains(QLatin1String("lists.example")) && writeFile(path, "#EXTM3U\n#EXTINF:-1,A\nhttp://s/a\n");
    };
    Tv tv(host, dir);
    const QByteArray id = tv.add(m3uSource()).toLatin1();
    CHECK(waitFor([&]() { return tv.channels().size() == 1; }));
    online = false;
    tv.ask(opOf("signOut", id.constData()));
    CHECK(waitFor([&]() { return tv.channels().isEmpty(); }));
    tv.ask(opOf("enableSource", id.constData(), { { QStringLiteral("enabled"), true } }));
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    CHECK(tv.channels().isEmpty());
}

// What a sign out leaves of an address, and which addresses hold a login: the
// table the Android and the Samsung app run (TvAccountsTest.kt,
// tests/player.test.js). What is left is left as it is by a second sign out,
// and holds no login
void testSignedOutAddress()
{
    const struct { const char* typed; const char* left; } outs[] = {
        { "http://tv.example/get.php?username=bob&password=hunter22", "http://tv.example/get.php" }, { "http://bob:hunter22@tv.example:9981?token=abc", "http://tv.example:9981" },
        { "http://tv.example:9981?x=1", "http://tv.example:9981" }, { "http://bob:hunter22@tv.example:9981?x@y", "http://tv.example:9981" },
        { "http://tv.example:9981/path?mail=a@b", "http://tv.example" }, { "http://bob:pw?a=b@tv.example", "http://tv.example" },
        { "http://bob:12/34@tv.example", "http://bob" }, { "bob:12/34@tv.example", "bob" },
        { "http://tv.example:9981/live/bob@mail.example", "http://tv.example" }, { "http://host:?x@y", "http://host" },
        { "http://tv.example:9981/web/#/home", "http://tv.example:9981/web/" }, { "http://bob:pa/ss@tv.example:9981/x", "http://tv.example:9981/x" },
        { "http://bob:12?34@tv.example", "http://bob" }, { "http://bob:2024#Summer@tv.example", "http://bob" },
        { "http://tv.example:9981?x@y", "http://tv.example" }, { "http://tv.example:9981#x@y", "http://tv.example" },
        { "http://[::1]:8080?x@y", "http://[::1]" }, { "http://bob:12//34@tv.example", "http://bob" },
        { "http://tv.example?x@y", "http://tv.example" }, { "http://h/a:80?x@y", "http://h/a:80" },
        { "http://bob:pw@tv.example:9981/live/a@b", "http://tv.example:9981" }, { "http://bob:pw@tv.example/live/a@b", "http://tv.example/live/a@b" },
        { "http://:80/x@y", "http://:80/x@y" }, { "http://bob:p@ss:w/rd@tv.example", "http://tv.example" },
        { "http://[x?pw]:80/a@b", "http://[x" }, { "http://bob@mail.example:pa/ss@tv.example:8096", "http://tv.example:8096" },
        { "http://bob@mail.example:pa?ss@tv.example", "http://tv.example" }, { "http://bob:pw@tv.example:9981:1/x@y", "http://y" },
        { "http://bob@mail.example:2024/Summer@tv.example:8096", "http://mail.example" }, { "http://bob@tv.example:9981/live/a@b", "http://tv.example" },
        { "http://bob@mail.example:2024?Summer@tv.example", "http://mail.example" }, { "http://bob@mail.example:2024#Summer@tv.example", "http://mail.example" },
        { "http://bob@mail.example:7741/Sx1?Sx2@tv.example", "http://mail.example" }, { "http://bob:pw@tv.example:8096/a?x=b@c", "http://tv.example:8096" },
        { "http://tv.example:9981", "http://tv.example:9981" }, { "", "" } };
    for (const auto& row : outs)
    {
        const QString left = iptv::signedOutAddress(QString::fromUtf8(row.typed));
        if (left != QString::fromUtf8(row.left) || iptv::signedOutAddress(left) != left || iptv::addressHoldsLogin(left))
            std::fprintf(stderr, "signed out: %s -> %s\n", row.typed, qPrintable(left));
        CHECK(left == QString::fromUtf8(row.left));
        CHECK(iptv::signedOutAddress(left) == left);
        CHECK(!iptv::addressHoldsLogin(left));
    }
    CHECK(iptv::signedOutAddress(QString()).isEmpty() && !iptv::addressHoldsLogin(QString()));
    const struct { const char* typed; bool holds; } logins[] = {
        { "http://bob:pw@tv.example", true }, { "http://bob:12?34@tv.example", true }, { "http://bob:12/34@tv.example", true },
        { "http://tv.example:9981?x@y", true }, { "http://bob:12//34@tv.example", true }, { "http://tv.example/get.php?username=bob&password=pw", true },
        { "http://tv.example:9981?token=abc", true }, { "http://tv.example/#key=abc", true }, { "http://tv.example/x?a=1&pass%77ord=pw", true },
        { "http://tv.example?pin=1234", true }, { "http://tv.example/x?sid=abc#/home", true }, { "http://tv.example:9981/path?page=2", true },
        { "http://tv.example/#/x?token=abc", true }, { "http://tv.example/#a=%zz&token=abc", true }, { "http://tv.example/#x=%z&token=abc", true },
        { "http://192.0.2.4:8096/web/#/home", false }, { "http://192.0.2.4:8096/web/#/home?tab=2", false }, { "http://tv.example:9981", false },
        { "http://tv.example/live/a@b", false }, { "http://:80/x@y", false }, { "http://[2001:db8::1]:8080/x", false },
        { "", false } };
    for (const auto& row : logins)
    {
        if (iptv::addressHoldsLogin(QString::fromUtf8(row.typed)) != row.holds)
            std::fprintf(stderr, "holds a login: %s\n", row.typed);
        CHECK(iptv::addressHoldsLogin(QString::fromUtf8(row.typed)) == row.holds);
    }
}

// A file as 0.9.19 left it. Of an address whose password holds a '?' it kept
// the name and the start of the password ("http://bob:pa" of
// http://bob:pa?ss@tv.example), and an address with a port and an '@' in its
// path whole; the keystore has both whole. They are still matched: each comes
// back whole, the file is written without any of it, and that file is matched
// again at the next start. Sign out leaves the host in the keystore too
void testFileOf0919(const QString& dir)
{
    const QString path = dir + QStringLiteral("/data/sources.json");
    CHECK(QDir().mkpath(dir + QStringLiteral("/data")) && writeFile(path, R"({"version":1,"sources":[
        {"id":"s1","kind":"xtream","name":"One","server":"http://bob:pa","username":"u","enabled":false,"keystore":true},
        {"id":"s2","kind":"tvheadend","name":"Two","server":"http://tv.example:9981/live/a@b","enabled":false,"keystore":true}],
        "options":{"catalogChecked":0}})"));
    const auto file = [&]() {
        QFile f(path);
        CHECK(f.open(QIODevice::ReadOnly));
        return f.readAll();
    };
    FakeHost host;
    host.hasKeystore = true;
    host.putSecret(QStringLiteral("s1"), R"({"url":"","password":"","key":"","server":"http://bob:pa?ss@tv.example"})");
    host.putSecret(QStringLiteral("s2"), R"({"url":"","password":"","key":"","server":"http://tv.example:9981/live/a@b"})");
    const auto sourceOf = [](Tv& tv, const char* id) {
        return tv.ask({ { QStringLiteral("op"), QStringLiteral("getSource") }, { QStringLiteral("id"), QLatin1String(id) } })
            .value(QLatin1String("source")).toObject();
    };
    const auto serverOf = [&](Tv& tv, const char* id) { return sourceOf(tv, id).value(QLatin1String("server")).toString(); };
    {
        Tv tv(host, dir);
        CHECK(serverOf(tv, "s1") == QStringLiteral("http://bob:pa?ss@tv.example"));
        CHECK(serverOf(tv, "s2") == QStringLiteral("http://tv.example:9981/live/a@b"));
        CHECK(sourceOf(tv, "s1").value(QLatin1String("holdsLogin")).toBool() && sourceOf(tv, "s2").value(QLatin1String("holdsLogin")).toBool());
        // (a change saved: the file as this version writes it)
        tv.ask({ { QStringLiteral("op"), QStringLiteral("moveSource") }, { QStringLiteral("id"), QStringLiteral("s2") },
                 { QStringLiteral("index"), 0 } });
        CHECK(waitFor([&]() { return !file().contains("bob") && !file().contains("a@b") && file().count("\"http://tv.example\"") == 2; }));
        CHECK(host.secretOf(QStringLiteral("s1")).value(QLatin1String("server")).toString() == QStringLiteral("http://bob:pa?ss@tv.example"));
    }
    Tv tv(host, dir);
    CHECK(serverOf(tv, "s1") == QStringLiteral("http://bob:pa?ss@tv.example"));
    CHECK(serverOf(tv, "s2") == QStringLiteral("http://tv.example:9981/live/a@b"));
    CHECK(!tv.ask(opOf("signOut", "s1")).contains(QLatin1String("error")));
    CHECK(!tv.ask(opOf("signOut", "s2")).contains(QLatin1String("error")));
    CHECK(serverOf(tv, "s1") == QStringLiteral("http://tv.example") && serverOf(tv, "s2") == QStringLiteral("http://tv.example"));
    CHECK(!sourceOf(tv, "s1").value(QLatin1String("holdsLogin")).toBool() && !sourceOf(tv, "s2").value(QLatin1String("holdsLogin")).toBool());
    CHECK(host.secretOf(QStringLiteral("s1")).value(QLatin1String("server")).toString() == QStringLiteral("http://tv.example"));
    CHECK(host.secretOf(QStringLiteral("s2")).value(QLatin1String("server")).toString() == QStringLiteral("http://tv.example"));
    CHECK(!file().contains("bob") && !file().contains("a@b"));
}

// An address with a port and an '@' in its path that the keystore does not
// have whole is not cut by a save: its port and path are nowhere else. The
// entry of a source made by 0.9.15 has no address in it; a keystore can be
// locked at the first start; an entry can be missing
void testAddressNotLost(const QString& dir)
{
    const QString path = dir + QStringLiteral("/data/sources.json");
    CHECK(QDir().mkpath(dir + QStringLiteral("/data")) && writeFile(path, R"({"version":1,"sources":[
        {"id":"a1","kind":"tvheadend","name":"A","server":"http://tv.example:9981/live/a@b","enabled":false,"keystore":true},
        {"id":"b1","kind":"tvheadend","name":"B","server":"http://tv2.example:9981/live/a@b","enabled":false,"keystore":true},
        {"id":"f1","kind":"channels","name":"F","server":"http://tv3.example:8089/x@y","enabled":false,"keystore":true}],
        "options":{"catalogChecked":0}})"));
    FakeHost host;
    host.hasKeystore = true;
    host.putSecret(QStringLiteral("a1"), R"({"url":"","password":"pw","key":""})");
    host.putSecret(QStringLiteral("b1"), R"({"url":"","password":"","key":"","server":"http://bob:pw@tv2.example:9981/live/a@b"})");
    const auto serverOf = [](Tv& tv, const char* id) {
        return tv.ask(opOf("getSource", id)).value(QLatin1String("source")).toObject().value(QLatin1String("server")).toString();
    };
    // (a save: the source moved to another place, and the file has it there)
    const auto saved = [&](Tv& tv, int index) {
        tv.ask(opOf("moveSource", "f1", { { QStringLiteral("index"), index } }));
        return waitFor([&]() {
            const QByteArray file = fileOf(path);
            return (file.indexOf("\"f1\"") < file.indexOf("\"a1\"")) == (index == 0);
        });
    };
    {
        // (locked at the first start: nothing of the three is cut)
        host.locked = true;
        Tv tv(host, dir);
        CHECK(saved(tv, 0));
        CHECK(fileOf(path).contains("http://tv.example:9981/live/a@b") && fileOf(path).contains("http://tv2.example:9981/live/a@b")
              && fileOf(path).contains("http://tv3.example:8089/x@y"));
    }
    host.locked = false;
    {
        Tv tv(host, dir);
        CHECK(serverOf(tv, "a1") == QStringLiteral("http://tv.example:9981/live/a@b"));
        CHECK(serverOf(tv, "b1") == QStringLiteral("http://bob:pw@tv2.example:9981/live/a@b"));
        CHECK(serverOf(tv, "f1") == QStringLiteral("http://tv3.example:8089/x@y"));
        // (a source whose entry is missing is saved from its form with nothing typed again)
        const QJsonObject answer = tv.ask(updateOf("f1", { { QStringLiteral("kind"), QStringLiteral("channels") }, { QStringLiteral("name"), QStringLiteral("F again") },
                                                           { QStringLiteral("server"), QStringLiteral("http://tv3.example:8089/x@y") } }));
        CHECK(!answer.contains(QLatin1String("error")));
        CHECK(saved(tv, 2));
        // (the keystore has the two whole now, and the file holds no login)
        CHECK(waitFor([&]() { return host.secretOf(QStringLiteral("a1")).value(QLatin1String("server")).toString() == QStringLiteral("http://tv.example:9981/live/a@b"); }));
        CHECK(!fileOf(path).contains("bob"));
    }
    const auto inFile = [&](const char* id) {
        for (const QJsonValue& v : QJsonDocument::fromJson(fileOf(path)).object().value(QLatin1String("sources")).toArray())
            if (v.toObject().value(QLatin1String("id")).toString() == QLatin1String(id))
                return v.toObject().value(QLatin1String("server")).toString();
        return QString();
    };
    const auto stores = host.secretCalls(QStringLiteral("store")).size();
    Tv tv(host, dir);
    CHECK(serverOf(tv, "a1") == QStringLiteral("http://tv.example:9981/live/a@b"));
    CHECK(serverOf(tv, "b1") == QStringLiteral("http://bob:pw@tv2.example:9981/live/a@b"));
    CHECK(serverOf(tv, "f1") == QStringLiteral("http://tv3.example:8089/x@y"));
    // (where it ends: an address the keystore has whole is cut in the file,
    // as any address that may hold a login is; from there its port and its
    // path are the keystore's alone, and an entry lost later takes them
    // along. The source with no entry keeps its address in the file. A start
    // that changes nothing stores nothing)
    CHECK(saved(tv, 0));
    CHECK(inFile("a1") == QStringLiteral("http://tv.example") && inFile("b1") == QStringLiteral("http://tv2.example:9981"));
    CHECK(inFile("f1") == QStringLiteral("http://tv3.example:8089/x@y"));
    CHECK(host.secretCalls(QStringLiteral("store")).size() == stores);
}

// A login typed inside the address while the keystore's entry of the source
// cannot be read (missing, or locked) is a secret typed there: refused, as a
// login the older rule found (user:password@host) already was, never written
// to the file. An address that
// reads as a host with a port (http://host:8090/x@y) is saved as typed:
// nothing tells its digits from a port, and the form of such a kind has no
// password field to type one in
void testTypedLoginNotInFile(const QString& dir)
{
    const QString path = dir + QStringLiteral("/data/sources.json");
    const QString closed = QStringLiteral("the keystore is not open yet");
    for (const bool locked : { false, true })
    {
        QDir(dir).removeRecursively();
        CHECK(QDir().mkpath(dir + QStringLiteral("/data")) && writeFile(path, R"({"version":1,"sources":[
            {"id":"x1","kind":"xtream","name":"X","server":"http://tv.example:8080","username":"u","enabled":false,"keystore":true},
            {"id":"c1","kind":"channels","name":"C","server":"http://tv3.example:8089","enabled":false,"keystore":true}],
            "options":{"catalogChecked":0}})"));
        FakeHost host;
        host.hasKeystore = true;
        if (locked)
        {
            host.putSecret(QStringLiteral("x1"), R"({"url":"","password":"pw0","key":"","server":"http://tv.example:8080"})");
            host.locked = true;
        }
        Tv tv(host, dir);
        const auto typed = [&](const char* server) {
            return tv.ask(updateOf("x1", { { QStringLiteral("kind"), QStringLiteral("xtream") }, { QStringLiteral("name"), QStringLiteral("Typed") },
                                           { QStringLiteral("server"), QLatin1String(server) }, { QStringLiteral("username"), QStringLiteral("u") } }));
        };
        CHECK(typed("http://bob:pa/ss@tv.example").value(QLatin1String("error")).toString() == closed);
        CHECK(typed("http://bob:hunter22@tv.example").value(QLatin1String("error")).toString() == closed);
        CHECK(!tv.ask(updateOf("c1", { { QStringLiteral("kind"), QStringLiteral("channels") }, { QStringLiteral("name"), QStringLiteral("Typed") },
                                       { QStringLiteral("server"), QStringLiteral("http://tv3.example:8090/x@y") } })).contains(QLatin1String("error")));
        CHECK(waitFor([&]() { return fileOf(path).contains("http://tv3.example:8090/x@y"); }));
        CHECK(!fileOf(path).contains("pa/ss") && !fileOf(path).contains("hunter22") && fileOf(path).contains("http://tv.example:8080"));
    }
}

// A keystore that reads and does not store: a source saved from its form
// with nothing typed again takes nothing of what the keystore has into the
// file (the guide links went there, the token inside)
void testRefusedStoreKeepsFile(const QString& dir)
{
    const QString path = dir + QStringLiteral("/data/sources.json");
    CHECK(QDir().mkpath(dir + QStringLiteral("/data")) && writeFile(path, R"({"version":1,"sources":[
        {"id":"a1","kind":"tvheadend","name":"A","server":"http://tv.example:9981/live/a@b","enabled":false,"keystore":true}],
        "options":{"catalogChecked":0}})"));
    FakeHost host;
    host.hasKeystore = true;
    host.refusesStores = true;
    host.putSecret(QStringLiteral("a1"), R"({"url":"","password":"pw","key":"","epg":["https://epg.example/g.xml?token=T0KEN"],"server":"http://old.example:9981"})");
    Tv tv(host, dir);
    const auto epg = [&]() { return tv.ask(opOf("getSource", "a1")).value(QLatin1String("source")).toObject().value(QLatin1String("epg")).toArray(); };
    CHECK(waitFor([&]() { return epg().size() == 1; }));
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    CHECK(!tv.ask(updateOf("a1", { { QStringLiteral("kind"), QStringLiteral("tvheadend") }, { QStringLiteral("name"), QStringLiteral("A renamed") },
                                   { QStringLiteral("server"), QStringLiteral("http://tv.example:9981/live/a@b") }, { QStringLiteral("epg"), epg() } }))
               .contains(QLatin1String("error")));
    CHECK(waitFor([&]() { return fileOf(path).contains("A renamed"); }));
    std::this_thread::sleep_for(std::chrono::milliseconds(300));
    CHECK(!fileOf(path).contains("T0KEN") && !fileOf(path).contains("inFile") && fileOf(path).contains("http://tv.example:9981/live/a@b"));
}

// Sign out while an update of the account is signing in: the session that
// update gets afterwards is not kept. (it stayed in memory, and the account
// turned on again was signed in with it, no password asked, until the
// program was closed)
void testSignedOutSession(const QString& dir, const QString& fixtures)
{
    FakeHost host;
    host.hasKeystore = true;
    std::atomic<bool> signingIn { false }, release { false };
    std::atomic<int> logins { 0 }, refused { 0 }, lists { 0 };
    const QByteArray login = answerOf(fixtures, QStringLiteral("jellyfin-login"));
    const QByteArray channels = answerOf(fixtures, QStringLiteral("jellyfin-channels"));
    const QByteArray programs = answerOf(fixtures, QStringLiteral("jellyfin-programs"));
    host.onCall = [&](const HttpCall& c) {
        if (c.url.contains(QLatin1String("/AuthenticateByName")))
        {
            // (the password it is signed out of is the only one let in)
            if (!c.body.contains("p4ss"))
            {
                ++refused;
                return HttpReply { 401, {}, {} };
            }
            ++logins;
            signingIn = true;
            CHECK(waitFor([&]() { return release.load(); }));
            return HttpReply { 200, login, {} };
        }
        if (c.url.contains(QLatin1String("/LiveTv/Channels")))
        {
            ++lists;
            return HttpReply { 200, channels, {} };
        }
        return c.url.contains(QLatin1String("/LiveTv/Programs")) ? HttpReply { 200, programs, {} } : HttpReply();
    };
    Tv tv(host, dir);
    const QString id = tv.add({ { QStringLiteral("kind"), QStringLiteral("jellyfin") }, { QStringLiteral("server"), QStringLiteral("http://tv.example:8096") },
                                { QStringLiteral("username"), QStringLiteral("bob") }, { QStringLiteral("password"), QStringLiteral("p4ss") } });
    const QByteArray name = id.toLatin1();
    CHECK(waitFor([&]() { return signingIn.load(); }));
    CHECK(!tv.ask(opOf("signOut", name.constData())).contains(QLatin1String("error")));
    // (the worker is held in the sign-in: Sign Out itself removed the lists)
    CHECK(!QDir(tv.sourceDir(id)).exists());
    release = true;
    const auto idle = [&]() { return !tv.status(id).value(QLatin1String("busy")).toBool(); };
    // (the update that was let go asks for the list once, with the session it
    // was given: waited for, so that what comes after is not counted as its)
    CHECK(waitFor([&]() { return lists == 1 && idle() && tv.channels().isEmpty() && !QDir(tv.sourceDir(id)).exists(); }));
    const int before = lists;
    // (turned on again and updated: it has no password to sign in with)
    tv.ask(opOf("enableSource", name.constData(), { { QStringLiteral("enabled"), true } }));
    tv.ask(opOf("refresh", name.constData()));
    // (the update has asked the server: for the list with a kept session, or
    // to sign in with no password)
    CHECK(waitFor([&]() { return lists > before || refused > 0; }));
    CHECK(waitFor(idle));
    CHECK(lists == before && tv.channels().isEmpty() && logins == 1);
}

// The same for a channel being opened: its sign-in runs on the thread of the
// request, not on the worker, so the clean-up Sign Out posts cannot come after
// it. The session that sign-in gets is not kept for an account that has since
// been signed out of.
void testSignedOutWhilePlaying(const QString& dir, const QString& fixtures)
{
    FakeHost host;
    host.hasKeystore = true;
    std::atomic<bool> hold { false }, signingIn { false }, release { false }, expired { false };
    std::atomic<int> logins { 0 }, refused { 0 }, lists { 0 };
    const QByteArray login = answerOf(fixtures, QStringLiteral("jellyfin-login"));
    const QByteArray channels = answerOf(fixtures, QStringLiteral("jellyfin-channels"));
    const QByteArray programs = answerOf(fixtures, QStringLiteral("jellyfin-programs"));
    host.onCall = [&](const HttpCall& c) {
        if (c.url.contains(QLatin1String("/AuthenticateByName")))
        {
            if (!c.body.contains("p4ss"))
            {
                ++refused;
                return HttpReply { 401, {}, {} };
            }
            ++logins;
            if (hold)
            {
                signingIn = true;
                CHECK(waitFor([&]() { return release.load(); }));
            }
            return HttpReply { 200, login, {} };
        }
        if (c.url.contains(QLatin1String("PlaybackInfo")))
            // (expired: its token ran out, refused once, then a new sign-in)
            return expired.exchange(false) ? HttpReply { 401, {}, {} } : HttpReply { 200, QByteArray("{}"), {} };
        if (c.url.contains(QLatin1String("/LiveTv/Channels")))
        {
            ++lists;
            return HttpReply { 200, channels, {} };
        }
        return c.url.contains(QLatin1String("/LiveTv/Programs")) ? HttpReply { 200, programs, {} } : HttpReply();
    };
    Tv tv(host, dir);
    const QString id = tv.add({ { QStringLiteral("kind"), QStringLiteral("jellyfin") }, { QStringLiteral("server"), QStringLiteral("http://tv.example:8096") },
                                { QStringLiteral("username"), QStringLiteral("bob") }, { QStringLiteral("password"), QStringLiteral("p4ss") } });
    const QByteArray name = id.toLatin1();
    const auto idle = [&]() { return !tv.status(id).value(QLatin1String("busy")).toBool(); };
    CHECK(waitFor([&]() { return !tv.channels().isEmpty() && idle(); }));
    // (an account that did not change keeps its session: one sign-in for two updates)
    tv.ask(opOf("refresh", name.constData()));
    CHECK(waitFor([&]() { return lists >= 2 && idle(); }));
    CHECK(logins == 1);
    const QJsonValue key = tv.channels().at(0).toObject().value(QLatin1String("key"));
    const auto play = [&]() { tv.ask({ { QStringLiteral("op"), QStringLiteral("play") }, { QStringLiteral("key"), key } }); };
    // (a channel opened twice: with the session of the update, then with the
    // one a channel signed in to itself when that had run out)
    play();
    play();
    CHECK(logins == 1);
    expired = true;
    play();
    play();
    CHECK(logins == 2);
    hold = true;
    expired = true;
    std::thread player(play);
    CHECK(waitFor([&]() { return signingIn.load(); }));
    CHECK(!tv.ask(opOf("signOut", name.constData())).contains(QLatin1String("error")));
    // (the worker is free: what Sign Out posts has run before the sign-in ends)
    CHECK(waitFor([&]() { return tv.channels().isEmpty() && !QDir(tv.sourceDir(id)).exists(); }));
    release = true;
    player.join();
    hold = false;
    const int before = lists;
    tv.ask(opOf("enableSource", name.constData(), { { QStringLiteral("enabled"), true } }));
    tv.ask(opOf("refresh", name.constData()));
    CHECK(waitFor([&]() { return lists > before || refused > 0; }));
    CHECK(waitFor(idle));
    CHECK(lists == before && tv.channels().isEmpty() && logins == 3);
}

// Sign Out while the worker is busy: the account's channels leave the list
// with the press, not when the job Sign Out posts gets its turn. (they stayed
// listed, and a list with the login in its links stayed playable, for as long
// as the update before it took)
void testSignedOutChannelsAtOnce(const QString& dir, const QString& fixtures)
{
    FakeHost host;
    host.hasKeystore = true;
    std::atomic<bool> hold { false }, held { false }, release { false };
    const QByteArray login = answerOf(fixtures, QStringLiteral("jellyfin-login"));
    const QByteArray channels = answerOf(fixtures, QStringLiteral("jellyfin-channels"));
    const QByteArray programs = answerOf(fixtures, QStringLiteral("jellyfin-programs"));
    host.onCall = [&](const HttpCall& c) {
        if (c.url.contains(QLatin1String("/AuthenticateByName")))
            return HttpReply { 200, login, {} };
        if (c.url.contains(QLatin1String("/LiveTv/Channels")))
        {
            if (hold)
            {
                held = true;
                CHECK(waitFor([&]() { return release.load(); }));
            }
            return HttpReply { 200, channels, {} };
        }
        return c.url.contains(QLatin1String("/LiveTv/Programs")) ? HttpReply { 200, programs, {} } : HttpReply();
    };
    Tv tv(host, dir);
    const QString id = tv.add({ { QStringLiteral("kind"), QStringLiteral("jellyfin") }, { QStringLiteral("server"), QStringLiteral("http://tv.example:8096") },
                                { QStringLiteral("username"), QStringLiteral("bob") }, { QStringLiteral("password"), QStringLiteral("p4ss") } });
    const QByteArray name = id.toLatin1();
    const auto idle = [&]() { return !tv.status(id).value(QLatin1String("busy")).toBool(); };
    CHECK(waitFor([&]() { return !tv.channels().isEmpty() && idle(); }));
    // (the worker held in the server's answer: only Sign Out itself can empty
    // the list and remove the lists)
    hold = true;
    tv.ask(opOf("refresh", name.constData()));
    CHECK(waitFor([&]() { return held.load(); }));
    CHECK(!tv.ask(opOf("signOut", name.constData())).contains(QLatin1String("error")));
    CHECK(tv.channels().isEmpty() && !QDir(tv.sourceDir(id)).exists());
    release = true;
    // (and the update that was let go brings nothing back. Too early a look
    // only proves less: it cannot fail on its own)
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    CHECK(tv.channels().isEmpty() && !QDir(tv.sourceDir(id)).exists());
}

// A source whose secrets went to the file (there was no keystore) moves to the
// keystore there is now, once: one that refuses them is not asked at each start
void testMovedOnce(const QString& dir)
{
    const QString path = dir + QStringLiteral("/data/sources.json");
    CHECK(QDir().mkpath(dir + QStringLiteral("/data")) && writeFile(path, R"({"version":1,"sources":[
        {"id":"m1","kind":"m3u","name":"One","url":"https://lists.example/1.m3u?token=t1","epg":["https://epg.example/a.xml?token=t1"],"password":"","key":""},
        {"id":"h1","kind":"hdhomerun","name":"Two","server":"192.0.2.7","url":"","epg":[],"password":"","key":""}]})"));
    FakeHost host;
    const auto stores = [&]() { return host.secretCalls(QStringLiteral("store")).size(); };
    const auto start = [&]() {
        Tv tv(host, dir);
        CHECK(waitFor([&]() { return !tv.status(QStringLiteral("m1")).value(QLatin1String("busy")).toBool(); }));
        CHECK(tv.ask(opOf("getSource", "m1")).value(QLatin1String("source")).toObject().value(QLatin1String("url")).toString().endsWith(QLatin1String("t1")));
        tv.ask(opOf("moveSource", "h1", { { QStringLiteral("index"), 0 } }));
        CHECK(waitFor([&]() { return tv.status(QStringLiteral("m1")).value(QLatin1String("error")).toString() != QString(); }));
    };
    // none there: in the file, asked for again at the next start
    start();
    CHECK(fileOf(path).contains("token=t1") && !fileOf(path).contains("\"keystore\""));
    // one that refuses: in the file, and not asked again
    host.hasKeystore = true;
    host.refusesStores = true;
    start();
    CHECK(fileOf(path).contains("token=t1") && fileOf(path).contains("\"keystore\": false"));
    const auto asked = stores();
    start();
    CHECK(stores() == asked);
    // (one with nothing to keep is not asked for at all)
    const auto calls = host.secretCalls();
    CHECK(std::none_of(calls.cbegin(), calls.cend(), [](const FakeHost::SecretCall& c) { return c.id == QLatin1String("h1"); }));
    // as 0.9.15 left it, and a keystore: moved
    QByteArray old = fileOf(path);
    CHECK(writeFile(path, old.replace("\"keystore\": false,", "")));
    host.refusesStores = false;
    start();
    CHECK(!fileOf(path).contains("token=t1") && fileOf(path).count("\"keystore\": true") == 1);
    start();
    CHECK(stores() == asked + 1);
}

// VLC taken back to 0.9.15, which writes an empty list of guides and a guide
// turned off by its address, and forward again: the keystore's guides and its
// server's login are not stored over
void testBackAndForth(const QString& dir)
{
    const QString path = dir + QStringLiteral("/data/sources.json");
    CHECK(QDir().mkpath(dir + QStringLiteral("/data")) && writeFile(path, R"({"version":1,"sources":[
        {"id":"x1","kind":"xtream","name":"One","server":"http://panel.example","username":"me","epg":[],"epgOff":["https://epg.example/off.xml?token=t2"],"keystore":true}]})"));
    FakeHost host;
    host.hasKeystore = true;
    host.putSecret(QStringLiteral("x1"), R"({"url":"","password":"p1","key":"","epg":["https://epg.example/a.xml?token=t1"],"server":"http://u:pw@panel.example"})");
    for (int start = 0; start < 2; ++start)
    {
        Tv tv(host, dir);
        CHECK(waitFor([&]() { return !fileOf(path).contains("token=t2"); }));
        const QByteArray s = QJsonDocument(tv.ask(opOf("getSource", "x1"))).toJson();
        CHECK(s.contains("token=t1") && s.contains("u:pw@panel.example"));
    }
    for (const FakeHost::SecretCall& c : host.secretCalls(QStringLiteral("store")))
        CHECK(c.data.contains("token=t1") && c.data.contains("u:pw@"));
    // the same, the keystore taking nothing new: its last guide removed stays removed
    const QString own = dir + QStringLiteral("/removed"), file = own + QStringLiteral("/data/sources.json");
    CHECK(QDir().mkpath(own + QStringLiteral("/data")) && writeFile(file, R"({"version":1,"sources":[
        {"id":"m1","kind":"m3u","name":"One","epg":[],"epgOff":["https://epg.example/off.xml?token=t2"],"keystore":true}]})"));
    host.putSecret(QStringLiteral("m1"), R"({"url":"https://lists.example/1.m3u","password":"","key":"","epg":["https://epg.example/a.xml?token=t1"]})");
    host.refusesStores = true;
    const auto guides = [](Tv& tv) { return tv.ask(opOf("getSource", "m1")).value(QLatin1String("source")).toObject().value(QLatin1String("epg")).toArray(); };
    {
        Tv tv(host, own);
        CHECK(waitFor([&]() { return guides(tv).size() == 1 && !host.secretCalls(QStringLiteral("store")).isEmpty(); }));
        CHECK(!tv.ask(opOf("removeGuide", "m1", { { QStringLiteral("guide"), QString::fromLatin1(QCryptographicHash::hash("https://epg.example/a.xml?token=t1", QCryptographicHash::Sha1).toHex().left(16)) } })).contains(QLatin1String("error")));
        CHECK(guides(tv).isEmpty());
    }
    Tv tv(host, own);
    CHECK(waitFor([&]() { return host.secretCalls(QStringLiteral("load")).size() > 0 && !tv.status(QStringLiteral("m1")).value(QLatin1String("busy")).toBool(); }));
    CHECK(guides(tv).isEmpty());
}

// 2: a job that throws (out of memory) is given up, the worker goes on and
// stops as always; no source stays busy
void testThrowingJob(const QString& dir)
{
    FakeHost host;
    std::atomic<int> attempts { 0 };
    host.onDownload = [&](const QString& url, const QString& path) {
        if (!url.endsWith(QLatin1String("/list.m3u")))
            return false;
        if (attempts++ == 0)
            throw std::runtime_error("out of memory, say");
        return writeFile(path, "#EXTM3U\n#EXTINF:-1,A\nhttp://s/a\n");
    };
    Tv tv(host, dir);
    const QString id = tv.add(m3uSource());
    CHECK(waitFor([&]() { return !host.logs().filter(QStringLiteral("a task failed")).isEmpty(); }));
    CHECK(waitFor([&]() { return !tv.status(id).value(QLatin1String("busy")).toBool(); }));
    tv.ask({ { QStringLiteral("op"), QStringLiteral("refresh") }, { QStringLiteral("id"), id } });
    CHECK(waitFor([&]() { return tv.channels().size() == 1; }));
    // (the start may have refreshed it too, before the refresh asked)
    CHECK(attempts >= 2);
}

// 4: thousands of entries of one name: their keys #2, #3... at once (the
// suffix looked for from #2 each time took minutes under the lock)
void testDuplicates(const QString& dir)
{
    const int count = 30000;
    // the first, then one whose own name is the key the second would get
    // (skipped, as before), then the others of that name, and one more whose
    // name is a key given already
    QByteArray m3u = "#EXTM3U\n#EXTINF:-1,Same\nhttp://s/first\n#EXTINF:-1,Same#2\nhttp://s/own\n";
    for (int i = 1; i < count; ++i)
        m3u += "#EXTINF:-1,Same\nhttp://s/" + QByteArray::number(i) + "\n";
    m3u += "#EXTINF:-1,Same#5\nhttp://s/late\n";
    const int total = count + 2;
    FakeHost host;
    host.onDownload = [&](const QString& url, const QString& path) {
        return url.endsWith(QLatin1String("/list.m3u")) && writeFile(path, m3u);
    };
    Tv tv(host, dir);
    QElapsedTimer took;
    took.start();
    const QString id = tv.add(m3uSource());
    QJsonArray list;
    // (asked every 100 ms, two minutes at most: the list is large to answer)
    while (took.elapsed() < 120000)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
        list = tv.channels();
        if (list.size() == total)
            break;
    }
    CHECK(list.size() == total);
    std::printf("%d entries of one name: their channels in %lld ms\n", total, (long long)took.elapsed());
    CHECK(took.elapsed() < 30000);
    if (list.size() != total)
        return;
    QSet<QString> keys;
    for (const QJsonValue& v : list)
        keys.insert(v.toObject().value(QLatin1String("key")).toString());
    CHECK(keys.size() == total);
    auto keyAt = [&](int i) { return list.at(i).toObject().value(QLatin1String("key")).toString(); };
    const QString base = id + QStringLiteral("/n:Same");
    // the same keys as before (favourites and the last channel are kept by
    // them): #2 is the list's own, the next ones #3, #4...
    CHECK(keyAt(0) == base);
    CHECK(keyAt(1) == base + QStringLiteral("#2"));
    CHECK(keyAt(2) == base + QStringLiteral("#3"));
    CHECK(keyAt(3) == base + QStringLiteral("#4"));
    CHECK(keyAt(count) == base + QStringLiteral("#%1").arg(count + 1));
    CHECK(keyAt(count + 1) == base + QStringLiteral("#5#2"));
}

// 8: the refreshes by themselves: after the period; failed, 15 minutes after
// the last, then 30, 60... up to the period (never a sign-in every minute)
void testBackOff()
{
    using iptv::refreshDue;
    using iptv::retryDelaySecs;
    CHECK(retryDelaySecs(0, 24) == 86400);
    CHECK(retryDelaySecs(1, 24) == 900);
    CHECK(retryDelaySecs(2, 24) == 1800);
    CHECK(retryDelaySecs(3, 24) == 3600);
    CHECK(retryDelaySecs(7, 24) == 57600);
    CHECK(retryDelaySecs(8, 24) == 86400);
    CHECK(retryDelaySecs(1000, 24) == 86400);
    CHECK(retryDelaySecs(3, 6) == 3600 && retryDelaySecs(6, 6) == 21600);
    CHECK(retryDelaySecs(1, 0) < 0);
    const qint64 now = 1800000000;
    // never refreshed, or older than the period
    CHECK(refreshDue(now, 0, 0, 0, 24));
    CHECK(!refreshDue(now, now - 100, now - 100, 0, 24));
    CHECK(refreshDue(now, now - 86401, now - 86401, 0, 24));
    // failed once (a password refused): not a minute later, nor the next
    // checks, but 15 minutes after
    CHECK(!refreshDue(now, 0, now - 60, 1, 24));
    CHECK(!refreshDue(now, now - 90000, now - 120, 1, 24));
    CHECK(!refreshDue(now, 0, now - 899, 1, 24));
    CHECK(refreshDue(now, 0, now - 900, 1, 24));
    CHECK(!refreshDue(now, 0, now - 3599, 3, 24));
    CHECK(refreshDue(now, 0, now - 3600, 3, 24));
    CHECK(!refreshDue(now, 0, now - 86399, 40, 24));
    CHECK(refreshDue(now, 0, now - 86400, 40, 24));
    // "Never" refreshed by itself
    CHECK(!refreshDue(now, 0, 0, 0, 0));
    CHECK(!refreshDue(now, 0, 0, 5, 0));
    // an HDHomeRun: its guide of some hours, every 3 (never stays never)
    using iptv::refreshHoursOf;
    CHECK(refreshHoursOf(QStringLiteral("hdhomerun"), 24) == 3 && refreshHoursOf(QStringLiteral("hdhomerun"), 1) == 1);
    CHECK(refreshHoursOf(QStringLiteral("hdhomerun"), 0) == 0 && refreshHoursOf(QStringLiteral("m3u"), 24) == 24);
    // the checks of one day of a source always refused: a sign-in a minute
    // was 1440; now at most 15, 30, 60... minutes apart
    int signIns = 0, failed = 0;
    qint64 last = 0;
    for (qint64 t = now; t < now + 86400; t += 60)
        if (refreshDue(t, 0, last, failed, 24))
        {
            ++signIns;
            ++failed;
            last = t;
        }
    std::printf("a source always refused: %d sign-ins in a day\n", signIns);
    CHECK(signIns <= 8);
}

const QByteArray kAccount = R"({"user_info":{"username":"me","password":"secret","auth":1,"status":"Active","exp_date":"1893456000"},"server_info":{}})";
const QByteArray kStreams = R"([{"stream_id":1,"name":"One","category_id":"3"},{"stream_id":2,"name":"Two","category_id":"3"}])";
const QByteArray kCategories = R"([{"category_id":"3","category_name":"News"}])";
const QByteArray kFilms = R"([{"stream_id":7,"name":"Film","category_id":"5"}])";

// 9, 10: an answer cut short never replaces the one kept; the films written
// by several threads at once are always there whole
void testCutShortAndConcurrent(const QString& dir)
{
    FakeHost host;
    std::atomic<bool> cutShort { false }, none { false };
    std::atomic<int> delayMs { 0 };
    host.onFetch = [&](const QString& url) -> QByteArray {
        if (delayMs > 0)
            std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
        if (none && url.contains(QLatin1String("action=get_vod")))
            return url.contains(QLatin1String("streams")) ? "[]" : R"({"error":"too many requests"})";
        auto truncated = [](const QByteArray& json) { return json.left(json.size() / 2); };
        if (url.contains(QLatin1String("action=get_live_streams")))
            return cutShort ? truncated(kStreams) : kStreams;
        if (url.contains(QLatin1String("action=get_live_categories")))
            return cutShort ? truncated(kCategories) : kCategories;
        if (url.contains(QLatin1String("action=get_vod_streams")))
            return cutShort ? truncated(kFilms) : kFilms;
        if (url.contains(QLatin1String("action=get_vod_categories")))
            return cutShort ? QByteArray("[{\"categ") : QByteArray(R"([{"category_id":"5","category_name":"Films"}])");
        if (url.contains(QLatin1String("action=")))
            return "[]";
        return kAccount;
    };
    Tv tv(host, dir);
    const QString id = tv.add({ { QStringLiteral("kind"), QStringLiteral("xtream") },
                                { QStringLiteral("server"), QStringLiteral("http://panel.example") },
                                { QStringLiteral("username"), QStringLiteral("me") },
                                { QStringLiteral("password"), QStringLiteral("secret") } });
    CHECK(waitFor([&]() { return tv.channels().size() == 2; }));
    CHECK(waitFor([&]() { return !tv.status(id).value(QLatin1String("busy")).toBool(); }));
    const QString streamsPath = tv.sourceDir(id) + QStringLiteral("/live_streams.json");
    QFile kept(streamsPath);
    CHECK(kept.open(QIODevice::ReadOnly) && kept.readAll() == kStreams);
    kept.close();
    auto films = [&](bool force) {
        return tv.ask({ { QStringLiteral("op"), QStringLiteral("vod") }, { QStringLiteral("id"), id },
                        { QStringLiteral("kind"), QStringLiteral("movie") }, { QStringLiteral("force"), force } })
            .value(QLatin1String("items")).toArray();
    };
    CHECK(films(false).size() == 1);
    CHECK(films(false).at(0).toObject().value(QLatin1String("category")).toString() == QStringLiteral("Films"));

    // no films in the answer: the ones kept stay, and their place
    none = true;
    CHECK(films(true).size() == 1);
    CHECK(films(true).at(0).toObject().value(QLatin1String("category")).toString() == QStringLiteral("Films"));
    const int asked = host.fetchesOf(QStringLiteral("action=get_series_categories"));
    tv.ask({ { QStringLiteral("op"), QStringLiteral("refresh") }, { QStringLiteral("id"), id } });
    CHECK(waitFor([&]() { return host.fetchesOf(QStringLiteral("action=get_series_categories")) > asked
                                 && !tv.status(id).value(QLatin1String("busy")).toBool(); }));
    CHECK(tv.status(id).value(QLatin1String("vod")).toBool());
    none = false;

    // the connection lost in the middle of the answers: what was kept stays
    cutShort = true;
    const int before = host.fetchesOf(QStringLiteral("action=get_live_streams"));
    tv.ask({ { QStringLiteral("op"), QStringLiteral("refresh") }, { QStringLiteral("id"), id } });
    CHECK(waitFor([&]() { return host.fetchesOf(QStringLiteral("action=get_live_streams")) > before; }));
    CHECK(waitFor([&]() {
        const QJsonObject s = tv.status(id);
        return !s.value(QLatin1String("busy")).toBool() && !s.value(QLatin1String("error")).toString().isEmpty();
    }));
    CHECK(tv.channels().size() == 2);
    CHECK(kept.open(QIODevice::ReadOnly) && kept.readAll() == kStreams);
    kept.close();
    QFile categories(tv.sourceDir(id) + QStringLiteral("/live_categories.json"));
    CHECK(categories.open(QIODevice::ReadOnly) && categories.readAll() == kCategories);
    const QJsonArray stillThere = films(true);
    CHECK(stillThere.size() == 1);
    CHECK(stillThere.at(0).toObject().value(QLatin1String("category")).toString() == QStringLiteral("Films"));
    cutShort = false;

    // the films asked again by several threads at once: written each time,
    // always read whole (one shared part file, the one there removed before
    // the rename, made some answers empty)
    delayMs = 2;
    std::atomic<int> empty { 0 };
    std::vector<std::thread> threads;
    for (int t = 0; t < 8; ++t)
        threads.emplace_back([&]() {
            for (int i = 0; i < 25; ++i)
                if (films(true).size() != 1)
                    ++empty;
        });
    for (std::thread& t : threads)
        t.join();
    delayMs = 0;
    std::printf("films written by 8 threads at once: %d of 200 answers without them\n", int(empty));
    CHECK(empty == 0);
    const QStringList left = QDir(tv.sourceDir(id)).entryList(QDir::Files);
    for (const QString& name : left)
        CHECK(name.endsWith(QLatin1String(".json")));
    // (b) the API's answers wait 30 s at most for their next bytes
    const QList<int> idle = host.fetchIdle();
    CHECK(!idle.isEmpty());
    for (const int secs : idle)
        CHECK(secs == iptv::kIdleSecs);
}

// An account that answers no channels (an empty list, an error object) with
// HTTP 200: the ones kept stay, and it is asked again later, not every minute
void testNoChannelsAnswered(const QString& dir)
{
    FakeHost host;
    std::mutex lock;
    QByteArray streams = kStreams;
    host.onFetch = [&](const QString& url) -> QByteArray {
        std::lock_guard<std::mutex> guard(lock);
        if (url.contains(QLatin1String("action=get_live_streams")))
            return streams;
        if (url.contains(QLatin1String("action=get_live_categories")))
            return streams == kStreams ? kCategories : QByteArray("[]");
        return url.contains(QLatin1String("action=")) ? QByteArray("[]") : kAccount;
    };
    QString id;
    {
        Tv tv(host, dir);
        id = tv.add({ { QStringLiteral("kind"), QStringLiteral("xtream") },
                      { QStringLiteral("server"), QStringLiteral("http://panel.example") },
                      { QStringLiteral("username"), QStringLiteral("me") },
                      { QStringLiteral("password"), QStringLiteral("secret") } });
        CHECK(waitFor([&]() { return tv.channels().size() == 2; }));
        for (const QByteArray& answer : { QByteArray("[]"), QByteArray("{}"), QByteArray(R"({"user_info":{"auth":0}})"),
                                          QByteArray(R"({"error":"too many requests"})") })
        {
            CHECK(waitFor([&]() { return !tv.status(id).value(QLatin1String("busy")).toBool(); }));
            {
                std::lock_guard<std::mutex> guard(lock);
                streams = answer;
            }
            const int before = host.fetchesOf(QStringLiteral("action=get_series_categories"));
            tv.ask({ { QStringLiteral("op"), QStringLiteral("refresh") }, { QStringLiteral("id"), id } });
            CHECK(waitFor([&]() { return host.fetchesOf(QStringLiteral("action=get_series_categories")) > before
                                         && !tv.status(id).value(QLatin1String("busy")).toBool(); }));
            CHECK(tv.status(id).value(QLatin1String("error")).toString() == QLatin1String("no channels"));
            CHECK(tv.channels().size() == 2);
            CHECK(fileOf(tv.sourceDir(id) + QStringLiteral("/live_streams.json")) == kStreams);
            CHECK(fileOf(tv.sourceDir(id) + QStringLiteral("/live_categories.json")) == kCategories);
        }
        // (a failure: the next one by itself is 15 minutes later, then 30...)
        CHECK(host.logs().join(u' ').contains(QLatin1String("again in 15 min")));
        CHECK(host.logs().join(u' ').contains(QLatin1String("again in 30 min")));
    }
    // an empty list an older version kept: said, a failure too
    CHECK(writeFile(dir + QStringLiteral("/cache/sources/") + id + QStringLiteral("/live_streams.json"), "[]"));
    Tv tv(host, dir);
    CHECK(waitFor([&]() { return tv.status(id).value(QLatin1String("error")).toString() == QLatin1String("no channels"); }));
}

// A list not in UTF-8: in the code page of the interface's language
void testListLanguage(const QString& dir)
{
    FakeHost host;
    host.onDownload = [](const QString& url, const QString& path) {
        return url.endsWith(QLatin1String("/list.m3u")) && writeFile(path, "#EXTM3U\n#EXTINF:-1,\xf2\xf8\xe5\xf5\nhttp://s.example.com/1\n");
    };
    iptv::Service service(host, dir + QStringLiteral("/data"), dir + QStringLiteral("/cache"), kCatalog);
    service.request({ { QStringLiteral("op"), QStringLiteral("setOptions") }, { QStringLiteral("language"), QStringLiteral("he_IL") } });
    service.request({ { QStringLiteral("op"), QStringLiteral("start") } });
    service.request({ { QStringLiteral("op"), QStringLiteral("addSource") }, { QStringLiteral("source"), m3uSource() } });
    CHECK(waitFor([&]() {
        return service.request({ { QStringLiteral("op"), QStringLiteral("channels") } }).value(QLatin1String("channels")).toArray()
                   .at(0).toObject().value(QLatin1String("name")).toString() == QString::fromUtf8("ערוץ");
    }));
    CHECK(service.waitStopped(5000));
}

// An account of films alone: its films are there, and it is no failure; one
// with channels that answers none of them still says so
void testFilmsAlone(const QString& dir)
{
    FakeHost host;
    std::atomic<bool> live { false }, noCategories { false }, noFilms { false };
    host.onFetch = [&](const QString& url) -> QByteArray {
        if (url.contains(QLatin1String("action=get_vod_streams")))
            return noFilms ? QByteArray("[]") : kFilms;
        if (noCategories && url.contains(QLatin1String("action=get_vod_categories")))
            return "[]";
        if (url.contains(QLatin1String("action=get_live_streams")) && live)
            return kStreams;
        if (url.contains(QLatin1String("action=get_vod_categories")))
            return R"([{"category_id":"5","category_name":"Films"}])";
        return url.contains(QLatin1String("action=")) ? QByteArray("[]") : kAccount;
    };
    QString id;
    const auto right = [&](Tv& tv, int channels, const char* error) {
        CHECK(waitFor([&]() { return tv.status(id).value(QLatin1String("vod")).toBool()
                                     && !tv.status(id).value(QLatin1String("busy")).toBool(); }));
        const QJsonObject s = tv.status(id);
        CHECK(s.value(QLatin1String("error")).toString() == QLatin1String(error));
        CHECK(!s.value(QLatin1String("series")).toBool() && s.value(QLatin1String("updated")).toDouble() > 0);
        CHECK(tv.channels().size() == channels);
    };
    const auto refresh = [&](Tv& tv) {
        const int before = host.fetchesOf(QStringLiteral("action=get_series_categories"));
        tv.ask({ { QStringLiteral("op"), QStringLiteral("refresh") }, { QStringLiteral("id"), id } });
        CHECK(waitFor([&]() { return host.fetchesOf(QStringLiteral("action=get_series_categories")) > before; }));
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    };
    {
        Tv tv(host, dir);
        id = tv.add({ { QStringLiteral("kind"), QStringLiteral("xtream") },
                      { QStringLiteral("server"), QStringLiteral("http://panel.example.com") },
                      { QStringLiteral("username"), QStringLiteral("me") },
                      { QStringLiteral("password"), QStringLiteral("made-up") } });
        right(tv, 0, "");
        refresh(tv);
        right(tv, 0, "");
        CHECK(host.logs().filter(QStringLiteral("could not be refreshed")).isEmpty());
    }
    Tv tv(host, dir);
    right(tv, 0, "");
    live = true;
    refresh(tv);
    right(tv, 2, "");
    live = false;
    refresh(tv);
    right(tv, 2, "no channels");
    // the films gone: only when the list itself is empty too
    live = true;
    noCategories = true;
    refresh(tv);
    right(tv, 2, "");
    noFilms = true;
    // (a refresh nobody asked for takes nothing away: here an edit's)
    const int asked = host.fetchesOf(QStringLiteral("action=get_series_categories"));
    tv.ask(updateOf(id.toLatin1().constData(), { { QStringLiteral("kind"), QStringLiteral("xtream") },
                                                 { QStringLiteral("server"), QStringLiteral("http://panel.example.com/") },
                                                 { QStringLiteral("username"), QStringLiteral("me") } }));
    CHECK(waitFor([&]() { return host.fetchesOf(QStringLiteral("action=get_series_categories")) > asked; }));
    right(tv, 2, "");
    refresh(tv);
    CHECK(waitFor([&]() { return !tv.status(id).value(QLatin1String("vod")).toBool(); }));
    CHECK(tv.channels().size() == 2);
}

// Edited to another account that has nothing: nothing of the one before is
// left, a refresh and a list of its films on their way included. Another
// password alone: the same account, all of it stays
void testAnotherAccount(const QString& dir)
{
    FakeHost host;
    std::atomic<bool> none { false }, hold { false };
    host.onFetch = [&](const QString& url) -> QByteArray {
        if (hold && url.contains(QLatin1String("username=me&")) && url.contains(QLatin1String("streams")))
            waitFor([&]() { return !hold; });
        if (!url.contains(QLatin1String("action=")))
            return kAccount;
        if (none || !url.contains(QLatin1String("username=me&")))
            return "[]";
        if (url.contains(QLatin1String("action=get_live_streams")))
            return kStreams;
        if (url.contains(QLatin1String("action=get_vod_categories")))
            return R"([{"category_id":"5","category_name":"Films"}])";
        return url.contains(QLatin1String("action=get_vod_streams")) ? kFilms : QByteArray("[]");
    };
    const auto account = [](const char* user, const char* password) {
        return QJsonObject { { QStringLiteral("kind"), QStringLiteral("xtream") },
                             { QStringLiteral("server"), QStringLiteral("http://panel.example.com") },
                             { QStringLiteral("username"), QLatin1String(user) },
                             { QStringLiteral("password"), QLatin1String(password) } };
    };
    Tv tv(host, dir);
    const QString id = tv.add(account("me", "made-up"));
    const auto films = [&](bool force) {
        return tv.ask({ { QStringLiteral("op"), QStringLiteral("vod") }, { QStringLiteral("id"), id },
                        { QStringLiteral("kind"), QStringLiteral("movie") }, { QStringLiteral("force"), force } })
            .value(QLatin1String("items")).toArray().size();
    };
    const auto settled = [&](const char* error) {
        return waitFor([&]() {
            const QJsonObject s = tv.status(id);
            return !s.value(QLatin1String("busy")).toBool() && s.value(QLatin1String("error")).toString() == QLatin1String(error);
        });
    };
    CHECK(waitFor([&]() { return tv.channels().size() == 2 && tv.status(id).value(QLatin1String("vod")).toBool(); }));
    CHECK(settled("") && films(false) == 1);

    none = true;
    CHECK(!tv.ask(updateOf(id.toLatin1().constData(), account("me", "another"))).contains(QLatin1String("error")));
    CHECK(settled("no channels"));
    CHECK(tv.channels().size() == 2 && tv.status(id).value(QLatin1String("vod")).toBool() && films(true) == 1);
    none = false;

    hold = true;
    const QString lists = QStringLiteral("action=get_live_streams"), filmsAsked = QStringLiteral("action=get_vod_streams");
    const int before = host.fetchesOf(lists), filmsBefore = host.fetchesOf(filmsAsked);
    tv.ask(opOf("refresh", id.toLatin1().constData()));
    std::thread late([&]() { CHECK(films(true) == 0); });
    CHECK(waitFor([&]() { return host.fetchesOf(lists) > before && host.fetchesOf(filmsAsked) > filmsBefore; }));
    CHECK(!tv.ask(updateOf(id.toLatin1().constData(), account("you", "another"))).contains(QLatin1String("error")));
    hold = false;
    late.join();
    CHECK(waitFor([&]() { return host.fetchesOf(lists) > before + 1 && tv.channels().isEmpty(); }));
    CHECK(settled("no channels"));
    CHECK(tv.channels().isEmpty() && !tv.status(id).value(QLatin1String("vod")).toBool() && films(false) == 0);
    CHECK(!QFile::exists(tv.sourceDir(id) + QStringLiteral("/live_streams.json")));
    CHECK(!QFile::exists(tv.sourceDir(id) + QStringLiteral("/vod_streams.json")));
}

// A wrong answer with HTTP 200 (a page of the provider, a list without
// channels, a guide without programmes), or a guide that fails, never
// replaces the list and the guide kept
void testWrongAnswers(const QString& dir, const QString& fixtures)
{
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    const QByteArray list = "#EXTM3U url-tvg=\"https://epg.example.com/g.xml\"\n#EXTINF:-1 tvg-id=\"a.uk\",A\nhttp://s.example.com/a\n";
    const QByteArray guide = "<tv><channel id=\"a.uk\"><display-name>A</display-name></channel><programme start=\""
                             + xmltvTime(now - 3600) + "\" stop=\"" + xmltvTime(now + 3600)
                             + "\" channel=\"a.uk\"><title>T</title></programme></tv>";
    const QByteArray page = "<!DOCTYPE html><html><body>Too many requests</body></html>";
    std::mutex lock;
    QByteArray listNow = list, guideNow = guide;
    int guideStatus = 200;
    bool wrong = false;
    const auto set = [&](const QByteArray& l, const QByteArray& g, int status = 200) {
        std::lock_guard<std::mutex> guard(lock);
        listNow = l;
        guideNow = g;
        guideStatus = status;
        wrong = l != list || g != guide || status != 200;
    };
    FakeHost host;
    host.onDownload = [&](const QString& url, const QString& path) {
        std::lock_guard<std::mutex> guard(lock);
        if (url.startsWith(QLatin1String("file:")))
            return writeFile(path, fileOf(QUrl(url).toLocalFile()));
        return url.endsWith(QLatin1String("/list.m3u")) ? writeFile(path, listNow)
                                                         : url.endsWith(QLatin1String("/g.xml")) && writeFile(path, guideNow);
    };
    host.onCall = [&](const HttpCall& c) {
        std::lock_guard<std::mutex> guard(lock);
        const auto is = [&c](const char* part) { return c.url.contains(QLatin1String(part)); };
        if (is("/list.m3u") || is("/playlist/") || is("/channels.m3u"))
            return HttpReply { 200, listNow, {} };
        if (is("/xmltv"))
            return HttpReply { guideStatus, guideNow, {} };
        for (const char* part : { "/LiveTv/Programs", "channel.listings", "hdhomerun.com" })
            if (is(part) && wrong)
                return HttpReply { guideStatus, guideNow, {} };
        const QList<QPair<const char*, const char*>> answers = {
            { "/AuthenticateByName", "jellyfin-login" }, { "/LiveTv/Channels", "jellyfin-channels" },
            { "/LiveTv/Programs", "jellyfin-programs" }, { "session.initiate", "nextpvr-initiate" },
            { "session.login", "nextpvr-login-ok" }, { "channel.list&", "nextpvr-channels" },
            { "channel.listings", "nextpvr-listings" }, { "/discover.json", "hdhr-discover" },
            { "/lineup.json", "hdhr-lineup" }, { "hdhomerun.com", "hdhr-guide" } };
        for (const auto& [part, name] : answers)
            if (is(part))
                return HttpReply { 200, answerOf(fixtures, QLatin1String(name)), {} };
        return HttpReply();
    };
    const auto idle = [](Tv& tv, const QString& id) { return !tv.status(id).value(QLatin1String("busy")).toBool(); };
    // (its last guide an hour old: one of the last minute is not asked again)
    const auto refresh = [&](Tv& tv, const QString& id, const QString& guidePath) {
        QFile file(guidePath);
        if (!guidePath.isEmpty() && file.open(QIODevice::ReadWrite))
            file.setFileTime(QDateTime::currentDateTime().addSecs(-3600), QFileDevice::FileModificationTime);
        file.close();
        const qsizetype asked = host.calls().size() + host.downloads().size();
        tv.ask({ { QStringLiteral("op"), QStringLiteral("refresh") }, { QStringLiteral("id"), id } });
        CHECK(waitFor([&]() { return host.calls().size() + host.downloads().size() > asked && idle(tv, id); }));
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        CHECK(waitFor([&]() { return idle(tv, id); }));
    };

    // a playlist, by its link alone and behind a login
    for (const bool login : { false, true })
    {
        set(list, guide);
        Tv tv(host, dir + (login ? QStringLiteral("/login") : QStringLiteral("/link")));
        QJsonObject source = m3uSource(QStringLiteral("https://lists.example.com/list.m3u"));
        if (login)
        {
            source.insert(QLatin1String("username"), QStringLiteral("me"));
            source.insert(QLatin1String("password"), QStringLiteral("made-up"));
        }
        const QString id = tv.add(source);
        const auto withGuide = [&]() { return tv.status(id).value(QLatin1String("withGuide")).toInt(); };
        CHECK(waitFor([&]() { return tv.channels().size() == 1 && withGuide() == 1 && idle(tv, id); }));
        const QString listPath = tv.sourceDir(id) + QStringLiteral("/playlist.m3u");
        const QDir guides(tv.dir + QStringLiteral("/cache/guides"));
        const QStringList names = guides.entryList({ QStringLiteral("*.xmltv") }, QDir::Files);
        CHECK(names.size() == 1 && fileOf(listPath) == list);
        const QString guidePath = guides.filePath(names.value(0));
        for (const QByteArray& answer : { page, QByteArray("#EXTM3U\n#EXTINF:-1,Expired\n"),
                                          QByteArray("#EXTM3U\n#EXT-X-TARGETDURATION:6\n#EXTINF:6,\nseg1.ts\n") })
        {
            set(answer, guide);
            refresh(tv, id, guidePath);
            CHECK(!tv.status(id).value(QLatin1String("error")).toString().isEmpty());
            CHECK(tv.channels().size() == 1 && fileOf(listPath) == list);
        }
        for (const QByteArray& answer : { page, QByteArray("<tv></tv>"), QByteArray("{\"error\":1}") })
        {
            set(list, answer);
            refresh(tv, id, guidePath);
            CHECK(tv.status(id).value(QLatin1String("error")).toString().isEmpty());
            CHECK(withGuide() == 1 && fileOf(guidePath) == guide);
            CHECK(tv.status(id).value(QLatin1String("guides")).toArray().at(0).toObject().value(QLatin1String("error")).toString()
                  == QLatin1String("the guide could not be read"));
        }
        // a good one again: taken
        const QByteArray newer = QByteArray(guide).replace("<title>T<", "<title>U<");
        set(list, newer);
        refresh(tv, id, guidePath);
        CHECK(fileOf(guidePath) == newer && withGuide() == 1);
        // the one kept without programmes: another one without is no error
        const QByteArray bare = "<tv><channel id=\"a.uk\"/></tv>";
        CHECK(writeFile(guidePath, "<tv></tv>"));
        set(list, bare);
        refresh(tv, id, guidePath);
        CHECK(fileOf(guidePath) == bare);
        CHECK(tv.status(id).value(QLatin1String("guides")).toArray().at(0).toObject().value(QLatin1String("error")).toString().isEmpty());
        CHECK(guides.entryList({ QStringLiteral("*.new") }, QDir::Files).isEmpty());
    }

    // the user's servers
    for (const char* const kind : { "tvheadend", "channels", "hdhomerun", "jellyfin", "emby", "nextpvr" })
    {
        set(list, guide);
        Tv tv(host, dir + u'/' + QLatin1String(kind));
        const QString id = tv.add({ { QStringLiteral("kind"), QLatin1String(kind) }, { QStringLiteral("server"), QStringLiteral("http://tv.example.com") },
                                    { QStringLiteral("username"), QStringLiteral("me") }, { QStringLiteral("password"), QStringLiteral("made-up") } });
        CHECK(waitFor([&]() { return !tv.channels().isEmpty() && idle(tv, id); }));
        const QString guidePath = tv.sourceDir(id) + QStringLiteral("/guide.xml"), listPath = tv.sourceDir(id) + QStringLiteral("/playlist.m3u");
        const QByteArray kept = fileOf(guidePath), keptList = fileOf(listPath);
        CHECK(kept.contains("<programme"));
        const auto rowError = [&]() {
            return tv.status(id).value(QLatin1String("guides")).toArray().at(0).toObject().value(QLatin1String("error")).toString();
        };
        for (const int status : { 200, 500, 0 })
        {
            set(list, page, status);
            refresh(tv, id, QString());
            CHECK(fileOf(guidePath) == kept && fileOf(listPath) == keptList);
            CHECK(tv.status(id).value(QLatin1String("error")).toString().isEmpty());
            CHECK(rowError() == QLatin1String("the guide could not be read"));
        }
        // (a guide file of the user's own beside it: not the server's error)
        const QString mine = tv.dir + QStringLiteral("/mine.xml");
        CHECK(writeFile(mine, guide));
        tv.ask(updateOf(id.toLatin1().constData(), { { QStringLiteral("kind"), QLatin1String(kind) },
                                                     { QStringLiteral("server"), QStringLiteral("http://tv.example.com") },
                                                     { QStringLiteral("username"), QStringLiteral("me") },
                                                     { QStringLiteral("epg"), QJsonArray { QUrl::fromLocalFile(mine).toString() } } }));
        CHECK(waitFor([&]() { return tv.status(id).value(QLatin1String("guides")).toArray().size() == 2 && idle(tv, id); }));
        refresh(tv, id, QString());
        QStringList errors;
        for (const QJsonValue& v : tv.status(id).value(QLatin1String("guides")).toArray())
            errors << v.toObject().value(QLatin1String("error")).toString();
        CHECK(errors.count(QString()) == 1 && errors.count(QStringLiteral("the guide could not be read")) == 1);
        // (said once, without an address)
        const QStringList said = host.logs().filter(QStringLiteral("Live TV: %1 gave no guide").arg(QLatin1String(kind)));
        CHECK(said.size() == 1 && !said.value(0).contains(QLatin1String("example")));
        set(list, guide);
        refresh(tv, id, QString());
        CHECK(rowError().isEmpty());
        if (qstrcmp(kind, "tvheadend") == 0 || qstrcmp(kind, "channels") == 0)
        {
            set(page, guide);
            refresh(tv, id, QString());
            CHECK(fileOf(listPath) == keptList && !tv.channels().isEmpty());
            CHECK(tv.status(id).value(QLatin1String("error")).toString() == QLatin1String("not an M3U playlist"));
        }
    }
}

// An HDHomeRun's guide 4 hours old: read again as VLC starts, down to the
// programmes shown; the guide of a playlist as old is not
void testHdhrGuideRefreshed(const QString& dir, const QString& fixtures)
{
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    std::atomic<bool> later { false };
    FakeHost host;
    host.onDownload = [](const QString& url, const QString& path) {
        return url.startsWith(QLatin1String("file:")) && writeFile(path, fileOf(QUrl(url).toLocalFile()));
    };
    host.onCall = [&](const HttpCall& c) {
        if (c.url.contains(QLatin1String("/discover.json")))
            return HttpReply { 200, answerOf(fixtures, QStringLiteral("hdhr-discover")), {} };
        if (c.url.contains(QLatin1String("/lineup.json")))
            return HttpReply { 200, answerOf(fixtures, QStringLiteral("hdhr-lineup")), {} };
        if (!c.url.contains(QLatin1String("hdhomerun.com")))
            return HttpReply();
        const QByteArray title = later ? "Later" : "Sooner";
        return HttpReply { 200, "[{\"GuideNumber\":\"2.1\",\"GuideName\":\"A\",\"Guide\":[{\"StartTime\":" + QByteArray::number(now - 600)
                                + ",\"EndTime\":" + QByteArray::number(now + 3600) + ",\"Title\":\"" + title + "\"}]}]", {} };
    };
    const auto shown = [now](Tv& tv, const char* title) {
        const QJsonArray list = tv.channels();
        QJsonArray keys;
        for (const QJsonValue& v : list)
            keys << v.toObject().value(QLatin1String("key"));
        const QJsonObject on = tv.ask({ { QStringLiteral("op"), QStringLiteral("nowNext") }, { QStringLiteral("keys"), keys },
                                        { QStringLiteral("at"), double(now) } }).value(QLatin1String("channels")).toObject();
        return std::any_of(on.constBegin(), on.constEnd(), [title](const QJsonValue& v) {
            return v.toObject().value(QLatin1String("now")).toObject().value(QLatin1String("title")).toString() == QLatin1String(title);
        });
    };
    QString id;
    {
        Tv tv(host, dir);
        id = tv.add({ { QStringLiteral("kind"), QStringLiteral("hdhomerun") }, { QStringLiteral("server"), QStringLiteral("http://tv.example.com") } });
        CHECK(waitFor([&]() { return shown(tv, "Sooner"); }));
        CHECK(waitFor([&]() { return !tv.status(id).value(QLatin1String("busy")).toBool(); }));
        QStringList files { tv.sourceDir(id) + QStringLiteral("/playlist.m3u"), tv.sourceDir(id) + QStringLiteral("/guide.xml") };
        const QDir guides(dir + QStringLiteral("/cache/guides"));
        for (const QString& name : guides.entryList({ QStringLiteral("*.xmltv") }, QDir::Files))
            files << guides.filePath(name);
        CHECK(files.size() == 3);
        for (const QString& path : std::as_const(files))
        {
            QFile file(path);
            CHECK(file.open(QIODevice::ReadWrite)
                  && file.setFileTime(QDateTime::currentDateTime().addSecs(-4 * 3600), QFileDevice::FileModificationTime));
        }
    }
    later = true;
    Tv tv(host, dir);
    CHECK(waitFor([&]() { return shown(tv, "Later"); }));
}

// 11: the automatic guide removed while it looked: what it found is not put
// back (nor its guide downloaded)
void testAutoGuideRemovedMeanwhile(const QString& dir)
{
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    QByteArray m3u = "#EXTM3U\n";
    QByteArray known = "[";
    QByteArray xmltv = "<tv>";
    const char* const names[] = { "One", "Two", "Three", "Four", "Five" };
    for (int i = 0; i < 5; ++i)
    {
        const QByteArray name(names[i]);
        m3u += "#EXTINF:-1 tvg-id=\"" + name + ".uk\"," + name + "\nhttp://s/" + name + "\n";
        known += QByteArray(i ? "," : "") + R"({"id":")" + name + R"(.uk","name":")" + name
                 + R"(","alt_names":[],"country":"UK","closed":null})";
        xmltv += "<channel id=\"" + name + ".uk\"><display-name>" + name + "</display-name></channel>"
                 + "<programme start=\"" + xmltvTime(now - 3600) + "\" stop=\"" + xmltvTime(now + 3600)
                 + "\" channel=\"" + name + ".uk\"><title>T</title></programme>";
    }
    known += "]";
    xmltv += "</tv>";
    FakeHost host;
    std::mutex lock;
    std::condition_variable wake;
    bool holding = false, released = false;
    host.onDownload = [&](const QString& url, const QString& path) {
        if (url.endsWith(QLatin1String("/list.m3u")))
            return writeFile(path, m3u);
        if (url.contains(QLatin1String("iptv-org.github.io")))
        {
            std::unique_lock<std::mutex> guard(lock);
            holding = true;
            wake.notify_all();
            wake.wait(guard, [&]() { return released; });
            return writeFile(path, known);
        }
        if (url.contains(QLatin1String("iptv-epg.org")))
            return writeFile(path, xmltv);
        return false;
    };
    Tv tv(host, dir);
    const QString id = tv.add(m3uSource());
    {
        std::unique_lock<std::mutex> guard(lock);
        CHECK(wake.wait_for(guard, std::chrono::seconds(10), [&]() { return holding; }));
    }
    // the user removes the automatic guide while it looks
    const QJsonObject removed = tv.ask({ { QStringLiteral("op"), QStringLiteral("removeAutoGuide") }, { QStringLiteral("id"), id } });
    CHECK(!removed.contains(QLatin1String("error")));
    {
        std::lock_guard<std::mutex> guard(lock);
        released = true;
        wake.notify_all();
    }
    CHECK(waitFor([&]() { return !tv.status(id).value(QLatin1String("busy")).toBool(); }));
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    const QJsonObject automatic = tv.status(id).value(QLatin1String("autoGuide")).toObject();
    CHECK(automatic.value(QLatin1String("off")).toBool());
    CHECK(automatic.value(QLatin1String("matched")).toInt() == 0);
    CHECK(automatic.value(QLatin1String("guides")).toInt() == 0);
    CHECK(host.limitOf(QStringLiteral("iptv-epg.org")) < 0);

    // looked for again by the user, nothing removed meanwhile: found
    tv.ask({ { QStringLiteral("op"), QStringLiteral("findGuide") }, { QStringLiteral("id"), id } });
    CHECK(waitFor([&]() { return tv.status(id).value(QLatin1String("autoGuide")).toObject()
                                     .value(QLatin1String("guides")).toInt() == 1; }));
    CHECK(waitFor([&]() { return tv.status(id).value(QLatin1String("withGuide")).toInt() == 5; }));
    CHECK(!tv.status(id).value(QLatin1String("autoGuide")).toObject().value(QLatin1String("off")).toBool());
}

// iptv-org's list did not come: looked for again after a while, not in a week
void testAutoGuideAgain(const QString& dir)
{
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    QByteArray m3u = "#EXTM3U\n", known = "[", xmltv = "<tv>";
    for (const QByteArray name : { "One", "Two", "Three", "Four", "Five" })
    {
        m3u += "#EXTINF:-1 tvg-id=\"" + name + ".uk\"," + name + "\nhttp://s.example.com/" + name + "\n";
        known += QByteArray(known.size() > 1 ? "," : "") + R"({"id":")" + name + R"(.uk","name":")" + name
                 + R"(","alt_names":[],"country":"UK","closed":null})";
        xmltv += "<channel id=\"" + name + ".uk\"><display-name>" + name + "</display-name></channel><programme start=\""
                 + xmltvTime(now - 3600) + "\" stop=\"" + xmltvTime(now + 3600) + "\" channel=\"" + name
                 + ".uk\"><title>T</title></programme>";
    }
    known += "]";
    xmltv += "</tv>";
    FakeHost host;
    std::atomic<int> asked { 0 };
    std::atomic<bool> there { false };
    host.onDownload = [&](const QString& url, const QString& path) {
        if (url.endsWith(QLatin1String("/list.m3u")))
            return writeFile(path, m3u);
        if (url.contains(QLatin1String("iptv-org.github.io")))
        {
            ++asked;
            return there && writeFile(path, known);
        }
        return url.contains(QLatin1String("iptv-epg.org")) && writeFile(path, xmltv);
    };
    const auto automatic = [](Tv& tv, const QString& id) { return tv.status(id).value(QLatin1String("autoGuide")).toObject(); };
    const auto refresh = [](Tv& tv, const QString& id) {
        tv.ask({ { QStringLiteral("op"), QStringLiteral("refresh") }, { QStringLiteral("id"), id } });
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
        CHECK(waitFor([&]() { return !tv.status(id).value(QLatin1String("busy")).toBool(); }));
    };
    QString id;
    {
        Tv tv(host, dir);
        id = tv.add(m3uSource());
        CHECK(waitFor([&]() { return asked == 1; }));
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        CHECK(automatic(tv, id).value(QLatin1String("checked")).toDouble() == 0);
        // (not at each refresh: 15 minutes after the first)
        refresh(tv, id);
        CHECK(asked == 1);
    }
    // VLC started again, the list there: found, and then left for a week
    there = true;
    Tv tv(host, dir);
    CHECK(waitFor([&]() { return tv.channels().size() == 5; }));
    refresh(tv, id);
    CHECK(waitFor([&]() { return tv.status(id).value(QLatin1String("withGuide")).toInt() == 5; }));
    CHECK(automatic(tv, id).value(QLatin1String("checked")).toDouble() >= double(now) && asked == 2);
    refresh(tv, id);
    CHECK(asked == 2);
}

// 12: a source removed: never an id that is a path or empty, an error when
// there is none, its folder removed on the worker
void testRemoveSource(const QString& dir)
{
    FakeHost host;
    host.onDownload = [](const QString& url, const QString& path) {
        return url.endsWith(QLatin1String("/list.m3u")) && writeFile(path, "#EXTM3U\n#EXTINF:-1,A\nhttp://s/a\n");
    };
    Tv tv(host, dir);
    const QString other = dir + QStringLiteral("/cache/sources/keep");
    CHECK(QDir().mkpath(other) && writeFile(other + QStringLiteral("/playlist.m3u"), "#EXTM3U\n"));
    for (const QString& bad : { QString(), QStringLiteral(".."), QStringLiteral("../sources"), QStringLiteral("a/b"),
                                QStringLiteral("a\\b"), QStringLiteral("/"), QStringLiteral("nope") })
    {
        const QJsonObject answer = tv.ask({ { QStringLiteral("op"), QStringLiteral("removeSource") }, { QStringLiteral("id"), bad } });
        CHECK(answer.value(QLatin1String("error")).toString() == QStringLiteral("no such source"));
    }
    CHECK(QFileInfo::exists(other + QStringLiteral("/playlist.m3u")));
    CHECK(QFileInfo::exists(dir + QStringLiteral("/cache/guides")));
    const QString id = tv.add(m3uSource());
    CHECK(waitFor([&]() { return tv.channels().size() == 1; }));
    CHECK(QFileInfo::exists(tv.sourceDir(id) + QStringLiteral("/playlist.m3u")));
    const QJsonObject answer = tv.ask({ { QStringLiteral("op"), QStringLiteral("removeSource") }, { QStringLiteral("id"), id } });
    CHECK(!answer.contains(QLatin1String("error")));
    CHECK(waitFor([&]() { return !QFileInfo::exists(tv.sourceDir(id)); }));
    CHECK(waitFor([&]() { return tv.channels().isEmpty(); }));
    CHECK(QFileInfo::exists(other + QStringLiteral("/playlist.m3u")));
    // (removed already: an error, nothing else removed)
    CHECK(tv.ask({ { QStringLiteral("op"), QStringLiteral("removeSource") }, { QStringLiteral("id"), id } })
              .value(QLatin1String("error")).toString() == QStringLiteral("no such source"));
}

// 20: a playlist's guide turned off before 0.9.5 as the playlist writes it
// ("HTTPS://..."), now listed under its address: it stays off (moved to its
// address once, never fetched); the user's own guide written the same way
// keeps its own choice
void testGuideOffCarried(const QString& dir)
{
    const QString raw = QStringLiteral("HTTPS://EPG.Example/g.xml");
    const QString address = iptv::guideAddress(raw, false, false);
    CHECK(!address.isEmpty() && address != raw);
    const auto epgOffOf = [](const QString& file) {
        QFile f(file);
        if (!f.open(QIODevice::ReadOnly))
            return QStringList();
        QStringList out;
        const QJsonArray sources = QJsonDocument::fromJson(f.readAll()).object().value(QLatin1String("sources")).toArray();
        for (const QJsonValue& v : sources.at(0).toObject().value(QLatin1String("epgOff")).toArray())
            out << v.toString();
        return out;
    };
    const auto hashed = [](const QString& url) {
        return QString::fromLatin1(QCryptographicHash::hash(url.toUtf8(), QCryptographicHash::Sha1).toHex().left(16));
    };
    for (const bool own : { false, true })
    {
        const QString d = dir + (own ? QStringLiteral("/own") : QStringLiteral("/header"));
        const QString file = d + QStringLiteral("/data/sources.json");
        CHECK(QDir().mkpath(d + QStringLiteral("/data")));
        CHECK(writeFile(file, QByteArray(R"({"version":1,"sources":[{"id":"s1","kind":"m3u","name":"One",)"
                                         R"("url":"https://lists.example/list.m3u",)")
                                  + (own ? QByteArray(R"("epg":["HTTPS://EPG.Example/g.xml"],)") : QByteArray())
                                  + R"("epgOff":["HTTPS://EPG.Example/g.xml"]}],"options":{"catalogChecked":0}})"));
        FakeHost host;
        std::atomic<int> guideReads{ 0 };
        host.onDownload = [&guideReads](const QString& url, const QString& path) {
            if (url.endsWith(QLatin1String("/g.xml")))
                ++guideReads;
            return url.endsWith(QLatin1String("/list.m3u"))
                   && writeFile(path, "#EXTM3U url-tvg=\"HTTPS://EPG.Example/g.xml\"\n#EXTINF:-1,A\nhttp://s/a\n");
        };
        Tv tv(host, d);
        CHECK(waitFor([&]() { return tv.channels().size() == 1; }));
        if (!own)
        {
            CHECK(waitFor([&]() { return epgOffOf(file) == QStringList{ hashed(address) }; }));
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            CHECK(guideReads == 0);
        }
        else
        {
            // (the user's own guide stays off; the playlist's, the same
            // guide under its address, is on and read)
            CHECK(waitFor([&]() { return guideReads >= 1; }));
            tv.ask({ { QStringLiteral("op"), QStringLiteral("enableSource") }, { QStringLiteral("id"), QStringLiteral("s1") } });
            CHECK(epgOffOf(file) == QStringList{ hashed(raw) });
        }
    }
}

// 19: the files of a guide no source has anymore (100 MB for a big free
// guide) go at the next reading; the guide in use and other files stay
void testStaleGuides(const QString& dir)
{
    const QString guides = dir + QStringLiteral("/cache/guides");
    CHECK(QDir().mkpath(guides));
    const QString stale = QStringLiteral("0123456789abcdef");
    for (const QString& name : { stale + QStringLiteral(".xmltv"), stale + QStringLiteral(".idx"),
                                 stale + QStringLiteral(".new"), stale + QStringLiteral("-1794251685508.desc"), QStringLiteral("notes.txt") })
        CHECK(writeFile(guides + u'/' + name, "x"));
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    FakeHost host;
    host.onDownload = [&](const QString& url, const QString& path) {
        if (url.endsWith(QLatin1String("/list.m3u")))
            return writeFile(path, "#EXTM3U url-tvg=\"https://epg.example/kept.xml\"\n"
                                   "#EXTINF:-1 tvg-id=\"one.example\",One\nhttp://s/one\n");
        if (url.endsWith(QLatin1String("/kept.xml")))
            return writeFile(path, "<tv><channel id=\"one.example\"><display-name>One</display-name></channel>"
                                   "<programme channel=\"one.example\" start=\"" + xmltvTime(now - 600)
                                   + "\" stop=\"" + xmltvTime(now + 3000) + "\"><title>On now</title></programme></tv>");
        return false;
    };
    {
        Tv tv(host, dir);
        tv.add(m3uSource());
        CHECK(waitFor([&]() {
            const QJsonArray list = tv.channels();
            return list.size() == 1 && list.at(0).toObject().value(QLatin1String("guide")).toBool();
        }));
    }
    // (a reading of one source added leaves the others' files: the next
    // reading of every source, here the next start, takes them away)
    Tv tv(host, dir);
    CHECK(waitFor([&]() {
        const QJsonArray list = tv.channels();
        return list.size() == 1 && list.at(0).toObject().value(QLatin1String("guide")).toBool();
    }));
    const QString kept = QString::fromLatin1(
        QCryptographicHash::hash("https://epg.example/kept.xml", QCryptographicHash::Sha1).toHex().left(16));
    CHECK(waitFor([&]() { return !QFileInfo::exists(guides + u'/' + stale + QStringLiteral(".xmltv")); }));
    CHECK(!QFileInfo::exists(guides + u'/' + stale + QStringLiteral(".idx")));
    CHECK(!QFileInfo::exists(guides + u'/' + stale + QStringLiteral(".new")));
    CHECK(!QFileInfo::exists(guides + u'/' + stale + QStringLiteral("-1794251685508.desc")));
    CHECK(QFileInfo::exists(guides + u'/' + kept + QStringLiteral(".xmltv")));
    CHECK(QFileInfo::exists(guides + QStringLiteral("/notes.txt")));
}

// 16: the programmes between two times when the ends are not in order (a
// long programme before shorter ones): the long one still on is there
void testProgrammesBetween()
{
    auto entry = [](qint64 start, qint64 stop) {
        iptv::Entry e;
        e.start = start;
        e.stop = stop;
        return e;
    };
    // A runs all along, B and C are over by 5000, D starts at 9000
    const iptv::EntryList overlapping { entry(0, 10000), entry(100, 200), entry(300, 400), entry(9000, 9500) };
    CHECK(iptv::programmesBetween(overlapping, 5000, 9600) == QVector<int>({ 0, 3 }));
    CHECK(iptv::programmesBetween(overlapping, 150, 350) == QVector<int>({ 0, 1, 2 }));
    CHECK(iptv::programmesBetween(overlapping, 10000, 20000).isEmpty());
    CHECK(iptv::programmesBetween(overlapping, -500, 50) == QVector<int>({ 0 }));
    // a list in order, as most are
    const iptv::EntryList ordered { entry(0, 100), entry(100, 200), entry(200, 300) };
    CHECK(iptv::programmesBetween(ordered, 150, 250) == QVector<int>({ 1, 2 }));
    CHECK(iptv::programmesBetween(ordered, 100, 101) == QVector<int>({ 1 }));
    CHECK(iptv::programmesBetween(ordered, 300, 400).isEmpty());
    CHECK(iptv::programmesBetween(iptv::EntryList(), 0, 100).isEmpty());
    // a long one, started 22 hours before, before many short ones that ended
    iptv::EntryList day { entry(0, 200000) };
    for (qint64 t = 1000; t < 80000; t += 1000)
        day.append(entry(t, t + 500));
    day.append(entry(80000, 81000));
    CHECK(iptv::programmesBetween(day, 79800, 80500) == QVector<int>({ 0, int(day.size()) - 1 }));
}

// The guide's rule of every app: where a long programme contains shorter
// ones, the shorter ones win their slots and the long one shows around them
void testWithoutOverlaps()
{
    auto entry = [](qint64 start, qint64 stop, const char* title) {
        iptv::Entry e;
        e.start = start;
        e.stop = stop;
        e.title = QString::fromLatin1(title);
        e.descOffset = start;
        e.descLength = 1;
        return e;
    };
    auto shape = [](const iptv::EntryList& list) {
        QStringList out;
        for (const iptv::Entry& e : list)
            out << QStringLiteral("%1 %2-%3").arg(e.title).arg(e.start).arg(e.stop);
        return out.join(QStringLiteral(", "));
    };
    // a long one with two inside: cut around them, each part its own
    // (the description of the long one in each of its parts)
    const iptv::EntryList contained = iptv::withoutOverlaps(
        { entry(0, 100, "A"), entry(10, 20, "B"), entry(50, 60, "C"), entry(100, 120, "D") });
    CHECK(shape(contained) == QStringLiteral("A 0-10, B 10-20, A 20-50, C 50-60, A 60-100, D 100-120"));
    CHECK(contained.value(2).descOffset == 0 && contained.value(4).descOffset == 0);
    // overlapping at one end: the shorter one wins what they share
    CHECK(shape(iptv::withoutOverlaps({ entry(0, 90, "A"), entry(60, 120, "B") }))
          == QStringLiteral("A 0-60, B 60-120"));
    CHECK(shape(iptv::withoutOverlaps({ entry(0, 50, "A"), entry(40, 120, "B") }))
          == QStringLiteral("A 0-50, B 50-120"));
    // two as long: the later one keeps what they share (a programme that
    // runs over: the next starts on time), as on Android and the TV app
    CHECK(shape(iptv::withoutOverlaps({ entry(0, 65, "A"), entry(60, 125, "B"), entry(125, 180, "C") }))
          == QStringLiteral("A 0-60, B 60-125, C 125-180"));
    // starting together: the shorter first, the rest of the longer after
    CHECK(shape(iptv::withoutOverlaps({ entry(0, 60, "A"), entry(0, 30, "B") }))
          == QStringLiteral("B 0-30, A 30-60"));
    // a short one at the very end of a long one
    CHECK(shape(iptv::withoutOverlaps({ entry(0, 100, "A"), entry(90, 100, "B") }))
          == QStringLiteral("A 0-90, B 90-100"));
    // the same programme twice: once
    CHECK(shape(iptv::withoutOverlaps({ entry(0, 60, "A"), entry(0, 60, "A2"), entry(60, 90, "B") }))
          == QStringLiteral("A 0-60, B 60-90"));
    // none: as it is (an empty one, a programme of no length, are kept out)
    const iptv::EntryList plain { entry(0, 10, "A"), entry(10, 20, "B"), entry(30, 40, "C") };
    CHECK(shape(iptv::withoutOverlaps(plain)) == shape(plain));
    CHECK(iptv::withoutOverlaps({}).isEmpty());
    CHECK(shape(iptv::withoutOverlaps({ entry(0, 60, "A"), entry(20, 20, "Z"), entry(10, 20, "B") }))
          == QStringLiteral("A 0-10, B 10-20, A 20-60"));
}

// The same through the service, from a guide (fixtures/iptv-overlap): what
// is on now and next at moments inside and outside the short ones, a guide
// row's list, the long one's description in its parts
void testGuideOverlaps(const QString& dir, const QString& fixtures)
{
    QFile file(fixtures + QStringLiteral("/iptv-overlap/guide.xml"));
    CHECK(file.open(QIODevice::ReadOnly));
    const QDateTime today(QDateTime::currentDateTimeUtc().date(), QTime(0, 0), QTimeZone::utc());
    const QByteArray guide = file.readAll().replace("{DAY}", today.toString(QStringLiteral("yyyyMMdd")).toLatin1());
    FakeHost host;
    host.onDownload = [&](const QString& url, const QString& path) {
        if (url.endsWith(QLatin1String("/list.m3u")))
            return writeFile(path, "#EXTM3U url-tvg=\"https://epg.example/overlap.xml\"\n"
                                   "#EXTINF:-1 tvg-id=\"movies.example\",Example Movies\nhttp://s/movies\n");
        if (url.endsWith(QLatin1String("/overlap.xml")))
            return writeFile(path, guide);
        return false;
    };
    Tv tv(host, dir);
    tv.add(m3uSource());
    QString key;
    CHECK(waitFor([&]() {
        const QJsonArray list = tv.channels();
        if (list.size() != 1 || !list.at(0).toObject().value(QLatin1String("guide")).toBool())
            return false;
        key = list.at(0).toObject().value(QLatin1String("key")).toString();
        return true;
    }));
    const qint64 day = today.toSecsSinceEpoch();
    auto at = [&](int h, int m) { return day + h * 3600 + m * 60; };
    auto nowNext = [&](qint64 t) {
        return tv.ask({ { QStringLiteral("op"), QStringLiteral("nowNext") }, { QStringLiteral("keys"), QJsonArray { key } },
                        { QStringLiteral("at"), double(t) } })
            .value(QLatin1String("channels")).toObject().value(key).toObject();
    };
    auto is = [](const QJsonObject& p, const char* title, qint64 start, qint64 stop) {
        return p.value(QLatin1String("title")).toString() == QLatin1String(title)
               && qint64(p.value(QLatin1String("start")).toDouble()) == start
               && (stop < 0 || qint64(p.value(QLatin1String("stop")).toDouble()) == stop);
    };
    struct Moment { int h, m; const char* now; int nowFrom[2]; int nowTo[2]; const char* next; int nextFrom[2]; };
    const Moment moments[] = {
        { 18, 30, "Movie Night", { 18, 0 }, { 19, 0 }, "News", { 19, 0 } },
        { 19, 10, "News", { 19, 0 }, { 19, 30 }, "Movie Night", { 19, 30 } },
        { 20, 0, "Movie Night", { 19, 30 }, { 20, 30 }, "Weather", { 20, 30 } },
        { 20, 40, "Weather", { 20, 30 }, { 20, 45 }, "Movie Night", { 20, 45 } },
        { 21, 0, "Movie Night", { 20, 45 }, { 22, 0 }, "Late Show", { 22, 0 } },
        { 22, 30, "Late Show", { 22, 0 }, { 23, 0 }, "", { 0, 0 } },
    };
    for (const Moment& m : moments)
    {
        const QJsonObject nn = nowNext(at(m.h, m.m));
        const bool now = is(nn.value(QLatin1String("now")).toObject(), m.now, at(m.nowFrom[0], m.nowFrom[1]),
                            at(m.nowTo[0], m.nowTo[1]));
        const bool next = *m.next ? is(nn.value(QLatin1String("next")).toObject(), m.next, at(m.nextFrom[0], m.nextFrom[1]), -1)
                                  : !nn.contains(QLatin1String("next"));
        if (!now || !next)
            std::fprintf(stderr, "at %02d:%02d: %s\n", m.h, m.m, QJsonDocument(nn).toJson(QJsonDocument::Compact).constData());
        CHECK(now);
        CHECK(next);
    }
    // before the long one and after the last: nothing on
    CHECK(!nowNext(at(17, 0)).contains(QLatin1String("now")));
    CHECK(!nowNext(at(23, 30)).contains(QLatin1String("now")));
    // a guide row from 18:00 to 23:00: the long one around the short ones
    const QJsonArray row = tv.ask({ { QStringLiteral("op"), QStringLiteral("programmes") },
                                    { QStringLiteral("keys"), QJsonArray { key } },
                                    { QStringLiteral("from"), double(at(18, 0)) },
                                    { QStringLiteral("to"), double(at(23, 0)) } })
                               .value(QLatin1String("programmes")).toObject().value(key).toArray();
    QStringList shown;
    for (const QJsonValue& v : row)
    {
        const QJsonObject p = v.toObject();
        const qint64 s = qint64(p.value(QLatin1String("start")).toDouble()) - day;
        const qint64 e = qint64(p.value(QLatin1String("stop")).toDouble()) - day;
        shown << QStringLiteral("%1 %2:%3-%4:%5").arg(p.value(QLatin1String("title")).toString())
                     .arg(s / 3600, 2, 10, QLatin1Char('0')).arg(s % 3600 / 60, 2, 10, QLatin1Char('0'))
                     .arg(e / 3600, 2, 10, QLatin1Char('0')).arg(e % 3600 / 60, 2, 10, QLatin1Char('0'));
    }
    std::printf("a guide row: %s\n", qPrintable(shown.join(QStringLiteral(", "))));
    CHECK(shown == QStringList({ QStringLiteral("Movie Night 18:00-19:00"), QStringLiteral("News 19:00-19:30"),
                                 QStringLiteral("Movie Night 19:30-20:30"), QStringLiteral("Weather 20:30-20:45"),
                                 QStringLiteral("Movie Night 20:45-22:00"), QStringLiteral("Late Show 22:00-23:00") }));
    // a row that starts inside the long one, between the short ones
    const QJsonArray later = tv.ask({ { QStringLiteral("op"), QStringLiteral("programmes") },
                                      { QStringLiteral("keys"), QJsonArray { key } },
                                      { QStringLiteral("from"), double(at(19, 45)) },
                                      { QStringLiteral("to"), double(at(20, 35)) } })
                                 .value(QLatin1String("programmes")).toObject().value(key).toArray();
    CHECK(later.size() == 2 && is(later.at(0).toObject(), "Movie Night", at(19, 30), at(20, 30))
          && is(later.at(1).toObject(), "Weather", at(20, 30), at(20, 45)));
    // the long one's description, in each of its parts; the short one's own
    auto description = [&](qint64 t) {
        return tv.ask({ { QStringLiteral("op"), QStringLiteral("description") }, { QStringLiteral("key"), key },
                        { QStringLiteral("start"), double(t) } })
            .value(QLatin1String("description")).toString();
    };
    CHECK(description(at(18, 0)) == QStringLiteral("A long film."));
    CHECK(description(at(20, 45)) == QStringLiteral("A long film."));
    CHECK(description(at(19, 0)) == QStringLiteral("The news at seven."));
}

// 18: the tuners found are asked once each, briefly (any computer can answer
// the discovery, a tuner answers from each of its addresses)
QByteArray hdhrReply()
{
    QByteArray payload;
    payload.append(char(0x01)).append(char(0x04)).append(QByteArray::fromHex("00000001"));
    QByteArray packet;
    packet.append(char(0x00)).append(char(0x03));
    packet.append(char((payload.size() >> 8) & 0xff)).append(char(payload.size() & 0xff));
    packet.append(payload);
    const uLong crc = crc32(0L, reinterpret_cast<const Bytef*>(packet.constData()), uInt(packet.size()));
    for (int i = 0; i < 4; ++i)
        packet.append(char((crc >> (8 * i)) & 0xff));
    return packet;
}

void testDiscover(const QString& dir)
{
    FakeHost host;
    host.onBroadcast = [](quint16 port) {
        QVector<Datagram> answers;
        if (port == 65001)
            for (const char* from : { "192.168.1.20", "192.168.1.20", "192.168.1.21", "192.168.1.20" })
                answers.append({ QString::fromLatin1(from), hdhrReply() });
        return answers;
    };
    host.onCall = [](const HttpCall& c) {
        HttpReply reply;
        if (c.url.endsWith(QLatin1String("/discover.json")))
        {
            reply.status = 200;
            reply.body = R"({"DeviceID":"1","FriendlyName":"Tuner"})";
        }
        return reply;
    };
    Tv tv(host, dir);
    const QJsonArray found = tv.ask({ { QStringLiteral("op"), QStringLiteral("discover") } })
                                 .value(QLatin1String("found")).toArray();
    CHECK(found.size() == 2);
    int asked = 0;
    for (const HttpCall& c : host.calls())
        if (c.url.endsWith(QLatin1String("/discover.json")))
        {
            ++asked;
            CHECK(c.timeoutMs == 2000);
        }
    CHECK(asked == 2);
}

}

// An account whose password was not read is not asked with a blank one, by
// itself (its channels are older than a day here) or to play: they are shown,
// it says why, and they play once the keystore opens. A tuner has none: it
// goes on
void testLockedAsksNobody(const QString& dir)
{
    const QString caches = dir + QStringLiteral("/cache/sources/");
    const struct { const char* id; const char* file; QByteArray data; } olds[] = {
        { "x1", "account.json", R"({"user_info":{"username":"me","auth":1,"status":"Active"},"server_info":{}})" },
        { "x1", "live_streams.json", R"([{"stream_id":1,"name":"One","tv_archive":1,"tv_archive_duration":"3"}])" },
        { "t1", "playlist.m3u", "#EXTM3U\n#EXTINF:-1,Two\nhttp://tvh.example:9981/stream/channelid/2\n" },
        { "h1", "playlist.m3u", "#EXTM3U\n#EXTINF:-1,Three\nhttp://hdhr.example/auto/v3\n" },
        { "m1", "playlist.m3u", "#EXTM3U\n#EXTINF:-1,Four\nhttps://tv.example/4\n" } };
    for (const auto& old : olds)
    {
        const QString d = caches + QLatin1String(old.id), path = d + u'/' + QLatin1String(old.file);
        CHECK(QDir().mkpath(d) && writeFile(path, old.data));
        QFile file(path);
        CHECK(file.open(QIODevice::ReadWrite)
              && file.setFileTime(QDateTime::currentDateTime().addDays(-3), QFileDevice::FileModificationTime));
    }
    CHECK(QDir().mkpath(dir + QStringLiteral("/data")) && writeFile(dir + QStringLiteral("/data/sources.json"), R"({"version":1,"sources":[
        {"id":"x1","kind":"xtream","name":"One","server":"http://panel.example","username":"me","keystore":true},
        {"id":"t1","kind":"tvheadend","name":"Two","server":"http://tvh.example:9981","username":"me","keystore":true},
        {"id":"h1","kind":"hdhomerun","name":"Three","server":"http://hdhr.example","keystore":true},
        {"id":"m1","kind":"m3u","name":"Four","keystore":true}]})"));
    FakeHost host;
    host.hasKeystore = host.locked = true;
    host.putSecret(QStringLiteral("x1"), R"({"url":"","password":"p1","key":"","epg":[],"server":"http://panel.example"})");
    host.putSecret(QStringLiteral("t1"), R"({"url":"","password":"p2","key":"","epg":[],"server":"http://tvh.example:9981"})");
    host.putSecret(QStringLiteral("h1"), R"({"url":"","password":"","key":"","epg":[],"server":"http://hdhr.example"})");
    host.putSecret(QStringLiteral("m1"), R"({"url":"https://lists.example/1.m3u?token=t1","password":"","key":"","epg":[],"server":""})");
    const QString closed = QStringLiteral("the keystore is not open yet");
    const auto errorOf = [](const QJsonObject& answer) { return answer.value(QLatin1String("error")).toString(); };
    const auto asked = [&](const char* server) {
        int n = host.fetchesOf(QLatin1String(server)) + host.downloadsOf(QLatin1String(server));
        for (const HttpCall& c : host.calls())
            n += c.url.contains(QLatin1String(server)) ? 1 : 0;
        return n;
    };
    Tv tv(host, dir);
    const auto play = [&](const char* id, const char* op = "play") {
        QJsonObject r { { QStringLiteral("op"), QLatin1String(op) }, { QStringLiteral("start"), double(QDateTime::currentSecsSinceEpoch() - 3600) },
                        { QStringLiteral("stop"), double(QDateTime::currentSecsSinceEpoch() - 1800) } };
        for (const QJsonValue& c : tv.channels())
            if (c.toObject().value(QLatin1String("key")).toString().startsWith(QLatin1String(id) + u'/'))
                r.insert(QStringLiteral("key"), c.toObject().value(QLatin1String("key")));
        return tv.ask(r);
    };
    const auto urlOf = [](const QJsonObject& answer) { return answer.value(QLatin1String("url")).toString(); };
    for (const char* id : { "x1", "t1", "m1" })
        CHECK(waitFor([&]() { return errorOf(tv.status(QLatin1String(id))) == closed; }));
    CHECK(waitFor([&]() { return asked("hdhr.example") > 0; }));
    CHECK(tv.channels().size() == 4);
    CHECK(errorOf(play("x1")) == closed && errorOf(play("x1", "catchup")) == closed && errorOf(play("t1")) == closed);
    CHECK(urlOf(play("h1")) == QStringLiteral("http://hdhr.example/auto/v3") && urlOf(play("m1")) == QStringLiteral("https://tv.example/4"));
    CHECK(asked("panel.example") == 0 && asked("tvh.example") == 0 && asked("epg") == 0);
    CHECK(host.secretCalls(QStringLiteral("store")).isEmpty());
    // unlocked: the next one played has it at once, and the rest follows
    host.locked = false;
    CHECK(urlOf(play("x1")).contains(QLatin1String("/me/p1/1")) && urlOf(play("x1", "catchup")).contains(QLatin1String("p1")));
    CHECK(urlOf(play("t1")) == QStringLiteral("http://me:p2@tvh.example:9981/stream/channelid/2"));
    CHECK(waitFor([&]() { return asked("panel.example") > 0 && asked("tvh.example") > 0; }));
    for (const HttpCall& c : host.calls())
        CHECK(!c.url.contains(QLatin1String("tvh.example")) || c.password == QStringLiteral("p2"));
    for (const char* id : { "x1", "t1" })
        CHECK(errorOf(tv.status(QLatin1String(id))) != closed);
}

#ifdef HAVE_GCRYPT
// A provider's list has the user's login in each of its addresses: kept sealed
// with a key of its source, which the keystore keeps. It is whole again at the
// next start with no network; sealed when 0.9.15 left it in clear; as it is
// while the keystore stays locked; downloaded again when it doesn't open
void testListSealed(const QString& dir)
{
    // AES-256-GCM itself: the test case 15 its authors published
    const auto hex = [](const char* text) { return QByteArray::fromHex(text); };
    const QString key = QString::fromLatin1(hex("feffe9928665731c6d6a8f9467308308feffe9928665731c6d6a8f9467308308").toBase64());
    const QByteArray plain = hex("d9313225f88406e5a55909c5aff5269a86a7a9531534f7da2e4c303d8a318a721c3c0c95956809532fcf0e2449a6b525b16aedf5aa0de657ba637b391aafd255");
    const QByteArray nonce = hex("cafebabefacedbaddecaf888");
    const QByteArray known = nonce + hex("522dc1f099567d07f47f37a32a84427d643a8cdcbfe5c0c97598a2bd2555d1aa8cb08e48590dbb3da7b08b1056828838c5f61e6393ba7a0abcc9f662898015ad"
                                         "b094dac5d93471bdec1a502270e3cc6c");
    CHECK(iptv::sealed(key, plain, nonce) == known && iptv::unsealed(key, known) == plain);
    const QString other = iptv::newKey();
    CHECK(other != iptv::newKey() && iptv::sealed(other, plain) != iptv::sealed(other, plain));
    for (const int size : { 1, 15, 16, 17, 100000 })
        CHECK(iptv::unsealed(other, iptv::sealed(other, QByteArray(size, 'x'))) == QByteArray(size, 'x'));
    for (const qsizetype at : { qsizetype(0), qsizetype(12), known.size() - 17, known.size() - 1 })
    {
        QByteArray changed = known;
        changed[at] = char(changed[at] ^ 1);
        CHECK(iptv::unsealed(key, changed).isEmpty());
    }
    CHECK(iptv::unsealed(other, known).isEmpty() && iptv::unsealed(key, known.first(60)).isEmpty() && iptv::unsealed(key, "x").isEmpty()
          && iptv::unsealed(QString(), known).isEmpty() && iptv::sealed(QStringLiteral("abcd"), plain).isEmpty());

    const QByteArray list = "#EXTM3U\r\n#EXTINF:-1,One\r\nhttp://tv.example/live/me/s3cret+pw/1.ts\r\n#EXTINF:-1,Two\r\n"
                            "http://tv.example/get?u=me&p=s3cret%2Bpw\r\n";
    const QByteArrayList secrets { "s3cret+pw", "t0ken-1234" };
    FakeHost host;
    host.hasKeystore = true;
    std::atomic<bool> online { true };
    host.onDownload = [&](const QString& url, const QString& path) {
        return online && url.contains(QLatin1String("lists.example")) && writeFile(path, list);
    };
    QString id;
    const auto shown = [&](Tv& tv) {
        const QJsonArray channels = tv.channels();
        return channels.size() == 2
               && tv.ask({ { QStringLiteral("op"), QStringLiteral("play") }, { QStringLiteral("key"), channels.at(0).toObject().value(QLatin1String("key")) } })
                          .value(QLatin1String("url")).toString() == QStringLiteral("http://tv.example/live/me/s3cret+pw/1.ts");
    };
    for (const bool first : { true, false })
    {
        Tv tv(host, dir);
        if (first)
            id = tv.add(m3uSource(QStringLiteral("https://lists.example/list.m3u?token=t0ken-1234")));
        CHECK(waitFor([&]() { return shown(tv) && !tv.status(id).value(QLatin1String("busy")).toBool(); }));
        CHECK(filesWith(dir, secrets).isEmpty());
        online = false;
    }
    // as 0.9.15 left it, an hour ago
    const QString path = dir + QStringLiteral("/cache/sources/") + id + QStringLiteral("/playlist.m3u");
    QJsonObject entry = host.secretOf(id);
    CHECK(!entry.value(QLatin1String("seal")).toString().isEmpty());
    entry.remove(QLatin1String("seal"));
    host.putSecret(id, QJsonDocument(entry).toJson());
    const QDateTime then = QDateTime::fromSecsSinceEpoch(QDateTime::currentSecsSinceEpoch() - 3600);
    CHECK(writeFile(path, list));
    {
        QFile file(path);
        CHECK(file.open(QIODevice::ReadWrite) && file.setFileTime(then, QFileDevice::FileModificationTime));
    }
    // (a key the keystore did not take seals nothing: the list would be lost)
    host.refusesStores = true;
    for (int start = 0; start < 2; ++start)
    {
        Tv tv(host, dir);
        CHECK(waitFor([&]() { return shown(tv); }));
        CHECK(fileOf(path) == list);
    }
    host.refusesStores = false;
    {
        Tv tv(host, dir);
        // (sealed once its key is stored, a moment after its channels show)
        CHECK(waitFor([&]() { return shown(tv) && fileOf(path).startsWith("VLC sealed list 1\n"); }));
        CHECK(filesWith(dir, secrets).isEmpty() && QFileInfo(path).lastModified() == then);
        CHECK(host.secretOf(id).value(QLatin1String("url")) == entry.value(QLatin1String("url")));
    }
    const QByteArray kept = fileOf(path);
    host.locked = true;
    {
        Tv tv(host, dir);
        CHECK(waitFor([&]() { return tv.status(id).value(QLatin1String("error")).toString() == QStringLiteral("the keystore is not open yet"); }));
        CHECK(tv.channels().isEmpty());
        host.locked = false;
        tv.ask({ { QStringLiteral("op"), QStringLiteral("getSource") }, { QStringLiteral("id"), id } });
        CHECK(shown(tv) && fileOf(path) == kept);
    }
    entry = host.secretOf(id);
    entry.insert(QLatin1String("seal"), other);
    host.putSecret(id, QJsonDocument(entry).toJson());
    online = true;
    Tv tv(host, dir);
    CHECK(waitFor([&]() { return shown(tv); }));
    CHECK(fileOf(path) != kept && filesWith(dir, secrets).isEmpty());
    // no keystore takes them: in the file of the sources, and the list as it came
    host.refusesStores = true;
    tv.ask({ { QStringLiteral("op"), QStringLiteral("updateSource") }, { QStringLiteral("id"), id },
             { QStringLiteral("source"), m3uSource(QStringLiteral("https://lists.example/2.m3u")) } });
    CHECK(waitFor([&]() { return QFile::exists(path) && shown(tv) && fileOf(path) == list; }));
    CHECK( !fileOf(dir + QStringLiteral("/data/sources.json")).contains(other.toLatin1()));
}
#endif

// A channel's logo kept for more than a month whose server does not answer:
// asked once, then an hour later, not at every row shown; the kept one is
// shown meanwhile and stays whole. A logo there is none of yet: as before
void testLogoKeptTooLong(const QString& dir)
{
    const QString url = QStringLiteral("https://logo.example/a.png");
    const QJsonObject ask { { QStringLiteral("op"), QStringLiteral("logo") }, { QStringLiteral("url"), url } };
    const QString logos = dir + QStringLiteral("/cache/logos/");
    const QString kept = logos + QString::fromLatin1(
        QCryptographicHash::hash(url.toUtf8(), QCryptographicHash::Sha1).toHex().left(16));
    const QString marker = kept + QStringLiteral(".none");
    const auto aged = [](const QString& path, qint64 secs) {
        QFile file(path);
        return file.open(QIODevice::ReadWrite)
            && file.setFileTime(QDateTime::currentDateTime().addSecs(-secs), QFileDevice::FileModificationTime);
    };
    const auto contentOf = [](const QString& path) {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    };
    bool answers = false;
    FakeHost host;
    host.onDownload = [&](const QString&, const QString& path) { return answers && writeFile(path, "NEW"); };
    Tv tv(host, dir);
    CHECK(QDir().mkpath(logos) && writeFile(kept, "KEPT") && aged(kept, 31 * 86400));

    for (int i = 0; i < 3; ++i)
        CHECK(tv.ask(ask).value(QLatin1String("path")).toString() == kept);
    CHECK(host.downloadsOf(QStringLiteral("logo.example")) == 1);
    CHECK(contentOf(kept) == "KEPT" && QFileInfo::exists(marker));

    // its hour over: asked once more, and held again
    CHECK(aged(marker, 3601));
    CHECK(tv.ask(ask).value(QLatin1String("path")).toString() == kept);
    CHECK(tv.ask(ask).value(QLatin1String("path")).toString() == kept);
    CHECK(host.downloadsOf(QStringLiteral("logo.example")) == 2 && contentOf(kept) == "KEPT");

    // the server answers again: the new logo, and no hour left behind
    answers = true;
    CHECK(aged(marker, 3601));
    CHECK(tv.ask(ask).value(QLatin1String("path")).toString() == kept);
    CHECK(host.downloadsOf(QStringLiteral("logo.example")) == 3);
    CHECK(contentOf(kept) == "NEW" && !QFileInfo::exists(marker));
    CHECK(tv.ask(ask).value(QLatin1String("path")).toString() == kept);
    CHECK(host.downloadsOf(QStringLiteral("logo.example")) == 3);

    // no logo yet and no answer: an error, asked once (unchanged)
    FakeHost none;
    Tv other(none, dir + QStringLiteral("/none"));
    CHECK(other.ask(ask).contains(QLatin1String("error")) && other.ask(ask).contains(QLatin1String("error")));
    CHECK(none.downloadsOf(QStringLiteral("logo.example")) == 1);
}

int main(int argc, char** argv)
{
    const QString fixtures = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QStringLiteral("extras/juxtopposed/fixtures");
    QTemporaryDir tmp;
    const QString root = tmp.path();
    testBackOff();
    testProgrammesBetween();
    testWithoutOverlaps();
    testGuideOverlaps(root + QStringLiteral("/overlaps"), fixtures);
    testLimits(root + QStringLiteral("/limits"));
    testLogoKeptTooLong(root + QStringLiteral("/logokept"));
    testThrowingJob(root + QStringLiteral("/throw"));
    testDuplicates(root + QStringLiteral("/duplicates"));
    testCutShortAndConcurrent(root + QStringLiteral("/xtream"));
    testNoChannelsAnswered(root + QStringLiteral("/nochannels"));
    testListLanguage(root + QStringLiteral("/language"));
    testFilmsAlone(root + QStringLiteral("/films"));
    testAnotherAccount(root + QStringLiteral("/another"));
    testWrongAnswers(root + QStringLiteral("/wrong"), fixtures);
    testServerListWithMark(root + QStringLiteral("/listmark"));
    testHdhrGuideRefreshed(root + QStringLiteral("/hdhr"), fixtures);
    testAutoGuideRemovedMeanwhile(root + QStringLiteral("/autoguide"));
    testAutoGuideAgain(root + QStringLiteral("/autoagain"));
    testRemoveSource(root + QStringLiteral("/remove"));
    testStaleGuides(root + QStringLiteral("/stale"));
    testGuideOffCarried(root + QStringLiteral("/guideoff"));
    testDiscover(root + QStringLiteral("/discover"));
    testNoAnswer(root + QStringLiteral("/noanswer"));
    testKeystore(root + QStringLiteral("/keystore"));
    testNoSecretKept(root + QStringLiteral("/nosecret"), fixtures);
    testOldKeptCleaned(root + QStringLiteral("/oldkept"));
    testGuidesToKeystore(root + QStringLiteral("/guidestokeystore"));
    testUnreadKept(root + QStringLiteral("/unread"));
    testOnePromptAtStart(root + QStringLiteral("/oneprompt"));
    testFilledUnread(root + QStringLiteral("/filledunread"));
    testRefusedEdit(root + QStringLiteral("/refusededit"));
    testMoveAfterCache(root + QStringLiteral("/moveaftercache"));
    testQuitWhileStoring(root + QStringLiteral("/quitstoring"));
    testOnePromptPerAction(root + QStringLiteral("/promptperaction"));
    testNewSourceSaved(root + QStringLiteral("/newsaved"));
    testNeverNowhere(root + QStringLiteral("/nowhere"));
    testSignedOutForgotten(root + QStringLiteral("/signedout"));
    testSignedOutAddress();
    testFileOf0919(root + QStringLiteral("/fileof0919"));
    testAddressNotLost(root + QStringLiteral("/addressnotlost"));
    testTypedLoginNotInFile(root + QStringLiteral("/typedlogin"));
    testRefusedStoreKeepsFile(root + QStringLiteral("/refusedstore"));
    testSignedOutWhilePlaying(root + QStringLiteral("/signedoutplay"), fixtures);
    testSignedOutSession(root + QStringLiteral("/signedoutsession"), fixtures);
    testSignedOutChannelsAtOnce(root + QStringLiteral("/signedoutatonce"), fixtures);
    testMovedOnce(root + QStringLiteral("/movedonce"));
    testBackAndForth(root + QStringLiteral("/backforth"));
    testLockedAsksNobody(root + QStringLiteral("/lockedasks"));
#ifdef HAVE_GCRYPT
    testListSealed(root + QStringLiteral("/sealed"));
#else
    std::printf("no libgcrypt: the lists kept sealed are not tested\n");
#endif
    std::printf("TV service: %d checks, %d failed\n", int(checks), int(failures));
    return failures ? 1 : 0;
}
