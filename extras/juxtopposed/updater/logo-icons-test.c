/* Copyright (C) 2026 VLC authors and VideoLAN. GPL version 2 or later.
 *
 * The looks of the app's icon: what logo-icons.c takes and refuses, and the
 * icon it draws. Windows only; no registry and no shortcut is touched.
 *   gcc -municode -O1 -Wall -static extras/juxtopposed/updater/logo-icons-test.c -o t.exe \
 *       -ladvapi32 -lshell32 -lole32 -luuid -lwindowscodecs
 *   t.exe share/icons/vlc.ico out.ico
 */
#include "logo-icons.c"
#include <stdio.h>

static int failed;
#define CHECK(condition) do { if (!(condition)) { printf("FAIL line %d: %s\n", __LINE__, #condition); ++failed; } } while (0)

int wmain(int argc, wchar_t **argv)
{
    look_t look;
    CHECK(read_look(L"6366f1", &look) && !look.shape);
    CHECK(read_look(L"ffffff-6366f1-c50", &look) && look.shape == L'c' && look.size == 50
          && look.back == RGB(0x63, 0x66, 0xf1));
    static const wchar_t *const bad[] = { L"", L"6366F1", L"6366f", L"ffffff-6366f1-x50", L"ffffff-6366f1-c39",
        L"ffffff-6366f1-c86", L"ffffff\\6366f1-c50", L"ffffff-..\\..\\-c50", L"ffffff-6366f1-c50 ", L"ffffff-6366f1-c5" };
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
    printf("logo-icons: %d failed\n", failed);
    return failed != 0;
}
