#include "mainui.hpp"

#include <cassert>

#include <QAccessible>
#include <QGuiApplication>
#include <QQuickWindow>
#include <QSet>
#include <QTimer>

#include "maininterface/navigationmodel.hpp"

#include "medialibrary/medialib.hpp"
#include "medialibrary/mlqmltypes.hpp"
#include "medialibrary/mlcustomcover.hpp"
#include "medialibrary/mlalbummodel.hpp"
#include "medialibrary/mlartistmodel.hpp"
#include "medialibrary/mlaudiomodel.hpp"
#include "medialibrary/mlgenremodel.hpp"
#include "medialibrary/mlurlmodel.hpp"
#include "medialibrary/mlmediamodel.hpp"
#include "medialibrary/mlvideomodel.hpp"
#include "medialibrary/mlrecentmediamodel.hpp"
#include "medialibrary/mlrecentvideomodel.hpp"
#include "medialibrary/mlrecentaudiomodel.hpp"
#include "medialibrary/mlfrequentfoldersmodel.hpp"
#include "medialibrary/mlfoldersmodel.hpp"
#include "medialibrary/mlvideogroupsmodel.hpp"
#include "medialibrary/mlvideofoldersmodel.hpp"
#include "medialibrary/mlplaylistlistmodel.hpp"
#include "medialibrary/mlplaylistmodel.hpp"
#include "medialibrary/mlplaylist.hpp"
#include "medialibrary/mlbookmarkmodel.hpp"
#include "medialibrary/mlsubtitleassociations.hpp"
#include "medialibrary/mlopensubtitles.hpp"
#include "medialibrary/mlsubtitlebatch.hpp"

#include "player/player_controller.hpp"
#include "player/waveform.hpp"
#include "player/subtitle_cues.hpp"
#include "player/local_folder_model.hpp"
#include "player/delay_estimator.hpp"


#include "playlist/playlist_model.hpp"
#include "playlist/playlist_controller.hpp"

#include "util/csdmenu.hpp"
#include "util/item_key_event_filter.hpp"
#include "util/imageluminanceextractor.hpp"
#include "util/keyhelper.hpp"
#include "style/systempalette.hpp"
#include "style/vlcicons.hpp"
#include "util/navigation_history.hpp"
#include "util/flickable_scroll_handler.hpp"
#include "util/kirigamiwheelhandler.hpp"
#include "util/color_svg_image_provider.hpp"
#include "util/effects_image_provider.hpp"
#include "util/vlcaccess_image_provider.hpp"
#include "util/thumbnail_image_provider.hpp"
#include "util/redesign_icon_provider.hpp"
#include "util/redesign_updater.hpp"
#include "iptv/iptv_addon.hpp"
#include "util/redesign_feedback.hpp"
#include "util/subtitle_preferences.hpp"
#include "player/subtitle_finder.hpp"
#include "util/renderer_manager.hpp"
#include "util/csdbuttonmodel.hpp"
#include "util/vlctick.hpp"
#include "util/list_selection_model.hpp"
#include "util/ui_notifier.hpp"
#include "util/textureproviderobserver.hpp"
#include "util/textureproviderindirection.hpp"
#include "util/sgmanipulator.hpp"
#include "util/pointingtooltipattached.hpp"
#include "util/accessible_compat_attached.hpp"
#ifdef QT_QUICK_PRIVATE
#include "widgets/native/shadereffectext.hpp"
#else
#warning "Qt Quick private headers are not available, batch rendering will not be applicable in some cases."
#endif

#include "dialogs/help/aboutmodel.hpp"
#include "dialogs/dialogs_provider.hpp"
#include "dialogs/dialogs/dialogmodel.hpp"
#ifdef UPDATE_CHECK
#include "dialogs/help/help.hpp" // UpdateModel
#endif
#include "util/vlchotkeyconverter.hpp"

#include "network/networkmediamodel.hpp"
#include "network/networkdevicemodel.hpp"
#include "network/networksourcesmodel.hpp"
#include "network/addonsmodel.hpp"
#include "network/standardpathmodel.hpp"

#include "menus/qml_menu_wrapper.hpp"

#include "widgets/native/csdthemeimage.hpp"
#include "widgets/native/filepicker.hpp"
#include "widgets/native/navigation_attached.hpp"
#include "widgets/native/viewblockingrectangle.hpp"
#include "widgets/native/roundedcornermask.hpp"
#include "widgets/native/fadingedgemask.hpp"

#include "videosurface.hpp"
#include "mainctx.hpp"
#ifdef _WIN32
#include "mainctx_win32.hpp"
#endif
#include "mainctx_submodels.hpp"

static bool g_qmlTypesAreRegistered = false;
static bool g_qmlTypesClearPending = false;

#if QT_CONFIG(accessibility)
/* Qt 6.8 on Windows: each request of a UI Automation client (a screen reader,
 * and many other tools) calls QAccessible::setActive(true) again, which every
 * observer hears, and each ScrollBar connects its Accessible increase and
 * decrease actions once more (Qt 6.9 only tells a change): over a hundred
 * connections at every media change, never freed. Once the activations stop
 * for a second, the duplicates of the scroll bars go, one of each stays. */
class ScrollBarAccessibilityFix : public QAccessible::ActivationObserver
{
public:
    ScrollBarAccessibilityFix()
    {
        m_timer.setSingleShot(true);
        m_timer.setInterval(1000);
        QObject::connect(&m_timer, &QTimer::timeout, &m_timer, [] {
            QSet<QObject *> seen;
            const auto windows = QGuiApplication::allWindows();
            for (QWindow *window : windows)
                if (auto *quickWindow = qobject_cast<QQuickWindow *>(window))
                {
                    fix(quickWindow->contentItem(), seen);
                    fix(quickWindow, seen);
                }
        });
        QAccessible::installActivationObserver(this);
    }

    ~ScrollBarAccessibilityFix() override
    {
        QAccessible::removeActivationObserver(this);
    }

    // at most once a second: the requests can go on without a pause
    void accessibilityActiveChanged(bool active) override
    {
        if (active && !m_timer.isActive())
            m_timer.start();
    }

private:
    // The items and their QObject children: the scroll bars of a closed popup
    // are out of the window's items, not out of the objects
    static void fix(QObject *object, QSet<QObject *> &seen)
    {
        if (!object || seen.contains(object))
            return;
        seen.insert(object);
        const auto children = object->children();
        if (object->inherits("QQuickScrollBar"))
        {
            // its attached Accessible is a child of it
            for (QObject *child : children)
            {
                if (!child->inherits("QQuickAccessibleAttached"))
                    continue;
                QObject::disconnect(child, SIGNAL(increaseAction()), object, nullptr);
                QObject::disconnect(child, SIGNAL(decreaseAction()), object, nullptr);
                QObject::connect(child, SIGNAL(increaseAction()), object, SLOT(increase()));
                QObject::connect(child, SIGNAL(decreaseAction()), object, SLOT(decrease()));
            }
        }
        for (QObject *child : children)
            fix(child, seen);
        if (auto *item = qobject_cast<QQuickItem *>(object))
        {
            const auto childItems = item->childItems();
            for (QQuickItem *child : childItems)
                fix(child, seen);
        }
    }

    QTimer m_timer;
};
#else
class ScrollBarAccessibilityFix {};
#endif

using  namespace vlc::playlist;

MainUI::MainUI(qt_intf_t *p_intf, MainCtx *mainCtx, QWindow* interfaceWindow,  QObject *parent)
    : QObject(parent)
    , m_intf(p_intf)
    , m_mainCtx(mainCtx)
    , m_interfaceWindow(interfaceWindow)
{
    assert(m_intf);
    assert(m_mainCtx);
    assert(m_interfaceWindow);

    registerQMLTypes();

#if QT_CONFIG(accessibility)
    m_scrollBarAccessibilityFix = std::make_unique<ScrollBarAccessibilityFix>();
#endif

    // FIXME: Since Qt 6.6, Qt follows a different approach for scrolling. This new approach has
    //        caused a lot of frustration (QTBUG-116388, QTBUG-129948, QTBUG-120038). However,
    //        the previous scrolling behavior was not perfect either, so we have not been opting
    //        in to use the previous behavior. That being said, the new approach broke scrolling
    //        with views that has sections completely, so we don't have any option besides using
    //        the previous scrolling implementation. The new approach (b1766d9), `Flickable:
    //        Proportional wheel scrolling if deceleration is large` tells that the previous
    //        deceleration value was 5000. In this case, we use 10000 instead to not make scrolling
    //        as loose as it was before (which was apparently the main reason of coming up with the
    //        new approach). Setting this environment variable to any value lower than 15000
    //        reportedly (and evidently) brings back the old behavior, and does not continue
    //        using the new approach with the deceleration set (which is what we want to fix
    //        scrolling when there are sections).
    {
        const auto envFlickableWheelDeceleration = "QT_QUICK_FLICKABLE_WHEEL_DECELERATION";
        if (qEnvironmentVariableIsEmpty(envFlickableWheelDeceleration))
            qputenv(envFlickableWheelDeceleration, QByteArrayLiteral("10000"));
    }
}

MainUI::~MainUI()
{
    if (!m_engineBound)
    {
        // If the global engine is dead, we assume no other QML engine exists hence can clear the
        // types. Note that there may be multiple QML engines co-existing, but the global engine
        // is expected to outlive the others.
        clearQMLTypes();
    }
    else
    {
        // The engine is still alive, the types can't be cleared yet
        // Qt 6.8 still references theses types when destroying the QQmlEngine (after the QObject::destroyed signal)
        // we can clear them manually in qt.cpp after the compositor (and the engine) is destroyed
        g_qmlTypesClearPending = true;
    }
}

bool MainUI::setup(QQmlEngine* engine)
{
    m_engineBound = engine;

    // a new language: every qsTr() of the interface again
    connect(m_mainCtx, &MainCtx::interfaceLanguageChanged, engine, &QQmlEngine::retranslate);

    if (m_mainCtx->hasMediaLibrary())
    {
        engine->addImageProvider(MLCustomCover::providerId, new MLCustomCover(m_mainCtx->getMediaLibrary()));
    }

    engine->addImageProvider(EffectsImageProvider::providerId, new EffectsImageProvider());
    engine->addImageProvider(SVGColorImageImageProvider::providerId, new SVGColorImageImageProvider());
    engine->addImageProvider(VLCAccessImageProvider::providerId, new VLCAccessImageProvider());
    // the logos of the channels (Live TV), from the cache of its add-on
    if (m_iptv && m_iptv->available())
        engine->addImageProvider(QStringLiteral("iptvlogo"), new IptvLogoProvider(m_iptv->bridge()));
    engine->addImageProvider(QLatin1String(ThumbnailImageProvider::providerId),
                             new ThumbnailImageProvider(m_intf));
    // Icons of the redesign in the light theme
    engine->addImageProvider(QLatin1String(RedesignIconProvider::providerId), new RedesignIconProvider());
    // a custom theme's own icons (a PNG written in the theme)
    engine->addImageProvider(QLatin1String(ThemeIconProvider::providerId), new ThemeIconProvider());
    engine->addUrlInterceptor(new RedesignIconInterceptor(m_mainCtx, engine));

    // (the start-up's steps in the log: where a slow start spends its time)
    const vlc_tick_t loadStart = vlc_tick_now();
    m_component  = new QQmlComponent(engine, QStringLiteral("qrc:/qt/qml/VLC/MainInterface/MainInterface.qml"), QQmlComponent::PreferSynchronous, engine);
    msg_Dbg(m_intf, "startup: the interface's QML loaded in %" PRId64 " ms",
            MS_FROM_VLC_TICK(vlc_tick_now() - loadStart));
    if (m_component->isLoading())
    {
        msg_Warn(m_intf, "component is still loading");
    }

    if (m_component->isError())
    {
        for(auto& error: m_component->errors())
            msg_Err(m_intf, "qml loading %s %s:%u", qtu(error.description()), qtu(error.url().toString()), error.line());
#ifdef QT_STATIC
            assert( !"Missing qml modules from qt contribs." );
#else
            msg_Err( m_intf, "Install missing modules using your packaging tool" );
#endif
        return false;
    }
    return true;
}

QQuickItem* MainUI::createRootItem()
{
    if (m_rootItem)
        return m_rootItem;

    assert(m_component);

    const vlc_tick_t createStart = vlc_tick_now();
    QObject* rootObject = m_component->create();
    msg_Dbg(m_intf, "startup: the interface's items made in %" PRId64 " ms",
            MS_FROM_VLC_TICK(vlc_tick_now() - createStart));
    if (m_component->isError())
    {
        for(auto& error: m_component->errors())
            msg_Err(m_intf, "qml loading %s %s:%u", qtu(error.description()), qtu(error.url().toString()), error.line());
        goto end;
    }

    if (rootObject == nullptr)
    {
        msg_Err(m_intf, "unable to create main interface, no root item");
        goto end;
    }
    m_rootItem = qobject_cast<QQuickItem*>(rootObject);
    if (!m_rootItem)
    {
        msg_Err(m_intf, "unexpected type of qml root item");
        goto end;
    }

end:
    delete m_component; // No need to have the component around anymore.
    return m_rootItem;
}

void MainUI::registerQMLTypes()
{
    // types of a previous instance whose engine is now destroyed
    clearPendingQMLTypes();
    assert(!g_qmlTypesAreRegistered);

    // the user's subtitle languages: in Settings and the setup (VLC.Util),
    // and for the online search (VLC.Player)
    SubtitlePreferences *subtitlePreferences = new SubtitlePreferences(m_intf, this);

    {
        const char* uri = "VLC.MainInterface";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.MainInterface
        assert(MainCtx::getInstance());
        qmlRegisterTypesAndRevisions<MainCtx>(uri, versionMajor);
#ifdef _WIN32
        assert(dynamic_cast<MainCtxWin32*>(m_mainCtx));
        qmlRegisterAnonymousType<MainCtxWin32>(uri, versionMajor);
#endif
        qmlRegisterTypesAndRevisions<SearchCtx>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<SortCtx>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<SidePanelCtx>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<UINotifier>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<NavigationHistory>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<VideoSurface>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<BaseModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<VLCVarChoiceModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<CSDButton>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<CSDButtonModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<CSDMenu>( uri, versionMajor);
        qmlRegisterTypesAndRevisions<NavigationAttached>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<AboutModel>( uri, versionMajor );
        qmlRegisterSingletonInstance<RedesignUpdater>(uri, versionMajor, versionMinor, "RedesignUpdater",
                                                      new RedesignUpdater(m_intf, this));
        qmlRegisterSingletonInstance<RedesignFeedback>(uri, versionMajor, versionMinor, "RedesignFeedback",
                                                       new RedesignFeedback(m_intf, this));
#ifdef UPDATE_CHECK
        qmlRegisterTypesAndRevisions<UpdateModel>( uri, versionMajor );
#endif
        // Live TV: inert (nothing loaded) when its add-on is missing or off
        m_iptv = new IptvAddon(m_intf, this);
        qmlRegisterSingletonInstance<IptvAddon>(uri, versionMajor, versionMinor, "Iptv", m_iptv);
        qmlRegisterUncreatableType<IptvChannelModel>(uri, versionMajor, versionMinor, "IptvChannelModel",
                                                     "the channels of Live TV (Iptv.channelModel)");

        qmlRegisterTypesAndRevisions<NavigationModel>( uri, versionMajor);
        qmlRegisterTypesAndRevisions<NavigationBarContextMenu>( uri, versionMajor );

        // Foreign types:
        qmlRegisterTypesAndRevisions<vlc::QAbstractProxyModelForeign>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<vlc::QWindowForeign>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<vlc::QScreenForeign>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<vlc::QSortFilterProxyModelForeign>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<vlc::QMessageBoxForeign>( uri, versionMajor );

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    registerDialogTypes();

    {
        const char* uri = "VLC.Menus";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.Menus
        qmlRegisterTypesAndRevisions<StringListMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<SortMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<SortMenuVideo>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<SortMenuAlbums>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<QmlGlobalMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<QmlMenuBar>( uri, versionMajor );

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    {
        const char* uri = "VLC.Player";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.Player
        qmlRegisterType<Waveform>(uri, versionMajor, versionMinor, "Waveform");
        // (VLC Redesign) the waveforms analyzed are kept between runs, in VLC's cache folder (the portable
        // copy's own): a song heard before shows its waveform at once
        if (char *cache = config_GetUserDir(VLC_CACHE_DIR))
        {
            Waveform::setCacheFolder(QString::fromUtf8(cache) + QStringLiteral("/waveforms"));
            free(cache);
        }
        qmlRegisterType<SubtitleCues>(uri, versionMajor, versionMinor, "SubtitleCues");
        qmlRegisterType<LocalFolderModel>(uri, versionMajor, versionMinor, "LocalFolderModel");
        qmlRegisterTypesAndRevisions<TrackListModel>( uri, versionMajor );
        qmlRegisterUncreatableType<RendererManager>(uri, versionMajor, versionMinor, "RendererManager", "the devices to cast to (Player.rendererManager)" );
        qmlRegisterTypesAndRevisions<TitleListModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<ChapterListModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<ProgramListModel>( uri, versionMajor );
        assert(MainPlayerController::getInstance());
        qmlRegisterTypesAndRevisions<PlayerController>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<MainPlayerController>(uri, versionMajor);
        qmlRegisterSingletonInstance<SubtitleFinder>(uri, versionMajor, versionMinor, "SubtitleFinder",
                                                     new SubtitleFinder(m_intf, m_intf->p_mainPlayerController,
                                                                        subtitlePreferences, this));
        qmlRegisterTypesAndRevisions<TimedText>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<PlayerHighResolutionTimeUpdater>( uri, versionMajor );
        // The enums (VLCTick.ForceHours...) are in the meta object of the gadget
        // itself: the one of the foreign namespace has none
        qmlRegisterUncreatableMetaObject(VLCTick::staticMetaObject, uri, versionMajor, versionMinor, "VLCTick", "Not Instantiable" );
        qmlRegisterTypesAndRevisions<VLCDuration>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<VLCTime>(uri, versionMajor);

        qmlRegisterTypesAndRevisions<QmlBookmarkMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<QmlProgramMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<QmlRendererMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<QmlSubtitleMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<QmlAudioMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<QmlAudioContextMenu>( uri, versionMajor );

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    registerPlayerControlTypes();

    {
        const char* uri = "VLC.Playlist";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.Playlist
        qmlRegisterTypesAndRevisions<PlaylistItem>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<PlaylistListModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<PlaylistContextMenu>( uri, versionMajor );

        assert(MainPlaylistController::getInstance());
        qmlRegisterTypesAndRevisions<PlaylistController>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<MainPlaylistController>(uri, versionMajor);

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    {
        const char* uri = "VLC.Network";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.Network
        qmlRegisterTypesAndRevisions<NetworkMediaModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<NetworkDeviceModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<NetworkSourcesModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<AddonsModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<StandardPathModel>( uri, versionMajor );

        qmlRegisterTypesAndRevisions<MLFoldersBaseModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLFoldersModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLBannedFoldersModel>( uri, versionMajor );

        qmlRegisterTypesAndRevisions<NetworkMediaContextMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<NetworkDeviceContextMenu>( uri, versionMajor );

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    {
        const char* uri = "VLC.Style";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.Style
        qmlRegisterTypesAndRevisions<ColorSchemeModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<ColorContext>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<ColorProperty>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<SystemPalette>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<VLCIcons>( uri, versionMajor );

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    {
        const char* uri = "VLC.Util";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.Util
        qmlRegisterTypesAndRevisions<QmlKeyHelper>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<Effects>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<SVGColorImageBuilder>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<SVGColorImage>(uri, versionMajor);
        qmlRegisterTypesAndRevisions<VLCAccessImage>(uri, versionMajor);
        qmlRegisterSingletonInstance<VLCThumbnail>(uri, versionMajor, versionMinor, "VLCThumbnail", new VLCThumbnail(this));
        qmlRegisterSingletonInstance<SubtitlePreferences>(uri, versionMajor, versionMinor, "SubtitlePreferences",
                                                          subtitlePreferences);
        qmlRegisterTypesAndRevisions<DelayEstimator>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<WheelToVLCConverter>( uri, versionMajor );

        qmlRegisterTypesAndRevisions<ImageLuminanceExtractor>( uri, versionMajor );

        qmlRegisterTypesAndRevisions<ItemKeyEventFilter>( uri, versionMajor );

        // WARNING: This type is deprecated, do not use it.
        qmlRegisterTypesAndRevisions<FlickableScrollHandler>( uri, versionMajor );

        {
            if (var_InheritBool(m_intf, "qt-use-scroll-handler")) {
                qmlRegisterTypesAndRevisions<Kirigami::WheelHandler>( uri, versionMajor );
            } else {
                qmlRegisterType<DummyFlickableScrollHandler>(uri, versionMajor, versionMinor, "FlickableScrollHandler");
            }
        }

        qmlRegisterTypesAndRevisions<ListSelectionModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<TextureProviderObserver>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<TextureProviderIndirection>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<SGManipulator>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<AccessibleCompatAttached>( uri, versionMajor );

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    {
        const char* uri = "VLC.Widgets";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.Widgets
        qmlRegisterTypesAndRevisions<CSDThemeImage>( uri, versionMajor );
        qmlRegisterType<FilePicker>(uri, versionMajor, versionMinor, "FilePicker");
        qmlRegisterTypesAndRevisions<ViewBlockingRectangle>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<RoundedCornerMask>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<FadingEdgeMask>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<PointingToolTipAttached>( uri, versionMajor );
#ifdef QT_QUICK_PRIVATE
        qmlRegisterTypesAndRevisions<ShaderEffectExt>(uri, versionMajor);
#endif

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    if (m_mainCtx->hasMediaLibrary())
    {
        const char* uri = "VLC.MediaLibrary";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.MediaLibrary
        assert(MediaLib::getInstance());
        qmlRegisterTypesAndRevisions<MediaLib>(uri, versionMajor);

        qmlRegisterTypesAndRevisions<MLItemId>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLBaseModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLAlbumModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLArtistModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLAudioModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLGenreModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLUrlModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLMediaModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLVideoModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLRecentVideoModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLVideoGroupsModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLVideoFoldersModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLPlaylistListModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLPlaylistModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLBookmarkModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<MLRecentMediaModel>( uri, versionMajor );
        qmlRegisterType<MLRecentAudioModel>( uri, versionMajor, versionMinor, "MLRecentAudioModel" );
        qmlRegisterType<MLFrequentFoldersModel>( uri, versionMajor, versionMinor, "MLFrequentFoldersModel" );
        qmlRegisterType<MLSubtitleAssociations>(uri, versionMajor, versionMinor, "MLSubtitleAssociations");
        qmlRegisterType<MLOpenSubtitles>(uri, versionMajor, versionMinor, "MLOpenSubtitles");
        qmlRegisterType<MLSubtitleBatch>(uri, versionMajor, versionMinor, "MLSubtitleBatch");

        qmlRegisterTypesAndRevisions<PlaylistListContextMenu>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<PlaylistMediaContextMenu>( uri, versionMajor );

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }
    else
    {
        const char* uri = "VLC.MediaLibrary";
        const int versionMajor = 1;
        const int versionMinor = 0;

        // @uri VLC.MediaLibrary
        // Without the media library, the models that views always loaded
        // (player, menus, network stream dialog) declare must still exist
        // for these views to load: they stay without `ml` and empty. The
        // MediaLib singleton and the other types remain unavailable.
        qmlRegisterUncreatableType<MLItemId>( uri, versionMajor, versionMinor, "mediaId", "");
        qmlRegisterUncreatableType<MLBaseModel>( uri, versionMajor, versionMinor, "MLBaseModel", "ML Base Model is uncreatable." );
        qmlRegisterType<MLAudioModel>( uri, versionMajor, versionMinor, "MLAudioModel" );
        qmlRegisterType<MLVideoModel>( uri, versionMajor, versionMinor, "MLVideoModel" );
        qmlRegisterType<MLPlaylistListModel>( uri, versionMajor, versionMinor, "MLPlaylistListModel" );
        qmlRegisterType<MLPlaylistModel>( uri, versionMajor, versionMinor, "MLPlaylistModel" );
        qmlRegisterType<MLBookmarkModel>( uri, versionMajor, versionMinor, "MLBookmarkModel" );
        qmlRegisterType<MLRecentMediaModel>( uri, versionMajor, versionMinor, "MLRecentMediaModel" );

        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

    g_qmlTypesAreRegistered = true;
}

void MainUI::clearQMLTypes()
{
    qmlClearTypeRegistrations();
    g_qmlTypesAreRegistered = false;
    g_qmlTypesClearPending = false;
}

void MainUI::clearPendingQMLTypes()
{
    if (g_qmlTypesClearPending)
        clearQMLTypes();
}
