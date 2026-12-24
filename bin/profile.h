/*****************************************************************************
 * profile.h: the settings and the data of this app, apart from VLC's
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 *****************************************************************************/

#ifndef VLC_PROFILE_H
#define VLC_PROFILE_H

/* Up to 0.9.18 the profile was the one of the distribution's VLC
 * (~/.config/vlc, ~/.local/share/vlc). It is vlc-redesign in the same places
 * now (src/posix/dirs.c): the first start copies the old folders there, once,
 * and changes nothing in them. Where that can not be done now (the media
 * library is in use, the disk is full), this run uses the old folder as it
 * did (VLC_CONFIG_PATH, VLC_USERDATA_PATH) and the next start tries again.
 * To be called before any thread is made. */
void AdoptProfile(void);

#endif
