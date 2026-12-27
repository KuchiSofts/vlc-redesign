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

// (a tile: "rrggbb-r76")
QSize ImageHelper::logoSizeOnTile(const QSize &whole, const QString &tile)
{
    if (tile.size() != 10)
        return whole;
    // (whole pixels on every side: half a one would blur it)
    const double margin = (100 - tile.mid(8).toInt()) / 200.;
    return whole - 2 * QSize(qRound(whole.width() * margin), qRound(whole.height() * margin));
}

QImage ImageHelper::logoOnTile(const QImage &logo, const QSize &whole, const QString &tile)
{
    if (tile.size() != 10 || logo.isNull())
        return logo;
    QImage image(whole, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor(QLatin1Char('#') + tile.left(6)));
    const double radius = whole.width() * (tile.at(7) == QLatin1Char('c') ? .5 : tile.at(7) == QLatin1Char('r') ? .22 : 0);
    painter.drawRoundedRect(QRectF(QPointF(0, 0), QSizeF(whole)), radius, radius);
    painter.drawImage((whole.width() - logo.width()) / 2, (whole.height() - logo.height()) / 2, logo);
    painter.end();
    return image;
}

QIcon ImageHelper::loadLogoIcon(const QString &look, bool large)
{
    QIcon icon;
    // ("rrggbb" or "rrggbb-rrggbb-r76")
    const QString tile = look.mid(7);
    QFile file(QStringLiteral(":/logo/vlc.svg"));
    if (!file.open(QFile::ReadOnly))
        return icon;
    const QByteArray svg = file.readAll().replace("#D37918", (QLatin1Char('#') + look.left(6)).toLatin1());
    // (512 for the dialogs only: the classic About shows the logo at 256 on a
    // screen scaled to 200 %. Not in the windows' icon: X11 is given every
    // size of it for each window)
    for (const int side : {16, 20, 24, 32, 40, 48, 64, 128, 256, 512})
    {
        if (side == 512 && !large)
            break;
        const auto svgHandler = QScopedPointer<QImageIOHandler>(createSvgImageIOHandler());
        QBuffer buffer;
        buffer.setData(svg);
        if (!svgHandler || !buffer.open(QBuffer::ReadOnly))
            break;
        svgHandler->setDevice(&buffer);
        svgHandler->setOption(QImageIOHandler::ScaledSize, logoSizeOnTile(QSize(side, side), tile));
        QImage image;
        if (!svgHandler->canRead() || !svgHandler->read(&image))
            continue;
        icon.addPixmap(QPixmap::fromImage(logoOnTile(image, QSize(side, side), tile)));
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
