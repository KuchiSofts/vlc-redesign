/*****************************************************************************
 * dialogs_provider.cpp : Dialog Provider
 *****************************************************************************
 * Copyright (C) 2006-2009 the VideoLAN team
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

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include <vlc_common.h>
#include <vlc_interface.h>
#include <vlc_intf_strings.h>
#include <vlc_preparser.h>

#include "qt.hpp"
#include "dialogs_provider.hpp"
#include "player/player_controller.hpp" /* Load Subtitles */
#include "playlist/playlist_controller.hpp"
#include "menus/menus.hpp"
#include "util/qt_dirs.hpp"
#include "util/vlchotkeyconverter.hpp"
#include "maininterface/mainctx.hpp"
#include "maininterface/compositor.hpp"

/* The dialogs */
#include "dialogs/bookmarks/bookmarks.hpp"
#include "dialogs/preferences/preferences.hpp"
#include "dialogs/mediainfo/mediainfo.hpp"
#include "dialogs/messages/messages.hpp"
#include "dialogs/extended/extended.hpp"
#include "dialogs/vlm/vlm.hpp"
#include "dialogs/sout/sout.hpp"
#include "dialogs/sout/convert.hpp"
#include "dialogs/open/open.hpp"
#include "dialogs/open/openurl.hpp"
#include "dialogs/help/help.hpp"
#include "dialogs/gototime/gototime.hpp"
#include "dialogs/podcast/podcast_configuration.hpp"
#include "dialogs/plugins/plugins.hpp"
#include "dialogs/epg/epg.hpp"
#include "dialogs/playlists/playlists.hpp"
#include "dialogs/firstrun/firstrunwizard.hpp"
#include "util/redesign_version.hpp"

#include <vlc_url.h>
#include <vlc_fs.h>
#include <vlc_charset.h>
#include <vlc_strings.h>

#include <algorithm>
#include <cerrno>
#include <vector>

#include <QEvent>
#include <QApplication>
#include <QSignalMapper>
#include <QProcess>
#include <QElapsedTimer>
#include <QDir>
#include <QFileInfo>
#include <QFileDialog>
#include <QUrl>
#include <QInputDialog>
#include <QPointer>
#include <QMessageBox>
#include <QRegularExpression>
#include <QSet>
#include <QThreadPool>
#include <QEventLoop>
#include <QDesktopServices>
#include <QTimer>
#include <QWindow>

#define I_OP_DIR_WINTITLE I_DIR_OR_FOLDER( N_("Open Directory"), \
                                           N_("Open Folder") )

#define BASE_DIALOG(X) \
    X(prefsDialog) \
    X(openDialog) \
    X(firstRunDialog) \
    X(extendedDialog) \
    X(messagesDialog) \
    X(gotoTimeDialog) \
    X(vlmDialog) \
    X(helpDialog) \
    X(aboutDialog) \
    X(mediaInfoDialog) \
    X(bookmarkDialog) \
    X(podcastDialog) \
    X(pluginDialog)\
    X(egpDialog)


#ifdef UPDATE_CHECK
#define ALL_DIALOG(X) \
    BASE_DIALOG(X) \
    X(updateDialog)
#else
#define ALL_DIALOG(X) BASE_DIALOG(X)
#endif

/* The dialogs made again in another language of the interface. Not the
 * messages (made again in place: the log is kept), nor VLM (its dialog holds
 * the broadcasts), nor the preferences (deleted when closed) */
#define RENEWED_BASE_DIALOG(X) \
    X(openDialog) \
    X(firstRunDialog) \
    X(extendedDialog) \
    X(gotoTimeDialog) \
    X(helpDialog) \
    X(aboutDialog) \
    X(mediaInfoDialog) \
    X(bookmarkDialog) \
    X(podcastDialog) \
    X(pluginDialog) \
    X(egpDialog)

#ifdef UPDATE_CHECK
#define RENEWED_DIALOG(X) \
    RENEWED_BASE_DIALOG(X) \
    X(updateDialog)
#else
#define RENEWED_DIALOG(X) RENEWED_BASE_DIALOG(X)
#endif

DialogsProvider::DialogsProvider( qt_intf_t *_p_intf )
    : QObject( NULL ), p_intf( _p_intf ), m_parser( nullptr, &input_item_parser_id_Release )

{
    b_isDying = false;
    /* MainCtx is made after this: its language followed from the event loop
     * (and when a dialog or a menu is made) */
    QMetaObject::invokeMethod( this, &DialogsProvider::followInterfaceLanguage,
                               Qt::QueuedConnection );
    // (kept by an earlier version with their password)
    const QStringList links = getSettings()->value( "OpenDialog/netMRL" ).toStringList();
    if( !links.isEmpty() )
        NetOpenPanel::save( getSettings(), links );
}

DialogsProvider::~DialogsProvider()
{
    /* free parentless menus  */
    VLCMenuBar::freeRendererMenu();
}

void DialogsProvider::quit()
{
    if (b_isDying)
        return;
    b_isDying = true;
    assert(qApp);
    qApp->setProperty("isDying", true);
    libvlc_Quit( vlc_object_instance(p_intf) );
}

void DialogsProvider::customEvent( QEvent *event )
{
    if( event->type() == DialogEvent::DialogEvent_Type )
    {
        followInterfaceLanguage();
        DialogEvent *de = static_cast<DialogEvent*>(event);
        switch( de->i_dialog )
        {
        case INTF_DIALOG_FILE_SIMPLE:
        case INTF_DIALOG_FILE:
            openDialog(); break;
        case INTF_DIALOG_FILE_GENERIC:
            openFileGenericDialog( de->p_arg ); break;
        case INTF_DIALOG_DISC:
            openDiscDialog(); break;
        case INTF_DIALOG_NET:
            openNetDialog(); break;
        case INTF_DIALOG_SAT:
        case INTF_DIALOG_CAPTURE:
            openCaptureDialog(); break;
        case INTF_DIALOG_DIRECTORY:
            PLAppendDir(); break;
        case INTF_DIALOG_PLAYLIST:
            //FIXME
            //playlistDialog(); break;
            break;
        // case INTF_DIALOG_PLAYLISTS:
        // FIXME: `intf_dialog_args_t` is not supported by `PlaylistsDialog`.
        case INTF_DIALOG_MESSAGES:
            messagesDialog(); break;
        case INTF_DIALOG_FILEINFO:
           mediaInfoDialog(); break;
        case INTF_DIALOG_PREFS:
           prefsDialog(); break;
        case INTF_DIALOG_BOOKMARKS:
           bookmarksDialog(); break;
        case INTF_DIALOG_EXTENDED:
           extendedDialog(); break;
        case INTF_DIALOG_SENDKEY:
           sendKey( de->i_arg ); break;
#ifdef ENABLE_VLM
        case INTF_DIALOG_VLM:
           vlmDialog(); break;
#endif
        case INTF_DIALOG_POPUPMENU:
        {
           popupMenu.reset();
           bool show = (de->i_arg != 0);
           if( show )
           {
              //popping a QMenu prevents mouse release events to be received,
              //this ensures the coherency of the vout mouse state.
              emit releaseMouseEvents();
              popupMenu.reset(VLCMenuBar::PopupMenu( p_intf, true ));
           }
           break;
        }
        case INTF_DIALOG_AUDIOPOPUPMENU:
        {
           audioPopupMenu.reset();
           bool show = (de->i_arg != 0);
           if( show )
               audioPopupMenu.reset(VLCMenuBar::AudioPopupMenu( p_intf, show ));
           break;
        }
        case INTF_DIALOG_VIDEOPOPUPMENU:
        {
           videoPopupMenu.reset();
           bool show = (de->i_arg != 0);
           if( show )
               videoPopupMenu.reset(VLCMenuBar::VideoPopupMenu( p_intf, show ));
           break;
        }
        case INTF_DIALOG_MISCPOPUPMENU:
        {
           miscPopupMenu.reset();
           bool show = (de->i_arg != 0);
           if( show )
               miscPopupMenu.reset(VLCMenuBar::MiscPopupMenu( p_intf, show ));
           break;
        }
        case INTF_DIALOG_WIZARD:
        case INTF_DIALOG_STREAMWIZARD:
            openAndStreamingDialogs(); break;
#ifdef UPDATE_CHECK
        case INTF_DIALOG_UPDATEVLC:
            updateDialog(); break;
#endif
        case INTF_DIALOG_EXIT:
            quit(); break;
        default:
           msg_Warn( p_intf, "unimplemented dialog" );
        }
    }
}

bool DialogsProvider::eventFilter(QObject *watched, QEvent *event) {
    assert(event);
    assert(watched);

#define CASE_DIALOG(dialog) \
    if (watched == m_ ## dialog .get()) { \
        emit dialog ## VisibleChanged(); \
        break;\
    }

    // made in a previous language of the interface: made again once hidden
    if (event->type() == QEvent::Hide && m_staleDialogs.contains(watched))
        QMetaObject::invokeMethod(this, &DialogsProvider::renewStaleDialogs, Qt::QueuedConnection);

    switch (event->type()) {
    case QEvent::Hide:
    case QEvent::Show:
    case QEvent::Close:
    case QEvent::Destroy:
    {
        ALL_DIALOG(CASE_DIALOG)
        break;
    }
    default:
        break;
    }
    return false;
}


/****************************************************************************
 * Individual simple dialogs
 ****************************************************************************/
const QEvent::Type DialogEvent::DialogEvent_Type =
        (QEvent::Type)QEvent::registerEventType();

void DialogsProvider::extendedDialog(int page)
{
    // as the preferences: the native effects without the main interface
    if( p_intf->p_mi )
        emit effectsRequested(page == 1 ? 1 : 0);
    else
        nativeEffectsDialog(page == 1 ? 1 : 0);
}

void DialogsProvider::synchroDialog()
{
    ensureDialog(m_extendedDialog);
    if( !m_extendedDialog->isVisible() || /* Hidden */
        m_extendedDialog->currentTab() != 2 )  /* wrong tab */
        m_extendedDialog->showTab( 2 );
    else
        m_extendedDialog->hide();
}

void DialogsProvider::messagesDialog(int page)
{
    ensureDialog(m_messagesDialog);
    if(!m_messagesDialog->isVisible() || page)
        m_messagesDialog->showTab(page);
    else
        m_messagesDialog->toggleVisible();
}

void DialogsProvider::gotoTimeDialog()
{
    if( p_intf->p_mi && !p_intf->b_isDialogProvider )
        emit gotoTimeRequested();
    else
        toggleDialogVisible(m_gotoTimeDialog);
}

void DialogsProvider::goToTime( double seconds )
{
    if( !THEMIM->isStarted() || !THEMIM->isSeekable() || seconds < 0 )
        return;
    THEMIM->setTime( VLC_TICK_FROM_MS( static_cast<int64_t>( seconds * 1000 ) ) );
}

void DialogsProvider::statisticsDialog()
{
    if( p_intf->p_mi && !p_intf->b_isDialogProvider )
    {
        emit statisticsRequested();
        return;
    }
    /* the Statistics tab of Media Information */
    ensureDialog(m_mediaInfoDialog);
    m_mediaInfoDialog->showTab( MediaInfoDialog::INPUTSTATS_PANEL );
}

void DialogsProvider::folderInfoDialog( const QUrl &folder )
{
    if( p_intf->p_mi && !p_intf->b_isDialogProvider )
        emit folderInfoRequested( folder );
    else
        QDesktopServices::openUrl( folder );
}

void DialogsProvider::whatsNewDialog()
{
    if( p_intf->p_mi && !p_intf->b_isDialogProvider )
        emit whatsNewRequested();
}

#ifdef ENABLE_VLM
void DialogsProvider::vlmDialog()
{
    toggleDialogVisible(m_vlmDialog);
}
#endif

void DialogsProvider::helpDialog()
{
    toggleDialogVisible(m_helpDialog);
}

#ifdef UPDATE_CHECK
void DialogsProvider::updateDialog(Mode mode)
{
    ensureDialog(m_updateDialog);
    assert(m_updateDialog);

    switch (mode)
    {
    case Mode::Show:
        m_updateDialog->show();
        break;
    case Mode::Hide:
        m_updateDialog->hide();
        break;
    case Mode::Toggle:
    default:
        toggleDialogVisible(m_updateDialog);
    };
}
#endif

void DialogsProvider::aboutDialog()
{
    // The redesign's About lives in the main interface; a skin keeps the
    // classic one
    if( p_intf->p_mi )
        emit aboutRequested();
    else
        nativeAboutDialog();
}

void DialogsProvider::nativeAboutDialog()
{
    toggleDialogVisible(m_aboutDialog);
}

void DialogsProvider::mediaInfoDialog( void )
{
    ensureDialog(m_mediaInfoDialog);
    if( !m_mediaInfoDialog->isVisible() || m_mediaInfoDialog->currentTab() != MediaInfoDialog::META_PANEL )
        m_mediaInfoDialog->showTab( MediaInfoDialog::META_PANEL );
    else
        m_mediaInfoDialog->hide();
}

void DialogsProvider::mediaInfoDialog( const SharedInputItem& inputItem )
{
    assert(inputItem.get());

    MediaInfoDialog * const mid = new MediaInfoDialog( p_intf, inputItem );
    mid->setWindowFlag( Qt::Dialog );
    mid->setAttribute( Qt::WA_DeleteOnClose );
    mid->showTab( MediaInfoDialog::META_PANEL );
}

void DialogsProvider::mediaInfoDialog( const PlaylistItem& pItem )
{
    input_item_t *p_input = nullptr;

    vlc_playlist_item_t * const playlistItem = pItem.raw();

    if( playlistItem )
    {
        p_input = vlc_playlist_item_GetMedia(playlistItem);
    }

    if( p_input )
    {
        mediaInfoDialog( SharedInputItem{ p_input } );
    }
}

void DialogsProvider::mediaInfoDialog( const MLItemId& itemId )
{
    assert( p_intf );

    vlc_medialibrary_t* const ml = vlc_ml_instance_get( p_intf );
    assert( ml );

    input_item_t * const inputItem = vlc_ml_get_input_item( ml, itemId.id );
    assert( inputItem );

    mediaInfoDialogOf( inputItem );
}

void DialogsProvider::mediaInfoDialogForMrl( const QString& mrl )
{
    input_item_t * const inputItem = input_item_New( qtu( mrl ), NULL );
    if ( inputItem )
        mediaInfoDialogOf( inputItem );
}

void DialogsProvider::mediaInfoDialogOf( input_item_t* const inputItem )
{
    const SharedInputItem sharedInputItem { inputItem, false };
    if ( input_item_IsPreparsed( inputItem ) )
    {
        mediaInfoDialog( sharedInputItem );
    }
    else
    {
        static const input_item_parser_cbs_t cbs = {
            // on_preparse_ended
            []( input_item_t * const item, int status, void * const userData ) {
                const auto dp = static_cast<DialogsProvider *>( userData );

                if ( status != VLC_SUCCESS )
                    qWarning( "Could not preparse input item %p. Status %i", item, status );

                const SharedInputItem sharedInputItem{ item };

                QMetaObject::invokeMethod( dp, [dp, sharedInputItem]() {
                        dp->m_parser.reset();
                        dp->mediaInfoDialog( sharedInputItem );
                    }, Qt::QueuedConnection );
            },
            // on_subtree_added
            NULL,
            // on_attachments_added
            NULL,
        };

        const struct input_item_parser_cfg cfg = {
            .cbs = &cbs,
            .cbs_data = this,
            .subitems = true,
            .interact = false,
        };

        m_parser = vlc::wrap_cptr( input_item_Parse( VLC_OBJECT( p_intf ),
                                   inputItem, &cfg ),
                                   &input_item_parser_id_Release );
    }
}

bool DialogsProvider::questionDialog(const QString& text, const QString &title, bool always,
                                     const QString &acceptText, const QString &cancelText)
{
    if (!always && !var_InheritBool(p_intf, "qt-error-dialogs"))
        return true;

    RedesignMessage message;
    message.title = title.isEmpty() ? qtr("Confirm") : title;
    message.heading = text;
    message.acceptText = acceptText.isEmpty() ? qtr("Yes") : acceptText;
    message.cancelText = (acceptText.isEmpty() && cancelText.isEmpty()) ? qtr("No") : cancelText;
    // (No was the default button)
    message.defaultAccept = false;
    return execRedesignMessage(message) == RedesignMessage::Accepted;
}

void DialogsProvider::mediaCodecDialog()
{
    ensureDialog(m_mediaInfoDialog);

    if( !m_mediaInfoDialog->isVisible() || m_mediaInfoDialog->currentTab() != MediaInfoDialog::INFO_PANEL )
        m_mediaInfoDialog->showTab( MediaInfoDialog::INFO_PANEL );
    else
        m_mediaInfoDialog->hide();
}

QMessageBox::StandardButton DialogsProvider::messageDialog(const QString &text,
                                                           const QString &title,
                                                           const QMessageBox::StandardButtons buttons,
                                                           const QMessageBox::StandardButton defaultButton,
                                                           const QMessageBox::Icon icon)
{
    // The buttons of the message box as the two of the redesign's dialogs:
    // the action on the right, the other one on the left
    struct Choice { QMessageBox::StandardButton button; const char *text; };
    static const Choice actions[] = {
        { QMessageBox::Ok, N_("OK") }, { QMessageBox::Yes, N_("Yes") },
        { QMessageBox::Save, N_("Save") }, { QMessageBox::Retry, N_("Retry") },
        { QMessageBox::Apply, N_("Apply") }, { QMessageBox::Open, N_("Open") },
        { QMessageBox::YesToAll, N_("Yes to All") }, { QMessageBox::Ignore, N_("Ignore") },
        { QMessageBox::Close, N_("Close") },
    };
    static const Choice others[] = {
        { QMessageBox::Cancel, N_("Cancel") }, { QMessageBox::No, N_("No") },
        { QMessageBox::Abort, N_("Abort") }, { QMessageBox::Discard, N_("Discard") },
        { QMessageBox::NoToAll, N_("No to All") }, { QMessageBox::Close, N_("Close") },
    };

    QMessageBox::StandardButton accept = QMessageBox::NoButton;
    QMessageBox::StandardButton reject = QMessageBox::NoButton;
    RedesignMessage message;
    for (const Choice &choice : actions)
    {
        if (buttons.testFlag(choice.button))
        {
            accept = choice.button;
            message.acceptText = qtr(choice.text);
            break;
        }
    }
    for (const Choice &choice : others)
    {
        if (choice.button != accept && buttons.testFlag(choice.button))
        {
            reject = choice.button;
            message.cancelText = qtr(choice.text);
            break;
        }
    }
    // no buttons: OK, alone
    if (accept == QMessageBox::NoButton)
    {
        accept = QMessageBox::Ok;
        message.acceptText = qtr("OK");
    }
    message.cancelVisible = reject != QMessageBox::NoButton;

    message.title = title;
    if (message.title.isEmpty())
        message.title = (icon == QMessageBox::Warning || icon == QMessageBox::Critical)
                        ? qtr("Error") : QStringLiteral(VLC_REDESIGN_NAME);
    message.heading = text;
    message.defaultAccept = defaultButton == QMessageBox::NoButton || defaultButton == accept;

    const int answer = execRedesignMessage(message);
    if (answer == RedesignMessage::Accepted)
        return accept;
    // closed (Escape, the close button): the other button, else the only one
    return reject != QMessageBox::NoButton ? reject : accept;
}

int DialogsProvider::showRedesignMessage(const RedesignMessage &message, QObject *context,
                                         RedesignMessageCallback callback)
{
    const int id = ++m_lastMessageId;
    PendingMessage &pending = m_messages[id];
    pending.message = message;
    pending.context = context;
    pending.hasContext = context != nullptr;
    pending.callback = std::move(callback);

    // without the interface of the redesign (skins, the dialogs only): a
    // window of its own
    if (!p_intf->p_mi || p_intf->b_isDialogProvider)
        showRedesignMessageBox(id);
    else if (m_messageHost)
    {
        pending.delivered = true;
        emit redesignMessageRequested(m_messageHost, id, message.toVariantMap());
    }
    else
        // at start, before the interface is loaded: shown once it is, else
        // in a window of its own
        boxUndeliveredMessages(10000);
    return id;
}

int DialogsProvider::execRedesignMessage(const RedesignMessage &message, QString *input)
{
    // in the window of the interface only when it shows: else an answer
    // would be waited for from a hidden window (in the system tray,
    // minimized)
    QWindow *window = nullptr;
    if (p_intf->p_mi && !p_intf->b_isDialogProvider && p_intf->p_compositor)
        window = p_intf->p_compositor->interfaceMainWindow();
    if (!m_messageHost || !window || !window->isVisible()
        || (window->windowStates() & Qt::WindowMinimized))
        return RedesignMessageBox::ask(p_intf, message, nullptr, input);

    QEventLoop loop;
    int answer = RedesignMessage::Cancelled;
    QString text;
    bool answered = false;
    const int id = showRedesignMessage(message, nullptr,
                                       [&loop, &answer, &text, &answered](int a, const QString &t) {
        answer = a;
        text = t;
        answered = true;
        loop.quit();
    });
    if (!answered)
        loop.exec(QEventLoop::DialogExec);
    // the loop left otherwise (VLC quitting): the message is dropped, its
    // callback pointing to this frame with it
    if (!answered)
    {
        const auto it = m_messages.find(id);
        if (it != m_messages.end())
        {
            m_messages.erase(it);
            if (m_messageHost)
                emit redesignMessageCancelled(m_messageHost, id);
        }
    }
    if (input)
        *input = text;
    return answer;
}

void DialogsProvider::setRedesignMessageHost(QObject *host)
{
    if (!host || host == m_messageHost)
        return;
    // the messages the previous host shows go to this one
    if (m_messageHost)
    {
        for (const auto &[id, pending] : m_messages)
        {
            if (pending.delivered && !pending.boxed)
                emit redesignMessageCancelled(m_messageHost, id);
        }
    }
    for (auto &entry : m_messages)
    {
        if (!entry.second.boxed)
            entry.second.delivered = false;
    }
    m_messageHost = host;
    // once the host is complete (its connections made)
    QMetaObject::invokeMethod(this, &DialogsProvider::deliverRedesignMessages, Qt::QueuedConnection);
}

void DialogsProvider::releaseRedesignMessageHost(QObject *host)
{
    if (!host || host != m_messageHost)
        return;
    m_messageHost = nullptr;
    bool waiting = false;
    for (auto &entry : m_messages)
    {
        if (!entry.second.boxed)
        {
            entry.second.delivered = false;
            waiting = true;
        }
    }
    // a host coming back (the interface made again) shows them, else
    // they get a window of their own
    if (waiting)
        boxUndeliveredMessages(3000);
}

void DialogsProvider::deliverRedesignMessages()
{
    if (!m_messageHost)
        return;
    std::vector<int> ids;
    for (const auto &[id, pending] : m_messages)
    {
        if (!pending.delivered && !pending.boxed)
            ids.push_back(id);
    }
    for (const int id : ids)
    {
        // (a slot may have answered, and so removed, messages)
        const auto it = m_messages.find(id);
        if (it == m_messages.end() || it->second.delivered || it->second.boxed)
            continue;
        if (!m_messageHost)
            return;
        it->second.delivered = true;
        emit redesignMessageRequested(m_messageHost, id, it->second.message.toVariantMap());
    }
}

void DialogsProvider::boxUndeliveredMessages(int delay)
{
    QTimer::singleShot(delay, this, [this]() {
        std::vector<int> ids;
        for (const auto &[id, pending] : m_messages)
        {
            if (!pending.delivered && !pending.boxed)
                ids.push_back(id);
        }
        for (const int id : ids)
            showRedesignMessageBox(id);
    });
}

void DialogsProvider::showRedesignMessageBox(int id)
{
    const auto it = m_messages.find(id);
    if (it == m_messages.end() || it->second.boxed)
        return;
    it->second.delivered = true;
    it->second.boxed = true;

    auto *box = new RedesignMessageBox(p_intf, it->second.message);
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->setWindowModality(Qt::ApplicationModal);
    box->setInterfaceTransientParent();
    const QPointer<RedesignMessageBox> guard(box);
    connect(box, &QDialog::finished, this, [this, id, guard]() {
        if (guard)
            answerRedesignMessage(id, guard->answer(), guard->inputText());
    });
    box->show();
}

void DialogsProvider::answerRedesignMessage(int id, int answer, const QString &input)
{
    const auto it = m_messages.find(id);
    if (it == m_messages.end())
        return;
    PendingMessage pending = std::move(it->second);
    m_messages.erase(it);
    if (pending.hasContext && !pending.context)
        return;
    if (pending.callback)
        pending.callback(answer, input);
}

void DialogsProvider::playlistsDialog( const QVariantList & medias, MLPlaylistListModel::PlaylistType type )
{
    const auto dialog = new PlaylistsDialog(p_intf, medias, type);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    // (still open at quit: it goes with the dialogs. Left to the closing of
    // all windows, its list outlived the media library it reads, issue #364)
    connect(this, &QObject::destroyed, dialog, [dialog]() { delete dialog; });
    dialog->show(); // "Modeless dialogs are displayed using show()"
}

// An option the user set for an item (start and stop times, a subtitle file, audio only), as opposed to
// what the interface adds by itself: the Open dialog's caching value when it is the default one (a value
// the user raised there is theirs), the empty first piece of its option text, and "not in Recent" for
// Live TV channels and excluded files.
static bool isUserOption(qt_intf_t *intf, const char *option)
{
    if (!option)
        return false;
    while (*option == ':' || *option == ' ')
        ++option;
    if (*option == '\0')
        return false;
    const QByteArray text(option);
    const qsizetype equals = text.indexOf('=');
    const QByteArray name = (equals < 0 ? text : text.left(equals)).trimmed();
    if (name.endsWith("-caching"))
    {
        bool number = false;
        const qlonglong value = equals < 0 ? 0 : text.mid(equals + 1).trimmed().toLongLong(&number);
        return !number || value != var_InheritInteger(intf, name.constData());
    }
    return name != "no-save-recentplay" && name != "save-recentplay";
}

void DialogsProvider::addQueueItemsToPlaylist(const QList<PlaylistItem>& items)
{
    if (items.isEmpty())
        return;

    const bool hasOptions = std::any_of(items.cbegin(), items.cend(), [this](const PlaylistItem& item) {
        input_item_t *input = item.inputItem();
        if (!input)
            return false;
        vlc_mutex_locker locker(&input->lock);
        for (int i = 0; i < input->i_options; i++)
            if (isUserOption(p_intf, input->ppsz_options[i]))
                return true;
        return false;
    });

    const auto addToLibraryPlaylist = [this, items]() {
        QVariantList urls;
        urls.reserve(items.size());
        for (const PlaylistItem& item : items)
            urls.push_back(item.getUrl());
        playlistsDialog(urls);
    };

    if (hasOptions)
    {
        // The library stores media IDs, so an entry's options need a file
        // that can save them alongside that entry.
        RedesignMessage message;
        message.title = qtr("Add to playlist");
        message.heading = qtr("Library playlists cannot keep playback options.");
        message.text = qtr("Save an M3U playlist to keep options such as start and stop times.");
        message.acceptText = qtr("Save as M3U");
        // Still possible: the library playlist, without the options
        message.extraText = qtr("Add without options");
        showRedesignMessage(message, this, [this, items, addToLibraryPlaylist](int answer, const QString&) {
            if (answer == RedesignMessage::Extra)
            {
                QMetaObject::invokeMethod(this, addToLibraryPlaylist, Qt::QueuedConnection);
                return;
            }
            if (answer != RedesignMessage::Accepted)
                return;

            // The file dialog has its own event loop. Open it after the
            // message's answer handler has returned.
            QMetaObject::invokeMethod(this, [this, items]() {
                QVector<vlc::playlist::Media> medias;
                medias.reserve(items.size());
                for (const PlaylistItem& entry : items)
                    if (input_item_t *input = entry.inputItem())
                        medias.emplaceBack(input);
                if (medias.isEmpty())
                    return;
                saveMediaToPlaylistFile(medias, true);
            }, Qt::QueuedConnection);
        });
        return;
    }

    addToLibraryPlaylist();
}

void DialogsProvider::bookmarksDialog()
{
    toggleDialogVisible(m_bookmarkDialog);
}

void DialogsProvider::podcastConfigureDialog()
{
    toggleDialogVisible(m_podcastDialog);
}

void DialogsProvider::pluginDialog()
{
    if( p_intf->p_mi && !p_intf->b_isDialogProvider )
        emit pluginsRequested();
    else
        toggleDialogVisible(m_pluginDialog);
}

void DialogsProvider::epgDialog()
{
    toggleDialogVisible(m_egpDialog);
}

void DialogsProvider::setPopupMenu()
{
    followInterfaceLanguage();
    popupMenu.reset(VLCMenuBar::PopupMenu( p_intf, true ));
}

void DialogsProvider::destroyPopupMenu()
{
    popupMenu.reset();
}

/* Generic open file */
void DialogsProvider::openFileGenericDialog( intf_dialog_args_t *p_arg )
{
    if( p_arg == NULL )
    {
        msg_Warn( p_intf, "openFileGenericDialog() called with NULL arg" );
        return;
    }

    /* Replace the extensions to a Qt format */
    int i = 0;
    QString extensions = qfu( p_arg->psz_extensions );
    while ( ( i = extensions.indexOf( "|", i ) ) != -1 )
    {
        if( ( extensions.count( "|" ) % 2 ) == 0 )
            extensions.replace( i, 1, ");;" );
        else
            extensions.replace( i, 1, "(" );
    }
    extensions.replace( ";*", " *" );
    extensions.append( ")" );

    /* Save */
    if( p_arg->b_save )
    {
        QString file = getSaveFileName( NULL,
                                        qfu( p_arg->psz_title ),
                                        p_intf->p_mi->getDialogFilePath(), extensions );
        if( !file.isEmpty() )
        {
            p_arg->i_results = 1;
            p_arg->psz_results = (char **)vlc_alloc( p_arg->i_results, sizeof( char * ) );
            p_arg->psz_results[0] = strdup( qtu( toNativeSepNoSlash( std::move(file) ) ) );
        }
        else
            p_arg->i_results = 0;
    }
    else /* non-save mode */
    {
        QList<QUrl> urls = QFileDialog::getOpenFileUrls( NULL, qfu( p_arg->psz_title ),
                                       p_intf->p_mi->getDialogFilePath(), extensions );
        p_arg->i_results = urls.count();
        p_arg->psz_results = (char **)vlc_alloc( p_arg->i_results, sizeof( char * ) );
        i = 0;
        foreach( const QUrl &uri, urls )
            p_arg->psz_results[i++] = strdup( uri.toEncoded().constData() );
        if( !urls.isEmpty() )
            p_intf->p_mi->setDialogFilePath(urls.last());
    }

    /* Callback */
    if( p_arg->pf_callback )
        p_arg->pf_callback( p_arg );

    /* Clean afterwards */
    if( p_arg->psz_results )
    {
        for( i = 0; i < p_arg->i_results; i++ )
            free( p_arg->psz_results[i] );
        free( p_arg->psz_results );
    }
    free( p_arg->psz_title );
    free( p_arg->psz_extensions );
    free( p_arg );
}
/****************************************************************************
 * All the open/add stuff
 * Open Dialog first - Simple Open then
 ****************************************************************************/

void DialogsProvider::openDialog( OpenDialog::OpenTab i_tab )
{
    ensureDialog(m_openDialog);
    m_openDialog->showTab( i_tab, OpenDialog::OPEN_AND_PLAY );
}
void DialogsProvider::openDialog()
{
    openDialog( OpenDialog::OPEN_FILE_TAB );
}
void DialogsProvider::openFileDialog()
{
    openDialog( OpenDialog::OPEN_FILE_TAB );
}
void DialogsProvider::openDiscDialog()
{
    openDialog( OpenDialog::OPEN_DISC_TAB );
}
void DialogsProvider::openNetDialog()
{
    // The redesign opens streams in its own dialog (Figma "Open network
    // stream"); without the main interface (skins), the Open dialog does
    if( p_intf->p_mi )
        networkStreamDialog();
    else
        openDialog( OpenDialog::OPEN_NETWORK_TAB );
}
void DialogsProvider::openCaptureDialog()
{
    openDialog( OpenDialog::OPEN_CAPTURE_TAB );
}

/* Same as the open one, but force the enqueue */
void DialogsProvider::PLAppendDialog( OpenDialog::OpenTab tab )
{
    ensureDialog(m_openDialog);
    m_openDialog->showTab( tab, OpenDialog::OPEN_AND_ENQUEUE );
}

/**
 * Simple open
 ***/
void DialogsProvider::simpleOpenDialog(bool start)
{
    // The file dialog runs an event loop of its own: shown once the item
    // that asked for it (a menu item, a button) is out of its handler, which
    // that loop could see destroyed (a QML error, at zoom 1.5 and 2 here)
    QMetaObject::invokeMethod(this, [this, start]() { showSimpleOpenAndAppend(start); },
                              Qt::QueuedConnection);
}

void DialogsProvider::showSimpleOpenAndAppend(bool start)
{
    QStringList urls = DialogsProvider::showSimpleOpen();

    urls.sort();
    QVector<vlc::playlist::Media> medias;
    for( const QString& mrl : urls)
        medias.push_back( vlc::playlist::Media{mrl, QString {}} );
    if (!medias.empty())
        THEMPL->append(medias, start);
}

/* A link typed without its scheme ("example.com/live.m3u8") names a host,
 * not a file of the computer: it gets https, or http for an address,
 * localhost or a port (local servers, IPTV boxes); as NetworkStreamDialog.
 * Returns an empty string for anything else (paths stay paths). */
static QString hostLinkWithScheme( const QString& text )
{
    static const QRegularExpression path( QStringLiteral( "^([/\\\\~.]|[A-Za-z]:([/\\\\]|$))" ) );
    static const QRegularExpression host( QStringLiteral(
        "^(\\[[0-9A-Fa-f:.]+\\]|localhost|[A-Za-z0-9-]+(\\.[A-Za-z0-9-]+)+)(:(\\d+))?([/?#].*)?$" ) );
    static const QRegularExpression ipv4( QStringLiteral( "^\\d{1,3}(\\.\\d{1,3}){3}$" ) );

    if( path.match( text ).hasMatch() )
        return {};
    const QRegularExpressionMatch match = host.match( text );
    if( !match.hasMatch() )
        return {};
    const QString name = match.captured( 1 );
    /* "movie.mkv" names a file (opened as a path, as before), not a host */
    static const QSet<QString> mediaSuffixes = [] {
        QSet<QString> suffixes;
        for( const QString &pattern : QStringLiteral( EXTENSIONS_MEDIA )
                                          .split( QLatin1Char( ';' ), Qt::SkipEmptyParts ) )
            suffixes.insert( pattern.mid( 2 ).toLower() ); /* without "*." */
        return suffixes;
    }();
    if( match.captured( 5 ).isEmpty()
     && mediaSuffixes.contains( name.section( QLatin1Char( '.' ), -1 ).toLower() ) )
        return {};
    const bool address = name.startsWith( QLatin1Char( '[' ) )
                      || name == QLatin1String( "localhost" )
                      || ipv4.match( name ).hasMatch();
    const QString portNumber = match.captured( 4 );
    const bool port = !portNumber.isEmpty() && portNumber != QLatin1String( "443" );
    return ( ( address || port ) ? QStringLiteral( "http://" ) : QStringLiteral( "https://" ) ) + text;
}

/* Url & Clipboard */
/**
 * VLC Redesign: one more window, another copy of the program (issue #283:
 * an ambient sound beside the music). It shares the settings; the media
 * library stays with the window that has it. "One instance", where the
 * option exists and is chosen, is not asked of it: it would hand itself
 * back to this window and end.
 **/
void DialogsProvider::newWindow()
{
    /* One window a time: a key held repeats, and each repeat would start one
     * more copy of the program (the menu, the Media menu and the key all
     * come here). */
    static QElapsedTimer lastStart;
    if( lastStart.isValid() && lastStart.elapsed() < 1500 )
        return;
    lastStart.start();

    QString program = QCoreApplication::applicationFilePath();
    QString folder = QCoreApplication::applicationDirPath();
    QStringList arguments;
    /* Asked of the core, which has the option on Windows and with D-Bus:
     * this plugin is not told at build time, and an option the core does
     * not know would keep the copy from starting. */
    if( config_GetType( "one-instance" ) != 0 )
        arguments << QStringLiteral( "--no-one-instance" );
#if defined(Q_OS_MACOS)
    // The bundle through Launch Services: "open -n" is how macOS starts one
    // more copy of an application (.../Name.app/Contents/MacOS/vlc).
    QDir bundle( folder );
    if( bundle.cdUp() && bundle.cdUp() && bundle.exists()
     && bundle.dirName().endsWith( QLatin1String( ".app" ) ) )
    {
        arguments = QStringList { QStringLiteral( "-n" ), QStringLiteral( "-a" ),
                                  bundle.absolutePath() };
        program = QStringLiteral( "/usr/bin/open" );
    }
#elif !defined(_WIN32)
    // An AppImage: the image itself (its own mount; the program of this
    // one's mount would lose its files when this window closes). Only when
    // this program runs from that image: the variable is also inherited
    // from a launcher that is an AppImage itself. Not an image that was
    // unpacked to run (--appimage-extract-and-run, where it cannot be
    // mounted): started again with that option, each copy would unpack into
    // the same folder and remove it as it ends, under the others. The
    // unpacked program is started as it is; it lasts as long as the window
    // that unpacked it (said in the log).
    const QString appImage = QFile::decodeName( qgetenv( "APPIMAGE" ) );
    const QString appDir = QFileInfo( QFile::decodeName( qgetenv( "APPDIR" ) ) ).canonicalFilePath();
    if( !appImage.isEmpty() && !appDir.isEmpty() && QFileInfo::exists( appImage )
     && QFileInfo( program ).canonicalFilePath().startsWith( appDir + QLatin1Char( '/' ) ) )
    {
        if( QFileInfo( appDir ).fileName().startsWith( QLatin1String( "appimage_extracted_" ) ) )
            msg_Warn( p_intf, "new window: this AppImage was unpacked to run; the new window uses its unpacked "
                              "files, which are removed when this window closes" );
        else
            program = appImage;
        folder = QDir::homePath();
    }
#endif
    msg_Dbg( p_intf, "new window: starting %s %s", qtu( program ),
             qtu( arguments.join( QLatin1Char( ' ' ) ) ) );
    /* (its own folder: not the one this window was opened from, which it
     * would keep busy) */
    if( !QProcess::startDetached( program, arguments, folder ) )
        msg_Err( p_intf, "new window: %s could not be started", qtu( program ) );
}

/**
 * Open a MRL.
 * If the clipboard contains URLs, the first is automatically 'preselected'.
 **/
void DialogsProvider::openUrlDialog()
{
    OpenUrlDialog oud( p_intf );
    if( oud.exec() != QDialog::Accepted )
        return;

    QString url = oud.url().trimmed();
    if( url.isEmpty() )
        return;

    if( !url.contains( qfu( "://" ) ) )
    {
        const QString link = hostLinkWithScheme( url );
        if( !link.isEmpty() )
            url = link;
    }

    char *uri;
    if( !url.contains( qfu( "://" ) ) )
    {
        uri = vlc_path2uri( qtu( url ), NULL );
    } else {
        uri = vlc_uri_fixup( qtu( url ) );
    }

    if( uri == NULL )
        return;
    url = qfu(uri);
    free( uri );

    QVector<vlc::playlist::Media> medias = { {url, QString {}} };
    THEMPL->append(medias, !oud.shouldEnqueue());
}

/* Directory */
/**
 * Open a directory,
 * pl helps you to choose from playlist or media library,
 * go to start or enqueue
 **/
static void openDirectory( qt_intf_t *p_intf, bool go )
{
    QString uri = DialogsProvider::getDirectoryDialog( p_intf );
    if( !uri.isEmpty() )
    {
        QVector<vlc::playlist::Media> medias = { {uri, QString {}} };
        THEMPL->append(medias, go);
    }
}

QString DialogsProvider::getDirectoryDialog( qt_intf_t *p_intf )
{
    const QStringList schemes = QStringList(QStringLiteral("file"));
    QUrl dirurl = QFileDialog::getExistingDirectoryUrl( NULL,
            qfut( I_OP_DIR_WINTITLE ), p_intf->p_mi->getDialogFilePath(),
            QFileDialog::ShowDirsOnly, schemes );

    if( dirurl.isEmpty() ) return QString();

    p_intf->p_mi->setDialogFilePath(dirurl);

    QString dir = dirurl.toLocalFile();
    const char *scheme = "directory";
    if( dir.endsWith( DIR_SEP "VIDEO_TS", Qt::CaseInsensitive ) )
        scheme = "dvd";
    else if( dir.endsWith( DIR_SEP "BDMV", Qt::CaseInsensitive ) )
    {
        scheme = "bluray";
        dir.remove( "BDMV" );
    }

    char *uri = vlc_path2uri( qtu( toNativeSeparators( dir ) ), scheme );
    if( unlikely(uri == NULL) )
        return QString();

    dir = qfu( uri );
    free( uri );

    return dir;
}

void DialogsProvider::PLOpenDir()
{
    // (out of the asking item's handler, as simpleOpenDialog)
    QMetaObject::invokeMethod(this, [this]() { openDirectory( p_intf, true ); },
                              Qt::QueuedConnection);
}

void DialogsProvider::PLAppendDir()
{
    QMetaObject::invokeMethod(this, [this]() { openDirectory( p_intf, false ); },
                              Qt::QueuedConnection);
}

/****************
 * Playlist     *
 ****************/
QString DialogsProvider::askPlaylistFile( const QString& title, const char **module, bool m3uOnly )
{
    static const struct
    {
        char filter_name[14];
        char filter_patterns[5];
        char module[12];
        bool m3u;
    } types[] = {
        { N_("XSPF playlist"), "xspf", "export-xspf", false },
        { N_("M3U playlist"),  "m3u",  "export-m3u",  true },
        { N_("M3U8 playlist"), "m3u8", "export-m3u8", true },
        { N_("HTML playlist"), "html", "export-html", false },
    };

    QStringList filters;
    QString ext = getSettings()->value( "last-playlist-ext" ).toString();

    for( const auto& type : types )
    {
        if( m3uOnly && !type.m3u )
            continue;
        QString tmp = qfut( type.filter_name ) + " (*." + type.filter_patterns + ")";
        if( ext == qfu( type.filter_patterns ) )
            filters.insert( 0, tmp );
        else
            filters.append( tmp );
    }

    QString selected;
    QString file = getSaveFileName( NULL, title,
                                    p_intf->p_mi->getDialogFilePath(), filters.join( ";;" ),
                                    &selected );
    const char *psz_selected_module = NULL;
    const char *psz_last_playlist_ext = NULL;

    if( file.isEmpty() )
        return {};

    /* First test if the file extension is set, and different to selected filter */
    for( const auto& type : types )
    {
        if( m3uOnly && !type.m3u )
            continue;
        if ( file.endsWith( QString( "." ) + qfu( type.filter_patterns ) ) )
        {
            psz_selected_module = type.module;
            psz_last_playlist_ext = type.filter_patterns;
            break;
        }
    }

    /* otherwise apply the selected extension */
    if ( !psz_last_playlist_ext )
    {
        for( const auto& type : types )
        {
            if( m3uOnly && !type.m3u )
                continue;
            if ( selected.startsWith( qfut( type.filter_name ) ) )
            {
                psz_selected_module = type.module;
                psz_last_playlist_ext = type.filter_patterns;
                /* Fix file extension */
                file = file.append( QString( "." ) + qfu( psz_last_playlist_ext ) );
                break;
            }
        }
    }

    if ( !psz_selected_module )
        return {};
    getSettings()->setValue( "last-playlist-ext", psz_last_playlist_ext );
    *module = psz_selected_module;
    return file;
}

void DialogsProvider::savePlayingToPlaylist()
{
    const char *module = nullptr;
    const QString file = askPlaylistFile( qtr( "Save play queue as..." ), &module );
    if ( file.isEmpty() )
        return;
    const QString path = toNativeSeparators( file );
    vlc_playlist_Lock( p_intf->p_playlist  );
    const int ret = vlc_playlist_Export( p_intf->p_playlist, qtu( path ), module );
    vlc_playlist_Unlock( p_intf->p_playlist  );

    if ( ret != VLC_SUCCESS )
        messageDialog( qtr( "The playlist could not be exported to %1." ).arg( path ),
                       qtr( "Export Playlist" ), QMessageBox::Ok, QMessageBox::Ok,
                       QMessageBox::Warning );
}

namespace {

/* The formats of askPlaylistFile written from a list of media, as the
 * "playlist export" modules (modules/misc/playlist) write them: these need a
 * vlc_playlist_t, that is a player and its audio output */

char *xmlEncoded( char *text )
{
    if( !text )
        return nullptr;
    char *encoded = vlc_xml_encode( text );
    free( text );
    return encoded;
}

void writeM3U( FILE *file, const char *baseUrl, const QVector<vlc::playlist::Media>& medias,
               int (*printText)( FILE *, const char *, ... ) )
{
    /* relative addresses for the media next to the playlist or below it */
    size_t prefixLength = 0;
    if( baseUrl )
        if( const char *slash = strrchr( baseUrl, '/' ) )
            prefixLength = ( slash + 1 ) - baseUrl;

    fputs( "#EXTM3U\n", file );
    for( const auto& media : medias )
    {
        input_item_t *item = media.raw();
        char *uri = input_item_GetURI( item );
        if( !uri )
            continue;

        char *name = input_item_GetName( item );
        if( name && strcmp( uri, name ) )
        {
            char *artist = input_item_GetArtist( item );
            // (a title or an artist with a line break in it, from a tag or a playlist of the network,
            // would write lines of its own into the file: a space instead)
            for( char *text : { name, artist } )
                for( char *c = text; c && *c; c++ )
                    if( *c == '\r' || *c == '\n' )
                        *c = ' ';
            const vlc_tick_t duration = input_item_GetDuration( item );
            const long long seconds = duration > 0 ? SEC_FROM_VLC_TICK( duration ) : -1;
            if( artist && *artist )
                printText( file, "#EXTINF:%lld,%s - %s\n", seconds, artist, name );
            else
                printText( file, "#EXTINF:%lld,%s\n", seconds, name );
            free( artist );
        }
        free( name );

        vlc_mutex_lock( &item->lock );
        for( int i = 0; i < item->i_options; i++ )
        {
            const char *option = item->ppsz_options[i];
            if( option[0] == ':' )
                option++;
            // (an empty option is not a line; one with a line break in it, which only a playlist from
            // outside can hold, would write lines of its own into the file)
            if( option[0] == '\0' || strpbrk( option, "\r\n" ) )
                continue;
            printText( file, "#EXTVLCOPT:%s\n", option );
        }
        vlc_mutex_unlock( &item->lock );

        const size_t skip = prefixLength > 0 && !strncmp( baseUrl, uri, prefixLength )
                          ? prefixLength : 0;
        fprintf( file, "%s\n", uri + skip );
        free( uri );
    }
}

void writeXSPF( FILE *file, const QVector<vlc::playlist::Media>& medias )
{
    fputs( "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
           "<playlist xmlns=\"http://xspf.org/ns/0/\" "
           "xmlns:vlc=\"http://www.videolan.org/vlc/playlist/ns/0/\" version=\"1\">\n"
           "\t<trackList>\n", file );

    unsigned long long id = 0;
    for( const auto& media : medias )
    {
        input_item_t *item = media.raw();
        fputs( "\t\t<track>\n", file );

        char *uri = xmlEncoded( input_item_GetURI( item ) );
        if( uri && *uri )
            fprintf( file, "\t\t\t<location>%s</location>\n", uri );
        char *title = xmlEncoded( input_item_GetTitle( item ) );
        if( title && ( !uri || strcmp( uri, title ) ) )
            fprintf( file, "\t\t\t<title>%s</title>\n", title );
        free( title );
        free( uri );

        const struct
        {
            char *(*get)( input_item_t * );
            const char *tag;
        } metas[] = {
            { input_item_GetArtist, "creator" },
            { input_item_GetAlbum, "album" },
            { input_item_GetDescription, "annotation" },
            { input_item_GetURL, "info" },
            { input_item_GetArtURL, "image" },
        };
        for( const auto& meta : metas )
        {
            char *value = xmlEncoded( meta.get( item ) );
            if( value && *value )
                fprintf( file, "\t\t\t<%s>%s</%s>\n", meta.tag, value, meta.tag );
            free( value );
        }
        if( char *trackNumber = input_item_GetTrackNum( item ) )
        {
            const int number = atoi( trackNumber );
            free( trackNumber );
            if( number > 0 )
                fprintf( file, "\t\t\t<trackNum>%d</trackNum>\n", number );
        }

        const vlc_tick_t duration = input_item_GetDuration( item );
        if( duration > 0 )
            fprintf( file, "\t\t\t<duration>%lld</duration>\n",
                     static_cast<long long>( MS_FROM_VLC_TICK( duration ) ) );

        /* the id and the options of the media (bookmarks...) */
        fputs( "\t\t\t<extension application=\"http://www.videolan.org/vlc/playlist/0\">\n", file );
        fprintf( file, "\t\t\t\t<vlc:id>%llu</vlc:id>\n", id++ );
        vlc_mutex_lock( &item->lock );
        for( int i = 0; i < item->i_options; i++ )
        {
            const char *option = item->ppsz_options[i];
            char *encoded = vlc_xml_encode( option[0] == ':' ? option + 1 : option );
            if( encoded )
                fprintf( file, "\t\t\t\t<vlc:option>%s</vlc:option>\n", encoded );
            free( encoded );
        }
        vlc_mutex_unlock( &item->lock );
        fputs( "\t\t\t</extension>\n"
               "\t\t</track>\n", file );
    }

    fputs( "\t</trackList>\n"
           "</playlist>\n", file );
}

void writeHTML( FILE *file, const QVector<vlc::playlist::Media>& medias )
{
    fputs( "<?xml version=\"1.0\" encoding=\"utf-8\" ?>\n"
           "<!DOCTYPE html PUBLIC \"-//W3C//DTD XHTML 1.1//EN\" \"http://www.w3.org/TR/xhtml11/DTD/xhtml11.dtd\">\n"
           "<html xmlns=\"http://www.w3.org/1999/xhtml\" xml:lang=\"en\">\n"
           "<head>\n"
           "  <meta http-equiv=\"Content-Type\" content=\"text/html; charset=utf-8\" />\n"
           "  <meta name=\"Generator\" content=\"VLC media player\" />\n"
           "  <meta name=\"Author\" content=\"VLC, http://www.videolan.org/vlc/\" />\n"
           "  <title>VLC generated playlist</title>\n"
           "  <style type=\"text/css\">\n"
           "    body {\n"
           "      background-color: #E4F3FF;\n"
           "      font-family: sans-serif, Helvetica, Arial;\n"
           "      font-size: 13px;\n"
           "    }\n"
           "    h1 {\n"
           "      color: #2D58AE;\n"
           "      font-size: 25px;\n"
           "    }\n"
           "    hr {\n"
           "      color: #555555;\n"
           "    }\n"
           "  </style>\n"
           "</head>\n\n"
           "<body>\n"
           "  <h1>Playlist</h1>\n"
           "  <hr />\n", file );

    // XHTML 1.1 requires at least one list item in an ordered list.
    bool hasEntries = false;
    for( const auto& media : medias )
    {
        input_item_t *item = media.raw();
        char *name = xmlEncoded( input_item_GetName( item ) );
        if( !name )
            continue;
        if( !hasEntries )
        {
            fputs( "  <ol>\n", file );
            hasEntries = true;
        }
        char *artist = xmlEncoded( input_item_GetArtist( item ) );
        const vlc_tick_t duration = input_item_GetDuration( item );
        const long long seconds = duration > 0 ? SEC_FROM_VLC_TICK( duration ) : 0;
        const int minutes = int( seconds / 60 ), rest = int( seconds % 60 );
        if( artist && *artist )
            fprintf( file, "    <li>%s - %s (%02d:%02d)</li>\n", artist, name, minutes, rest );
        else
            fprintf( file, "    <li>%s (%02d:%02d)</li>\n", name, minutes, rest );
        free( artist );
        free( name );
    }

    if( hasEntries )
        fputs( "  </ol>\n", file );
    fputs( "  <hr />\n"
           "</body>\n"
           "</html>", file );
}

/* Returns an error message, empty on success */
QString writePlaylistFile( const QString& path, const QByteArray& module,
                           const QVector<vlc::playlist::Media>& medias )
{
    const QByteArray filename = path.toUtf8();
    FILE *file = vlc_fopen( filename.constData(), "wt" );
    if( !file )
        return QString::fromUtf8( vlc_strerror_c( errno ) );

    if( module == "export-m3u" || module == "export-m3u8" )
    {
        char *baseUrl = vlc_path2uri( filename.constData(), nullptr );
        writeM3U( file, baseUrl, medias, module == "export-m3u" ? utf8_fprintf : fprintf );
        free( baseUrl );
    }
    else if( module == "export-xspf" )
        writeXSPF( file, medias );
    else
        writeHTML( file, medias );

    QString error;
    /* (ferror() sets no errno: the one there may be of anything) */
    if( ferror( file ) )
        error = qtr( "Write error" );
    if( fclose( file ) != 0 && error.isEmpty() )
        error = QString::fromUtf8( vlc_strerror_c( errno ) );
    return error;
}

} // anonymous namespace

/* The media of a library playlist written to a playlist file (Figma "Export
 * Playlist"). The file is written from the media themselves on a worker
 * thread: the export modules would need a playlist, with its player and
 * audio output, created on the UI thread. */
void DialogsProvider::saveMediaToPlaylistFile( const QVector<vlc::playlist::Media>& medias, bool m3uOnly )
{
    const char *module = nullptr;
    const QString file = askPlaylistFile( qtr( "Export playlist as..." ), &module, m3uOnly );
    if ( file.isEmpty() )
        return;

    const QString path = toNativeSeparators( file );
    const QByteArray moduleName( module );
    QPointer<DialogsProvider> provider( this );
    QThreadPool::globalInstance()->start( [provider, path, moduleName, medias]() {
        const QString error = writePlaylistFile( path, moduleName, medias );
        if( error.isEmpty() )
            return;
        QMetaObject::invokeMethod( qApp, [provider, path, error]() {
            if( !provider )
                return;
            msg_Err( provider->p_intf, "Could not export the playlist to %s: %s",
                     qtu( path ), qtu( error ) );
            /* told, else the user relies on a file missing or cut short */
            provider->messageDialog( qtr( "The playlist could not be exported to %1:\n%2" )
                                         .arg( path, error ),
                                     qtr( "Export Playlist" ), QMessageBox::Ok, QMessageBox::Ok,
                                     QMessageBox::Warning );
        }, Qt::QueuedConnection );
    });
}

/****************************************************************************
 * Sout emulation
 ****************************************************************************/

void DialogsProvider::streamingDialog( QWindow *parent,
                                       const QStringList& mrls,
                                       bool b_transcode_only,
                                       QStringList options )
{
    QStringList outputMRLs;

    /* Stream */
    // Does streaming multiple files make sense?  I suppose so, just stream one
    // after the other, but not at the moment.
    if( !b_transcode_only )
    {
        SoutDialog *s = new SoutDialog( parent, p_intf, mrls[0] );
        s->setAttribute( Qt::WA_QuitOnClose, false ); // See #4883
        if( s->exec() == QDialog::Accepted )
        {
            outputMRLs.append(s->getChain());
            delete s;
        }
        else
        {
            delete s; return;
        }
    } else {
    /* Convert */
        ConvertDialog *s = new ConvertDialog( parent, p_intf, mrls );
        s->setAttribute( Qt::WA_QuitOnClose, false ); // See #4883
        if( s->exec() == QDialog::Accepted )
        {
            /* Clear the playlist.  This is because we're going to be populating
               it */
            THEMPL->clear();
            outputMRLs = s->getMrls();
            delete s;
        }
        else
        {
            delete s; return;
        }
    }

    /* Get SoutChain(s) */
    QVector<vlc::playlist::Media> outputMedias;

    for( auto it = outputMRLs.cbegin(); it != outputMRLs.cend(); ++it )
    {
        const QString &mrl = mrls[std::distance(outputMRLs.cbegin(), it)];
        QString title = "Converting " + mrl;
        outputMedias.append(vlc::playlist::Media(mrl, title, options + (*it).split(" :")));
    }

    if( !outputMedias.empty() )
        THEMPL->append(outputMedias, true);
}

void DialogsProvider::streamingDialog(const QList<QUrl> &urls, bool b_transcode_only )
{
    if(urls.isEmpty())
        return;

    QStringList _urls;
    std::transform(urls.begin(),
                   urls.end(),
                   std::back_inserter(_urls),
                   [](const QUrl& url){ return url.toString(); });

    streamingDialog(nullptr, _urls, b_transcode_only);
}

void DialogsProvider::openAndStreamingDialogs()
{
    ensureDialog(m_openDialog);
    m_openDialog->showTab( OpenDialog::OPEN_FILE_TAB, OpenDialog::OPEN_AND_STREAM );
}

void DialogsProvider::openAndTranscodingDialogs()
{
    ensureDialog(m_openDialog);
    m_openDialog->showTab( OpenDialog::OPEN_FILE_TAB, OpenDialog::OPEN_AND_SAVE );
}

void  DialogsProvider::loadMediaFile( const es_format_category_e category, const int filter , const QString &dialogTitle)
{
    vlc_player_t *player = THEMIM->getPlayer();
    SharedInputItem item;
    {
        vlc_player_locker lock{ player };
        item.reset(vlc_player_GetCurrentMedia(player));
    }
    if (!item)
        return;

    char *path = input_item_GetURI( item.get() );
    QUrl url;
    if( path )
    {
        url.setUrl( qfu(path) );
        url = url.adjusted(QUrl::RemoveFilename);
        if (url.scheme() != "file")
            url.clear();
        free(path);
    }

    QStringList qsl = showSimpleOpen( dialogTitle,
                                      filter,
                                      url );

    foreach( const QString &qsUrl, qsl )
    {
        const int ret = THEMIM->AddAssociatedMedia(category, qsUrl, true, true, false, item.get());
        if (ret == VLC_ENOENT)
            break;
        if (ret != VLC_SUCCESS)
            msg_Warn( p_intf, "unable to load media from '%s', category(%d)", qtu( qsUrl ), category );
    }
}

void DialogsProvider::loadSubtitlesFile()
{
    loadMediaFile( SPU_ES, EXT_FILTER_SUBTITLE, qtr( "Open subtitles..." ) );
}

void DialogsProvider::loadAudioFile()
{
    loadMediaFile( AUDIO_ES, EXT_FILTER_AUDIO, qtr( "Open audio..." ) );
}

void DialogsProvider::loadVideoFile()
{
    loadMediaFile( VIDEO_ES, EXT_FILTER_VIDEO, qtr( "Open video..." ) );
}


/****************************************************************************
 * Menus
 ****************************************************************************/

void DialogsProvider::sendKey( int key )
{
     // translate from a vlc keycode into a Qt sequence
     QKeySequence kseq0( VLCKeyToString( key, true ) );

     if( !popupMenu )
     {
         followInterfaceLanguage();
         // make sure at least a non visible popupmenu is available
         popupMenu.reset(VLCMenuBar::PopupMenu( p_intf, false ));
         if( unlikely( !popupMenu ) )
             return;
     }

     // test against key accelerators from the popupmenu
     QList<QAction*> actions = popupMenu->findChildren<QAction*>();
     for( int i = 0; i < actions.size(); i++ )
     {
         QAction* action = actions.at(i);
         QKeySequence kseq = action->shortcut();
         if( kseq == kseq0 )
         {
             action->trigger();
             return;
         }
     }

     // forward key to vlc core when not a key accelerator
     var_SetInteger( vlc_object_instance(p_intf), "key-pressed", key );
}


template<typename T>
void DialogsProvider::ensureDialog(std::unique_ptr<T>& dialog)
{
    if (!dialog) {
        followInterfaceLanguage();
        dialog = std::make_unique<T>(p_intf);
        //install event filter to track visibility
        dialog->installEventFilter(this);
    }
}

template<typename T>
void DialogsProvider::toggleDialogVisible(std::unique_ptr<T>& dialog) {
    ensureDialog(dialog);
    dialog->toggleVisible();
}

void DialogsProvider::followInterfaceLanguage()
{
    if (m_languageConnection || !p_intf->p_mi)
        return;
    m_languageConnection = connect(p_intf->p_mi, &MainCtx::interfaceLanguageChanged,
                                   this, &DialogsProvider::retranslate);
}

void DialogsProvider::retranslate()
{
    // the classic dialogs: released when hidden, else once they are
    // (renewDialog); the open ones keep their texts meanwhile
#define STALE_DIALOG(dialog) \
    if (m_ ## dialog) \
        m_staleDialogs.insert(m_ ## dialog.get());
    RENEWED_DIALOG(STALE_DIALOG)
#undef STALE_DIALOG
    renewStaleDialogs();

    // the log of the messages is kept: their texts are made again in place
    if (m_messagesDialog)
        m_messagesDialog->retranslate();

    // the menus not shown: made again when next asked
    for (std::unique_ptr<QMenu> *menu : { &popupMenu, &videoPopupMenu, &audioPopupMenu, &miscPopupMenu })
        if (*menu && !(*menu)->isVisible())
            menu->release()->deleteLater();
    // (in the popup menu only)
    if (!popupMenu && VLCMenuBar::rendererMenu && !VLCMenuBar::rendererMenu->isVisible())
        VLCMenuBar::freeRendererMenu();
}

template<typename T>
void DialogsProvider::renewDialog(std::unique_ptr<T>& dialog)
{
    if (!dialog || dialog->isVisible() || !m_staleDialogs.remove(dialog.get()))
        return;
    // later: one of its functions may still be running (a dialog it opened)
    dialog.release()->deleteLater();
}

void DialogsProvider::renewStaleDialogs()
{
#define RENEW_DIALOG(dialog) renewDialog(m_ ## dialog);
    RENEWED_DIALOG(RENEW_DIALOG)
#undef RENEW_DIALOG
}

#define DIALOG_VISIBLE_GETTER(dialog) \
    bool DialogsProvider:: dialog ## Visible() const { \
        if (m_redesignDialogs.contains(QStringLiteral(#dialog))) \
            return true; \
        if (!m_ ## dialog) \
            return false; \
        return m_ ## dialog->isVisible(); \
    }

ALL_DIALOG(DIALOG_VISIBLE_GETTER)
