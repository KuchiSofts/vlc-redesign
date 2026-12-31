/*****************************************************************************
 * main_interface.cpp : Main interface
 ****************************************************************************
 * Copyright (C) 2006-2011 VideoLAN and AUTHORS
 *
 * Authors: Clément Stenac <zorglub@videolan.org>
 *          Jean-Baptiste Kempf <jb@videolan.org>
 *          Ilkka Ollakka <ileoo@videolan.org>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include "qt.hpp"

#include <exception>

#include <QCryptographicHash>
#include <QLockFile>
#include <QQmlEngine>
#include <QJSEngine>

#include "mainctx.hpp"

#include <algorithm>
#include <array>
#ifdef _WIN32
# include <windows.h>
#endif
#include "playlist/media.hpp"
#include "mainctx_submodels.hpp"
#include "medialibrary/mlhelper.hpp"
#include "medialibrary/mlartistmodel.hpp"

#include "compositor.hpp"
#include "live_settings.hpp"
#include "util/imagehelper.hpp"
#include "util/renderer_manager.hpp"
#include "util/csdbuttonmodel.hpp"
#include "util/subtitle_preferences.hpp"
#include "util/screen_fit.hpp"

#include "util/vlchotkeyconverter.hpp"
#include "util/mouse_actions.hpp"
#include "util/qt_dirs.hpp"                     // toNativeSeparators

#include "util/color_scheme_model.hpp"
#include "style/systempalette.hpp"
#include "util/redesign_accent.hpp"
#include "util/redesign_palette.hpp"
#include "util/redesign_version.hpp"
#include "util/theme_guard_mark.hpp"
#include "util/model_recovery_agent.hpp"

#include "widgets/native/interface_widgets.hpp"     // bgWidget, videoWidget

#include "playlist/playlist_controller.hpp"
#include "player/player_controller.hpp"

#include "dialogs/dialogs_provider.hpp"
#include "dialogs/systray/systray.hpp"

#include "videosurface.hpp"

#include "menus/menus.hpp"                            // Menu creation
#include "menus/redesign_menu_style.hpp"

#include "dialogs/toolbar/controlbar_profile_model.hpp"
#include "dialogs/toolbar/profile_settings.hpp"
#include "dialogs/help/help.hpp"
#include "dialogs/preferences/interface_language.hpp"
#include "util/language_change.hpp"

#include <QKeyEvent>

#include <QUrl>
#include <QImage>
#include <cmath>
#include <QDate>
#include <QLocale>
#include <QGuiApplication>
#include <QMimeData>
#include <QClipboard>

#include <QQmlProperty>
#include <QQuickWindow>
#include <QQuickItemGrabResult>

#include <QWindow>
#include <QScreen>

#include <QOperatingSystemVersion>

#include <QStyleHints>
#ifdef QT_GUI_PRIVATE
#include <QtGui/qpa/qplatformnativeinterface.h>
#endif

#if defined(_WIN32) || defined(Q_OS_MACOS)
#include <QFileInfo>
#include <QProcess>
#include <QThreadPool>
#include <QMutex>
#endif
#ifdef Q_OS_MACOS
#include "mac_integration.hpp"
#endif
#if defined(Q_OS_UNIX) && !defined(Q_OS_DARWIN) && !defined(Q_OS_ANDROID)
// (the look of the logo in the icon folders of a desktop)
#include <QBuffer>
#include <QSaveFile>
#include <QStandardPaths>
#include <utility>
#include <utime.h>
#endif

#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSettings>

#include <QThread>
#include <QTimer>

#include <vlc_actions.h>
#include <vlc_interface.h>
#include <vlc_playlist.h>
#include <vlc_preparser.h>

#define VLC_REFERENCE_SCALE_FACTOR 96.

using  namespace vlc::playlist;

// #define DEBUG_INTF

/* Callback prototypes */
static int PopupMenuCB( vlc_object_t *p_this, const char *psz_variable,
                        vlc_value_t old_val, vlc_value_t new_val, void *param );
static int IntfShowCB( vlc_object_t *p_this, const char *psz_variable,
                       vlc_value_t old_val, vlc_value_t new_val, void *param );
static int IntfBossCB( vlc_object_t *p_this, const char *psz_variable,
                       vlc_value_t old_val, vlc_value_t new_val, void *param );
static int IntfRaiseMainCB( vlc_object_t *p_this, const char *psz_variable,
                           vlc_value_t old_val, vlc_value_t new_val,
                           void *param );
static int KeyFeedbackTextCB( vlc_object_t *p_this, const char *psz_variable,
                              vlc_value_t old_val, vlc_value_t new_val,
                              void *param );

const QEvent::Type MainCtx::ToolbarsNeedRebuild =
        (QEvent::Type)QEvent::registerEventType();

namespace
{

// The places of the copies of this installation that this user runs (New
// Window): 0 for the first copy, then one per window beside it. A lock file
// each, held until the copy ends (QLockFile frees one a crashed copy left).
// Per user: the runtime folder on Linux when there is one (/tmp is
// everyone's: another user's file could be neither told from ours nor
// removed). Per installation: the folder of the program, or the AppImage
// itself (each copy of one runs from a mount of its own).
constexpr int windowSlots = 9;

QString windowSlotPrefix()
{
    QString folder = QDir::tempPath();
    QString installation = QCoreApplication::applicationDirPath();
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
    // (under Flatpak the runtime folder's root is each instance's own; its
    // app/<id> part is shared by the instances of the application. A folder
    // that cannot be written, the one of another user kept by "su": /tmp)
    QString runtime = QFile::decodeName(qgetenv("XDG_RUNTIME_DIR"));
    const QString flatpak = QFile::decodeName(qgetenv("FLATPAK_ID"));
    if (!runtime.isEmpty() && !flatpak.isEmpty()
        && QFileInfo(runtime + QStringLiteral("/app/") + flatpak).isDir())
        runtime += QStringLiteral("/app/") + flatpak;
    const QFileInfo runtimeInfo(runtime);
    if (!runtime.isEmpty() && runtimeInfo.isDir() && runtimeInfo.isWritable())
        folder = runtime;
    const QString appImage = QFile::decodeName(qgetenv("APPIMAGE"));
    const QString appDir = QFileInfo(QFile::decodeName(qgetenv("APPDIR"))).canonicalFilePath();
    if (!appImage.isEmpty() && !appDir.isEmpty()
        && QFileInfo(QCoreApplication::applicationFilePath()).canonicalFilePath().startsWith(appDir + QLatin1Char('/')))
        installation = appImage;
#endif
    // (one folder, whatever it was called to start the program: a link, a
    // drive letter of another case)
    const QString canonical = QFileInfo(installation).canonicalFilePath();
    if (!canonical.isEmpty())
        installation = canonical;
#ifdef _WIN32
    installation = installation.toLower();
#endif
    const QString id = QString::fromLatin1(QCryptographicHash::hash(installation.toUtf8(), QCryptographicHash::Sha1)
                                               .toHex().left(10));
    return QDir(folder).filePath(QStringLiteral("vlc-redesign-window-") + id + QLatin1Char('-'));
}

QString windowSlotFile(int slot)
{
    // (worked out once: the same names at the start and at every look)
    static const QString prefix = windowSlotPrefix();
    return prefix + QString::number(slot) + QStringLiteral(".lock");
}

// (for the launch test: thrown from a function of its own, as the play
// queue's recovery threw from its constructor)
#if defined(__GNUC__) || defined(__clang__)
__attribute__((noinline))
#endif
void throwForTheLaunchTest()
{
    throw std::exception();
}

constexpr auto historyFilterKey = "redesign/recentplay-filter";

template <typename T>
T loadVLCOption(vlc_object_t *obj, const char *name);

template <>
int loadVLCOption<int>(vlc_object_t *obj, const char *name)
{
    return var_InheritInteger(obj, name);
}

template <>
float loadVLCOption<float>(vlc_object_t *obj, const char *name)
{
    return var_InheritFloat(obj, name);
}

template <>
bool loadVLCOption<bool>(vlc_object_t *obj, const char *name)
{
    return var_InheritBool(obj, name);
}

}

#ifdef _WIN32
int MainCtx::WinMsgHistoryFilterCB(vlc_object_t *, const char *, vlc_value_t,
                                  vlc_value_t value, void *data)
{
    auto *item = static_cast<input_item_t *>(value.p_address);
    if (!item)
        return VLC_SUCCESS;

    auto &filter = *static_cast<WinMsgHistoryFilter *>(data);
    const std::lock_guard lock(filter.mutex);
    vlc::playlist::Media::applyHistoryFilter(item, filter.expression);
    return VLC_SUCCESS;
}
#endif

MainCtx::MainCtx(qt_intf_t *_p_intf)
    : p_intf(_p_intf)
    , m_csdButtonModel {std::make_unique<CSDButtonModel>(this, this)}
{
    // the theme's rules, a while after they were last given to elements
    // that came: the guard lets go (armPaletteGuard)
    m_paletteGuardTimer.setSingleShot(true);
    m_paletteGuardTimer.setInterval(15000);
    connect(&m_paletteGuardTimer, &QTimer::timeout, this, &MainCtx::clearPaletteGuard);

    // If `playlist-autostart` is set, and there are initial files
    // we don't bother loading main display just to unload it
    // immediately after. Instead, we directly load the player
    // page:
    if (var_InheritBool(p_intf, "playlist-autostart"))
    {
        // We can not use `vlc_playlist_GetCurrentIndex()`, because
        // playlist starts playing after the interface is added.
        // We also can not use the playlist controller because it
        // is not updated yet.
        vlc_playlist_locker lock(p_intf->p_playlist);

        if (vlc_playlist_Count(p_intf->p_playlist) > 0)
        {
            m_mainInterfaceModes |= MAININTERFACE_MODE_PLAYER;
        }
    }

    /**
     *  Configuration and settings
     *  Pre-building of interface
     **/

    settings = getSettings();
    m_colorScheme = new ColorSchemeModel(this);
    // the accent of the system, for "Follow the Windows accent color"
    m_redesignAccent = new RedesignAccent(this);
    connect(m_redesignAccent, &RedesignAccent::systemAccentChanged, this, &MainCtx::systemAccentChanged);
    // Widget menus (right-click, tracks...) get the redesign look; the style
    // lives with the application, as the menus using it may outlive MainCtx
    auto *menuStyle = new RedesignMenuStyle(this);
    menuStyle->setParent(qApp);
    qApp->installEventFilter(menuStyle);

    connect(m_colorScheme, &ColorSchemeModel::currentChanged, qGuiApp, [colorScheme = m_colorScheme]() {
        QStyleHints *const styleHints = qGuiApp->styleHints();
        if (unlikely(!styleHints))
            return;

        Qt::ColorScheme scheme;
        switch (colorScheme->currentScheme())
        {
        case ColorSchemeModel::ColorScheme::Day:
            scheme = Qt::ColorScheme::Light;
            break;
        case ColorSchemeModel::ColorScheme::Night:
            scheme = Qt::ColorScheme::Dark;
            break;
        case ColorSchemeModel::ColorScheme::System:
        default:
            styleHints->unsetColorScheme();
            return;
        }

        styleHints->setColorScheme(scheme);
    });

    m_sort = new SortCtx(this);
    m_search = new SearchCtx(this);
    m_playqueuePanel = new SidePanelCtx(this);
    m_navigationPanel = new SidePanelCtx(this);

    // getOSInfo();
    QOperatingSystemVersion currentOS = QOperatingSystemVersion::current();
    switch (currentOS.type()) {
    case QOperatingSystemVersion::OSType::Windows:
        m_osName = Windows;
        break;

    default:
        m_osName = Unknown;
        break;
    }
    m_osVersion = (currentOS.majorVersion());

    // before the updater and the subtitle finder read them
    applySetupChoices();

    // as chosen, else the direction of the language (a right-to-left one
    // chosen before the direction followed it)
    const QVariant rightToLeft = getSettings()->value(QStringLiteral("redesign/right-to-left"));
    setRightToLeft(rightToLeft.isValid() ? rightToLeft.toBool() : languageRightToLeft());

    loadPrefs(false);
    loadFromSettingsImpl(false);

    /* the volume shows in the window's meter (VolumeMeter.qml), not as a
     * message on the video (src/player/osd.c) */
    vlc_object_t *instance = VLC_OBJECT(vlc_object_instance(p_intf));
    var_Create(instance, "intf-volume-meter", VLC_VAR_BOOL);
    var_SetBool(instance, "intf-volume-meter", true);

    /* "When you use a shortcut in full screen" (issue #72): until the time
     * of intf-key-feedback (set as a key is sent, giveShortcutFeedback), the
     * player gives its messages to the interface instead of drawing them on
     * the video (src/player/osd.c) */
    var_Create(instance, "intf-key-feedback", VLC_VAR_INTEGER);
    var_Create(instance, "intf-key-feedback-text", VLC_VAR_STRING);
    var_AddCallback(instance, "intf-key-feedback-text", KeyFeedbackTextCB, this);

    /* Get the available interfaces */
    m_extraInterfaces = new VLCVarChoiceModel(VLC_OBJECT(p_intf->intf), "intf-add", this);

    vlc_medialibrary_t* ml = vlc_ml_instance_get( p_intf );
    b_hasMedialibrary = (ml != NULL);
    if (b_hasMedialibrary) {
        m_medialib = MediaLib::createInstance(p_intf, p_intf->p_mainPlaylistController);
        // a media that could not be opened: out of the queue and the history
        // when its file was deleted or moved
        if (p_intf->p_mainPlayerController)
            connect(p_intf->p_mainPlayerController, &PlayerController::mediaOpenFailed,
                    m_medialib, &MediaLib::forgetMissing);
    }
    // a run of jumps ends with its media: in the next one of the queue the
    // step is counted from that media's own position, not from where the run
    // started in the one before (a jump forward showed "-4:55")
    if (p_intf->p_mainPlayerController)
        connect(p_intf->p_mainPlayerController, &PlayerController::inputChanged,
                this, [this]() { m_seekSum.reset(); });

    /* Controlbar Profile Model Creation */
    m_controlbarProfileModel = new ControlbarProfileModel(p_intf->mainSettings, this);
    // a profile brings its own palette (ProfileSettings::apply wrote it)
    connect(m_controlbarProfileModel, &ControlbarProfileModel::selectedProfileChanged, this, &MainCtx::restorePalette);
    // the names of the players in the editor, in another language of the
    // interface
    connect(this, &MainCtx::interfaceLanguageChanged,
            m_controlbarProfileModel, &ControlbarProfileModel::availableModelsChanged);

    m_stylePalette = new SystemPalette(this);
    m_stylePalette->setObjectName(QStringLiteral("themePalette"));
    m_stylePalette->setSource(m_colorScheme->currentScheme());
    m_stylePalette->setCtx(this);
    m_stylePalette->componentComplete();
    // a custom theme has a dark and a light scheme: drawn again when the
    // scheme shown changes (the tokens read only the palette)
    // (only when the scheme itself changed: the palette also says
    // paletteChanged when this one does, see SystemPalette::setCtx)
    connect(m_stylePalette, &SystemPalette::paletteChanged, this,
            [this, wasDark = m_stylePalette->isDark()]() mutable {
        const bool dark = m_stylePalette->isDark();
        if (dark == wasDark)
            return;
        wasDark = dark;
        if (m_paletteScheme.isEmpty() && !m_paletteScheme.hasElements())
            return;
        ++m_paletteRevision;
        emit paletteChanged();
    });
    connect(m_colorScheme, &ColorSchemeModel::currentChanged, m_stylePalette, [this]() {
        m_stylePalette->setSource(m_colorScheme->currentScheme());
    });
    connect(m_stylePalette, &SystemPalette::paletteChanged, this,
            [this, wasHighContrast = m_stylePalette->highContrast()]() mutable {
        const bool highContrast = m_stylePalette->highContrast();
        const bool changed = highContrast || wasHighContrast;
        const bool increaseContrastChangedBySystem = highContrast != wasHighContrast && !m_increaseContrast;
        wasHighContrast = highContrast;
        if (increaseContrastChangedBySystem)
            emit increaseContrastChanged();
        if (changed)
            emit contrastPaletteChanged();
    });

    const QUrl homeUrl = QUrl::fromLocalFile(QVLCUserDir( VLC_HOME_DIR ));
    m_dialogFilepath = getSettings()->value( "filedialog-path", homeUrl ).toUrl();

    QString platformName = QGuiApplication::platformName();

    b_hasWayland = platformName.startsWith(QLatin1String("wayland"), Qt::CaseInsensitive);

    /*********************************
     * Create the Systray Management *
     *********************************/
    //postpone systray initialisation to speedup starting time
    QMetaObject::invokeMethod(this, &MainCtx::initSystray, Qt::QueuedConnection);

    /*************************************************************
     * Connect the input manager to the GUI elements it manages  *
     * Beware initSystray did some connects on input manager too *
     *************************************************************/
    /**
     * Connects on nameChanged()
     * Those connects are different because options can impeach them to trigger.
     **/
    /* Main Interface statusbar */
    /* and title of the Main Interface*/
    connect( THEMIM, &PlayerController::inputChanged, this, &MainCtx::onInputChanged );
    connect( THEMIM, &PlayerController::hasVideoOutputChanged, this, &MainCtx::onVOutChanged );

    /* END CONNECTS ON IM */

    /* VideoWidget connects for asynchronous calls */
    connect( this, &MainCtx::askToQuit, THEDP, &DialogsProvider::quit, Qt::QueuedConnection  );

    /** END of CONNECTS**/


    /************
     * Callbacks
     ************/
    libvlc_int_t* libvlc = vlc_object_instance(p_intf);
    var_AddCallback( libvlc, "intf-toggle-fscontrol", IntfShowCB, this );
    var_AddCallback( libvlc, "intf-boss", IntfBossCB, this );
    var_AddCallback( libvlc, "intf-show", IntfRaiseMainCB, this );
#ifdef _WIN32
    connect(this, &MainCtx::settingValueChanged, this, [this](const QString &key) {
        if (key == QLatin1String(historyFilterKey))
            loadHistoryFilter();
    });
    var_AddCallback( libvlc, "win-msg-history-filter", WinMsgHistoryFilterCB, &m_winMsgHistoryFilter );
    /* Files opened from Explorer while VLC was starting (and the files on
     * its command line) reached the playlist before this callback: filter
     * them now, before they are played */
    {
        vlc_playlist_t *playlist = p_intf->p_playlist;
        vlc_playlist_Lock( playlist );
        const size_t count = vlc_playlist_Count( playlist );
        for( size_t i = 0; i < count; ++i )
            vlc::playlist::Media::applyHistoryFilter(
                vlc_playlist_item_GetMedia( vlc_playlist_Get( playlist, i ) ) );
        vlc_playlist_Unlock( playlist );
    }
#endif

    /* Register callback for the intf-popupmenu variable */
    var_AddCallback( libvlc, "intf-popupmenu", PopupMenuCB, p_intf );

    /* VLC opened to play something (a file opened from Explorer) */
    vlc_playlist_t *playlist = vlc_intf_GetMainPlaylist(p_intf->intf);
    vlc_playlist_Lock(playlist);
    const bool has_media = vlc_playlist_Count(playlist) > 0;
    vlc_playlist_Unlock(playlist);

    if( var_InheritBool( p_intf, "qt-privacy-ask") && !has_media )
    {
        /* Not over a file VLC was opened with: the film first, the welcome
         * the next time VLC opens without one */
        //postpone dialog call, as composition might not be ready yet
        QMetaObject::invokeMethod(this, [](){
            THEDP->firstRunDialog();
        }, Qt::QueuedConnection);
    }
    else if (m_medialib)
    {
        /* With a file to play, the library is read a little later: the walk
         * of every folder does not compete with opening the file */
        if (has_media)
            QTimer::singleShot(10000, m_medialib, &MediaLib::reload);
        else
            QMetaObject::invokeMethod(m_medialib, &MediaLib::reload, Qt::QueuedConnection);
    }

    const struct vlc_preparser_cfg cfg = []{
        struct vlc_preparser_cfg cfg{};
        cfg.types = VLC_PREPARSER_TYPE_PARSE;
        cfg.max_parser_threads = 1;
        cfg.timeout = 0;
        cfg.external_process = false;
        return cfg;
    }();
    m_network_preparser = vlc_preparser_New(VLC_OBJECT(libvlc), &cfg);

#ifdef UPDATE_CHECK
    /* Checking for VLC updates */
    if( var_InheritBool( p_intf, "qt-updates-notif" ) &&
        !var_InheritBool( p_intf, "qt-privacy-ask" ) )
    {
        int interval = var_InheritInteger( p_intf, "qt-updates-days" );
        if( QDate::currentDate() >
            getSettings()->value( "updatedate" ).toDate().addDays( interval ) )
        {
            /* check for update at startup */
            getUpdateModel()->checkUpdate();
            getSettings()->setValue( "updatedate", QDate::currentDate() );
        }
    }
#endif

    m_threadRunner = new ThreadRunner();

    m_hotkeyThread = new QThread(this);
    m_hotkeyThread->setObjectName("vlc-qt-hotkeys");
    m_hotkeyContext = new QObject;
    m_hotkeyContext->moveToThread(m_hotkeyThread);
    connect(m_hotkeyThread, &QThread::finished, m_hotkeyContext, &QObject::deleteLater);
    m_hotkeyThread->start();

    /* "Show minor warnings" (verbose is volatile in vlcrc): restore the saved
     * verbosity unless -v/--verbose was given on the command line, before
     * LiveSettings snapshots the initial log options. */
    if (getSettings()->contains(QStringLiteral("redesign/verbose"))
        && var_Type(libvlc, "verbose") == 0)
    {
        const int verbose = std::clamp(getSettings()->value(QStringLiteral("redesign/verbose"), 0).toInt(), 0, 2);
        if (verbose != config_GetInt("verbose"))
        {
            config_PutInt("verbose", verbose);
            if (!p_intf->logInMessages)
                vlc_LogReload(libvlc);
        }
    }

    m_liveSettings = std::make_unique<LiveSettings>(p_intf);

#ifdef Q_OS_MACOS
    // VLC Redesign (issue #282): the display lock Qt older than 6.11.3 keeps
    // after a display asked outside the main thread is given back
    // (mac_integration.hpp). Here: before any window, whatever the
    // compositor. (The launch test runs once without it.)
    if (qgetenv("VLC_REDESIGN_TEST_DISPLAY_LOCK") != "nofix")
        mac_platform::installDisplayLockFix();
#endif

    // VLC Redesign: for the launch tests only (issue #283). On Apple silicon
    // an exception thrown from here ended the program although it is caught
    // just below (the build's AArch64 branch protection: macos-build.sh).
    // Asked to, the interface throws one and says in the log that its catch
    // got it.
    if (qEnvironmentVariableIsSet("VLC_REDESIGN_TEST_EXCEPTIONS"))
    {
        try {
            throwForTheLaunchTest();
        } catch (...) {
            msg_Info(p_intf, "exceptions: a throw in the interface is caught");
        }
    }

    try {
        m_playlistRecoveryAgent = std::make_unique<ModelRecoveryAgent>(settings,
                                                                       QStringLiteral("Playlist"),
                                                                       p_intf->p_mainPlaylistController);
        if (m_playlistRecoveryAgent->state() == ModelRecoveryAgent::State::Usable)
        {
            QMetaObject::invokeMethod(this, [this]() {
                if (m_playlistRecoveryAgent)
                    m_playlistRecoveryAgent->prompt(p_intf);
            }, Qt::QueuedConnection);
        }
        else
        {
            // (the copy that runs holds the recovery file: this is one more
            // window, without a play queue to recover; issue #283)
            m_otherCopyRuns = m_playlistRecoveryAgent->state() == ModelRecoveryAgent::State::HeldByAnotherCopy;
            msg_Dbg(p_intf, "play queue recovery: %s", m_otherCopyRuns ? "kept by the copy that already runs"
                                                                         : "not available");
            m_playlistRecoveryAgent.reset();
        }
    } catch (...) { }

    // VLC Redesign: this copy's place among the copies that run (the first
    // free one; a window beside the first never takes the first's)
    for (int slot = m_otherCopyRuns ? 1 : 0; slot < windowSlots; ++slot)
    {
        auto lock = std::make_unique<QLockFile>(windowSlotFile(slot));
        lock->setStaleLockTime(0);
        if (lock->tryLock())
        {
            m_windowSlotLock = std::move(lock);
            m_windowSlot = slot;
            break;
        }
    }
    msg_Dbg(p_intf, "place among the copies of this program that run: %d", m_windowSlot);

    m_initialEffectiveMainInterfaceMode = getEffectiveMainInterfaceMode();
}

bool MainCtx::systemTransparency() const
{
#ifdef _WIN32
    // Below Windows 11 22H2 the window's backdrop itself follows the system's
    // transparency effects, as they change (hasAcrylicSurface): nothing to add.
    if (QOperatingSystemVersion::current()
        < QOperatingSystemVersion(QOperatingSystemVersion::Windows, 10, 0, 22621))
        return true;
    // From 22H2 on the window has the system's backdrop whatever they say:
    // Settings > Personalization > Colors of Windows, read when first asked
    // and kept (the look that asks follows the next start).
    static const bool on = QSettings(QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\"
                                                    "CurrentVersion\\Themes\\Personalize"),
                                     QSettings::NativeFormat)
                               .value(QStringLiteral("EnableTransparency"), 1).toInt() != 0;
    return on;
#else
    return true;
#endif
}

void MainCtx::leaveWindowSlot()
{
    m_windowSlotLock.reset();
    m_windowSlot = -1;
}

bool MainCtx::otherWindowsOpen() const
{
    for (int slot = 0; slot < windowSlots; ++slot)
    {
        if (slot == m_windowSlot)
            continue;
        // (no file: no copy there. A file: taken and given back at once
        // when no copy that runs holds it)
        const QString file = windowSlotFile(slot);
        if (!QFileInfo::exists(file))
            continue;
        QLockFile probe(file);
        probe.setStaleLockTime(0);
        if (probe.tryLock())
        {
            probe.unlock();
            continue;
        }
        if (probe.error() != QLockFile::LockFailedError)
            continue;
        // (the file of a copy that crashed, whose process number this very
        // process has now: not another window)
        qint64 pid = 0;
        QString host, program;
        // (and only when it could be removed: a copy in another sandbox may
        // run under the same number, and holds its file)
        if (probe.getLockInfo(&pid, &host, &program) && pid == QCoreApplication::applicationPid()
            && probe.removeStaleLockFile())
            continue;
        return true;
    }
    return false;
}

MainCtx::~MainCtx()
{
    /* closed properly: the theme's rules did not stop it. Its mark goes,
     * and the bad ends counted before it are none again. */
    m_paletteGuardTimer.stop();
    m_paletteGuardArmed = false;
    m_paletteGuardMark.reset();
    if (!m_paletteRulesOff && m_paletteGuardBase != 0)
    {
        getSettings()->setValue(QStringLiteral("redesign/theme-guard"), 0);
        getSettings()->sync();
    }

    /* no meter any more: the volume's message on the video again */
    var_SetBool(VLC_OBJECT(vlc_object_instance(p_intf)), "intf-volume-meter", false);
    /* nor the feedback of the keys: the core's messages, at once */
    var_SetInteger(VLC_OBJECT(vlc_object_instance(p_intf)), "intf-key-feedback", 0);
    var_DelCallback(VLC_OBJECT(vlc_object_instance(p_intf)), "intf-key-feedback-text", KeyFeedbackTextCB, this);

    /* The hotkeys left are dropped; an action still running ends first (as
     * the callbacks it may call go below) */
    m_hotkeysClosed->store(true);
    m_hotkeyThread->quit();
    if (!m_hotkeyThread->wait(QDeadlineTimer(3000)))
    {
        /* it waits for something that waits for this thread: not destroyed
         * running, but when it ends (its context goes with it); no hotkey
         * runs after this one, the interface is gone by then */
        msg_Warn(p_intf, "hotkey action still running at exit");
        m_hotkeyThread->setParent(nullptr);
        connect(m_hotkeyThread, &QThread::finished, m_hotkeyThread, &QObject::deleteLater);
    }

    /* an interface still starting or stopping ends first */
    m_liveSettings.reset();

    /* Save states */

    m_threadRunner->destroy();

    settings->beginGroup("MainWindow");
    settings->setValue( "ShowRemainingTime", m_showRemainingTime );

    /* Save playlist state */
    settings->setValue( "playqueue-panel-docked", m_playqueuePanel->m_docked );
    settings->setValue( "playqueue-panel-visible", m_playqueuePanel->m_visible );
    settings->setValue( "playqueue-panel-width", QString::number( m_playqueuePanel->m_width ) );

    settings->setValue( "navigation-panel-visible", m_navigationPanel->m_visible );
    settings->setValue( "navigation-panel-width", QString::number( m_navigationPanel->m_width ) );

    settings->setValue( "player-playlist-width", QString::number( m_playerPlaylistWidth ) );
    settings->setValue( "artist-albums-width", QString::number( m_artistAlbumsWidth ) );

    settings->setValue( "grid-view", m_gridView );
    settings->setValue( "grid-size", m_gridSize );
    settings->setValue( "folder-details", m_folderDetails );
    settings->setValue( "grouping", m_grouping );

    settings->setValue( "color-scheme-index", m_colorScheme->currentIndex() );

    settings->setValue( "album-sections", m_albumSections );

    settings->setValue( "lyrics-mode", m_lyricsMode );

    /* Save the stackCentralW sizes */
    settings->endGroup();

    if( var_InheritBool( p_intf, "save-recentplay" ) )
        getSettings()->setValue( "filedialog-path", m_dialogFilepath );
    else
        getSettings()->remove( "filedialog-path" );

    /* Unregister callbacks */
    libvlc_int_t* libvlc = vlc_object_instance(p_intf);
    var_DelCallback( libvlc, "intf-boss", IntfBossCB, this );
    var_DelCallback( libvlc, "intf-show", IntfRaiseMainCB, this );
#ifdef _WIN32
    var_DelCallback( libvlc, "win-msg-history-filter", WinMsgHistoryFilterCB, &m_winMsgHistoryFilter );
#endif
    var_DelCallback( libvlc, "intf-toggle-fscontrol", IntfShowCB, this );
    var_DelCallback( libvlc, "intf-popupmenu", PopupMenuCB, p_intf );

    MediaLib::killInstance();
    m_medialib = nullptr;

    if (m_network_preparser)
        vlc_preparser_Delete(m_network_preparser);

    p_intf->p_mi = NULL;
}

bool MainCtx::increaseContrast() const
{
    return m_increaseContrast || (m_stylePalette && m_stylePalette->highContrast());
}

bool MainCtx::hasVLM() const {
#ifdef ENABLE_VLM
    return true;
#else
    return false;
#endif
}

bool MainCtx::useClientSideDecoration() const
{
    //don't show CSD when interface is fullscreen
    return !m_windowTitlebar;
}

bool MainCtx::hasFirstrun() const {
    return var_InheritBool(p_intf,  "qt-privacy-ask" );
}

namespace {
const char keyPrivacyAsked[] = "redesign/privacy-asked";
}

bool MainCtx::onlineChoicesPending() const
{
    return var_InheritBool(p_intf, "qt-privacy-ask")
        && !getSettings()->value(keyPrivacyAsked, false).toBool();
}

void MainCtx::setOnlineChoicesMade()
{
    getSettings()->setValue(keyPrivacyAsked, true);
    getSettings()->sync();
}

// The answers of the installer's Privacy page (extras/juxtopposed/installer/
// vlc-redesign.iss): a file next to vlcrc that the installer writes rather
// than the settings themselves, which a new install doesn't have yet (vlc.exe
// fills an empty profile with the settings of the copy started last). Put
// into the settings once, then gone: the settings change in Settings after.
//   [privacy]
//   update-check=true|false      (redesign-update-check, absent: as it is)
//   subtitle-search=true|false   (SubtitlePreferences' auto-search)
//   [interface]
//   right-to-left=true|false     (redesign/right-to-left: the layout)
void MainCtx::applySetupChoices()
{
    char *dir = config_GetUserDir(VLC_CONFIG_DIR);
    if (dir == nullptr)
        return;
    const QString path = QDir(QString::fromUtf8(dir)).filePath(QStringLiteral("setup-choices.ini"));
    free(dir);
    if (!QFileInfo::exists(path))
        return;
    {
        QSettings choices(path, QSettings::IniFormat);
        const QVariant updateCheck = choices.value(QStringLiteral("privacy/update-check"));
        const QVariant subtitleSearch = choices.value(QStringLiteral("privacy/subtitle-search"));
        if (updateCheck.isValid())
        {
            config_PutInt("redesign-update-check", updateCheck.toBool() ? 1 : 0);
            config_SaveConfigFile(p_intf);
        }
        if (subtitleSearch.isValid())
            getSettings()->setValue(QStringLiteral("redesign/subtitle-auto-search"), subtitleSearch.toBool());
        const QVariant rightToLeft = choices.value(QStringLiteral("interface/right-to-left"));
        if (rightToLeft.isValid())
            getSettings()->setValue(QStringLiteral("redesign/right-to-left"), rightToLeft.toBool());
        // the subtitle language of Setup's Languages page: the default one,
        // the second one and the rest as they were
        const QString subtitles = choices.value(QStringLiteral("subtitles/language")).toString();
        if (!SubtitlePreferences::normalize(subtitles).isEmpty())
        {
            SubtitlePreferences preferences(p_intf);
            preferences.set(subtitles, preferences.secondary(), preferences.autoSearch(), preferences.showBoth());
            msg_Dbg(p_intf, "setup choices: subtitles in %s", qtu(subtitles));
        }
        msg_Dbg(p_intf, "setup choices: update check %s, online subtitles %s",
                updateCheck.isValid() ? (updateCheck.toBool() ? "on" : "off") : "as it was",
                subtitleSearch.isValid() ? (subtitleSearch.toBool() ? "on" : "off") : "as it was");
    }
    getSettings()->setValue(keyPrivacyAsked, true);
    // (setOnlineChoicesMade, judged by this write): the file stays until
    // the settings it gave are written
    if (syncSettings(getSettings()) && !QFile::remove(path))
        msg_Warn(p_intf, "setup choices: %s could not be removed", qtu(QDir::toNativeSeparators(path)));
}

void MainCtx::setUseGlobalShortcuts( bool useShortcuts )
{
    const bool before = getUseGlobalShortcuts();
    m_useGlobalShortcuts = useShortcuts;
    if (getUseGlobalShortcuts() != before)
        emit useGlobalShortcutsChanged(!before);
}

void MainCtx::holdGlobalShortcuts(QObject *holder, bool hold)
{
    const bool before = getUseGlobalShortcuts();
    // (one destroyed while it held is an empty entry by now)
    m_shortcutHolders.removeIf([holder](const QPointer<QObject> &h) { return !h || h == holder; });
    if (hold && holder)
    {
        m_shortcutHolders.append(holder);
        connect(holder, &QObject::destroyed, this, &MainCtx::releaseGlobalShortcuts, Qt::UniqueConnection);
    }
    if (getUseGlobalShortcuts() != before)
        emit useGlobalShortcutsChanged(!before);
}

bool MainCtx::pressHeldOutside(QQuickItem *item, const QPointF &scenePos) const
{
    const QQuickWindow *const window = item ? item->window() : nullptr;
    if (!window)
        return false;
    const QQuickItem *const holder = window->mouseGrabberItem();
    if (!holder || holder == item || item->isAncestorOf(holder))
        return false;
    // The one that took this press lies at it. A holder elsewhere is left
    // from a press whose release never came (a window opened meanwhile).
    return holder->contains(holder->mapFromScene(scenePos));
}

void MainCtx::setWindowSuportExtendedFrame(bool support) {
    if (m_windowSuportExtendedFrame == support)
        return;
    m_windowSuportExtendedFrame = support;
    emit windowSuportExtendedFrameChanged();
}

void MainCtx::setWindowExtendedMargin(unsigned int margin) {
    if (margin == m_windowExtendedMargin)
        return;
    m_windowExtendedMargin = margin;
    emit windowExtendedMarginChanged(margin);
}

/*****************************
 *   Main UI handling        *
 *****************************/

void MainCtx::loadPrefs(const bool callSignals)
{
    const auto loadFromVLCOption = [this, callSignals](auto &variable, const char *name
            , const std::function<void(MainCtx *)> signal)
    {
        using variableType = std::remove_reference_t<decltype(variable)>;

        const auto value =  loadVLCOption<variableType>(VLC_OBJECT(p_intf), name);
        if (value == variable)
            return;

        variable = value;
        if (callSignals && signal)
            signal(this);
    };

    /* Are we in the enhanced always-video mode or not ? At the start and
     * when the option changes only: reloading the preferences (every save
     * of the settings) must not show a UI hidden with Ctrl+H again */
    const bool minimalOption = m_minimalViewOption;
    loadFromVLCOption(m_minimalViewOption, "qt-minimal-view", nullptr);
    if (!callSignals || m_minimalViewOption != minimalOption)
        setMinimalView(m_minimalViewOption);

    loadFromVLCOption(m_bgCone, "qt-bgcone", &MainCtx::bgConeToggled);

    /* Should the UI stays on top of other windows */
    loadFromVLCOption(b_interfaceOnTop, "video-on-top", [this](MainCtx *)
    {
        emit interfaceAlwaysOnTopChanged(b_interfaceOnTop);
    });

    loadFromVLCOption(m_hasToolbarMenu, "qt-menubar", &MainCtx::hasToolbarMenuChanged);

    loadFromVLCOption(m_windowTitlebar, "qt-titlebar" , &MainCtx::useClientSideDecorationChanged);

    loadFromVLCOption(m_smoothScroll, "qt-smooth-scrolling", &MainCtx::smoothScrollChanged);

    loadFromVLCOption(m_maxVolume, "qt-max-volume", &MainCtx::maxVolumeChanged);

    loadFromVLCOption(m_pinVideoControls, "qt-pin-controls", &MainCtx::pinVideoControlsChanged);

    loadFromVLCOption(m_seekThumbnail, "qt-seek-thumbnail", &MainCtx::seekThumbnailChanged);
    loadFromVLCOption(m_seekSubtitleCues, "qt-seek-subtitle-cues", &MainCtx::seekSubtitleCuesChanged);
    loadFromVLCOption(m_seekTimeScale, "qt-seek-time-scale", &MainCtx::seekTimeScaleChanged);

    loadFromVLCOption(m_pinOpacity, "qt-fs-opacity", &MainCtx::pinOpacityChanged);

    loadFromVLCOption(m_safeArea, "qt-safe-area", &MainCtx::safeAreaChanged);

    loadFromVLCOption(m_mouseHideTimeout, "mouse-hide-timeout", &MainCtx::mouseHideTimeoutChanged);
    loadFromVLCOption(m_fsSensitivity, "qt-fs-sensitivity", &MainCtx::fsSensitivityChanged);
    loadFromVLCOption(m_fullscreenControls, "qt-fs-controller", &MainCtx::fullscreenControlsChanged);
    loadFromVLCOption(m_fullscreenEdgeBars, "qt-fs-edge-bars", &MainCtx::fullscreenEdgeBarsChanged);
    loadFromVLCOption(m_fsShortcutFeedback, "qt-fs-shortcut-feedback", &MainCtx::fsShortcutFeedbackChanged);
    loadFromVLCOption(m_playlistTree, "playlist-tree", &MainCtx::playlistTreeChanged);
    loadFromVLCOption(m_showErrorDialogs, "qt-error-dialogs", &MainCtx::showErrorDialogsChanged);

    /* The window of the interface follows these at once (the file name in
     * its title, its opacity); the tray icon shows or goes when its option
     * changes (at the start: initSystray) */
    loadFromVLCOption(m_nameInTitle, "qt-name-in-title", &MainCtx::nameInTitleChanged);
    loadFromVLCOption(m_windowOpacity, "qt-opacity", &MainCtx::windowOpacityChanged);
    loadFromVLCOption(m_systrayOption, "qt-system-tray", &MainCtx::updateSystray);

#ifdef _WIN32
    /* "Process priority" of the settings (-2 idle ... 2 high); while normal,
     * "Give VLC real-time priority" (high-priority) raises it above normal,
     * as VLC does when it is given on its command line (VLC reads it before
     * its settings: never from them) */
    {
        static const DWORD classes[] = { IDLE_PRIORITY_CLASS, BELOW_NORMAL_PRIORITY_CLASS,
                                         NORMAL_PRIORITY_CLASS, ABOVE_NORMAL_PRIORITY_CLASS,
                                         HIGH_PRIORITY_CLASS };
        static int applied = 0;
        int priority = std::clamp( getSettings()->value( "redesign/process-priority", 0 ).toInt(), -2, 2 );
        if( priority == 0 && var_InheritBool( p_intf, "high-priority" ) )
            priority = 1;
        if( priority != applied )
        {
            SetPriorityClass( GetCurrentProcess(), classes[priority + 2] );
            applied = priority;
        }
    }
#elif defined(Q_OS_MACOS)
    /* the same on macOS: the background state of Darwin, or an activity that
     * keeps VLC at full speed (mac_integration.mm) */
    mac_platform::setProcessPriority( getSettings()->value( "redesign/process-priority", 0 ).toInt() );
#endif

    /* "Always show the player bar" of the settings: on unless turned off, so
     * the queue and Play are there before anything plays (#124) */
    const bool alwaysShowPlayerBar = getSettings()->value( "redesign/always-show-player-bar", true ).toBool();
    if( alwaysShowPlayerBar != m_alwaysShowPlayerBar )
    {
        m_alwaysShowPlayerBar = alwaysShowPlayerBar;
        if( callSignals )
            emit alwaysShowPlayerBarChanged();
    }

    /* "Translucent sidebar" of the settings (discussion #285) */
    const bool glassSidebar = getSettings()->value( "redesign/glass-sidebar", false ).toBool();
    if( glassSidebar != m_glassSidebar )
    {
        m_glassSidebar = glassSidebar;
        if( callSignals )
            emit glassSidebarChanged();
    }

    /* "Choose pictures for artists" of the settings (discussion #290): the
     * menu's actions (QML) and the pictures themselves (the lists of artists) */
    const bool artistPictures = getSettings()->value( "redesign/artist-pictures", false ).toBool();
    if( artistPictures != m_artistPictures )
    {
        m_artistPictures = artistPictures;
        MLArtistModel::showChosenPictures( artistPictures );
        if( callSignals )
            emit artistPicturesChanged();
    }

    /* "Increase text contrast" of the settings */
    const bool increaseContrast = getSettings()->value( "redesign/increase-contrast", false ).toBool();
    if( increaseContrast != m_increaseContrast )
    {
        m_increaseContrast = increaseContrast;
        if( callSignals )
            emit increaseContrastChanged();
    }

    /* "Volume indicator" of the settings: 0 by the direction of the
     * language, 1 right side, 2 left side, 3 top right, 4 top left */
    const int volumeMeter = std::clamp( getSettings()->value( "redesign/volume-meter-position", 0 ).toInt(), 0, 4 );
    if( volumeMeter != m_volumeMeterPosition )
    {
        m_volumeMeterPosition = volumeMeter;
        if( callSignals )
            emit volumeMeterPositionChanged();
    }

    /* "Double click on the video" of the settings: "0" nothing, "1" toggle
     * fullscreen, else the option of an action of VLC (#366). The property
     * stays what it was: 1 for fullscreen, 0 for anything else */
    const QByteArray doubleStored = getSettings()->value( "redesign/double-click-action", 1 ).toString().toLatin1();
    const std::string_view doubleValue( doubleStored.constData(), size_t( doubleStored.size() ) );
    const int doubleClick = vlc::mouseactions::doubleClickTogglesFullscreen( doubleValue ) ? 1 : 0;
    if( doubleClick != m_doubleClickAction )
    {
        m_doubleClickAction = doubleClick;
        if( callSignals )
            emit doubleClickActionChanged();
    }
    /* "Border around the video" (pixels) and "Hide the border with the
     * controls" of the settings (discussion #285) */
    const int videoFrame = qBound( 0, getSettings()->value( "redesign/video-frame-size", 1 ).toInt(), 40 );
    const bool videoFrameAutoHide = getSettings()->value( "redesign/video-frame-autohide", false ).toBool();
    if( videoFrame != m_videoFrame || videoFrameAutoHide != m_videoFrameAutoHide )
    {
        m_videoFrame = videoFrame;
        m_videoFrameAutoHide = videoFrameAutoHide;
        if( callSignals )
            emit videoFrameChanged();
    }
    /* "Move the window by dragging the video" of the settings (discussion #285) */
    const bool videoDragWindow = getSettings()->value( "redesign/video-drag-window", false ).toBool();
    if( videoDragWindow != m_videoDragWindow )
    {
        m_videoDragWindow = videoDragWindow;
        if( callSignals )
            emit videoDragWindowChanged();
    }
    /* "Show the location of the file instead of its title" (#406) */
    const bool titleLocation = getSettings()->value( "redesign/title-location", false ).toBool();
    if( titleLocation != m_titleLocation )
    {
        m_titleLocation = titleLocation;
        if( callSignals )
            emit titleLocationChanged();
    }
    /* "Change the volume with a pinch" of the settings (discussion #297) */
    const bool volumePinch = getSettings()->value( "redesign/volume-pinch", false ).toBool();
    if( volumePinch != m_volumePinch )
    {
        m_volumePinch = volumePinch;
        if( callSignals )
            emit volumePinchChanged();
    }
    {
        /* The core reads the policy from a variable of libvlc, a copy of the
         * option made when VLC starts (libvlc.c), or the value of the command
         * line. A change of the option (the settings, a profile) is told to
         * that variable, so that it applies to the video that is playing;
         * the first read tells nothing, and a command-line value stays. The
         * interface reads the variable too: the core's own pause never runs
         * beside the action of a click */
        libvlc_int_t *libvlc = vlc_object_instance( p_intf );
        char *option = config_GetPsz( "mouse-pause-policy" );
        const QByteArray optionPolicy( option ? option : "auto" );
        free( option );
        if( m_clickPolicyRead && optionPolicy != m_clickPolicyOption )
            var_SetString( libvlc, "mouse-pause-policy", optionPolicy.constData() );
        m_clickPolicyRead = true;
        m_clickPolicyOption = optionPolicy;
        char *policy = var_InheritString( libvlc, "mouse-pause-policy" );
        const bool clickPauses = !policy || strcmp( policy, "disabled" ) != 0;
        free( policy );
        if( clickPauses != m_clickPauses )
        {
            m_clickPauses = clickPauses;
            if( callSignals )
                emit clickPausesChanged();
        }
    }
    /* The actions of a click, a double click and a middle click on the
     * video (#366, #367): an option that names an action VLC has, else none */
    {
        const auto action = []( const QString &option ) {
            return vlc_actions_get_id( option.toLatin1().constData() ) != ACTIONID_NONE ? option : QString();
        };
        // (the single click's while VLC's own pause is off for it, as the
        // settings write the two together; not the pause itself, which is
        // the row's Play / Pause and never stored as an action)
        const QString clickStored = getSettings()->value( "redesign/click-action" ).toString();
        const QString click = ( m_clickPauses || clickStored == QLatin1String( "key-play-pause" ) )
                            ? QString() : action( clickStored );
        const std::string_view doubleName = vlc::mouseactions::doubleClickActionName( doubleValue );
        const QString doubleAction = action( QString::fromLatin1( doubleName.data(), qsizetype( doubleName.size() ) ) );
        const QString middle = action( getSettings()->value( "redesign/middle-click-action" ).toString() );
        if( click != m_mouseClickAction || doubleAction != m_mouseDoubleClickAction
            || middle != m_mouseMiddleClickAction )
        {
            m_mouseClickAction = click;
            m_mouseDoubleClickAction = doubleAction;
            m_mouseMiddleClickAction = middle;
            if( callSignals )
                emit mouseActionsChanged();
        }
    }

    /* "Never remember items matching" of the settings */
    loadHistoryFilter();

    /* "Interface size" of the settings: Automatic (0, the size found for
     * the screen), or a percentage of the design's size. The one setting of
     * the scale: the factor an older version kept (always, 1 when it was
     * never changed) becomes the nearest choice, once. */
    int interfaceSize;
    if (getSettings()->contains( "redesign/interface-size" ))
        interfaceSize = getSettings()->value( "redesign/interface-size", 0 ).toInt();
    else
    {
        const double kept = getSettings()->value( "MainWindow/interface-scale", 1.0 ).toDouble();
        interfaceSize = std::fabs( kept - 1.0 ) < 0.005 ? 0 : ScreenFit::nearestInterfaceSize( kept * 100. );
        getSettings()->setValue( "redesign/interface-size", interfaceSize );
    }
    if (interfaceSize != 0)
        interfaceSize = ScreenFit::nearestInterfaceSize( interfaceSize );
    const bool sizeChanged = interfaceSize != m_interfaceSize;
    m_interfaceSize = interfaceSize;
    /* (--qt-interface-scale on the command line: that factor, as it is) */
    const auto forcedScaleFactor = var_InheritFloat(p_intf, "qt-interface-scale");
    m_interfaceScaleForced = forcedScaleFactor != -1 && !m_interfaceScaleDismissed;
    if (m_interfaceScaleForced)
        m_intfUserScaleFactor = forcedScaleFactor;
    updateIntfScaleFactor();
    if (sizeChanged && callSignals)
        emit interfaceSizeChanged();
}

void MainCtx::loadHistoryFilter()
{
    const QRegularExpression filter(getSettings()->value(QLatin1String(historyFilterKey)).toString(),
                                    QRegularExpression::CaseInsensitiveOption);
#ifdef _WIN32
    {
        const std::lock_guard lock(m_winMsgHistoryFilter.mutex);
        if (m_winMsgHistoryFilter.expression == filter)
            return;

        // Compile on the interface thread before win_msg can use it.
        filter.optimize();
        m_winMsgHistoryFilter.expression = filter;
    }
#endif
    vlc::playlist::Media::setHistoryFilter(filter);
}

void MainCtx::loadFromSettingsImpl(const bool callSignals)
{
    const auto loadFromSettings = [this, callSignals](auto &variable, const char *name
            , const auto defaultValue, auto obj,  auto signal)
    {
        using variableType = std::remove_reference_t<decltype(variable)>;

        const auto value = getSettings()->value(name, defaultValue).template value<variableType>();
        if (value == variable)
            return;

        variable = value;
        if (obj && callSignals && signal)
            (obj->*signal)(variable);
    };

    loadFromSettings(m_playqueuePanel->m_docked, "MainWindow/playqueue-panel-docked", true, m_playqueuePanel, &SidePanelCtx::dockedChanged);
    loadFromSettings(m_playqueuePanel->m_visible, "MainWindow/playqueue-panel-visible", false, m_playqueuePanel, &SidePanelCtx::visibleChanged);
    loadFromSettings(m_playqueuePanel->m_width, "MainWindow/playqueue-panel-width", 120, m_playqueuePanel, &SidePanelCtx::widthChanged);

    loadFromSettings(m_navigationPanel->m_visible, "MainWindow/navigation-panel-visible", true, m_navigationPanel, &SidePanelCtx::visibleChanged);
    loadFromSettings(m_navigationPanel->m_width, "MainWindow/navigation-panel-width", 120, m_navigationPanel, &SidePanelCtx::widthChanged);

    loadFromSettings(m_playerPlaylistWidth, "MainWindow/player-playlist-width", 120, this, &MainCtx::playerPlaylistWidthChanged);
    loadFromSettings(m_artistAlbumsWidth, "MainWindow/artist-albums-width", 120, this,  &MainCtx::artistAlbumsWidthChanged);

    loadFromSettings(m_gridView, "MainWindow/grid-view", true, this, &MainCtx::gridViewChanged);
    {
        // (anything else in the file: the design's size)
        bool isNumber = false;
        const int size = getSettings()->value("MainWindow/grid-size", 1).toInt(&isNumber);
        m_gridSize = isNumber && size >= 0 && size <= 2 ? size : 1;
        emit gridSizeChanged(m_gridSize);
    }
    loadFromSettings(m_folderDetails, "MainWindow/folder-details", false, this, &MainCtx::folderDetailsChanged);

    loadFromSettings(m_grouping, "MainWindow/grouping", GROUPING_NONE, this, &MainCtx::groupingChanged);

    loadFromSettings(m_showRemainingTime, "MainWindow/ShowRemainingTime", false, this, &MainCtx::showRemainingTimeChanged);

    loadFromSettings(m_albumSections, "MainWindow/album-sections", true, this, &MainCtx::albumSectionsChanged);

    loadFromSettings(m_lyricsMode, "MainWindow/lyrics-mode", true, this, &MainCtx::lyricsModeChanged);

    const auto colorSchemeIndex = getSettings()->value( "MainWindow/color-scheme-index", 0 ).toInt();
    m_colorScheme->setCurrentIndex(colorSchemeIndex);

    // VLC Redesign: the palette of the surfaces and texts
    restorePalette();

    // Reset clears QSettings directly, bypassing setSettingValue().
    if (callSignals)
    {
        emit settingValueChanged(QStringLiteral("redesign/accent"));
        emit settingValueChanged(QStringLiteral("MainWindow/sidebar-order"));
        emit settingValueChanged(QStringLiteral("MainWindow/sidebar-hidden"));
        emit settingValueChanged(QStringLiteral("MainWindow/sidebar-pins"));
        emit settingValueChanged(QStringLiteral("redesign/folders-select-on-click"));
        emit settingValueChanged(QStringLiteral("redesign/iptv-refresh"));
        emit settingValueChanged(QStringLiteral("redesign/subtitle-primary"));
    }
}

void MainCtx::reloadPrefs()
{
    loadPrefs(true);
    /* the log, the interfaces started with VLC, the hotkeys, the speed */
    if (m_liveSettings)
        m_liveSettings->reload();
}

void MainCtx::applyPlayOrder()
{
    using vlc::playlist::PlaylistController;
    if (!p_intf || !p_intf->p_mainPlaylistController)
        return;
    PlaylistController *playlist = p_intf->p_mainPlaylistController;
    // as the core reads the options at the start (libvlc.c)
    playlist->setRandom(config_GetInt("random") != 0);
    playlist->setRepeatMode(config_GetInt("repeat") ? PlaylistController::PLAYBACK_REPEAT_CURRENT
                            : config_GetInt("loop") ? PlaylistController::PLAYBACK_REPEAT_ALL
                                                    : PlaylistController::PLAYBACK_REPEAT_NONE);
    playlist->setMediaStopAction(config_GetInt("play-and-exit") ? PlaylistController::MEDIA_STOPPED_EXIT
                                 : config_GetInt("play-and-stop") ? PlaylistController::MEDIA_STOPPED_STOP
                                                                  : PlaylistController::MEDIA_STOPPED_CONTINUE);
}

void MainCtx::onInputChanged( bool hasInput )
{
    // (the small window of "Picture in Picture" is in front already, and
    // leaves the keyboard to the application that is worked in)
    if( hasInput == false || m_floatingPip )
        return;
    int autoRaise = var_InheritInteger( p_intf, "qt-auto-raise" );
    if ( autoRaise == MainCtx::RAISE_NEVER )
        return;
    if( THEMIM->hasVideoOutput() == true )
    {
        if( ( autoRaise & MainCtx::RAISE_VIDEO ) == 0 )
            return;
    }
    else if ( ( autoRaise & MainCtx::RAISE_AUDIO ) == 0 )
        return;
    emit askRaise();
}

void MainCtx::onVOutChanged( bool video )
{
    int autoRaise = var_InheritInteger( p_intf, "qt-auto-raise" );
    if ( video && !m_floatingPip && ( autoRaise & MainCtx::RAISE_VIDEO ) )
        emit askRaise();
}

#ifdef KeyPress
#undef KeyPress
#endif
void MainCtx::sendHotkey(Qt::Key key , Qt::KeyboardModifiers modifiers, bool autoRepeat)
{
    QKeyEvent event(QEvent::KeyPress, key, modifiers );
    int vlckey = qtEventToVLCKey(&event);
    if (char *name = vlc_keycode2str(vlckey, false))
    {
        msg_Dbg(p_intf, "key to the hotkeys: %s (0x%x)%s", name, static_cast<unsigned>(vlckey),
                autoRepeat ? " (repeat)" : "");
        free(name);
    }
    // the player knows the key it saw went to the hotkeys (PlayerView.qml)
    ++m_hotkeySerial;
    // A key held down switches once: its repeats switched the fullscreen
    // (the sound, the loop...) back and forth, to end where chance left it.
    // The keys that step (volume, seek, speed, delays) keep their repeats
    if (autoRepeat && isSwitchHotkey(vlckey))
        return;
    if (m_shortcutFeedbackActive)
        giveShortcutFeedback(vlckey);
    // Play/Pause (Space) while nothing plays: the queue starts, as with the
    // Play button and in VLC 3. The core's action only pauses or resumes a
    // media that plays, so it did nothing after Stop (#124)
    PlayerController *player = p_intf->p_mainPlayerController;
    PlaylistController *playlist = p_intf->p_mainPlaylistController;
    if (player && playlist && !player->isStarted()
        && (isHotkeyOf("play-pause", vlckey) || isHotkeyOf("play", vlckey)))
    {
        playlist->togglePlayPause();
        return;
    }
    postHotkey(vlckey);
}

bool MainCtx::isSwitchHotkey(int vlcKey) const
{
    // the actions that a second press undoes or moves on from
    static const char *const actions[] = {
        "toggle-fullscreen", "play-pause", "vol-mute", "loop", "random",
        "record", "subtitle-toggle", "deinterlace", "toggle-autoscale",
        "wallpaper", "intf-show", "projection-toggle",
        "snapshot", // (one picture per press, not one per repeat)
        "subtitle-control-secondary", "disc-menu", "intf-boss",
        "subsync-markaudio", "subsync-marksub", // (the moment of the press)
    };
    return std::any_of(std::begin(actions), std::end(actions),
                       [this, vlcKey](const char *action) { return isHotkeyOf(action, vlcKey); });
}

bool MainCtx::isHotkeyOf(const char *action, int vlcKey) const
{
    uint_fast32_t *keycodes = nullptr;
    const size_t count = vlc_actions_get_keycodes(p_intf, action, false, &keycodes);
    const bool bound = count && std::find(keycodes, keycodes + count,
                                          static_cast<uint_fast32_t>(vlcKey)) != keycodes + count;
    free(keycodes);
    return bound;
}

void MainCtx::setShortcutFeedbackActive(bool active)
{
    if (active == m_shortcutFeedbackActive)
        return;
    m_shortcutFeedbackActive = active;
    m_seekSum.reset();
    // out of full screen: the core's messages on the video again at once
    if (!active)
        var_SetInteger(vlc_object_instance(p_intf), "intf-key-feedback", 0);
    emit shortcutFeedbackActiveChanged();
}

int MainCtx::shortcutKindOf(const QString &action) const
{
    const int kind = shortcutfeedback::kindOf(action.toStdString());
    // the arrows turn a 360 degrees video (VLC's player): the picture shows
    // it, the controls show as before
    if (action.startsWith(QLatin1String("nav-")) && kind != shortcutfeedback::Controls)
    {
        PlayerController *player = p_intf->p_mainPlayerController;
        const SharedVOutThread vout = player ? player->getVout() : SharedVOutThread();
        if (vout && var_GetBool(vout.get(), "viewpoint-changeable"))
            return shortcutfeedback::Controls;
    }
    return kind;
}

int MainCtx::shortcutKind(Qt::Key key, Qt::KeyboardModifiers modifiers) const
{
    QKeyEvent event(QEvent::KeyPress, key, modifiers);
    return shortcutKindOf(vlcKeyAction(VLC_OBJECT(p_intf), qtEventToVLCKey(&event)));
}

QString MainCtx::shortcutRateText(double rate) const
{
    return qfu(shortcutfeedback::rateText(rate).c_str());
}

void MainCtx::giveShortcutFeedback(int vlcKey)
{
    giveActionFeedback(vlcKeyAction(VLC_OBJECT(p_intf), vlcKey));
}

void MainCtx::giveActionFeedback(const QString &action)
{
    using namespace shortcutfeedback;
    const int kind = shortcutKindOf(action);
    // the controls (as before), or the volume: the window's meter shows it
    // (VolumeMeter.qml; the core has no message for it with the meter)
    if (kind == None || kind == Controls || kind == Volume)
    {
        m_seekSum.reset();
        return;
    }

    QString text;
    PlayerController *player = p_intf->p_mainPlayerController;
    if (kind == Seek)
    {
        const int64_t sizes[4] = { var_InheritInteger(p_intf, "extrashort-jump-size"),
                                   var_InheritInteger(p_intf, "short-jump-size"),
                                   var_InheritInteger(p_intf, "medium-jump-size"),
                                   var_InheritInteger(p_intf, "long-jump-size") };
        // (a live stream doesn't jump: the time only)
        const int64_t seconds = player && player->isSeekable()
                                ? jumpSeconds(action.toStdString(), sizes) : 0;
        if (seconds != 0)
        {
            // how far the jumps really go (within the media), not the sum of
            // the keys: at 0:05, three jumps back say -5 s, not -30 s
            // (no time known yet: the sum of the keys, as nothing else is)
            const VLCTime time = player->getTime();
            const VLCDuration length = player->getLength();
            const int64_t nowMs = MS_FROM_VLC_TICK(vlc_tick_now());
            const int64_t sum = time.valid()
                ? m_seekSum.add(seconds, nowMs, time.asMilliseconds(),
                                length.valid() ? length.asMilliseconds() : 0)
                : m_seekSum.add(seconds, nowMs);
            /* xgettext: The step of a jump in seconds shown in full screen
             * ("+10 s"); a minute and more are written 1:10 */
            // xgettext:no-c-format
            const QString format = qtr("%1 s");
            text = qfu(stepText(sum, format.toStdString()).c_str());
        }
        else
            m_seekSum.reset();
    }
    else
    {
        m_seekSum.reset();
        // the action's name in the shortcuts, until (or without) the core's
        // message for it
        if (kind == Frame || kind == Message)
        {
            const QByteArray option = QByteArrayLiteral("key-") + action.toLatin1();
            const module_config_t *item = config_FindConfig(option.constData());
            if (item && item->psz_text)
                text = qfut(item->psz_text);
        }
    }

    /* The core draws none of its messages on the video for a moment
     * (src/player/osd.c): the feedback is the one message. Set before the
     * key goes (its action may run at once in the hotkeys' thread). */
    var_SetInteger(vlc_object_instance(p_intf), "intf-key-feedback",
                   vlc_tick_now() + VLC_TICK_FROM_MS(feedbackMs));
    emit shortcutFeedback(kind, action, text);
}

double MainCtx::windowLuminance(QQuickWindow *window, const QRectF &area) const
{
    if (window == nullptr || !area.isValid())
        return -1;
    // the frame as shown (rendered again for the grab: once per media)
    const QImage frame = window->grabWindow();
    if (frame.isNull())
        return -1;
    const qreal dpr = frame.devicePixelRatio() > 0 ? frame.devicePixelRatio() : 1;
    const QRect pixels = QRectF(area.x() * dpr, area.y() * dpr, area.width() * dpr, area.height() * dpr)
                             .toAlignedRect().intersected(frame.rect());
    if (pixels.isEmpty())
        return -1;
    const QImage small = frame.copy(pixels).scaled(16, 4, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                                           .convertToFormat(QImage::Format_RGB32);
    // sRGB to linear light, as WCAG's relative luminance
    const auto linear = [](int channel) {
        const double c = channel / 255.0;
        return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
    };
    double sum = 0;
    for (int y = 0; y < small.height(); ++y)
    {
        const QRgb *line = reinterpret_cast<const QRgb *>(small.constScanLine(y));
        for (int x = 0; x < small.width(); ++x)
            sum += 0.2126 * linear(qRed(line[x])) + 0.7152 * linear(qGreen(line[x]))
                 + 0.0722 * linear(qBlue(line[x]));
    }
    const double luminance = sum / (small.width() * small.height());
    msg_Dbg(p_intf, "luminance behind a text: %.3f", luminance);
    return luminance;
}

double MainCtx::imageBrightParts(const QImage &image) const
{
    if (image.isNull())
        return -1;
    // areas of the picture, not its pixels: what a wide blur leaves of them
    constexpr int side = 12;
    const QImage small = image.scaled(side, side, Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                              .convertToFormat(QImage::Format_RGB32);
    const auto linear = [](int channel) {
        const double c = channel / 255.0;
        return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
    };
    std::array<double, side * side> areas;
    size_t count = 0;
    for (int y = 0; y < small.height(); ++y)
    {
        const QRgb *line = reinterpret_cast<const QRgb *>(small.constScanLine(y));
        for (int x = 0; x < small.width() && count < areas.size(); ++x)
            areas[count++] = 0.2126 * linear(qRed(line[x])) + 0.7152 * linear(qGreen(line[x]))
                           + 0.0722 * linear(qBlue(line[x]));
    }
    if (count == 0)
        return -1;
    // the 90th of 100: a few highlights do not count, a bright tenth does
    const size_t nth = std::min(count - 1, count * 9 / 10);
    std::nth_element(areas.begin(), areas.begin() + nth, areas.begin() + count);
    msg_Dbg(p_intf, "bright parts of the artwork: %.3f", areas[nth]);
    return areas[nth];
}

void MainCtx::measureBrightParts(QQuickItem *item, const QSize &size, const QJSValue &callback)
{
    if (!item || !callback.isCallable())
        return;
    // The C++ grab: shared and no child of the item, so the item may go
    // meanwhile (as the music view does once a video shows). Kept here until
    // ready (Qt 6.12's render thread also takes its own reference); a grab
    // that never completes (no frame drawn again) lives until MainCtx goes
    QSharedPointer<QQuickItemGrabResult> grab = item->grabToImage(size);
    if (!grab)
        return;
    QQuickItemGrabResult *result = grab.get();
    const QPointer<QQuickItem> guard(item);
    auto keep = std::make_shared<QSharedPointer<QQuickItemGrabResult>>(std::move(grab));
    connect(result, &QQuickItemGrabResult::ready, this, [this, keep, guard, callback]() mutable {
        const double bright = guard ? imageBrightParts((*keep)->image()) : -1;
        // let go after its signal, not inside the grab's own event
        QMetaObject::invokeMethod(this, [held = std::move(*keep)] {}, Qt::QueuedConnection);
        if (guard && bright >= 0)
            callback.call({ QJSValue(bright) });
    }, Qt::SingleShotConnection);
}

bool MainCtx::isHotkeyFree(Qt::Key key, Qt::KeyboardModifiers modifiers) const
{
    QKeyEvent event(QEvent::KeyPress, key, modifiers );
    return !isVLCKeyBound(VLC_OBJECT(p_intf), qtEventToVLCKey(&event));
}

void MainCtx::sendVLCHotkey(int vlcHotkey)
{
    postHotkey(vlcHotkey);
}

void MainCtx::postHotkey(int vlcKey)
{
    libvlc_int_t *libvlc = vlc_object_instance(p_intf);
    const std::shared_ptr<std::atomic<bool>> closed = m_hotkeysClosed;
    QMetaObject::invokeMethod(m_hotkeyContext, [libvlc, vlcKey, closed]() {
        // the actions reach the interface (boss key, fullscreen): none once
        // it closes
        if (!closed->load())
            var_SetInteger(libvlc, "key-pressed", vlcKey);
    }, Qt::QueuedConnection);
}

void MainCtx::updateIntfScaleFactor()
{
    // the screen of the window (the main one until there is a window)
    QWindow* window = p_intf->p_compositor ? p_intf->p_compositor->interfaceMainWindow() : nullptr;
    QScreen* screen = window ? window->screen() : nullptr;
    // the system's own text size: 1 where it scales the pixels themselves
    double systemScale = 1.;
    if (screen)
        systemScale = screen->logicalDotsPerInch() / VLC_REFERENCE_SCALE_FACTOR;
    if (QScreen* measured = screen ? screen : QGuiApplication::primaryScreen())
    {
        // "Interface size", Automatic: found again when the window moves
        // to another screen or the screen's settings change
        const int automatic = ScreenFit::automaticInterfaceSize(
            measured->geometry().width(),
            measured->logicalDotsPerInch() / VLC_REFERENCE_SCALE_FACTOR, measured->physicalSize(),
            measured->devicePixelRatio() );
        if (automatic != m_automaticInterfaceSize)
        {
            m_automaticInterfaceSize = automatic;
            emit automaticInterfaceSizeChanged();
        }
    }
    if (!m_interfaceScaleForced)
        m_intfUserScaleFactor = (m_interfaceSize != 0 ? m_interfaceSize : m_automaticInterfaceSize) / 100.;
    const auto newValue = m_intfUserScaleFactor * systemScale;

    const int FACTOR_RESOLUTION = 100;
    if ( static_cast<int>(m_intfScaleFactor * FACTOR_RESOLUTION)
         == static_cast<int>(newValue * FACTOR_RESOLUTION) ) return;

    m_intfScaleFactor = newValue;
    emit intfScaleFactorChanged();
}

void MainCtx::onWindowVisibilityChanged(QWindow::Visibility visibility)
{
    m_windowVisibility = visibility;
}

void MainCtx::setHasAcrylicSurface(const bool v)
{
    if (m_hasAcrylicSurface == v)
        return;

    m_hasAcrylicSurface = v;
    emit hasAcrylicSurfaceChanged(v);
}

void MainCtx::incrementIntfUserScaleFactor(bool increment)
{
    // the zoom keys: the next choice of "Interface size"
    setInterfaceSize( ScreenFit::steppedInterfaceSize( qRound(m_intfUserScaleFactor * 100.), increment ) );
}

void MainCtx::setIntfUserScaleFactor(double newValue)
{
    // (a pinch, the classic preferences) a choice of "Interface size": the
    // nearest, the next one for a change too small to reach it
    const int current = qRound(m_intfUserScaleFactor * 100.);
    const double wanted = qBound(getMinIntfUserScaleFactor(), newValue, getMaxIntfUserScaleFactor()) * 100.;
    if (std::fabs(wanted - current) < 2.)
        return;
    int size = ScreenFit::nearestInterfaceSize( wanted );
    if (size == current)
        size = ScreenFit::steppedInterfaceSize( current, wanted > current );
    setInterfaceSize( size );
}

void MainCtx::setInterfaceSize(int percent)
{
    const int size = percent == 0 ? 0 : ScreenFit::nearestInterfaceSize( percent );
    // chosen: no more the factor of the command line
    const bool changed = size != m_interfaceSize || m_interfaceScaleForced;
    m_interfaceScaleForced = false;
    m_interfaceScaleDismissed = true;
    m_interfaceSize = size;
    getSettings()->setValue( "redesign/interface-size", size );
    updateIntfScaleFactor();
    if (changed)
        emit interfaceSizeChanged();
}

void MainCtx::setHasToolbarMenu( bool hasToolbarMenu )
{
    if (m_hasToolbarMenu == hasToolbarMenu)
        return;

    m_hasToolbarMenu = hasToolbarMenu;

    config_PutInt("qt-menubar", (int) hasToolbarMenu);

    emit hasToolbarMenuChanged();
}

void MainCtx::setRightToLeft(bool rightToLeft)
{
    QGuiApplication::setLayoutDirection(rightToLeft ? Qt::RightToLeft : Qt::LeftToRight);
    if (m_rightToLeft == rightToLeft)
        return;
    m_rightToLeft = rightToLeft;
    emit rightToLeftChanged();
    // The texts left in English are marked left-to-right only in a right-to-left
    // layout (the translator, qt.cpp): they are translated again now that the
    // direction is known, whichever way it changed (a language picked in
    // Settings, or the Layout direction alone)
    emit interfaceLanguageChanged();
}

void MainCtx::setPinVideoControls(bool pinVideoControls)
{
    if (m_pinVideoControls == pinVideoControls)
        return;

    m_pinVideoControls = pinVideoControls;
    emit pinVideoControlsChanged();
}

void MainCtx::setPinOpacity(float pinOpacity)
{
    if (m_pinOpacity == pinOpacity)
        return;

    m_pinOpacity = pinOpacity;

    emit pinOpacityChanged();
}

inline void MainCtx::initSystray()
{
    bool b_systrayAvailable = QSystemTrayIcon::isSystemTrayAvailable();
    bool b_systrayWanted = var_InheritBool( p_intf, "qt-system-tray" );

    if( var_InheritBool( p_intf, "qt-start-minimized") )
    {
        if( b_systrayAvailable )
        {
            b_systrayWanted = true;
            b_hideAfterCreation = true;
        }
        else
            msg_Err( p_intf, "cannot start minimized without system tray bar" );
    }

    if( b_systrayAvailable && b_systrayWanted && !m_systray )
        m_systray = std::make_unique<VLCSystray>(this);
}

void MainCtx::updateSystray()
{
    const bool wanted = m_systrayOption && QSystemTrayIcon::isSystemTrayAvailable();
    if( wanted == ( m_systray != nullptr ) )
        return;
    if( wanted )
    {
        m_systray = std::make_unique<VLCSystray>(this);
        return;
    }
    /* the window hidden in the tray comes back: nothing would show it */
    if( m_windowVisibility == QWindow::Hidden )
        emit setInterfaceVisibible( true );
    m_systray.reset();
}

ThreadRunner* MainCtx::threadRunner() const
{
    return m_threadRunner;
}

QUrl MainCtx::folderMRL(const QString &fileMRL) const
{
    return folderMRL(QUrl::fromUserInput(fileMRL));
}

QUrl MainCtx::folderMRL(const QUrl &fileMRL) const
{
    if (fileMRL.isLocalFile())
    {
        const QString f = fileMRL.toLocalFile();
        return QUrl::fromLocalFile(QFileInfo(f).absoluteDir().absolutePath());
    }

    return {};
}

void MainCtx::showInFileManager(const QUrl &fileMRL) const
{
    if (!fileMRL.isLocalFile())
        return;

#ifdef _WIN32
    const QString path = fileMRL.toLocalFile();
    if (QFileInfo::exists(path))
    {
        // Explorer opens the folder with the file selected; the path quoted
        // as Explorer wants it (a comma in a name)
        QProcess explorer;
        explorer.setProgram(QStringLiteral("explorer.exe"));
        explorer.setNativeArguments(QStringLiteral("/select,\"%1\"").arg(QDir::toNativeSeparators(path)));
        if (explorer.startDetached())
            return;
    }
#elif defined(Q_OS_MACOS)
    // Finder opens the folder with the file selected, as Explorer does
    const QString path = fileMRL.toLocalFile();
    if (QFileInfo::exists(path)
        && QProcess::startDetached(QStringLiteral("/usr/bin/open"), { QStringLiteral("-R"), path }))
        return;
#endif
    QDesktopServices::openUrl(folderMRL(fileMRL));
}

QString MainCtx::displayMRL(const QUrl &mrl) const
{
    return urlToDisplayString(mrl);
}

void MainCtx::setPlayerPlaylistWidth( double factor )
{
    if (factor > 0.0)
    {
        m_playerPlaylistWidth = factor;
        emit playerPlaylistWidthChanged(factor);
    }
}

void MainCtx::setbgCone(bool bgCone)
{
    if (m_bgCone == bgCone)
        return;

    m_bgCone = bgCone;

    emit bgConeToggled();
}

void MainCtx::setMinimalView(bool enable)
{
    // the controls asked back in the small window of "Picture in Picture":
    // the window comes back with them
    if (m_floatingPip && !enable)
        setFloatingPip(false);

    if (m_mainInterfaceModes.testFlag(MAININTERFACE_MODE_MINIMAL) == enable)
        return;

    m_mainInterfaceModes.setFlag(MAININTERFACE_MODE_MINIMAL, enable);
    emit mainInterfaceModesChanged(m_mainInterfaceModes);
}

void MainCtx::setFloatingPip(bool enable)
{
    // (a video in this window: nothing else is worth a small window)
    if (m_floatingPip == enable || (enable && !hasEmbededVideo()))
        return;

    m_floatingPip = enable;
    // the window does it (InterfaceWindowHandler::setFloatingPip)
    emit floatingPipChanged(enable);
}

void MainCtx::toggleFloatingPip()
{
    setFloatingPip(!m_floatingPip);
}

void MainCtx::setVideoSourceSize(const QSize &size)
{
    if (m_videoSourceSize == size)
        return;

    m_videoSourceSize = size;
    emit videoSourceSizeChanged();
}

void MainCtx::setPlayerView(bool enable)
{
    if (m_mainInterfaceModes.testFlag(MAININTERFACE_MODE_PLAYER) == enable)
        return;

    m_mainInterfaceModes.setFlag(MAININTERFACE_MODE_PLAYER, enable);
    emit mainInterfaceModesChanged(m_mainInterfaceModes);
}

void MainCtx::setShowRemainingTime( bool show )
{
    m_showRemainingTime = show;
    emit showRemainingTimeChanged(show);
}

void MainCtx::setGridView(bool asGrid)
{
    m_gridView = asGrid;
    emit gridViewChanged( asGrid );
}

void MainCtx::setGrouping(Grouping grouping)
{
    m_grouping = grouping;

    emit groupingChanged(grouping);
}

void MainCtx::setAlbumSections(bool enabled)
{
    if (m_albumSections == enabled)
        return;

    m_albumSections = enabled;
    emit albumSectionsChanged(enabled);
}

void MainCtx::setLyricsMode(bool enabled)
{
    if (m_lyricsMode == enabled)
        return;

    m_lyricsMode = enabled;
    emit lyricsModeChanged(enabled);
}

void MainCtx::setInterfaceAlwaysOnTop( bool on_top )
{
    if (b_interfaceOnTop == on_top)
        return;

    b_interfaceOnTop = on_top;
    emit interfaceAlwaysOnTopChanged(on_top);
}

bool MainCtx::hasEmbededVideo() const
{
    return m_videoSurfaceProvider && m_videoSurfaceProvider->hasVideoEmbed();
}

void MainCtx::setVideoSurfaceProvider(VideoSurfaceProvider* videoSurfaceProvider)
{
    if (m_videoSurfaceProvider)
        disconnect(m_videoSurfaceProvider, &VideoSurfaceProvider::hasVideoEmbedChanged, this, &MainCtx::hasEmbededVideoChanged);
    m_videoSurfaceProvider = videoSurfaceProvider;
    if (m_videoSurfaceProvider)
        connect(m_videoSurfaceProvider, &VideoSurfaceProvider::hasVideoEmbedChanged,
                this, &MainCtx::hasEmbededVideoChanged,
                Qt::QueuedConnection);
    emit hasEmbededVideoChanged(m_videoSurfaceProvider && m_videoSurfaceProvider->hasVideoEmbed());
}

VideoSurfaceProvider* MainCtx::getVideoSurfaceProvider() const
{
    return m_videoSurfaceProvider;
}

/************************************************************************
 * Events stuff
 ************************************************************************/

void MainCtx::onWindowClose( QWindow* )
{
    PlaylistController* playlistController = p_intf->p_mainPlaylistController;
    PlayerController* playerController = p_intf->p_mainPlayerController;

    if (m_videoSurfaceProvider)
        m_videoSurfaceProvider->onWindowClosed();
    //We need to make sure that noting is playing anymore otherwise the vout will be closed
    //after the main interface, and it requires (at least with OpenGL) that the OpenGL context
    //from the main window is still valid.
    //vlc_window_ReportClose is currently stubbed
    if (playerController && playerController->hasVideoOutput()) {
        disconnect(m_closeOnStopConnection);
        m_closeOnStopConnection = connect(playerController, &PlayerController::playingStateChanged, this,
            [this](PlayerController::PlayingState state){
                if (state == PlayerController::PLAYING_STATE_STOPPED) {
                    disconnect(m_closeOnStopConnection);
                    emit askToQuit();
                }
            });
        playlistController->stop();
    }
    else
    {
        emit askToQuit(); /* ask THEDP to quit, so we have a unique method */
    }
}

void MainCtx::toggleToolbarMenu()
{
    setHasToolbarMenu(!m_hasToolbarMenu);
}

void MainCtx::toggleInterfaceFullScreen()
{
    // In a fullscreen window this leaves the fullscreen, whoever holds it:
    // F11 did nothing in a fullscreen that the video had started.
    if (m_windowVisibility == QWindow::FullScreen)
        exitFullscreen();
    else
        emit setInterfaceFullScreen(true);
}

void MainCtx::exitFullscreen()
{
    PlayerController *player = p_intf->p_mainPlayerController;
    if (player)
    {
        // The video holds this window fullscreen, with or without a picture
        // ("f" pressed after a video ended, the moment between two videos).
        const QWindow *window = intfMainWindow();
        bool videoFullscreen = window && WindowStateHolder::holdsFullscreen(
            window, WindowStateHolder::VIDEO);
        if (!videoFullscreen && hasEmbededVideo())
        {
            // The vout request can change before the player UI is notified.
            const SharedVOutThread vout = player->getVout();
            videoFullscreen = vout && var_GetBool(vout.get(), "fullscreen");
        }
        if (videoFullscreen)
            player->setFullscreen(false);
    }
    emit setInterfaceFullScreen(false);
}

void MainCtx::emitBoss()
{
    emit askBoss();
}

void MainCtx::emitShow()
{
    emit askShow();
}

void MainCtx::emitRaise()
{
    emit askRaise();
}

VLCVarChoiceModel* MainCtx::getExtraInterfaces()
{
    return m_extraInterfaces;
}

bool MainCtx::pasteFromClipboard()
{
    assert(qApp);
    const QClipboard *const clipboard = qApp->clipboard();
    if (Q_UNLIKELY(!clipboard))
        return false;
    const QMimeData *mimeData = clipboard->mimeData(QClipboard::Selection);
    if (!mimeData || !mimeData->hasUrls())
        mimeData = clipboard->mimeData(QClipboard::Clipboard);

    if (Q_UNLIKELY(!mimeData))
        return false;

    QList<QUrl> urlList = mimeData->urls();
    QString text = mimeData->text();

    if (urlList.count() > 1 || text.contains('\n'))
    {
        // NOTE: The reason that mime data for `text/uri-list` is not used
        //       directly as the placeholder of the input dialog instead of
        //       re-constructing is to decode the urls in the list.
        QString placeholder;

        if (urlList.isEmpty())
        {
            placeholder = std::move(text);
        }
        else
        {
            for (const auto& i : urlList)
                placeholder += i.toString(QUrl::PrettyDecoded) + '\n';
            placeholder.chop(1);
        }

        // the URLs in the field of the redesign's dialogs, to edit
        RedesignMessage message;
        message.title = qtr("Paste from clipboard");
        message.heading = qtr("Do you want to enqueue the following URLs into the play queue?");
        message.acceptText = qtr("Enqueue");
        message.input = RedesignMessage::TextInput;
        message.inputText = placeholder;
        QString ret;
        if (THEDP->execRedesignMessage(message, &ret) != RedesignMessage::Accepted)
            return false;

        for (const auto& i : QStringView(ret).split('\n'))
        {
            if (i.length() > 0)
                THEMPL->append(i.trimmed().toString(), false);
        }

        return true;
    }
    else if ((urlList.count() == 1) || mimeData->hasText())
    {
        THEDP->openUrlDialog();
        return true;
    }

    return false;
}

/*****************************************************************************
 * PopupMenuCB: callback triggered by the intf-popupmenu playlist variable.
 *  We don't show the menu directly here because we don't want the
 *  caller to block for a too long time.
 *****************************************************************************/
static int PopupMenuCB( vlc_object_t *, const char *,
                        vlc_value_t, vlc_value_t new_val, void *param )
{
    qt_intf_t *p_intf = (qt_intf_t *)param;

    if( p_intf->pf_show_dialog )
    {
        p_intf->pf_show_dialog( p_intf->intf, INTF_DIALOG_POPUPMENU,
                                new_val.b_bool, NULL );
    }

    return VLC_SUCCESS;
}

/*****************************************************************************
 * IntfShowCB: callback triggered by the intf-toggle-fscontrol libvlc variable.
 *****************************************************************************/
static int IntfShowCB( vlc_object_t *, const char *,
                       vlc_value_t, vlc_value_t, void *param )
{
    // the MainCtx itself: p_intf->p_mi is only set once its constructor,
    // which adds this callback, returned
    static_cast<MainCtx *>( param )->emitShow();

    return VLC_SUCCESS;
}

/*****************************************************************************
 * KeyFeedbackTextCB: the message the player gave instead of drawing it on
 * the video, for a key fed back in full screen (src/player/osd.c). From any
 * thread: shown in the interface's.
 *****************************************************************************/
static int KeyFeedbackTextCB( vlc_object_t *, const char *,
                              vlc_value_t, vlc_value_t new_val, void *param )
{
    if (PlayerController::isChangingSpeedHoldRate())
        return VLC_SUCCESS;

    MainCtx *ctx = static_cast<MainCtx *>( param );
    const QString text = qfu( new_val.psz_string ? new_val.psz_string : "" ).trimmed();
    if( !text.isEmpty() )
        QMetaObject::invokeMethod( ctx, [ctx, text]() { emit ctx->shortcutMessage( text ); },
                                   Qt::QueuedConnection );
    return VLC_SUCCESS;
}

/*****************************************************************************
 * IntfRaiseMainCB: callback triggered by the intf-show-main libvlc variable.
 *****************************************************************************/
static int IntfRaiseMainCB( vlc_object_t *, const char *,
                            vlc_value_t, vlc_value_t, void *param )
{
    // the MainCtx itself: p_intf->p_mi is only set once its constructor,
    // which adds this callback, returned
    static_cast<MainCtx *>( param )->emitRaise();

    return VLC_SUCCESS;
}

/*****************************************************************************
 * IntfBossCB: callback triggered by the intf-boss libvlc variable.
 *****************************************************************************/
static int IntfBossCB( vlc_object_t *, const char *,
                       vlc_value_t, vlc_value_t, void *param )
{
    // the MainCtx itself: p_intf->p_mi is only set once its constructor,
    // which adds this callback, returned
    static_cast<MainCtx *>( param )->emitBoss();

    return VLC_SUCCESS;
}

bool MainCtx::acrylicActive() const
{
    return m_acrylicActive;
}

void MainCtx::setAcrylicActive(bool newAcrylicActive)
{
    if (m_acrylicActive == newAcrylicActive)
        return;

    m_acrylicActive = newAcrylicActive;
    emit acrylicActiveChanged();
}

bool MainCtx::hasSeeThroughWindows() const
{
#ifdef _WIN32
    // Qt's software renderer (QT_QUICK_BACKEND=software, or the last resort
    // of the start) draws through a backing store, and Windows blends that
    // one per pixel only for a window with the frameless hint, which a
    // popup's window has not.
    if (const QQuickWindow *const quickWindow = p_intf->p_compositor ? p_intf->p_compositor->quickWindow() : nullptr)
    {
        if (quickWindow->rendererInterface()->graphicsApi() == QSGRendererInterface::Software)
            return false;
    }
#endif
#ifdef QT_GUI_PRIVATE
    // Qt's X11 plugin knows who owns _NET_WM_CM_Sn, and follows a change.
    // Every other system composes its windows always.
    if (QGuiApplication::platformName() == QLatin1String("xcb"))
    {
        QPlatformNativeInterface *native = QGuiApplication::platformNativeInterface();
        const QWindow *window = intfMainWindow();
        QScreen *screen = (window && window->screen()) ? window->screen() : QGuiApplication::primaryScreen();
        if (native && screen)
            return native->nativeResourceForScreen(QByteArrayLiteral("compositingenabled"), screen) != nullptr;
    }
#endif
    return true;
}

bool MainCtx::preferHotkeys() const
{
    return m_preferHotkeys;
}

void MainCtx::setPreferHotkeys(bool enable)
{
    if (m_preferHotkeys == enable)
        return;

    m_preferHotkeys = enable;

    emit preferHotkeysChanged();
}

void MainCtx::setKeysBeforeHotkeys(QObject* item)
{
    if (m_keysBeforeHotkeys == item)
        return;
    m_keysBeforeHotkeys = item;
    emit keysBeforeHotkeysChanged();
}

static bool askKeyItem(QObject *item, const char *function, int key, Qt::KeyboardModifiers modifiers)
{
    if (!item)
        return false;
    QVariant answer;
    QMetaObject::invokeMethod(item, function, Q_RETURN_ARG(QVariant, answer),
                              Q_ARG(QVariant, key), Q_ARG(QVariant, static_cast<int>(modifiers)));
    return answer.toBool();
}

bool MainCtx::keyTakenBeforeHotkeys(int key, Qt::KeyboardModifiers modifiers) const
{
    return askKeyItem(m_keysBeforeHotkeys.data(), "takeKey", key, modifiers);
}

bool MainCtx::keyGoesBeforeHotkeys(int key, Qt::KeyboardModifiers modifiers) const
{
    return askKeyItem(m_keysBeforeHotkeys.data(), "wantsKey", key, modifiers);
}

QString MainCtx::tvKeyAction(Qt::Key key, Qt::KeyboardModifiers modifiers) const
{
    // the keypad's digits and Enter are the keyboard's
    QKeyEvent event(QEvent::KeyPress, key, modifiers & ~Qt::KeypadModifier);
    const uint_fast32_t vlcKey = qtEventToVLCKey(&event);
    if (vlcKey == 0)
        return {};
    static const char *const actions[][2] = {
        { "qt-key-tv-channel-up", "channel-up" },
        { "qt-key-tv-channel-down", "channel-down" },
        { "qt-key-tv-previous", "previous" },
        { "qt-key-tv-list", "list" },
        { "qt-key-tv-info", "info" },
    };
    for (const auto &action : actions)
    {
        char *keys = var_InheritString(p_intf, action[0]);
        bool found = false;
        for (char *buf, *name = keys ? strtok_r(keys, "\t", &buf) : nullptr;
             name && !found; name = strtok_r(nullptr, "\t", &buf))
            found = vlc_str2keycode(name) == vlcKey;
        free(keys);
        if (found)
            return QString::fromLatin1(action[1]);
    }
    return {};
}

QString MainCtx::tvKeyText(const QString &action) const
{
    const QByteArray name = QByteArrayLiteral("qt-key-tv-") + action.toLatin1();
    char *keys = var_InheritString(p_intf, name.constData());
    QString text;
    char *buf;
    const char *first = keys ? strtok_r(keys, "\t", &buf) : nullptr;
    const uint_fast32_t code = first ? vlc_str2keycode(first) : KEY_UNSET;
    if (code != KEY_UNSET)
    {
        char *str = vlc_keycode2str(code, true);
        if (str)
            text = qfu(str);
        free(str);
    }
    free(keys);
    return text;
}

void MainCtx::setVolumePinchOver(QObject *control, bool over)
{
    // (the ones destroyed meanwhile go too)
    m_volumePinchControls.removeIf([control](const QPointer<QObject> &c) { return !c || c == control; });
    if (over && control)
        m_volumePinchControls.append(control);
}

bool MainCtx::volumePinchAt(const QPointF &scenePos) const
{
    if (!m_volumePinch)
        return false;
    for (const QPointer<QObject> &object : m_volumePinchControls)
    {
        auto *control = qobject_cast<QQuickItem *>(object.data());
        if (control && control->isVisible() && control->contains(control->mapFromScene(scenePos)))
            return true;
    }
    return false;
}

void MainCtx::setSubtitleWheelArea(QObject *item)
{
    if (m_subtitleWheelArea == item)
        return;
    m_subtitleWheelArea = item;
    emit subtitleWheelAreaChanged();
}

void MainCtx::setSubtitleWheelExclusion(QObject *item)
{
    if (m_subtitleWheelExclusion == item)
        return;
    m_subtitleWheelExclusion = item;
    emit subtitleWheelExclusionChanged();
}

// One of the keys of an option of keys (tab separated)
static bool optionHasKey(qt_intf_t *intf, const char *option, uint_fast32_t vlcKey)
{
    char *keys = var_InheritString(intf, option);
    bool found = false;
    for (char *buf, *name = keys ? strtok_r(keys, "	", &buf) : nullptr;
         name && !found; name = strtok_r(nullptr, "	", &buf))
        found = vlc_str2keycode(name) == vlcKey;
    free(keys);
    return found;
}

// The step of the subtitles' size a key makes: 1 larger, -1 smaller, 0 back
// to 100 %, 2 none
static int subtitleScaleStep(qt_intf_t *intf, uint_fast32_t vlcKey)
{
    if (optionHasKey(intf, "key-subtitle-text-scale-up", vlcKey))
        return 1;
    if (optionHasKey(intf, "key-subtitle-text-scale-down", vlcKey))
        return -1;
    if (optionHasKey(intf, "key-subtitle-text-scale-normal", vlcKey))
        return 0;
    return 2;
}

// The interface's zoom a key makes: 1 in, -1 out, 0 none
static int interfaceZoomStep(qt_intf_t *intf, uint_fast32_t vlcKey)
{
    if (optionHasKey(intf, "qt-key-intf-zoom-in", vlcKey))
        return 1;
    if (optionHasKey(intf, "qt-key-intf-zoom-out", vlcKey))
        return -1;
    return 0;
}

bool MainCtx::takePipKey(int vlcKey, bool autoRepeat)
{
    if (vlcKey == 0 || !(m_floatingPip || hasEmbededVideo())
        || !optionHasKey(p_intf, "qt-key-intf-pip", vlcKey))
        return false;
    if (!autoRepeat)
        toggleFloatingPip();
    return true;
}

bool MainCtx::wheelKeyAction(int vlcKey, const QPointF &scenePos, bool apply)
{
    if (vlcKey == 0 || m_wheelCapture)
        return false;
    // (discussion #297) "Change the volume with a pinch" is on and the
    // wheel is over a volume control that has the pointer: Windows gives a
    // trackpad's pinch as Ctrl + wheel, and there that wheel is the volume's
    // (VolumeWidget.qml), not the size of the interface. Ctrl alone, the
    // pinch's own: another key of the wheel keeps its action. The place of
    // the wheel is asked too: a control's hover can stay set after a touch,
    // and the wheel would then do nothing anywhere in the window.
    // (the key the control's WheelHandler takes, Qt's Control: the Command
    // key on macOS, vlchotkeyconverter.cpp)
#ifdef Q_OS_MACOS
    const int pinchModifier = KEY_MODIFIER_COMMAND;
#else
    const int pinchModifier = KEY_MODIFIER_CTRL;
#endif
    if ((vlcKey & KEY_MODIFIER) == pinchModifier && volumePinchAt(scenePos))
        return false;
    // over the video: no popup (a dialog, a panel, a menu, its dimmed
    // background) under the pointer
    bool overVideo = false;
    PlayerController *player = p_intf->p_mainPlayerController;
    auto *area = qobject_cast<QQuickItem *>(m_subtitleWheelArea.data());
    if (player && player->hasVideoOutput() && area && area->isVisible() && area->window())
    {
        overVideo = area->contains(area->mapFromScene(scenePos));
        // (not over the library beside it, drawn over the video)
        auto *exclusion = qobject_cast<QQuickItem *>(m_subtitleWheelExclusion.data());
        if (overVideo && exclusion && exclusion->isVisible() && exclusion->window() == area->window()
            && exclusion->contains(exclusion->mapFromScene(scenePos)))
            overVideo = false;
        // (the overlay of the popups: a child of the content item or of the
        // window's root item)
        QQuickItem *content = area->window()->contentItem();
        QList<QQuickItem *> layers = content ? content->childItems() : QList<QQuickItem *>();
        if (content && content->parentItem())
            layers += content->parentItem()->childItems();
        for (QQuickItem *layer : layers)
        {
            if (!overVideo)
                break;
            if (!layer->inherits("QQuickOverlay"))
                continue;
            const QList<QQuickItem *> popups = layer->childItems();
            for (QQuickItem *popup : popups)
                if (popup->isVisible() && popup->opacity() > 0
                    && popup->contains(popup->mapFromScene(scenePos)))
                {
                    overVideo = false;
                    break;
                }
        }
    }
    if (overVideo)
    {
        const int step = subtitleScaleStep(p_intf, vlcKey);
        if (step != 2)
        {
            if (apply)
                player->stepSubtitleTextScale(step, true, vlcKey);
            return true;
        }
    }
    const int zoom = interfaceZoomStep(p_intf, vlcKey);
    if (zoom == 0)
        return false;
    if (apply)
        incrementIntfUserScaleFactor(zoom > 0);
    return true;
}

bool MainCtx::takeMouseKey(Qt::Key key, Qt::KeyboardModifiers modifiers)
{
    // (not held back while a text field has the keys, as a key is: a mouse
    // button on the video types nothing)
    modifiers &= Qt::ControlModifier | Qt::AltModifier | Qt::ShiftModifier | Qt::MetaModifier;
    QKeyEvent event(QEvent::KeyPress, key, modifiers);
    const int vlcKey = qtEventToVLCKey(&event);
    // the subtitles' size and the interface's zoom: done and shown by the
    // interface, as with their keys (interface_window_handler.cpp)
    if (takeSizeKey(vlcKey, true))
        return true;
    // "Picture in Picture" on one of the mouse's side buttons
    if (takePipKey(vlcKey, false))
        return true;
    if (!isVLCKeyBound(VLC_OBJECT(p_intf), vlcKey))
        return false;
    sendHotkey(key, modifiers);
    return true;
}

bool MainCtx::runAction(const QString &option)
{
    const vlc_action_id_t action = vlc_actions_get_id(option.toLatin1().constData());
    if (action == ACTIONID_NONE)
        return false;
    // the subtitles' size: done and shown by the interface, as with its keys
    // (takeSizeKey: VLC's hotkeys would change it unseen by the interface)
    PlayerController *player = p_intf->p_mainPlayerController;
    if (player && player->hasVideoOutput()
        && (action == ACTIONID_SUBTITLE_TEXT_SCALE_UP || action == ACTIONID_SUBTITLE_TEXT_SCALE_DOWN
            || action == ACTIONID_SUBTITLE_TEXT_SCALE_NORMAL))
    {
        ++m_hotkeySerial;
        player->stepSubtitleTextScale(action == ACTIONID_SUBTITLE_TEXT_SCALE_UP ? 1
                                      : action == ACTIONID_SUBTITLE_TEXT_SCALE_DOWN ? -1 : 0);
        return true;
    }
    // the message of the action on the video, as its key gives it
    if (m_shortcutFeedbackActive)
        giveActionFeedback(option.mid(4));
    libvlc_int_t *libvlc = vlc_object_instance(p_intf);
    const std::shared_ptr<std::atomic<bool>> closed = m_hotkeysClosed;
    QMetaObject::invokeMethod(m_hotkeyContext, [libvlc, action, closed]() {
        if (closed->load())
            return;
        // as the core does for a key (actions.c), with no key: the OSD
        // message of the action names no shortcut
        var_SetInteger(libvlc, "key-action-keycode", KEY_UNSET);
        var_SetInteger(libvlc, "key-action-date", vlc_tick_now());
        var_SetInteger(libvlc, "key-action", action);
    }, Qt::QueuedConnection);
    return true;
}

bool MainCtx::runMouseAction(MouseGesture gesture)
{
    const QString &option = gesture == MouseClick ? m_mouseClickAction
                          : gesture == MouseDoubleClick ? m_mouseDoubleClickAction
                          : m_mouseMiddleClickAction;
    if (option.isEmpty())
        return false;
    // a click on the menu of a disc chooses in the menu, as it never paused there
    const PlayerController *player = p_intf->p_mainPlayerController;
    if (gesture == MouseClick && player && (player->isMenu() || player->isInteractive()))
        return false;
    // (in the debug log, as the keys are: what the mouse ran, for a report)
    msg_Dbg(p_intf, "the mouse on the video (%s): the action %s",
            gesture == MouseClick ? "click" : gesture == MouseDoubleClick ? "double click" : "middle click",
            qtu(option));
    return runAction(option);
}

bool MainCtx::secondClickDropped() const
{
    return vlc::mouseactions::secondClickDropped(m_clickPauses, m_mouseClickAction.toStdString(),
                                                 m_mouseDoubleClickAction.toStdString());
}

bool MainCtx::takeSizeKey(int vlcKey, bool playerKeys)
{
    if (vlcKey == 0)
        return false;
    PlayerController *player = p_intf->p_mainPlayerController;
    if (playerKeys && player && player->hasVideoOutput())
    {
        // (VLC's hotkeys would change it unseen by the interface)
        const int step = subtitleScaleStep(p_intf, vlcKey);
        if (step != 2)
        {
            // a key of an action of VLC: its size is its feedback
            ++m_hotkeySerial;
            player->stepSubtitleTextScale(step, true, vlcKey);
            return true;
        }
    }
    const int zoom = interfaceZoomStep(p_intf, vlcKey);
    if (zoom == 0)
        return false;
    incrementIntfUserScaleFactor(zoom > 0);
    return true;
}

QWindow *MainCtx::intfMainWindow() const
{
    if (p_intf->p_compositor)
        return p_intf->p_compositor->interfaceMainWindow();
    else
        return nullptr;
}

void MainCtx::placeWindowBesideParent(QWindow *window, bool onLeft, int gap)
{
    if (!window)
        return;
    const QWindow *parent = window->transientParent();
    if (!parent)
        return;

    const QRect anchor = parent->geometry();
    const QSize size(std::max(window->width(), window->minimumWidth()), anchor.height());
    QScreen *screen = parent->screen();
    if (!screen)
        screen = QGuiApplication::primaryScreen();
    if (screen && window->screen() && window->screen() != screen
        && screen->virtualSiblings().contains(window->screen()))
        window->setScreen(screen);

    const QRect available = screen ? screen->availableGeometry() : QRect();
    const QRect target = ScreenFit::beside(anchor, size, available, onLeft, gap,
                                           window->frameMargins());

    // (the window's own minimum stands; only one that would not fit the place is lowered)
    if (target.height() > 0 && window->minimumHeight() > target.height())
        window->setMinimumHeight(target.height());
    if (target.width() > 0 && window->minimumWidth() > target.width())
        window->setMinimumWidth(target.width());
    if (target.isValid())
        window->setGeometry(target);
    else
        window->setPosition(target.topLeft());
}

bool MainCtx::videoSurfaceCanHaveFractionalPosition() const
{
    assert(p_intf->p_compositor);
    if (p_intf->p_compositor->type() == vlc::Compositor::DummyCompositor)
        return true; // Does not matter, there is no video embedding in this case.

    // We can avoid dynamic cast here, since we early return if the type is not `CompositorVideo`:
    const auto videoCompositor = static_cast<vlc::CompositorVideo*>(p_intf->p_compositor.get());
    return videoCompositor->supportsFractionalPositioning();
}

QVariant MainCtx::settingValue(const QString &key, const QVariant &defaultValue) const
{
    return settings->value(key, defaultValue);
}

void MainCtx::applyInterfaceLanguage(const QString &iso)
{
    const QString code = (iso.isEmpty() || iso == QLatin1String("auto")) ? QLocale::system().name() : iso;
    if (code == m_interfaceLanguage)
        return;
    m_interfaceLanguage = code;
    vlc_settextlanguage(qtu(code));
    // (Qt asks for setDefault() before other threads use the default locale:
    // here only the UI thread does, the numbers and dates of QML; the
    // interface's workers - folder listing, playlist export, subtitle
    // hashing - must keep from QLocale() and QCollator)
    QLocale::setDefault(QLocale(code));
    applyLanguageFonts(QLocale(code));
    // (the direction is a setting of its own: rightToLeft, chosen with the
    // language from languageRightToLeft)
    // the widgets get it from the application (QEvent::LanguageChange)
    QCoreApplication::postEvent(QCoreApplication::instance(), new QEvent(QEvent::LanguageChange));
    emit interfaceLanguageChanged();
}

bool MainCtx::languageRightToLeft() const
{
    /* xgettext: The direction your language is written in: "RTL" if from
     * right to left (Arabic, Hebrew, Persian, Urdu...), else "LTR". Choosing
     * the language lays the interface out in that direction (the user can
     * change it under the language). */
    const QString direction = QString::fromUtf8(vlc_pgettext("layout direction", "LTR")).trimmed();
    if (direction.compare(QLatin1String("RTL"), Qt::CaseInsensitive) == 0)
        return true;
    if (direction.compare(QLatin1String("LTR"), Qt::CaseInsensitive) != 0)
        return false;
    // not translated (or left to right): as Qt knows the language
    QString code = m_interfaceLanguage;
    if (code.isEmpty())
    {
        code = interfaceLanguage();
        if (code == QLatin1String("auto"))
            code = QLocale::system().name();
    }
    return QLocale(code).textDirection() == Qt::RightToLeft;
}

bool MainCtx::paletteDark() const
{
    return m_stylePalette ? m_stylePalette->isDark() : true;
}

void MainCtx::showPalette(const QString &choice, const QString &theme)
{
    const QString kind = RedesignPalette::isValidChoice(choice) ? choice : RedesignPalette::originalChoice();
    if (kind == m_paletteChoice && theme == m_paletteTheme && m_paletteRevision > 0)
        return;
    m_paletteChoice = kind;
    m_paletteTheme = theme;
    m_paletteTint = kind == RedesignPalette::slateChoice() ? RedesignPalette::slateTint() : RedesignPalette::Tint();
    m_paletteScheme = kind == RedesignPalette::customChoice() ? RedesignPalette::parse(theme) : RedesignPalette::Theme();
    m_paletteColors.clear();
    m_paletteGreys.clear();
    ++m_paletteRevision;
    emit paletteChanged();
}

// A theme's element rules change the interface itself (sizes, what is
// shown): one that stops VLC must not stop it for good. A VLC whose rules
// were just given holds a mark up (ThemeGuardMark, a small file of its own
// beside the settings): from the start, and from each time rules are given
// to elements that came (a page opened, a dialog, a list's new rows), until
// nothing new was given for a while. One that ends badly with its mark up
// leaves it behind, and the next start counts it into the settings
// (redesign/theme-guard: the bad ends in a row). At two the rules are left
// off, until the user turns them on again or changes the theme
// (paletteTrustRules). Closed properly, the count is none again. One bad
// end (the computer turned off) changes nothing; a second VLC open
// meanwhile is no bad end, its mark is held.
void MainCtx::setPaletteGuardMark(bool up)
{
    if (!m_paletteGuardMark)
    {
        if (!up)
            return;
        char *dir = config_GetUserDir(VLC_CONFIG_DIR);
        if (dir == nullptr)
            return;
        m_paletteGuardMark = std::make_unique<ThemeGuardMark>(QString::fromUtf8(dir));
        free(dir);
    }
    m_paletteGuardMark->set(up);
}

void MainCtx::armPaletteGuard(int badEnds)
{
    if (m_paletteGuardArmed)
        return;
    const int kept = qBound(0, getSettings()->value(QStringLiteral("redesign/theme-guard"), 0).toInt(), 2);
    m_paletteGuardBase = qBound(0, kept + badEnds, 2);
    if (m_paletteGuardBase != kept)
    {
        // (after a bad end only: written now, whole)
        getSettings()->setValue(QStringLiteral("redesign/theme-guard"), m_paletteGuardBase);
        getSettings()->sync();
    }
    if (m_paletteGuardBase >= 2)
    {
        m_paletteRulesOff = true;
        return;
    }
    m_paletteGuardArmed = true;
    // (here and now, before anything of the theme is shown: the start
    // itself is what is guarded)
    setPaletteGuardMark(true);
}

void MainCtx::paletteRulesApplied()
{
    if (m_paletteRulesOff)
        return;
    if (!m_paletteGuardArmed)
    {
        // (a theme with no rule for an element has nothing to guard)
        if ((paletteDark() ? m_paletteScheme.darkElements : m_paletteScheme.lightElements).isEmpty())
            return;
        m_paletteGuardArmed = true;
        setPaletteGuardMark(true);
    }
    // (from when the rules are on the elements, not from the start: a slow
    // start would have spent the time before they were)
    m_paletteGuardTimer.start();
}

void MainCtx::clearPaletteGuard()
{
    if (!m_paletteGuardArmed)
        return;
    m_paletteGuardArmed = false;
    setPaletteGuardMark(false);
}

void MainCtx::paletteTrustRules()
{
    m_paletteRulesPreview = false;
    if (!m_paletteRulesOff)
        return;
    m_paletteRulesOff = false;
    m_paletteGuardBase = 0;
    setSettingValue(QStringLiteral("redesign/theme-guard"), 0);
    // (guarded from now: the rules may already be on every element, so no
    // new one would arm it)
    paletteRulesApplied();
    emit paletteChanged();
}

void MainCtx::previewPaletteRules(bool on)
{
    if (m_paletteRulesPreview == on)
        return;
    m_paletteRulesPreview = on;
    if (m_paletteRulesOff)
        emit paletteChanged();
}

namespace
{
bool themeMarked(const QObject *object, const char *mark)
{
    return object && object->property(mark).toBool();
}

// A dialog's window (a menu's, a tip's) is an item of Qt's own in the layer
// over the interface, and belongs to the dialog: the dialog an item is the
// window of (or was written in), none for any other item
const QObject *themePopupOf(const QQuickItem *item)
{
    const QObject *const owner = item ? item->parent() : nullptr;
    return owner && owner->inherits("QQuickPopup") ? owner : nullptr;
}
}

int MainCtx::paletteRuleScope(QObject *object) const
{
    if (themeMarked(object, "themeProtected"))
        return ThemeRulesNone;
    const QQuickItem *const item = qobject_cast<const QQuickItem *>(object);
    if (!item)
        return 0;
    // The dialog says, or what it was opened from: the list of a choice, a
    // menu, a tip of a question VLC asks is part of the question (it is
    // drawn over it)
    const QObject *popup = themePopupOf(item);
    for (int opened = 0; popup && opened < 16; ++opened)
    {
        if (themeMarked(popup, "themeProtected"))
            return ThemeRulesNone;
        const QQuickItem *from = popup->property("parent").value<QQuickItem *>();
        popup = nullptr;
        for (int depth = 0; from && depth < 1024; ++depth)
        {
            if (themeMarked(from, "themeProtected"))
                return ThemeRulesNone;
            popup = themePopupOf(from);
            if (popup)
                break;
            from = from->parentItem();
        }
    }

    int scope = 0;
    // The layer the dialogs, the menus and the tips are in: a rule on it
    // would hide or turn every one of them, the questions too (they take
    // their place from it)
    if (item->inherits("QQuickOverlay"))
        scope |= ThemeRulesNotItself;
    // What is in that layer: no dialog is put over another by a rule
    const QQuickItem *const holder = item->parentItem();
    if (holder && holder->inherits("QQuickOverlay"))
        scope |= ThemeRulesNoOrder;
    return scope;
}

bool MainCtx::paletteProtected(QObject *item) const
{
    return (paletteRuleScope(item) & ThemeRulesNone) != 0;
}

bool MainCtx::paletteIconExists(const QString &name, const QString &state) const
{
    return RedesignPalette::safeIconValue(QStringLiteral("icon(%1/%2)").arg(name, state));
}

QStringList MainCtx::paletteRuleProperties() const
{
    return RedesignPalette::elementProperties();
}

bool MainCtx::paletteRuleProperty(const QString &name) const
{
    return RedesignPalette::isElementProperty(name);
}

bool MainCtx::paletteWritable(QObject *object, const QString &name) const
{
    return object && QQmlProperty(object, name).isWritable();
}

QStringList MainCtx::paletteIconNames() const
{
    QStringList names;
    const QDir icons(QStringLiteral(":/redesign/icons"));
    for (const QString &name : icons.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name))
        if (QFile::exists(icons.filePath(name) + QStringLiteral("/default.svg")))
            names.append(name);
    return names;
}

QVariantList MainCtx::paletteElementRules() const
{
    QVariantList rules;
    if (m_paletteRulesOff && !m_paletteRulesPreview)
        return rules;
    const QList<RedesignPalette::ElementRule> &list = paletteDark() ? m_paletteScheme.darkElements
                                                                    : m_paletteScheme.lightElements;
    for (const RedesignPalette::ElementRule &rule : list)
    {
        QVariantMap properties;
        for (const auto &property : rule.properties)
            properties.insert(property.first, property.second);
        rules.append(QVariantMap { { QStringLiteral("selector"), rule.selector },
                                   { QStringLiteral("properties"), properties } });
    }
    return rules;
}

QColor MainCtx::paletteColorFor(const QColor &color, bool dark) const
{
    if (!color.isValid() || !paletteTinted())
        return color;
    // (8-bit: a color drawn is told back to its grey exactly)
    const QRgb rgba = color.rgba();
    const quint64 key = (quint64(dark) << 32) | rgba;
    const auto it = m_paletteColors.constFind(key);
    if (it != m_paletteColors.constEnd())
        return QColor::fromRgba(*it);
    const QColor in = QColor::fromRgba(rgba);
    const QRgb value = (!m_paletteTint.isNeutral()
                            ? RedesignPalette::apply(in, m_paletteTint)
                            : RedesignPalette::apply(in, dark ? m_paletteScheme.dark : m_paletteScheme.light)).rgba();
    m_paletteColors.insert(key, value);
    if (value != rgba)
        m_paletteGreys.insert((quint64(dark) << 32) | value, rgba);
    return QColor::fromRgba(value);
}

QColor MainCtx::paletteColor(const QColor &color) const
{
    return paletteColorFor(color, paletteDark());
}

QColor MainCtx::paletteDesignColor(const QColor &color) const
{
    if (!color.isValid() || !paletteTinted())
        return color;
    // (the tokens of VLCStyle are greys of the dark design, drawn in the dark
    // scheme: told back there, where a theme's light scheme, darker greys
    // all made black, can't mix them up)
    const auto it = m_paletteGreys.constFind((quint64(1) << 32) | color.rgba());
    return it != m_paletteGreys.constEnd() ? QColor::fromRgba(*it) : color;
}

QColor MainCtx::paletteDesignColorFor(const QColor &color, bool dark) const
{
    if (!color.isValid() || !paletteTinted())
        return color;
    const auto it = m_paletteGreys.constFind((quint64(dark) << 32) | color.rgba());
    return it != m_paletteGreys.constEnd() ? QColor::fromRgba(*it) : color;
}

QColor MainCtx::paletteSample(const QString &choice, const QString &theme, const QColor &grey, bool dark) const
{
    if (choice == RedesignPalette::slateChoice())
        return RedesignPalette::apply(grey, RedesignPalette::slateTint());
    if (choice == RedesignPalette::customChoice())
    {
        const RedesignPalette::Theme parsed = RedesignPalette::parse(theme);
        return RedesignPalette::apply(grey, dark ? parsed.dark : parsed.light);
    }
    return grey;
}

void MainCtx::previewPalette(const QString &choice, const QString &theme)
{
    showPalette(choice, theme);
}

void MainCtx::savePalette(const QString &choice, const QString &theme)
{
    const QString kind = RedesignPalette::isValidChoice(choice) ? choice : RedesignPalette::originalChoice();
    setSettingValue(QStringLiteral("redesign/palette"), kind);
    // (the custom theme is kept when another palette is chosen: choosing
    // Custom again brings it back)
    if (kind == RedesignPalette::customChoice())
        setSettingValue(QStringLiteral("redesign/theme"), theme);
    showPalette(kind, theme);
    updateLogoIcon(kind, theme, true);
    // (the user's own choice, made now: its rules apply; after it is shown,
    // so the theme left behind is not the one they come back on. The count
    // of bad ends was another theme's: none for this one.)
    m_paletteGuardBase = 0;
    if (m_paletteRulesOff)
        paletteTrustRules();
    else
    {
        m_paletteRulesPreview = false;
        setSettingValue(QStringLiteral("redesign/theme-guard"), 0);
    }
}

void MainCtx::restorePalette()
{
    // (the saved theme: an editor's preview of the rules in safe mode ends)
    m_paletteRulesPreview = false;
    const QString choice = getSettings()->value(QStringLiteral("redesign/palette"),
                                                RedesignPalette::originalChoice()).toString();
    const QString theme = getSettings()->value(QStringLiteral("redesign/theme")).toString();
    // the first time (the start): the guard. The marks of the VLCs that
    // ended badly are taken at every start, whatever the theme is now, and
    // counted only against one with rules.
    if (m_paletteRevision == 0)
    {
        int badEnds = 0;
        if (char *dir = config_GetUserDir(VLC_CONFIG_DIR))
        {
            badEnds = ThemeGuardMark::takeBadEnds(QString::fromUtf8(dir));
            free(dir);
        }
        if (choice == RedesignPalette::customChoice() && RedesignPalette::parse(theme).hasElements())
            armPaletteGuard(badEnds);
    }
    showPalette(choice, theme);
    updateLogoIcon(choice, theme, false);
}

#if defined(_WIN32) && !defined(VLC_WINSTORE_APP)
// Windows' own icons of VLC Redesign (the files it opens, its shortcuts, its
// taskbar pin): the helper beside vlc.exe changes them, and keeps the color
// for Setup (extras/juxtopposed/updater/logo-icons.c)
// again: a colored look is given once more to a helper that is newer than
// the one that colored it (an update inside the app runs no Setup, and each
// version may color a place the last one left: issue #397)
static bool updateSystemLogoIcons(const QString &wanted, bool asked, bool again)
{
    const QString dir = QDir::toNativeSeparators(QCoreApplication::applicationDirPath());
    // (a look is 42 characters at the most, extras/juxtopposed/updater/
    // logo-look.h: one that does not fit reads as none, and the helper would
    // be started at every start)
    wchar_t kept[64] = L"";
    DWORD size = sizeof(kept);
    if (RegGetValueW(HKEY_CURRENT_USER, L"Software\\VLC Redesign\\Logo", qUtf16Printable(dir), RRF_RT_REG_SZ,
                     nullptr, kept, &size) != ERROR_SUCCESS)
        kept[0] = 0;
    // (a look given to the helper in this run stands for the kept one: the
    // helper writes it at the end of its run, seconds later at the first
    // start after an update, and a color saved or taken back meanwhile was
    // judged against the one before. The interface's thread only.)
    static QString given;
    static bool gave = false;
    const QString before = gave ? given : QString::fromWCharArray(kept);
    // (only a look that changed: never an administrator prompt for a theme
    // that leaves the logo as it is, nor again after a declined one)
    if (wanted == before && (!again || wanted.isEmpty()))
        return false;
    QStringList arguments{ QStringLiteral("--icons"), wanted.isEmpty() ? QStringLiteral("default") : wanted };
    // (the shortcuts of all users: Windows asks for an administrator, only
    // when the user has just chosen the color)
    if (asked && wanted != before)
        arguments << QStringLiteral("--ask");
    // (off the interface's thread: at the first start after an update the
    // helper is a new file, which Windows may hold for seconds before it runs.
    // Not waited for: a copy without the helper is asked again at each start,
    // and a helper that fails gets the look again from the next version, or
    // when the color changes. Windows' own call there: QProcess, when it
    // fails to start off that thread, ended VLC)
    const QString program = dir + QStringLiteral("\\vlc-redesign-update.exe");
    if (!QFile::exists(program))
        return false;
    given = wanted;
    gave = true;
    // (the arguments are plain words: "--icons", a look of [0-9a-z-], "--ask")
    const QString line = QLatin1Char('"') + program + QStringLiteral("\" ") + arguments.join(QLatin1Char(' '));
    // (one start at a time, each with the look asked last: a color saved
    // twice while Windows holds the first start is not applied in the
    // other order by two threads of the pool)
    static QMutex latestLock, startLock;
    static std::wstring latest;
    {
        QMutexLocker locker(&latestLock);
        latest = line.toStdWString();
    }
    QThreadPool::globalInstance()->start([program = program.toStdWString()]() {
        QMutexLocker one(&startLock);
        std::wstring command;
        {
            QMutexLocker locker(&latestLock);
            command.swap(latest);
        }
        if (command.empty())
            return;
        STARTUPINFOW start = {};
        start.cb = sizeof(start);
        // (no "busy" pointer for a program without a window, #266)
        start.dwFlags = STARTF_FORCEOFFFEEDBACK;
        PROCESS_INFORMATION made = {};
        if (!CreateProcessW(program.c_str(), command.data(), nullptr, nullptr, FALSE,
                            CREATE_UNICODE_ENVIRONMENT | CREATE_NEW_CONSOLE, nullptr, nullptr, &start, &made))
            return;
        CloseHandle(made.hThread);
        CloseHandle(made.hProcess);
    });
    return true;
}
#endif

QIcon MainCtx::logoIcon(const qt_intf_t *intf)
{
    // as the pages draw it (VLCStyle.redesign.logoColor and logoTile): the
    // color of the scheme shown, and the design's own in high contrast
    const QIcon design(QStringLiteral(":/logo/vlc.svg"));
    const MainCtx *ctx = intf ? intf->p_mi : nullptr;
    if (!ctx || (ctx->m_stylePalette && ctx->m_stylePalette->highContrast()))
        return design;
    const QColor color = ctx->paletteLogo();
    const QString hex = color.isValid() ? color.name(QColor::HexRgb).mid(1) : QStringLiteral("d37918");
    const QString tile = ctx->paletteLogoTile();
    if (tile.isEmpty() && hex == QLatin1String("d37918"))
        return design;
    // (kept: the dialogs ask again at every change of the palette, a color
    // dragged in the theme editor too, and the icon is drawn in ten sizes)
    static QString keptLook;
    static QIcon kept;
    const QString look = tile.isEmpty() ? hex : hex + QLatin1Char('-') + tile;
    if (look != keptLook)
    {
        kept = ImageHelper::loadLogoIcon(look, true);
        keptLook = look;
    }
    return kept;
}

#if defined(_WIN32) && !defined(VLC_WINSTORE_APP)
// The video window of its own ("Play video inside main window" off) is made by
// the core with the icon inside vlc.exe: the colored one is left where it
// looks first (modules/video_output/win32/window.c, which takes a copy)
static void shareLogoIcon(qt_intf_t *intf, const QString &look)
{
    vlc_object_t *root = VLC_OBJECT(vlc_object_instance(intf));
    var_Create(root, "redesign-window-icon", VLC_VAR_ADDRESS);
    const HICON old = static_cast<HICON>(var_GetAddress(root, "redesign-window-icon"));
    const int side = GetSystemMetrics(SM_CXICON);
    var_SetAddress(root, "redesign-window-icon", look.isEmpty() ? nullptr
        : QApplication::windowIcon().pixmap(QSize(side, side), 1.0).toImage().toHICON());
    if (old)
        DestroyIcon(old);
}
#endif

#if defined(Q_OS_UNIX) && !defined(Q_OS_DARWIN) && !defined(Q_OS_ANDROID)
// The launcher, the dock and the list of applications of a desktop draw the
// icon the package's desktop entry names (Icon=<id>: extras/juxtopposed/
// linux-packages.sh), which they look up in the icon folders: the user's own
// before the system's. The look goes there under that name, in the sizes the
// package has and as a vector, and is taken away again with the look.
//  - only from the installed package's own copy (a .deb or an .rpm, which
//    has the package-kind file beside its folders) and beside its desktop
//    entry: a copy run from a folder has no entry, and one of that name can
//    be another copy's, as the Flatpak's is on the host; inside Flatpak the
//    user's folder is the sandbox's own, which no desktop reads;
//  - never over a file of that name this did not write: the vector says at
//    its end which look it was written for, and without that line the files
//    are somebody's own. (Said by the file and not by the settings: settings
//    taken away would leave the files as somebody's own for good.)
static void writeDesktopLogoIcons(const QString &look)
{
    const QString id = QStringLiteral(VLC_REDESIGN_FLATPAK_ID);
    const QString data = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (data.isEmpty() || qEnvironmentVariableIsSet("FLATPAK_ID") || qEnvironmentVariableIsSet("SNAP"))
        return;
    if (!QFile::exists(QCoreApplication::applicationDirPath() + QStringLiteral("/../package-kind")))
        return;
    const QString theme = data + QStringLiteral("/icons/hicolor");
    QStringList files{ theme + QStringLiteral("/scalable/apps/") + id + QStringLiteral(".svg") };
    static const int sides[] = { 16, 22, 24, 32, 48, 64, 128, 256, 512 };
    for (const int side : sides)
        // (in one call: one after the other would fill a "%2" of the folder's own name)
        files << QStringLiteral("%1/%2x%2/apps/%3.png").arg(theme, QString::number(side), id);
    const bool entry = !QStandardPaths::locate(QStandardPaths::ApplicationsLocation,
                                               id + QStringLiteral(".desktop")).isEmpty();
    const QString wanted = entry ? look : QString();
    const QByteArray mark = "<!-- VLC Redesign wrote this icon for the look ";
    QString written;
    bool ours = false, all = true, any = false;
    {
        QFile vector(files.first());
        const QByteArray text = vector.open(QIODevice::ReadOnly) ? vector.read(1 << 20) : QByteArray();
        // (from the start: QByteArray::lastIndexOf of Qt 6.4 reads outside a
        // text that is shorter than what it looks for)
        const qsizetype at = text.indexOf(mark), end = at < 0 ? -1 : text.indexOf(" -->", at);
        ours = at >= 0 && end > at;
        if (ours)
            written = QString::fromLatin1(text.mid(at + mark.size(), end - at - mark.size()));
    }
    for (const QString &file : std::as_const(files))
    {
        const bool there = QFile::exists(file);
        all = all && there;
        any = any || there;
    }
    if (any && !ours)
        return; // (somebody's own icon)
    if (wanted.isEmpty() ? !any : (wanted == written && all))
        return;
    // (the vector is what says the files are this one's, so it goes last and
    // comes first: a run that stops half-way leaves a set the next start
    // knows as its own and finishes)
    if (wanted.isEmpty())
        for (qsizetype i = files.size() - 1; i >= 0; --i)
        {
            const QString &file = files.at(i);
            if (QFile::exists(file) && !QFile::remove(file))
                break;
            // (the folders made for it, when nothing else is in them)
            QDir().rmdir(QFileInfo(file).path());
            QDir().rmdir(QFileInfo(QFileInfo(file).path()).path());
        }
    else
    {
        // (whole or not at all: an icon half written is a broken picture in
        // the launcher)
        const auto save = [](const QString &file, const QByteArray &bytes) {
            QSaveFile out(file);
            return !bytes.isEmpty() && QDir().mkpath(QFileInfo(file).path())
                   && out.open(QIODevice::WriteOnly) && out.write(bytes) == bytes.size() && out.commit();
        };
        // (first for no look, which a start reads as "not whole yet", and for
        // the look once every size is there)
        const QByteArray vector = ImageHelper::logoSvg(wanted);
        const auto marked = [&vector, &mark](const QByteArray &name) {
            QByteArray bytes = vector;
            bytes += mark;
            bytes += name;
            bytes += " -->\n";
            return bytes;
        };
        bool whole = !vector.isEmpty() && save(files.first(), marked(QByteArray()));
        for (qsizetype i = 1; i < files.size() && whole; ++i)
        {
            QByteArray bytes;
            QBuffer png(&bytes);
            whole = png.open(QIODevice::WriteOnly) && ImageHelper::logoImage(wanted, sides[i - 1]).save(&png, "PNG")
                    && save(files.at(i), bytes);
        }
        if (whole)
            save(files.first(), marked(wanted.toLatin1()));
    }
    // (the desktops read a folder of icons again when its time changes)
    ::utime(QFile::encodeName(theme).constData(), nullptr);
}
#endif

void MainCtx::updateLogoIcon(const QString &choice, const QString &theme, bool asked)
{
    const QString look = choice == RedesignPalette::customChoice()
        ? RedesignPalette::iconLook(RedesignPalette::parse(theme)) : QString();
#if defined(_WIN32) && !defined(VLC_WINSTORE_APP)
    const QString helperKey = QStringLiteral("redesign/logo-icons-version");
    const bool again = getSettings()->value(helperKey).toString() != QLatin1String(VLC_REDESIGN_VERSION);
    if ((updateSystemLogoIcons(look, asked, again) || look.isEmpty()) && again)
        setSettingValue(helperKey, QStringLiteral(VLC_REDESIGN_VERSION));
#elif defined(Q_OS_UNIX) && !defined(Q_OS_DARWIN) && !defined(Q_OS_ANDROID)
    Q_UNUSED(asked);
    writeDesktopLogoIcons(look);
#else
    Q_UNUSED(asked);
#endif
    if (look == m_logoIconLook)
        return;
    m_logoIconLook = look;
    QApplication::setWindowIcon(!look.isEmpty() ? ImageHelper::loadLogoIcon(look)
        : QIcon::fromTheme(QStringLiteral("vlc"), QIcon(QStringLiteral(":/logo/vlc.svg"))));
#if defined(_WIN32) && !defined(VLC_WINSTORE_APP)
    shareLogoIcon(p_intf, look);
#endif
    emit logoIconChanged();
}

QString MainCtx::paletteThemeText(const QString &choice, const QColor &accent) const
{
    if (choice == RedesignPalette::customChoice())
    {
        const QString theme = getSettings()->value(QStringLiteral("redesign/theme")).toString();
        if (!theme.trimmed().isEmpty())
            return theme;
    }
    return RedesignPalette::themeText(choice == RedesignPalette::slateChoice() ? RedesignPalette::slateTint()
                                                                              : RedesignPalette::Tint(),
                                      accent);
}

QString MainCtx::paletteThemeFromColor(const QColor &color, const QColor &accent) const
{
    return RedesignPalette::themeText(RedesignPalette::tintFrom(color), accent);
}

QColor MainCtx::readableAccent(const QColor &color) const
{
    return RedesignAccent::readable(color);
}

QColor MainCtx::slateAccent() const
{
    return RedesignPalette::slateAccent();
}

QColor MainCtx::systemAccent() const
{
    return m_redesignAccent ? m_redesignAccent->systemAccent() : RedesignAccent::defaultAccent();
}

void MainCtx::setSettingValue(const QString &key, const QVariant &value)
{
    // A value that is already kept is not set again: QSettings then writes
    // the whole file once more, flushed to the disk, on the interface's
    // thread. Every page left set its sort that way (a hitch at each change
    // of page on a slow disk). A number or a switch is read back as text.
    if (settings->contains(key))
    {
        const QVariant kept = settings->value(key);
        bool same = kept == value;
        if (!same && kept.typeId() == QMetaType::QString)
        {
            switch (value.typeId())
            {
            case QMetaType::Bool: case QMetaType::Int: case QMetaType::UInt:
            case QMetaType::LongLong: case QMetaType::ULongLong: case QMetaType::Double:
            case QMetaType::QString:
                same = kept.toString() == value.toString();
                break;
            default:
                break;
            }
        }
        if (same)
            return;
    }
    settings->setValue(key, value);
    emit settingValueChanged(key);
}

void MainCtx::removeSettingValue(const QString &key)
{
    settings->remove(key);
    emit settingValueChanged(key);
}

void MainCtx::setAttachedToolTip(QObject *toolTip)
{
    // See QQuickToolTipAttachedPrivate::instance(bool create)
    assert(toolTip);

    // Prevent possible invalid down-casting:
    assert(toolTip->inherits("QQuickToolTip"));

    QQmlEngine* const engine = qmlEngine(toolTip);
    assert(engine);
    assert(engine->objectOwnership(toolTip) == QQmlEngine::ObjectOwnership::JavaScriptOwnership);

    // Dynamic internal property:
#if QT_VERSION < QT_VERSION_CHECK(6, 12, 0)
    static const char* const name = "_q_QQuickToolTip";
#else
    static const char* const name = "_q_shared_QQuickToolTip";
#endif

    if (const auto obj = engine->property(name).value<QObject *>())
    {
        if (engine->objectOwnership(obj) == QQmlEngine::ObjectOwnership::CppOwnership)
            obj->deleteLater();
    }

    // setProperty() will return false, so there is no
    // need to check the return value:
    engine->setProperty(name, QVariant::fromValue(toolTip));

    // Check if the attached tooltip is actually the
    // one that is set
#ifndef NDEBUG
    QMetaObject::invokeMethod(toolTip, [toolTip]() {
        const auto engine = qmlEngine(toolTip);
        if (Q_UNLIKELY(!engine)) // Very unlikely, if not impossible
            return;
        QQmlComponent component(engine);
        component.setData(QByteArrayLiteral("import QtQuick; import QtQuick.Templates as T; Item { }"), {});
        QObject* const obj = component.create();
        assert(obj);
        // Consider disabling setting of custom attached
        // tooltip if the following assertion fails:
        if (QQmlProperty::read(obj, QStringLiteral("T.ToolTip.toolTip"), qmlContext(obj)).value<QObject*>() != toolTip)
            qmlWarning(obj) << "Could not set self as custom ToolTip!";
        obj->deleteLater();
    }, Qt::QueuedConnection);
#endif
}

QString MainCtx::volumeSliderColors() const
{
    const auto sliderColors = var_InheritString(p_intf, "qt-slider-colours");

    if (Q_UNLIKELY(!sliderColors))
        return {};

    return QString::fromUtf8(vlc::wrap_cptr(sliderColors).get());
}

QString MainCtx::redesignFontFamily() const
{
    return RedesignMenuStyle::fontFamily();
}

QString MainCtx::redesignMonoFontFamily() const
{
    return RedesignMenuStyle::monoFontFamily();
}

MainCtx::MainInterfaceMode MainCtx::getEffectiveMainInterfaceMode() const {
    //priority applies across modes
    if (m_mainInterfaceModes & MainCtx::MAININTERFACE_MODE_MINIMAL)
        return MAININTERFACE_MODE_MINIMAL;
    else if (m_mainInterfaceModes & MAININTERFACE_MODE_PLAYER)
        return MAININTERFACE_MODE_PLAYER;
    else if (m_mainInterfaceModes & MAININTERFACE_MODE_MAINDISPLAY)
        return MAININTERFACE_MODE_MAINDISPLAY;
    else
        return MAININTERFACE_MODE_INVALID;
}

double MainCtx::dp(const double px, const double scale)
{
    return std::round(px * scale);
}

double MainCtx::dp(const double px) const
{
    return dp(px, m_intfScaleFactor);
}

bool MainCtx::useXmasCone() const
{
    // VLC Redesign: the app icon is the designer's logo all year (upstream's
    // seasonal cones are not drawn)
    return false;
}

bool WindowStateHolder::holdFullscreen(QWindow *window, Source source, bool hold)
{
    QVariant prop = window->property("__windowFullScreen");
    bool ok = false;
    unsigned fullscreenCounter = prop.toUInt(&ok);
    if (!ok)
        fullscreenCounter = 0;

    if (hold)
        fullscreenCounter |= source;
    else
        fullscreenCounter &= ~source;

    Qt::WindowStates oldflags = window->windowStates();
    Qt::WindowStates newflags;

    if( fullscreenCounter != 0 )
        newflags = oldflags | Qt::WindowFullScreen;
    else
        newflags = oldflags & ~Qt::WindowFullScreen;

    window->setProperty("__windowFullScreen", QVariant::fromValue(fullscreenCounter));

    if( newflags != oldflags )
    {
        window->setWindowStates( newflags );
    }

    return fullscreenCounter != 0;
}

bool WindowStateHolder::holdsFullscreen(const QWindow *window, Source source)
{
    bool ok = false;
    const unsigned holders = window->property("__windowFullScreen").toUInt(&ok);
    return ok && (holders & source) != 0;
}

bool WindowStateHolder::holdOnTop(QWindow *window, Source source, bool hold)
{
    QVariant prop = window->property("__windowOnTop");
    bool ok = false;
    unsigned onTopCounter = prop.toUInt(&ok);
    if (!ok)
        onTopCounter = 0;

    if (hold)
        onTopCounter |= source;
    else
        onTopCounter &= ~source;

#ifdef _WIN32
    if (!window->handle()) // do not call hold on top if there is no platform window
        return false;
#endif

    if( onTopCounter != 0 )
    {
#ifdef _WIN32
        // Qt::WindowStaysOnTopHint is broken on Windows: QTBUG-133034, QTBUG-132522.
        // Reported to be fixed by Qt 6.9, but needs additional checking if the solution does not interfere with `CSDWin32EventHandler`.
        SetWindowPos(reinterpret_cast<HWND>(window->winId()), HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
#else
        window->setFlag(Qt::WindowStaysOnTopHint, true);
#endif
    }
    else
    {
#ifdef _WIN32
        // Qt::WindowStaysOnTopHint is broken on Windows: QTBUG-133034, QTBUG-132522.
        // Reported to be fixed by Qt 6.9, but needs additional checking if the solution does not interfere with `CSDWin32EventHandler`.
        SetWindowPos(reinterpret_cast<HWND>(window->winId()), HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
#else
        window->setFlag(Qt::WindowStaysOnTopHint, false);
#endif
    }

    window->setProperty("__windowOnTop", QVariant::fromValue(onTopCounter));

    return onTopCounter != 0;
}

double MainCtx::artistAlbumsWidth() const
{
    return dp(m_artistAlbumsWidth);
}

void MainCtx::setArtistAlbumsWidth(double newArtistAlbumsWidth)
{
    double unscaledValue = newArtistAlbumsWidth / getIntfScaleFactor();
    if (qFuzzyCompare(m_artistAlbumsWidth, unscaledValue))
        return;

    m_artistAlbumsWidth = unscaledValue;
    emit artistAlbumsWidthChanged( dp(m_artistAlbumsWidth) );
}

#ifdef UPDATE_CHECK
UpdateModel* MainCtx::getUpdateModel() const
{
    if (!m_updateModel)
    {
        m_updateModel = std::make_unique<UpdateModel>(p_intf);

        connect(m_updateModel.get(), &UpdateModel::updateStatusChanged, this, [this](){
            // No-op, modern update pane opens itself automatically when status changes.
            // However, the old update dialog is used as fallback in case for any reason
            // the modern pane is not available.

            const auto openLegacyDialogIfNecessary = [&]() {
                // Fallback:

                if (Q_LIKELY(p_intf &&
                             p_intf->p_compositor &&
                             p_intf->p_compositor->quickWindow() &&
                             p_intf->p_compositor->quickWindow()->contentItem()))
                {
                    const auto target = p_intf->p_compositor->quickWindow()->contentItem();
                    QMetaObject::invokeMethod(target, [target]() {
                        const auto updatePaneLoader = target->findChild<QQuickItem*>(QStringLiteral("updatePaneLoader"));
                        const auto updateButtonLoader = target->findChild<QQuickItem*>(QStringLiteral("updateButtonLoader"));
                        if ((!updatePaneLoader || (updatePaneLoader->property("status").toInt() != 1 /* Loader.Ready */)) &&
                            (!updateButtonLoader || (updateButtonLoader->property("status").toInt() != 1 /* Loader.Ready */)))
                        {
                            qDebug("No acknowledgement from the modern update loader, falling back to the old update dialog.");
                            THEDP->updateDialog(DialogsProvider::Show);
                        }
                    }, Qt::QueuedConnection);
                }
                else
                {
                    qDebug("Compositor is not available, falling back to the old update dialog.");
                    THEDP->updateDialog();
                }
            };

            if (m_updateModel->explicitCheck())
            {
                if (m_updateModel->updateStatus() != UpdateModel::Unchecked)
                    openLegacyDialogIfNecessary();
            }
            else
            {
                if (m_updateModel->updateStatus() == m_updateModel->updateStatusOnAcknowledgment())
                    return; // already dismissed with the same status

                switch (m_updateModel->updateStatus())
                {
                case UpdateModel::UpToDate:
                case UpdateModel::Unchecked:
                case UpdateModel::Checking:
                    break;
                case UpdateModel::NeedUpdate:
                    qWarning() << "Need update";
                    [[fallthrough]];
                default:
                    openLegacyDialogIfNecessary();
                }
            }
        });
    }

    return m_updateModel.get();
}
#endif
