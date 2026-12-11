/* Copyright (C) 2026 VLC authors and VideoLAN. GPL version 2 or later. */
#ifdef HAVE_CONFIG_H
# include "config.h"
#endif
#include "mainui.hpp"
#include "player/player_controlbar_model.hpp"
#include "player/control_list_model.hpp"
#include "player/control_list_filter.hpp"
#include "dialogs/toolbar/controlbar_profile_model.hpp"
#include "dialogs/toolbar/controlbar_profile.hpp"
#include "player/media_details.hpp"
#include "player/favorite_state.hpp"
#include "player/trash_state.hpp"

void MainUI::registerPlayerControlTypes()
{
    {
        const char* uri = "VLC.PlayerControls";
        const int versionMajor = 1;
        const int versionMinor = 0;

        qmlRegisterType<PlayerMediaDetails>(uri, versionMajor, versionMinor, "PlayerMediaDetails");
        qmlRegisterType<FavoriteState>(uri, versionMajor, versionMinor, "FavoriteState");
        qmlRegisterType<TrashState>(uri, versionMajor, versionMinor, "TrashState");
        // @uri VLC.PlayerControls
        qmlRegisterTypesAndRevisions<ControlbarProfileModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<ControlbarProfile>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<PlayerControlbarModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<ControlListModel>( uri, versionMajor );
        qmlRegisterTypesAndRevisions<ControlListFilter>( uri, versionMajor );


        qmlRegisterModule(uri, versionMajor, versionMinor);
        qmlProtectModule(uri, versionMajor);
    }

}
