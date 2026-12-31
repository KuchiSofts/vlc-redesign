/*****************************************************************************
 * main_interface.hpp : Main Interface
 ****************************************************************************
 * Copyright (C) 2006-2010 VideoLAN and AUTHORS
 *
 * Authors: Clément Stenac <zorglub@videolan.org>
 *          Jean-Baptiste Kempf <jb@videolan.org>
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
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/

#ifndef QVLC_MAIN_INTERFACE_H_
#define QVLC_MAIN_INTERFACE_H_

#include "util/singleton.hpp"
#include "qt.hpp"

#include <QLockFile>
#include <QHash>

#include "util/redesign_palette.hpp"
#include <QtQuick/QQuickView>
#include <QApplication>
#include <QQuickItem>
#include <QColor>
#include <QImage>
#include <QRectF>
#include <QMargins>
#include <QTimer>
#include <QPointer>
#include <QJSValue>

#include <atomic>
#include <memory>

#ifdef _WIN32
# include <QRegularExpression>
# include <mutex>
#endif

#include "player/shortcut_feedback.hpp"

Q_MOC_INCLUDE( "dialogs/toolbar/controlbar_profile_model.hpp" )
Q_MOC_INCLUDE( "util/csdbuttonmodel.hpp" )
Q_MOC_INCLUDE( "playlist/playlist_controller.hpp" )
Q_MOC_INCLUDE( "maininterface/mainctx_submodels.hpp" )
Q_MOC_INCLUDE( "maininterface/videosurface.hpp" )
Q_MOC_INCLUDE( "medialibrary/medialib.hpp" )
Q_MOC_INCLUDE( "player/player_controller.hpp" )
Q_MOC_INCLUDE( "util/color_scheme_model.hpp" )
Q_MOC_INCLUDE( "style/systempalette.hpp" )
Q_MOC_INCLUDE( "util/varchoicemodel.hpp" )
#ifdef UPDATE_CHECK
Q_MOC_INCLUDE( "dialogs/help/help.hpp" )
#endif

class CSDButtonModel;
class ThemeGuardMark;
class QSettings;
class QCloseEvent;
class QKeyEvent;
class QLabel;
class QEvent;
class VideoWidget;
class VisualSelector;
class QVBoxLayout;
class QStackedLayout;
class QMenu;
class QSize;
class QTimer;
class QThread;
class QSystemTrayIcon;
class StandardPLPanel;
struct vlc_window;
class VideoSurfaceProvider;
class ControlbarProfileModel;
class SearchCtx;
class SortCtx;
class VLCSystray;
class LiveSettings;
class MediaLib;
class ColorSchemeModel;
class SystemPalette;
class RedesignAccent;
class VLCVarChoiceModel;
class SidePanelCtx;
#ifdef UPDATE_CHECK
class UpdateModel;
#endif
struct vlc_preparser_t;
class ThreadRunner;
class ModelRecoveryAgent;

namespace vlc {
namespace playlist {
}
}

class WindowStateHolder : public QObject
{
public:
    enum Source {
        INTERFACE = 1,
        VIDEO = 2,
        PIP = 4, // the small window of "Picture in Picture"
    };

    static bool holdFullscreen( QWindow* window, Source source, bool hold );

    /// whether @a source holds the window fullscreen
    static bool holdsFullscreen( const QWindow* window, Source source );


    static bool holdOnTop( QWindow* window, Source source, bool hold );

};

class MainCtx : public QObject, public QMLSingleton<MainCtx>
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(double playerPlaylistWidth READ getPlayerPlaylistWidth WRITE setPlayerPlaylistWidth NOTIFY playerPlaylistWidthChanged FINAL)
    Q_PROPERTY(SidePanelCtx* playqueuePanel READ getPlayqueuePanel CONSTANT FINAL)
    Q_PROPERTY(SidePanelCtx* navigationPanel READ getNavigationPanel CONSTANT FINAL)
    Q_PROPERTY(double artistAlbumsWidth READ artistAlbumsWidth WRITE setArtistAlbumsWidth NOTIFY artistAlbumsWidthChanged FINAL)
    Q_PROPERTY(bool interfaceAlwaysOnTop READ isInterfaceAlwaysOnTop WRITE setInterfaceAlwaysOnTop NOTIFY interfaceAlwaysOnTopChanged FINAL)
    Q_PROPERTY(bool hasEmbededVideo READ hasEmbededVideo NOTIFY hasEmbededVideoChanged FINAL)
    Q_PROPERTY(bool showRemainingTime READ isShowRemainingTime WRITE setShowRemainingTime NOTIFY showRemainingTimeChanged FINAL)
    Q_PROPERTY(VLCVarChoiceModel* extraInterfaces READ getExtraInterfaces CONSTANT FINAL)
    Q_PROPERTY(double intfScaleFactor READ getIntfScaleFactor NOTIFY intfScaleFactorChanged FINAL)
    // "Interface size" of the settings: 0 Automatic, else a percentage of
    // the design's size; and what Automatic finds for the window's screen
    Q_PROPERTY(int interfaceSize READ interfaceSize NOTIFY interfaceSizeChanged FINAL)
    Q_PROPERTY(int automaticInterfaceSize READ automaticInterfaceSize NOTIFY automaticInterfaceSizeChanged FINAL)
    Q_PROPERTY(bool mediaLibraryAvailable READ hasMediaLibrary CONSTANT FINAL)
    Q_PROPERTY(MediaLib* mediaLibrary READ getMediaLibrary CONSTANT FINAL)
    Q_PROPERTY(bool gridView READ hasGridView WRITE setGridView NOTIFY gridViewChanged FINAL)
    // the cards of the grids: 0 small, 1 as designed, 2 large; the files of a
    // folder one a row, with their dates and sizes (discussion #300)
    Q_PROPERTY(int gridSize MEMBER m_gridSize NOTIFY gridSizeChanged FINAL)
    Q_PROPERTY(bool folderDetails MEMBER m_folderDetails NOTIFY folderDetailsChanged FINAL)
    Q_PROPERTY(bool hasGridListMode MEMBER m_hasGridListMode NOTIFY hasGridListModeChanged FINAL)
    Q_PROPERTY(Grouping grouping READ grouping WRITE setGrouping NOTIFY groupingChanged FINAL)
    Q_PROPERTY(ColorSchemeModel* colorScheme READ getColorScheme CONSTANT FINAL)
    Q_PROPERTY(SystemPalette* stylePalette READ stylePalette CONSTANT FINAL)
    // The accent of the system, made readable (RedesignAccent): the one of
    // "Follow the Windows accent color" of Settings > Appearance, followed live
    Q_PROPERTY(QColor systemAccent READ systemAccent NOTIFY systemAccentChanged FINAL)
    // The palette of the surfaces and texts (RedesignPalette, Settings >
    // General > Appearance > Colors): the one shown (Settings and the theme
    // editor preview one before it is saved), the custom theme's text, and
    // whether it changes any color (the QML colors follow paletteChanged)
    Q_PROPERTY(QString paletteChoice READ paletteChoice NOTIFY paletteChanged FINAL)
    Q_PROPERTY(QString paletteTheme READ paletteTheme NOTIFY paletteChanged FINAL)
    Q_PROPERTY(bool paletteTinted READ paletteTinted NOTIFY paletteChanged FINAL)
    // the logo's color in the custom theme (invalid: none given)
    Q_PROPERTY(QColor paletteLogo READ paletteLogo NOTIFY paletteChanged FINAL)
    Q_PROPERTY(QString paletteLogoTile READ paletteLogoTile NOTIFY paletteChanged FINAL)
    // the custom theme's rules for the elements of the interface, in the
    // scheme shown: [{ selector, properties: { name: value } }] (ThemeStyler),
    // and its glass switch
    Q_PROPERTY(QVariantList paletteElementRules READ paletteElementRules NOTIFY paletteChanged FINAL)
    // the custom theme's element rules left off: a start with them did not
    // finish (the colors stay; Settings tells; a change of the theme or
    // paletteTrustRules() brings them back)
    Q_PROPERTY(bool paletteRulesOff READ paletteRulesOff NOTIFY paletteChanged FINAL)
    Q_PROPERTY(bool paletteGlass READ paletteGlass NOTIFY paletteChanged FINAL)
    Q_PROPERTY(bool hasVLM READ hasVLM CONSTANT FINAL)
    Q_PROPERTY(bool clientSideDecoration READ useClientSideDecoration NOTIFY useClientSideDecorationChanged FINAL)
    Q_PROPERTY(bool hasFirstrun READ hasFirstrun CONSTANT FINAL)
    Q_PROPERTY(int  csdBorderSize READ CSDBorderSize NOTIFY useClientSideDecorationChanged FINAL)
    // The room the system's window buttons take in the interface's top bar
    // (macOS: the traffic lights of the unified title bar), on the left and
    // the right of the window whatever the layout direction; 0 elsewhere
    Q_PROPERTY(int windowButtonsInsetLeft READ windowButtonsInsetLeft NOTIFY windowButtonsInsetChanged FINAL)
    Q_PROPERTY(int windowButtonsInsetRight READ windowButtonsInsetRight NOTIFY windowButtonsInsetChanged FINAL)
    Q_PROPERTY(bool hasToolbarMenu READ hasToolbarMenu WRITE setHasToolbarMenu NOTIFY hasToolbarMenuChanged FINAL)
    Q_PROPERTY(bool canShowVideoPIP READ canShowVideoPIP CONSTANT FINAL)
    Q_PROPERTY(bool firstFrameSwapped READ firstFrameSwapped NOTIFY firstFrameSwappedChanged FINAL)
    Q_PROPERTY(bool pinVideoControls READ pinVideoControls WRITE setPinVideoControls NOTIFY pinVideoControlsChanged FINAL)
    // The layout right to left (Settings > Appearance), whatever the
    // language: left to right unless chosen. Shown at once; the setting
    // (redesign/right-to-left) is saved by Settings
    Q_PROPERTY(bool rightToLeft READ rightToLeft WRITE setRightToLeft NOTIFY rightToLeftChanged FINAL)
    Q_PROPERTY(bool seekThumbnail READ seekThumbnail NOTIFY seekThumbnailChanged FINAL)
    Q_PROPERTY(bool seekSubtitleCues READ seekSubtitleCues NOTIFY seekSubtitleCuesChanged FINAL)
    Q_PROPERTY(bool seekTimeScale READ seekTimeScale NOTIFY seekTimeScaleChanged FINAL)
    Q_PROPERTY(float pinOpacity READ pinOpacity WRITE setPinOpacity NOTIFY pinOpacityChanged FINAL)
    Q_PROPERTY(ControlbarProfileModel* controlbarProfileModel READ controlbarProfileModel CONSTANT FINAL)
    Q_PROPERTY(bool hasAcrylicSurface READ hasAcrylicSurface NOTIFY hasAcrylicSurfaceChanged FINAL)
    Q_PROPERTY(bool smoothScroll READ smoothScroll NOTIFY smoothScrollChanged FINAL)
    Q_PROPERTY(QWindow* intfMainWindow READ intfMainWindow CONSTANT FINAL)
    Q_PROPERTY(bool videoSurfaceCanHaveFractionalPosition READ videoSurfaceCanHaveFractionalPosition CONSTANT FINAL)
    Q_PROPERTY(bool useGlobalShortcuts READ getUseGlobalShortcuts WRITE setUseGlobalShortcuts NOTIFY useGlobalShortcutsChanged FINAL)
    Q_PROPERTY(int maxVolume READ maxVolume NOTIFY maxVolumeChanged FINAL)
    Q_PROPERTY(float safeArea READ safeArea NOTIFY safeAreaChanged FINAL)
    Q_PROPERTY(VideoSurfaceProvider* videoSurfaceProvider READ getVideoSurfaceProvider WRITE setVideoSurfaceProvider NOTIFY hasEmbededVideoChanged FINAL)
    Q_PROPERTY(int mouseHideTimeout READ mouseHideTimeout NOTIFY mouseHideTimeoutChanged FINAL)
    // Pixels the mouse moves before the controls of the fullscreen show
    Q_PROPERTY(int fsSensitivity READ fsSensitivity NOTIFY fsSensitivityChanged FINAL)
    // "Show controls in fullscreen" of the settings (qt-fs-controller): the
    // mouse shows them in fullscreen
    Q_PROPERTY(bool fullscreenControls READ fullscreenControls NOTIFY fullscreenControlsChanged FINAL)
    // qt-fs-edge-bars (discussion #388): the mouse shows each bar only near
    // its edge of the screen
    Q_PROPERTY(bool fullscreenEdgeBars READ fullscreenEdgeBars NOTIFY fullscreenEdgeBarsChanged FINAL)
    // "When you use a shortcut in full screen" of the settings
    // (qt-fs-shortcut-feedback, issue #72): 0 a key shows the controls, as
    // before; 1 a thin progress line and a short message instead
    // (ShortcutFeedback.qml); 2 the message only
    Q_PROPERTY(int fsShortcutFeedback READ fsShortcutFeedback NOTIFY fsShortcutFeedbackChanged FINAL)
    // Set by the player while that feedback applies (full screen, a video,
    // no menu of a disc): a key the hotkeys get then gives shortcutFeedback(),
    // and the core does not draw its own message for it (src/player/osd.c)
    Q_PROPERTY(bool shortcutFeedbackActive READ shortcutFeedbackActive WRITE setShortcutFeedbackActive NOTIFY shortcutFeedbackActiveChanged FINAL)
    // "Show the playlist as a tree" (playlist-tree): the queue under the
    // folders of its media (VLC 4's queue is flat: headings, not branches)
    Q_PROPERTY(bool playlistTree READ playlistTree NOTIFY playlistTreeChanged FINAL)
    // "Double click on the video" of the settings: 0 nothing, 1 fullscreen
    Q_PROPERTY(int doubleClickAction READ doubleClickAction NOTIFY doubleClickActionChanged FINAL)
    // The actions of VLC a click, a double click and a middle click on the
    // video run, of the same settings (#366, #367): the option of the action
    // ("key-play-pause"), empty for none
    Q_PROPERTY(QString mouseClickAction READ mouseClickAction NOTIFY mouseActionsChanged FINAL)
    Q_PROPERTY(QString mouseDoubleClickAction READ mouseDoubleClickAction NOTIFY mouseActionsChanged FINAL)
    Q_PROPERTY(QString mouseMiddleClickAction READ mouseMiddleClickAction NOTIFY mouseActionsChanged FINAL)
    // the border around the video in the window (discussion #285): its width
    // in pixels of the design (0: none; 1 unless changed; the design's 10);
    // gone with the controls when they auto-hide if videoFrameAutoHide
    Q_PROPERTY(int videoFrame READ videoFrame NOTIFY videoFrameChanged FINAL)
    Q_PROPERTY(bool videoFrameAutoHide READ videoFrameAutoHide NOTIFY videoFrameChanged FINAL)
    // "Move the window by dragging the video" of the settings (discussion
    // #285; off unless turned on)
    Q_PROPERTY(bool videoDragWindow READ videoDragWindow NOTIFY videoDragWindowChanged FINAL)
    // "Show the location of the file instead of its title" (#406)
    Q_PROPERTY(bool titleLocation READ titleLocation NOTIFY titleLocationChanged FINAL)
    // "Change the volume with a pinch" of the settings (discussion #297; off
    // unless turned on)
    Q_PROPERTY(bool volumePinch READ volumePinch NOTIFY volumePinchChanged FINAL)
    Q_PROPERTY(int volumeMeterPosition READ volumeMeterPosition NOTIFY volumeMeterPositionChanged FINAL)
    // a volume slider in sight is used (under the pointer, dragged): it shows
    // the volume itself, the meter (VolumeMeter.qml) does not
    Q_PROPERTY(bool volumeSliderActive MEMBER m_volumeSliderActive NOTIFY volumeSliderActiveChanged FINAL)
    // "Single click on the video" is not Nothing (where QML takes the click:
    // the picture of a cast)
    Q_PROPERTY(bool clickPauses READ clickPauses NOTIFY clickPausesChanged FINAL)
    // "Show confirmation and error dialogs" of the settings (qt-error-dialogs)
    Q_PROPERTY(bool showErrorDialogs READ showErrorDialogs NOTIFY showErrorDialogsChanged FINAL)
    // "Always show the player bar" of the settings: the bar of the library
    // stays while nothing plays
    Q_PROPERTY(bool alwaysShowPlayerBar READ alwaysShowPlayerBar NOTIFY alwaysShowPlayerBarChanged FINAL)
    Q_PROPERTY(bool increaseContrast READ increaseContrast NOTIFY increaseContrastChanged FINAL)
    // "Translucent sidebar" of the settings (discussion #285; off: the design)
    Q_PROPERTY(bool glassSidebar READ glassSidebar NOTIFY glassSidebarChanged FINAL)
    // "Choose pictures for artists" of the settings (discussion #290; off:
    // an artist's menu has no Change Picture, and no artist is shown with a
    // chosen picture)
    Q_PROPERTY(bool artistPictures READ artistPictures NOTIFY artistPicturesChanged FINAL)
    // "Transparency effects" of Windows, as they were at the start (true on
    // the other systems): without them the system draws a plain colour
    // where the blur behind the window would be
    Q_PROPERTY(bool systemTransparency READ systemTransparency CONSTANT FINAL)
    Q_PROPERTY(bool albumSections READ albumSections WRITE setAlbumSections NOTIFY albumSectionsChanged FINAL)
    Q_PROPERTY(bool lyricsMode READ lyricsMode WRITE setLyricsMode NOTIFY lyricsModeChanged FINAL)
    Q_PROPERTY(bool usingTouch READ usingTouch NOTIFY usingTouchChanged FINAL)
    Q_PROPERTY(CSDButtonModel *csdButtonModel READ csdButtonModel CONSTANT FINAL)
    Q_PROPERTY(MainInterfaceModes mainInterfaceModes READ getMainInterfaceModes NOTIFY mainInterfaceModesChanged FINAL)
    Q_PROPERTY(MainInterfaceMode effectiveMainInterfaceMode READ getEffectiveMainInterfaceMode NOTIFY mainInterfaceModesChanged FINAL)
    Q_PROPERTY(MainInterfaceMode initialEffectiveMainInterfaceMode READ getInitialEffectiveMainInterfaceMode CONSTANT FINAL)
    Q_PROPERTY(QString volumeSliderColors READ volumeSliderColors CONSTANT FINAL)
    Q_PROPERTY(QString redesignFontFamily READ redesignFontFamily CONSTANT FINAL)
    Q_PROPERTY(QString redesignMonoFontFamily READ redesignMonoFontFamily CONSTANT FINAL)

    //Property to get Operating System info
    Q_PROPERTY(OsType osName READ getOSName CONSTANT)
    Q_PROPERTY(int osVersion READ getOSVersion CONSTANT)

    // Expose Property Minimal View for Player View
    Q_PROPERTY(bool minimalView READ isMinimalView WRITE setMinimalView NOTIFY mainInterfaceModesChanged FINAL)
    // "Picture in Picture" (#410, discussion #280): the video alone in a
    // small window above the other applications, until asked back
    Q_PROPERTY(bool floatingPip READ isFloatingPip WRITE setFloatingPip NOTIFY floatingPipChanged FINAL)
    Q_PROPERTY(bool playerView READ isPlayerView WRITE setPlayerView NOTIFY mainInterfaceModesChanged FINAL)

    // This Property only works if hasAcrylicSurface is set
    Q_PROPERTY(bool acrylicActive READ acrylicActive WRITE setAcrylicActive NOTIFY acrylicActiveChanged FINAL)

    // NOTE: This is useful when we want to prioritize player hotkeys over QML keyboard navigation.
    Q_PROPERTY(bool preferHotkeys READ preferHotkeys WRITE setPreferHotkeys NOTIFY preferHotkeysChanged FINAL)
    // An item that may take keys before the hotkeys and the focused item
    // (live TV over the video: its channels on Page Up, Page Down, the
    // digits...): its function takeKey(key, modifiers) does what the key
    // does there (true: done); wantsKey(key, modifiers) lets other keys go
    // to the items (its list); the others stay hotkeys
    Q_PROPERTY(QObject* keysBeforeHotkeys READ keysBeforeHotkeys WRITE setKeysBeforeHotkeys NOTIFY keysBeforeHotkeysChanged FINAL)
    // The video of the player (an item): the wheel with Ctrl over it sizes
    // the subtitles (the keys of "Scale up/down subtitles text"), elsewhere
    // it zooms the interface (the keys of qt-key-intf-zoom-in/out)
    Q_PROPERTY(QObject* subtitleWheelArea READ subtitleWheelArea WRITE setSubtitleWheelArea NOTIFY subtitleWheelAreaChanged FINAL)
    // An item over the video that is not the video (the player's library
    // beside it): the wheel with Ctrl over it zooms the interface
    Q_PROPERTY(QObject* subtitleWheelExclusion READ subtitleWheelExclusion WRITE setSubtitleWheelExclusion NOTIFY subtitleWheelExclusionChanged FINAL)
    // a shortcut is being captured (Settings › Shortcuts): the wheel with
    // Ctrl goes to it, not to the zoom
    Q_PROPERTY(bool wheelCapture MEMBER m_wheelCapture NOTIFY wheelCaptureChanged FINAL)

    //Property for Activating bgCone in player view
    Q_PROPERTY(bool bgCone READ isbgCone WRITE setbgCone NOTIFY bgConeToggled FINAL)
    Q_PROPERTY(bool windowSuportExtendedFrame READ windowSuportExtendedFrame NOTIFY windowSuportExtendedFrameChanged)
    Q_PROPERTY(unsigned windowExtendedMargin READ windowExtendedMargin WRITE setWindowExtendedMargin NOTIFY windowExtendedMarginChanged)
    Q_PROPERTY(SearchCtx* search MEMBER m_search CONSTANT FINAL)
    Q_PROPERTY(SortCtx* sort MEMBER m_sort CONSTANT FINAL)

#ifdef UPDATE_CHECK
    Q_PROPERTY(UpdateModel* updateModel READ getUpdateModel CONSTANT FINAL)
#endif

protected:
    /* tors */
    MainCtx(qt_intf_t *);
    virtual ~MainCtx();
    friend class QMLSingleton<MainCtx>;

public:

    static const QEvent::Type ToolbarsNeedRebuild;
    static constexpr double MIN_INTF_USER_SCALE_FACTOR = 0.3;
    static constexpr double MAX_INTF_USER_SCALE_FACTOR = 3.0;

public:
    /* Getters */
    inline qt_intf_t* getIntf() const { return p_intf; }
    inline vlc_preparser_t *getNetworkPreparser() const { return m_network_preparser; };
    bool smoothScroll() const { return m_smoothScroll; }

    VLCSystray* getSysTray() { return m_systray.get(); }

    enum
    {
        CONTROLS_VISIBLE  = 0x1,
        CONTROLS_HIDDEN   = 0x2,
        CONTROLS_ADVANCED = 0x4,
    };
    enum
    {
        RAISE_NEVER,
        RAISE_VIDEO,
        RAISE_AUDIO,
        RAISE_AUDIOVIDEO,
    };

    enum Grouping
    {
        GROUPING_NONE,
        GROUPING_NAME,
        GROUPING_FOLDER
    };
    Q_ENUM(Grouping)

    enum OsType
    {
        Windows,
        Unknown
    };
    Q_ENUM(OsType)

    // What a key shows in full screen with fsShortcutFeedback (the kinds of
    // shortcutfeedback::Kind, player/shortcut_feedback.hpp)
    enum ShortcutKind
    {
        SHORTCUT_NONE = shortcutfeedback::None,
        SHORTCUT_CONTROLS = shortcutfeedback::Controls,
        SHORTCUT_SEEK = shortcutfeedback::Seek,
        SHORTCUT_POSITION = shortcutfeedback::Position,
        SHORTCUT_PLAYPAUSE = shortcutfeedback::PlayPause,
        SHORTCUT_FRAME = shortcutfeedback::Frame,
        SHORTCUT_RATE = shortcutfeedback::Rate,
        SHORTCUT_VOLUME = shortcutfeedback::Volume,
        SHORTCUT_MESSAGE = shortcutfeedback::Message,
    };
    Q_ENUM(ShortcutKind)

    //what should the main view display
    //multiple modes may be enabled, priority applies across modes
    //minimal > player > medialib
    enum MainInterfaceMode {
        MAININTERFACE_MODE_INVALID = 0,
        MAININTERFACE_MODE_MAINDISPLAY = 1,
        MAININTERFACE_MODE_PLAYER = 2,
        MAININTERFACE_MODE_MINIMAL = 4
    };
    Q_FLAG(MainInterfaceMode);
    Q_DECLARE_FLAGS(MainInterfaceModes, MainInterfaceMode)

    inline QWindow::Visibility interfaceVisibility() const { return m_windowVisibility; }
    inline SidePanelCtx* getPlayqueuePanel() const { return m_playqueuePanel; }
    inline SidePanelCtx* getNavigationPanel() const { return m_navigationPanel; }
    inline double getPlayerPlaylistWidth() const { return m_playerPlaylistWidth; }
    bool isInterfaceAlwaysOnTop() { return b_interfaceOnTop; }
    inline bool isHideAfterCreation() const { return b_hideAfterCreation; }
    inline bool isShowRemainingTime() const  { return m_showRemainingTime; }
    inline double getIntfScaleFactor() const { return m_intfScaleFactor; }
    Q_INVOKABLE inline double getIntfUserScaleFactor() const { return m_intfUserScaleFactor; }
    inline int interfaceSize() const { return m_interfaceSize; }
    inline int automaticInterfaceSize() const { return m_automaticInterfaceSize; }
    inline int CSDBorderSize() const { return 10; }
    inline double getMinIntfUserScaleFactor() const { return MIN_INTF_USER_SCALE_FACTOR; }
    inline double getMaxIntfUserScaleFactor() const { return MAX_INTF_USER_SCALE_FACTOR; }
    inline bool hasMediaLibrary() const { return b_hasMedialibrary; }
    inline MediaLib* getMediaLibrary() const { return m_medialib; }
    inline bool hasGridView() const { return m_gridView; }
    inline Grouping grouping() const { return m_grouping; }
    inline bool albumSections() const { return m_albumSections; }
    inline bool lyricsMode() const { return m_lyricsMode; }
    inline ColorSchemeModel* getColorScheme() const { return m_colorScheme; }
    SystemPalette* stylePalette() const { return m_stylePalette; }
    QColor systemAccent() const;
    RedesignAccent* redesignAccent() const { return m_redesignAccent; }
    QString paletteChoice() const { return m_paletteChoice; }
    QString paletteTheme() const { return m_paletteTheme; }
    QVariantList paletteElementRules() const;
    bool paletteRulesOff() const { return m_paletteRulesOff; }
    Q_INVOKABLE void paletteTrustRules();
    Q_INVOKABLE void previewPaletteRules(bool on);
    // the theme's rules were given to elements that came (ThemeStyler: the
    // start, a page opened, a list's new rows): the guard's clock starts
    // again
    Q_INVOKABLE void paletteRulesApplied();
    // What a theme's rules may not do to an element (ThemeStyler.qml), a sum
    // of PaletteRuleScope: a question VLC asks and what is opened from it
    // take none; the layer the dialogs are in takes none itself; the
    // dialogs keep their place over one another.
    enum PaletteRuleScope
    {
        ThemeRulesNotItself = 1, // none to the element (what is in it takes them)
        ThemeRulesNone = 2,       // none to it nor to anything in it
        ThemeRulesNoOrder = 4,   // not its place over or under its like (z)
    };
    Q_ENUM(PaletteRuleScope)
    Q_INVOKABLE int paletteRuleScope(QObject *item) const;
    // an element no rule of a theme is given: a question VLC asks, the
    // update's notice (it says so itself, `themeProtected`, or it is the
    // window of a dialog that does)
    Q_INVOKABLE bool paletteProtected(QObject *item) const;
    // what a rule may set of an element (RedesignPalette::elementProperties)
    Q_INVOKABLE QStringList paletteRuleProperties() const;
    Q_INVOKABLE bool paletteRuleProperty(const QString &name) const;
    // whether a property of an element can be written at all (some of its
    // colors are read-only: a rule leaves those alone)
    Q_INVOKABLE bool paletteWritable(QObject *object, const QString &name) const;
    // VLC's own icons by their names (a theme's icon(name))
    Q_INVOKABLE QStringList paletteIconNames() const;
    Q_INVOKABLE bool paletteIconExists(const QString &name, const QString &state) const;
    bool paletteGlass() const { return m_paletteScheme.glass; }
    bool paletteTinted() const { return !m_paletteTint.isNeutral() || !m_paletteScheme.isEmpty(); }
    QColor paletteLogo() const { return paletteDark() ? m_paletteScheme.dark.logo : m_paletteScheme.light.logo; }
    // what is behind it (RedesignPalette::iconTile)
    QString paletteLogoTile() const { return RedesignPalette::iconTile(m_paletteScheme, paletteLogo()); }
    // the logo as the classic dialogs draw it: as the pages do, in the look
    // the theme gives it in the scheme shown, and never the icon a desktop
    // theme has for VLC (no interface: the design's)
    static QIcon logoIcon(const qt_intf_t *intf);
    // changes with every palette shown (the native dialogs key on it)
    unsigned paletteRevision() const { return m_paletteRevision; }
    // a color as the palette shown draws it in the dark or the light scheme
    Q_INVOKABLE QColor paletteColorFor(const QColor &color, bool dark) const;
    bool hasVLM() const;
    bool useClientSideDecoration() const;
    bool hasFirstrun() const;
    inline bool hasToolbarMenu() const { return m_hasToolbarMenu; }
    inline bool canShowVideoPIP() const { return m_canShowVideoPIP; }
    inline void setCanShowVideoPIP(bool canShowVideoPIP) { m_canShowVideoPIP = canShowVideoPIP; }
    bool firstFrameSwapped() const { return m_firstFrameSwapped; }
    void markFirstFrameSwapped()
    {
        if (m_firstFrameSwapped)
            return;
        m_firstFrameSwapped = true;
        emit firstFrameSwappedChanged();
    }

    inline bool pinVideoControls() const { return m_pinVideoControls; }
    inline bool rightToLeft() const { return m_rightToLeft; }
    inline bool seekThumbnail() const { return m_seekThumbnail; }
    inline bool seekSubtitleCues() const { return m_seekSubtitleCues; }
    inline bool seekTimeScale() const { return m_seekTimeScale; }
    inline float pinOpacity() const { return m_pinOpacity; }

    inline ControlbarProfileModel* controlbarProfileModel() const { return m_controlbarProfileModel; }
    inline QUrl getDialogFilePath() const { return m_dialogFilepath; }
    inline void setDialogFilePath(const QUrl& filepath ){ m_dialogFilepath = filepath; }
    inline bool hasAcrylicSurface() const { return m_hasAcrylicSurface; }
    inline void reloadFromSettings() { loadFromSettingsImpl(true); }
    inline bool getUseGlobalShortcuts() const { return m_useGlobalShortcuts && m_shortcutHolders.isEmpty(); }
    // a dialog holds the keys (RedesignDialog): what is typed goes to it
    inline bool shortcutsHeld() const { return !m_shortcutHolders.isEmpty(); }
    void setUseGlobalShortcuts(bool useGlobalShortcuts );
    // A popup that takes the keyboard turns the window's shortcuts off for
    // as long as it is open, and so does a field while it is typed in. Each
    // is listed by itself, so two that overlap may close in any order.
    // (Keeping the switch met at opening and writing it back at closing left
    // the shortcuts off for the rest of the session when the one opened
    // first closed first: the tracks panel and the dialog it opens.)
    Q_INVOKABLE void holdGlobalShortcuts(QObject *holder, bool hold);
    void releaseGlobalShortcuts(QObject *holder) { holdGlobalShortcuts(holder, false); }
    // The mouse press being delivered at `scenePos` is held by an item that
    // is neither `item` nor a part of it: something lying over `item` took
    // the press. (Qt still shows such a press to the pointer handlers of the
    // items under the one that took it.)
    Q_INVOKABLE bool pressHeldOutside(QQuickItem *item, const QPointF &scenePos) const;
    inline int maxVolume() const { return m_maxVolume; }

    inline float safeArea() const { return m_safeArea; }

    inline OsType getOSName() const {return m_osName;}
    inline int getOSVersion() const {return m_osVersion;}

    inline bool isbgCone() const {return m_bgCone; }
    inline bool isMinimalView() const {return m_mainInterfaceModes & MAININTERFACE_MODE_MINIMAL; }
    inline bool isFloatingPip() const { return m_floatingPip; }
    // the size of the video as its output last asked for it (empty: none yet)
    inline QSize videoSourceSize() const { return m_videoSourceSize; }
    void setVideoSourceSize(const QSize &size);
    // A key of "Picture in Picture" (Settings > Shortcuts): taken while
    // there is a video to float or a small window to bring back, and acted
    // on once for a key held down
    bool takePipKey(int vlcKey, bool autoRepeat);
    inline bool isPlayerView() const {return m_mainInterfaceModes & MAININTERFACE_MODE_PLAYER; }


    inline bool windowSuportExtendedFrame() const { return m_windowSuportExtendedFrame; }
    inline unsigned windowExtendedMargin() const { return m_windowExtendedMargin; }
    void setWindowSuportExtendedFrame(bool support);
    void setWindowExtendedMargin(unsigned margin);

    bool hasEmbededVideo() const;
    VideoSurfaceProvider* getVideoSurfaceProvider() const;
    void setVideoSurfaceProvider(VideoSurfaceProvider* videoSurfaceProvider);

    int mouseHideTimeout() const { return m_mouseHideTimeout; }
    int fsSensitivity() const { return m_fsSensitivity; }
    bool fullscreenControls() const { return m_fullscreenControls; }
    bool fullscreenEdgeBars() const { return m_fullscreenEdgeBars; }
    int fsShortcutFeedback() const { return m_fsShortcutFeedback; }
    bool shortcutFeedbackActive() const { return m_shortcutFeedbackActive; }
    void setShortcutFeedbackActive(bool active);
    bool playlistTree() const { return m_playlistTree; }
    int doubleClickAction() const { return m_doubleClickAction; }
    QString mouseClickAction() const { return m_mouseClickAction; }
    QString mouseDoubleClickAction() const { return m_mouseDoubleClickAction; }
    QString mouseMiddleClickAction() const { return m_mouseMiddleClickAction; }
    int videoFrame() const { return m_videoFrame; }
    bool videoFrameAutoHide() const { return m_videoFrameAutoHide; }
    bool videoDragWindow() const { return m_videoDragWindow; }
    bool titleLocation() const { return m_titleLocation; }
    bool volumePinch() const { return m_volumePinch; }
    // (discussion #297) a volume control has the pointer over it, or no
    // longer: VolumeWidget.qml says so while the option is on
    Q_INVOKABLE void setVolumePinchOver(QObject *control, bool over);
    // the option is on and that place of the window is on one of them: the
    // pinch there, and Windows' Ctrl + wheel for it, are the volume's. The
    // place is asked, not the hover alone: a touch can leave a hover set
    // with no pointer there.
    Q_INVOKABLE bool volumePinchAt(const QPointF &scenePos) const;
    // where the volume meter shows: 0 by the direction of the language,
    // 1 right side, 2 left side, 3 top right corner, 4 top left corner
    int volumeMeterPosition() const { return m_volumeMeterPosition; }
    bool clickPauses() const { return m_clickPauses; }
    bool showErrorDialogs() const { return m_showErrorDialogs; }
    bool alwaysShowPlayerBar() const { return m_alwaysShowPlayerBar; }
    bool glassSidebar() const { return m_glassSidebar; }
    bool artistPictures() const { return m_artistPictures; }
    // another copy of the program was running when this one started (it
    // holds the play queue's recovery file): this is one more window
    bool otherCopyRuns() const { return m_otherCopyRuns; }
    bool systemTransparency() const;
    // VLC Redesign: the place of this copy among the copies of this
    // installation that this user runs (New Window, issue #283): 0 for the
    // first, 1 for the second window, 2 for the third...; -1 when none could
    // be taken. Held until the copy ends.
    int windowSlot() const { return m_windowSlot; }
    // Whether another copy of this installation holds a place now
    bool otherWindowsOpen() const;
    // This copy's place given back, as it quits: before it looks whether it
    // is the last one (two copies closing together would each see the other)
    void leaveWindowSlot();
    bool increaseContrast() const;
    // "Show the file name in the title bar", "Window opacity" of the settings
    bool nameInTitle() const { return m_nameInTitle; }
    float windowOpacity() const { return m_windowOpacity; }

    bool usingTouch() const { return m_usingTouch; }

    Q_INVOKABLE bool backdropBlurRequested() const { return var_InheritBool(p_intf, "qt-backdrop-blur"); }

    // no hotkey of VLC takes the key: the interface may (Q, L of the onboarding)
    Q_INVOKABLE bool isHotkeyFree(Qt::Key key, Qt::KeyboardModifiers modifiers) const;
    // What the key shows in full screen with fsShortcutFeedback: the kind
    // (ShortcutKind) of the action of VLC the hotkeys give it, as the core
    // maps it (the key-* options); SHORTCUT_NONE for a key of no action
    Q_INVOKABLE int shortcutKind(Qt::Key key, Qt::KeyboardModifiers modifiers) const;
    // Counts the keys given to the hotkeys (sent, or held for later: a tap
    // of Space plays or pauses as it is released, a hold speeds up): the
    // player knows whether a key it saw went there, or to a panel
    Q_INVOKABLE int hotkeySerial() const { return m_hotkeySerial; }
    void keyHeldForHotkeys() { ++m_hotkeySerial; }
    // A speed as the feedback writes it: "1.5x" (a multiplication sign)
    Q_INVOKABLE QString shortcutRateText(double rate) const;
    // The action of live TV the key has in the shortcuts ("channel-up",
    // "channel-down", "previous", "list", "info"), "" none
    Q_INVOKABLE QString tvKeyAction(Qt::Key key, Qt::KeyboardModifiers modifiers) const;
    // The name of the first key the shortcuts give to an action of live TV
    // (as tvKeyAction names them), in the interface's language; "" none
    Q_INVOKABLE QString tvKeyText(const QString &action) const;
    // The wheel's key (a VLC key: modifiers and a wheel direction) at a point
    // of the window: the subtitles' size over the video, the interface's
    // zoom elsewhere; true: it is one of them (apply: done)
    bool wheelKeyAction(int vlcKey, const QPointF &scenePos, bool apply);
    // A key of the subtitles' size while a video plays (Ctrl+0): done here,
    // the size shown a moment; a key of the interface's zoom anywhere
    bool takeSizeKey(int vlcKey, bool playerKeys);
    // A key that came from the mouse (its Back or Forward button, #361) in
    // the player: what the key does when an action has it (the subtitles'
    // size and the interface's zoom as takeSizeKey, any other as a hotkey);
    // false: no action has it
    Q_INVOKABLE bool takeMouseKey(Qt::Key key, Qt::KeyboardModifiers modifiers);
    // the shortcuts editor waits for a key (it sets wheelCapture)
    bool shortcutCaptureOpen() const { return m_wheelCapture; }
    // The mouse on the video: runs the action the settings give to a click,
    // a double click or a middle click (its property above); false: none
    enum MouseGesture { MouseClick, MouseDoubleClick, MouseMiddleClick };
    Q_ENUM(MouseGesture)
    Q_INVOKABLE bool runMouseAction(MouseGesture gesture);
    // The second click of a double click goes nowhere: it has the action of
    // the single click, which the first click ran (util/mouse_actions.hpp)
    bool secondClickDropped() const;
    // The item of keysBeforeHotkeys did what the key does
    bool keyTakenBeforeHotkeys(int key, Qt::KeyboardModifiers modifiers) const;
    // The item of keysBeforeHotkeys wants the key to go to the items
    bool keyGoesBeforeHotkeys(int key, Qt::KeyboardModifiers modifiers) const;
    // The relative luminance (WCAG, 0 black to 1 white) of an area of the
    // window as shown (in its coordinates): what a text drawn there is over,
    // to choose a readable colour; -1 when it can't be read
    Q_INVOKABLE double windowLuminance(QQuickWindow *window, const QRectF &area) const;
    // How bright the bright parts of a picture are (the same luminance, of
    // the tenth of its areas that is the brightest), for the texts over a
    // backdrop made of it; -1 for no picture
    double imageBrightParts(const QImage &image) const;
    // imageBrightParts of an item as drawn, at size, given to callback once
    // the scene graph drew it; never called once the item is gone. (QML's
    // own grabToImage(callback) leaves its grab a child of the item: the
    // render thread finished a grab the item had taken with it, a crash.)
    Q_INVOKABLE void measureBrightParts(QQuickItem *item, const QSize &size, const QJSValue &callback);

    Q_INVOKABLE static inline void setCursor(Qt::CursorShape cursor) { QApplication::setOverrideCursor(QCursor(cursor)); }
    Q_INVOKABLE static inline void restoreCursor(void) { QApplication::restoreOverrideCursor(); }

    Q_INVOKABLE static inline void setCursor(QQuickItem* item, Qt::CursorShape cursor) { assert(item); item->setCursor(cursor); }
    Q_INVOKABLE static inline void unsetCursor(QQuickItem* item) { assert(item); item->unsetCursor(); };

    Q_INVOKABLE static /*constexpr*/ inline unsigned int qtVersion() { return QT_VERSION; }
    Q_INVOKABLE static /*constexpr*/ inline unsigned int qtVersionCheck(unsigned char major,
                                                                        unsigned char minor,
                                                                        unsigned char patch)
                                                                       { return QT_VERSION_CHECK(major, minor, patch); }

    Q_INVOKABLE static void setFiltersChildMouseEvents(QQuickItem *item, bool enable)
    {
        assert(item);
        item->setFiltersChildMouseEvents(enable);
    }

    Q_INVOKABLE static void setItemFlag(QQuickItem *item, QQuickItem::Flag flag, bool enabled = true)
    {
        assert(item);
        item->setFlag(flag, enabled);
    }

    Q_INVOKABLE qreal effectiveDevicePixelRatio(const QQuickWindow* window) {
        if (window)
            return window->effectiveDevicePixelRatio();
        else
        {
            // This is useful when item no longer has window when getting removed from the scene,
            // which happens when the view changes. We should return the same value so that the
            // images are not loaded just before getting destroyed due to source size change.
            // Different windows have the same device pixel ratio, so this should not be a
            // problem. At the same time, don't use `QGuiApplication::devicePixelRatio()` as
            // it is not valid on Wayland and we prefer to return 0.0 rather than an intermediate
            // or invalid value here to intent not to load an image just to discard them afterwards.
            const auto window = intfMainWindow();
            const auto quickWindow = qobject_cast<QQuickWindow*>(window);
            if (quickWindow)
                return quickWindow->effectiveDevicePixelRatio();
            else if (window)
                return window->devicePixelRatio();
        }

        // Return 0.0 to indicate not to load the image, as we know that this is an intermediate
        // situation and we don't want to load image just to discard them after there is a window.
        // QQuickImage still loads image with (0, 0) source size, but at least we indicate our
        // intention and this can be handled manually in the future if necessary. Currently,
        // intfMainWindow() is always available, so in only rare cases this would return 0.0.
        return 0.0;
    }

    Q_INVOKABLE static bool windowHasDepthBuffer(const QWindow* window)
    {
        assert(window);
        // Make sure window has been initialized before (such as `::create()` was called):
        assert(window->handle());
        return window->format().depthBufferSize() > 0;
    }

    // Places `window` beside its transientParent inside that parent's screen
    // (flipping to the opposite side or overlapping the inside edge when there
    // is no room on the preferred side).
    Q_INVOKABLE static void placeWindowBesideParent(QWindow *window, bool onLeft, int gap = 10);

    // TODO: This functions is akin to Window Web API's `setTimeout()`. Get rid of this once
    //       once Qt implements it.
    Q_INVOKABLE static void setTimeout(const QJSValue& func, const int delay, const QJSValueList& params = {}, const QObject* context = nullptr)
    {
        assert(func.isCallable());
        QTimer::singleShot(delay, context, [func, params]() {
            func.call(params);
        });
    }

#ifdef Q_OS_MACOS
    // the unified title bar keeps the system's frame: its edges, buttons
    // (the traffic lights), shadow and border (macos_titlebar.hpp)
    Q_INVOKABLE virtual bool platformHandlesResizeWithCSD() const { return true; };
    Q_INVOKABLE virtual bool platformHandlesTitleBarButtonsWithCSD() const { return true; };
    Q_INVOKABLE virtual bool platformHandlesShadowsWithCSD() const { return true; };
#else
    Q_INVOKABLE virtual bool platformHandlesResizeWithCSD() const { return false; };
    Q_INVOKABLE virtual bool platformHandlesTitleBarButtonsWithCSD() const { return false; };
    Q_INVOKABLE virtual bool platformHandlesShadowsWithCSD() const { return false; };
#endif

    // Whether a popup's own window can be see-through. Not on an X11 desktop
    // that nothing composes, and not on Windows with Qt's software renderer:
    // what such a window leaves empty is black there (the round corners of a
    // tool tip, the room beside its arrow)
    Q_INVOKABLE bool hasSeeThroughWindows() const;

    QMargins windowButtonsInset() const { return m_windowButtonsInset; }
    int windowButtonsInsetLeft() const { return m_windowButtonsInset.left(); }
    int windowButtonsInsetRight() const { return m_windowButtonsInset.right(); }
    void setWindowButtonsInset(const QMargins &inset)
    {
        if (inset == m_windowButtonsInset)
            return;
        m_windowButtonsInset = inset;
        emit windowButtonsInsetChanged();
    }

    void setUsingTouch(bool touch)
    {
        if (m_usingTouch == touch)
            return;
        m_usingTouch = touch;
        usingTouchChanged();
    }

    /**
     * @brief ask for the application to terminate
     */
    void onWindowClose(QWindow* );

    bool acrylicActive() const;
    void setAcrylicActive(bool newAcrylicActive);

    bool preferHotkeys() const;
    void setPreferHotkeys(bool enable);

    QObject* keysBeforeHotkeys() const { return m_keysBeforeHotkeys; }
    QObject* subtitleWheelArea() const { return m_subtitleWheelArea; }
    QObject* subtitleWheelExclusion() const { return m_subtitleWheelExclusion; }
    void setSubtitleWheelExclusion(QObject *item);
    void setSubtitleWheelArea(QObject *item);
    void setKeysBeforeHotkeys(QObject* item);

    QWindow *intfMainWindow() const;

    bool videoSurfaceCanHaveFractionalPosition() const;

    Q_INVOKABLE QVariant settingValue(const QString &key, const QVariant &defaultValue) const;
    Q_INVOKABLE void setSettingValue(const QString &key, const QVariant &value);
    // The palette (RedesignPalette): a color as the palette shown draws it,
    // the grey of the design a color it drew came from, a grey of the design
    // in another palette (Settings shows each one's own), and the palette
    // previewed (not saved), saved, or the saved one shown again
    Q_INVOKABLE QColor paletteColor(const QColor &color) const;
    Q_INVOKABLE QColor paletteDesignColor(const QColor &color) const;
    // a color drawn in a scheme told back to its grey of the design (the
    // theme editor's element picker); itself when it is none
    Q_INVOKABLE QColor paletteDesignColorFor(const QColor &color, bool dark) const;
    Q_INVOKABLE QColor paletteSample(const QString &choice, const QString &theme, const QColor &grey, bool dark) const;
    Q_INVOKABLE void previewPalette(const QString &choice, const QString &theme);
    Q_INVOKABLE void savePalette(const QString &choice, const QString &theme);
    Q_INVOKABLE void restorePalette();
    // the text of a theme that draws the interface as a palette does (the
    // theme editor starts from it), and one from the hue of a color
    Q_INVOKABLE QString paletteThemeText(const QString &choice, const QColor &accent) const;
    Q_INVOKABLE QString paletteThemeFromColor(const QColor &color, const QColor &accent) const;
    // A color made as readable as the accents of the design (a custom
    // accent, RedesignAccent), and the accent Slate comes with
    Q_INVOKABLE QColor readableAccent(const QColor &color) const;
    Q_INVOKABLE QColor slateAccent() const;
    // the setting back to its default: gone from the settings file
    Q_INVOKABLE void removeSettingValue(const QString &key);

    Q_INVOKABLE static void setAttachedToolTip(QObject* toolTip);

    // Shows the interface in a language at once (an ISO code, "auto" for the
    // system's): the messages, the locale of numbers and dates, then every
    // text (interfaceLanguageChanged). Saving the choice is
    // interface_language.hpp's; the layout follows languageRightToLeft where
    // the language is chosen (rightToLeft)
    Q_INVOKABLE void applyInterfaceLanguage(const QString &iso);
    // Whether the language shown is written from right to left, as its
    // catalog says (its translators write "RTL" for "LTR"), else as Qt knows
    // the language
    Q_INVOKABLE bool languageRightToLeft() const;

    CSDButtonModel *csdButtonModel() { return m_csdButtonModel.get(); }

    inline MainInterfaceModes getMainInterfaceModes() const { return m_mainInterfaceModes; };
    MainInterfaceMode getEffectiveMainInterfaceMode() const;

    MainInterfaceMode getInitialEffectiveMainInterfaceMode() const { return m_initialEffectiveMainInterfaceMode; }

    Q_INVOKABLE QString volumeSliderColors() const;
    QString redesignFontFamily() const;
    QString redesignMonoFontFamily() const;

    Q_INVOKABLE static double dp(const double px, const double scale);
    Q_INVOKABLE double dp(const double px) const;

    Q_INVOKABLE bool useXmasCone() const;

    ThreadRunner* threadRunner() const;

    Q_INVOKABLE QUrl folderMRL(const QString &fileMRL) const;
    Q_INVOKABLE QUrl folderMRL(const QUrl &fileMRL) const;

    // Opens the folder of a local file in the file manager, the file
    // selected where the platform can (Windows Explorer)
    Q_INVOKABLE void showInFileManager(const QUrl &fileMRL) const;

    Q_INVOKABLE QString displayMRL(const QUrl &mrl) const;

    // The two features that go online by themselves (the daily update check,
    // the automatic online subtitles) wait for the user's answer: a new
    // profile is asked by the first-run setup, an installed copy by the
    // installer's Privacy page (redesign/privacy-asked). A profile of a
    // version from before the question, its setup done, keeps its settings.
    Q_INVOKABLE bool onlineChoicesPending() const;
    // the user answered (the values are set by their own owners)
    Q_INVOKABLE void setOnlineChoicesMade();

    double artistAlbumsWidth() const;
    void setArtistAlbumsWidth(double newArtistAlbumsWidth);

#ifdef UPDATE_CHECK
    UpdateModel* getUpdateModel() const;
#endif

protected:
    /* Systray */
    void initSystray();
    // shown or hidden as "Show a system tray icon" says, when it changes
    void updateSystray();

    qt_intf_t* p_intf = nullptr;
    vlc_preparser_t *m_network_preparser = nullptr;

    bool m_hasEmbededVideo = false;
    VideoSurfaceProvider* m_videoSurfaceProvider = nullptr;
    bool m_showRemainingTime = false;

    /* */
    QSettings           *settings = nullptr;

    std::unique_ptr<VLCSystray> m_systray;
    // "qt-system-tray" as last read (the tray is there when VLC started
    // minimized to it, whatever it says)
    bool m_systrayOption = true;

    // the settings VLC reads once, applied when they change (reloadPrefs)
    std::unique_ptr<LiveSettings> m_liveSettings;

    /* Flags */
    double               m_intfUserScaleFactor = 1.;
    int                  m_interfaceSize = 0; /// "Interface size": 0 Automatic, else percent
    int                  m_automaticInterfaceSize = 100; /// what Automatic finds for the screen
    bool                 m_interfaceScaleForced = false; /// --qt-interface-scale
    bool                 m_interfaceScaleDismissed = false; /// a size was chosen since
    double               m_intfScaleFactor = 1.;
    int                  i_notificationSetting = 0; /// Systray Notifications
    bool                 b_hideAfterCreation = false; /// --qt-start-minimized
    SidePanelCtx*   m_playqueuePanel = nullptr;
    SidePanelCtx*   m_navigationPanel = nullptr;
    QWindow::Visibility  m_windowVisibility = QWindow::Windowed;
    bool                 b_interfaceOnTop = false;      ///keep UI on top
    bool                 b_hasWayland = false;
    bool                 b_hasMedialibrary = false;
    MediaLib*            m_medialib = nullptr;
    bool                 m_gridView = false;
    int                  m_gridSize = 1;
    bool                 m_folderDetails = false;
    bool                 m_hasGridListMode = false;
    Grouping             m_grouping = GROUPING_NONE;
    ColorSchemeModel*    m_colorScheme = nullptr;
    SystemPalette*       m_stylePalette = nullptr;
    RedesignAccent*      m_redesignAccent = nullptr;
    // the palette shown, and the colors it drew (from the greys of the
    // design) with the greys they came from, both ways
    QString m_paletteChoice;
    QString m_paletteTheme;
    RedesignPalette::Tint m_paletteTint;
    RedesignPalette::Theme m_paletteScheme;
    // the logo's color in the theme saved, in the app's icon and the
    // system's ones (asked: the user chose it now)
    void updateLogoIcon(const QString &choice, const QString &theme, bool asked);
    QString m_logoIconLook;
    bool m_paletteRulesOff = false;
    bool m_paletteRulesPreview = false;
    bool m_paletteGuardArmed = false;
    // the starts in a row that did not end well, as the settings had them
    // when this one began
    int m_paletteGuardBase = 0;
    QTimer m_paletteGuardTimer;
    // this VLC's mark, up while the rules were just given (made when first
    // raised)
    std::unique_ptr<ThemeGuardMark> m_paletteGuardMark;
    void armPaletteGuard(int badEnds);
    void clearPaletteGuard();
    void setPaletteGuardMark(bool up);
    unsigned m_paletteRevision = 0;
    // (by the scheme too: the bit 32 is the dark one)
    mutable QHash<quint64, QRgb> m_paletteColors;
    mutable QHash<quint64, QRgb> m_paletteGreys;
    bool paletteDark() const;
    void showPalette(const QString &choice, const QString &theme);
    bool                 m_windowTitlebar = true;
    QMargins             m_windowButtonsInset;
    // NOTE: Ideally this should be a QVLCBool.
    bool                 m_hasToolbarMenu = false;
    bool                 m_canShowVideoPIP = false;
    bool                 m_firstFrameSwapped = false;

    /* Pinned */
    bool                 m_pinVideoControls = false;
    bool                 m_seekThumbnail = true;
    bool                 m_seekSubtitleCues = true;
    bool                 m_seekTimeScale = false;
    float                m_pinOpacity       = 1.0f;

    bool                 m_useGlobalShortcuts = true;
    QList<QPointer<QObject>> m_shortcutHolders;
    QUrl                 m_dialogFilepath; /* Last path used in dialogs */

    /* States */
    double               m_playerPlaylistWidth = 120;
    MainInterfaceModes   m_mainInterfaceModes = { MAININTERFACE_MODE_MAINDISPLAY };
    MainInterfaceMode    m_initialEffectiveMainInterfaceMode = MAININTERFACE_MODE_MAINDISPLAY;

    double               m_artistAlbumsWidth = 120;

    VLCVarChoiceModel* m_extraInterfaces = nullptr;

    ControlbarProfileModel* m_controlbarProfileModel = nullptr;

    bool m_hasAcrylicSurface = false;
    bool m_acrylicActive = false;

    bool m_smoothScroll = true;

    bool m_preferHotkeys = false;
    QPointer<QObject> m_keysBeforeHotkeys;
    QPointer<QObject> m_subtitleWheelArea;
    QPointer<QObject> m_subtitleWheelExclusion;
    bool m_wheelCapture = false;

    int m_maxVolume = 125;

    float m_safeArea = 0.0;

    int m_mouseHideTimeout = 1000;
    int m_fsSensitivity = 3;
    bool m_fullscreenControls = true;
    bool m_fullscreenEdgeBars = false;
    int m_fsShortcutFeedback = 0;
    bool m_shortcutFeedbackActive = false;
    int m_hotkeySerial = 0;
    // the jumps of the keys pressed in a row ("+30 s")
    shortcutfeedback::SeekSum m_seekSum;
    // The kind (ShortcutKind) of an action of VLC ("jump+short") now: the
    // arrows of a 360 degrees video turn it (the picture shows it)
    int shortcutKindOf(const QString &action) const;
    // A key sent to the hotkeys with the feedback on: shortcutFeedback(), and
    // no message of the core on the video for a moment
    void giveShortcutFeedback(int vlcKey);
    // the same for an action by its name without "key-" ("jump+short")
    void giveActionFeedback(const QString &action);
    /// whether the key is bound to an action that switches between states
    bool isSwitchHotkey(int vlcKey) const;
    bool m_playlistTree = false;
    int m_doubleClickAction = 1;
    QString m_mouseClickAction, m_mouseDoubleClickAction, m_mouseMiddleClickAction;
    // "mouse-pause-policy" as the option had it at the last read (loadPrefs)
    QByteArray m_clickPolicyOption;
    bool m_clickPolicyRead = false;
    int m_videoFrame = 1;
    bool m_videoFrameAutoHide = false;
    bool m_videoDragWindow = false;
    bool m_titleLocation = false;
    bool m_volumePinch = false;
    QList<QPointer<QObject>> m_volumePinchControls;
    int m_volumeMeterPosition = 0;
    bool m_volumeSliderActive = false;
    bool m_clickPauses = true;
    bool m_showErrorDialogs = true;
    bool m_alwaysShowPlayerBar = true;
    bool m_glassSidebar = false;
    bool m_artistPictures = false;
    bool m_otherCopyRuns = false;
    int m_windowSlot = -1;
    std::unique_ptr<QLockFile> m_windowSlotLock;
    bool m_increaseContrast = false;
    bool m_nameInTitle = true;
    float m_windowOpacity = 1.f;

    bool m_albumSections = true;

    bool m_lyricsMode = true;

    bool m_usingTouch = false;

    OsType m_osName;
    int m_osVersion;

    bool m_bgCone = true;
    // "qt-minimal-view" as last read: the view follows it at the start and
    // when it changes, not on every save of the settings (a UI hidden with
    // Ctrl+H stays hidden)
    bool m_minimalViewOption = false;
    bool m_floatingPip = false;
    QSize m_videoSourceSize;
    bool m_windowSuportExtendedFrame = false;
    unsigned m_windowExtendedMargin = 0;

    std::unique_ptr<CSDButtonModel> m_csdButtonModel;
    // the language last applied (applyInterfaceLanguage): empty, the one VLC
    // started in
    QString m_interfaceLanguage;
    bool m_rightToLeft = false;

    SearchCtx* m_search = nullptr;
    SortCtx* m_sort = nullptr;

#ifdef UPDATE_CHECK
    //m_updateModel is created on first access
    mutable std::unique_ptr<UpdateModel> m_updateModel;
#endif

    ThreadRunner* m_threadRunner = nullptr;

    /* The hotkeys reach the core from a thread of their own, in their order:
     * an action may wait for a video output that waits for this thread (to
     * enable its window), the interface would freeze */
    QThread* m_hotkeyThread = nullptr;
    QObject* m_hotkeyContext = nullptr;
    // Set when the interface closes, read by the hotkeys still queued (shared:
    // the thread may outlive the interface)
    std::shared_ptr<std::atomic<bool>> m_hotkeysClosed = std::make_shared<std::atomic<bool>>(false);
    void postHotkey(int vlcKey);
    // An action of VLC by the name of its option, as its key would run it
    bool runAction(const QString &option);
    // Whether the key is one of the action's keys (VLC's hotkey settings)
    bool isHotkeyOf(const char *action, int vlcKey) const;

    std::unique_ptr<ModelRecoveryAgent> m_playlistRecoveryAgent;
    QMetaObject::Connection m_closeOnStopConnection;

public slots:
    void toggleToolbarMenu();
    void toggleInterfaceFullScreen();
    void exitFullscreen();
    void setPlayerPlaylistWidth( double factor );
    void setInterfaceAlwaysOnTop( bool );
    void setShowRemainingTime( bool );
    void setGridView( bool );
    void setGrouping( Grouping );
    void setAlbumSections( bool );
    void setLyricsMode( bool );
    void incrementIntfUserScaleFactor( bool increment);
    void setIntfUserScaleFactor( double );
    /// "Interface size": 0 Automatic, else one of its percentages; kept
    void setInterfaceSize( int percent );
    void setHasToolbarMenu( bool );

    void setPinVideoControls( bool );
    void setRightToLeft( bool );
    void setPinOpacity( float );

    void setbgCone(bool);
    void updateIntfScaleFactor();
    void onWindowVisibilityChanged(QWindow::Visibility);
    void setHasAcrylicSurface(bool);

    void setMinimalView(bool);
    void setPlayerView(bool);
    void setFloatingPip(bool);
    void toggleFloatingPip();

    /// @a autoRepeat: the key is held down and this is one of its repeats
    void sendHotkey(Qt::Key key, Qt::KeyboardModifiers modifiers, bool autoRepeat = false );
    void sendVLCHotkey(int vlcHotkey);

    void emitBoss();
    void emitRaise();
    void emitShow();

    virtual void reloadPrefs();
    // Repeat, Shuffle, Stop after each item, When playback finishes, from
    // the saved options: on the play queue now (the core reads them once)
    void applyPlayOrder();
    VLCVarChoiceModel* getExtraInterfaces();

    bool pasteFromClipboard();

protected slots:
    void onInputChanged( bool );
    void onVOutChanged( bool );

signals:
    void fullscreenInterfaceToggled( bool );
    void setInterfaceVisibible(bool, bool requestActivate = false);
    void setInterfaceFullScreen( bool );
    void toggleWindowVisibility(bool requestActivate = false);
    void askToQuit();
    /* the QML of the interface is about to be destroyed (VLC quits): what
     * an open window keeps when it closes is kept now */
    void interfaceUnloading();
    void askShow();
    void askBoss();
    void askRaise();
    void floatingPipChanged(bool);
    void videoSourceSizeChanged();
    void kc_pressed(); /* easter eggs */

    void playerPlaylistWidthChanged(double);
    void interfaceAlwaysOnTopChanged(bool);
    void hasEmbededVideoChanged(bool);
    void showRemainingTimeChanged(bool);
    void gridViewChanged( bool );
    void gridSizeChanged( int );
    void folderDetailsChanged( bool );
    void hasGridListModeChanged( bool );
    void groupingChanged( Grouping );
    void albumSectionsChanged( bool );
    void lyricsModeChanged( bool );
    void colorSchemeChanged( QString );
    void useClientSideDecorationChanged();
    void windowButtonsInsetChanged();
    void hasToolbarMenuChanged();
    void firstFrameSwappedChanged();

    /// forward window maximise query to the actual window or widget
    void requestInterfaceMaximized();
    /// forward window normal query to the actual window or widget
    void requestInterfaceNormal();
    /// forward window normal query to the actual window or widget
    void requestInterfaceMinimized();

    void intfScaleFactorChanged();
    void interfaceSizeChanged();
    void automaticInterfaceSizeChanged();
    void intfDevicePixelRatioChanged();
    // the language of the interface changed: texts made once (models, menus,
    // dialogs) are made again; qsTr() bindings are retranslated by the engine
    void interfaceLanguageChanged();
    // the app's icon (QApplication::windowIcon()) in the logo's color
    void logoIconChanged();

    void pinVideoControlsChanged();
    void rightToLeftChanged();
    void seekThumbnailChanged();
    void seekSubtitleCuesChanged();
    void seekTimeScaleChanged();
    void pinOpacityChanged();

    void hasAcrylicSurfaceChanged(bool);

    void acrylicActiveChanged();

    void smoothScrollChanged();

    void preferHotkeysChanged();
    void keysBeforeHotkeysChanged();
    void subtitleWheelAreaChanged();
    void subtitleWheelExclusionChanged();
    void wheelCaptureChanged();
    // a Back or Forward button of the mouse while the shortcuts editor waits
    // for a key: the key it stands for (Qt::Key_Back, Qt::Key_Forward)
    void mouseKeyCaptured(int key, int modifiers);

    void useGlobalShortcutsChanged( bool );

    void maxVolumeChanged();

    void safeAreaChanged();

    void mouseHideTimeoutChanged();
    void fsSensitivityChanged();
    void fullscreenControlsChanged();
    void fullscreenEdgeBarsChanged();
    void fsShortcutFeedbackChanged();
    void shortcutFeedbackActiveChanged();
    // A key went to the hotkeys while shortcutFeedbackActive: its kind
    // (ShortcutKind), its action of VLC ("jump+short") and a text: the step
    // of the jumps in a row for a seek ("+30 s", "" when it can't seek), the
    // name of the action for a frame step or a message
    void shortcutFeedback(int kind, const QString &action, const QString &text);
    // The message the core did not draw on the video meanwhile ("Subtitle
    // track: English", "Aspect ratio: 16:9"), in the interface's language
    void shortcutMessage(const QString &text);
    void playlistTreeChanged();
    void doubleClickActionChanged();
    void mouseActionsChanged();
    void videoFrameChanged();
    void videoDragWindowChanged();
    void titleLocationChanged();
    void volumePinchChanged();
    void volumeMeterPositionChanged();
    void volumeSliderActiveChanged();
    void clickPausesChanged();
    void showErrorDialogsChanged();
    void alwaysShowPlayerBarChanged();
    void glassSidebarChanged();
    void artistPicturesChanged();
    void increaseContrastChanged();
    void contrastPaletteChanged();
    void nameInTitleChanged();
    void windowOpacityChanged();

    void navBoxToggled();

    void bgConeToggled();
    void windowSuportExtendedFrameChanged();
    void windowExtendedMarginChanged(unsigned margin);

    void artistAlbumsWidthChanged( double );

    void mainInterfaceModesChanged(MainInterfaceModes);

    void usingTouchChanged();

    /// a value was set with setSettingValue(), or removed (removeSettingValue)
    void settingValueChanged(const QString &key);

    /// the accent of the system changed (Follow the Windows accent color)
    void systemAccentChanged();

    /// the palette shown changed (previewed, saved, restored, a profile's)
    void paletteChanged();

private:
#ifdef _WIN32
    struct WinMsgHistoryFilter
    {
        std::mutex mutex;
        QRegularExpression expression;
    } m_winMsgHistoryFilter;

    static int WinMsgHistoryFilterCB(vlc_object_t *, const char *, vlc_value_t,
                                     vlc_value_t value, void *data);
#endif

    void loadPrefs(bool callSignals);
    void loadHistoryFilter();
    void loadFromSettingsImpl(bool callSignals);
    void applySetupChoices();
};

Q_DECLARE_OPERATORS_FOR_FLAGS(MainCtx::MainInterfaceModes)

#endif
