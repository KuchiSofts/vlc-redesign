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

#include "mlvideomodel.hpp"

#include <algorithm>
#include <iterator>

#include "mlhelper.hpp"

MLVideoModel::MLVideoModel(QObject* parent)
    : MLMediaModel(parent)
{
}

// Interface

void MLVideoModel::setItemPlayed(const QVariantList & ids, bool played)
{
    assert(m_mediaLib);

    const QSet<MLItemId> mediaIds = toMediaIds(ids);

    // ML thread
    m_mediaLib->runOnMLThread(this, [mediaIds, played] (vlc_medialibrary_t * ml)
    {
        for (const MLItemId & id : mediaIds)
            vlc_ml_media_set_played(ml, id.id, played);
    });

    updateLoadedItems(mediaIds, VIDEO_IS_NEW, [played](MLItem * item)
    {
        static_cast<MLVideo *>(item)->setIsNew(played == false);
    });
}

QVariant MLVideoModel::itemRoleData(const MLItem *item, int role) const
{
    const auto video = static_cast<const MLVideo *>(item);
    if ( video == nullptr )
        return {};

    switch (role)
    {
    case VIDEO_THUMBNAIL: // TODO: remove (a similar role already MEDIA_SMALL_COVER)
        return MLMediaModel::itemRoleData(item, MLMediaModel::MEDIA_SMALL_COVER);
    case VIDEO_IS_NEW:
        return QVariant::fromValue(video->isNew());
    case VIDEO_RESOLUTION:
        return QVariant::fromValue(video->getResolutionName());
    case VIDEO_CHANNEL:
        return QVariant::fromValue(video->getChannel());
    case VIDEO_DISPLAY_MRL:
        return QVariant::fromValue(video->getDisplayMRL());
    case VIDEO_FILE_SIZE:
        return QVariant::fromValue<qint64>(video->getFileSize());
    case VIDEO_VIDEO_TRACK:
        return getVariantList(video->getVideoDesc());
    case VIDEO_AUDIO_TRACK:
        return getVariantList(video->getAudioDesc());
    case VIDEO_SUBTITLE_TRACK:
        return getVariantList(video->getSubtitleDesc());
    default:
        return MLMediaModel::itemRoleData(item, role);
    }

    return {};
}

QHash<int, QByteArray> MLVideoModel::roleNames() const
{
    QHash<int, QByteArray> hash = MLMediaModel::roleNames();

    hash.insert({
        {VIDEO_THUMBNAIL, QByteArrayLiteral("thumbnail")}, // TODO: remove (a similar roleName already "small_cover")
        {VIDEO_IS_NEW, QByteArrayLiteral("isNew")},
        {VIDEO_RESOLUTION, QByteArrayLiteral("resolution_name")},
        {VIDEO_CHANNEL, QByteArrayLiteral("channel")},
        {VIDEO_DISPLAY_MRL, QByteArrayLiteral("display_mrl")},
        {VIDEO_FILE_SIZE, QByteArrayLiteral("fileSize")},
        {VIDEO_VIDEO_TRACK, QByteArrayLiteral("videoDesc")},
        {VIDEO_AUDIO_TRACK, QByteArrayLiteral("audioDesc")},
        {VIDEO_SUBTITLE_TRACK, QByteArrayLiteral("subtitleDesc")},
    });

    return hash;
}

vlc_ml_sorting_criteria_t MLVideoModel::nameToCriteria(QByteArray name) const
{
    return QHash<QByteArray, vlc_ml_sorting_criteria_t> {
        {QByteArrayLiteral("title"), VLC_ML_SORTING_ALPHA},
        {QByteArrayLiteral("duration"), VLC_ML_SORTING_DURATION},
        {QByteArrayLiteral("playcount"), VLC_ML_SORTING_PLAYCOUNT},
        {QByteArrayLiteral("insertion"), VLC_ML_SORTING_INSERTIONDATE},
        {QByteArrayLiteral("modified"), VLC_ML_SORTING_LASTMODIFICATIONDATE},
        {QByteArrayLiteral("file_size"), VLC_ML_SORTING_FILESIZE},
        // no "date": the lists of the media played use it for their default order, the last played
    }.value(name, VLC_ML_SORTING_DEFAULT);
}

// Protected MLBaseModel reimplementation

void MLVideoModel::onVlcMlEvent(const MLEvent &event)
{
    switch (event.i_type)
    {
        case VLC_ML_EVENT_MEDIA_ADDED:
        {
            if (event.creation.media.i_type == VLC_ML_MEDIA_TYPE_VIDEO)
            {
                emit resetRequested();

                return;
            }

            break;
        }
        case VLC_ML_EVENT_MEDIA_UPDATED:
        {
            MLItemId itemId(event.modification.i_entity_id, VLC_ML_PARENT_UNKNOWN);
            updateItemInCache(itemId);

            return;
        }
        case VLC_ML_EVENT_MEDIA_DELETED:
        {
            MLItemId itemId(event.deletion.i_entity_id, VLC_ML_PARENT_UNKNOWN);
            deleteItemInCache(itemId);

            return;
        }
        default:
            break;
    }

    MLBaseModel::onVlcMlEvent(event);
}

void MLVideoModel::thumbnailUpdated(const QModelIndex& idx, MLItem* mlitem, const QString& mrl, vlc_ml_thumbnail_status_t status)
{
    auto videoItem = static_cast<MLVideo*>(mlitem);
    videoItem->setSmallCover(status, mrl);
    emit dataChanged(idx, idx, {VIDEO_THUMBNAIL});
}

void MLVideoModel::generateThumbnail(uint64_t id) const
{
    m_mediaLib->runOnMLThread(this,
    //ML thread
    [id](vlc_medialibrary_t* ml){
        vlc_ml_media_generate_thumbnail(ml, id, VLC_ML_THUMBNAIL_SMALL, 512, 320, .15 );
    });
}

std::unique_ptr<MLListCacheLoader>
MLVideoModel::createMLLoader() const
{
    return std::make_unique<MLListCacheLoader>(m_mediaLib, std::make_shared<MLVideoModel::Loader>(*this));
}

size_t MLVideoModel::Loader::count(vlc_medialibrary_t* ml, const vlc_ml_query_params_t* queryParams) const /* override */
{
    int64_t id = m_parent.id;

    if (id <= 0)
        return vlc_ml_count_video_media(ml, queryParams);
    else
        return vlc_ml_count_video_of(ml, queryParams, m_parent.type, id);
}

std::vector<std::unique_ptr<MLItem>>
MLVideoModel::Loader::load(vlc_medialibrary_t* ml, const vlc_ml_query_params_t* queryParams) const /* override */
{
    ml_unique_ptr<vlc_ml_media_list_t> list;

    int64_t id = m_parent.id;

    // The videos of a group (the episodes of a show) by title: in their
    // natural order, "Episode 2" before "Episode 10" (#108). All of them read
    // and sorted here, the page asked for cut out of them (a group is small)
    const bool natural = id > 0 && m_parent.type == VLC_ML_PARENT_GROUP
                         && (queryParams->i_sort == VLC_ML_SORTING_ALPHA
                             || queryParams->i_sort == VLC_ML_SORTING_DEFAULT);
    vlc_ml_query_params_t all = *queryParams;
    if (natural)
    {
        all.i_offset = 0;
        all.i_nbResults = 0;
    }

    if (id <= 0)
        list.reset(vlc_ml_list_video_media(ml, queryParams));
    else
        list.reset(vlc_ml_list_video_of(ml, natural ? &all : queryParams, m_parent.type, id));

    if (list == nullptr)
        return {};

    std::vector<std::unique_ptr<MLItem>> result;

    for (const vlc_ml_media_t & media : ml_range_iterate<vlc_ml_media_t>(list))
    {
        result.emplace_back(std::make_unique<MLVideo>( &media));
    }

    if (natural)
    {
        const bool desc = queryParams->b_desc;
        std::stable_sort(result.begin(), result.end(), [desc](const auto &a, const auto &b) {
            const int c = naturalCompare(static_cast<const MLVideo *>(a.get())->title(),
                                         static_cast<const MLVideo *>(b.get())->title());
            return desc ? c > 0 : c < 0;
        });
        const size_t from = std::min<size_t>(queryParams->i_offset, result.size());
        const size_t to = queryParams->i_nbResults == 0
                          ? result.size() : std::min<size_t>(from + queryParams->i_nbResults, result.size());
        std::vector<std::unique_ptr<MLItem>> page;
        page.reserve(to - from);
        std::move(result.begin() + from, result.begin() + to, std::back_inserter(page));
        return page;
    }

    return result;
}

std::unique_ptr<MLItem>
MLVideoModel::Loader::loadItemById(vlc_medialibrary_t* ml, MLItemId itemId) const
{
    assert(itemId.type == VLC_ML_PARENT_UNKNOWN);
    ml_unique_ptr<vlc_ml_media_t> media(vlc_ml_get_media(ml, itemId.id));
    if (!media)
        return nullptr;
    return std::make_unique<MLVideo>(media.get());
}
