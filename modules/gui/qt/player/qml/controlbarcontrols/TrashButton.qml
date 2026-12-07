/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
import QtQuick
import VLC.Player
import VLC.MainInterface
import VLC.PlayerControls

// Delete file (discussion #288): not on any bar until added in Customize
// interface. TrashState asks (the file named; even without the
// confirmations), then the next item plays and the file goes to the Recycle
// Bin (the Trash on macOS and Linux).
RedesignIconButton {
    id: root
    iconSource: "qrc:///redesign/icons/trash/default.svg"
    enabled: !paintOnly && state.available && !state.busy
    description: state.error.length > 0 ? state.error : qsTr("Delete file")
    Accessible.name: description

    // (after the click: the question waits in a loop of its own, and the
    // button may go with the player view meanwhile)
    onClicked: Qt.callLater(state.ask)

    // (nothing playing: the player keeps the address of its last file, which
    // the bar no longer shows)
    TrashState { id: state; ctx: MainCtx; url: Player.isStarted ? Player.url : "" }
}
