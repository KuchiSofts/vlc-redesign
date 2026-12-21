/* Copyright (C) 2026 VLC authors and VideoLAN. GPL version 2 or later.
 *
 * The Rust decoder of a small update's patches (rd_bspatch of redesign-bytes)
 * as it is built for Windows, run on Windows: the unit and fuzz tests link
 * the library built for Linux. Every patch of a published .vrdelta, whose
 * parts release/delta-parts.py unpacked, is applied and compared with the
 * file of the release it makes; then the small cases and the patches that
 * must be refused. No Qt: nothing but the library and the C library.
 *
 *   python extras/juxtopposed/release/delta-parts.py <the .vrdelta> parts
 *   (in extras/juxtopposed/rust/redesign-bytes, in the Windows build image)
 *   RUSTUP_TOOLCHAIN=stable cargo build --release --offline --locked --target x86_64-pc-windows-gnu
 *   x86_64-w64-mingw32-gcc -O2 -Wall -Wextra -static -Iextras/juxtopposed/rust/redesign-bytes \
 *       extras/juxtopposed/update-delta-windows.c \
 *       <target>/x86_64-pc-windows-gnu/release/libredesign_bytes.a -o update-delta-windows.exe
 *   (on Windows)
 *   update-delta-windows.exe parts <folder of the old version> <folder of the new version>
 */
#include "redesign_bytes.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static unsigned char *read_file(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    if (!f)
        return NULL;
    fseek(f, 0, SEEK_END);
    const long long length = _ftelli64(f);
    fseek(f, 0, SEEK_SET);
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

static void expect(const char *what, bool got, bool want)
{
    if (got != want) {
        printf("FAIL: %s (got %d)\n", what, (int)got);
        ++failures;
    }
}

int main(int argc, char **argv)
{
    if (argc != 4) {
        fprintf(stderr, "usage: update-delta-windows <parts> <old folder> <new folder>\n");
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
