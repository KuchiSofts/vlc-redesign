/*****************************************************************************
 * log_secrets.h: logins and tokens stay out of the log
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * SPDX-License-Identifier: LGPL-2.1-or-later
 *****************************************************************************/

#ifndef LIBVLC_LOG_SECRETS_H
#define LIBVLC_LOG_SECRETS_H 1

/**
 * Replaces the secrets of a log message with "*", in place: the login of an
 * address, the values of its query, the login or token in the path of a
 * Live TV address, credential and cookie headers, and the value of anything
 * called a password, token, secret or API key.
 *
 * It goes by the shape of the text: a secret that looks like any other word
 * (a short token in the path of an address) is not seen.
 */
void vlc_LogHideSecrets(char *msg);

/**
 * The same for the values of names alone ("password=..."): for the name of an
 * address, which is shown and has to tell one stream of a host from another.
 *
 * \param decoded the text was percent-decoded: a space or a '&' after the
 *                '=' can belong to the value, which runs to the end of the
 *                text (a value hidden before the decoding is left)
 */
void vlc_HideNamedSecrets(char *text, bool decoded);

/**
 * Where the login of an address ends, by the rule the log is cleaned with.
 *
 * \param host what follows the "://" of an address, to its end
 * \return the '@' before the host, or NULL when the address has no login
 */
const char *vlc_UriLoginEnd(const char *host);

#endif
