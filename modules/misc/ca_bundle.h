/*****************************************************************************
 * ca_bundle.h: the certificate authorities file of this system
 *****************************************************************************
 * Copyright (C) 2026 VLC Redesign authors
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation; either version 2.1 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/

#ifndef VLC_REDESIGN_CA_BUNDLE_H
#define VLC_REDESIGN_CA_BUNDLE_H

#include <stddef.h>
#include <unistd.h>

/**
 * The file of trusted certificate authorities of this system.
 *
 * The Linux packages carry the TLS libraries of the system they were built
 * on (Ubuntu's libcurl and GnuTLS), and those look for the authorities where
 * Ubuntu keeps them: /etc/ssl/certs/ca-certificates.crt. openSUSE has no such
 * file. There every HTTPS request failed (the update check, the subtitle
 * services) and no HTTPS stream was trusted (issue 293).
 *
 * For a library whose own file is missing, and only then: one that finds its
 * authorities is left as it is. The files are the system's own, written by
 * its administrator; no other place is looked at.
 *
 * \return the first of the known files that can be read, NULL if none
 */
static inline const char *vlc_redesign_ca_bundle(void)
{
    static const char *const files[] = {
        "/etc/ssl/certs/ca-certificates.crt",                /* Debian, Ubuntu, Arch, Fedora */
        "/etc/pki/tls/certs/ca-bundle.crt",                  /* Fedora, RHEL */
        "/etc/ssl/ca-bundle.pem",                            /* openSUSE */
        "/etc/pki/ca-trust/extracted/pem/tls-ca-bundle.pem", /* RHEL 7 and later */
        "/etc/ssl/cert.pem",                                 /* Alpine */
    };

    for (size_t i = 0; i < sizeof (files) / sizeof (files[0]); i++)
        if (access(files[i], R_OK) == 0)
            return files[i];
    return NULL;
}

#endif
