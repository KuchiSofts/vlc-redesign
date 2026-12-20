/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 * SPDX-License-Identifier: GPL-2.0-or-later
 *****************************************************************************/
#ifndef VLC_REDESIGN_BYTES_H
#define VLC_REDESIGN_BYTES_H

/* VLC Redesign: the readers of bytes that come from other people, written
 * in Rust (extras/juxtopposed/rust/redesign-bytes). Every function takes
 * the bytes and their count, reads nothing past them, keeps nothing and
 * allocates nothing. */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* One file of a zip archive, as its central directory lists it */
typedef struct rd_zip_entry
{
    size_t name_offset;      /* of its name in the archive */
    size_t data_offset;      /* of its packed bytes (with data_ok) */
    uint32_t crc;            /* CRC-32 of the unpacked bytes */
    uint32_t packed;         /* count of its bytes in the archive */
    uint32_t unpacked;       /* count of its bytes once unpacked */
    uint16_t name_length;    /* bytes of the name that are in the archive */
    uint16_t method;         /* 0 stored, 8 deflate */
    uint8_t local_ok;        /* its local header is in the archive */
    uint8_t data_ok;         /* and so are all its packed bytes */
} rd_zip_entry;
#ifdef __cplusplus
/* (the layout the Rust side has: lib.rs checks the same) */
static_assert(sizeof(size_t) != 8 || sizeof(rd_zip_entry) == 40, "rd_zip_entry is 40 bytes");
#endif

/* The files of a zip archive in the order of its central directory: at most
 * capacity of them are written to entries. Returns how many. An archive
 * with no directory, or one cut short, gives the files read before the cut. */
size_t rd_zip_entries(const uint8_t *zip, size_t size,
                      rd_zip_entry *entries, size_t capacity);

/* CRC-32 (ISO 3309, as zip and gzip use it) */
uint32_t rd_crc32(const uint8_t *data, size_t size);

#ifdef __cplusplus
}
#endif

#endif
