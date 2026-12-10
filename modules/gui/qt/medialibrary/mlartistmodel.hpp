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

#ifndef MLARTISTMODEL_HPP
#define MLARTISTMODEL_HPP

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "mlbasemodel.hpp"
#include "mlartist.hpp"
#include <QQmlEngine>

class MLArtistModel : public MLBaseModel
{
    Q_OBJECT
    QML_ELEMENT
public:
    enum Roles
    {
        ARTIST_ID = Qt::UserRole + 1,
        ARTIST_NAME,
        ARTIST_SHORT_BIO,
        ARTIST_COVER,
        ARTIST_NB_ALBUMS,
        ARTIST_NB_TRACKS,
        // the cover is a picture the user chose (discussion #290)
        ARTIST_COVER_CHOSEN
    };

public:
    explicit MLArtistModel(QObject *parent = nullptr);
    virtual ~MLArtistModel();

    QHash<int, QByteArray> roleNames() const override;

    // VLC Redesign (discussion #290): "Change Picture" and "Remove Picture"
    // of an artist's menu. The picture is kept by the artist's name beside
    // the library (MLArtist::chosenPicture()); its file is read and written
    // on the media library's thread, then every list of artists shows its
    // artists' pictures again. A file that is no picture: a message says so.
    Q_INVOKABLE void setArtistPicture(const MLItemId &artistId, const QString &artistName, const QUrl &picture);
    Q_INVOKABLE void removeArtistPicture(const MLItemId &artistId, const QString &artistName);

    // "Choose pictures for artists" of the settings, at the start and when
    // it changes (MainCtx): off, every artist has the library's picture
    static void showChosenPictures(bool shown);

signals:
    // an artist's picture was chosen or removed, in any list of artists
    void artistPicturesChanged();

protected:
    QVariant itemRoleData(const MLItem *item, int role) const override;

    std::unique_ptr<MLListCacheLoader> createMLLoader() const override;

private:
    vlc_ml_sorting_criteria_t nameToCriteria(QByteArray name) const override;
    void onVlcMlEvent(const MLEvent &event) override;

    struct Loader : public MLListCacheLoader::MLOp
    {
        using MLListCacheLoader::MLOp::MLOp;
        size_t count(vlc_medialibrary_t* ml, const vlc_ml_query_params_t* queryParam) const override;
        std::vector<std::unique_ptr<MLItem>> load(vlc_medialibrary_t* ml, const vlc_ml_query_params_t* queryParam) const override;
        std::unique_ptr<MLItem> loadItemById(vlc_medialibrary_t* ml, MLItemId itemId) const override;
    };
};

#endif // MLARTISTMODEL_HPP
