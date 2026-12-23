/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
#ifndef VLC_IPTV_SEAL_HPP
#define VLC_IPTV_SEAL_HPP

#include <QByteArray>
#include <QRandomGenerator>
#include <QString>
#ifdef HAVE_GCRYPT
# include <gcrypt.h>
#endif

namespace iptv {

// What is kept of a provider's list, with the user's login in each of its
// addresses: AES-256-GCM, a nonce of 12 bytes, the list, its tag of 16. The
// key (32 random bytes, in base64) is in the keystore, with the source's link.
// A VLC built without libgcrypt makes no key: the list is kept as it is
#ifdef HAVE_GCRYPT
constexpr bool canSeal = true;
#else
constexpr bool canSeal = false;
#endif

template <int size> QByteArray randomBytes()
{
    quint32 words[size / 4];
    QRandomGenerator::system()->fillRange(words);
    return QByteArray(reinterpret_cast<const char*>(words), size);
}

inline QString newKey()
{
    return QString::fromLatin1(randomBytes<32>().toBase64());
}

// Empty when it cannot be done
inline QByteArray sealed(const QString& key, const QByteArray& data, const QByteArray& nonce = randomBytes<12>())
{
    QByteArray out;
#ifdef HAVE_GCRYPT
    const QByteArray raw = QByteArray::fromBase64(key.toLatin1());
    gcry_cipher_hd_t cipher;
    if (raw.size() != 32 || gcry_cipher_open(&cipher, GCRY_CIPHER_AES256, GCRY_CIPHER_MODE_GCM, 0))
        return out;
    out = nonce + data + QByteArray(16, '\0');
    char* const body = out.data() + nonce.size();
    if (gcry_cipher_setkey(cipher, raw.constData(), raw.size()) || gcry_cipher_setiv(cipher, nonce.constData(), nonce.size())
        || gcry_cipher_encrypt(cipher, body, data.size(), nullptr, 0) || gcry_cipher_gettag(cipher, body + data.size(), 16))
        out.clear();
    gcry_cipher_close(cipher);
#else
    Q_UNUSED(key); Q_UNUSED(data); Q_UNUSED(nonce);
#endif
    return out;
}

// Empty when it was sealed with another key, or is not whole
inline QByteArray unsealed(const QString& key, const QByteArray& data)
{
    QByteArray out;
#ifdef HAVE_GCRYPT
    const QByteArray raw = QByteArray::fromBase64(key.toLatin1());
    const qsizetype size = data.size() - 12 - 16;
    gcry_cipher_hd_t cipher;
    if (raw.size() != 32 || size <= 0 || gcry_cipher_open(&cipher, GCRY_CIPHER_AES256, GCRY_CIPHER_MODE_GCM, 0))
        return out;
    out = data.mid(12, size);
    if (gcry_cipher_setkey(cipher, raw.constData(), raw.size()) || gcry_cipher_setiv(cipher, data.constData(), 12)
        || gcry_cipher_decrypt(cipher, out.data(), size, nullptr, 0) || gcry_cipher_checktag(cipher, data.constData() + 12 + size, 16))
        out.clear();
    gcry_cipher_close(cipher);
#else
    Q_UNUSED(key); Q_UNUSED(data);
#endif
    return out;
}

} // namespace iptv

#endif
