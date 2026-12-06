/*****************************************************************************
 * Copyright (C) 2019 VLC authors and VideoLAN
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

#include <cassert>
#include <cstdlib>
#include "mlartist.hpp"

#include <vlc_common.h>
#include <vlc_configuration.h>

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QHash>
#include <QImage>
#include <QImageReader>
#include <QMutex>
#include <QMutexLocker>
#include <QSaveFile>
#include <QUrl>

namespace
{

// The pictures chosen for artists (MLArtist::chosenPicture()): the folder is
// listed once, at the first artist read; with no picture chosen an artist
// costs one test of an empty table.
struct ChosenPictures
{
    QMutex mutex;
    bool listed = false;
    QString folder;
    // the key of an artist's name -> the name of its file in the folder
    QHash<QString, QString> files;
};

ChosenPictures &chosenPictures()
{
    static ChosenPictures pictures;
    return pictures;
}

constexpr int PICTURE_KEY_LENGTH = 32;
constexpr int PICTURE_SIZE = 1024;

// A name of any length and any characters as a file name: 32 hexadecimal
// digits of its SHA-1
QString pictureKey(const QString &artistName)
{
    return QString::fromLatin1(QCryptographicHash::hash(artistName.toUtf8(), QCryptographicHash::Sha1)
                               .toHex().left(PICTURE_KEY_LENGTH));
}

// (the mutex is held) The files of the folder, sorted by name: of two files
// of one artist the one written last is kept (its name ends with the time)
void listChosenPictures(ChosenPictures &pictures)
{
    if (pictures.listed)
        return;
    pictures.listed = true;

    char *dir = config_GetUserDir(VLC_USERDATA_DIR);
    if (!dir)
        return;
    pictures.folder = QString::fromUtf8(dir) + QStringLiteral("/artist-pictures");
    free(dir);

    const QStringList names = QDir(pictures.folder).entryList({ QStringLiteral("*.png") }, QDir::Files, QDir::Name);
    for (const QString &name : names)
    {
        if (name.indexOf(QLatin1Char('-')) == PICTURE_KEY_LENGTH)
            pictures.files.insert(name.left(PICTURE_KEY_LENGTH), name);
    }
}

} // anonymous namespace

QString MLArtist::chosenPicture(const QString &artistName)
{
    if (artistName.isEmpty())
        return {};

    ChosenPictures &pictures = chosenPictures();
    QMutexLocker locker(&pictures.mutex);
    listChosenPictures(pictures);
    if (pictures.files.isEmpty())
        return {};
    const auto file = pictures.files.constFind(pictureKey(artistName));
    if (file == pictures.files.constEnd())
        return {};
    return QUrl::fromLocalFile(pictures.folder + QLatin1Char('/') + file.value()).toString();
}

bool MLArtist::saveChosenPicture(const QString &artistName, const QString &sourceFile)
{
    if (artistName.isEmpty())
        return false;

    // (a large photo is read at about the size kept, not whole)
    QImageReader reader(sourceFile);
    reader.setAutoTransform(true);
    const QSize size = reader.size();
    if (size.isValid() && (size.width() > PICTURE_SIZE || size.height() > PICTURE_SIZE))
        reader.setScaledSize(size.scaled(PICTURE_SIZE, PICTURE_SIZE, Qt::KeepAspectRatio));
    QImage image = reader.read();
    if (image.isNull())
        return false;
    if (image.width() > PICTURE_SIZE || image.height() > PICTURE_SIZE)
        image = image.scaled(PICTURE_SIZE, PICTURE_SIZE, Qt::KeepAspectRatio, Qt::SmoothTransformation);

    ChosenPictures &pictures = chosenPictures();
    QString folder;
    {
        QMutexLocker locker(&pictures.mutex);
        listChosenPictures(pictures);
        folder = pictures.folder;
    }
    if (folder.isEmpty() || !QDir().mkpath(folder))
        return false;

    // The time in the name: a new picture has a new address, so no view
    // draws the one before it from its cache. Written whole or not at all.
    const QString key = pictureKey(artistName);
    const QString name = QStringLiteral("%1-%2.png").arg(key)
                             .arg(QDateTime::currentMSecsSinceEpoch(), 15, 10, QLatin1Char('0'));
    QSaveFile file(folder + QLatin1Char('/') + name);
    if (!file.open(QIODevice::WriteOnly) || !image.save(&file, "PNG") || !file.commit())
        return false;

    {
        QMutexLocker locker(&pictures.mutex);
        pictures.files.insert(key, name);
    }

    // the pictures chosen before for this artist
    QDir dir(folder);
    const QStringList older = dir.entryList({ key + QStringLiteral("-*.png") }, QDir::Files);
    for (const QString &other : older)
    {
        if (other != name)
            dir.remove(other);
    }
    return true;
}

void MLArtist::removeChosenPicture(const QString &artistName)
{
    if (artistName.isEmpty())
        return;

    ChosenPictures &pictures = chosenPictures();
    const QString key = pictureKey(artistName);
    QString folder;
    {
        QMutexLocker locker(&pictures.mutex);
        listChosenPictures(pictures);
        pictures.files.remove(key);
        folder = pictures.folder;
    }
    if (folder.isEmpty())
        return;

    QDir dir(folder);
    const QStringList names = dir.entryList({ key + QStringLiteral("-*.png") }, QDir::Files);
    for (const QString &name : names)
        dir.remove(name);
}

MLArtist::MLArtist(const vlc_ml_artist_t* _data)
    : MLItem    ( MLItemId( _data->i_id, VLC_ML_PARENT_ARTIST ) )
    , m_name    ( QString::fromUtf8( _data->psz_name ) )
    , m_shortBio( QString::fromUtf8( _data->psz_shortbio ) )
    , m_cover   ( QString::fromUtf8( _data->thumbnails[VLC_ML_THUMBNAIL_SMALL].psz_mrl ) )
    , m_nbAlbums( _data->i_nb_album )
    , m_nbTracks( _data->i_nb_tracks )
{
    assert( _data );

    // VLC Redesign (discussion #290): the picture chosen for the artist, in
    // place of the library's
    const QString chosen = chosenPicture( m_name );
    if( !chosen.isEmpty() )
    {
        m_cover = chosen;
        m_coverChosen = true;
    }
}

QString MLArtist::getName() const
{
    return m_name;
}

QString MLArtist::getShortBio() const
{
    return m_shortBio;
}

QString MLArtist::getCover() const
{
    return m_cover;
}

unsigned int MLArtist::getNbAlbums() const
{
    return m_nbAlbums;
}


unsigned int MLArtist::getNbTracks() const
{
    return m_nbTracks;
}
