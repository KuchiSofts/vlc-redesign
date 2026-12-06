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

#ifndef MLARTIST_HPP
#define MLARTIST_HPP

#include <QString>

#include "mlhelper.hpp"
#include "mlqmltypes.hpp"

class MLArtist : public MLItem
{
public:
    MLArtist(const vlc_ml_artist_t *_data);

    QString getName() const;
    QString getShortBio() const;
    QString getCover() const;
    // the cover is a picture the user chose (chosenPicture())
    bool hasChosenCover() const { return m_coverChosen; }
    unsigned int getNbAlbums() const;
    unsigned int getNbTracks() const;

    // VLC Redesign (discussion #290): the picture the user chose for an
    // artist, "Change picture" of the artist's menu. The library keeps one
    // picture per artist, taken from an album, and gives no way back to it
    // once another is set; so the chosen ones are kept beside the library,
    // by the artist's name (they stay when the library is built again):
    // <user data>/artist-pictures/<key of the name>-<time written>.png.
    // Any thread. The last two read and write files: not for the UI thread.

    // The address of the picture chosen for the artist (file:///), or empty
    static QString chosenPicture(const QString &artistName);
    // The picture file kept for the artist, at most 1024 pixels wide and
    // high. False when the file is no picture, or cannot be written.
    static bool saveChosenPicture(const QString &artistName, const QString &sourceFile);
    // The artist's picture is the library's again
    static void removeChosenPicture(const QString &artistName);

private:
    QString m_name;
    QString m_shortBio;
    QString m_cover;
    bool m_coverChosen = false;
    unsigned int m_nbAlbums;
    unsigned int m_nbTracks;
};

#endif
