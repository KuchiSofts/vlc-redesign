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
import VLC.Dialogs

// Delete file (discussion #288): not on any bar until added in Customize
// interface. It asks first (even without the confirmations), then the next
// item plays and the file goes to the Recycle Bin (the Trash on macOS and
// Linux); a drive without one deletes it for good only after a second yes.
// The texts are the library's Delete file ones (MLContextMenu).
RedesignIconButton {
    id: root
    iconSource: "qrc:///redesign/icons/trash/default.svg"
    enabled: !paintOnly && state.available && !state.busy
    description: state.error.length > 0 ? state.error : qsTr("Delete file")
    Accessible.name: description

    onClicked: {
        const windows = Qt.platform.os === "windows"
        if (state.canTrash()) {
            if (DialogsProvider.questionDialog(windows ? qsTr("Move this file to the Recycle Bin?")
                                                       : qsTr("Move this file to the Trash?"),
                                               qsTr("Delete file"), true, qsTr("Delete"), qsTr("Cancel")))
                state.remove(true)
        } else if (DialogsProvider.questionDialog(windows ? qsTr("This file can't be moved to the Recycle Bin. Delete it permanently?")
                                                          : qsTr("This file can't be moved to the Trash. Delete it permanently?"),
                                                  qsTr("Delete file"), true, qsTr("Delete"), qsTr("Cancel"))) {
            state.remove(false)
        }
    }

    TrashState { id: state; ctx: MainCtx; url: Player.url }
}
