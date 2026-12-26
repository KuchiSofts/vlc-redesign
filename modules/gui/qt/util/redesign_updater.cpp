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

#include "redesign_updater.hpp"

#include <QCoreApplication>
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFile>
#include <QSaveFile>
#include <QScopeGuard>
#include <QLocale>
#include <QSysInfo>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <QSettings>
#include <QStandardPaths>
#include <QStringList>
#include <QThread>
#include <QtEndian>
#include <QtNumeric>
#include <QUrl>

#include <algorithm>
#include <cstring>
#include <memory>

#ifdef _WIN32
# include <QDirIterator>
# include <QGuiApplication>
# include <QWindow>
# include <windows.h>
# include <objbase.h>
# include <shellapi.h>
# include <wincrypt.h>
# include <wintrust.h>
# include <softpub.h>
# include "util/redesign_update_key.h"
# include "util/redesign_update_verify.h"
# include "util/redesign_update_rights.h"
#elif defined(__linux__)
# include <cstdio>
# include "util/redesign_linux_package.hpp"
# include "util/redesign_update_key.h"
# include "util/redesign_update_verify.h"
#elif defined(__APPLE__)
# include <cerrno>
# include <csignal>
# include <vector>
# include <sys/wait.h>
# include <QTemporaryFile>
# include <vlc_spawn.h>
# include "util/redesign_update_key.h"
# include "util/redesign_update_verify.h"
#endif

#include "dialogs/dialogs_provider.hpp"
#include "dialogs/firstrun/whats_new_text.hpp"
#include "iptv/iptv_addon.hpp"
#include "maininterface/mainctx.hpp"
#include "medialibrary/mlqmltypes.hpp"
#include "player/player_controller.hpp"
#include "player/subtitle_services.hpp"
#include "playlist/playlist_controller.hpp"
#include "util/http_request.hpp"
#include "util/redesign_delta.hpp"
#include "util/redesign_version.hpp"

namespace {
// (the parts of a small update: util/redesign_delta.cpp)
[[maybe_unused]] constexpr qint64 largestFile = RedesignDelta::largestFile;
using RedesignDelta::block;
using RedesignDelta::sha256Hex;

// The newest releases (not only GitHub's "latest"): a release made for some
// systems only (0.6.4 had no Android app) must not hide the last one of this
// system, nor be offered to it (onRelease picks the newest with its package).
// Fifteen keep the answer small (a release's notes and its files made 70 KB
// of JSON up to 0.6.9, about a third of it since: 30 releases were 1.4 MB,
// over the old 1 MB limit: "GitHub sent an unexpected answer (200)" in
// 0.6.5's first build) and are the way a copy finds from its version to the
// newest: a release carries the small update from the release before it only
// (findSteps), so a copy fourteen releases behind still updates with them.
const char releasesApi[] = "https://api.github.com/repos/" VLC_REDESIGN_REPO "/releases?per_page=15";
// A copy from the .deb, the .rpm or the Flatpak looks further back: up to
// 0.9.6 its package is in a full release only, and more than fourteen small
// ones may follow that (about 1.5 MB then, once a day).
[[maybe_unused]] const char releasesApiFar[] = "https://api.github.com/repos/" VLC_REDESIGN_REPO "/releases?per_page=60";
// (a way through more releases than this is no small update anymore)
[[maybe_unused]] constexpr int maxUpdateSteps = 14;
// The package of a release, taken apart here for a copy that has neither a
// way of small updates nor an installer (wholePackage): its size, and its
// files (as many as the update helper puts in place)
[[maybe_unused]] constexpr qint64 largestPackage = 512 * 1024 * 1024;
constexpr int maxPackageFiles = 4096;
const qint64 releasesMaxBytes = 8 * 1024 * 1024;
const char latestReleasePage[] = VLC_REDESIGN_REPO_URL "/releases/latest";
const char keyLastCheck[] = "redesign/update-last-check";
const char keySkipped[] = "redesign/update-skip";
// the version the helper was started for with an administrator's rights
const char keyTakenIn[] = "redesign/update-taken-in";
const char keyReopen[] = "redesign/update-reopen";   // address, then "live" when it is so, then its options
const char kNoHistory[] = ":no-save-recentplay";
// each step of a download (a stalled read ends it), and the whole of it
constexpr int downloadStepMs = 30 * 1000;
// (a small update is a few megabytes, held in the memory until its checksum
// is read: its size comes from the release's page, which nothing signs)
[[maybe_unused]] constexpr qint64 largestDelta = qint64(256) * 1024 * 1024;

// The switches of the CI's test of the update through the app (#117,
// extras/juxtopposed/ci/macos-app-update-test.sh). The test runs the released
// disk image of macOS, so they are in that build and in no other: read from
// the environment, they would let a program that sets a user's environment
// make an installed copy take itself for an old version and update itself
// at every start.
#ifdef __APPLE__
bool updateTestAuto()
{
    return qEnvironmentVariable("VLC_REDESIGN_UPDATE_TEST_AUTO") == QLatin1String("1");
}

QString updateTestAs()
{
    return qEnvironmentVariable("VLC_REDESIGN_UPDATE_TEST_AS");
}
#else
bool updateTestAuto()
{
    return false;
}

QString updateTestAs()
{
    return QString();
}
#endif
constexpr int downloadDeadlineMs = 30 * 60 * 1000;
// Every release's SHA256SUMS.txt is signed with the project's key
// (SHA256SUMS.txt.sig, redesign_update_key.h) since 0.4.0: a release whose
// checksums don't carry a good signature is never installed.
const char sumsName[] = "SHA256SUMS.txt";
const char sumsSignatureName[] = "SHA256SUMS.txt.sig";
// The files of this build's architecture (docs/MASTER-PLAN.md, 13.5): an
// x64 copy never takes an ARM64 file or the other way round, even when it
// runs emulated. The x64 small updates keep the name they had before ARM64
// (the copies already installed look for it).
#if defined(_WIN32) && (defined(_M_ARM64) || defined(__aarch64__))
const char installerSuffix[] = "-winarm64-setup.exe";
const char deltaInfix[] = "-winarm64";
const char packageSuffix[] = "-winarm64.zip";
#elif defined(_WIN32)
const char installerSuffix[] = "-win64-setup.exe";
const char deltaInfix[] = "";
const char packageSuffix[] = "-win64.zip";
#elif defined(__APPLE__)
// macOS updates the application it runs from with the release's disk image
// of this Mac's architecture (extras/juxtopposed/macos/vlc-redesign-update.sh
// copies its application next to this one, then swaps them once VLC has
// quit); a release without that image is not an update of this Mac
# if defined(__aarch64__) || defined(__arm64__)
const char ownPackageSuffix[] = "-macos-arm64.dmg";
const char ownArchiveSuffix[] = "-macos-arm64.app.zip";
# else
const char ownPackageSuffix[] = "-macos-x86_64.dmg";
const char ownArchiveSuffix[] = "-macos-x86_64.app.zip";
# endif
// (#117) The release's zip of the application is taken before its disk image
// when there is one: the helper unpacks it with ditto, no image to open (on a
// user's Mac the attach of the image never answered when VLC started it)

// The application bundle this VLC runs from (…/VLC Redesign.app), empty when
// it doesn't run from one
QString ownBundle()
{
    const QString bundle = QDir(QCoreApplication::applicationDirPath() + QStringLiteral("/../..")).canonicalPath();
    return bundle.endsWith(QLatin1String(".app"), Qt::CaseInsensitive) ? bundle : QString();
}

QString updateScript()
{
    return QCoreApplication::applicationDirPath() + QStringLiteral("/../Resources/vlc-redesign-update.sh");
}

// A program run to its end, never longer than limitMs: its exit code (-1 when
// it was ended for taking too long, -2 when it did not end by itself, -3 when
// it could not be started) and what it printed.
//
// (#117) Not QProcess: VLC blocks SIGCHLD in all its threads (bin/darwinvlc.m)
// and Qt hears of a child's end on macOS only from that signal, so
// waitForFinished() never saw the helper end (a user's Mac waited the whole
// ten, then six, minutes on "Preparing the update", whatever the helper did).
// waitpid() needs no signal. vlc_spawn() also clears the blocked signals in
// the child: inherited, SIGTERM blocked kept the helper's shell from stopping
// the watcher of a step that had ended, and every step "did not answer" after
// its two minutes.
struct HelperRun
{
    int code = -3;
    QByteArray out;
    QByteArray err;
};

HelperRun runHelper(const QStringList &args, qint64 limitMs)
{
    HelperRun run;
    // (its outputs to files: a pipe nobody reads while it runs could fill)
    QTemporaryFile out, err;
    if (args.isEmpty() || !out.open() || !err.open())
        return run;
    std::vector<QByteArray> names;
    for (const QString &arg : args)
        names.push_back(QFile::encodeName(arg));
    std::vector<const char *> argv;
    for (const QByteArray &name : names)
        argv.push_back(name.constData());
    argv.push_back(nullptr);
    // (nothing typed to it: -1 is /dev/null)
    const int fds[] = { -1, out.handle(), err.handle(), -1 };
    pid_t pid;
    if (vlc_spawn(&pid, argv[0], fds, argv.data()) != 0)
        return run;
    QElapsedTimer taken;
    taken.start();
    int status = 0;
    pid_t ended;
    for (;;) {
        ended = waitpid(pid, &status, WNOHANG);
        if (ended == -1 && errno == EINTR)
            continue;
        if (ended != 0 || taken.elapsed() >= limitMs)
            break;
        QThread::msleep(200);
    }
    if (ended == 0) {
        // Asked to stop first: the helper then ends the step it is in,
        // releases the image and removes a copy that is not whole (its own
        // last lines). Ended outright only when it has not after 15 s: that
        // left the image attached and its tool running.
        kill(pid, SIGTERM);
        QElapsedTimer asked;
        asked.start();
        do {
            QThread::msleep(200);
            ended = waitpid(pid, &status, WNOHANG);
        } while ((ended == 0 || (ended == -1 && errno == EINTR)) && asked.elapsed() < 15000);
        if (ended == 0 || (ended == -1 && errno == EINTR)) {
            kill(pid, SIGKILL);
            vlc_waitpid(pid);
            ended = 0;
        }
        // (it ended well by itself just as its time was up: its copy is whole)
        run.code = ended == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0 ? 0 : -1;
    } else {
        run.code = ended == pid && WIFEXITED(status) ? WEXITSTATUS(status) : -2;
    }
    QFile said(out.fileName());
    if (said.open(QIODevice::ReadOnly))
        run.out = said.readAll();
    QFile errors(err.fileName());
    if (errors.open(QIODevice::ReadOnly))
        run.err = errors.readAll();
    return run;
}
#elif defined(__linux__)
// Linux updates the AppImage it runs from (the release's AppImage of this
// architecture, put in its place); the other packages open the release page
# if defined(__aarch64__)
const char installerSuffix[] = "-aarch64.AppImage";
# else
const char installerSuffix[] = "-x86_64.AppImage";
# endif
#endif

#ifdef __linux__
using RedesignLinuxPackage::Format;
QString runningAppImage();
bool trustedUrl(const QString &address);

// The distro packages carry a marker beside the program's folders. The
// folder alone says nothing, since the tarball can be unpacked there too.
Format systemPackageFormat()
{
    static const Format format = [] {
        if (!runningAppImage().isEmpty())
            return Format::Other;
        // (this program's own Flatpak, run from inside it: /app/vlc-redesign in
        // the released bundle, /app/bin in one built from the manifest. The
        // folder is named first: the plugin is built with QStringBuilder,
        // whose "+" gives no string to ask startsWith of)
        const QString folder = QCoreApplication::applicationDirPath() + QLatin1Char('/');
        if (qgetenv("FLATPAK_ID") == VLC_REDESIGN_FLATPAK_ID && folder.startsWith(QLatin1String("/app/")))
            return Format::Flatpak;
        QFile kind(QCoreApplication::applicationDirPath() + QStringLiteral("/../package-kind"));
        if (!kind.open(QIODevice::ReadOnly))
            return Format::Other;
        const QByteArray word = kind.read(16).trimmed();
        return word == "deb" ? Format::Deb : word == "rpm" ? Format::Rpm : Format::Other;
    }();
    return format;
}

bool hasSystemPackage(const QJsonObject &release, Format format)
{
# if defined(__aarch64__)
    constexpr bool arm64 = true;
# else
    constexpr bool arm64 = false;
# endif
    const bool liveTvInstalled = (format == Format::Deb || format == Format::Rpm)
        && QFileInfo::exists(QCoreApplication::applicationDirPath()
                            + QStringLiteral("/../lib/vlc/plugins/misc/libiptv_plugin.so"));
    return RedesignLinuxPackage::hasMatchingAssets(release, format, arm64, liveTvInstalled, trustedUrl);
}
#endif

// Whether a release carries this build's package: its installer (Windows),
// its AppImage, .deb, .rpm or Flatpak (Linux: the one this copy came from,
// as a small release up to 0.9.6 has the AppImage only) or its disk image
// (macOS) of this architecture
bool hasOwnPackage(const QJsonObject &release)
{
#if defined(_WIN32)
    const QLatin1String suffix(installerSuffix);
#elif defined(__linux__)
    const Format format = systemPackageFormat();
    if (format != Format::Other)
        return hasSystemPackage(release, format);
    const QLatin1String suffix(installerSuffix);
#elif defined(__APPLE__)
    const QLatin1String suffix(ownPackageSuffix);
#else
    return false;
#endif
#if defined(_WIN32) || defined(__linux__) || defined(__APPLE__)
    for (const QJsonValue asset : release.value(QLatin1String("assets")).toArray()) {
        const QString name = asset.toObject().value(QLatin1String("name")).toString();
        if (name.endsWith(suffix, Qt::CaseInsensitive))
            return true;
#ifdef __APPLE__
        if (name.endsWith(QLatin1String(ownArchiveSuffix), Qt::CaseInsensitive))
            return true;
#endif
    }
    return false;
#endif
}

#if !defined(NDEBUG) && defined(VLC_REDESIGN_UPDATE_TEST_SERVER)
// for testing updates against a local server, not GitHub: only in a build
// made for it (VLC_REDESIGN_UPDATE_TEST_SERVER defined), never a release
QString testApi()
{
    return QString::fromUtf8(qgetenv("VLC_REDESIGN_UPDATE_API"));
}
#endif

// What is downloaded comes from the project's own releases on GitHub, over
// HTTPS (WinHTTP then follows its redirects to its storage, never to plain
// HTTP): never a file of another repository the release data could name
bool trustedUrl(const QString &address)
{
    const QUrl url(address);
    const QString host = url.host().toLower();
    static const QString prefix = QStringLiteral("/" VLC_REDESIGN_REPO "/releases/download/");
    const QString path = url.path();
    const QString encodedPath = url.path(QUrl::FullyEncoded);
    if (url.isValid() && url.scheme() == QLatin1String("https") && url.userInfo().isEmpty()
        && !url.hasQuery() && !url.hasFragment()
        && url.port(443) == 443 && host == QLatin1String("github.com")
        && path.startsWith(prefix, Qt::CaseInsensitive)
        && !path.contains(QLatin1Char('\\'))
        && !encodedPath.contains(QLatin1String("%2f"), Qt::CaseInsensitive)
        && !encodedPath.contains(QLatin1String("%5c"), Qt::CaseInsensitive)
        && !encodedPath.contains(QLatin1String("%2e"), Qt::CaseInsensitive))
    {
        const QStringList rest = path.mid(prefix.size()).split(QLatin1Char('/'));
        if (rest.size() == 2) {
            bool ok = true;
            for (const QString &part : rest)
                if (part.isEmpty() || part == QLatin1String(".") || part == QLatin1String(".."))
                    ok = false;
            if (ok)
                return true;
        }
    }
#if !defined(NDEBUG) && defined(VLC_REDESIGN_UPDATE_TEST_SERVER)
    // the test server's own files
    const QUrl api(testApi());
    return !api.host().isEmpty() && url.scheme() == api.scheme() && url.host() == api.host()
           && url.port() == api.port();
#else
    return false;
#endif
}

#ifdef _WIN32
// The publisher an Authenticode signature names, if the file carries one
// Windows trusts; empty otherwise. wintrust.dll and crypt32.dll are loaded
// here: nothing else of the interface needs them.
QString trustedSigner(const QString &path)
{
    using VerifyFn = LONG(WINAPI *)(HWND, GUID *, LPVOID);
    using ProvDataFn = CRYPT_PROVIDER_DATA *(WINAPI *)(HANDLE);
    using ProvSignerFn = CRYPT_PROVIDER_SGNR *(WINAPI *)(CRYPT_PROVIDER_DATA *, DWORD, BOOL, DWORD);
    using NameFn = DWORD(WINAPI *)(PCCERT_CONTEXT, DWORD, DWORD, void *, LPWSTR, DWORD);
    static HMODULE wintrust = LoadLibraryExW(L"wintrust.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    static HMODULE crypt32 = LoadLibraryExW(L"crypt32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!wintrust || !crypt32)
        return {};
    const auto verify = reinterpret_cast<VerifyFn>(
        reinterpret_cast<void *>(GetProcAddress(wintrust, "WinVerifyTrust")));
    const auto provData = reinterpret_cast<ProvDataFn>(
        reinterpret_cast<void *>(GetProcAddress(wintrust, "WTHelperProvDataFromStateData")));
    const auto provSigner = reinterpret_cast<ProvSignerFn>(
        reinterpret_cast<void *>(GetProcAddress(wintrust, "WTHelperGetProvSignerFromChain")));
    const auto nameOf = reinterpret_cast<NameFn>(
        reinterpret_cast<void *>(GetProcAddress(crypt32, "CertGetNameStringW")));
    if (!verify || !provData || !provSigner || !nameOf)
        return {};

    const QString native = QDir::toNativeSeparators(path);
    WINTRUST_FILE_INFO file = {};
    file.cbStruct = sizeof(file);
    file.pcwszFilePath = reinterpret_cast<LPCWSTR>(native.utf16());
    WINTRUST_DATA data = {};
    data.cbStruct = sizeof(data);
    data.dwUIChoice = WTD_UI_NONE;
    // (no revocation lists: offline, no update would ever be accepted)
    data.fdwRevocationChecks = WTD_REVOKE_NONE;
    data.dwUnionChoice = WTD_CHOICE_FILE;
    data.pFile = &file;
    data.dwStateAction = WTD_STATEACTION_VERIFY;
    GUID action = WINTRUST_ACTION_GENERIC_VERIFY_V2;
    QString name;
    if (verify(static_cast<HWND>(INVALID_HANDLE_VALUE), &action, &data) == ERROR_SUCCESS) {
        CRYPT_PROVIDER_DATA *provider = provData(data.hWVTStateData);
        CRYPT_PROVIDER_SGNR *signer = provider ? provSigner(provider, 0, FALSE, 0) : nullptr;
        if (signer && signer->csCertChain > 0 && signer->pasCertChain[0].pCert) {
            // the subject and the authority that issued its certificate: a
            // certificate of the same name from another authority is another
            // publisher (signerDisplayName shows the subject only)
            wchar_t subject[256] = {}, issuer[256] = {};
            if (nameOf(signer->pasCertChain[0].pCert, CERT_NAME_SIMPLE_DISPLAY_TYPE, 0, nullptr, subject, 256) > 1
                && nameOf(signer->pasCertChain[0].pCert, CERT_NAME_SIMPLE_DISPLAY_TYPE, CERT_NAME_ISSUER_FLAG,
                          nullptr, issuer, 256) > 1)
                name = QString::fromWCharArray(subject) + QChar(0x1F) + QString::fromWCharArray(issuer);
        }
    }
    data.dwStateAction = WTD_STATEACTION_CLOSE;
    verify(static_cast<HWND>(INVALID_HANDLE_VALUE), &action, &data);
    return name;
}
#endif

// Whether a release must come with signed checksums: always. Every release
// from 0.4.0 on has them, and a copy only updates to a newer one. (By the
// release's version, an old tag offered as an update, with a version taken
// from the test switches, was installed without its signature.)
bool signatureRequired(const QString &)
{
    return true;
}

// SHA256SUMS.txt checked against its signature by the key the app carries:
// whoever can publish on GitHub (an account, a token) still can't make the
// checksums of an update without the private key, which never leaves the
// release PC (extras/juxtopposed/signing/release-key.ps1)
bool goodSignature(const QByteArray &sums, const QByteArray &signature)
{
#if defined(_WIN32) || defined(__linux__) || defined(__APPLE__)
    return vlc_redesign_verify_signature(vlc_redesign_update_key, sums.constData(),
                                         static_cast<size_t>(sums.size()),
                                         reinterpret_cast<const unsigned char *>(signature.constData()),
                                         static_cast<size_t>(signature.size())) == 1;
#else
    // (no updater: nothing is installed from here)
    Q_UNUSED(sums);
    Q_UNUSED(signature);
    return false;
#endif
}

// The checksums don't tell who built the files they list unless they are
// signed (above). A copy whose vlc.exe is signed (the releases signed
// through SignPath, CODE_SIGNING_POLICY.md) also takes only programs signed
// by the same publisher: an error for a file that isn't. A copy that isn't
// signed has no publisher to compare with (its builds by hand, the releases
// before signing): the checksums are then the check.
QString publisherMismatch(const QString &path)
{
#ifdef _WIN32
    static const QString own = trustedSigner(QCoreApplication::applicationFilePath());
    if (own.isEmpty() || trustedSigner(path) == own)
        return {};
    return qtr("The update isn't signed by the publisher of this copy (%1), so it wasn't used.")
        .arg(own.section(QChar(0x1F), 0, 0));
#else
    Q_UNUSED(path);
    return {};
#endif
}

#ifdef _WIN32
// The rights this copy runs with were asked for (Windows' question, another
// account's name and password), by the rule the update helper has too
// (redesign_update_rights.h). The helper does no update for such a run: the
// installer then. (Asked once: the rights of a run don't change.)
bool askedRights()
{
    static const bool asked = vlc_redesign_asked_rights();
    return asked;
}

// Setup installed this folder for everyone: by the text the registry has,
// as the helper compares it (installed_for_everyone)
bool installedForEveryone(const QString &dir)
{
    const QSettings entry(QStringLiteral("HKEY_LOCAL_MACHINE\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"
                                         "{8F3C2A61-5B7E-4D9A-9C1E-6A2F0B4D7E15}_is1"), QSettings::NativeFormat);
    QString location = entry.value(QStringLiteral("InstallLocation")).toString();
    if (location.endsWith(QLatin1Char('\\')))
        location.chop(1);
    return !location.isEmpty() && location.compare(QDir::toNativeSeparators(dir), Qt::CaseInsensitive) == 0;
}

// Where a small update is staged for a copy the user can't write: the user's
// own folder, on this PC only (AppData\Local: megabytes of programs don't
// belong in the profile a network carries from PC to PC). The helper trusts
// nothing in it.
QString userWorkDir()
{
    char *dir = config_GetUserDir(VLC_CACHE_DIR);
    const QString profile = dir ? QDir::fromNativeSeparators(QString::fromUtf8(dir)) : QString();
    free(dir);
    // (a portable profile keeps everything beside the program)
    if (profile.startsWith(QCoreApplication::applicationDirPath() + QLatin1Char('/'), Qt::CaseInsensitive))
        return QDir(profile).filePath(QStringLiteral("update"));
    const QString local = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    return profile.isEmpty() || local.isEmpty() ? QString() : local + QStringLiteral("/VLC Redesign/update");
}

// What proves a stage in the user's folder, and its lists (stageFinish)
void removeProof(const QString &work)
{
    for (const char *name : { "/SHA256SUMS.txt", "/SHA256SUMS.txt.sig", "/files.txt", "/manifest.txt",
                              "/removed.txt" })
        QFile::remove(work + QLatin1String(name));
}
#endif

// The same for every program of a staged small update
QString stagedPublisherMismatch(const QString &staged)
{
#ifdef _WIN32
    QDirIterator it(staged, { QStringLiteral("*.exe"), QStringLiteral("*.dll") }, QDir::Files,
                    QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString error = publisherMismatch(it.next());
        if (!error.isEmpty())
            return error;
    }
#else
    Q_UNUSED(staged);
#endif
    return {};
}

HttpRequest githubRequest(const QString &url, qsizetype maxBytes, int timeoutMs)
{
    HttpRequest request;
    request.url = QUrl(url);
    request.maxBytes = maxBytes;
    request.timeoutMs = timeoutMs;
    // the whole request capped too (the releases list and the downloads raise
    // it): a slow-drip answer cannot hold Checking or Downloading forever
    request.deadlineMs = std::max(timeoutMs * 3, 60 * 1000);
    // GitHub refuses API requests without a User-Agent
    request.headers.append(qMakePair(QByteArray("User-Agent"), QByteArray("VLC-Redesign/" VLC_REDESIGN_VERSION)));
    request.headers.append(qMakePair(QByteArray("Accept"), QByteArray("application/vnd.github+json")));
    // (the CI's test of the update through the app, #117: the shared addresses of the CI's machines soon reach
    // GitHub's limit for anonymous API requests. With the test switch on, the workflow's own token goes with the
    // requests to GitHub's API, and to nothing else)
    if (updateTestAuto()
        && request.url.scheme() == QLatin1String("https") && request.url.host() == QLatin1String("api.github.com")) {
        const QByteArray token = qgetenv("VLC_REDESIGN_UPDATE_TEST_TOKEN");
        if (!token.isEmpty() && token.size() < 512 && !token.contains('\n') && !token.contains('\r'))
            request.headers.append(qMakePair(QByteArray("Authorization"), QByteArray("Bearer ") + token));
    }
    return request;
}

// "v1.2.3-beta.1" -> numbers {1, 2, 3} and pre-release "beta.1"
void splitVersion(QString v, QList<int> &numbers, QString &pre)
{
    v = v.trimmed();
    if (v.startsWith('v') || v.startsWith('V'))
        v.remove(0, 1);
    const qsizetype dash = v.indexOf('-');
    pre = dash >= 0 ? v.mid(dash + 1) : QString();
    const QString core = dash >= 0 ? v.left(dash) : v;
    for (const QString &part : core.split('.'))
        numbers.append(part.toInt());
    while (numbers.size() < 3)
        numbers.append(0);
}

// The release notes in a few plain lines (WhatsNewText::releaseSummary: the
// card of 0.8.3 on Windows began with a Samsung TV line and an Android TV
// one, and a bullet wrapped over two lines lost its second)
QString summarise(const QString &markdown)
{
    return WhatsNewText::releaseSummary(markdown);
}

// A path of the delta, relative to VLC's folder: never out of it, never
// the user's data
bool safeRelativePath(const QString &path)
{
    if (path.isEmpty() || path.contains(QLatin1String("..")) || path.contains(':')
        || path.startsWith('/') || path.startsWith('\\'))
        return false;
    // each part of it: none empty or ".", no short 8.3 name ("PORTAB~1"), none
    // ending in a dot or a space (Windows reads those as another name), so the
    // first part really is not the user's data nor the update's own files
    // ("./portable/vlcrc" passed a check of the start alone)
    const QStringList parts = QString(path).replace('\\', '/').split('/');
    for (const QString &part : parts)
        if (part.isEmpty() || part == QLatin1String(".") || part.contains('~')
            || part.endsWith('.') || part.endsWith(' '))
            return false;
    return !parts.first().startsWith(QLatin1String("portable"), Qt::CaseInsensitive)
           && !parts.first().startsWith(QLatin1String(".update"), Qt::CaseInsensitive);
}

// A file whole on the disk before it has its name: QSaveFile writes a
// temporary file, syncs it (fsync or fdatasync; FlushFileBuffers on
// Windows) and only then renames it into place
// (extras/juxtopposed/savefile-sync-test.cpp sees that order); with these
// permissions when some are given
bool writeDurably(const QString &path, const QByteArray &data,
                  QFileDevice::Permissions permissions = QFileDevice::Permissions())
{
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly))
        return false;
    // (before the data: never readable by others, not for a moment)
    if (permissions != QFileDevice::Permissions() && !out.setPermissions(permissions))
        return false;
    if (out.write(data) != data.size())
        return false;
    return out.commit();
}

// vlc-redesign-update.exe puts the update in place once VLC has quit: a copy
// of it, so the update can replace it too. Run once now, on the worker
// thread (it returns at once without arguments): Windows may check a new
// program for seconds when it first runs, better now than on Restart.
#ifdef _WIN32
// A helper without a window: no "busy" pointer while it runs (#266)
void noStartFeedback(QProcess &process)
{
    process.setCreateProcessArgumentsModifier([](QProcess::CreateProcessArguments *arguments) {
        arguments->startupInfo->dwFlags |= STARTF_FORCEOFFFEEDBACK;
    });
}
#endif

// A link, of either kind: Qt tells a Windows junction apart from a symbolic
// link, and QDir::removeRecursively() goes into a junction
bool isLink(const QFileInfo &info)
{
    return info.isSymLink() || info.isJunction();
}

bool prepareHelper(const QString &dir)
{
    const QString work = dir + QStringLiteral("/.update");
    const QString helper = work + QStringLiteral("/vlc-redesign-update.exe");
    const QString installed = dir + QStringLiteral("/vlc-redesign-update.exe");
    if (isLink(QFileInfo(work)) || isLink(QFileInfo(installed)) || !publisherMismatch(installed).isEmpty())
        return false;
    QFile::remove(helper);
    // (written to the disk too: ready.txt follows it)
    QFile source(installed);
    if (!source.open(QIODevice::ReadOnly) || !writeDurably(helper, source.readAll()))
        return false;
    if (isLink(QFileInfo(helper)) || !publisherMismatch(helper).isEmpty()) {
        QFile::remove(helper);
        return false;
    }
    QProcess probe;
#ifdef _WIN32
    noStartFeedback(probe);
#endif
    probe.start(helper, {});
    probe.waitForFinished(30000);
    return true;
}

#if !defined(_WIN32) && !defined(__APPLE__)
// The AppImage this program runs from, or nothing. Every program an AppImage
// starts inherits its APPIMAGE variable: it counts only when this program's
// own file is inside that image's mounted folder (APPDIR), else a copy from
// a package, started by another AppImage, would write over that one's file.
[[maybe_unused]] QString runningAppImage()
{
    const QString image = qEnvironmentVariable("APPIMAGE");
    const QString mounted = qEnvironmentVariable("APPDIR");
    if (image.isEmpty() || mounted.isEmpty())
        return {};
    const QString folder = QDir(mounted).canonicalPath();
    const QString self = QFileInfo(QCoreApplication::applicationFilePath()).canonicalFilePath();
    if (folder.isEmpty() || !self.startsWith(folder + QLatin1Char('/')))
        return {};
    return image;
}
#endif

// What a request of the updater found, for the log (the user is told in a
// sentence): the transport's error, else the answer's status
QByteArray failureOf(const HttpResponse &response)
{
    if (!response.error.isEmpty())
        return response.error.toUtf8();
    return QByteArray("HTTP ") + QByteArray::number(response.status);
}

// The answer says nothing of what was asked for: none came, the server was
// busy, or it was asked too often (GitHub's 403 with no requests left, as
// in check). The same request may do later.
static bool noAnswer(const HttpResponse &response)
{
    return !response.error.isEmpty() || response.status == 0 || response.status == 408
           || response.status == 429 || response.status >= 500
           || (response.status == 403 && response.header("x-ratelimit-remaining").trimmed() == "0");
}

// Where an installer (Windows) or a disk image (macOS) is saved before it is
// run (downloadInstaller)
QString installerFolder()
{
    const QString temp = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    // (none known: nowhere, never at the root of the drive)
    return temp.isEmpty() ? QString() : temp + QStringLiteral("/vlc-redesign-update");
}

bool removeFile(const QString &path)
{
    if (QFile::remove(path))
        return true;
    // (a read-only file, as QDir::removeRecursively() does)
    const QFile::Permissions permissions = QFile::permissions(path);
    return !(permissions & QFile::WriteUser)
        && QFile::setPermissions(path, permissions | QFile::WriteUser) && QFile::remove(path);
}

// A folder of the updater's own removed with what it holds, never through a
// link: a junction planted in a folder that is cleaned up would have the
// files of its target removed. A link is removed as the link.
bool removeTree(const QString &path)
{
    const QFileInfo top(path);
    if (isLink(top))
        return QFile::remove(path) || QDir().rmdir(path);
    if (!top.isDir())
        return !top.exists() || removeFile(path);
    bool ok = true;
    const QFileInfoList entries = QDir(path).entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot
                                                           | QDir::Hidden | QDir::System);
    for (const QFileInfo &entry : entries) {
        const QString file = entry.filePath();
        if (isLink(entry))
            ok = (QFile::remove(file) || QDir().rmdir(file)) && ok;
        else if (entry.isDir())
            ok = removeTree(file) && ok;
        else
            ok = removeFile(file) && ok;
    }
    return QDir().rmdir(path) && ok;
}

// The installers the sessions before downloaded (run once, then left there:
// a hundred MB each) go at the start. Those of the last hour stay: another
// VLC may be saving one now, or the installer still running (it opens VLC
// again at its end); the next start takes them
void removeOldInstallers()
{
#ifdef __linux__
    // Nothing is saved there on Linux (the AppImage is replaced where it
    // is), and /tmp is every user's: a folder of this name can be another
    // user's, with links in it. Left alone.
    return;
#endif
    const QString folder = installerFolder();
    if (folder.isEmpty())
        return;
    const QDir dir(folder);
    if (!dir.exists())
        return;
    // (a link of this name, planted in a temporary folder that several users
    // share: the files of its target are not ours to remove)
    if (isLink(QFileInfo(folder)))
        return;
    const QDateTime before = QDateTime::currentDateTime().addSecs(-3600);
    for (const QFileInfo &entry : dir.entryInfoList(QDir::Files | QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System))
    {
        // Read again: a download of this session may have just replaced it,
        // and what it is now is what is removed (a folder that became a link
        // or a junction meanwhile goes as the link, never what it leads to)
        const QFileInfo now(entry.filePath());
        if (now.lastModified() >= before)
            continue;
        removeTree(now.filePath());
    }
    // (the folder too, once it is empty)
    QDir().rmdir(folder);
}

// Where VLC was when it closed for an update (the page of the library, the
// queue and the media it was at, paused or not, the speed), for the start
// after it: one file of the user's own in the settings folder. Read once and
// removed at any start, and not used when it is older than this or not of
// this format: a start of the user's own, later, is a start as any other
const char sessionFile[] = "update-session.json";
constexpr int sessionFormat = 1;
constexpr qint64 sessionMaxAgeSecs = 15 * 60;
constexpr qint64 sessionMaxBytes = 16 * 1024 * 1024;
// (a queue longer than this is not kept: the media that plays, as before)
constexpr size_t sessionQueueMax = 5000;

QString sessionPath()
{
    char *dir = config_GetUserDir(VLC_CONFIG_DIR);
    if (dir == nullptr)
        return {};
    const QString path = QDir(QString::fromUtf8(dir)).filePath(QLatin1String(sessionFile));
    free(dir);
    return path;
}

void removeSession()
{
    const QString path = sessionPath();
    if (!path.isEmpty())
        QFile::remove(path);
}

QJsonObject takeSession()
{
    const QString path = sessionPath();
    if (path.isEmpty() || !QFileInfo::exists(path))
        return {};
    QByteArray data;
    {
        QFile file(path);
        if (!isLink(QFileInfo(path)) && file.size() <= sessionMaxBytes && file.open(QIODevice::ReadOnly))
            data = file.read(sessionMaxBytes);
    }
    QFile::remove(path);
    const QJsonObject session = QJsonDocument::fromJson(data).object();
    const qint64 age = QDateTime::currentSecsSinceEpoch() - qint64(session.value(QLatin1String("at")).toDouble());
    if (session.value(QLatin1String("format")).toInt() != sessionFormat || age < -60 || age > sessionMaxAgeSecs)
        return {};
    return session;
}

// What a page is opened with: text, an address, a number, a switch, an id of
// the library. Anything else (the folder of a device being browsed) cannot be
// written down
bool propertyToJson(const QVariant &value, QJsonValue &json)
{
    if (value.userType() == qMetaTypeId<MLItemId>()) {
        const MLItemId id = value.value<MLItemId>();
        json = QJsonObject { { QStringLiteral("ml-id"), QString::number(id.id) },
                             { QStringLiteral("ml-type"), int(id.type) } };
        return true;
    }
    switch (value.typeId()) {
    case QMetaType::QString:
        json = value.toString();
        return true;
    case QMetaType::QUrl:
        json = QJsonObject { { QStringLiteral("url"), value.toUrl().toString(QUrl::FullyEncoded) } };
        return true;
    case QMetaType::Bool:
        json = value.toBool();
        return true;
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::LongLong:
        json = value.toLongLong();
        return true;
    case QMetaType::Double:
    case QMetaType::Float:
        json = value.toDouble();
        return true;
    default:
        return false;
    }
}

// (invalid for what this version did not write)
QVariant propertyFromJson(const QJsonValue &json)
{
    if (json.isString() || json.isBool() || json.isDouble())
        return json.toVariant();
    const QJsonObject object = json.toObject();
    if (object.value(QLatin1String("url")).isString())
        return QUrl(object.value(QLatin1String("url")).toString());
    bool ok = false;
    const qint64 id = object.value(QLatin1String("ml-id")).toString().toLongLong(&ok);
    const int type = object.value(QLatin1String("ml-type")).toInt(-1);
    if (ok && type >= VLC_ML_PARENT_UNKNOWN && type <= VLC_ML_PARENT_PLAYLIST)
        return QVariant::fromValue(MLItemId(id, vlc_ml_parent_type(type)));
    return {};
}

// The queue of a session, as it was; empty when any of it is not as written
QVector<vlc::playlist::Media> sessionQueue(const QJsonObject &session)
{
    QVector<vlc::playlist::Media> queue;
    const QJsonArray saved = session.value(QLatin1String("queue")).toArray();
    if (size_t(saved.size()) > sessionQueueMax)
        return queue;
    const QString noHistory = QString::fromLatin1(kNoHistory);
    for (const QJsonValue &value : saved) {
        const QJsonObject entry = value.toObject();
        const QString url = entry.value(QLatin1String("url")).toString();
        if (url.isEmpty())
            return {};
        QStringList options;
        for (const QJsonValue &option : entry.value(QLatin1String("options")).toArray())
            options << option.toString();
        const vlc::playlist::Media media(url, entry.value(QLatin1String("name")).toString(),
                                         options.contains(noHistory) ? QStringList { noHistory } : QStringList());
        // (the other options untrusted, as a list's own are: VLC takes its safe
        // ones only, whoever wrote the file)
        for (const QString &option : options)
            if (media && option.startsWith(QLatin1Char(':')) && option != noHistory)
                input_item_AddOption(media.raw(), qtu(option), 0);
        queue.append(media);
    }
    return queue;
}

// The media that plays is alone in the queue (the one given at the start, or
// the link added): the rest of the queue it was in, before and after it. It
// stays the current one, also when the core has not started the queue yet
// (it starts the first media when none is)
void addQueueAround(vlc_playlist_t *playlist, const QVector<vlc::playlist::Media> &queue, int index)
{
    std::vector<input_item_t *> before, after;
    for (int i = 0; i < queue.size(); ++i)
        if (i != index)
            (i < index ? before : after).push_back(queue.at(i).raw());
    vlc::playlist::vlc_playlist_locker lock(playlist);
    if (vlc_playlist_Count(playlist) != 1)
        return;
    if (vlc_playlist_GetCurrentIndex(playlist) < 0 && vlc_playlist_GoTo(playlist, 0) != VLC_SUCCESS)
        return;
    if (!after.empty())
        vlc_playlist_Append(playlist, after.data(), after.size());
    if (!before.empty())
        vlc_playlist_Insert(playlist, 0, before.data(), before.size());
}

} // namespace

RedesignUpdater::RedesignUpdater(qt_intf_t *intf, QObject *parent)
    : QObject(parent)
    , m_intf(intf)
{
    m_startupTimer.setSingleShot(true);
    m_startupTimer.setInterval(8000);
    connect(&m_startupTimer, &QTimer::timeout, this, [this]() {
        // Looked at again every hour while VLC stays open (a copy left open
        // for days, one that started without a connection): the releases are
        // still asked once a day, or again after a check that got no answer
        m_startupTimer.start(3600 * 1000);
        // (the switch of Settings, turned off since VLC started: nothing more
        // is asked, nothing downloaded)
        if (!automaticCheck()) {
            heldStageStays(QString());
            return;
        }
        const bool quiet = m_state == Idle || m_state == UpToDate || (m_state == Failed && !m_manual);
        if (!quiet || m_verifyingStaged || m_aboutOpen) {
            // (an update held back at the start does not wait an hour for
            // the About window to close)
            if (!m_heldStage.isEmpty())
                m_startupTimer.start(8000);
            return;
        }
        // (a stage dropped or held at this start: asked about until the
        // releases answer, onRelease)
        if (m_stageDropped || checkDue())
            check(false);
    });
    connect(qApp, &QCoreApplication::aboutToQuit, this, &RedesignUpdater::applyOnExit);
    runInBackground(this, []() {
        QThread::currentThread()->setPriority(QThread::LowPriority);
        removeOldInstallers();
    });
    findStagedUpdate();
    resumeAfterUpdate();
    scheduleStartupCheck();

    // The CI's test of the update through the app (#117, extras/juxtopposed/ci/macos-app-update-test.sh): with
    // VLC_REDESIGN_UPDATE_TEST_AUTO=1 the check, Update now and Restart now are pressed by themselves, so the
    // app's own updater (its helper, the child process it waits for) runs as a user starts it. The update is
    // checked as always (the release key's signature of the checksums).
    if (updateTestAuto()) {
        msg_Info(m_intf, "update test: the check, Update now and Restart now go by themselves");
        connect(this, &RedesignUpdater::stateChanged, this, [this]() {
            msg_Info(m_intf, "update test: state %d", int(m_state));
            if (m_state == Available && canInstall())
                QTimer::singleShot(500, this, &RedesignUpdater::install);
            else if (m_state == Ready)
                QTimer::singleShot(500, this, &RedesignUpdater::restartNow);
        });
        QTimer::singleShot(3000, this, [this]() {
            if (m_state == Idle || m_state == UpToDate)
                check(true);
        });
    }
}

// The releases were not asked in the last 20 hours
bool RedesignUpdater::checkDue() const
{
    const QDateTime last = QDateTime::fromString(
        m_intf->mainSettings->value(keyLastCheck).toString(), Qt::ISODate);
    // (a last check in the future: the clock was wrong then)
    const qint64 since = last.secsTo(QDateTime::currentDateTimeUtc());
    return !last.isValid() || since < 0 || since > 20 * 3600;
}

// A few seconds after the start, unless the user is yet to say whether VLC
// may check (a new profile: the first-run setup asks)
void RedesignUpdater::scheduleStartupCheck()
{
    if (automaticCheck() && httpRequestSupported()
        && !(m_intf->p_mi && m_intf->p_mi->onlineChoicesPending()))
        m_startupTimer.start(8000);
    else {
        m_startupTimer.stop();
        // (the releases won't be asked about an update held back at the
        // start: it is offered as it is)
        heldStageStays(QString());
    }
}

bool RedesignUpdater::automaticCheck() const
{
    return var_InheritBool(m_intf, "redesign-update-check");
}

void RedesignUpdater::setAutomaticCheck(bool on)
{
    if (on != automaticCheck())
    {
        config_PutInt("redesign-update-check", on ? 1 : 0);
        config_SaveConfigFile(m_intf);
    }
    scheduleStartupCheck();
}

RedesignUpdater::~RedesignUpdater()
{
    // The interface is made again while VLC runs on (another way of showing
    // the video is tried): the value the session asked for the first media is
    // not left in place of the user's setting
    if (m_startPausedForced) {
        vlc_player_locker lock { m_intf->p_player };
        vlc_player_SetStartPaused(m_intf->p_player, var_InheritBool(m_intf, "start-paused"));
    }
    // VLC is quitting: the interface (and this) can go before the event
    // loop ends, so aboutToQuit alone may come too late
    if (qApp && qApp->property("isDying").toBool())
        applyOnExit();
}

QString RedesignUpdater::currentVersion() const
{
    // (the CI's test of the update through the app, #117: a build that takes itself for an older version,
    // VLC_REDESIGN_UPDATE_TEST_AS=0.8.6, so that the latest release is an update for it)
    static const QString testAs = []() {
        const QString as = updateTestAs();
        return as.size() <= 16 && QRegularExpression(QStringLiteral("^\\d+\\.\\d+\\.\\d+$")).match(as).hasMatch()
               ? as : QString();
    }();
    return testAs.isEmpty() ? QStringLiteral(VLC_REDESIGN_VERSION) : testAs;
}

QString RedesignUpdater::repositoryUrl() const
{
    return QStringLiteral(VLC_REDESIGN_REPO_URL);
}

QString RedesignUpdater::alsoOn() const
{
    // platforms.yml as extras/juxtopposed/platforms/render.py writes it for the
    // website (site/platforms.json), built in by assets.qrc: nothing is fetched
#if defined(_WIN32) && (defined(_M_ARM64) || defined(__aarch64__))
    const QString self = QStringLiteral("windows-arm64");
#elif defined(_WIN32)
    const QString self = QStringLiteral("windows");
#elif defined(__APPLE__)
    const QString self = QStringLiteral("macos");
#elif defined(__ANDROID__)
    const QString self = QStringLiteral("android");
#else
    const QString self = QStringLiteral("linux");
#endif
    QFile file(QStringLiteral(":/redesign/platforms.json"));
    if (!file.open(QIODevice::ReadOnly))
        return {};
    const QJsonArray platforms = QJsonDocument::fromJson(file.readAll()).object()
                                     .value(QLatin1String("platforms")).toArray();
    QStringList items;
    for (const QJsonValue &value : platforms)
    {
        const QJsonObject p = value.toObject();
        if (p.value(QLatin1String("id")).toString() == self)
            continue;
        const QString name = p.value(QLatin1String("short")).toString();
        if (name.isEmpty())
            continue;
        if (p.value(QLatin1String("available")).toBool())
            items << QStringLiteral("%1 %2").arg(name, p.value(QLatin1String("version")).toString());
        else if (p.value(QLatin1String("status")).toString() == QLatin1String("later"))
            items << qtr("%1 (later)").arg(name);
        else
            items << qtr("%1 (soon)").arg(name);
    }
    return items.join(QLatin1String(", "));
}

QString RedesignUpdater::platformName() const
{
#if defined(_WIN32) && (defined(_M_ARM64) || defined(__aarch64__))
    return QStringLiteral("Windows ARM64");
#elif defined(_WIN32)
    return QStringLiteral("Windows x64");
#elif defined(__APPLE__) && (defined(__aarch64__) || defined(__arm64__))
    return QStringLiteral("macOS Apple Silicon");
#elif defined(__APPLE__)
    return QStringLiteral("macOS Intel");
#else
# if defined(__aarch64__)
    QString name = QStringLiteral("Linux ARM64");
# else
    QString name = QStringLiteral("Linux x86_64");
# endif
    // the package it runs from, when it says so
    if (!runningAppImage().isEmpty())
        name += QStringLiteral(" · AppImage");
# ifdef __linux__
    else if (systemPackageFormat() == Format::Flatpak)
        name += QStringLiteral(" · Flatpak");
    else if (systemPackageFormat() == Format::Deb)
        name += QStringLiteral(" · deb");
    else if (systemPackageFormat() == Format::Rpm)
        name += QStringLiteral(" · rpm");
# else
    else if (qgetenv("FLATPAK_ID") == VLC_REDESIGN_FLATPAK_ID)
        name += QStringLiteral(" · Flatpak");
# endif
    return name;
#endif
}

QString RedesignUpdater::platformDetails() const
{
    return QStringLiteral("%1 (%2) · %3 · Qt %4")
        .arg(QSysInfo::prettyProductName(), QSysInfo::kernelVersion(),
             QSysInfo::currentCpuArchitecture(), QString::fromLatin1(qVersion()));
}

QString RedesignUpdater::appDir() const
{
    return QCoreApplication::applicationDirPath();
}

bool RedesignUpdater::versionLess(const QString &a, const QString &b)
{
    QList<int> na, nb;
    QString pa, pb;
    splitVersion(a, na, pa);
    splitVersion(b, nb, pb);
    for (int i = 0; i < std::max(na.size(), nb.size()); ++i) {
        const int x = i < na.size() ? na[i] : 0;
        const int y = i < nb.size() ? nb[i] : 0;
        if (x != y)
            return x < y;
    }
    // a pre-release comes before its release
    if (pa.isEmpty() != pb.isEmpty())
        return !pa.isEmpty();
    // part by part, as SemVer does: numbers as numbers (beta.9 before
    // beta.10), before words; fewer parts first when the rest is the same
    const QStringList xa = pa.split('.'), xb = pb.split('.');
    for (qsizetype i = 0; i < std::min(xa.size(), xb.size()); ++i) {
        bool numa, numb;
        const qulonglong ia = xa[i].toULongLong(&numa), ib = xb[i].toULongLong(&numb);
        if (numa && numb) {
            if (ia != ib)
                return ia < ib;
        } else if (numa != numb) {
            return numa;
        } else if (const int c = QString::compare(xa[i], xb[i], Qt::CaseInsensitive)) {
            return c < 0;
        }
    }
    return xa.size() < xb.size();
}

bool RedesignUpdater::isInstalledCopy() const
{
#ifdef _WIN32
    // The installer leaves its uninstaller next to vlc.exe
    // (one moved to the root of a drive: Setup installs in a folder only)
    return QFileInfo::exists(appDir() + QStringLiteral("/unins000.exe")) && !QDir(appDir()).isRoot();
#elif defined(__linux__)
    // An AppImage the user can replace: the file and its folder writable
    // (the new one is written next to it, then renamed over it)
    const QString image = runningAppImage();
    if (image.isEmpty())
        return false;
    const QFileInfo file(image);
    return file.isFile() && file.isWritable() && QFileInfo(file.absolutePath()).isWritable();
#elif defined(__APPLE__)
    // An application the user can replace, not one run from its disk image
    // (or another read-only volume): the bundle and its folder writable, the
    // helper in it
    const QString bundle = ownBundle();
    if (bundle.isEmpty() || bundle.startsWith(QLatin1String("/Volumes/")) || !QFileInfo::exists(updateScript()))
        return false;
    return QFileInfo(bundle).isWritable() && QFileInfo(QFileInfo(bundle).absolutePath()).isWritable();
#else
    return false;
#endif
}

bool RedesignUpdater::appFolderWritable() const
{
#ifdef _WIN32
    // Program Files (an install for everyone) is not: the installer then
    // asks for the rights. Checked once: the properties read it often.
    if (m_writable < 0) {
        m_writable = 0;
        if (QFileInfo::exists(appDir() + QStringLiteral("/vlc-redesign-update.exe"))
            && QDir().mkpath(appDir() + QStringLiteral("/.update"))) {
            QFile probe(appDir() + QStringLiteral("/.update/write-test"));
            if (probe.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                probe.close();
                probe.remove();
                m_writable = 1;
            }
        }
    }
    return m_writable == 1;
#else
    return false;
#endif
}

bool RedesignUpdater::smallUpdate() const
{
    // (one that failed is not tried again: the installer then)
    if (m_deltaFailed || m_latestVersion == m_failedVersion || m_steps.isEmpty())
        return false;
    // (taken in by the helper: for a release that has the list of its files;
    // else by this copy itself, which then writes its folder with rights
    // nobody was asked for)
    if (takenIn()) {
        if (m_filesUrl.isEmpty() || m_sumsUrl.isEmpty() || m_sigUrl.isEmpty())
            return false;
    } else if (!appFolderWritable()) {
        return false;
    }
#ifdef _WIN32
    else if (askedRights()) {
        return false;
    }
#endif
    // a long way that weighs more than the installer: the installer, for a
    // copy that can run it (a portable one has the small updates only)
    return !(m_installerSize > 0 && m_deltaSize > m_installerSize && !m_installerUrl.isEmpty()
             && !m_sumsUrl.isEmpty() && isInstalledCopy());
}

bool RedesignUpdater::readySkippable() const
{
    return m_state == Ready && !appliesOnExit() && !m_recovering;
}

bool RedesignUpdater::wholePackage() const
{
#ifdef _WIN32
    // A copy unpacked from the zip has no installer: with no way of small
    // updates (too many releases behind, or one of its files was changed)
    // the release page was all it had. The package itself, then: downloaded
    // and taken apart here, each file checked against the signed list of the
    // release. (An installed copy keeps Setup, the smaller download; one the
    // helper failed to update, or one started as administrator, the page.)
    return !smallUpdate() && !m_packageFailed && m_latestVersion != m_failedVersion && !isInstalledCopy()
           && !askedRights() && appFolderWritable() && m_packageSize > 0 && m_packageSize <= largestPackage
           && !m_packageUrl.isEmpty() && !m_filesUrl.isEmpty() && !m_sumsUrl.isEmpty() && !m_sigUrl.isEmpty();
#else
    return false;
#endif
}

bool RedesignUpdater::appliesOnExit() const
{
#ifdef _WIN32
    return !takenIn() && !askedRights();
#else
    return true;
#endif
}

bool RedesignUpdater::takenIn() const
{
#ifdef _WIN32
    if (m_takenIn < 0) {
        // As the helper takes one in (vlc-redesign-update.c): for the copy
        // Setup installed for everyone under Program Files, from a folder on
        // a disk of this PC with no link on the way. Never a copy that runs
        // with rights that were asked for: the helper would not open VLC
        // again with them.
        const QString work = QDir::toNativeSeparators(userWorkDir());
        m_takenIn = !askedRights() && !appFolderWritable() && installedForEveryone(appDir())
                    && vlc_redesign_under_program_files(qUtf16Printable(QDir::toNativeSeparators(appDir())))
                    && QFileInfo::exists(appDir() + QStringLiteral("/vlc-redesign-update.exe"))
                    && !work.isEmpty() && vlc_redesign_local_folder(qUtf16Printable(work)) ? 1 : 0;
#if !defined(NDEBUG) && defined(VLC_REDESIGN_UPDATE_TEST_SERVER)
        // for testing it on a copy the user can write, with the user's own
        // rights: only in a build made for it, never a release
        if (qEnvironmentVariable("VLC_REDESIGN_UPDATE_TAKEN_IN") == QLatin1String("1"))
            m_takenIn = 1;
#endif
    }
    return m_takenIn == 1;
#else
    return false;
#endif
}

QString RedesignUpdater::workDir() const
{
#ifdef _WIN32
    if (takenIn())
        return userWorkDir();
#endif
    return appDir() + QStringLiteral("/.update");
}

bool RedesignUpdater::canInstall() const
{
    return smallUpdate() || wholePackage()
           || (isInstalledCopy() && !m_inPlaceFailed && !m_installerUrl.isEmpty() && !m_sumsUrl.isEmpty());
}

qint64 RedesignUpdater::updateSize() const
{
    if (smallUpdate())
        return m_deltaSize;
    if (wholePackage())
        return m_packageSize;
    return canInstall() ? m_installerSize : 0;
}

bool RedesignUpdater::showBanner() const
{
    if (m_dismissed || m_aboutOpen)
        return false;
    switch (m_state) {
    case Available:
        return m_manual || m_latestVersion != m_intf->mainSettings->value(keySkipped).toString();
    case Downloading:
    case Preparing:
    case Ready:
        return true;
    case Checking:
    case UpToDate:
    case Failed:
        return m_manual;
    default:
        return false;
    }
}

void RedesignUpdater::setAboutOpen(bool open)
{
    if (open == m_aboutOpen)
        return;
    m_aboutOpen = open;
    // what a check made in About found was read there; a download goes on
    // in the banner
    if (!open && m_manual && m_state != Downloading && m_state != Preparing && m_state != Ready)
        m_dismissed = true;
    emit stateChanged();
}

void RedesignUpdater::setState(State state, const QString &error)
{
    // (the list of the version in place can't be had, withOldList: the
    // package is of no use in this session, the release page instead. A
    // download with no answer says nothing of the release: the flag is
    // taken down before it gets here, and Retry offers the package again.)
    if (state == Failed && m_oldListAsked)
        m_packageFailed = true;
    if (state != Downloading)
        m_oldListAsked = false;
    if (state == Failed && m_unasked) {
        // It started by itself: offered as before it started. What went wrong
        // is shown when the user starts it.
        msg_Dbg(m_intf, "update: started by itself and not finished (%s): offered as before", qtu(error));
        m_unasked = false;
        m_state = Available;
        m_error.clear();
    } else {
        if (state == Ready)
            m_unasked = false;
        m_state = state;
        m_error = error;
    }
    emit stateChanged();
}

void RedesignUpdater::setProgress(double progress)
{
    if (qFuzzyCompare(progress + 1, m_progress + 1))
        return;
    m_progress = progress;
    emit progressChanged();
}

void RedesignUpdater::check(bool manual)
{
    if (m_state == Checking || m_state == Downloading || m_state == Preparing || m_state == Ready
        || m_verifyingStaged)
        return;
    m_manual = manual;
    m_dismissed = false;
    // (not Ready any more: an update that was cut off is not what waits)
    m_recovering = false;
    if (!httpRequestSupported()) {
        if (heldStageStays(QString()))
            return;
        setState(Failed, qtr("This build cannot check for updates."));
        return;
    }
    setState(Checking);
    msg_Dbg(m_intf, "update check (%s): asking GitHub for its releases",
            manual ? "asked" : "daily");
    QString url = QString::fromLatin1(releasesApi);
#ifdef __linux__
    if (systemPackageFormat() != Format::Other)
        url = QString::fromLatin1(releasesApiFar);
#endif
#if !defined(NDEBUG) && defined(VLC_REDESIGN_UPDATE_TEST_SERVER)
    if (!testApi().isEmpty())
        url = testApi();
#endif
    HttpRequest releases = githubRequest(url, releasesMaxBytes, 20000);
    // (the list of a package install is megabytes, sent uncompressed: a slow
    // link takes minutes, a stalled one still ends at the 20 s without data)
    releases.deadlineMs = 5 * 60 * 1000;
    httpRequestAsync(this, releases,
                     [this](const HttpResponse &response) {
        // (a stage held back until this answer comes back as it is, unless
        // the answer names another version: onRelease)
        const auto held = qScopeGuard([this]() { heldStageStays(QString()); });
        // (an update staged before became Ready meanwhile: it stays so)
        if (m_state != Checking)
            return;
        if (!response.error.isEmpty() || response.status == 0) {
            // (why, for the log: "Check your connection" is all the window says)
            msg_Warn(m_intf, "update check: no answer from GitHub: %s", qtu(response.error));
            setState(Failed, qtr("Couldn't reach GitHub. Check your connection and try again."));
            return;
        }
        // GitHub answers a network that asked too often (60 an hour without
        // an account, shared by every device behind one address) with 403
        // and no requests left, or 429: when it can be asked again, not an
        // "unexpected answer"
        if (response.status == 429 || (response.status == 403
                && response.header("x-ratelimit-remaining").trimmed() == "0")) {
            bool ok = false;
            const qint64 reset = response.header("x-ratelimit-reset").trimmed().toLongLong(&ok);
            msg_Dbg(m_intf, "update check: GitHub's limit of requests reached (%d)", response.status);
            if (ok && reset > QDateTime::currentSecsSinceEpoch())
                setState(Failed, qtr("GitHub was asked too often from this network. Try again after %1.")
                                     .arg(QLocale().toString(QDateTime::fromSecsSinceEpoch(reset).time(),
                                                             QLocale::ShortFormat)));
            else
                setState(Failed, qtr("GitHub was asked too often from this network. Try again later."));
            return;
        }
        onRelease(response.status, response.body);
    });
}

void RedesignUpdater::onRelease(int status, const QByteArray &body)
{
    if (status == 404) {
        // no release published yet
        setState(UpToDate);
        return;
    }
    const QJsonDocument document = QJsonDocument::fromJson(body);
    QJsonObject release;
    QJsonArray releases;
    if (document.isArray()) {
        releases = document.array();
        // the list of releases: the newest published one that carries this
        // build's package (a draft, a pre-release or a release for the other
        // systems only is passed over)
        QString newest;
        for (const QJsonValue value : document.array()) {
            const QJsonObject candidate = value.toObject();
            if (candidate.value(QLatin1String("draft")).toBool()
                || candidate.value(QLatin1String("prerelease")).toBool() || !hasOwnPackage(candidate))
                continue;
            QString version = candidate.value(QLatin1String("tag_name")).toString();
            if (version.startsWith('v'))
                version = version.mid(1);
            if (!version.isEmpty() && (newest.isEmpty() || versionLess(newest, version))) {
                newest = version;
                release = candidate;
            }
        }
        if (status == 200 && release.isEmpty()) {
            // nothing of this system published yet
            msg_Dbg(m_intf, "update check: no release for this system among the newest");
            m_intf->mainSettings->setValue(keyLastCheck, QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
            m_stageDropped = false;
            setState(UpToDate);
            return;
        }
    } else {
        // one release (a local test server, or GitHub's answer of old)
        release = document.object();
        releases.append(release);
    }
    const QString tag = release.value(QLatin1String("tag_name")).toString();
    if (status != 200 || tag.isEmpty()) {
        setState(Failed, qtr("GitHub sent an unexpected answer (%1).").arg(status));
        return;
    }
    m_intf->mainSettings->setValue(keyLastCheck, QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
    m_stageDropped = false;

#ifdef __linux__
    // The single-release response must pass the same filter as the list.
    const Format format = systemPackageFormat();
    if (!document.isArray() && format != Format::Other
        && (release.value(QLatin1String("draft")).toBool()
            || release.value(QLatin1String("prerelease")).toBool() || !hasSystemPackage(release, format))) {
        msg_Dbg(m_intf, "update check: the release sent has no package for this copy");
        setState(UpToDate);
        return;
    }
#endif

    m_latestVersion = tag.startsWith('v') ? tag.mid(1) : tag;
    m_releaseTitle = release.value(QLatin1String("name")).toString();
    m_summary = summarise(release.value(QLatin1String("body")).toString());
    // (the update held back at the start is this version: offered as it is)
    if (heldStageStays(m_latestVersion))
        return;
#ifdef __linux__
    if (format != Format::Other)
        m_releaseUrl = QStringLiteral(VLC_REDESIGN_REPO_URL "/releases/tag/") + tag;
#endif
    m_installerUrl.clear();
    m_installerName.clear();
    m_installerSize = 0;
    m_sumsUrl.clear();
    m_sigUrl.clear();
    m_filesUrl.clear();
    m_filesName.clear();
    m_packageUrl.clear();
    m_packageName.clear();
    m_packageSize = 0;
#ifdef __APPLE__
    bool ownPackage = false;
    // (the zip of the application, taken before the disk image)
    QString archiveUrl, archiveName;
    qint64 archiveSize = 0;
#endif
    for (const QJsonValue asset : release.value(QLatin1String("assets")).toArray()) {
        const QJsonObject a = asset.toObject();
        const QString name = a.value(QLatin1String("name")).toString();
        const QString url = a.value(QLatin1String("browser_download_url")).toString();
        const qint64 size = a.value(QLatin1String("size")).toInteger();
        if (!trustedUrl(url))
            continue;
        if (name.compare(QLatin1String(sumsName), Qt::CaseInsensitive) == 0) {
            m_sumsUrl = url;
        } else if (name.compare(QLatin1String(sumsSignatureName), Qt::CaseInsensitive) == 0) {
            m_sigUrl = url;
        }
#ifdef _WIN32
        else if (name.compare(QStringLiteral("vlc-redesign-%1%2-files.txt")
                                  .arg(m_latestVersion, QLatin1String(deltaInfix)), Qt::CaseInsensitive) == 0) {
            m_filesUrl = url;
            m_filesName = name;
        }
        else if (name.compare(QStringLiteral("vlc-redesign-%1%2")
                                  .arg(m_latestVersion, QLatin1String(packageSuffix)), Qt::CaseInsensitive) == 0) {
            // (the package itself: wholePackage)
            m_packageUrl = url;
            m_packageName = name;
            m_packageSize = size;
        }
        else if (name.endsWith(QLatin1String(installerSuffix), Qt::CaseInsensitive)) {
            m_installerUrl = url;
            m_installerName = name;
            m_installerSize = size;
        }
#elif defined(__linux__)
        else if (format == Format::Other && name.endsWith(QLatin1String(installerSuffix), Qt::CaseInsensitive)) {
            m_installerUrl = url;
            m_installerName = name;
            m_installerSize = size;
        }
#elif defined(__APPLE__)
        else if (name.endsWith(QLatin1String(ownArchiveSuffix), Qt::CaseInsensitive)) {
            ownPackage = true;
            archiveUrl = url;
            archiveName = name;
            archiveSize = size;
        }
        else if (name.endsWith(QLatin1String(ownPackageSuffix), Qt::CaseInsensitive)) {
            ownPackage = true;
            m_installerUrl = url;
            m_installerName = name;
            m_installerSize = size;
        }
#endif
#if !defined(_WIN32) && !defined(__linux__) && !defined(__APPLE__)
        // (the files of Windows and Linux are never offered elsewhere)
        Q_UNUSED(size);
#endif
    }

#ifdef __APPLE__
    // a release made for the other systems only is not an update of this one
    if (!ownPackage) {
        setState(UpToDate);
        return;
    }
    if (!archiveUrl.isEmpty()) {
        m_installerUrl = archiveUrl;
        m_installerName = archiveName;
        m_installerSize = archiveSize;
    }
#endif
    msg_Dbg(m_intf, "update check: the newest release for this system is %s (this copy: %s)",
            qtu(m_latestVersion), qtu(currentVersion()));
    // the small updates that lead to it, if there is a way
    findSteps(releases);
    setState(versionLess(currentVersion(), m_latestVersion) ? Available : UpToDate);
    // A small update the automatic check found starts by itself (the switch
    // of Settings turns both off): downloaded and prepared in the
    // background, its progress in the banner, and the user is asked only to
    // restart. Not the installer (a hundred MB), nor a way of small updates
    // that weighs more than it, nor a version the user skipped.
    bool byItself = m_state == Available && !m_manual && smallUpdate()
                    && (m_installerSize <= 0 || m_deltaSize <= m_installerSize)
                    && m_latestVersion != m_intf->mainSettings->value(keySkipped).toString();
#ifdef _WIN32
    // (a copy in Program Files: when "Restart now" is a question the user
    // answers alone. An account that needs an administrator's name and
    // password for it is asked before anything is downloaded.)
    if (takenIn() && !vlc_redesign_rights_one_click())
        byItself = false;
#endif
    if (byItself) {
        m_unasked = true;
        startInstall();
    }
}

// The small updates from this version to the newest (m_latestVersion). Every
// release names, in its files, the versions it has a small update from
// (…-delta-from-<version>.vrdelta): from 0.7.0 on the release before it
// only, up to 0.6.9 every release since the last full one. The lightest way
// through them is taken; none leaves m_steps empty (the installer then).
void RedesignUpdater::findSteps(const QJsonArray &releases)
{
    m_steps.clear();
    m_deltaSize = 0;
#ifdef _WIN32
    const QString current = currentVersion();
    if (!versionLess(current, m_latestVersion))
        return;
    QList<UpdateStep> edges;
    for (const QJsonValue value : releases) {
        const QJsonObject release = value.toObject();
        if (release.value(QLatin1String("draft")).toBool() || release.value(QLatin1String("prerelease")).toBool())
            continue;
        QString version = release.value(QLatin1String("tag_name")).toString();
        if (version.startsWith('v'))
            version = version.mid(1);
        // (the releases after this version, up to the newest of this system)
        if (version.isEmpty() || !versionLess(current, version) || versionLess(m_latestVersion, version))
            continue;
        // (the x64 name has no platform: "-winarm64-delta-from-" never
        // starts with it)
        const QString prefix = QStringLiteral("vlc-redesign-%1%2-delta-from-")
                                   .arg(version, QLatin1String(deltaInfix));
        const QLatin1String suffix(".vrdelta");
        QString sums, signature;
        QList<UpdateStep> found;
        for (const QJsonValue asset : release.value(QLatin1String("assets")).toArray()) {
            const QJsonObject a = asset.toObject();
            const QString name = a.value(QLatin1String("name")).toString();
            const QString url = a.value(QLatin1String("browser_download_url")).toString();
            if (!trustedUrl(url))
                continue;
            if (name.compare(QLatin1String(sumsName), Qt::CaseInsensitive) == 0) {
                sums = url;
            } else if (name.compare(QLatin1String(sumsSignatureName), Qt::CaseInsensitive) == 0) {
                signature = url;
            } else if (name.startsWith(prefix, Qt::CaseInsensitive) && name.endsWith(suffix, Qt::CaseInsensitive)) {
                UpdateStep step;
                step.from = name.mid(prefix.size(), name.size() - prefix.size() - suffix.size());
                step.version = version;
                step.url = url;
                step.name = name;
                step.size = a.value(QLatin1String("size")).toInteger();
                // from this version or a later one, older than its release
                // (its size is read from the release's page, before any
                // checksum: one too large to be a small update is not
                // downloaded into the memory)
                if (!step.from.isEmpty() && step.size > 0 && step.size <= largestDelta
                    && !versionLess(step.from, current)
                    && versionLess(step.from, version))
                    found.append(step);
            }
        }
        // (nothing is used without the release's checksums)
        if (sums.isEmpty())
            continue;
        for (UpdateStep &step : found) {
            step.sumsUrl = sums;
            step.sigUrl = signature;
            edges.append(step);
        }
    }
    // The versions in their order, each reached by its lightest small
    // update from a version reached before it
    std::stable_sort(edges.begin(), edges.end(), [](const UpdateStep &a, const UpdateStep &b) {
        return versionLess(a.version, b.version);
    });
    struct Way { qint64 size; int edge; };
    QMap<QString, Way> reached;
    reached.insert(current, { 0, -1 });
    for (int i = 0; i < edges.size(); ++i) {
        const auto from = reached.constFind(edges[i].from);
        if (from == reached.constEnd())
            continue;
        const qint64 size = from->size + edges[i].size;
        const auto to = reached.constFind(edges[i].version);
        if (to == reached.constEnd() || size < to->size)
            reached.insert(edges[i].version, { size, i });
    }
    const auto end = reached.constFind(m_latestVersion);
    if (end == reached.constEnd() || end->edge < 0)
        return;
    const qint64 total = end->size;
    QList<UpdateStep> steps;
    for (QString version = m_latestVersion; version != current && steps.size() <= maxUpdateSteps; ) {
        const UpdateStep &step = edges[reached.value(version).edge];
        steps.prepend(step);
        version = step.from;
    }
    if (steps.size() > maxUpdateSteps)
        return;
    m_steps = steps;
    m_deltaSize = total;
    msg_Dbg(m_intf, "update check: %d small update(s) lead to %s (%lld KB)", int(m_steps.size()),
            qtu(m_latestVersion), static_cast<long long>(total / 1024));
#else
    // (small updates are Windows': Linux and macOS replace their package)
    Q_UNUSED(releases);
#endif
}

void RedesignUpdater::openReleasePage()
{
    // Always a page the project names, not a URL from the release data
    QString page = QString::fromLatin1(latestReleasePage);
#ifdef __linux__
    // A copy from the .deb, the .rpm or the Flatpak: the page of the release
    // found for it, as a newer release may have no package for this copy.
    // Its tag is from GitHub's answer and was held to digits and dots where
    // the release was chosen (RedesignLinuxPackage); looked at once more
    // here, where it becomes an address
    static const QString tagPage = QStringLiteral(VLC_REDESIGN_REPO_URL "/releases/tag/");
    static const QRegularExpression plainTag(
        QRegularExpression::anchoredPattern(QStringLiteral("v?[0-9]+(\\.[0-9]+){2}")));
    if (systemPackageFormat() != Format::Other && m_state == Available && m_releaseUrl.startsWith(tagPage)
        && plainTag.match(m_releaseUrl.mid(tagPage.size())).hasMatch())
        page = m_releaseUrl;
#endif
    QDesktopServices::openUrl(QUrl(page));
}

void RedesignUpdater::skipThisVersion()
{
    // (nor while Windows asks for the rights, or once the helper has them;
    // nor an update that was cut off and waits to be undone: VLC may be half
    // old, half new, and nothing of it is given up)
    if (m_askingRights || m_helperStarted || (m_state == Ready && m_recovering))
        return;
    m_intf->mainSettings->setValue(keySkipped, m_latestVersion);
    // An update that waits for "Restart now" (a copy in Program Files, where
    // closing VLC applies nothing): given up, its stage goes, and the
    // releases are looked at as before
    if (m_state == Ready && takenIn()) {
        dropStage(workDir());
        m_error.clear();
        m_state = Idle;
    }
    m_dismissed = true;
    emit stateChanged();
}

void RedesignUpdater::dismiss()
{
    // (nor between two small updates, while one is written)
    if (m_state == Preparing || m_staging)
        return;
    if (m_state == Downloading) {
        // the download stops (its answer is dropped): the update stays
        // available
        ++m_attempt;
        if (m_cancel)
            m_cancel();
        m_cancel = {};
        setProgress(0);
        m_unasked = false;
        m_oldListAsked = false;
        m_state = Available;
    }
    m_dismissed = true;
    emit stateChanged();
}

void RedesignUpdater::install()
{
    if (!canInstall()) {
        openReleasePage();
        return;
    }
    // the user started it: its progress, and a failure, are shown even
    // after an automatic check or a dismissed banner
    m_manual = true;
    m_dismissed = false;
    m_unasked = false;
    startInstall();
}

void RedesignUpdater::startInstall()
{
    ++m_attempt;
    m_oldListAsked = false;
    setProgress(0);
#if defined(_WIN32) || defined(__APPLE__)
    // Other windows of this program are open (New Window): its files cannot
    // be replaced under them. Said now: the update would close this window,
    // find the others and change nothing. (An AppImage is one file, replaced
    // whole: the copies that run keep the old one.)
    if (m_intf->p_mi && m_intf->p_mi->otherWindowsOpen()) {
        msg_Dbg(m_intf, "update: other windows of the program are open, nothing started");
        setState(Failed, qtr("Close the other VLC windows first, then update."));
        return;
    }
#endif
    setState(Downloading);
    // Nothing is used unless it matches the checksum published with it
    if (smallUpdate()) {
        // the small updates in their order, each with the checksums of its
        // own release
        m_removed = std::make_shared<QMap<QString, QString>>();
        const auto steps = [this]() {
            const UpdateStep first = m_steps.first();
            withChecksum(first.name, first.version, first.sumsUrl, first.sigUrl,
                         [this](const QString &sha) { downloadStep(0, 0, sha); });
        };
        m_proof.reset();
        if (takenIn())
            withProof(steps);
        else
            steps();
    } else if (wholePackage()) {
        // the signed list of the release's files, the list of the version in
        // place (what the new one no longer has goes with the update), then
        // the package
        m_removed = std::make_shared<QMap<QString, QString>>();
        m_proof.reset();
        withProof([this]() {
            withOldList([this](const QByteArray &oldList) {
                withChecksum(m_packageName, m_latestVersion, m_sumsUrl, m_sigUrl,
                             [this, oldList](const QString &sha) { downloadPackage(sha, oldList); });
            });
        });
    } else {
        withChecksum(m_installerName, m_latestVersion, m_sumsUrl, m_sigUrl,
                     [this](const QString &sha) { downloadInstaller(sha); });
    }
}

// The SHA-256 of a file of the release of `version`, from that release's
// SHA256SUMS.txt (sumsUrl) once its signature (sigUrl) is checked
void RedesignUpdater::withChecksum(const QString &assetName, const QString &version, const QString &sumsUrl,
                                   const QString &sigUrl, std::function<void(const QString &)> next)
{
    const quint64 attempt = m_attempt;
    const bool signedRelease = signatureRequired(version);
    const QString unsignedError = qtr("This update isn't signed by VLC Redesign, so it wasn't used. "
                                      "Download it from the release page instead.");
    if (signedRelease) {
        if (sigUrl.isEmpty()) {
            msg_Warn(m_intf, "update to %s: the release has no %s", qtu(version), sumsSignatureName);
            setState(Failed, unsignedError);
            return;
        }
        // The signed checksums name the files of one version: never those
        // of another (signed) release published under this one's tag
        if (!assetName.startsWith(QStringLiteral("vlc-redesign-%1-").arg(version), Qt::CaseInsensitive)) {
            msg_Warn(m_intf, "update to %s: %s is not a file of that version", qtu(version), qtu(assetName));
            setState(Failed, unsignedError);
            return;
        }
    }
    m_cancel = httpRequestAsync(this, githubRequest(sumsUrl, 64 * 1024, 30000),
                                [this, attempt, assetName, version, sigUrl, next, signedRelease,
                                 unsignedError](const HttpResponse &response) {
        if (attempt != m_attempt)
            return; // cancelled
        if (!response.error.isEmpty() || response.status != 200) {
            msg_Warn(m_intf, "update to %s: its checksums not downloaded: %s", qtu(version),
                     failureOf(response).constData());
            if (noAnswer(response)) {
                m_oldListAsked = false; // (setState)
                setState(Failed, qtr("The download failed. Check your connection and try again."));
                return;
            }
            setState(Failed, qtr("The update's checksum is missing; download it from the release page instead."));
            return;
        }
        if (!signedRelease) {
            useChecksums(response.body, assetName, next);
            return;
        }
        // Nothing of the checksums is used before their signature is checked
        const QByteArray sums = response.body;
        m_cancel = httpRequestAsync(this, githubRequest(sigUrl, 4096, 30000),
                                    [this, attempt, assetName, version, next, sums,
                                     unsignedError](const HttpResponse &signature) {
            if (attempt != m_attempt)
                return; // cancelled
            if (noAnswer(signature)) {
                msg_Warn(m_intf, "update to %s: the signature of its checksums not downloaded: %s", qtu(version),
                         failureOf(signature).constData());
                m_oldListAsked = false; // (setState)
                setState(Failed, qtr("The download failed. Check your connection and try again."));
                return;
            }
            if (signature.status != 200 || !goodSignature(sums, signature.body)) {
                msg_Warn(m_intf, "update to %s: %s doesn't carry a good signature (HTTP %d, %d bytes)",
                         qtu(version), sumsName, signature.status, int(signature.body.size()));
                setState(Failed, unsignedError);
                return;
            }
            msg_Dbg(m_intf, "update to %s: %s signed by the release key", qtu(version), sumsName);
            m_checkedSums = sums;
            m_checkedSignature = signature.body;
            useChecksums(sums, assetName, next);
        });
    });
}

// What the helper needs to take a stage in with an administrator's rights:
// the signed checksums of the release and the list of its files, which they
// name. Checked here first; the helper checks them again, by itself.
void RedesignUpdater::withProof(std::function<void()> next)
{
    const quint64 attempt = m_attempt;
    m_checkedSums.clear();
    m_checkedSignature.clear();
    withChecksum(m_filesName, m_latestVersion, m_sumsUrl, m_sigUrl, [this, attempt, next](const QString &sha) {
        const QByteArray sums = m_checkedSums, signature = m_checkedSignature;
        m_checkedSums.clear();
        m_checkedSignature.clear();
        // (only a release whose checksums are signed: the helper takes nothing else)
        if (sums.isEmpty() || signature.isEmpty()) {
            setState(Failed, qtr("The update doesn't match its checksum, so it wasn't used."));
            return;
        }
        m_cancel = httpRequestAsync(this, githubRequest(m_filesUrl, 4 * 1024 * 1024, downloadStepMs),
                                    [this, attempt, next, sha, sums, signature](const HttpResponse &response) {
            if (attempt != m_attempt)
                return; // cancelled
            m_cancel = {};
            if (!response.error.isEmpty() || response.status != 200) {
                msg_Warn(m_intf, "update to %s: the list of its files not downloaded: %s", qtu(m_latestVersion),
                         failureOf(response).constData());
                setState(Failed, qtr("The download failed. Check your connection and try again."));
                return;
            }
            if (sha256Hex(response.body) != sha) {
                setState(Failed, qtr("The update doesn't match its checksum, so it wasn't used."));
                return;
            }
            m_proof = std::make_shared<QList<QByteArray>>(QList<QByteArray> { sums, signature, response.body });
            next();
        });
    });
}

void RedesignUpdater::useChecksums(const QByteArray &sums, const QString &assetName,
                                   const std::function<void(const QString &)> &next)
{
    QString expected;
    for (const QString &line : QString::fromUtf8(sums).split('\n')) {
        QStringList parts = line.trimmed().split(QRegularExpression(QStringLiteral("\\s+")));
        // "<hash>  <name>", or "<hash> *<name>" in binary mode
        if (parts.size() == 2 && parts[1].remove('*') == assetName)
            expected = parts[0].toLower();
    }
    if (expected.size() != 64) {
        setState(Failed, qtr("The update's checksum is missing; download it from the release page instead."));
        return;
    }
    next(expected);
}

// The progress of a download, from its worker thread, at most once a percent.
// Posted to the application and the updater checked there: the worker can't
// tell whether it is still alive.
static std::function<void(qint64, qint64)> progressTo(RedesignUpdater *updater, qint64 announced,
                                                      std::function<void(double)> set)
{
    QPointer<RedesignUpdater> target(updater);
    auto last = std::make_shared<int>(-1);
    return [target, announced, set, last](qint64 received, qint64 total) {
        if (total <= 0)
            total = announced;
        if (total <= 0)
            return;
        const int percent = static_cast<int>(std::min<qint64>(100, received * 100 / total));
        if (percent == *last)
            return;
        *last = percent;
        QMetaObject::invokeMethod(qApp, [target, set, percent]() {
            if (target)
                set(percent / 100.0);
        }, Qt::QueuedConnection);
    };
}

// One small update of the way (m_steps[index]; `before`: the bytes of the
// ones before it, for the progress): downloaded, checked against its
// checksum and written next to the files in place, then the next one, or
// the update is ready
void RedesignUpdater::downloadStep(int index, qint64 before, const QString &expectedSha256)
{
    const quint64 attempt = m_attempt;
    const UpdateStep step = m_steps.value(index);
    const qint64 total = std::max<qint64>(m_deltaSize, 1);
    HttpRequest request = githubRequest(step.url, std::max<qint64>(step.size, 1) + 4 * 1024 * 1024,
                                        downloadStepMs);
    request.deadlineMs = downloadDeadlineMs;
    request.progress = progressTo(this, step.size, [this, attempt, before, total, size = step.size](double p) {
        if (attempt == m_attempt)
            setProgress(std::min(1.0, (before + p * size) / total));
    });
    m_cancel = httpRequestAsync(this, std::move(request),
                                [this, attempt, index, before, step, expectedSha256](const HttpResponse &response) {
        if (attempt != m_attempt)
            return; // cancelled
        m_cancel = {};
        if (!response.error.isEmpty() || response.status != 200) {
            msg_Warn(m_intf, "update: file %d of %d not downloaded: %s", int(index) + 1, int(m_steps.size()),
                     failureOf(response).constData());
            setState(Failed, qtr("The download failed. Check your connection and try again."));
            return;
        }
        const bool first = index == 0;
        const bool last = index + 1 >= m_steps.size();
        // (the last one: "Preparing"; one before it is written while the
        // download goes on being shown, and can't be stopped meanwhile)
        if (last)
            setState(Preparing);
        else
            m_staging = true;
        // Checked and written on a worker thread: the interface stays
        // responsive; waited for at the exit, a few seconds at most
        // (runInBackground: a staging cut there leaves no ready.txt). Its
        // answer is dropped if the updater is gone.
        auto error = std::make_shared<QString>();
        const QByteArray delta = response.body;
        const QString dir = appDir();
        const QString work = workDir();
        const QList<QByteArray> proof = m_proof ? *m_proof : QList<QByteArray>();
        const QString version = m_latestVersion;
        const std::shared_ptr<QMap<QString, QString>> removed = m_removed;
        runInBackground(this, [error, delta, expectedSha256, dir, work, proof, version, step, first, last, removed]() {
            QThread::currentThread()->setPriority(QThread::LowPriority);
            if (sha256Hex(delta) != expectedSha256) {
                *error = qtr("The update doesn't match its checksum, so it wasn't used.");
                return;
            }
            if (first)
                *error = stageBegin(work);
            if (error->isEmpty())
                *error = stageStep(delta, dir, work, step.from, step.version, *removed);
            // (its programs' publisher checked there, before ready.txt)
            if (error->isEmpty() && last)
                *error = stageFinish(dir, work, version, *removed, proof);
        }, [this, error, index, before, step, last]() {
            m_staging = false;
            if (!error->isEmpty()) {
                // the installer next time ("Update now" again), not the same
                // small updates
                m_deltaFailed = true;
                setState(Failed, *error);
                return;
            }
            if (last) {
                setState(Ready);
                return;
            }
            const UpdateStep next = m_steps.value(index + 1);
            const qint64 done = before + step.size;
            withChecksum(next.name, next.version, next.sumsUrl, next.sigUrl,
                         [this, index, done](const QString &sha) { downloadStep(index + 1, done, sha); });
        });
    });
}

QString RedesignUpdater::stageBegin(const QString &work)
{
    const QString staged = work + QStringLiteral("/staged");
    QFile::remove(work + QStringLiteral("/ready.txt"));
    removeTree(staged);
    if (!QDir().mkpath(staged))
        return qtr("The update can't be written in %1.").arg(QDir::toNativeSeparators(work));
    return {};
}

QString RedesignUpdater::stageStep(const QByteArray &delta, const QString &dir, const QString &work,
                                   const QString &from, const QString &to, QMap<QString, QString> &removed)
{
    if (delta.size() < 12 || !delta.startsWith("VRDELTA1"))
        return qtr("The update isn't in a format this version knows.");
    const quint32 headerSize = qFromLittleEndian<quint32>(delta.constData() + 8);
    if (12 + qint64(headerSize) > delta.size())
        return qtr("The update is damaged.");
    const QJsonObject header = QJsonDocument::fromJson(delta.mid(12, headerSize)).object();
    if (header.value(QLatin1String("format")).toInt() != 1
        || header.value(QLatin1String("to")).toString() != to
        || header.value(QLatin1String("from")).toString() != from)
        return qtr("The update isn't for this version.");
    const char *blobs = delta.constData() + 12 + headerSize;
    const qsizetype available = delta.size() - 12 - headerSize;

    const QString staged = work + QStringLiteral("/staged");
    if (!QFileInfo(staged).isDir())
        return qtr("The update can't be written in %1.").arg(QDir::toNativeSeparators(dir));

    const QString changed = qtr("A file of VLC Redesign was changed since it was installed, so the small "
                                "update can't be used: update with the installer instead.");
    for (const QJsonValue value : header.value(QLatin1String("files")).toArray()) {
        const QJsonObject file = value.toObject();
        const QString path = file.value(QLatin1String("path")).toString();
        const qint64 size = file.value(QLatin1String("size")).toInteger(-1);
        const qint64 offset = file.value(QLatin1String("offset")).toInteger(-1);
        if (!safeRelativePath(path) || size < 0 || size > largestFile)
            return qtr("The update is damaged.");
        const QString target = staged + QLatin1Char('/') + path;
        // The Live TV add-on left out in Setup: the update has nothing to
        // change there, and doesn't bring it back
        if (path.compare(QLatin1String("plugins/misc/libiptv_plugin.dll"), Qt::CaseInsensitive) == 0
            && !QFileInfo::exists(target) && !QFileInfo::exists(dir + QLatin1Char('/') + path))
            continue;
        QByteArray data;
        // (the checksum of data, when its decoder already took it; whether the
        // decoder behind the first one was asked)
        QString digest;
        bool fellBack = false;
        if (file.value(QLatin1String("kind")).toString() == QLatin1String("patch")) {
            // (the file of the version this step starts from: the one a
            // step before it wrote, else the one in place)
            QFile oldFile(QFileInfo::exists(target) ? target : dir + QLatin1Char('/') + path);
            if (!oldFile.open(QIODevice::ReadOnly))
                return changed;
            const QByteArray old = oldFile.readAll();
            oldFile.close();
            if (sha256Hex(old) != file.value(QLatin1String("old_sha256")).toString())
                return changed;
            const QJsonArray parts = file.value(QLatin1String("parts")).toArray();
            if (parts.size() != 3)
                return qtr("The update is damaged.");
            const qint64 c = parts[0].toInteger(), d = parts[1].toInteger(), e = parts[2].toInteger();
            // (where the second and the third part start: numbers of the
            // update's own, added with care)
            qint64 second = 0, third = 0;
            if (c < 4 || d < 4 || e < 4 || qAddOverflow(offset, c, &second) || qAddOverflow(second, d, &third))
                return qtr("The update is damaged.");
            const QByteArray control = block(blobs, available, offset, c);
            const QByteArray diff = block(blobs, available, second, d);
            const QByteArray extra = block(blobs, available, third, e);
            // (the Rust decoder first in a build that has it, and the C++
            // one, the only one up to 0.9.15, behind it: a decoder cannot be
            // mended by an update it fails to apply)
            if (!RedesignDelta::patched(old, control, diff, extra, size, file.value(QLatin1String("sha256")).toString(),
                                        data, digest, fellBack)) {
                if (fellBack)
                    qWarning("update: %s: no decoder makes a whole file of its patch", qUtf8Printable(path));
                return qtr("The update is damaged.");
            }
        } else {
            data = block(blobs, available, offset, file.value(QLatin1String("length")).toInteger());
        }
        if (digest.isEmpty())
            digest = sha256Hex(data);
        const bool named = data.size() == size && digest == file.value(QLatin1String("sha256")).toString();
        // (said once the outcome is known: a fault of the first decoder when
        // the second made the file, of the update when neither did)
        if (fellBack)
            qWarning("update: %s: the first decoder did not make the file the update names; the second %s",
                     qUtf8Printable(path), named ? "did" : "did not either");
        if (!named)
            return qtr("The update is damaged: a file doesn't match its checksum.");
        QDir().mkpath(QFileInfo(target).absolutePath());
        // (on the disk before ready.txt names the update complete)
        if (!writeDurably(target, data))
            return qtr("The update can't be written in %1.").arg(QDir::toNativeSeparators(dir));
        // (a file a step before this one took away is back)
        removed.remove(path.toLower());
    }

    for (const QJsonValue value : header.value(QLatin1String("removed")).toArray()) {
        const QString path = value.toString();
        if (!safeRelativePath(path))
            continue;
        removed.insert(path.toLower(), path);
        // (a file a step before this one wrote is not of the newest version)
        QFile::remove(staged + QLatin1Char('/') + path);
    }
    return {};
}

QString RedesignUpdater::stageFinish(const QString &dir, const QString &work, const QString &version,
                                     const QMap<QString, QString> &removed, const QList<QByteArray> &proof)
{
    const QString staged = work + QStringLiteral("/staged");
    // (lines of '\n': the helper reads it as text, CRLF or not)
    if (!writeDurably(work + QStringLiteral("/removed.txt"), QStringList(removed.values()).join('\n').toUtf8()))
        return qtr("The update can't be written in %1.").arg(QDir::toNativeSeparators(dir));
    // Its programs from the publisher of this copy, before the update is
    // complete: VLC closed (or stopped) while they are checked leaves no
    // ready.txt, so no update put in place unchecked
    const QString publisher = stagedPublisherMismatch(staged);
    if (!publisher.isEmpty()) {
        removeTree(staged);
        return publisher;
    }
    // The list of the stage, each file with its size ("size<tab>path"): the
    // helper puts nothing in place unless every one of them is there as it
    // was written, and no other (an antivirus that took one away later left
    // the update half applied)
    QStringList manifest;
    QDirIterator it(staged, QDir::Files | QDir::Hidden | QDir::NoSymLinks, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QFileInfo file(it.next());
        manifest << QStringLiteral("%1\t%2").arg(file.size())
                        .arg(QDir::toNativeSeparators(QDir(staged).relativeFilePath(file.filePath())));
    }
    if (!writeDurably(work + QStringLiteral("/manifest.txt"), manifest.join('\n').toUtf8()))
        return qtr("The update can't be written in %1.").arg(QDir::toNativeSeparators(dir));
    // The helper that puts it in place: a copy of it, or, for a stage it
    // takes in from the application's own folder, what the release key signs
    if (proof.isEmpty() ? !prepareHelper(dir)
                        : proof.size() != 3 || !writeDurably(work + QStringLiteral("/SHA256SUMS.txt"), proof[0])
                              || !writeDurably(work + QStringLiteral("/SHA256SUMS.txt.sig"), proof[1])
                              || !writeDurably(work + QStringLiteral("/files.txt"), proof[2]))
        return qtr("The update can't be written in %1.").arg(QDir::toNativeSeparators(dir));
    // last: the update is complete. Every file above is on the disk by now
    // (each synced before its rename), so a power cut leaves either no
    // ready.txt or a whole update
    if (version.isEmpty() || !writeDurably(work + QStringLiteral("/ready.txt"), version.toUtf8()))
        return qtr("The update can't be written in %1.").arg(QDir::toNativeSeparators(dir));
    return {};
}

// The list of the files of the version in place, from its own release: the
// new release's addresses with the version changed, its checksums signed as
// the new one's are. Without it nothing says which files of the folder were
// the program's, so nothing could be removed: the package is not used then.
void RedesignUpdater::withOldList(std::function<void(const QByteArray &)> next)
{
    const quint64 attempt = m_attempt;
    const QString current = currentVersion();
    const auto ofCurrent = [this, &current](QString address) { return address.replace(m_latestVersion, current); };
    const QString name = ofCurrent(m_filesName), filesUrl = ofCurrent(m_filesUrl);
    const QString sumsUrl = ofCurrent(m_sumsUrl), sigUrl = ofCurrent(m_sigUrl);
    const QString unknown = qtr("The update's checksum is missing; download it from the release page instead.");
    if (current.isEmpty() || !trustedUrl(filesUrl) || !trustedUrl(sumsUrl) || !trustedUrl(sigUrl)) {
        m_packageFailed = true;
        setState(Failed, unknown);
        return;
    }
    m_checkedSums.clear();
    m_checkedSignature.clear();
    // (a release with no such list, one that is gone, a list that is not
    // the one its release signed: Failed, in withChecksum or below, and
    // setState notes that the package is of no use)
    m_oldListAsked = true;
    withChecksum(name, current, sumsUrl, sigUrl,
                 [this, attempt, next, filesUrl, current, unknown](const QString &sha) {
        // (a list its release did not sign names nothing)
        const bool signedList = !m_checkedSums.isEmpty() && !m_checkedSignature.isEmpty();
        m_checkedSums.clear();
        m_checkedSignature.clear();
        if (!signedList) {
            m_packageFailed = true;
            setState(Failed, unknown);
            return;
        }
        m_cancel = httpRequestAsync(this, githubRequest(filesUrl, 4 * 1024 * 1024, downloadStepMs),
                                    [this, attempt, next, sha, current, unknown](const HttpResponse &response) {
            if (attempt != m_attempt)
                return; // cancelled
            m_cancel = {};
            if (!response.error.isEmpty() || response.status != 200) {
                msg_Warn(m_intf, "update: the list of the files of %s not downloaded: %s", qtu(current),
                         failureOf(response).constData());
                // (an answer that the list is not there: the release page, as setState notes)
                if (!noAnswer(response)) {
                    setState(Failed, unknown);
                    return;
                }
                m_oldListAsked = false;
                setState(Failed, qtr("The download failed. Check your connection and try again."));
                return;
            }
            if (sha256Hex(response.body) != sha) {
                setState(Failed, qtr("The update doesn't match its checksum, so it wasn't used."));
                return;
            }
            m_oldListAsked = false;
            next(response.body);
        });
    });
}

// The package of the release, whole: checked against its checksum, then the
// files this copy does not have yet are staged from it as a small update's
// are (stagePackage), and the helper puts them in place the same way
void RedesignUpdater::downloadPackage(const QString &expectedSha256, const QByteArray &oldList)
{
    const quint64 attempt = m_attempt;
    HttpRequest request = githubRequest(m_packageUrl, m_packageSize + 4 * 1024 * 1024, downloadStepMs);
    request.deadlineMs = downloadDeadlineMs;
    request.progress = progressTo(this, m_packageSize, [this, attempt](double p) {
        if (attempt == m_attempt)
            setProgress(p);
    });
    m_cancel = httpRequestAsync(this, std::move(request),
                                [this, attempt, expectedSha256, oldList](const HttpResponse &response) {
        if (attempt != m_attempt)
            return; // cancelled
        m_cancel = {};
        if (!response.error.isEmpty() || response.status != 200) {
            msg_Warn(m_intf, "update: the package of %s not downloaded: %s", qtu(m_latestVersion),
                     failureOf(response).constData());
            setState(Failed, qtr("The download failed. Check your connection and try again."));
            return;
        }
        setState(Preparing);
        // (on a worker, as a small update is: downloadStep)
        auto error = std::make_shared<QString>();
        const QByteArray package = response.body;
        const QByteArray list = m_proof ? m_proof->value(2) : QByteArray();
        const QString dir = appDir();
        const QString work = workDir();
        const QString version = m_latestVersion;
        const std::shared_ptr<QMap<QString, QString>> removed = m_removed;
        runInBackground(this, [error, package, expectedSha256, list, oldList, dir, work, version, removed]() {
            QThread::currentThread()->setPriority(QThread::LowPriority);
            if (sha256Hex(package) != expectedSha256) {
                *error = qtr("The update doesn't match its checksum, so it wasn't used.");
                return;
            }
            *error = stageBegin(work);
            if (error->isEmpty())
                *error = stagePackage(package, dir, work, list, oldList, *removed);
            if (error->isEmpty())
                *error = stageFinish(dir, work, version, *removed, {});
            // (hundreds of megabytes, maybe on the disk that just ran full)
            if (!error->isEmpty())
                removeTree(work + QStringLiteral("/staged"));
        }, [this, error]() {
            if (!error->isEmpty()) {
                // (the release page next time, not the same package)
                m_packageFailed = true;
                setState(Failed, *error);
                return;
            }
            setState(Ready);
        });
    });
}

// One line of a list of a release's files ("<sha256> <size> <path>")
static bool listedFile(const QByteArray &row, QString &sha256, qint64 &size, QString &path)
{
    const QString line = QString::fromUtf8(row);
    const qsizetype first = line.indexOf(QLatin1Char(' '));
    const qsizetype second = line.indexOf(QLatin1Char(' '), first + 1);
    if (first != 64 || second < 0)
        return false;
    bool number = false;
    sha256 = line.left(first);
    size = line.mid(first + 1, second - first - 1).toLongLong(&number);
    path = line.mid(second + 1);
    // (as the release tool writes them: "/" between the names, a line ends
    // at its "\n". A "\r" left at the end of a path would make every file
    // of an old list one the new list does not have.)
    for (const QChar c : std::as_const(path))
        if (c.unicode() < 0x20 || c == QLatin1Char('\\'))
            return false;
    return number && size >= 0 && size <= largestFile && safeRelativePath(path);
}

QString RedesignUpdater::stagePackage(const QByteArray &package, const QString &dir, const QString &work,
                                      const QByteArray &list, const QByteArray &oldList,
                                      QMap<QString, QString> &removed)
{
    using SubtitleProviders::ZipDirectoryEntry;
    const QString staged = work + QStringLiteral("/staged");
    const QString damaged = qtr("The update is damaged.");
    // Both lists whole, before anything is written: a line that can't be
    // read would stop the update half staged, leave a file of the old
    // version behind, or name one that is not to go
    struct Listed
    {
        QString sha256, path;
        qint64 size = 0;
    };
    const auto read = [](const QByteArray &rows, QList<Listed> &into) {
        for (const QByteArray &row : rows.split('\n')) {
            Listed file;
            if (row.trimmed().isEmpty())
                continue;
            if (!listedFile(row, file.sha256, file.size, file.path))
                return false;
            into.append(file);
        }
        return true;
    };
    QList<Listed> files, before;
    if (!read(list, files) || !read(oldList, before) || files.isEmpty())
        return damaged;
    // The files of the archive by their names in the package ("<its
    // folder>/<path>"; Windows has one file for Foo and foo). All of them:
    // a directory that ends at the limit is not read as a package. (The
    // archive holds a few files the list does not, and may name its folders:
    // room for them.)
    const int room = 2 * maxPackageFiles;
    const QList<ZipDirectoryEntry> entries = SubtitleProviders::zipDirectory(package, room);
    if (entries.isEmpty() || entries.size() >= room)
        return damaged;
    QHash<QString, ZipDirectoryEntry> packed;
    for (const ZipDirectoryEntry &entry : entries) {
        const QString name = QString::fromUtf8(package.mid(entry.nameOffset, entry.nameLength));
        const qsizetype slash = name.indexOf(QLatin1Char('/'));
        if (slash > 0)
            packed.insert(name.mid(slash + 1).toLower(), entry);
    }
    // The signed list says what the version is made of, the archive only
    // carries it: a file of the archive the list doesn't name is not looked
    // at, and each one taken out is checked against the list
    QSet<QString> listed;
    for (const Listed &file : std::as_const(files)) {
        const QString &sha256 = file.sha256, &path = file.path;
        const qint64 size = file.size;
        listed.insert(path.toLower());
        const QString installed = dir + QLatin1Char('/') + path;
        // (the Live TV add-on left out: not brought back, as in stageStep)
        if (path.compare(QLatin1String("plugins/misc/libiptv_plugin.dll"), Qt::CaseInsensitive) == 0
            && !QFileInfo::exists(installed))
            continue;
        // (already the file of the new version: most of them, after a
        // version or two)
        QFile have(installed);
        if (have.size() == size && have.open(QIODevice::ReadOnly) && sha256Hex(have.readAll()) == sha256)
            continue;
        have.close();
        const auto entry = packed.constFind(path.toLower());
        if (entry == packed.constEnd())
            return damaged;
        const QByteArray data = SubtitleProviders::zipEntryData(package, *entry, size);
        if (data.size() != size || sha256Hex(data) != sha256)
            return qtr("The update is damaged: a file doesn't match its checksum.");
        const QString target = staged + QLatin1Char('/') + path;
        QDir().mkpath(QFileInfo(target).absolutePath());
        // (on the disk before ready.txt names the update complete)
        if (!writeDurably(target, data))
            return qtr("The update can't be written in %1.").arg(QDir::toNativeSeparators(dir));
    }
    // What the version in place had and the new one has not: its own list
    // says what was the program's, nothing else of the folder is touched
    for (const Listed &file : std::as_const(before))
        if (!listed.contains(file.path.toLower()))
            removed.insert(file.path.toLower(), file.path);
    return {};
}

// A stage is moved aside at once (a rename), then removed on a worker with
// any other one moved aside before: an update prepared in this session
// meanwhile writes a new "staged" of its own. (No stage named: the ones moved
// aside before only.)
void RedesignUpdater::removeStaleStage(const QString &work, const QString &stage)
{
    // (a file of the stage held open, an antivirus reading it: the
    // rename fails. The stage is then removed where it is, as before,
    // on the worker too: what is held stays for the next start)
    QString held;
    if (!stage.isEmpty()
        && !QDir().rename(stage, stage + QStringLiteral(".old-")
                                 + QString::number(QDateTime::currentMSecsSinceEpoch())))
        held = stage;
    runInBackground(this, [work, held]() {
        QThread::currentThread()->setPriority(QThread::LowPriority);
        // A link or a junction of that name is not a stage of ours: it
        // goes as the link, never what it leads to, and so does a link
        // inside a stage (removeTree)
        const auto remove = [](const QFileInfo &entry) {
            if (isLink(entry) || entry.isDir())
                removeTree(entry.filePath());
        };
        const QFileInfoList old = QDir(work).entryInfoList({ QStringLiteral("staged.old-*") },
                                                           QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden);
        for (const QFileInfo &entry : old)
            remove(entry);
        if (!held.isEmpty())
            remove(QFileInfo(held));
    });
}

// A stage that is not used any more goes whole. (The helper removes what
// it was given in the application's folder; it writes nothing in the
// user's, where the stage of an update it takes in is.)
void RedesignUpdater::dropStage(const QString &work)
{
    QFile::remove(work + QStringLiteral("/ready.txt"));
    removeStaleStage(work, work + QStringLiteral("/staged"));
#ifdef _WIN32
    if (takenIn())
        removeProof(work);
#endif
}

// An update staged by an earlier session (closed before it could be put in
// place, or a file was held): it is applied when VLC closes this time
void RedesignUpdater::findStagedUpdate()
{
#ifdef _WIN32
    // A run with rights that were asked for leaves every stage as it is, for
    // the next run of the user's own: it takes the installer (smallUpdate),
    // and neither folder is one to write or delete in with such rights
    if (askedRights())
        return;
#endif
    // (two folders when the helper takes the update in: the stage is in the
    // user's, what the helper writes is in the application's)
    const QString work = workDir();
    const QString state = appDir() + QStringLiteral("/.update");
    QFile ready(work + QStringLiteral("/ready.txt"));
#ifdef _WIN32
    // The helper's journal of a run cut off in the middle (a power cut,
    // Windows shutting down while it ran): VLC may be half old, half new,
    // and reads as the new version. Nothing of the update is removed: the
    // helper runs at quit and puts VLC back as it was (the update is then
    // downloaded again). As it was, the update was taken for done and its
    // backup deleted.
    const QString recoveryHelper = (takenIn() ? appDir() : state) + QStringLiteral("/vlc-redesign-update.exe");
    if (!isLink(QFileInfo(state)) && QFileInfo::exists(state + QStringLiteral("/applying.txt"))
        && QFileInfo::exists(recoveryHelper)) {
        if (isLink(QFileInfo(recoveryHelper)) || !publisherMismatch(recoveryHelper).isEmpty()) {
            msg_Warn(m_intf, "an update was cut off in the middle, but the update helper isn't trusted: not run");
            return;
        }
        QString version;
        if (ready.open(QIODevice::ReadOnly)) {
            version = QString::fromUtf8(ready.readAll()).trimmed();
            ready.close();
        }
        msg_Warn(m_intf, "an update was cut off in the middle: it is undone when VLC quits");
        m_latestVersion = version.isEmpty() ? currentVersion() : version;
        m_state = Ready;
        m_recovering = true;
        return;
    }
#endif
    // The version whose small update the helper could not put in place
    // (failed.txt), until this copy is that version or a newer one
    QFile failed(state + QStringLiteral("/failed.txt"));
    if (failed.open(QIODevice::ReadOnly)) {
        m_failedVersion = QString::fromUtf8(failed.readAll()).trimmed();
        failed.close();
        if (!versionLess(currentVersion(), m_failedVersion)) {
            m_failedVersion.clear();
            failed.remove();
        }
    }
    // The helper was started with an administrator's rights for a version
    // this copy still isn't: whatever stopped it (it writes failed.txt when
    // it can), the installer for that version, never the same stage again
    const QString tried = m_intf->mainSettings->value(keyTakenIn).toString();
    if (!tried.isEmpty()) {
        m_intf->mainSettings->remove(keyTakenIn);
        if (m_failedVersion.isEmpty() && versionLess(currentVersion(), tried))
            m_failedVersion = tried;
    }
    if (!ready.open(QIODevice::ReadOnly)) {
        // the helper of the last update, done
        QFile::remove(state + QStringLiteral("/vlc-redesign-update.exe"));
        // an update left half written (VLC closed while it was prepared);
        // not one another VLC is writing now
        const QFileInfo staged(work + QStringLiteral("/staged"));
        // (and the ones a session quit before removing)
        const bool stale = staged.isDir() && staged.lastModified().secsTo(QDateTime::currentDateTime()) > 3600;
        removeStaleStage(work, stale ? staged.filePath() : QString());
        return;
    }
    const QString version = QString::fromUtf8(ready.readAll()).trimmed();
    ready.close();
    // It would fail again, and be offered for ever: dropped, and the releases
    // looked at soon (the installer, or a newer version). Not while old files
    // wait in the backup (restore.txt): the helper puts them back at quit
    if (!version.isEmpty() && version == m_failedVersion
        && !QFileInfo::exists(state + QStringLiteral("/restore.txt"))) {
        msg_Warn(m_intf, "the small update to %s could not be put in place: not tried again", qtu(version));
        dropStage(work);
        m_stageDropped = true;
        return;
    }
#ifdef _WIN32
    // One that waits for "Restart now" (closing VLC applies nothing to a copy
    // in Program Files) and has waited a week: a newer version may be out,
    // and this one, Ready, would keep the releases from being looked at.
    // Held back until they are (heldStageStays): still the newest, or no
    // answer, and it is offered as it is; another version, and it goes. Only
    // where the releases are looked at by themselves and it is their time
    // (once a day: a start in between shows the update at once), for a
    // version this copy does not have yet, and not while old files wait in
    // the backup. (At a start only: a VLC left open keeps what it shows.)
    if (takenIn() && automaticCheck() && checkDue() && !version.isEmpty()
        && versionLess(currentVersion(), version)
        && !QFileInfo::exists(state + QStringLiteral("/applying.txt"))
        && !QFileInfo::exists(state + QStringLiteral("/restore.txt"))
        && QFileInfo(ready).lastModified().daysTo(QDateTime::currentDateTime()) >= 7) {
        msg_Dbg(m_intf, "the update to %s has waited a week for its restart: the releases are looked at first",
                qtu(version));
        m_heldStage = version;
        m_stageDropped = true;
        return;
    }
#endif
    if (!version.isEmpty() && versionLess(currentVersion(), version)) {
        showStaged(work, version);
    } else {
        // applied already, or older than this version
        dropStage(work);
    }
}

// A staged update newer than this copy: the one "Restart now" puts in place
// (Ready), once its programs are checked
void RedesignUpdater::showStaged(const QString &work, const QString &version)
{
#ifdef _WIN32
    // Its programs checked again before it may be put in place (they
    // were when it was staged; the folder may have changed since), on
    // a worker thread: it is Ready once they are
    // (the helper that takes an update in is the application's own file,
    // checked when it is started)
    const bool copied = !takenIn();
    auto error = std::make_shared<QString>();
    m_verifyingStaged = true;
    runInBackground(this, [error, work, copied]() {
        QThread::currentThread()->setPriority(QThread::LowPriority);
        const QString helper = work + QStringLiteral("/vlc-redesign-update.exe");
        if (isLink(QFileInfo(work)))
            *error = QStringLiteral("update folder is a link");
        else
            *error = stagedPublisherMismatch(work + QStringLiteral("/staged"));
        if (error->isEmpty() && copied && QFileInfo::exists(helper)) {
            if (isLink(QFileInfo(helper)))
                *error = QStringLiteral("update helper is a link");
            else
                *error = publisherMismatch(helper);
        }
    }, [this, error, work, version]() {
        m_verifyingStaged = false;
        if (!error->isEmpty()) {
            msg_Warn(m_intf, "update to %s: a program staged isn't of this copy's publisher: not used",
                     qtu(version));
            QFile::remove(work + QStringLiteral("/ready.txt"));
            QFile::remove(work + QStringLiteral("/vlc-redesign-update.exe"));
            removeTree(work + QStringLiteral("/staged"));
            return;
        }
        // (a download started meanwhile goes on: the installer then)
        if (m_state == Downloading || m_state == Preparing)
            return;
        m_latestVersion = version;
        // (held back at the start and shown after a check made in About,
        // which was closed meanwhile: the card is to be seen, closing VLC
        // applies nothing to a copy in Program Files)
        m_dismissed = false;
        setState(Ready);
    });
#else
    // (small updates are Windows': nothing of another publisher to check)
    Q_UNUSED(work);
    m_latestVersion = version;
    m_state = Ready;
#endif
}

// The stage held back at the start, a week old (findStagedUpdate), once the
// releases were asked. newest: the version they name, empty when they gave
// no answer. Another version: the stage goes, the newest is prepared as
// usual (false). The same one, or no answer: it is offered again as it is,
// with nothing downloaded (true: nothing else is to be done).
bool RedesignUpdater::heldStageStays(const QString &newest)
{
    if (m_heldStage.isEmpty())
        return false;
    const QString held = m_heldStage;
    m_heldStage.clear();
    // (a download that began meanwhile writes its own stage, and an update
    // that is ready is the one to keep)
    if (m_state == Downloading || m_state == Preparing || m_state == Ready)
        return false;
    if (!newest.isEmpty() && newest != held) {
        msg_Dbg(m_intf, "the update to %s waited a week for its restart, %s is the newest: dropped", qtu(held),
                qtu(newest));
        dropStage(workDir());
        return false;
    }
    setState(Idle);
    showStaged(workDir(), held);
    return true;
}

// What plays, for the version that starts next: its address for the command
// line, and the second it is at (0: none). Only a file goes there, as other
// programs read command lines: a link may have a login or a token in it, it
// waits in the settings, and the second alone has the next version open it
std::pair<QString, int> RedesignUpdater::mediaToReopen()
{
    m_intf->mainSettings->remove(keyReopen);
    // (the rest of where VLC is. Never in the way of the update: what plays
    // is said below as before, with or without it)
    try {
        saveSession();
    } catch (...) {
        removeSession();
    }
    PlayerController *player = m_intf->p_mainPlayerController;
    const QUrl media = player ? player->getUrl() : QUrl();
    if (!media.isValid() || media.scheme().isEmpty())
        return {};
    // (stopped: it stays so. It played again from its start after the update)
    if (player->getPlayingState() == PlayerController::PLAYING_STATE_STOPPED)
        return {};
    const QString address = media.toString(QUrl::FullyEncoded);
    const int seconds = player->getTime().toMilliseconds() / 1000;
    if (media.isLocalFile())
        return { address, seconds };
    QStringList link { address };
    if (IptvAddon::isLiveUrl(media.toString()))
        link << QStringLiteral("live");
    // its options with it: what stays out of the history and the library (a
    // channel, a film of an account) still does, and a channel that plays only
    // with the user agent or the referrer of its list plays again
    if (input_item_t *item = m_intf->p_mainPlaylistController->getCurrentItem().inputItem()) {
        vlc_mutex_locker lock(&item->lock);
        for (int i = 0; i < item->i_options; ++i) {
            const QString option = QString::fromUtf8(item->ppsz_options[i]);
            link << (option.startsWith(QLatin1Char(':')) ? option : QLatin1Char(':') + option);
        }
    }
    m_intf->mainSettings->setValue(keyReopen, link);
    m_intf->mainSettings->sync();
    return { QString(), qMax(1, seconds) };
}

void RedesignUpdater::notePage(const QStringList &path, const QVariantMap &properties)
{
    m_pagePath = path;
    m_pageProperties = properties;
}

QVariantMap RedesignUpdater::takeSessionPage()
{
    return std::exchange(m_sessionPage, {});
}

bool RedesignUpdater::takeLibraryStay()
{
    return std::exchange(m_libraryStay, false);
}

// The session, written as VLC closes for an update (see sessionFile)
void RedesignUpdater::saveSession()
{
    const QString path = sessionPath();
    if (path.isEmpty())
        return;
    QJsonObject session;
    session.insert(QLatin1String("format"), sessionFormat);
    session.insert(QLatin1String("at"), QDateTime::currentSecsSinceEpoch());

    // the page of the library: the interface says it now
    m_pagePath.clear();
    m_pageProperties.clear();
    emit pageAsked();
    if (!m_pagePath.isEmpty()) {
        QJsonObject properties;
        bool whole = true;
        for (auto it = m_pageProperties.cbegin(); it != m_pageProperties.cend() && whole; ++it) {
            QJsonValue value;
            whole = propertyToJson(it.value(), value);
            properties.insert(it.key(), value);
        }
        // (opened with something that cannot be written down: its section)
        session.insert(QLatin1String("page"), QJsonArray::fromStringList(whole ? m_pagePath : m_pagePath.mid(0, 1)));
        if (whole && !properties.isEmpty())
            session.insert(QLatin1String("properties"), properties);
    }
    if (m_intf->p_mi)
        session.insert(QLatin1String("player-view"), m_intf->p_mi->isPlayerView());
    if (PlayerController *player = m_intf->p_mainPlayerController) {
        session.insert(QLatin1String("paused"),
                       player->getPlayingState() == PlayerController::PLAYING_STATE_PAUSED);
        session.insert(QLatin1String("rate"), double(player->getRate()));
        session.insert(QLatin1String("video"), player->hasVideoOutput());
        // what plays, as mediaToReopen says it, and where to the millisecond
        const QUrl media = player->getUrl();
        if (media.isValid() && !media.scheme().isEmpty()
            && player->getPlayingState() != PlayerController::PLAYING_STATE_STOPPED) {
            session.insert(QLatin1String("playing"), true);
            session.insert(QLatin1String("media"), media.toString(QUrl::FullyEncoded));
            session.insert(QLatin1String("time-ms"), double(player->getTime().toMilliseconds()));
        }
    }

    // the queue, and the media it is at
    if (vlc_playlist_t *playlist = m_intf->p_playlist) {
        QJsonArray queue;
        vlc::playlist::vlc_playlist_locker lock(playlist);
        const size_t count = vlc_playlist_Count(playlist);
        if (count > 0 && count <= sessionQueueMax) {
            for (size_t i = 0; i < count; ++i) {
                input_item_t *item = vlc_playlist_item_GetMedia(vlc_playlist_Get(playlist, i));
                QJsonObject entry;
                char *text = input_item_GetURI(item);
                entry.insert(QLatin1String("url"), QString::fromUtf8(text));
                free(text);
                text = input_item_GetName(item);
                if (text != nullptr && *text != '\0')
                    entry.insert(QLatin1String("name"), QString::fromUtf8(text));
                free(text);
                // its options with it: what stays out of the history and the
                // library still does, and a channel that plays only with the
                // user agent or the referrer of its list plays again
                QJsonArray options;
                {
                    vlc_mutex_locker itemLock(&item->lock);
                    for (int o = 0; o < item->i_options; ++o) {
                        const QString option = QString::fromUtf8(item->ppsz_options[o]);
                        options.append(option.startsWith(QLatin1Char(':')) ? option : QLatin1Char(':') + option);
                    }
                }
                if (!options.isEmpty())
                    entry.insert(QLatin1String("options"), options);
                queue.append(entry);
            }
            session.insert(QLatin1String("queue"), queue);
            session.insert(QLatin1String("index"), int(vlc_playlist_GetCurrentIndex(playlist)));
        }
    }

    // (the user's own alone: an address of the queue may have a login in it.
    // A link of that name is not ours: nothing is written through it, and it
    // goes, as the link)
    if (isLink(QFileInfo(path))
        || !writeDurably(path, QJsonDocument(session).toJson(QJsonDocument::Compact),
                         QFileDevice::ReadOwner | QFileDevice::WriteOwner))
        removeSession();
}

// VLC opened again after an update, on what was playing: it goes on where
// it was (not with :start-time, which makes the media a clip starting there)
void RedesignUpdater::resumeAfterUpdate()
{
    const int64_t seconds = var_InheritInteger(m_intf, "redesign-resume-time");
    PlayerController *player = m_intf->p_mainPlayerController;
    // (gone at any start; opened only at the one an update makes)
    const QStringList link = m_intf->mainSettings->value(keyReopen).toStringList();
    if (!link.isEmpty())
        m_intf->mainSettings->remove(keyReopen);
    // (gone at any start too. A version before 0.9.20 wrote none: what played
    // comes back alone then, as it did)
    const QJsonObject session = takeSession();
    QVector<vlc::playlist::Media> queue;
    int index = -1;
    if (!session.isEmpty()) {
        // the page of the library: the interface asks for it as it opens
        QStringList page;
        for (const QJsonValue &part : session.value(QLatin1String("page")).toArray())
            page << part.toString();
        if (!page.isEmpty() && page.size() <= 16 && !page.contains(QString())) {
            QVariantMap properties;
            const QJsonObject saved = session.value(QLatin1String("properties")).toObject();
            for (auto it = saved.begin(); it != saved.end(); ++it) {
                const QVariant value = propertyFromJson(it.value());
                if (value.isValid())
                    properties.insert(it.key(), value);
            }
            m_sessionPage = { { QStringLiteral("path"), page }, { QStringLiteral("properties"), properties } };
        }
        try {
            queue = sessionQueue(session);
        } catch (...) {
            queue.clear();
        }
        index = session.value(QLatin1String("index")).toInt(-1);
        if (index >= queue.size())
            index = -1;
    }
    // What played, as the session knows it. In its first second no time is
    // passed (none is 0): the media given at the start tells then
    const QString sessionMedia = session.value(QLatin1String("media")).toString();
    bool playing = seconds > 0;
    if (!playing && !sessionMedia.isEmpty() && session.value(QLatin1String("playing")).toBool()) {
        vlc::playlist::vlc_playlist_locker lock(m_intf->p_playlist);
        if (vlc_playlist_Count(m_intf->p_playlist) == 1) {
            char *uri = input_item_GetURI(vlc_playlist_item_GetMedia(vlc_playlist_Get(m_intf->p_playlist, 0)));
            playing = uri != nullptr && QUrl(QString::fromUtf8(uri)).toString(QUrl::FullyEncoded) == sessionMedia;
            free(uri);
        }
    }
    if (!playing || !player) {
        // Nothing played: the queue as it was, at the media it was at. Once
        // the core has started its own (it plays a queue that has media):
        // counted from the running interface, the core starts it by then
        if (!queue.isEmpty())
            QTimer::singleShot(0, this, [this, queue, index]() {
                QTimer::singleShot(1500, this, [this, queue, index]() {
                    {
                        vlc::playlist::vlc_playlist_locker lock(m_intf->p_playlist);
                        if (vlc_playlist_Count(m_intf->p_playlist) != 0)
                            return;
                    }
                    try {
                        m_intf->p_mainPlaylistController->append(queue, false);
                        if (index >= 0)
                            m_intf->p_mainPlaylistController->goTo(index, false);
                    } catch (...) {
                    }
                });
            });
        return;
    }
    // (what follows is for that media: not for the next one of the queue,
    // when it does not open any more. Told by the other addresses of the
    // queue: a link that became its stream on the way is still that media)
    // shortcut: a media that is in the queue under no address (the child of a
    // list that opened instead, a file the user opens in the half minute when
    // the one reopened does not start) counts as that media; the place of the
    // playlist's current item would tell, if that is ever seen.
    QSet<QString> others;
    if (index >= 0) {
        const auto address = [](const vlc::playlist::Media &media) {
            char *uri = input_item_GetURI(media.raw());
            const QString text = QUrl(QString::fromUtf8(uri)).toString(QUrl::FullyEncoded);
            free(uri);
            return text;
        };
        for (int i = 0; i < queue.size(); ++i)
            if (i != index)
                others.insert(address(queue[i]));
        others.remove(address(queue[index]));
    }
    const auto same = [player, others]() {
        return !others.contains(player->getUrl().toString(QUrl::FullyEncoded));
    };
    if (!session.isEmpty()) {
        // Paused, its speed and the view of the player, as they were. Paused
        // is asked before the media starts (the core starts it once the
        // interface is ready), for the first media that starts: the setting of
        // the user (Start paused) is back after it. Playing is asked the same
        // way: a media that played comes back playing with that setting on.
        const bool paused = session.value(QLatin1String("paused")).toBool();
        const double rate = session.value(QLatin1String("rate")).toDouble(1.);
        const bool playerView = session.value(QLatin1String("player-view")).toBool();
        // A media given at the start opens the player, and a video does so by
        // itself: not when VLC was closed on the library (the video in its
        // card: MainDisplay.qml takes that)
        if (!playerView && m_intf->p_mi)
            m_intf->p_mi->setPlayerView(false);
        m_libraryStay = !playerView && session.value(QLatin1String("video")).toBool();
        // (forced: the session's value is in place, the user's own is yet
        // to be given back; the destructor does it if this goes first)
        const auto startPaused = [this](bool on, bool forced) {
            vlc_player_locker lock { m_intf->p_player };
            vlc_player_SetStartPaused(m_intf->p_player, on);
            m_startPausedForced = forced;
        };
        startPaused(paused, true);
        auto started = std::make_shared<QMetaObject::Connection>();
        *started = connect(player, &PlayerController::playingStateChanged, this,
                           [this, player, rate, playerView, startPaused, started, same](PlayerController::PlayingState state) {
            if (state != PlayerController::PLAYING_STATE_PLAYING && state != PlayerController::PLAYING_STATE_PAUSED)
                return;
            disconnect(*started);
            startPaused(var_InheritBool(m_intf, "start-paused"), false);
            if (!same())
                return;
            if (rate >= 0.03 && rate <= 32.)
                player->setRate(float(rate));
            if (playerView && m_intf->p_mi)
                m_intf->p_mi->setPlayerView(true);
        });
        QTimer::singleShot(30000, this, [this, startPaused, started]() {
            // (it never started)
            if (disconnect(*started))
                startPaused(var_InheritBool(m_intf, "start-paused"), false);
            m_libraryStay = false;
        });
    }
    // The rest of the queue it was in, around it (once the interface runs)
    const auto around = [this, queue, index]() {
        if (index >= 0 && queue.size() > 1)
            addQueueAround(m_intf->p_playlist, queue, index);
    };
    if (!link.isEmpty()) {
        const QString noHistory = QString::fromLatin1(kNoHistory);
        const vlc::playlist::Media media(link.first(), QString(),
                                         link.contains(noHistory) ? QStringList { noHistory } : QStringList());
        // (the other options untrusted, as a list's own are: VLC takes its safe
        // ones only, whoever wrote the settings)
        for (const QString& option : link.mid(1))
            if (media && option.startsWith(QLatin1Char(':')) && option != noHistory)
                input_item_AddOption(media.raw(), qtu(option), 0);
        // (once the interface runs: before, the video opened in a window of its own)
        QTimer::singleShot(0, this, [this, media, around]() {
            try {
                m_intf->p_mainPlaylistController->append(QVector<vlc::playlist::Media> { media }, true);
                around();
            } catch (...) {
                // (no memory for it: VLC opens without the link)
            }
        });
        if (link.contains(QLatin1String("live")))
            return;
    } else {
        QTimer::singleShot(0, this, around);
    }
    // (the session knows the place to the millisecond; the command line, to
    // the second)
    vlc_tick_t at = VLC_TICK_FROM_SEC(seconds);
    const double ms = session.value(QLatin1String("time-ms")).toDouble(-1.);
    if (ms >= 0. && ms < 1e12 && (seconds <= 0 || qAbs(ms / 1000. - double(seconds)) <= 1.5))
        at = VLC_TICK_FROM_MS(int64_t(ms));
    auto done = std::make_shared<bool>(false);
    auto seek = [player, at, done, same]() {
        if (*done || !player->isSeekable())
            return;
        *done = true;
        if (at > 0 && same())
            player->setTime(VLCTime(at));
    };
    // the media may have started before the interface
    seek();
    const QMetaObject::Connection seekable = connect(player, &PlayerController::seekableChanged, this, seek);
    // no "Continue where you left off?" there: it is where it was
    auto asked = std::make_shared<QMetaObject::Connection>();
    if (player->canRestorePlayback())
        player->acknowledgeRestoreCallback();
    else
        *asked = connect(player, &PlayerController::playbackRestoreQueried, this, [player, asked]() {
            if (!player->canRestorePlayback())
                return;
            player->acknowledgeRestoreCallback();
            disconnect(*asked);
        });
    QTimer::singleShot(30000, this, [seekable, asked]() {
        disconnect(seekable);
        disconnect(*asked);
    });
}

bool RedesignUpdater::launchHelper(bool relaunch)
{
    if (m_helperStarted || m_state != Ready)
        return m_helperStarted;
#ifdef _WIN32
    // Taken in with an administrator's rights: asked for at "Restart now",
    // when the user is there to answer (takeInAndRestart); nothing when VLC
    // only closes. And never the plain update with rights that were asked
    // for: the helper refuses it, and VLC would close for nothing.
    if (takenIn() || askedRights())
        return false;
#endif
    // The copy made with the update (prepareHelper); verified before launch
    const QString dir = appDir();
    const QString work = dir + QStringLiteral("/.update");
    const QString helper = work + QStringLiteral("/vlc-redesign-update.exe");
    const QString installed = dir + QStringLiteral("/vlc-redesign-update.exe");
    if (isLink(QFileInfo(work)))
        return false;
    if (!QFileInfo::exists(helper) || isLink(QFileInfo(helper)) || !publisherMismatch(helper).isEmpty()) {
        QFile::remove(helper);
        if (isLink(QFileInfo(installed)) || !publisherMismatch(installed).isEmpty())
            return false;
        QFile source(installed);
        if (!source.open(QIODevice::ReadOnly) || !writeDurably(helper, source.readAll()))
            return false;
        if (isLink(QFileInfo(helper)) || !publisherMismatch(helper).isEmpty()) {
            QFile::remove(helper);
            return false;
        }
    }
    QStringList args = { QStringLiteral("--pid"), QString::number(QCoreApplication::applicationPid()),
                         QStringLiteral("--app"), QDir::toNativeSeparators(dir),
                         QStringLiteral("--version"), m_latestVersion };
    if (relaunch) {
        args << QStringLiteral("--relaunch");
        // Reopen on what was playing, where it was
        const auto [media, seconds] = mediaToReopen();
        if (!media.isEmpty())
            args << QStringLiteral("--resume") << media;
        if (seconds > 0)
            args << QStringLiteral("--time") << QString::number(seconds);
    }
#ifdef _WIN32
    QProcess launcher;
    launcher.setProgram(helper);
    launcher.setArguments(args);
    launcher.setWorkingDirectory(dir);
    noStartFeedback(launcher);
    m_helperStarted = launcher.startDetached();
#else
    m_helperStarted = QProcess::startDetached(helper, args, dir);
#endif
    if (m_helperStarted)
        msg_Dbg(m_intf, "update to %s: put in place once VLC has quit", qtu(m_latestVersion));
    else {
        msg_Warn(m_intf, "update to %s: the helper couldn't be started", qtu(m_latestVersion));
        m_intf->mainSettings->remove(keyReopen);
        removeSession();
    }
    return m_helperStarted;
}

void RedesignUpdater::restartNow()
{
    if (m_state != Ready)
        return;
#if defined(_WIN32) || defined(__APPLE__)
    // Other windows of this program are open (New Window; each shows this
    // button once the update is ready): the helper would wait for them,
    // give up and open nothing again. Said here, and the update stays ready:
    // it is also put in place when the last window closes.
    if (m_intf->p_mi && m_intf->p_mi->otherWindowsOpen()) {
        msg_Dbg(m_intf, "update: other windows of the program are open, not restarted");
        setState(Ready, qtr("Close the other VLC windows first, then update."));
        waitForOtherWindows();
        return;
    }
#endif
    // (the line of an earlier press goes: the restart begins)
    if (!m_error.isEmpty())
        setState(Ready);
    // the user asked for it: what stops it is shown, also for an update
    // that was prepared by itself
    m_manual = true;
    m_dismissed = false;
    emit stateChanged();
    if (takenIn()) {
        takeInAndRestart();
        return;
    }
    if (!launchHelper(true)) {
        setState(Failed, qtr("The update couldn't be started. It will be tried again next time."));
        return;
    }
    QTimer::singleShot(200, this, []() { THEDP->quit(); });
}

// "Restart now" of a copy the user can't write: Windows asks for an
// administrator's rights for the helper, which takes the stage in (only what
// the release key signs). A second helper, with the user's own rights, waits
// for it and opens VLC again: the first never does, VLC would run with its
// rights. "No" to Windows' question leaves the update ready.
void RedesignUpdater::takeInAndRestart()
{
#ifdef _WIN32
    static const QRegularExpression plainVersion(QStringLiteral("^[0-9]+(\\.[0-9]+){0,3}$"));
    const QString dir = QDir::toNativeSeparators(appDir());
    const QString helper = dir + QStringLiteral("\\vlc-redesign-update.exe");
    const QString work = QDir::toNativeSeparators(workDir());
    if (m_askingRights || m_helperStarted)
        return;
    if (!plainVersion.match(m_latestVersion).hasMatch() || work.isEmpty() || work.contains(QLatin1Char('"'))
        || work.endsWith(QLatin1Char('\\')) || isLink(QFileInfo(helper)) || !publisherMismatch(helper).isEmpty()) {
        setState(Failed, qtr("The update couldn't be started. It will be tried again next time."));
        return;
    }
    struct Asked {
        std::wstring file, parameters, folder;
        const wchar_t *verb = L"runas";
        HWND window = nullptr;
        DWORD process = 0;
        bool refused = false;
    };
    auto asked = std::make_shared<Asked>();
    asked->file = helper.toStdWString();
    asked->folder = dir.toStdWString();
    // (put together, not filled in: a folder may have a "%2" in its name)
    const QString parameters = QStringLiteral("--from \"") + work + QStringLiteral("\" --version ")
                               + m_latestVersion + QStringLiteral(" --pid ")
                               + QString::number(QCoreApplication::applicationPid());
    asked->parameters = parameters.toStdWString();
    if (const QWindow *window = QGuiApplication::focusWindow())
        asked->window = reinterpret_cast<HWND>(window->winId());
#if !defined(NDEBUG) && defined(VLC_REDESIGN_UPDATE_TEST_SERVER)
    if (qEnvironmentVariable("VLC_REDESIGN_UPDATE_TAKEN_IN") == QLatin1String("1"))
        asked->verb = L"open";
#endif
    m_askingRights = true;
    // (the call waits for the answer to Windows' question, which can come
    // behind other windows: on a worker, the interface goes on)
    runInBackground(this, [asked]() {
        const HRESULT init = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        SHELLEXECUTEINFOW info = {};
        info.cbSize = sizeof(info);
        info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
        info.hwnd = asked->window;
        info.lpVerb = asked->verb;
        info.lpFile = asked->file.c_str();
        info.lpParameters = asked->parameters.c_str();
        info.lpDirectory = asked->folder.c_str();
        info.nShow = SW_HIDE;
        if (ShellExecuteExW(&info) && info.hProcess) {
            asked->process = GetProcessId(info.hProcess);
            CloseHandle(info.hProcess);
        } else {
            asked->refused = GetLastError() == ERROR_CANCELLED;
        }
        if (SUCCEEDED(init))
            CoUninitialize();
    }, [this, asked, helper, dir]() {
        m_askingRights = false;
        if (m_state != Ready)
            return;
        if (!asked->process) {
            msg_Dbg(m_intf, "update to %s: the helper was not started with an administrator's rights (%s)",
                    qtu(m_latestVersion), asked->refused ? "refused" : "failed");
            if (!asked->refused)
                setState(Failed, qtr("The update couldn't be started. It will be tried again next time."));
            return;
        }
        m_helperStarted = true;
        // (what stops it is not known here: the next start takes the installer
        // for a version this copy still isn't)
        m_intf->mainSettings->setValue(keyTakenIn, m_latestVersion);
        m_intf->mainSettings->sync();
        QStringList args = { QStringLiteral("--wait"), QString::number(asked->process),
                             QStringLiteral("--pid"), QString::number(QCoreApplication::applicationPid()) };
        // Reopen on what was playing, where it was
        const auto [media, seconds] = mediaToReopen();
        if (!media.isEmpty())
            args << QStringLiteral("--resume") << media;
        if (seconds > 0)
            args << QStringLiteral("--time") << QString::number(seconds);
        QProcess launcher;
        launcher.setProgram(helper);
        launcher.setArguments(args);
        launcher.setWorkingDirectory(dir);
        noStartFeedback(launcher);
        if (launcher.startDetached()) {
            msg_Dbg(m_intf, "update to %s: taken in once VLC has quit, then VLC opens again", qtu(m_latestVersion));
        } else {
            msg_Warn(m_intf, "update to %s: taken in once VLC has quit; VLC will not open again by itself",
                     qtu(m_latestVersion));
            // (what was noted is for the start that follows the update, not
            // for the one the user makes some day)
            m_intf->mainSettings->remove(keyReopen);
            removeSession();
        }
        QTimer::singleShot(200, this, []() { THEDP->quit(); });
    });
#endif
}

// The line "Close the other VLC windows first" goes once they are closed:
// looked at every two seconds while it shows.
void RedesignUpdater::waitForOtherWindows()
{
    // (one chain of looks, however often the button is pressed)
    if (m_waitingForWindows)
        return;
    m_waitingForWindows = true;
    QTimer::singleShot(2000, this, [this]() {
        m_waitingForWindows = false;
        if (m_state != Ready || m_error.isEmpty())
            return;
        if (m_intf->p_mi && m_intf->p_mi->otherWindowsOpen())
            waitForOtherWindows();
        else
            setState(Ready);
    });
}

void RedesignUpdater::applyOnExit()
{
#if defined(_WIN32) || defined(__APPLE__)
    // (this copy's place is given back as it quits, whatever its own state:
    // a copy that has no update ready must not look open to one that has)
    if (m_intf->p_mi)
        m_intf->p_mi->leaveWindowSlot();
#endif
    if (m_state != Ready)
        return;
#if defined(_WIN32) || defined(__APPLE__)
    // Other windows of this program are still open: the helper would wait
    // for them, holding its lock, and the helper of "Restart now" pressed in
    // the last window would then give up at once; the update was put in
    // place with nothing opened again. The last window to close starts it:
    // this copy gave its own place back above, so that of two windows
    // closing together the second to look sees none (both starting the
    // helper is settled by the helper's own lock).
    if (m_intf->p_mi && m_intf->p_mi->otherWindowsOpen()) {
        msg_Dbg(m_intf, "update: other windows of the program are open, left for the last one to close");
        return;
    }
#endif
    launchHelper(false);
}

void RedesignUpdater::downloadInstaller(const QString &expectedSha256)
{
    const quint64 attempt = m_attempt;
    HttpRequest request = githubRequest(m_installerUrl, 512 * 1024 * 1024, downloadStepMs);
    request.deadlineMs = downloadDeadlineMs;
    request.progress = progressTo(this, m_installerSize, [this, attempt](double p) {
        if (attempt == m_attempt)
            setProgress(p);
    });
    m_cancel = httpRequestAsync(this, std::move(request),
                                [this, attempt, expectedSha256](const HttpResponse &response) {
        if (attempt != m_attempt)
            return; // cancelled
        m_cancel = {};
        if (!response.error.isEmpty() || response.status != 200) {
            msg_Warn(m_intf, "update: the installer not downloaded: %s", failureOf(response).constData());
            setState(Failed, qtr("The download failed. Try again, or download it from the release page."));
            return;
        }
        setState(Preparing);
        // Checked and saved on a worker thread: the interface stays
        // responsive; waited for at the exit, a few seconds at most
        // (runInBackground). Its answer is dropped if the updater is gone.
        // (log: what the macOS helper said, for the debug log; inPlace: it
        // could not prepare the update on this Mac, the download is offered)
        // (lock: the installer's file held open until it has started, Windows)
        struct Saved { QString error, path, log; bool inPlaceFailed = false; void *lock = nullptr; };
        auto saved = std::make_shared<Saved>();
        const QByteArray body = response.body;
        const QString name = m_installerName;
        runInBackground(this, [saved, body, expectedSha256, name]() {
            QThread::currentThread()->setPriority(QThread::LowPriority);
            if (sha256Hex(body) != expectedSha256) {
                saved->error = qtr("The downloaded installer doesn't match its checksum, so it wasn't run.");
            } else {
#ifdef __linux__
                // The new AppImage next to the one running, then renamed over
                // it: the running copy keeps its file open, the path (menus,
                // shortcuts) opens the new one. Synced before its rename
                // (writeDurably): a power cut leaves the old AppImage or the
                // whole new one, executable, never one cut short
                const QString image = runningAppImage();
                const QString dir = QFileInfo(image).absolutePath();
                if (!writeDurably(image, body,
                                  QFile(image).permissions() | QFileDevice::ExeOwner | QFileDevice::ReadOwner)) {
                    saved->error = qtr("The installer couldn't be saved to %1.").arg(QDir::toNativeSeparators(dir));
                    return;
                }
                saved->path = image;
                Q_UNUSED(name);
#else
                // (removed by a start of VLC after it ran: removeOldInstallers)
                const QString dir = installerFolder();
                if (!dir.isEmpty())
                    QDir().mkpath(dir);
                // (the name of the release's file, never a path)
                saved->path = dir + QLatin1Char('/') + QFileInfo(name).fileName();
                // (whole, or not there: never an installer cut short; never
                // through a link put where the folder goes, in a temporary
                // folder other programs write to)
                if (dir.isEmpty() || isLink(QFileInfo(dir)) || !writeDurably(saved->path, body)) {
                    saved->error = qtr("The installer couldn't be saved to %1.").arg(QDir::toNativeSeparators(dir));
                } else {
#ifdef _WIN32
                    // Kept open, others only reading it, until it has started,
                    // and its checksum read again through that handle: the file
                    // checked is the one run (it is saved in a folder of the
                    // user's, where another program could have swapped it)
                    const std::wstring native = QDir::toNativeSeparators(saved->path).toStdWString();
                    HANDLE lock = CreateFileW(native.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                              OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
                    QByteArray again;
                    if (lock != INVALID_HANDLE_VALUE) {
                        char chunk[64 * 1024];
                        DWORD read = 0;
                        while (ReadFile(lock, chunk, sizeof(chunk), &read, nullptr) && read > 0)
                            again.append(chunk, int(read));
                    }
                    if (lock == INVALID_HANDLE_VALUE || sha256Hex(again) != expectedSha256) {
                        if (lock != INVALID_HANDLE_VALUE)
                            CloseHandle(lock);
                        QFile::remove(saved->path);
                        saved->error = qtr("The downloaded installer doesn't match its checksum, so it wasn't run.");
                        return;
                    }
                    saved->lock = lock;
                    // Started by the path the system gives for that handle:
                    // the path it was saved by goes through the temporary
                    // folder, where a link put in the folder's place after
                    // the checksum would lead to another file of that name.
                    wchar_t real[1024];
                    const DWORD length = GetFinalPathNameByHandleW(lock, real, 1024,
                                                                   FILE_NAME_NORMALIZED | VOLUME_NAME_DOS);
                    QString held = length > 0 && length < 1024 ? QString::fromWCharArray(real, int(length))
                                                               : QString();
                    // ("\\?\UNC\host\share\..." is "\\host\share\...", "\\?\C:\..." is "C:\...")
                    if (held.startsWith(QLatin1String("\\\\?\\UNC\\")))
                        held = QStringLiteral("\\\\") + held.mid(8);
                    else if (held.startsWith(QLatin1String("\\\\?\\")))
                        held = held.mid(4);
                    if (length >= 1024) {
                        // (a path that long is not the folder made here)
                        CloseHandle(lock);
                        saved->lock = nullptr;
                        QFile::remove(saved->path);
                        saved->error = qtr("The installer couldn't be started.");
                        return;
                    }
                    // (no answer: a drive the system has no letter's name
                    // for, as some RAM disks are. The path it was saved by
                    // then, only while it still leads to the file kept open:
                    // the same volume and the same file on it.)
                    bool same = !held.isEmpty();
                    if (!same) {
                        const HANDLE byPath = CreateFileW(native.c_str(), FILE_READ_ATTRIBUTES,
                                                         FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                                         nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
                        BY_HANDLE_FILE_INFORMATION a, b;
                        same = byPath != INVALID_HANDLE_VALUE
                               && GetFileInformationByHandle(lock, &a) && GetFileInformationByHandle(byPath, &b)
                               && a.dwVolumeSerialNumber == b.dwVolumeSerialNumber
                               && a.nFileIndexHigh == b.nFileIndexHigh && a.nFileIndexLow == b.nFileIndexLow;
                        if (byPath != INVALID_HANDLE_VALUE)
                            CloseHandle(byPath);
                        if (!same) {
                            CloseHandle(lock);
                            saved->lock = nullptr;
                            QFile::remove(saved->path);
                            saved->error = qtr("The installer couldn't be started.");
                            return;
                        }
                    }
                    else
                        saved->path = QDir::fromNativeSeparators(held);
#endif
                    saved->error = publisherMismatch(saved->path);
                    if (!saved->error.isEmpty()) {
#ifdef _WIN32
                        // (let go first: the file kept open is not removed)
                        if (saved->lock)
                            CloseHandle(static_cast<HANDLE>(saved->lock));
                        saved->lock = nullptr;
#endif
                        QFile::remove(saved->path);
                    }
                }
#ifdef __APPLE__
                // The application of the zip (or of the image) copied next to
                // this one and checked (vlc-redesign-update.sh stage):
                // saved->path is that copy
                if (saved->error.isEmpty()) {
                    const QString image = saved->path;
                    const QString bundle = ownBundle();
                    // Nothing is typed to the helper (a pipe left open is an
                    // answer some tool could wait for); each of its steps
                    // ends by itself after two minutes (#117: one blocked on
                    // a user's Mac kept "Preparing the update" for the ten
                    // minutes waited here, and the end read "damaged")
                    QElapsedTimer taken;
                    taken.start();
                    // (runHelper, not QProcess: #117)
                    const HelperRun stage = runHelper({ QStringLiteral("/bin/sh"), updateScript(),
                                                        QStringLiteral("stage"), image, bundle },
                                                      6 * 60 * 1000);
                    QFile::remove(image);
                    const QString staged = QString::fromUtf8(stage.out).trimmed();
                    const int code = stage.code;
                    // what the helper said (its steps' own words), for the log
                    saved->log = QStringLiteral("the helper ended with %1 after %2 s: %3")
                                     .arg(code).arg(taken.elapsed() / 1000)
                                     .arg(QString::fromUtf8(stage.err).trimmed().right(900)
                                              .replace(QLatin1Char('\n'), QLatin1String(" | ")));
                    if (code != 0 || staged.isEmpty()) {
                        switch (code) {
                        case 3:
                            saved->error = qtr("The update can't be written in %1.")
                                               .arg(QDir::toNativeSeparators(QFileInfo(bundle).absolutePath()));
                            break;
                        case 4:
                            // (its code signature isn't intact)
                            saved->error = qtr("The update is damaged.");
                            break;
                        case 5:
                            saved->error = qtr("The update isn't for this version.");
                            break;
                        default:
                            // The image was right (its checksum, above) and
                            // this Mac did not let it be opened, read or
                            // copied in time: nothing of the update is
                            // damaged. The way that always works is offered
                            saved->error = qtr("The update couldn't be prepared on this Mac. Download it from the release page.");
                            saved->inPlaceFailed = true;
                            break;
                        }
                    } else {
                        saved->path = staged;
                    }
                }
#endif
#endif
            }
        }, [this, saved]() {
            if (!saved->log.isEmpty()) {
                // (a failure as an error: the log a report comes with keeps
                // errors only, unless its details were raised; a success for
                // the one who looks)
                if (saved->error.isEmpty())
                    msg_Dbg(m_intf, "update to %s: %s", qtu(m_latestVersion), qtu(saved->log));
                else
                    msg_Err(m_intf, "update to %s: %s", qtu(m_latestVersion), qtu(saved->log));
            }
            // (the button then offers the download: canInstall)
            m_inPlaceFailed = m_inPlaceFailed || saved->inPlaceFailed;
            if (!saved->error.isEmpty())
                setState(Failed, saved->error);
            else
                launchInstaller(saved->path);
#ifdef _WIN32
            // (it has started, or won't: no longer held)
            if (saved->lock)
                CloseHandle(static_cast<HANDLE>(saved->lock));
            saved->lock = nullptr;
#endif
        });
    });
}

void RedesignUpdater::launchInstaller(const QString &path)
{
#ifdef __linux__
    // The new AppImage is in place: opened again once this VLC has quit (not
    // before: a second VLC would hand the media to this one), where it was
    QStringList args = { QStringLiteral("-c"),
                         QStringLiteral("i=0; while kill -0 %1 2>/dev/null && [ $i -lt 600 ]; do sleep 0.2; i=$((i + 1)); done; kill -0 %1 2>/dev/null && exit 1; exec \"$0\" \"$@\"")
                             .arg(QCoreApplication::applicationPid()),
                         path };
    const auto [media, seconds] = mediaToReopen();
    if (seconds > 0)
        args << QStringLiteral("--redesign-resume-time=%1").arg(seconds);
    if (!media.isEmpty())
        args << QStringLiteral("--") << media;
    if (!QProcess::startDetached(QStringLiteral("/bin/sh"), args)) {
        // in place already: the next start is the new version
        m_intf->mainSettings->remove(keyReopen);
        removeSession();
        setState(Failed, qtr("The installer couldn't be started."));
        return;
    }
    msg_Dbg(m_intf, "update to %s: the AppImage is replaced, VLC opens again", qtu(m_latestVersion));
    QTimer::singleShot(300, this, []() { THEDP->quit(); });
#elif defined(__APPLE__)
    // The new application waits next to this one: swapped in once this VLC
    // has quit, then opened where it was (vlc-redesign-update.sh apply)
    QStringList args = { updateScript(), QStringLiteral("apply"),
                         QString::number(QCoreApplication::applicationPid()), path, ownBundle() };
    const auto [media, seconds] = mediaToReopen();
    if (seconds > 0)
        args << QStringLiteral("--redesign-resume-time=%1").arg(seconds);
    if (!media.isEmpty())
        args << QStringLiteral("--") << media;
    if (!QProcess::startDetached(QStringLiteral("/bin/sh"), args)) {
        removeTree(path);
        m_intf->mainSettings->remove(keyReopen);
        removeSession();
        setState(Failed, qtr("The update couldn't be started. It will be tried again next time."));
        return;
    }
    msg_Dbg(m_intf, "update to %s: the application is replaced once VLC quits, then opens again", qtu(m_latestVersion));
    QTimer::singleShot(300, this, []() { THEDP->quit(); });
#else
    // No wizard: Setup shows only a small window with its progress, until VLC
    // is open again (vlc-redesign.iss, ShowUpdateBox)
    QStringList args = { QStringLiteral("/VERYSILENT"), QStringLiteral("/SUPPRESSMSGBOXES"),
                         QStringLiteral("/NORESTART"), QStringLiteral("/UPDATE") };
    // This copy is the one to update: its folder said to Setup, as Setup
    // wrote it in the registry when it is an installed copy's (it compares the
    // text: a short name or a link leads to the same folder), and that it is
    // this user's own when it is (HKCU)
    const auto installed = [this](const QString &root) {
        const QSettings entry(root + QStringLiteral("\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\"
                                                    "{8F3C2A61-5B7E-4D9A-9C1E-6A2F0B4D7E15}_is1"), QSettings::NativeFormat);
        const QString dir = QDir::cleanPath(QDir::fromNativeSeparators(
            entry.value(QStringLiteral("InstallLocation")).toString()));
        return !dir.isEmpty() && QFileInfo(dir) == QFileInfo(appDir()) ? dir : QString();
    };
    QString dir = installed(QStringLiteral("HKEY_LOCAL_MACHINE"));
    if (dir.isEmpty()) {
        dir = installed(QStringLiteral("HKEY_CURRENT_USER"));
        if (!dir.isEmpty())
            args << QStringLiteral("/CURRENTUSER");
        else
            dir = appDir();
    }
    // (never one that ends in a backslash, which would take the quote after
    // it: a drive's root alone does, and it is no installed copy)
    args << QStringLiteral("/DIR=") + QDir::toNativeSeparators(dir);
    // Reopen on what was playing, where it was
    const auto [media, seconds] = mediaToReopen();
    if (!media.isEmpty())
        args << QStringLiteral("/RESUME=") + media;
    if (seconds > 0)
        args << QStringLiteral("/TIME=%1").arg(seconds);
    if (!QProcess::startDetached(path, args)) {
        m_intf->mainSettings->remove(keyReopen);
        removeSession();
        setState(Failed, qtr("The installer couldn't be started."));
        return;
    }
    // The installer waits for VLC to close, then reopens it
    QTimer::singleShot(300, this, []() { THEDP->quit(); });
#endif
}
