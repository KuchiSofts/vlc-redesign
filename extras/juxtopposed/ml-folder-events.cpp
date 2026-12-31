// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later

// The copy of a media library event that the interface's models get (MLEvent,
// as it stands in the header): it carries the id of what was added, changed
// or removed. Each copy is made in memory filled with a pattern, so an id
// that is not copied shows as the pattern and not as a lucky zero.
#include <vlc_common.h>
#include "modules/gui/qt/medialibrary/mlevent.hpp"

#include <cstdio>
#include <cstring>
#include <new>

static int failures = 0;

static void expect(const char *what, int64_t got, int64_t want)
{
    if (got == want)
        return;
    printf("%s: id %lld, expected %lld\n", what, static_cast<long long>(got), static_cast<long long>(want));
    ++failures;
}

template <typename Read>
static void copied(const char *what, const vlc_ml_event_t &event, int64_t want, Read read)
{
    alignas(MLEvent) unsigned char memory[sizeof(MLEvent)];
    memset(memory, 0xAA, sizeof(memory));
    MLEvent *copy = new (memory) MLEvent(&event);
    expect(what, read(*copy), want);
    copy->~MLEvent();
}

int main()
{
    const auto created = [](const MLEvent &e) { return e.creation.i_entity_id; };
    const auto modified = [](const MLEvent &e) { return e.modification.i_entity_id; };
    const auto deleted = [](const MLEvent &e) { return e.deletion.i_entity_id; };

    vlc_ml_event_t event;

    // a folder: added, changed, removed
    vlc_ml_folder_t folder;
    memset(&folder, 0, sizeof(folder));
    folder.i_id = 7;
    memset(&event, 0, sizeof(event));
    event.i_type = VLC_ML_EVENT_FOLDER_ADDED;
    event.creation.p_folder = &folder;
    copied("folder added", event, 7, created);

    memset(&event, 0, sizeof(event));
    event.i_type = VLC_ML_EVENT_FOLDER_UPDATED;
    event.modification.i_entity_id = 42;
    copied("folder changed", event, 42, modified);

    memset(&event, 0, sizeof(event));
    event.i_type = VLC_ML_EVENT_FOLDER_DELETED;
    event.deletion.i_entity_id = 43;
    copied("folder removed", event, 43, deleted);

    // what was copied before stays copied
    vlc_ml_album_t album;
    memset(&album, 0, sizeof(album));
    album.i_id = 5;
    memset(&event, 0, sizeof(event));
    event.i_type = VLC_ML_EVENT_ALBUM_ADDED;
    event.creation.p_album = &album;
    copied("album added", event, 5, created);

    memset(&event, 0, sizeof(event));
    event.i_type = VLC_ML_EVENT_MEDIA_UPDATED;
    event.modification.i_entity_id = 11;
    copied("media changed", event, 11, modified);

    memset(&event, 0, sizeof(event));
    event.i_type = VLC_ML_EVENT_PLAYLIST_DELETED;
    event.deletion.i_entity_id = 12;
    copied("playlist removed", event, 12, deleted);

    if (failures == 0)
        puts("media library events: all passed");
    return failures == 0 ? 0 : 1;
}
