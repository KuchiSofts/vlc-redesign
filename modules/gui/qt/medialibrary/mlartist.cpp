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

#include <atomic>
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
// listed once, at the first artist read from the library with the option on
// (turned on while the program runs: at the first artist shown); with no
// picture chosen an artist costs one test of an empty table, with the option
// off one read of a flag. Another window (New Window is a program of its
// own) may change the pictures: the folder is listed again when the user
// comes back to this one (MLArtist::lookChosenPictures(), on the library's
// thread), never while a list is drawn.
std::atomic<bool> chosenPicturesShown { false };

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
// The largest picture read. A JPEG is decoded at about the size kept, so
// any photo of a camera passes; another format is read whole and scaled as
// 32 bits a pixel, which is 256 MB at this many pixels.
// (250 million: a phone's 200 megapixel photo passes; a JPEG stored in passes
// is held whole while it is read, 6 bytes a pixel)
constexpr qint64 PICTURE_PIXELS_JPEG = 250000000;
constexpr qint64 PICTURE_PIXELS = 64000000;
// medialibrary::UnknownArtistID and VariousArtistID
constexpr qint64 UNKNOWN_ARTIST_ID = 1;
constexpr qint64 VARIOUS_ARTIST_ID = 2;

// A name of any length and any characters as a file name: 32 hexadecimal
// digits of its SHA-1
QString pictureKey(const QString &artistName)
{
    return QString::fromLatin1(QCryptographicHash::hash(artistName.toUtf8(), QCryptographicHash::Sha1)
                               .toHex().left(PICTURE_KEY_LENGTH));
}

// (the mutex is held) The files of the folder, sorted by name: of two files
// of one artist the one written last is kept (its name ends with the time).
// Listed once; `again`: once more (not for the UI thread). True when the
// pictures are not the ones they were.
bool listChosenPictures(ChosenPictures &pictures, const bool again = false)
{
    if (pictures.listed)
    {
        if (!again || pictures.folder.isEmpty())
            return false;
    }
    else
    {
        pictures.listed = true;

        char *dir = config_GetUserDir(VLC_USERDATA_DIR);
        if (!dir)
            return false;
        pictures.folder = QString::fromUtf8(dir) + QStringLiteral("/artist-pictures");
        free(dir);
    }

    QHash<QString, QString> files;
    const QStringList names = QDir(pictures.folder).entryList({ QStringLiteral("*.png") }, QDir::Files, QDir::Name);
    for (const QString &name : names)
    {
        if (name.indexOf(QLatin1Char('-')) == PICTURE_KEY_LENGTH)
            files.insert(name.left(PICTURE_KEY_LENGTH), name);
    }
    if (files == pictures.files)
        return false;
    pictures.files = files;
    return true;
}

} // anonymous namespace

QString MLArtist::pictureName(const qint64 artistId, const QString &artistName)
{
    // (a control character: no artist of the library is named so)
    switch (artistId)
    {
    case UNKNOWN_ARTIST_ID:
        return QChar(1) + QStringLiteral("unknown artist");
    case VARIOUS_ARTIST_ID:
        return QChar(1) + QStringLiteral("various artists");
    default:
        return artistName;
    }
}

QString MLArtist::pictureName() const
{
    return pictureName(getId().id, m_name);
}

void MLArtist::showChosenPictures(const bool shown)
{
    chosenPicturesShown.store(shown, std::memory_order_relaxed);
}

QString MLArtist::chosenPicture(const QString &artistName)
{
    if (!chosenPicturesShown.load(std::memory_order_relaxed) || artistName.isEmpty())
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

bool MLArtist::lookChosenPictures()
{
    if (!chosenPicturesShown.load(std::memory_order_relaxed))
        return false;

    ChosenPictures &pictures = chosenPictures();
    QMutexLocker locker(&pictures.mutex);
    // (not listed yet: no list has shown a picture)
    return pictures.listed && listChosenPictures(pictures, true);
}

bool MLArtist::saveChosenPicture(const QString &artistName, const QString &sourceFile)
{
    if (artistName.isEmpty())
        return false;

    // (a large photo is read at about the size kept, not whole)
    QImageReader reader(sourceFile);
    reader.setAutoTransform(true);
    // Only the formats the chooser offers, told by what the file holds: a
    // file named .png that holds a drawing (SVG) or another format this Qt
    // or the system's reads is not given to its reader.
    const QByteArray format = reader.format();
    if (format != "png" && format != "jpeg" && format != "bmp")
        return false;
    const QSize size = reader.size();
    if (size.isValid() && qint64(size.width()) * size.height()
                              > (format == "jpeg" ? PICTURE_PIXELS_JPEG : PICTURE_PIXELS))
        return false;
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
    // Never a time before the one of a picture kept for this artist (saved
    // while the clock was ahead, or on another computer): the new one would
    // be taken for the older of the two.
    const QString key = pictureKey(artistName);
    QDir dir(folder);
    const QString pattern = key + QStringLiteral("-*.png");
    qint64 stamp = QDateTime::currentMSecsSinceEpoch();
    const QStringList kept = dir.entryList({ pattern }, QDir::Files);
    for (const QString &other : kept)
    {
        bool number = false;
        const qint64 its = QStringView(other).mid(PICTURE_KEY_LENGTH + 1).chopped(4).toLongLong(&number);
        // (15 digits at most: the name's width)
        if (number && its >= stamp && its < 999999999999999)
            stamp = its + 1;
    }
    const QString name = QStringLiteral("%1-%2.png").arg(key).arg(stamp, 15, 10, QLatin1Char('0'));
    QSaveFile file(folder + QLatin1Char('/') + name);
    if (!file.open(QIODevice::WriteOnly) || !image.save(&file, "PNG") || !file.commit())
        return false;

    {
        QMutexLocker locker(&pictures.mutex);
        pictures.files.insert(key, name);
    }

    // The pictures chosen before for this artist: the names before this one
    // (another window saving one for the same artist now keeps its own, the
    // later of the two)
    const QStringList older = dir.entryList({ pattern }, QDir::Files);
    for (const QString &other : older)
    {
        if (other < name)
            dir.remove(other);
    }
    return true;
}

bool MLArtist::removeChosenPicture(const QString &artistName)
{
    if (artistName.isEmpty())
        return true;

    ChosenPictures &pictures = chosenPictures();
    const QString key = pictureKey(artistName);
    QString folder;
    {
        QMutexLocker locker(&pictures.mutex);
        listChosenPictures(pictures);
        folder = pictures.folder;
    }
    if (folder.isEmpty())
        return true;

    // A file that stays (open in another program) would be the artist's
    // picture again at the next start: it stays the picture now too, and
    // Remove Picture with it. (The table after the files: no list reads
    // "none" while one is still there.)
    QDir dir(folder);
    QString left;
    const QStringList names = dir.entryList({ key + QStringLiteral("-*.png") }, QDir::Files, QDir::Name);
    for (const QString &name : names)
    {
        if (!dir.remove(name) && dir.exists(name))
            left = name;
    }
    QMutexLocker locker(&pictures.mutex);
    if (left.isEmpty())
        pictures.files.remove(key);
    else
        pictures.files.insert(key, left);
    return left.isEmpty();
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

    // VLC Redesign (discussion #290): the folder of the chosen pictures is
    // listed here the first time, on the library's thread, before a list
    // shows the artist (the lists read the pictures on the UI thread)
    if( chosenPicturesShown.load( std::memory_order_relaxed ) )
    {
        ChosenPictures &pictures = chosenPictures();
        QMutexLocker locker( &pictures.mutex );
        listChosenPictures( pictures );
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
