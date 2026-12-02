/*****************************************************************************
 * dialogs_provider.hpp : Dialogs provider
 ****************************************************************************
 * Copyright (C) 2006-2008 the VideoLAN team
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

#ifndef QVLC_DIALOGS_PROVIDER_H_
#define QVLC_DIALOGS_PROVIDER_H_

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include <cassert>

#include "qt.hpp"

#include "dialogs/open/open.hpp"

#include "playlist/playlist_item.hpp"
#include "playlist/media.hpp"

#include "util/singleton.hpp"
#include "util/shared_input_item.hpp"

#include "medialibrary/mlqmltypes.hpp"
#include "medialibrary/mlplaylistlistmodel.hpp"

#include <QObject>
#include <QStringList>
#include <QSet>
#include <QMessageBox>
#include <QPointer>
#include <QVariantMap>

#include <functional>
#include <map>

#include "widgets/native/redesign_message_box.hpp"

#include <vlc_es.h>

#define TITLE_EXTENSIONS_MEDIA qtr( "Media Files" )
#define TITLE_EXTENSIONS_VIDEO qtr( "Video Files" )
#define TITLE_EXTENSIONS_AUDIO qtr( "Audio Files" )
#define TITLE_EXTENSIONS_IMAGE qtr( "Image Files" )
#define TITLE_EXTENSIONS_PLAYLIST qtr( "Playlist Files" )
#define TITLE_EXTENSIONS_SUBTITLE qtr( "Subtitle Files" )
#define TITLE_EXTENSIONS_ALL qtr( "All Files" )
#define EXTENSIONS_ALL "*"
#define ADD_EXT_FILTER( string, type ) \
    string = string + QString("%1 ( %2 );;") \
            .arg( TITLE_##type ) \
            .arg( QString( type ) );

enum {
    EXT_FILTER_MEDIA     =  0x01,
    EXT_FILTER_VIDEO     =  0x02,
    EXT_FILTER_AUDIO     =  0x04,
    EXT_FILTER_PLAYLIST  =  0x08,
    EXT_FILTER_SUBTITLE  =  0x10,
};

class QEvent;
class QSignalMapper;
class VLCMenuBar;

class OpenDialog;
class FirstRunWizard;
class ExtendedDialog;
class MessagesDialog;
class GotoTimeDialog;
class VLMDialog;
class HelpDialog;
class AboutDialog;
class MediaInfoDialog;
class PlaylistsDialog;
class BookmarksDialog;
class PodcastConfigDialog;
class PluginDialog;
class EpgDialog;
class UpdateDialog;
class PrefsDialog;

class DialogsProvider : public QObject, public Singleton<DialogsProvider>
{
    Q_OBJECT
    friend class VLCMenuBar;
    friend class Singleton<DialogsProvider>;

public:
    enum Mode
    {
        Show,
        Hide,
        Toggle
    };
    Q_ENUM(Mode)

    Q_PROPERTY(bool openDialogVisible READ openDialogVisible NOTIFY openDialogVisibleChanged FINAL)
    Q_PROPERTY(bool firstRunDialogVisible READ firstRunDialogVisible NOTIFY firstRunDialogVisibleChanged FINAL)
    Q_PROPERTY(bool extendedDialogVisible READ extendedDialogVisible NOTIFY extendedDialogVisibleChanged FINAL)
    Q_PROPERTY(bool messagesDialogVisible READ messagesDialogVisible NOTIFY messagesDialogVisibleChanged FINAL)
    Q_PROPERTY(bool gotoTimeDialogVisible READ gotoTimeDialogVisible NOTIFY gotoTimeDialogVisibleChanged FINAL)
    Q_PROPERTY(bool vlmDialogVisible READ vlmDialogVisible NOTIFY vlmDialogVisibleChanged FINAL)
    Q_PROPERTY(bool helpDialogVisible READ helpDialogVisible NOTIFY helpDialogVisibleChanged FINAL)
    Q_PROPERTY(bool aboutDialogVisible READ aboutDialogVisible NOTIFY aboutDialogVisibleChanged FINAL)
    Q_PROPERTY(bool mediaInfoDialogVisible READ mediaInfoDialogVisible NOTIFY mediaInfoDialogVisibleChanged FINAL)
    Q_PROPERTY(bool bookmarkDialogVisible READ bookmarkDialogVisible NOTIFY bookmarkDialogVisibleChanged FINAL)
    Q_PROPERTY(bool podcastDialogVisible READ podcastDialogVisible NOTIFY podcastDialogVisibleChanged FINAL)
    Q_PROPERTY(bool pluginDialogVisible READ pluginDialogVisible NOTIFY pluginDialogVisibleChanged FINAL)
    Q_PROPERTY(bool egpDialogVisible READ egpDialogVisible NOTIFY egpDialogVisibleChanged FINAL)
    Q_PROPERTY(bool prefsDialogVisible READ prefsDialogVisible NOTIFY prefsDialogVisibleChanged FINAL)
#ifdef UPDATE_CHECK
    Q_PROPERTY(bool updateDialogVisible READ updateDialogVisible NOTIFY updateDialogVisibleChanged FINAL)
#endif

    static DialogsProvider *getInstance()
    {
        const auto instance = Singleton<DialogsProvider>::getInstance<false>();
        assert( instance );
        return instance;
    }
    static DialogsProvider *getInstance( qt_intf_t *p_intf )
    {
        return Singleton<DialogsProvider>::getInstance( p_intf );
    }
    QStringList showSimpleOpen( const QString& help = QString(),
                                int filters = EXT_FILTER_MEDIA |
                                EXT_FILTER_VIDEO | EXT_FILTER_AUDIO |
                                EXT_FILTER_PLAYLIST,
                                const QUrl& path = QUrl() );
    bool isDying() { return b_isDying; }
    static QString getDirectoryDialog( qt_intf_t *p_intf);

    static QString getSaveFileName(QWidget *parent = NULL,
                                    const QString &caption = QString(),
                                    const QUrl &dir = QUrl(),
                                    const QString &filter = QString(),
                                    QString *selectedFilter = NULL );

    Q_INVOKABLE static QVariant getTextDialog(QWidget *parent, const QString& title,
                                              const QString& label,
                                              const QString& placeholder,
                                              bool* ok = nullptr);

    // A message, a question or a prompt drawn as the dialogs of the redesign:
    // in the window of the interface (RedesignMessageDialog.qml, from
    // SetupDialogs.qml) when it is there, else as a RedesignMessageBox. The
    // answer (RedesignMessage::Answer) and the text typed go to callback,
    // unless context (when given) is gone by then. Returns the id of the
    // message.
    using RedesignMessageCallback = std::function<void(int answer, const QString& input)>;
    int showRedesignMessage(const RedesignMessage& message, QObject* context,
                            RedesignMessageCallback callback);
    // The same, waiting for the answer (as QMessageBox::exec() did)
    int execRedesignMessage(const RedesignMessage& message, QString* input = nullptr);

    void addQueueItemsToPlaylist(const QList<PlaylistItem>& items);

protected:
    void customEvent( QEvent *) override;

    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void showSimpleOpenAndAppend( bool start );
    DialogsProvider( qt_intf_t * );
    virtual ~DialogsProvider() override;

    void loadMediaFile( es_format_category_e category, int filter, const QString& dialogTitle );
    // A playlist file chosen by the user and the export module of its
    // type (empty: cancelled)
    QString askPlaylistFile( const QString& title, const char **module, bool m3uOnly = false );

    qt_intf_t *p_intf;

    std::unique_ptr<QMenu> popupMenu;
    std::unique_ptr<QMenu> videoPopupMenu;
    std::unique_ptr<QMenu> audioPopupMenu;
    std::unique_ptr<QMenu> miscPopupMenu;

    QPointer<PrefsDialog> m_prefsDialog;

    std::unique_ptr<OpenDialog> m_openDialog;
    std::unique_ptr<FirstRunWizard> m_firstRunDialog;
    std::unique_ptr<ExtendedDialog> m_extendedDialog;
    std::unique_ptr<MessagesDialog> m_messagesDialog;
    std::unique_ptr<GotoTimeDialog> m_gotoTimeDialog;
    std::unique_ptr<VLMDialog> m_vlmDialog;
    std::unique_ptr<HelpDialog> m_helpDialog;
    std::unique_ptr<AboutDialog> m_aboutDialog;
    std::unique_ptr<MediaInfoDialog> m_mediaInfoDialog;
    std::unique_ptr<BookmarksDialog> m_bookmarkDialog;
    std::unique_ptr<PodcastConfigDialog> m_podcastDialog;
    std::unique_ptr<PluginDialog> m_pluginDialog;
    std::unique_ptr<EpgDialog> m_egpDialog;
#ifdef UPDATE_CHECK
    std::unique_ptr<UpdateDialog> m_updateDialog;
#endif
    std::unique_ptr<input_item_parser_id_t,
                    decltype(&input_item_parser_id_Release)> m_parser;

    QWidget* root;
    bool b_isDying;
    QSet<QString> m_redesignDialogs;

    struct PendingMessage
    {
        RedesignMessage message;
        QPointer<QObject> context;
        bool hasContext = false;
        RedesignMessageCallback callback;
        // given to the host, or shown as a RedesignMessageBox
        bool delivered = false;
        bool boxed = false;
    };
    std::map<int, PendingMessage> m_messages;
    int m_lastMessageId = 0;
    QPointer<QObject> m_messageHost;
    void deliverRedesignMessages();
    // the messages no host showed for a while: as RedesignMessageBox
    void boxUndeliveredMessages(int delay);
    void showRedesignMessageBox(int id);

    void openDialog( OpenDialog::OpenTab );

    template<typename T>
    inline void ensureDialog(std::unique_ptr<T>& dialog);
    template<typename T>
    void toggleDialogVisible(std::unique_ptr<T>& dialog);

    // The dialogs and the menus make their texts once: in another language
    // of the interface (MainCtx::interfaceLanguageChanged), they are made
    // again. MainCtx is made after this provider: followed once it is.
    void followInterfaceLanguage();
    void retranslate();
    // A dialog of a previous language, once hidden, is released: made in the
    // language of the interface when it is next shown
    template<typename T>
    void renewDialog(std::unique_ptr<T>& dialog);
    void renewStaleDialogs();
    QMetaObject::Connection m_languageConnection;
    // the dialogs made in a previous language, open then
    QSet<QObject *> m_staleDialogs;
    // the information of an item (its reference taken), read first when
    // it was not yet
    void mediaInfoDialogOf( input_item_t* inputItem );

public slots:
    void playlistsDialog( const QVariantList & listMedia, MLPlaylistListModel::PlaylistType type = MLPlaylistListModel::PLAYLIST_TYPE_ALL);
    void bookmarksDialog();
    void mediaInfoDialog( void );
    void mediaInfoDialog( const SharedInputItem& inputItem );
    void mediaInfoDialog( const PlaylistItem& pItem );
    void mediaInfoDialog( const MLItemId& itemId );
    // of a file the library does not list as a media (a playlist file)
    void mediaInfoDialogForMrl( const QString& mrl );
    void mediaCodecDialog();
    // "Show confirmation and error dialogs" off (qt-error-dialogs): true
    // without asking, unless the action cannot be undone (always)
    // acceptText: the action (else Yes, and No for cancelText); Return
    // gives No, as the default button of the question was
    bool questionDialog(const QString& text, const QString& title = {}, bool always = false,
                        const QString& acceptText = {}, const QString& cancelText = {});
    QMessageBox::StandardButton messageDialog(const QString& text,
                                              const QString& title = {},
                                              const QMessageBox::StandardButtons buttons = QMessageBox::NoButton,
                                              const QMessageBox::StandardButton defaultButton = QMessageBox::NoButton,
                                              const QMessageBox::Icon icon = QMessageBox::NoIcon);
    void prefsDialog();
    // the settings at one of their pages ("subtitles", "audio", "video"...)
    void prefsDialogSection(const QString &category);
    void nativePrefsDialog();
    void nativeEffectsDialog(int page = 0);
    void playerMenuDialog();
    void sleepTimerDialog();
    void audioVisualizationDialog();
    void hdrOutputDialog();
    void shortcutsDialog();
    void networkStreamDialog();
    void setRedesignDialogVisible(const QString& name, bool visible);
    // RedesignMessageDialog.qml: the item showing the messages (the last
    // one set), and the answer to one
    void setRedesignMessageHost(QObject* host);
    void releaseRedesignMessageHost(QObject* host);
    void answerRedesignMessage(int id, int answer, const QString& input);
    void firstRunDialog();
    void extendedDialog(int page = 0);
    void synchroDialog();
    void messagesDialog( int page = 0 );
    void sendKey( int key );
#ifdef ENABLE_VLM
    void vlmDialog();
#endif
    void helpDialog();
#if defined(UPDATE_CHECK)
    void updateDialog(Mode mode = Toggle);
#endif
    void aboutDialog();
    // the classic About (licence, authors, thanks), behind the redesign's
    void nativeAboutDialog();
    // Go to time, the plugins list, the statistics and the information of a
    // folder: drawn in the window of the interface (SetupDialogs.qml), the
    // classic windows without it (a skin)
    void gotoTimeDialog();
    void podcastConfigureDialog();
    void pluginDialog();
    void statisticsDialog();
    void folderInfoDialog(const QUrl &folder);
    // What's new of this version, again (About)
    void whatsNewDialog();
    // Go to time: the time chosen (seconds)
    void goToTime(double seconds);
    void epgDialog();
    void setPopupMenu();
    void destroyPopupMenu();

    void openFileGenericDialog( intf_dialog_args_t * );

    void simpleOpenDialog( bool start = true );

    void openDialog();
    void openDiscDialog();
    void openFileDialog();
    void openUrlDialog();
    void openNetDialog();
    void openCaptureDialog();
    void newWindow();

    void PLOpenDir();
    void PLAppendDir();

    // b_transcode_only: the Convert dialog (true) or the Stream output one (false)
    void streamingDialog( QWindow *parent, const QStringList& mrls, bool b_transcode_only = true,
                          QStringList options = QStringList("") );
    void streamingDialog( const QList<QUrl>& urls, bool b_transcode_only = true );
    void openAndStreamingDialogs();
    void openAndTranscodingDialogs();

    void savePlayingToPlaylist();
    void saveMediaToPlaylistFile( const QVector<vlc::playlist::Media>& medias, bool m3uOnly = false );

    void loadSubtitlesFile();
    void loadAudioFile();
    void loadVideoFile();

    void quit();

public:
    void PLAppendDialog( OpenDialog::OpenTab tab = OpenDialog::OPEN_FILE_TAB );

    bool openDialogVisible() const;
    bool firstRunDialogVisible() const;
    bool extendedDialogVisible() const;
    bool messagesDialogVisible() const;
    bool gotoTimeDialogVisible() const;
    bool vlmDialogVisible() const;
    bool helpDialogVisible() const;
    bool aboutDialogVisible() const;
    bool mediaInfoDialogVisible() const;
    bool bookmarkDialogVisible() const;
    bool podcastDialogVisible() const;
    bool pluginDialogVisible() const;
    bool egpDialogVisible() const;
    bool prefsDialogVisible() const;
#ifdef UPDATE_CHECK
    bool updateDialogVisible() const;
#endif

signals:
    void preferencesRequested();
    void preferencesSectionRequested(const QString &category);
    void playerMenuRequested();
    void sleepTimerRequested();
    void audioVisualizationRequested();
    void hdrOutputRequested();
    void shortcutsRequested();
    void networkStreamRequested();
    void aboutRequested();
    void setupRequested();
    void effectsRequested(int page);
    void gotoTimeRequested();
    void pluginsRequested();
    void statisticsRequested();
    void folderInfoRequested(const QUrl &folder);
    void whatsNewRequested();
    void releaseMouseEvents();
    void showToolbarEditorDialog();
    // for the host given (RedesignMessageDialog.qml): show the message, or
    // drop it without an answer
    void redesignMessageRequested(QObject* host, int id, const QVariantMap& message);
    void redesignMessageCancelled(QObject* host, int id);

    //visiblity signal
    void openDialogVisibleChanged();
    void firstRunDialogVisibleChanged();
    void extendedDialogVisibleChanged();
    void messagesDialogVisibleChanged();
    void gotoTimeDialogVisibleChanged();
    void vlmDialogVisibleChanged();
    void helpDialogVisibleChanged();
    void aboutDialogVisibleChanged();
    void mediaInfoDialogVisibleChanged();
    void bookmarkDialogVisibleChanged();
    void podcastDialogVisibleChanged();
    void pluginDialogVisibleChanged();
    void egpDialogVisibleChanged();
    void prefsDialogVisibleChanged();
#ifdef UPDATE_CHECK
    void updateDialogVisibleChanged();
#endif
};

class DialogEvent : public QEvent
{
public:
    static const QEvent::Type DialogEvent_Type;
    DialogEvent( int _i_dialog, int _i_arg, intf_dialog_args_t *_p_arg ) :
                 QEvent( DialogEvent_Type )
    {
        i_dialog = _i_dialog;
        i_arg = _i_arg;
        p_arg = _p_arg;
    }

    int i_arg, i_dialog;
    intf_dialog_args_t *p_arg;
};


#endif
