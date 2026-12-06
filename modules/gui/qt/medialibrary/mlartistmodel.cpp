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

#include "mlartistmodel.hpp"

#include "qt.hpp"
#include "medialib.hpp"
#include "dialogs/dialogs_provider.hpp"
#include "widgets/native/redesign_message_box.hpp"

#include <QList>

namespace
{

// Every list of artists alive (the UI thread only): a picture chosen in one
// is shown by all of them
QList<MLArtistModel *> &artistModels()
{
    static QList<MLArtistModel *> models;
    return models;
}

void artistPicturesChangedEverywhere()
{
    // (a copy: a list that reads its artists again may end another)
    const QList<MLArtistModel *> models = artistModels();
    for (MLArtistModel *model : models)
    {
        if (!artistModels().contains(model))
            continue;
        emit model->resetRequested();
        emit model->artistPicturesChanged();
    }
}

} // anonymous namespace

MLArtistModel::MLArtistModel(QObject *parent)
    : MLBaseModel(parent)
{
    artistModels().append(this);
}

MLArtistModel::~MLArtistModel()
{
    artistModels().removeAll(this);
}

void MLArtistModel::setArtistPicture(const QString &artistName, const QUrl &picture)
{
    if (!m_mediaLib || artistName.isEmpty() || !picture.isLocalFile())
        return;

    struct Ctx {
        bool saved = false;
    };
    const QString file = picture.toLocalFile();

    m_mediaLib->runOnMLThread<Ctx>(this,
    //ML thread
    [artistName, file](vlc_medialibrary_t *, Ctx &ctx)
    {
        ctx.saved = MLArtist::saveChosenPicture(artistName, file);
    },
    //UI thread
    [artistName](quint64, Ctx &ctx)
    {
        if (ctx.saved)
        {
            artistPicturesChangedEverywhere();
            return;
        }
        DialogsProvider *const dialogs = DialogsProvider::getInstance();
        if (!dialogs)
            return;
        RedesignMessage message;
        message.title = qtr("Change Picture");
        message.heading = qtr("This picture could not be used");
        message.text = qtr("The file chosen for %1 is not a picture this player reads, or it could not be saved.")
                           .arg(artistName);
        message.acceptText = qtr("OK");
        message.cancelVisible = false;
        dialogs->showRedesignMessage(message, nullptr, nullptr);
    });
}

void MLArtistModel::removeArtistPicture(const QString &artistName)
{
    if (!m_mediaLib || artistName.isEmpty())
        return;

    m_mediaLib->runOnMLThread(this,
    //ML thread
    [artistName](vlc_medialibrary_t *)
    {
        MLArtist::removeChosenPicture(artistName);
    },
    //UI thread
    []()
    {
        artistPicturesChangedEverywhere();
    });
}

QVariant MLArtistModel::itemRoleData(const MLItem *item, const int role) const
{
    const MLArtist* ml_artist = static_cast<const MLArtist *>(item);
    assert( ml_artist );

    switch (role)
    {
    case ARTIST_ID :
        return QVariant::fromValue( ml_artist->getId() );
    case ARTIST_NAME :
        return QVariant::fromValue( ml_artist->getName() );
    case ARTIST_SHORT_BIO :
        return QVariant::fromValue( ml_artist->getShortBio() );
    case ARTIST_COVER :
        return QVariant::fromValue( ml_artist->getCover() );
    case ARTIST_NB_ALBUMS :
        return QVariant::fromValue( ml_artist->getNbAlbums() );
    case ARTIST_NB_TRACKS :
        return QVariant::fromValue( ml_artist->getNbTracks() );
    case ARTIST_COVER_CHOSEN :
        return QVariant::fromValue( ml_artist->hasChosenCover() );
    default :
        return QVariant();
    }
}

QHash<int, QByteArray> MLArtistModel::roleNames() const
{
    return {
        { ARTIST_ID, QByteArrayLiteral("id") },
        { ARTIST_NAME, QByteArrayLiteral("name") },
        { ARTIST_SHORT_BIO, QByteArrayLiteral("short_bio") },
        { ARTIST_COVER, QByteArrayLiteral("cover") },
        { ARTIST_NB_ALBUMS, QByteArrayLiteral("nb_albums") },
        { ARTIST_NB_TRACKS, QByteArrayLiteral("nb_tracks") },
        { ARTIST_COVER_CHOSEN, QByteArrayLiteral("cover_chosen") }
    };
}

vlc_ml_sorting_criteria_t MLArtistModel::nameToCriteria(QByteArray name) const
{
    return QHash<QByteArray, vlc_ml_sorting_criteria_t> {
        {QByteArrayLiteral("name"), VLC_ML_SORTING_ALPHA},
        {QByteArrayLiteral("nb_tracks"), VLC_ML_SORTING_TRACKNUMBER},
    }.value(name, VLC_ML_SORTING_DEFAULT);
}

void MLArtistModel::onVlcMlEvent(const MLEvent &event)
{
    switch (event.i_type)
    {
        case VLC_ML_EVENT_ARTIST_ADDED:
            emit resetRequested();
            return;
        case VLC_ML_EVENT_ARTIST_UPDATED:
        {
            MLItemId itemId(event.modification.i_entity_id, VLC_ML_PARENT_UNKNOWN);
            updateItemInCache(itemId);
            return;
        }
        case VLC_ML_EVENT_ARTIST_DELETED:
        {
            MLItemId itemId(event.deletion.i_entity_id, VLC_ML_PARENT_UNKNOWN);
            deleteItemInCache(itemId);
            return;
        }
        case VLC_ML_EVENT_GENRE_DELETED:
            if ( m_parent.id != 0 && m_parent.type == VLC_ML_PARENT_GENRE &&
                 m_parent.id == event.deletion.i_entity_id )
                emit resetRequested();
            return;
    }

    MLBaseModel::onVlcMlEvent(event);
}

std::unique_ptr<MLListCacheLoader>
MLArtistModel::createMLLoader() const
{
    return std::make_unique<MLListCacheLoader>(m_mediaLib, std::make_shared<MLArtistModel::Loader>(*this));
}

size_t MLArtistModel::Loader::count(vlc_medialibrary_t* ml, const vlc_ml_query_params_t* queryParams) const
{
    if ( m_parent.id <= 0 )
        return vlc_ml_count_artists(ml, queryParams, false);
    return vlc_ml_count_artists_of(ml, queryParams, m_parent.type, m_parent.id );
}

std::vector<std::unique_ptr<MLItem>>
MLArtistModel::Loader::load(vlc_medialibrary_t* ml, const vlc_ml_query_params_t* queryParams) const
{
    ml_unique_ptr<vlc_ml_artist_list_t> artist_list;
    if ( m_parent.id <= 0 )
        artist_list.reset( vlc_ml_list_artists(ml, queryParams, false) );
    else
        artist_list.reset( vlc_ml_list_artist_of(ml, queryParams, m_parent.type, m_parent.id) );
    if ( artist_list == nullptr )
        return {};
    std::vector<std::unique_ptr<MLItem>> res;
    for( const vlc_ml_artist_t& artist: ml_range_iterate<vlc_ml_artist_t>( artist_list ) )
        res.emplace_back( std::make_unique<MLArtist>( &artist ) );
    return res;
}

std::unique_ptr<MLItem>
MLArtistModel::Loader::loadItemById(vlc_medialibrary_t* ml, MLItemId itemId) const
{
    assert(itemId.type == VLC_ML_PARENT_ARTIST);
    ml_unique_ptr<vlc_ml_artist_t> artist(vlc_ml_get_artist(ml, itemId.id));
    if (!artist)
        return nullptr;
    return std::make_unique<MLArtist>(artist.get());
}

