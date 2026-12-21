/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include "redesign_delta.hpp"

#include <QCryptographicHash>
#include <QtEndian>
#include <QtNumeric>

#include <cstring>

#ifdef HAVE_REDESIGN_BYTES
# include "redesign_bytes.h"
#endif

namespace RedesignDelta
{

// The delta of a release (make-delta.py): its blocks are in the qCompress
// format, a patch is bsdiff's (control triples, differences, extra bytes)
QByteArray block(const char *blobs, qsizetype available, qint64 offset, qint64 length)
{
    // (compared by what is left, never by a sum: two large numbers added
    // would wrap round and pass)
    if (offset < 0 || length < 4 || offset > available || length > available - offset)
        return {};
    // (its first four bytes say how large it unfolds: no block says more
    // than the largest file. Qt takes it as a first guess only, so what it
    // unfolds is held to that size by the caller; a block comes from a
    // delta whose checksum is signed.)
    if (qFromBigEndian<quint32>(blobs + offset) > largestFile)
        return {};
    return qUncompress(reinterpret_cast<const uchar *>(blobs + offset), static_cast<qsizetype>(length));
}

bool bspatch(const QByteArray &old, const QByteArray &control, const QByteArray &diff,
             const QByteArray &extra, qint64 size, QByteArray &out)
{
    if (control.size() % 24 || size < 0 || size > largestFile)
        return false;
    out = QByteArray(static_cast<qsizetype>(size), Qt::Uninitialized);
    char *dst = out.data();
    const char *src = old.constData();
    const qint64 oldSize = old.size();
    qint64 newPos = 0, oldPos = 0, diffPos = 0, extraPos = 0;
    for (qsizetype i = 0; i < control.size(); i += 24) {
        const qint64 x = qFromLittleEndian<qint64>(control.constData() + i);
        const qint64 y = qFromLittleEndian<qint64>(control.constData() + i + 8);
        const qint64 z = qFromLittleEndian<qint64>(control.constData() + i + 16);
        // (each compared with what is left: a sum of two large numbers would
        // wrap round, pass, and write past the end)
        if (x < 0 || y < 0 || x > size - newPos || y > size - newPos - x
            || x > diff.size() - diffPos || y > extra.size() - extraPos)
            return false;
        // (the place in the old file moves by any number, either way)
        qint64 oldEnd = 0;
        if (qAddOverflow(oldPos, x, &oldEnd))
            return false;
        // x bytes: the old ones plus the difference
        for (qint64 k = 0; k < x; ++k) {
            const qint64 o = oldPos + k;
            const char base = (o >= 0 && o < oldSize) ? src[o] : 0;
            dst[newPos + k] = static_cast<char>(base + diff.constData()[diffPos + k]);
        }
        newPos += x;
        diffPos += x;
        memcpy(dst + newPos, extra.constData() + extraPos, static_cast<size_t>(y));
        newPos += y;
        extraPos += y;
        if (qAddOverflow(oldEnd, z, &oldPos))
            return false;
    }
    return newPos == size;
}

#ifdef HAVE_REDESIGN_BYTES
bool bspatchRust(const QByteArray &old, const QByteArray &control, const QByteArray &diff,
                 const QByteArray &extra, qint64 size, QByteArray &out)
{
    // (the size of the new file is the caller's to bound: the library fills
    // the room it is given, and that room is made here)
    if (size < 0 || size > largestFile)
        return false;
    // (zeros, not bytes that hold nothing yet: the library takes the room as
    // bytes it may read)
    out = QByteArray(static_cast<qsizetype>(size), '\0');
    const auto bytes = [](const QByteArray &part) { return reinterpret_cast<const uint8_t *>(part.constData()); };
    return rd_bspatch(bytes(old), size_t(old.size()), bytes(control), size_t(control.size()),
                      bytes(diff), size_t(diff.size()), bytes(extra), size_t(extra.size()),
                      reinterpret_cast<uint8_t *>(out.data()), size_t(out.size()));
}
#endif

QString sha256Hex(const QByteArray &data)
{
    return QString::fromLatin1(QCryptographicHash::hash(data, QCryptographicHash::Sha256).toHex());
}

bool patchedBy(Decoder first, const QByteArray &old, const QByteArray &control, const QByteArray &diff,
               const QByteArray &extra, qint64 size, const QString &sha256, QByteArray &out, QString &digest,
               bool &fellBack)
{
    digest.clear();
    fellBack = false;
    if (first) {
        // (its file is taken only as the one the delta names: the checksum
        // the caller would take, taken here once)
        if (first(old, control, diff, extra, size, out) && out.size() == size) {
            digest = sha256Hex(out);
            if (digest == sha256)
                return true;
            digest.clear();
        }
        fellBack = true;
    }
    return bspatch(old, control, diff, extra, size, out);
}

bool patched(const QByteArray &old, const QByteArray &control, const QByteArray &diff, const QByteArray &extra,
             qint64 size, const QString &sha256, QByteArray &out, QString &digest, bool &fellBack)
{
#ifdef HAVE_REDESIGN_BYTES
    return patchedBy(bspatchRust, old, control, diff, extra, size, sha256, out, digest, fellBack);
#else
    return patchedBy(nullptr, old, control, diff, extra, size, sha256, out, digest, fellBack);
#endif
}

} // namespace RedesignDelta
