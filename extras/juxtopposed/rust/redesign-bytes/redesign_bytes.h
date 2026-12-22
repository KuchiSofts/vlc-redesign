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

#include <stdbool.h>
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

/* The patch of one file of a small update (bsdiff's three parts, unpacked)
 * applied to the old file: fills the out_size bytes at out, the size of the
 * new file. control is triples of three little-endian int64: x bytes of
 * diff to add to as many of the old file (0 where it has none), y bytes of
 * extra to copy, then the place in the old file moves by z more. False
 * when the patch is not whole or does not fill out exactly; out then holds
 * nothing to use. out shares no byte with the four others. */
bool rd_bspatch(const uint8_t *old, size_t old_size,
                const uint8_t *control, size_t control_size,
                const uint8_t *diff, size_t diff_size,
                const uint8_t *extra, size_t extra_size,
                uint8_t *out, size_t out_size);

/* One record of a DNS packet (an answer of mDNS, which Live TV reads) */
typedef struct rd_dns_record
{
    size_t name_offset;      /* where its name starts (for rd_dns_name) */
    size_t data_offset;      /* where its data starts */
    uint16_t kind;           /* its type: 1 an IPv4 address, 12 a pointer, 33 a service */
    uint16_t data_length;    /* the bytes of its data */
} rd_dns_record;
#ifdef __cplusplus
/* (the layout the Rust side has: dns.rs builds the same) */
static_assert(sizeof(size_t) != 8 || sizeof(rd_dns_record) == 24, "rd_dns_record is 24 bytes");
#endif

/* The records of a DNS packet after its header and questions, in their order:
 * at most capacity of them are written to records. Returns how many. None
 * when a question is not whole; up to the first record that is not whole. */
size_t rd_dns_records(const uint8_t *packet, size_t size, rd_dns_record *records, size_t capacity);

/* The name at offset in a DNS packet: its labels joined by '.', as bytes,
 * pointers followed (at most 32, 255 bytes of labels). At most capacity bytes
 * are written to out (null with 0: none). Returns the name's whole length, or
 * SIZE_MAX when it is broken; *next (when next is not null): where the record
 * goes on after the name. */
size_t rd_dns_name(const uint8_t *packet, size_t size, size_t offset, uint8_t *out, size_t capacity,
                   size_t *next);

#ifdef __cplusplus
}
#endif

#endif
