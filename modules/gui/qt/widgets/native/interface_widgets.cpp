/*****************************************************************************
 * interface_widgets.cpp : Custom widgets for the main interface
 ****************************************************************************
 * Copyright (C) 2006-2010 the VideoLAN team
 *
 * Authors: Clément Stenac <zorglub@videolan.org>
 *          Jean-Baptiste Kempf <jb@videolan.org>
 *          Rafaël Carré <funman@videolanorg>
 *          Ilkka Ollakka <ileoo@videolan.org>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * ( at your option ) any later version.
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

#include "qt.hpp"
#include "interface_widgets.hpp"
#include "dialogs/dialogs_provider.hpp"
#include "player/player_controller.hpp"  /* Speed control */
#include "maininterface/mainctx.hpp" /* Interface integration */
#include "dialogs/mediainfo/info_panels.hpp"
#include "util/imagehelper.hpp"

#include <QApplication>
#include <QAction>
#include <QIcon>
#include <QPainter>
#include <QUrl>

#include <math.h>
#include <cassert>

#include <vlc_player.h>

CoverArtLabel::CoverArtLabel( QWidget *parent, qt_intf_t *_p_i )
    : QLabel( parent ), p_intf( _p_i )
{
    connect( THEMIM, QOverload<QString>::of(&PlayerController::artChanged),
             this, QOverload<const QString&>::of(&CoverArtLabel::showArtUpdate) );
    // (the card of no cover shows the logo in the theme's color. Only the
    // card: a cover is not read and scaled again at each color dragged in
    // the theme editor)
    if( p_intf->p_mi )
        connect( p_intf->p_mi, &MainCtx::paletteChanged, this, [this]() {
            if( m_card )
                showArtUpdate();
        } );

    setMinimumHeight( 128 );
    setMinimumWidth( 128 );
    setScaledContents( false );
    setAlignment( Qt::AlignCenter );

    QAction *action = new QAction( qtr( "Download cover art" ), this );
    connect( action, &QAction::triggered, this, &CoverArtLabel::askForUpdate );
    addAction( action );

    action = new QAction( qtr( "Add cover art from file" ), this );
    connect( action, &QAction::triggered, this, &CoverArtLabel::setArtFromFile );
    addAction( action );

    setItem( SharedInputItem{ THEMIM->getInput() } );
    if ( !p_item )
        showArtUpdate( );
}

CoverArtLabel::~CoverArtLabel()
{
    QList< QAction* > artActions = actions();
    foreach( QAction *act, artActions )
        removeAction( act );
}

void CoverArtLabel::setItem( const SharedInputItem& _p_item )
{
    if( _p_item == p_item )
    {
        showArtUpdate();
        return;
    }

    p_item = _p_item;

    if( p_item )
        setContextMenuPolicy( Qt::ActionsContextMenu );
    else
        setContextMenuPolicy( Qt::NoContextMenu );

    showArtUpdate( );
}

void CoverArtLabel::mouseDoubleClickEvent( QMouseEvent *event )
{
    if( ! p_item && qobject_cast<MetaPanel *>(this->window()) == NULL )
    {
        THEDP->mediaInfoDialog();
    }
    event->accept();
}

void CoverArtLabel::changeEvent( QEvent *event )
{
    QLabel::changeEvent( event );
    // the placeholder follows the palette of the theme: drawn first in the
    // constructor, before the window gets the redesign's palette
    if( event->type() == QEvent::PaletteChange && m_card )
        showArtUpdate();
}

void CoverArtLabel::showArtUpdate( const QString& url )
{
    QPixmap pix = url.isEmpty() ? QPixmap() : ImageHelper::loadRaster( url );
    m_card = pix.isNull();
    if( !m_card )
    {
        pix = pix.scaled( minimumWidth(), minimumHeight(),
                          Qt::KeepAspectRatioByExpanding,
                          Qt::SmoothTransformation );
    }
    else
    {
        // a card of the design (#222222, light #9c9c9b) with the logo in the
        // color the theme gives it, not VLC's old picture of a cone and a disc
        const bool dark = palette().color( QPalette::Window ).lightness() < 128;
        const QSize size( minimumWidth(), minimumHeight() );
        const qreal ratio = devicePixelRatioF();
        pix = QPixmap( size * ratio );
        pix.setDevicePixelRatio( ratio );
        pix.fill( Qt::transparent );
        QPainter painter( &pix );
        painter.setRenderHint( QPainter::Antialiasing );
        painter.setPen( Qt::NoPen );
        painter.setBrush( dark ? QColor( 0x22, 0x22, 0x22 ) : QColor( 0x9c, 0x9c, 0x9b ) );
        painter.drawRoundedRect( QRectF( QPointF( 0, 0 ), QSizeF( size ) ), 4, 4 );
        const QSize logo = size * 0.4;
        MainCtx::logoIcon( p_intf )
            .paint( &painter, QRect( QPoint( ( size.width() - logo.width() ) / 2,
                                             ( size.height() - logo.height() ) / 2 ), logo ) );
    }
    setPixmap( pix );
}

void CoverArtLabel::showArtUpdate( )
{
    QString url;
    if ( p_item ) url = THEMIM->decodeArtURL( p_item.get() );
    showArtUpdate( url );
}

void CoverArtLabel::askForUpdate()
{
    assert( p_item );

    THEMIM->requestArtUpdate( p_item.get() );
}

void CoverArtLabel::setArtFromFile()
{
    assert( p_item );

    QUrl fileUrl = QFileDialog::getOpenFileUrl( this, qtr( "Choose Cover Art" ),
        p_intf->p_mi->getDialogFilePath(), qtr( "Image Files (*.gif *.jpg *.jpeg *.png)" ) );

    if( fileUrl.isEmpty() )
        return;

    showArtUpdate( fileUrl.toLocalFile() );
    emit artSelected( fileUrl.toString() );
    emit editing();
}

void CoverArtLabel::clear()
{
    showArtUpdate( "" );
}
