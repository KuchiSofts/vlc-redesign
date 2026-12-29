/*****************************************************************************
 * input_slider.cpp : VolumeSlider and SeekSlider
 ****************************************************************************
 * Copyright (C) 2006-2017 the VideoLAN team
 *
 * Authors: Pierre Lamot <pierre@videolabs.io>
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

#ifndef IMAGEHELPER_HPP
#define IMAGEHELPER_HPP

#include <QString>
#include <QColor>
#include <QIcon>
#include <QPixmap>

class ImageHelper
{
public:
    /* render a Svg to a pixmap with current device pixel ratio */
    static QPixmap loadSvgToPixmap(const QString& path, qint32 i_width, qint32 i_height);

    /* render a Svg to an image of this size in pixels (any thread), a null
     * image when it cannot */
    static QImage loadSvgToImage(const QString& path, const QSize& size);

    /* the app's icon in this look (RedesignPalette::iconLook), at the sizes
     * the system asks for */
    static QIcon loadLogoIcon(const QString& look, bool large = false);
    // one size of that icon, and the icon as a vector (the icon folders of a
    // Linux desktop: MainCtx::updateLogoIcon)
    static QImage logoImage(const QString& look, int side);
    static QByteArray logoSvg(const QString& look);

    /* what is behind the logo in the app's icon (RedesignPalette::iconTile),
     * drawn as extras/juxtopposed/updater/logo-icons.c does: the size of the
     * logo on it, and the logo drawn at that size on it (any thread) */
    static QSize logoSizeOnTile(const QSize& whole, const QString& tile);
    static QImage logoOnTile(const QImage& logo, const QSize& whole, const QString& tile);

    static class QImageIOHandler* createSvgImageIOHandler();

    /* whether the picture is made of pixels, told by what it holds and not by
     * its name: the only ones read when they come from outside (a cover, a
     * logo, an add-on's icon). A resource of the app (":/") always is fine */
    static bool isRaster(const class QImageReader& reader);
    /* such a picture, a null one when it is another kind */
    static QPixmap loadRaster(const QString& path);
    static QPixmap loadRaster(const QByteArray& data);
};

#endif // IMAGEHELPER_HPP
