/*****************************************************************************
 * Copyright (C) 2024 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * ( at your option ) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/

#include "systray.hpp"

#include <QImageReader>
#include <QSettings>

#include "maininterface/mainctx.hpp"
#include "menus/menus.hpp"
#include "playlist/playlist_controller.hpp"
#include "player/player_controller.hpp"
#include "dialogs/dialogs_provider.hpp"
#include "widgets/native/qvlcframe.hpp"

#include "menus/redesign_menu_style.hpp"
#include "util/redesign_version.hpp"
#include "util/imagehelper.hpp"
using namespace vlc::playlist;

VLCSystray::VLCSystray(MainCtx* ctx, QObject* parent)
    : QSystemTrayIcon(parent)
    , m_ctx(ctx)
    , m_intf(ctx->getIntf())
{
    assert(ctx);
    assert(m_intf);

    QIcon iconVLC;
    if( m_ctx->useXmasCone() )
        iconVLC = QIcon::fromTheme( "vlc-xmas", QIcon( ":/logo/vlc128-xmas.png" ) );
    else
        iconVLC = QApplication::windowIcon();

    setIcon(iconVLC);
    /* the name of what plays: the icon may come while a media plays ("Show
     * a system tray icon" of the settings) */
    const QString name = m_intf->p_mainPlayerController->getName();
    setToolTip( name.isEmpty() ? QStringLiteral( VLC_REDESIGN_NAME ) : name );

    m_menu = std::make_unique<VLCMenu>( QStringLiteral( VLC_REDESIGN_NAME ), m_intf );
    m_menu->setIcon( iconVLC );
    setContextMenu(m_menu.get());
    update();
    show();

    connect( this, &QSystemTrayIcon::activated,
            this, &VLCSystray::handleClick );

    /* Connects on nameChanged() */
    connect( m_intf->p_mainPlayerController, &PlayerController::nameChanged,
            this, &VLCSystray::updateTooltipName );
    /* Connect PLAY_STATUS on the systray */
    connect( m_intf->p_mainPlayerController, &PlayerController::playingStateChanged,
            this, &VLCSystray::update );
    /* The tooltip and the menu in another language of the interface */
    connect( m_ctx, &MainCtx::interfaceLanguageChanged,
            this, &VLCSystray::retranslate );
    /* The logo in another color */
    connect( m_ctx, &MainCtx::logoIconChanged, this, [this]() {
        if( m_ctx->useXmasCone() )
            return;
        setIcon( QApplication::windowIcon() );
        m_menu->setIcon( QApplication::windowIcon() );
        update();
    } );
}

VLCSystray::~VLCSystray()
{}

void VLCSystray::retranslate()
{
    m_menu->setTitle( QStringLiteral( VLC_REDESIGN_NAME ) );
    /* the name of the media playing stays (no notification again) */
    if( m_intf->p_mainPlayerController->getName().isEmpty() )
        setToolTip( QStringLiteral( VLC_REDESIGN_NAME ) );
    /* the menu is made again */
    update();
}

/**
 * Updates the VLCSystray Icon's menu and toggle the main interface
 */
void VLCSystray::toggleUpdateMenu()
{
    m_ctx->toggleWindowVisibility(true);
    update();
}

/* First Item of the systray menu */
void VLCSystray::showUpdateMenu()
{
    m_ctx->setInterfaceVisibible(true, true);
    update();
}

/* First Item of the systray menu */
void VLCSystray::hideUpdateMenu()
{
    m_ctx->setInterfaceVisibible(false);
    update();
}

/* Click on systray Icon */
void VLCSystray::handleClick(
    QSystemTrayIcon::ActivationReason reason )
{
    switch( reason )
    {
    case QSystemTrayIcon::Trigger:
    case QSystemTrayIcon::DoubleClick:
    {
#ifndef Q_OS_MACOS // (there a click opens the menu)
        /* A double click comes as Trigger then DoubleClick, or as two
         * Triggers (StatusNotifierItem): it ends with the window shown */
        const bool again = m_lastClick.isValid()
                           && !m_lastClick.hasExpired( QApplication::doubleClickInterval() );
        m_lastClick.start();
        if( again || reason == QSystemTrayIcon::DoubleClick )
            showUpdateMenu();
        else
            toggleUpdateMenu();
#endif
        break;
    }
    case QSystemTrayIcon::MiddleClick:
        if (PlaylistController* const playlistController = m_intf->p_mainPlaylistController)
            playlistController->togglePlayPause();
        break;
    default:
        break;
    }
}

/**
 * Updates the name of the systray Icon tooltip.
 * Doesn't check if the systray exists, check before you call it.
 **/
void VLCSystray::updateTooltipName( const QString& name )
{
    if( name.isEmpty() )
    {
        setToolTip( QStringLiteral( VLC_REDESIGN_NAME ) );
    }
    else
    {
        setToolTip( name );
        const auto windowVisiblity = m_ctx->interfaceVisibility();
        /* "Show a popup when the track changes" of the settings, as it is */
        const int notification = var_InheritInteger( m_intf, "qt-notification" );
        if( ( notification == NOTIFICATION_ALWAYS ) ||
            ( notification == NOTIFICATION_MINIMIZED && (windowVisiblity == QWindow::Hidden || windowVisiblity == QWindow::Minimized)))
        {
            const auto showMessageTemplate = [this, &name](const auto &icon) {
                /* "Popup duration" of the settings */
                const int duration = m_intf->mainSettings->value(
                            "redesign/notification-duration", 3000 ).toInt();
                showMessage( QStringLiteral( VLC_REDESIGN_NAME ), name, icon, duration );
            };

            assert(m_intf);
            assert(m_intf->p_mainPlayerController);
            const QUrl& art = m_intf->p_mainPlayerController->getArtwork();
            if (art.isValid())
            {
                // If there is artwork, use it but only when it is (almost) square:
                const QString& fileName = art.toLocalFile();
                const QImageReader imageReader(fileName);
                if (Q_LIKELY(ImageHelper::isRaster(imageReader)))
                {
                    const QSize& size = imageReader.size(); // this does not read the whole image
                    if (Q_LIKELY(!size.isEmpty()))
                    {
                        const double ratio = static_cast<double>(size.width()) / size.height();
                        if (Q_LIKELY(std::abs(ratio - 1.0) < 0.2))
                        {
                            showMessageTemplate(QIcon(fileName));
                            return;
                        }
                    }
                }
            }

            showMessageTemplate( QSystemTrayIcon::NoIcon );
        }
    }
    update();
}

void VLCSystray::update()
{
    // explictly delete submenus, see QTBUG-11070
    for (QAction *action : m_menu->actions()) {
        if (action->menu()) {
            delete action->menu();
        }
    }
    m_menu->clear();

#ifdef Q_OS_MAC
    /* Show VLC once hidden (started with only this icon, closed to it), as
     * on Windows; hiding it is the system's (the application menu, ⌘H) */
    if( m_ctx->interfaceVisibility() == QWindow::Hidden )
    {
        m_menu->addAction( qtr( "Sho&w %1" ).arg( QStringLiteral( VLC_REDESIGN_NAME ) ),
                           this, &VLCSystray::showUpdateMenu );
        m_menu->addSeparator();
    }
#else
    /* Hide / Show VLC and cone */
    QAction* const visibilityAction = m_menu->addAction(
        QApplication::windowIcon(), QString(), this, [this]() {
            if( m_ctx->interfaceVisibility() == QWindow::Hidden )
                showUpdateMenu();
            else
                hideUpdateMenu();
        } );
    const auto refreshVisibilityAction = [this, visibilityAction]() {
        const QString text = m_ctx->interfaceVisibility() == QWindow::Hidden
            ? qtr( "Sho&w %1" ) : qtr( "&Hide %1 in taskbar" );
        visibilityAction->setText( text.arg( QStringLiteral( VLC_REDESIGN_NAME ) ) );
    };
    refreshVisibilityAction();
    connect( m_menu.get(), &QMenu::aboutToShow, visibilityAction, refreshVisibilityAction );
    m_menu->addSeparator();
#endif

    VLCMenuBar::PopupMenuPlaylistEntries( m_menu.get(), m_intf );
    VLCMenuBar::PopupMenuControlEntries( m_menu.get(), false );

    VLCMenuBar::VolumeEntries( m_menu.get() );
    m_menu->addSeparator();
    m_menu->addAction(
        RedesignMenuStyle::menuIcon( ":/menu/file.svg" ), qtr( "&Open Media" ),
        THEDP, &DialogsProvider::openFileDialog);

    m_menu->addAction(
        RedesignMenuStyle::menuIcon( ":/menu/exit.svg" ), qtr( "&Quit" ),
        THEDP, &DialogsProvider::quit);

    /* Set the menu */
    setContextMenu( m_menu.get() );
}
