/* Copyright (C) 2026 VLC authors and VideoLAN. GPL version 2 or later.
 *
 * The Rust decoder of a small update's patches (rd_bspatch of redesign-bytes)
 * as it is built for a package's own system, run there: the unit and fuzz
 * tests link the library built for Linux x86_64. Windows (x64, ARM64) and
 * macOS (Apple silicon, Intel). Every patch of a published .vrdelta, whose
 * parts release/delta-parts.py unpacked, is applied and compared with the
 * file of the release it makes; then the small cases and the patches that
 * must be refused. No Qt: nothing but the library and the C library.
 *
 *   python extras/juxtopposed/release/delta-parts.py <the .vrdelta> parts
 *   (in extras/juxtopposed/rust/redesign-bytes, in the Windows build image)
 *   RUSTUP_TOOLCHAIN=stable cargo build --release --offline --locked --target x86_64-pc-windows-gnu
 *   x86_64-w64-mingw32-gcc -O2 -Wall -Wextra -static -Iextras/juxtopposed/rust/redesign-bytes \
 *       extras/juxtopposed/update-delta-native.c \
 *       <target>/x86_64-pc-windows-gnu/release/libredesign_bytes.a -o update-delta-native.exe
 *   (on Windows)
 *   update-delta-native.exe parts <folder of the old version> <folder of the new version>
 *
 * With --self it needs no files: patches made here, whose new file is known
 * before the decoder runs, then the small cases. The CI runs it so on the
 * ARM64 Windows runner and on both Mac runners, where no other test of the
 * library runs:
 *   cc -O2 -Wall -Wextra -Werror -Iextras/juxtopposed/rust/redesign-bytes \
 *       extras/juxtopposed/update-delta-native.c <target>/release/libredesign_bytes.a -o update-delta-native
 *   ./update-delta-native --self
 */
#include "redesign_bytes.h"

#include <inttypes.h>
#include <stdio.h>
#ifndef _WIN32
# include <sys/types.h>
#endif
#include <stdlib.h>
#include <string.h>
#include <time.h>

static unsigned char *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
#ifdef _WIN32
    _fseeki64(f, 0, SEEK_END);
    const long long length = _ftelli64(f);
    _fseeki64(f, 0, SEEK_SET);
#else
    fseeko(f, 0, SEEK_END);
    const long long length = (long long)ftello(f);
    fseeko(f, 0, SEEK_SET);
#endif
    unsigned char *data = malloc(length > 0 ? (size_t)length : 1);
    if (!data || fread(data, 1, (size_t)length, f) != (size_t)length) {
        fclose(f);
        free(data);
        return NULL;
    }
    fclose(f);
    *size = (size_t)length;
    return data;
}

static void put64(unsigned char *at, int64_t value)
{
    for (int i = 0; i < 8; ++i)
        at[i] = (unsigned char)((uint64_t)value >> (8 * i));
}

/* A control block of count triples */
static size_t triples(unsigned char *control, int count, const int64_t numbers[])
{
    for (int i = 0; i < count * 3; ++i)
        put64(control + 8 * i, numbers[i]);
    return (size_t)count * 24;
}

static int failures = 0;

/* Numbers that repeat from run to run (xorshift) */
static uint64_t dice_state = 0x9E3779B97F4A7C15ull;
static uint64_t dice(uint64_t limit)
{
    dice_state ^= dice_state << 13;
    dice_state ^= dice_state >> 7;
    dice_state ^= dice_state << 17;
    return limit ? dice_state % limit : dice_state;
}

/* Patches made here: a new file of random bytes, an old one, and triples
 * that make the first from the second (the difference taken against the
 * old file's bytes, 0 where it has none), so the decoder's file is known
 * before it runs. Some read before the old file's start or past its end. */
static int made_patches(int rounds, int cap)
{
    enum { MOST = 4096 };
    static unsigned char old[MOST], want[MOST], out[MOST + 1], diff[MOST], extra[MOST], control[24 * 64];
    int wrong = 0;
    for (int round = 0; round < rounds; ++round) {
        const size_t old_size = (size_t)dice(MOST), size = (size_t)dice(MOST);
        for (size_t i = 0; i < old_size; ++i)
            old[i] = (unsigned char)dice(256);
        for (size_t i = 0; i < size; ++i)
            want[i] = (unsigned char)dice(256);
        size_t n = 0, d = 0, e = 0, at = 0;
        int count = 0;
        int64_t old_pos = 0;
        while (at < size && count < cap) {
            const int64_t x = (int64_t)dice(size - at + 1);
            const int64_t y = (int64_t)dice(size - at - (size_t)x + 1);
            for (int64_t k = 0; k < x; ++k) {
                const int64_t o = old_pos + k;
                const unsigned char base = o >= 0 && (uint64_t)o < old_size ? old[o] : 0;
                diff[d++] = (unsigned char)(want[at + (size_t)k] - base);
            }
            at += (size_t)x;
            for (int64_t k = 0; k < y; ++k)
                extra[e++] = want[at + (size_t)k];
            at += (size_t)y;
            const int64_t z = (int64_t)dice(2 * (uint64_t)old_size + 64) - (int64_t)old_size - 32;
            const int64_t numbers[3] = { x, y, z };
            n += triples(control + n, 1, numbers);
            old_pos += x + z;
            ++count;
        }
        if (at < size) {
            const int64_t x = (int64_t)(size - at);
            for (int64_t k = 0; k < x; ++k) {
                const int64_t o = old_pos + k;
                const unsigned char base = o >= 0 && (uint64_t)o < old_size ? old[o] : 0;
                diff[d++] = (unsigned char)(want[at + (size_t)k] - base);
            }
            const int64_t numbers[3] = { x, 0, 0 };
            n += triples(control + n, 1, numbers);
        }
        memset(out, 0xAA, size);
        if (!rd_bspatch(old, old_size, control, n, diff, d, extra, e, out, size) || memcmp(out, want, size) != 0) {
            printf("FAIL: made patch %d gives another file\n", round);
            ++wrong;
        }
        /* one byte less room, one more, and each part cut by a byte: refused */
        if (size > 0 && rd_bspatch(old, old_size, control, n, diff, d, extra, e, out, size - 1))
            ++wrong, printf("FAIL: made patch %d fills a room one byte short\n", round);
        if (rd_bspatch(old, old_size, control, n, diff, d, extra, e, out, size + 1))
            ++wrong, printf("FAIL: made patch %d fills a room one byte too large\n", round);
        if (n > 0 && rd_bspatch(old, old_size, control, n - 1, diff, d, extra, e, out, size))
            ++wrong, printf("FAIL: made patch %d with its control block cut\n", round);
        /* (its last triple left out: the file is not filled, as no triple is empty) */
        if (n >= 24 && rd_bspatch(old, old_size, control, n - 24, diff, d, extra, e, out, size))
            ++wrong, printf("FAIL: made patch %d without its last triple\n", round);
        if (d > 0 && rd_bspatch(old, old_size, control, n, diff, d - 1, extra, e, out, size))
            ++wrong, printf("FAIL: made patch %d with its difference cut\n", round);
        if (e > 0 && rd_bspatch(old, old_size, control, n, diff, d, extra, e - 1, out, size))
            ++wrong, printf("FAIL: made patch %d with its extra cut\n", round);
    }
    printf("%d patches made here (at most %d triples before the last), %d wrong\n", rounds, cap, wrong);
    return wrong;
}

static void expect(const char *what, bool got, bool want)
{
    if (got != want) {
        printf("FAIL: %s (got %d)\n", what, (int)got);
        ++failures;
    }
}

static int small_cases(int wrong, int patches);

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--self") == 0) {
        /* (a few triples at most: the last one fills what is left) */
        const int wrong = made_patches(3000, 63) + made_patches(1000, 2);
        return small_cases(wrong, 1);
    }
    if (argc != 4) {
        fprintf(stderr, "usage: update-delta-native <parts> <old folder> <new folder>\n"
                        "       update-delta-native --self\n");
        return 2;
    }
    char path[2048], line[2048];
    snprintf(path, sizeof path, "%s/manifest.txt", argv[1]);
    FILE *manifest = fopen(path, "r");
    if (!manifest) {
        fprintf(stderr, "no manifest in %s\n", argv[1]);
        return 2;
    }

    int patches = 0, wrong = 0;
    unsigned long long bytes = 0;
    double seconds = 0;
    while (fgets(line, sizeof line, manifest)) {
        line[strcspn(line, "\r\n")] = 0;
        char *tab1 = strchr(line, '\t'), *tab2 = tab1 ? strchr(tab1 + 1, '\t') : NULL;
        if (!tab2)
            continue;
        const int number = atoi(line);
        const size_t size = (size_t)strtoull(tab1 + 1, NULL, 10);
        const char *file = tab2 + 1;

        size_t old_size = 0, new_size = 0, control_size = 0, diff_size = 0, extra_size = 0;
        snprintf(path, sizeof path, "%s/%s", argv[2], file);
        unsigned char *old = read_file(path, &old_size);
        snprintf(path, sizeof path, "%s/%s", argv[3], file);
        unsigned char *want = read_file(path, &new_size);
        snprintf(path, sizeof path, "%s/%d.control", argv[1], number);
        unsigned char *control = read_file(path, &control_size);
        snprintf(path, sizeof path, "%s/%d.diff", argv[1], number);
        unsigned char *diff = read_file(path, &diff_size);
        snprintf(path, sizeof path, "%s/%d.extra", argv[1], number);
        unsigned char *extra = read_file(path, &extra_size);
        /* (0xAA: a byte the decoder never wrote would show) */
        unsigned char *out = malloc(size + 1);
        ++patches;
        if (!old || !want || !control || !diff || !extra || !out) {
            printf("FAIL %s: a file of it can't be read\n", file);
            ++wrong;
        } else {
            memset(out, 0xAA, size);
            const clock_t began = clock();
            const bool whole = rd_bspatch(old, old_size, control, control_size, diff, diff_size, extra, extra_size, out, size);
            seconds += (double)(clock() - began) / CLOCKS_PER_SEC;
            if (!whole || new_size != size || memcmp(out, want, size) != 0) {
                printf("FAIL %s: another file than the release's (whole %d, %zu bytes wanted, %zu in the release)\n",
                       file, (int)whole, size, new_size);
                ++wrong;
            }
            bytes += size;
            /* the same patch, one byte short of room, and one too many: refused */
            if (size > 0 && rd_bspatch(old, old_size, control, control_size, diff, diff_size, extra, extra_size, out, size - 1)) {
                printf("FAIL %s: filled a room one byte short\n", file);
                ++wrong;
            }
            if (rd_bspatch(old, old_size, control, control_size, diff, diff_size, extra, extra_size, out, size + 1)) {
                printf("FAIL %s: filled a room one byte too large\n", file);
                ++wrong;
            }
        }
        free(old); free(want); free(control); free(diff); free(extra); free(out);
    }
    fclose(manifest);
    printf("%d patches, %.1f MB of new files, %d wrong, %.0f ms in the decoder\n", patches, bytes / 1048576.0, wrong,
           seconds * 1000);

    return small_cases(wrong, patches);
}

static int small_cases(int wrong, int patches)
{
    /* ---- what must be refused, and the small cases, on this object code ---- */
    unsigned char control[72], out[16];
    const unsigned char zeros[16] = { 0 };
    const unsigned char *old8 = (const unsigned char *)"abcdefgh";
    const int64_t most = INT64_MAX;
    size_t n;

    n = triples(control, 2, (const int64_t[]){ 5, 3, 1, 5, 0, 0 });
    const unsigned char diff10[10] = { 0, 0, 0, 0, 0, 1, 1, 1, 1, 1 };
    unsigned char hello[13];
    expect("hello world", rd_bspatch((const unsigned char *)"hello world", 11, control, n, diff10, 10,
                                     (const unsigned char *)"XYZ", 3, hello, 13), true);
    expect("hello world: its bytes", memcmp(hello, "helloXYZxpsme", 13) == 0, true);

    n = triples(control, 2, (const int64_t[]){ 0, 0, -2, 6, 0, 0 });
    const unsigned char diff6[6] = { 1, 2, 3, 4, 5, 6 };
    expect("before and past the old file", rd_bspatch((const unsigned char *)"AB", 2, control, n, diff6, 6, NULL, 0, out, 6), true);
    expect("before and past the old file: its bytes", memcmp(out, "\1\2" "DF" "\5\6", 6) == 0, true);

    expect("nothing at all", rd_bspatch(NULL, 0, NULL, 0, NULL, 0, NULL, 0, NULL, 0), true);
    expect("a null old file with a count", rd_bspatch(NULL, 2, control, n, diff6, 6, NULL, 0, out, 6), false);

    /* the two shapes that wrote past the end before 9aad12ac940 */
    n = triples(control, 2, (const int64_t[]){ 0, 4, 0, 0, most - 3, 0 });
    expect("an extra count that wraps round", rd_bspatch(old8, 8, control, n, zeros, 16, zeros, 16, out, 8), false);
    n = triples(control, 2, (const int64_t[]){ 4, 0, -4, most - 3, 0, 0 });
    expect("a difference count that wraps round", rd_bspatch(old8, 8, control, n, zeros, 16, zeros, 16, out, 8), false);
    n = triples(control, 1, (const int64_t[]){ most, most, 0 });
    expect("two counts as large as a number goes", rd_bspatch(old8, 8, control, n, zeros, 16, zeros, 16, out, 8), false);
    n = triples(control, 1, (const int64_t[]){ -1, 0, 0 });
    expect("a negative count", rd_bspatch(old8, 8, control, n, zeros, 16, zeros, 16, out, 4), false);
    n = triples(control, 1, (const int64_t[]){ INT64_MIN, 0, 0 });
    expect("the most negative count", rd_bspatch(old8, 8, control, n, zeros, 16, zeros, 16, out, 4), false);
    n = triples(control, 3, (const int64_t[]){ 0, 0, most, 1, 0, 0, 1, 0, 0 });
    expect("a place past what a number holds", rd_bspatch(old8, 2, control, n, zeros, 16, NULL, 0, out, 2), false);
    n = triples(control, 3, (const int64_t[]){ 0, 0, most, 0, 0, -most, 2, 0, 0 });
    expect("as far as a number goes, and back", rd_bspatch(old8, 2, control, n, zeros, 16, NULL, 0, out, 2), true);
    expect("as far as a number goes, and back: its bytes", memcmp(out, "ab", 2) == 0, true);
    n = triples(control, 1, (const int64_t[]){ 1, 0, 0 });
    expect("a control block that is not whole triples", rd_bspatch(old8, 1, control, n - 1, zeros, 16, NULL, 0, out, 1), false);
    n = triples(control, 1, (const int64_t[]){ 3, 0, 0 });
    expect("a file the triples do not fill", rd_bspatch(old8, 4, control, n, zeros, 16, NULL, 0, out, 4), false);

    printf("%d of the small cases failed\n", failures);
    return wrong || failures || patches == 0 ? 1 : 0;
}
