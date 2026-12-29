/* Copyright (C) 2026 VLC authors and VideoLAN. GPL version 2 or later.
 *
 * The looks of the app's icon: what logo-icons.c takes and refuses, and the
 * icon it draws. Windows only; no shortcut is touched, and of the registry
 * one made-up type of this user, written and taken away again.
 *   gcc -municode -O1 -Wall -static extras/juxtopposed/updater/logo-icons-test.c -o t.exe \
 *       -ladvapi32 -lshell32 -lole32 -luuid -lwindowscodecs
 *   t.exe share/icons/vlc.ico out.ico
 */
#include "logo-icons.c"
#include <stdio.h>

static int failed;
#define CHECK(condition) do { if (!(condition)) { printf("FAIL line %d: %s\n", __LINE__, #condition); ++failed; } } while (0)

/* One pixel, twice from the same place in the file; and a file cut short */
static void odd_files(const wchar_t *to, const look_t *look)
{
    uint8_t ico_file[6 + 2 * 16 + 48] = { 0, 0, 1, 0, 2, 0 };
    for (int i = 0; i < 2; ++i) {
        uint8_t *entry = ico_file + 6 + 16 * i;
        entry[0] = entry[1] = 1;
        wr32(entry + 8, 48);
        wr32(entry + 12, 6 + 2 * 16);
    }
    uint8_t *dib = ico_file + 6 + 2 * 16;
    wr32(dib, 40);
    wr32(dib + 4, 1);
    wr32(dib + 8, 2);
    dib[12] = 1;
    dib[14] = 32;
    for (int cut = 0; cut < 2; ++cut) {
        FILE *f = _wfopen(to, L"wb");
        if (!f) {
            ++failed;
            return;
        }
        fwrite(ico_file, 1, sizeof(ico_file) - cut, f);
        fclose(f);
        wchar_t out[LONG_PATH];
        CHECK(put(out, to, L".out", L""));
        CHECK(make_ico(to, out, look) == !cut);
        DeleteFileW(out);
    }
}

/* The small icon on a thumbnail (TypeOverlay): named with the color, taken
 * away with it, and never over someone's own */
#define TEST_TYPE PROGID L".zzlogotest"
#define TEST_KEY L"Software\\Classes\\" TEST_TYPE
#define OTHER_KEY L"Software\\Classes\\" PROGID L".zzlogoother"
static void thumbnail_icon(void)
{
    wchar_t now[LONG_PATH];
    wcscpy(exe, L"C:\\made up\\vlc.exe");
    wcscpy(icons, L"C:\\made up\\Icons");
    RegDeleteTreeW(HKEY_CURRENT_USER, TEST_KEY);
    CHECK(set_text(HKEY_CURRENT_USER, TEST_KEY, NULL, L"made up"));

    wcscpy(ico, L"C:\\made up\\Icons\\logo-6366f1.ico");
    type_overlay(TEST_TYPE);
    CHECK(get_text(HKEY_CURRENT_USER, TEST_KEY, L"TypeOverlay", now)
          && !wcscmp(now, L"\"C:\\made up\\Icons\\logo-6366f1.ico\",0"));
    wcscpy(ico, L"C:\\made up\\Icons\\tile-ffffff-6366f1-r64.ico");
    type_overlay(TEST_TYPE); /* another color: over our own */
    CHECK(get_text(HKEY_CURRENT_USER, TEST_KEY, L"TypeOverlay", now) && wcsstr(now, L"tile-ffffff"));
    *ico = 0;
    type_overlay(TEST_TYPE); /* vlc.exe's own again: nothing named */
    CHECK(!get_text(HKEY_CURRENT_USER, TEST_KEY, L"TypeOverlay", now));
    type_overlay(TEST_TYPE); /* and nothing to take away */
    CHECK(!get_text(HKEY_CURRENT_USER, TEST_KEY, L"TypeOverlay", now));

    static const wchar_t *const own[] = { L"C:\\Windows\\explorer.exe,0", L"" };
    for (int i = 0; i < 2; ++i) {
        CHECK(set_text(HKEY_CURRENT_USER, TEST_KEY, L"TypeOverlay", own[i]));
        wcscpy(ico, L"C:\\made up\\Icons\\logo-6366f1.ico");
        type_overlay(TEST_TYPE);
        CHECK(get_text(HKEY_CURRENT_USER, TEST_KEY, L"TypeOverlay", now) && !wcscmp(now, own[i]));
        *ico = 0;
        type_overlay(TEST_TYPE);
        CHECK(get_text(HKEY_CURRENT_USER, TEST_KEY, L"TypeOverlay", now) && !wcscmp(now, own[i]));
    }
    /* through the list of the types: only a type that opens in this copy */
    RegDeleteTreeW(HKEY_CURRENT_USER, OTHER_KEY);
    RegDeleteKeyValueW(HKEY_CURRENT_USER, TEST_KEY, L"TypeOverlay");
    CHECK(set_text(HKEY_CURRENT_USER, TEST_KEY L"\\shell\\open\\command", NULL, L"\"C:\\made up\\vlc.exe\" \"%1\""));
    CHECK(set_text(HKEY_CURRENT_USER, OTHER_KEY L"\\shell\\open\\command", NULL, L"\"C:\\another\\vlc.exe\" \"%1\""));
    wcscpy(ico, L"C:\\made up\\Icons\\logo-6366f1.ico");
    file_types(HKEY_CURRENT_USER);
    CHECK(get_text(HKEY_CURRENT_USER, TEST_KEY, L"TypeOverlay", now) && wcsstr(now, L"logo-6366f1"));
    CHECK(!get_text(HKEY_CURRENT_USER, OTHER_KEY, L"TypeOverlay", now));
    *ico = 0;
    RegDeleteTreeW(HKEY_CURRENT_USER, OTHER_KEY);
    RegDeleteTreeW(HKEY_CURRENT_USER, TEST_KEY);
    *exe = *icons = 0;
}

int wmain(int argc, wchar_t **argv)
{
    look_t look;
    CHECK(read_look(L"6366f1", &look) && !look.shape);
    CHECK(read_look(L"ffffff-6366f1-c50", &look) && look.shape == L'c' && look.size == 50
          && look.back == 0x6366f1 && look.radius == 22 && !look.gradient && !look.border);
    /* the corners, a second color and a frame (theme-logo.cpp holds the
     * reader against the text the app writes, on every system) */
    CHECK(read_look(L"ffffff-6366f1-r60-q40-gff0000359-f19191912", &look) && look.radius == 40 && look.gradient
          && look.to == 0xff0000 && look.angle == 359 && look.frame == 0x191919 && look.border == 12);
    static const wchar_t *const bad[] = { L"", L"6366F1", L"6366f", L"ffffff-6366f1-x50", L"ffffff-6366f1-c39",
        L"ffffff-6366f1-c86", L"ffffff\\6366f1-c50", L"ffffff-..\\..\\-c50", L"ffffff-6366f1-c50 ", L"ffffff-6366f1-c5",
        L"ffffff-6366f1-r50-q51", L"ffffff-6366f1-c50-q30", L"ffffff-6366f1-r50-gff0000360", L"ffffff-6366f1-r50-f19191900",
        L"ffffff-6366f1-r50-f19191913", L"ffffff-6366f1-r50-f19191904-q30", L"ffffff-6366f1-r50-q30\\..",
        L"ffffff-6366f1-r60-q40-gff0000359-f19191912-q40" };
    for (size_t i = 0; i < sizeof(bad) / sizeof(*bad); ++i)
        CHECK(!read_look(bad[i], &look));
    if (argc < 3)
        return 2;
    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    CHECK(read_look(L"ffffff-6366f1-r64", &look));
    CHECK(make_ico(argv[1], argv[2], &look));
    uint32_t size;
    uint8_t *ico_file = read_all(argv[2], &size);
    CHECK(ico_file != NULL);
    for (int i = 0; ico_file && i < ico_file[4]; ++i) {
        const uint8_t *dib = ico_file + rd32(ico_file + 6 + 16 * i + 12);
        const uint32_t w = rd32(dib + 4);
        const uint8_t *corner = dib + 40, *side = dib + 40 + (w * (w / 2) + 0) * 4;
        CHECK(corner[3] < 200);                                 /* a round corner */
        CHECK(side[3] > 200 && side[0] == 0xf1 && side[2] == 0x63); /* the background's edge */
        int logo = 0;
        for (uint32_t p = 0; p < w * w; ++p)
            logo += dib[40 + p * 4] > 0xf8;
        CHECK(logo > (int)(w * w / 12));
    }
    free(ico_file);
    /* a frame around a second color: the frame's color at the edge, the two
     * colors of the background inside it, above and below (the rows bottom up) */
    CHECK(read_look(L"ffffff-000000-s40-gff0000180-f00ff0010", &look));
    CHECK(make_ico(argv[1], argv[2], &look));
    ico_file = read_all(argv[2], &size);
    CHECK(ico_file != NULL);
    for (int i = 0; ico_file && i < ico_file[4]; ++i) {
        const uint8_t *dib = ico_file + rd32(ico_file + 6 + 16 * i + 12);
        const uint32_t w = rd32(dib + 4), in = w / 5;
        const uint8_t *edge = dib + 40 + (w * (w / 2) + 0) * 4;
        const uint8_t *low = dib + 40 + (w * in + w / 2) * 4, *high = dib + 40 + (w * (w - 1 - in) + w / 2) * 4;
        CHECK(edge[3] == 255 && edge[0] == 0 && edge[1] == 0xff && edge[2] == 0);
        CHECK(low[3] == 255 && low[1] == 0 && low[2] > 0x90);    /* towards the second color, below */
        CHECK(high[3] == 255 && high[1] == 0 && high[2] < 0x70); /* from the first one, above */
    }
    free(ico_file);
    odd_files(argv[2], &look);
    thumbnail_icon();
    printf("logo-icons: %d failed\n", failed);
    return failed != 0;
}
