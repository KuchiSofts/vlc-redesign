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

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include "qt.hpp"
#include <QApplication>
#include <QPainter>
#include <QScreen>
#include <QBuffer>
#include <QImageIOHandler>
#include <QImageReader>
#include <QPluginLoader>
#include <QFile>
#include <QThread>
#include "imagehelper.hpp"
#include "redesign_palette.hpp"


QPixmap ImageHelper::loadSvgToPixmap( const QString &path, qint32 i_width, qint32 i_height )
{
    qreal ratio = QApplication::primaryScreen()->devicePixelRatio();

    const auto svgHandler = QScopedPointer<QImageIOHandler>(createSvgImageIOHandler());

    QImage image;
    const auto size = QSize( i_width, i_height ) * ratio;

    if (svgHandler)
    {
        QFile file(path);

        if (file.open(QFile::ReadOnly))
        {
            svgHandler->setDevice(&file);
            svgHandler->setOption(QImageIOHandler::ScaledSize, size);

            if (svgHandler->canRead())
                svgHandler->read(&image);
            else
                qWarning() << "ImageHelper: svg image handler can not read file " << path << ".";
        }
        else
        {
            qWarning() << "ImageHelper: can not open file " << path << ".";
        }
    }

    if (Q_UNLIKELY(image.isNull()))
    {
        image = QImage(size, QImage::Format_RGB32);
        image.fill(QColor("purple"));
    }

    image.setDevicePixelRatio(ratio);
    return QPixmap::fromImage(image);
}

QImage ImageHelper::loadSvgToImage(const QString &path, const QSize &size)
{
    QImage image;
    const auto svgHandler = QScopedPointer<QImageIOHandler>(createSvgImageIOHandler());
    QFile file(path);
    if (!svgHandler || !file.open(QFile::ReadOnly))
        return image;
    svgHandler->setDevice(&file);
    svgHandler->setOption(QImageIOHandler::ScaledSize, size);
    if (svgHandler->canRead())
        svgHandler->read(&image);
    return image;
}

// (a tile: RedesignPalette::iconTile. extras/juxtopposed/updater/logo-icons.c
// draws the same for Windows' own icons: the two change together)
QSize ImageHelper::logoSizeOnTile(const QSize &whole, const QString &tile)
{
    RedesignPalette::TileLook look;
    if (!RedesignPalette::readTile(tile, look))
        return whole;
    // (whole pixels on every side: half a one would blur it)
    const double margin = (100 - RedesignPalette::logoPercent(look)) / 200.;
    return whole - 2 * QSize(qRound(whole.width() * margin), qRound(whole.height() * margin));
}

QImage ImageHelper::logoOnTile(const QImage &logo, const QSize &whole, const QString &tile)
{
    RedesignPalette::TileLook look;
    if (logo.isNull() || !RedesignPalette::readTile(tile, look))
        return logo;
    return RedesignPalette::tileImage(logo, whole, look);
}

// the logo's own drawing, in the design's orange
static QByteArray logoDrawing()
{
    QFile file(QStringLiteral(":/logo/vlc.svg"));
    return file.open(QFile::ReadOnly) ? file.readAll() : QByteArray();
}

// (the drawing already in the look's color)
static QImage logoImageOf(const QByteArray &svg, const QString &look, int side)
{
    // ("rrggbb", or "rrggbb-" and what is behind the logo)
    const QString tile = look.mid(7);
    const auto svgHandler = QScopedPointer<QImageIOHandler>(ImageHelper::createSvgImageIOHandler());
    QBuffer buffer;
    buffer.setData(svg);
    QImage image;
    if (!svgHandler || !buffer.open(QBuffer::ReadOnly))
        return image;
    svgHandler->setDevice(&buffer);
    svgHandler->setOption(QImageIOHandler::ScaledSize, ImageHelper::logoSizeOnTile(QSize(side, side), tile));
    if (!svgHandler->canRead() || !svgHandler->read(&image))
        return QImage();
    return ImageHelper::logoOnTile(image, QSize(side, side), tile);
}

QImage ImageHelper::logoImage(const QString &look, int side)
{
    return logoImageOf(logoDrawing().replace("#D37918", (QLatin1Char('#') + look.left(6)).toLatin1()), look, side);
}

QByteArray ImageHelper::logoSvg(const QString &look)
{
    return RedesignPalette::tileSvg(logoDrawing(), look);
}

QIcon ImageHelper::loadLogoIcon(const QString &look, bool large)
{
    QIcon icon;
    const QByteArray svg = logoDrawing().replace("#D37918", (QLatin1Char('#') + look.left(6)).toLatin1());
    if (svg.isEmpty())
        return icon;
    // (512 for the dialogs only: the classic About shows the logo at 256 on a
    // screen scaled to 200 %. Not in the windows' icon: X11 is given every
    // size of it for each window)
    for (const int side : {16, 20, 24, 32, 40, 48, 64, 128, 256, 512})
    {
        if (side == 512 && !large)
            break;
        const QImage image = logoImageOf(svg, look, side);
        if (!image.isNull())
            icon.addPixmap(QPixmap::fromImage(image));
    }
    return icon;
}

bool ImageHelper::isRaster(const QImageReader &reader)
{
    static const QList<QByteArray> formats = { "png", "jpg", "jpeg", "webp", "gif", "bmp", "ico",
                                               "avif", "heic", "heif", "tif", "tiff" };
    return reader.fileName().startsWith(QLatin1String(":/")) || formats.contains(reader.format().toLower());
}

QPixmap ImageHelper::loadRaster(const QString &path)
{
    QImageReader reader(path);
    return isRaster(reader) ? QPixmap::fromImageReader(&reader) : QPixmap();
}

QPixmap ImageHelper::loadRaster(const QByteArray &data)
{
    QBuffer buffer;
    buffer.setData(data);
    buffer.open(QBuffer::ReadOnly);
    QImageReader reader(&buffer);
    return isRaster(reader) ? QPixmap::fromImageReader(&reader) : QPixmap();
}

QImageIOHandler *ImageHelper::createSvgImageIOHandler()
{
    static const auto plugin = []() {
        QPointer<QImageIOPlugin> plugin;

        const auto retrieve = [&plugin]() {
#ifdef QT_STATIC
            const auto& staticPlugins = QPluginLoader::staticInstances();
            const auto it = std::find_if(staticPlugins.begin(), staticPlugins.end(), [](QObject *obj) -> bool {
                return obj->inherits("QSvgPlugin");
            });

            if (it != staticPlugins.end())
                plugin = qobject_cast<QImageIOPlugin*>(*it);
#else
            QPluginLoader loader(QStringLiteral("imageformats/qsvg")); // Official Qt plugin
            // No need to check the metadata (or inherits `QSvgPlugin`), a plugin named "qsvg" should already support svg.
            plugin = qobject_cast<QImageIOPlugin*>(loader.instance());
#endif
        };

        assert(qApp); // do not call before QApplication is constructed.
        if (QThread::currentThread() == qApp->thread())
            retrieve();
        else
            QMetaObject::invokeMethod(qApp, retrieve, Qt::BlockingQueuedConnection);

        return plugin;
    }();

    if (!plugin)
    {
        qWarning() << "ImageHelper: svg image plugin is not found.";
        return nullptr;
    }

    return plugin->create(nullptr);
}
