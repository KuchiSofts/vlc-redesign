/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
#ifndef VLC_REDESIGN_DELTA_HPP
#define VLC_REDESIGN_DELTA_HPP

#include <QByteArray>
#include <QString>

// VLC Redesign: what a small update (a .vrdelta of make-delta.py) is made
// of, read apart from the rest of the updater so that it is tested by
// itself (extras/juxtopposed/update-delta.cpp).
namespace RedesignDelta
{

// No file of an update is larger (the Qt plugin, the largest, is a tenth of
// it): a size above it is a damaged update, not asked of the memory
constexpr qint64 largestFile = qint64(1024) * 1024 * 1024;

// One block of a delta, unfolded: length bytes at offset of the available
// ones at blobs, in the qCompress format. Empty when it is not all there,
// is damaged, or says it unfolds to more than the largest file.
QByteArray block(const char *blobs, qsizetype available, qint64 offset, qint64 length);

// bsdiff's patch (control triples, differences, extra bytes) applied to the
// old file: the new file of size bytes in out. False when the patch is not
// whole or does not make exactly that file; out then holds nothing to use.
bool bspatch(const QByteArray &old, const QByteArray &control, const QByteArray &diff,
             const QByteArray &extra, qint64 size, QByteArray &out);

// SHA-256 of data in hex, as a delta names its files
QString sha256Hex(const QByteArray &data);

// A decoder of a patch: bspatch, or bspatchRust
using Decoder = bool (*)(const QByteArray &old, const QByteArray &control, const QByteArray &diff,
                         const QByteArray &extra, qint64 size, QByteArray &out);

// A patched file as the updater asks for it. Where VLC is built with the
// Rust library its decoder is the first: its file is kept when it is the
// one the delta names (sha256, in hex), and digest then holds that
// checksum, taken once. When the first decoder refuses the patch or makes
// another file, the C++ decoder is asked, the only one up to 0.9.15, and
// fellBack says so; digest is then empty and the caller checks the file.
// False when no decoder makes a whole file.
bool patched(const QByteArray &old, const QByteArray &control, const QByteArray &diff, const QByteArray &extra,
             qint64 size, const QString &sha256, QByteArray &out, QString &digest, bool &fellBack);

// The same with any first decoder (none: the C++ one alone), for the tests
bool patchedBy(Decoder first, const QByteArray &old, const QByteArray &control, const QByteArray &diff,
               const QByteArray &extra, qint64 size, const QString &sha256, QByteArray &out, QString &digest,
               bool &fellBack);

#ifdef HAVE_REDESIGN_BYTES
// bspatch by the Rust library (rd_bspatch of redesign_bytes.h): the first
// decoder of patched() in a build that has it. out is another array than the
// four it reads.
bool bspatchRust(const QByteArray &old, const QByteArray &control, const QByteArray &diff,
                 const QByteArray &extra, qint64 size, QByteArray &out);
#endif

} // namespace RedesignDelta

#endif
