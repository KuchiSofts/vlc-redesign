/* Copyright (C) 2026 VLC authors and VideoLAN. GPL version 2 or later.
 *
 * The patch of one file of a small update (modules/gui/qt/util/
 * redesign_delta.cpp): bsdiff's three parts applied to the old file, and
 * the blocks of a .vrdelta they come in. What a patch must give, what must
 * be refused (two large counts whose sum wraps round wrote past the end of
 * the new file until 9aad12ac940), and, where the Rust library is linked
 * (HAVE_REDESIGN_BYTES), that its decoder answers as the C++ one does for
 * every patch tried here.
 *   g++ -std=c++17 -O1 -Wall -Wextra -fPIC -I. $(pkg-config --cflags Qt6Core) \
 *       extras/juxtopposed/update-delta.cpp modules/gui/qt/util/redesign_delta.cpp \
 *       $(pkg-config --libs Qt6Core) -o update-delta && ./update-delta
 *
 * With a delta and the folder of the version it starts from, it applies
 * every patch of that delta instead, with each decoder, and checks the file
 * each gives against the checksum the delta holds for it:
 *   ./update-delta vlc-redesign-0.9.15-delta-from-0.9.14.vrdelta <folder of 0.9.14>
 */
#include "modules/gui/qt/util/redesign_delta.hpp"

#include <QCryptographicHash>
#include <QElapsedTimer>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtEndian>

#include <cstdio>
#include <initializer_list>
#include <limits>
#include <optional>

using namespace RedesignDelta;

static int checks = 0;
static int failures = 0;
#define CHECK(condition) do { ++checks; if (!(condition)) { \
    std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); ++failures; } } while (0)

namespace {

const qint64 most = std::numeric_limits<qint64>::max();
const qint64 least = std::numeric_limits<qint64>::min();

struct Triple { qint64 x, y, z; };

QByteArray triples(std::initializer_list<Triple> list)
{
    QByteArray control;
    for (const Triple &t : list)
        for (const qint64 number : { t.x, t.y, t.z }) {
            char eight[8];
            qToLittleEndian<qint64>(number, eight);
            control.append(eight, 8);
        }
    return control;
}

// The same rules written the long way, with numbers too wide to wrap round:
// what a decoder must answer for any bytes
std::optional<QByteArray> slow(const QByteArray &old, const QByteArray &control, const QByteArray &diff,
                               const QByteArray &extra, qint64 size)
{
    typedef __int128 wide;
    if (control.size() % 24 || size < 0 || size > largestFile)
        return std::nullopt;
    QByteArray out(qsizetype(size), '\0');
    wide newPos = 0, oldPos = 0, diffPos = 0, extraPos = 0;
    for (qsizetype i = 0; i < control.size(); i += 24) {
        const wide x = qFromLittleEndian<qint64>(control.constData() + i);
        const wide y = qFromLittleEndian<qint64>(control.constData() + i + 8);
        const wide z = qFromLittleEndian<qint64>(control.constData() + i + 16);
        if (x < 0 || y < 0 || newPos + x + y > size || diffPos + x > diff.size() || extraPos + y > extra.size())
            return std::nullopt;
        if (oldPos + x > most || oldPos + x < least)
            return std::nullopt;
        for (wide k = 0; k < x; ++k) {
            const wide o = oldPos + k;
            const quint8 base = o >= 0 && o < old.size() ? quint8(old[qsizetype(o)]) : 0;
            out[qsizetype(newPos + k)] = char(quint8(base + quint8(diff[qsizetype(diffPos + k)])));
        }
        newPos += x;
        diffPos += x;
        for (wide k = 0; k < y; ++k)
            out[qsizetype(newPos + k)] = extra[qsizetype(extraPos + k)];
        newPos += y;
        extraPos += y;
        oldPos += x + z;
        if (oldPos > most || oldPos < least)
            return std::nullopt;
    }
    if (newPos != size)
        return std::nullopt;
    return out;
}

int patches = 0;
#ifdef HAVE_REDESIGN_BYTES
int compared = 0;
#endif

// The new file, or nothing when the patch is refused: by the decoder, which
// must answer as the rules written the long way do. Where the Rust decoder
// is linked it is asked too, and must answer the same.
std::optional<QByteArray> decoded(const QByteArray &old, const QByteArray &control, const QByteArray &diff,
                                  const QByteArray &extra, qint64 size)
{
    QByteArray out;
    const bool whole = bspatch(old, control, diff, extra, size, out);
    const std::optional<QByteArray> want = slow(old, control, diff, extra, size);
    ++patches;
    ++checks;
    if (want.has_value() != whole || (whole && *want != out)) {
        std::fprintf(stderr, "FAIL: the decoder answers otherwise than the rules written the long way (old %lld, "
                             "control %lld, diff %lld, extra %lld, new %lld; it says %d)\n", (long long)old.size(),
                     (long long)control.size(), (long long)diff.size(), (long long)extra.size(), (long long)size,
                     int(whole));
        ++failures;
    }
#ifdef HAVE_REDESIGN_BYTES
    QByteArray other;
    const bool same = bspatchRust(old, control, diff, extra, size, other) == whole && (!whole || other == out);
    ++compared;
    if (!same) {
        std::fprintf(stderr, "FAIL: the Rust decoder answers otherwise (old %lld, control %lld, diff %lld, extra %lld, "
                             "new %lld; C++ says %d)\n", (long long)old.size(), (long long)control.size(),
                     (long long)diff.size(), (long long)extra.size(), (long long)size, int(whole));
        ++failures;
    }
#endif
    if (!whole)
        return std::nullopt;
    return out;
}

bool refused(const QByteArray &old, const QByteArray &control, const QByteArray &diff, const QByteArray &extra,
             qint64 size)
{
    return !decoded(old, control, diff, extra, size).has_value();
}

// Numbers that repeat from run to run (xorshift)
struct Dice
{
    quint64 state;
    quint64 next()
    {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return state;
    }
    quint64 below(quint64 limit) { return next() % (limit ? limit : 1); }
    QByteArray bytes(qsizetype count)
    {
        QByteArray out(count, Qt::Uninitialized);
        for (qsizetype i = 0; i < count; ++i)
            out[i] = char(next());
        return out;
    }
};

// Decoders that are wrong on purpose, to stand in the first place of patchedBy
bool refuses(const QByteArray &, const QByteArray &, const QByteArray &, const QByteArray &, qint64, QByteArray &out)
{
    out = QByteArray("left over from a decoder that refused");
    return false;
}

bool otherBytes(const QByteArray &, const QByteArray &, const QByteArray &, const QByteArray &, qint64 size,
                QByteArray &out)
{
    out = QByteArray(qsizetype(size), 'x');
    return true;
}

bool otherSize(const QByteArray &, const QByteArray &, const QByteArray &, const QByteArray &, qint64 size,
               QByteArray &out)
{
    out = QByteArray(qsizetype(size) + 1, 'x');
    return true;
}

// Every patch of a delta, applied to the files of the folder it starts from
int applyDelta(const char *deltaPath, const QString &folder)
{
    QFile deltaFile(QString::fromLocal8Bit(deltaPath));
    if (!deltaFile.open(QIODevice::ReadOnly)) {
        std::fprintf(stderr, "%s can't be read\n", deltaPath);
        return 2;
    }
    const QByteArray delta = deltaFile.readAll();
    if (delta.size() < 12 || !delta.startsWith("VRDELTA1")) {
        std::fprintf(stderr, "%s is no .vrdelta\n", deltaPath);
        return 2;
    }
    const quint32 headerSize = qFromLittleEndian<quint32>(delta.constData() + 8);
    if (12 + qint64(headerSize) > delta.size()) {
        std::fprintf(stderr, "the header is cut\n");
        return 2;
    }
    const QJsonObject header = QJsonDocument::fromJson(delta.mid(12, headerSize)).object();
    const char *blobs = delta.constData() + 12 + headerSize;
    const qsizetype available = delta.size() - 12 - headerSize;

    int patches = 0, wrong = 0;
    qint64 bytes = 0, cppTime = 0;
#ifdef HAVE_REDESIGN_BYTES
    qint64 rustTime = 0;
#endif
    for (const QJsonValue value : header.value(QLatin1String("files")).toArray()) {
        const QJsonObject file = value.toObject();
        if (file.value(QLatin1String("kind")).toString() != QLatin1String("patch"))
            continue;
        const QString path = file.value(QLatin1String("path")).toString();
        const qint64 size = file.value(QLatin1String("size")).toInteger(-1);
        const qint64 offset = file.value(QLatin1String("offset")).toInteger(-1);
        const QJsonArray parts = file.value(QLatin1String("parts")).toArray();
        QFile oldFile(folder + QLatin1Char('/') + path);
        if (parts.size() != 3 || !oldFile.open(QIODevice::ReadOnly)) {
            std::fprintf(stderr, "FAIL %s: its old file or its parts are missing\n", qPrintable(path));
            ++wrong;
            continue;
        }
        const QByteArray old = oldFile.readAll();
        if (sha256Hex(old) != file.value(QLatin1String("old_sha256")).toString()) {
            std::fprintf(stderr, "FAIL %s: the folder holds another file than the delta starts from\n", qPrintable(path));
            ++wrong;
            continue;
        }
        const qint64 c = parts[0].toInteger(), d = parts[1].toInteger(), e = parts[2].toInteger();
        const QByteArray control = block(blobs, available, offset, c);
        const QByteArray diff = block(blobs, available, offset + c, d);
        const QByteArray extra = block(blobs, available, offset + c + d, e);
        const QString expected = file.value(QLatin1String("sha256")).toString();
        ++patches;
        bytes += size;

        QByteArray out;
        QElapsedTimer timer;
        timer.start();
        const bool whole = bspatch(old, control, diff, extra, size, out);
        cppTime += timer.nsecsElapsed();
        if (!whole || sha256Hex(out) != expected) {
            std::fprintf(stderr, "FAIL %s: the C++ decoder gives another file\n", qPrintable(path));
            ++wrong;
        }
#ifdef HAVE_REDESIGN_BYTES
        QByteArray other;
        timer.start();
        const bool wholeToo = bspatchRust(old, control, diff, extra, size, other);
        rustTime += timer.nsecsElapsed();
        if (!wholeToo || other != out || sha256Hex(other) != expected) {
            std::fprintf(stderr, "FAIL %s: the Rust decoder gives another file\n", qPrintable(path));
            ++wrong;
        }
#endif
        // as the updater asks for it: the file the delta names, with no need
        // of the decoder behind the first
        QByteArray asked;
        QString digest;
        bool fellBack = false;
        const bool made = RedesignDelta::patched(old, control, diff, extra, size, expected, asked, digest, fellBack);
        // (with the library, the checksum the first decoder's file was kept
        // by; without it, none taken)
#ifdef HAVE_REDESIGN_BYTES
        const bool taken = digest == expected;
#else
        const bool taken = digest.isEmpty();
#endif
        if (!made || asked != out || fellBack || !taken) {
            std::fprintf(stderr, "FAIL %s: not the file the updater asks for (the decoder behind used: %d)\n",
                         qPrintable(path), int(fellBack));
            ++wrong;
        }
    }
    std::printf("%d patches, %.1f MB of new files, %d wrong\n", patches, bytes / 1048576.0, wrong);
    std::printf("C++ decoder: %.0f ms\n", cppTime / 1e6);
#ifdef HAVE_REDESIGN_BYTES
    std::printf("Rust decoder: %.0f ms\n", rustTime / 1e6);
#else
    std::printf("(built without the Rust library: the C++ decoder alone)\n");
#endif
    return wrong || !patches ? 1 : 0;
}

} // namespace

int main(int argc, char **argv)
{
    if (argc == 3)
        return applyDelta(argv[1], QString::fromLocal8Bit(argv[2]));

    // ---- what a patch gives ---------------------------------------------
    // "hello" as it is, "XYZ" new, one byte of the old file passed over,
    // then "world" with one added to each letter
    CHECK(decoded("hello world", triples({ { 5, 3, 1 }, { 5, 0, 0 } }), QByteArray("\0\0\0\0\0\1\1\1\1\1", 10), "XYZ", 13)
          == QByteArray("helloXYZxpsme"));
    // a byte added past 255 wraps round
    CHECK(decoded(QByteArray("\xFF\x80", 2), triples({ { 2, 0, 0 } }), QByteArray("\x02\x80", 2), {}, 2)
          == QByteArray("\x01\x00", 2));
    // a place before the old file's start or past its end counts as 0
    CHECK(decoded("AB", triples({ { 0, 0, -2 }, { 6, 0, 0 } }), QByteArray("\1\2\3\4\5\6", 6), {}, 6)
          == QByteArray("\1\2" "DF" "\5\6", 6));
    CHECK(decoded({}, triples({ { 3, 0, 0 } }), "\7\x08\x09", {}, 3) == QByteArray("\7\x08\x09"));
    // an empty patch makes an empty file only
    CHECK(decoded("old", {}, {}, {}, 0) == QByteArray());
    CHECK(refused("old", {}, {}, {}, 1));
    CHECK(decoded("old", triples({ { 0, 0, 0 } }), {}, {}, 0) == QByteArray());

    // ---- what is refused --------------------------------------------------
    const QByteArray zeros(16, '\0');
    // a control block that is not whole triples
    for (int cut = 1; cut < 24; ++cut)
        CHECK(refused("a", triples({ { 1, 0, 0 } }).left(cut), zeros, {}, 1));
    CHECK(refused("a", triples({ { 1, 0, 0 } }) + '\0', zeros, {}, 1));
    // negative counts, a negative size, a size past the largest file
    CHECK(refused("abcd", triples({ { -1, 0, 0 } }), zeros, zeros, 4));
    CHECK(refused("abcd", triples({ { 0, -1, 0 } }), zeros, zeros, 4));
    CHECK(refused("abcd", triples({ { least, 0, 0 } }), zeros, zeros, 4));
    CHECK(refused("abcd", triples({ { 0, least, 0 } }), zeros, zeros, 4));
    CHECK(refused("abcd", triples({ { 4, 0, 0 } }), zeros, zeros, -1));
    CHECK(refused("abcd", {}, {}, {}, largestFile + 1));
    // more than the new file holds
    CHECK(refused("abcd", triples({ { 5, 0, 0 } }), zeros, zeros, 4));
    CHECK(refused("abcd", triples({ { 0, 5, 0 } }), zeros, zeros, 4));
    CHECK(refused("abcd", triples({ { 3, 2, 0 } }), zeros, zeros, 4));
    CHECK(refused("abcd", triples({ { 2, 2, 0 }, { 1, 0, 0 } }), zeros, zeros, 4));
    // two large counts whose sum wraps round (the fault mended in
    // 9aad12ac940: the sum went round to a small number, passed, and the
    // copy wrote past the end of the new file)
    for (const Triple &t : { Triple{ 8, most - 3, 0 }, Triple{ most - 3, 8, 0 }, Triple{ most, most, 0 },
                             Triple{ 4, most, 0 }, Triple{ most, 1, 0 } })
        CHECK(refused("abcdefgh", triples({ t }), zeros, zeros, 8));
    CHECK(refused("abcdefgh", triples({ { 4, 0, 0 }, { 2, most - 1, 0 } }), zeros, zeros, 8));
    // (the shape that did write past the end: a first triple had taken some
    // of the extra, or of the difference, so the sum with what was taken
    // went round as well and every comparison passed. The second one puts
    // the place in the old file back at its start, so that nothing but the
    // comparison of the count stands before the copy.)
    CHECK(refused("abcdefgh", triples({ { 0, 4, 0 }, { 0, most - 3, 0 } }), zeros, zeros, 8));
    CHECK(refused("abcdefgh", triples({ { 4, 0, -4 }, { most - 3, 0, 0 } }), zeros, zeros, 8));
    // more than the difference or the extra holds
    CHECK(refused("abcd", triples({ { 4, 0, 0 } }), zeros.left(3), {}, 4));
    CHECK(refused("abcd", triples({ { 0, 4, 0 } }), {}, zeros.left(3), 4));
    CHECK(refused("abcd", triples({ { 2, 0, 0 }, { 2, 0, 0 } }), zeros.left(3), {}, 4));
    CHECK(refused("abcd", triples({ { 0, 2, 0 }, { 0, 2, 0 } }), {}, zeros.left(3), 4));
    // a file the triples do not fill
    CHECK(refused("abcd", triples({ { 3, 0, 0 } }), zeros, {}, 4));
    CHECK(refused("abcd", triples({ { 2, 1, 0 } }), zeros, zeros, 4));
    // a place in the old file past what a number holds: the move after a
    // triple, and the bytes of a triple itself
    CHECK(refused("ab", triples({ { 1, 0, most }, { 1, 0, 0 } }), zeros, {}, 2));
    CHECK(refused("ab", triples({ { 0, 0, least }, { 0, 0, -1 }, { 2, 0, 0 } }), zeros, {}, 2));
    CHECK(refused("ab", triples({ { 0, 0, most }, { 1, 0, 0 }, { 1, 0, 0 } }), zeros, {}, 2));
    // (as far as a number goes, and back, is no fault)
    CHECK(decoded("ab", triples({ { 0, 0, most }, { 0, 0, -most }, { 2, 0, 0 } }), zeros, {}, 2) == QByteArray("ab"));

    // ---- many patches: whole ones, and ones with something wrong -----------
    // (read under the sanitizers; where the Rust decoder is linked, each is
    // one more comparison of the two)
    {
        Dice dice{ 0x9E3779B97F4A7C15ull };
        int whole = 0;
        for (int round = 0; round < 6000; ++round) {
            const QByteArray old = dice.bytes(qsizetype(dice.below(40)));
            const qint64 size = qint64(dice.below(60));
            QByteArray control;
            qint64 left = size, diffSize = 0, extraSize = 0;
            int count = 0;
            qint64 wild = 0;
            const int wrongAt = round % 8 == 5 ? int(dice.below(6)) : -1;
            while (left > 0 && count < 6) {
                qint64 x = qint64(dice.below(quint64(left) + 1));
                qint64 y = qint64(dice.below(quint64(left - x) + 1));
                qint64 z = qint64(dice.below(21)) - 10;
                left -= x + y;
                diffSize += x;
                extraSize += y;
                if (count == wrongAt) {
                    static const qint64 wilds[] = { most, least, -1, most - 7, qint64(1) << 40 };
                    wild = wilds[dice.below(5)];
                    switch (dice.below(3)) {
                    case 0: x = wild; break;
                    case 1: y = wild; break;
                    default: z = wild; break;
                    }
                }
                control += triples({ { x, y, z } });
                ++count;
            }
            if (left > 0) {
                control += triples({ { left, 0, 0 } });
                diffSize += left;
            }
            if (round % 8 == 1 && diffSize > 0)
                --diffSize;
            if (round % 8 == 3 && extraSize > 0)
                --extraSize;
            const QByteArray diff = dice.bytes(qsizetype(diffSize)), extra = dice.bytes(qsizetype(extraSize));
            if (decoded(old, control, diff, extra, size))
                ++whole;
            // a cut of each part, and a changed byte of the control block
            if (round % 16 == 0) {
                for (qsizetype cut = 0; cut < control.size(); cut += 5)
                    (void)decoded(old, control.left(cut), diff, extra, size);
                for (qsizetype at = 0; at < control.size(); at += 3) {
                    QByteArray changed = control;
                    changed[at] = char(dice.next());
                    (void)decoded(old, changed, diff, extra, size);
                }
                if (!diff.isEmpty())
                    (void)decoded(old, control, diff.left(diff.size() - 1), extra, size);
                if (!extra.isEmpty())
                    (void)decoded(old, control, diff, extra.left(extra.size() - 1), size);
                (void)decoded(old, control, diff, extra, size + 1);
                (void)decoded(old, control, diff, extra, size ? size - 1 : 1);
            }
        }
        // (the rounds must not all be refusals, nor all whole files)
        CHECK(whole > 3000 && whole < 5900);
    }

    // ---- as the updater asks for a patched file -------------------------------
    // (a first decoder, where there is one, and the C++ one behind it when
    // the first refuses or makes another file than the delta names)
    {
        const QByteArray old("hello world"), control = triples({ { 5, 3, 1 }, { 5, 0, 0 } });
        const QByteArray diff("\0\0\0\0\0\1\1\1\1\1", 10), extra("XYZ"), want("helloXYZxpsme");
        const QString named = sha256Hex(want);
        CHECK(sha256Hex("abc") == QLatin1String("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
        QByteArray out;
        QString digest;
        bool fellBack = true;
        // no first decoder: the C++ one alone, its file's checksum not taken
        CHECK(patchedBy(nullptr, old, control, diff, extra, 13, named, out, digest, fellBack));
        CHECK(out == want && digest.isEmpty() && !fellBack);
        // a first decoder that makes the file the delta names: kept, with
        // the checksum it was checked by
        digest.clear();
        fellBack = true;
        out.clear();
        CHECK(patchedBy(bspatch, old, control, diff, extra, 13, named, out, digest, fellBack));
        CHECK(out == want && digest == named && !fellBack);
        // a first decoder that refuses, that makes other bytes, or a file of
        // another size: the C++ one's file, and the word that it was used
        for (Decoder wrong : { Decoder(refuses), Decoder(otherBytes), Decoder(otherSize) }) {
            digest = QStringLiteral("stale");
            fellBack = false;
            out.clear();
            CHECK(patchedBy(wrong, old, control, diff, extra, 13, named, out, digest, fellBack));
            CHECK(out == want);
            CHECK(fellBack);
            CHECK(digest.isEmpty());
        }
        // a first decoder whose file is the one the delta names but for its
        // size: not kept (the name is of 14 bytes, the file asked for has 13)
        fellBack = false;
        digest = QStringLiteral("stale");
        CHECK(patchedBy(otherSize, old, control, diff, extra, 13, sha256Hex(QByteArray(14, 'x')), out, digest, fellBack));
        CHECK(out == want && fellBack && digest.isEmpty());
        // a delta that names another file than its patch makes: the C++
        // one's file all the same, for the caller's check to refuse
        fellBack = false;
        digest = QStringLiteral("stale");
        CHECK(patchedBy(bspatch, old, control, diff, extra, 13, sha256Hex("another file"), out, digest, fellBack));
        CHECK(out == want && fellBack && digest.isEmpty());
        // a patch no decoder makes whole
        for (Decoder first : { Decoder(nullptr), Decoder(bspatch), Decoder(refuses), Decoder(otherBytes) }) {
            fellBack = false;
            CHECK(!patchedBy(first, old, control, diff, extra, 12, named, out, digest, fellBack));
            CHECK(fellBack == (first != nullptr));
        }
        // the updater's own: the Rust decoder first where it is linked
        digest.clear();
        fellBack = true;
        out.clear();
        CHECK(RedesignDelta::patched(old, control, diff, extra, 13, named, out, digest, fellBack));
        CHECK(out == want && !fellBack);
#ifdef HAVE_REDESIGN_BYTES
        CHECK(digest == named);
#else
        CHECK(digest.isEmpty());
#endif
        CHECK(!RedesignDelta::patched(old, control, diff, extra, 12, named, out, digest, fellBack));
    }

    // ---- the blocks of a delta (qCompress: four bytes of size, then zlib) ---
    {
        const QByteArray text("the block of a delta, the block of a delta, the block of a delta");
        const QByteArray packed = qCompress(text);
        const QByteArray blobs = QByteArray("ab") + packed + QByteArray("yz");
        CHECK(block(blobs.constData(), blobs.size(), 2, packed.size()) == text);
        // an offset or a length that is not in the delta
        CHECK(block(blobs.constData(), blobs.size(), -1, packed.size()).isEmpty());
        CHECK(block(blobs.constData(), blobs.size(), blobs.size() + 1, 4).isEmpty());
        CHECK(block(blobs.constData(), blobs.size(), 2, blobs.size() - 1).isEmpty());
        CHECK(block(blobs.constData(), blobs.size(), 2, 3).isEmpty());
        CHECK(block(blobs.constData(), blobs.size(), 2, -8).isEmpty());
        CHECK(block(blobs.constData(), blobs.size(), most, most).isEmpty());
        CHECK(block(blobs.constData(), blobs.size(), 2, most).isEmpty());
        // a block cut short
        CHECK(block(blobs.constData(), blobs.size(), 2, packed.size() - 3).isEmpty());
        // a block that says it unfolds to more than the largest file
        QByteArray large = packed;
        qToBigEndian<quint32>(quint32(largestFile) + 1, large.data());
        CHECK(block(large.constData(), large.size(), 0, large.size()).isEmpty());
    }

    std::printf("update-delta: %d patches, each against the rules written the long way\n", patches);
    CHECK(patches > 6000);
#ifdef HAVE_REDESIGN_BYTES
    std::printf("update-delta: the Rust decoder compared with the C++ one on %d of them\n", compared);
    CHECK(compared == patches);
#else
    std::printf("update-delta: built without the Rust library, the C++ decoder alone\n");
#endif
    std::printf("update-delta: %d checks, %d failed\n", checks, failures);
    return failures ? 1 : 0;
}
