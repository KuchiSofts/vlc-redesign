/*****************************************************************************
 * logo-icons.c: the logo's color in Windows' own icons of VLC Redesign
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/

/*
 * A theme can give the logo a color (--logo, issue #397). The files VLC
 * Redesign opens (their icon, and the small one Windows draws on the corner
 * of a thumbnail), its shortcuts and its taskbar pin show it too:
 *
 *   vlc-redesign-update.exe --icons [<look>|default [--ask]]
 *       <look>: rrggbb, the logo's color; or rrggbb-rrggbb-<shape><size>,
 *       on a background of the second color, a circle (c), a rounded square
 *       (r) or a square (s), the logo 40 to 85 percent of it. The window's
 *       icon is drawn alike (ImageHelper::loadLogoIcon).
 *       for this user. Without a look: the last one again (Setup, which
 *       writes the shortcuts and the file types anew). Exit code 10: done,
 *       but shortcuts of all users are left, which need an administrator
 *       (--ask: Windows asks for one)
 *   vlc-redesign-update.exe --icons-shared [<look>|default]
 *       those shortcuts, as an administrator. It takes a look and nothing
 *       else: no file or path of the user is read with those rights
 *
 * The icon is <app>\vlc.ico in the color, each size as the designer's (only
 * its color changes), in a file named after the color: Windows keeps the
 * icons it has shown by their path. vlc.exe itself is signed and stays as
 * it is. Only what points at this copy's vlc.exe is changed, and an icon the
 * user chose is left alone.
 */

#ifndef UNICODE
# define UNICODE
#endif
#ifndef _UNICODE
# define _UNICODE
#endif
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <initguid.h>
#include <ole2.h>
#include <shellapi.h>
#include <shlobj.h>
#include <knownfolders.h>
#include <shobjidl.h>
#include <wincodec.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

#include "logo-icons.h"

#define LONG_PATH 1024
#define STATE_KEY L"Software\\VLC Redesign\\Logo"
#define CAPABILITIES_KEY L"Software\\VLC Redesign\\Capabilities"
#define UNINSTALL_KEY \
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\{8F3C2A61-5B7E-4D9A-9C1E-6A2F0B4D7E15}_is1"
#define PROGID L"VLCRedesign"
#define LOOK_LENGTH 17 /* rrggbb-rrggbb-r64 */
#define MAX_ICO (8 * 1024 * 1024)

static wchar_t app[LONG_PATH], exe[LONG_PATH], icons[LONG_PATH];
/* the icon file of the color; empty: vlc.exe's own */
static wchar_t ico[LONG_PATH];

static BOOL put(wchar_t *out, const wchar_t *a, const wchar_t *b, const wchar_t *c)
{
    if (wcslen(a) + wcslen(b) + wcslen(c) >= LONG_PATH)
        return FALSE;
    wcscpy(out, a);
    wcscat(out, b);
    wcscat(out, c);
    return TRUE;
}

/* ---- The icon file ------------------------------------------------------ */

static uint32_t rd32(const uint8_t *p)
{
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

static void wr32(uint8_t *p, uint32_t v)
{
    p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24;
}

static void tint(uint8_t *bgra, size_t pixels, COLORREF color)
{
    for (; pixels--; bgra += 4)
        if (bgra[3]) {
            bgra[0] = GetBValue(color);
            bgra[1] = GetGValue(color);
            bgra[2] = GetRValue(color);
        }
}

/* A look, checked: nothing else reaches a file's name or the registry */
typedef struct { COLORREF logo, back; wchar_t shape; unsigned size; } look_t;

static BOOL read_color(const wchar_t *text, COLORREF *color)
{
    if (wcsspn(text, L"0123456789abcdef") < 6)
        return FALSE;
    wchar_t digits[7] = { 0 };
    memcpy(digits, text, 6 * sizeof(wchar_t));
    const unsigned long rgb = wcstoul(digits, NULL, 16);
    *color = RGB(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255);
    return TRUE;
}

static BOOL read_look(const wchar_t *text, look_t *look)
{
    const size_t n = wcslen(text);
    memset(look, 0, sizeof(*look));
    if ((n != 6 && n != LOOK_LENGTH) || !read_color(text, &look->logo))
        return FALSE;
    if (n == 6)
        return TRUE;
    look->shape = text[14];
    if (text[6] != L'-' || text[13] != L'-' || !read_color(text + 7, &look->back)
        || (look->shape != L'c' && look->shape != L'r' && look->shape != L's')
        || !iswdigit(text[15]) || !iswdigit(text[16]))
        return FALSE;
    look->size = (text[15] - L'0') * 10 + text[16] - L'0';
    return look->size >= 40 && look->size <= 85;
}

/* How much of a pixel the background covers, 0 to 1 (8 x 8 points of it) */
static double covered(const look_t *look, uint32_t w, uint32_t x, uint32_t y)
{
    const double half = w / 2., radius = look->shape == L'c' ? half : look->shape == L'r' ? w * .22 : 0;
    unsigned in = 0;
    for (unsigned i = 0; i < 64; ++i) {
        double dx = fabs(x + (i % 8 + .5) / 8 - half) - (half - radius);
        double dy = fabs(y + (i / 8 + .5) / 8 - half) - (half - radius);
        if (dx < 0) dx = 0;
        if (dy < 0) dy = 0;
        in += dx * dx + dy * dy <= radius * radius;
    }
    return in / 64.;
}

/* The logo's opacity in the box at x, y (of a side of step), in its largest
 * drawing: the mean over the box */
static double logo_at(const uint8_t *big, uint32_t side, double x, double y, double step)
{
    double sum = 0;
    const double right = x + step, top = y + step;
    for (int j = (int)floor(y); j < top; ++j)
        for (int i = (int)floor(x); i < right; ++i) {
            if (i < 0 || j < 0 || i >= (int)side || j >= (int)side)
                continue;
            const double wide = fmin(right, i + 1) - fmax(x, i), high = fmin(top, j + 1) - fmax(y, j);
            sum += wide * high * big[((size_t)j * side + i) * 4 + 3];
        }
    return sum / (step * step * 255);
}

/* One size of the icon: the background, the logo in its middle */
static void draw(uint8_t *bgra, uint32_t w, const uint8_t *big, uint32_t side, const look_t *look)
{
    const double step = side * 100. / (w * look->size), from = (side - w * step) / 2;
    const uint8_t back[3] = { GetBValue(look->back), GetGValue(look->back), GetRValue(look->back) };
    const uint8_t logo[3] = { GetBValue(look->logo), GetGValue(look->logo), GetRValue(look->logo) };
    for (uint32_t y = 0; y < w; ++y)
        for (uint32_t x = 0; x < w; ++x, bgra += 4) {
            const double a = logo_at(big, side, from + x * step, from + y * step, step);
            for (int k = 0; k < 3; ++k)
                bgra[k] = (uint8_t)(back[k] + (logo[k] - back[k]) * a + .5);
            bgra[3] = (uint8_t)(covered(look, w, x, y) * 255 + .5);
        }
}

/* A PNG of the icon (its 256 px) as the bitmap an icon holds; NULL: failed */
static uint8_t *png_to_dib(const uint8_t *png, uint32_t size, uint32_t *out_size)
{
    IWICImagingFactory *factory = NULL;
    IWICStream *stream = NULL;
    IWICBitmapDecoder *decoder = NULL;
    IWICBitmapFrameDecode *frame = NULL;
    IWICBitmapSource *source = NULL;
    uint8_t *dib = NULL;
    UINT w = 0, h = 0;
    if (SUCCEEDED(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER,
                                   &IID_IWICImagingFactory, (void **)&factory))
        && SUCCEEDED(IWICImagingFactory_CreateStream(factory, &stream))
        && SUCCEEDED(IWICStream_InitializeFromMemory(stream, (BYTE *)png, size))
        && SUCCEEDED(IWICImagingFactory_CreateDecoderFromStream(factory, (IStream *)stream, NULL,
                                                                WICDecodeMetadataCacheOnDemand, &decoder))
        && SUCCEEDED(IWICBitmapDecoder_GetFrame(decoder, 0, &frame))
        && SUCCEEDED(WICConvertBitmapSource(&GUID_WICPixelFormat32bppBGRA, (IWICBitmapSource *)frame, &source))
        && SUCCEEDED(IWICBitmapSource_GetSize(source, &w, &h)) && w && w <= 256 && h == w) {
        const uint32_t pixels = w * h * 4, mask = (w + 31) / 32 * 4 * h;
        uint8_t *top = malloc(pixels);
        dib = calloc(1, 40 + pixels + mask);
        if (top && dib && SUCCEEDED(IWICBitmapSource_CopyPixels(source, NULL, w * 4, pixels, top))) {
            wr32(dib, 40);
            wr32(dib + 4, w);
            wr32(dib + 8, h * 2);
            dib[12] = 1;
            dib[14] = 32;
            for (UINT y = 0; y < h; ++y) /* (bottom up) */
                memcpy(dib + 40 + (h - 1 - y) * w * 4, top + y * w * 4, w * 4);
            *out_size = 40 + pixels + mask;
        } else {
            free(dib);
            dib = NULL;
        }
        free(top);
    }
    if (source) IWICBitmapSource_Release(source);
    if (frame) IWICBitmapFrameDecode_Release(frame);
    if (decoder) IWICBitmapDecoder_Release(decoder);
    if (stream) IWICStream_Release(stream);
    if (factory) IWICImagingFactory_Release(factory);
    return dib;
}

static uint8_t *read_all(const wchar_t *path, uint32_t *size)
{
    uint8_t *data = NULL;
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return NULL;
    LARGE_INTEGER n;
    DWORD got = 0;
    if (GetFileSizeEx(f, &n) && n.QuadPart > 6 && n.QuadPart <= MAX_ICO
        && (data = malloc((size_t)n.QuadPart)) != NULL
        && !(ReadFile(f, data, (DWORD)n.QuadPart, &got, NULL) && got == (DWORD)n.QuadPart)) {
        free(data);
        data = NULL;
    }
    CloseHandle(f);
    *size = got;
    return data;
}

/* whole or not at all: beside it first, then in its place */
static BOOL write_all(const wchar_t *path, const uint8_t *data, uint32_t size)
{
    wchar_t part[LONG_PATH];
    if (!put(part, path, L".new", L""))
        return FALSE;
    /* (a new file of that name: never written through a link left there) */
    DeleteFileW(part);
    HANDLE f = CreateFileW(part, GENERIC_WRITE, 0, NULL, CREATE_NEW, FILE_FLAG_OPEN_REPARSE_POINT, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return FALSE;
    DWORD done = 0;
    const BOOL ok = WriteFile(f, data, size, &done, NULL) && done == size;
    if (CloseHandle(f) && ok && MoveFileExW(part, path, MOVEFILE_REPLACE_EXISTING))
        return TRUE;
    DeleteFileW(part);
    return FALSE;
}

/* <app>\vlc.ico in the look */
static BOOL make_ico(const wchar_t *from, const wchar_t *to, const look_t *look)
{
    uint32_t size = 0, end = 0, room = 0;
    uint8_t *in = read_all(from, &size), *out = NULL;
    const uint8_t *big = NULL;
    uint32_t side = 0;
    BOOL ok = FALSE;
    if (!in)
        return FALSE;
    const unsigned count = in[4] | in[5] << 8;
    if (rd32(in) != 0x00010000 || !count || count > 32 || size < 6 + 16 * count)
        goto end;
    /* (a PNG grows to 256 KB of bitmap: the only size stored so) */
    room = 6 + 16 * count + size + count * (40 + 256 * 256 * 4 + 32 * 256);
    out = calloc(1, room);
    if (!out)
        goto end;
    memcpy(out, in, 6 + 16 * count);
    end = 6 + 16 * count;
    for (unsigned i = 0; i < count; ++i) {
        uint8_t *entry = out + 6 + 16 * i;
        uint32_t bytes = rd32(entry + 8);
        const uint32_t at = rd32(entry + 12);
        if (at > size || bytes > size - at || bytes < 40)
            goto end;
        if (!memcmp(in + at, "\x89PNG", 4)) {
            uint8_t *dib = png_to_dib(in + at, bytes, &bytes);
            if (dib && bytes <= room - end)
                memcpy(out + end, dib, bytes);
            const BOOL drawn = dib != NULL;
            free(dib);
            if (!drawn || bytes > room - end)
                goto end;
        } else if (bytes <= room - end) /* (entries that overlap: more than the file) */
            memcpy(out + end, in + at, bytes);
        else
            goto end;
        uint8_t *dib = out + end;
        const uint32_t w = rd32(dib + 4), h = rd32(dib + 8) / 2;
        if (rd32(dib) != 40 || (dib[14] | dib[15] << 8) != 32 || !w || w > 256 || h != w
            || bytes < 40 + w * h * 4)
            goto end;
        if (look->shape) {
            if (w > side) {
                side = w;
                big = dib + 40;
            }
        } else
            tint(dib + 40, (size_t)w * h, look->logo);
        wr32(entry + 8, bytes);
        wr32(entry + 12, end);
        end += bytes;
    }
    if (look->shape) {
        /* (each size from the largest drawing: a copy, as it is drawn over) */
        uint8_t *copy = malloc((size_t)side * side * 4);
        if (!copy)
            goto end;
        memcpy(copy, big, (size_t)side * side * 4);
        for (unsigned i = 0; i < count; ++i) {
            const uint8_t *entry = out + 6 + 16 * i;
            uint8_t *dib = out + rd32(entry + 12);
            const uint32_t w = rd32(dib + 4), drawn = 40 + w * w * 4;
            draw(dib + 40, w, copy, side, look);
            /* (the old mask hides what was empty) */
            memset(dib + drawn, 0, rd32(entry + 8) - drawn);
        }
        free(copy);
    }
    ok = write_all(to, out, end);
end:
    free(out);
    free(in);
    return ok;
}

/* ---- The registry ------------------------------------------------------- */

static BOOL get_text(HKEY root, const wchar_t *key, const wchar_t *name, wchar_t *out)
{
    DWORD size = LONG_PATH * sizeof(wchar_t);
    return RegGetValueW(root, key, name, RRF_RT_REG_SZ, NULL, out, &size) == ERROR_SUCCESS;
}

static BOOL set_text(HKEY root, const wchar_t *key, const wchar_t *name, const wchar_t *text)
{
    return RegSetKeyValueW(root, key, name, REG_SZ, text, (DWORD)((wcslen(text) + 1) * sizeof(wchar_t)))
           == ERROR_SUCCESS;
}

/* what an icon of ours can say: vlc.exe's own, or a colored one */
static BOOL is_exe_icon(const wchar_t *text)
{
    const size_t n = wcslen(exe);
    const BOOL quoted = *text == L'"';
    text += quoted;
    if (_wcsnicmp(text, exe, n))
        return FALSE;
    text += n;
    if (quoted && *text++ != L'"')
        return FALSE;
    return !*text || !wcscmp(text, L",0");
}

static BOOL is_logo_in(const wchar_t *text, const wchar_t *folder)
{
    const size_t n = wcslen(folder);
    text += *text == L'"';
    return n && !_wcsnicmp(text, folder, n)
           && (!_wcsnicmp(text + n, L"\\logo-", 6) || !_wcsnicmp(text + n, L"\\tile-", 6));
}

static BOOL is_our_icon(const wchar_t *text)
{
    return is_exe_icon(text) || is_logo_in(text, icons) || is_logo_in(text, app);
}

static void icon_text(wchar_t *out)
{
    put(out, L"\"", *ico ? ico : exe, L"\",0");
}

static BOOL delete_if_empty(HKEY root, const wchar_t *key)
{
    HKEY k;
    DWORD keys = 1, values = 1;
    if (RegOpenKeyExW(root, key, 0, KEY_READ, &k) != ERROR_SUCCESS)
        return FALSE;
    RegQueryInfoKeyW(k, NULL, NULL, NULL, &keys, NULL, NULL, &values, NULL, NULL, NULL, NULL);
    RegCloseKey(k);
    return !keys && !values && RegDeleteKeyW(root, key) == ERROR_SUCCESS;
}

/* the empty keys an override leaves, up to (not with) Software\Classes */
static void prune(wchar_t *key)
{
    for (wchar_t *cut; _wcsicmp(key, L"Software\\Classes") && (cut = wcsrchr(key, L'\\')) != NULL; *cut = 0)
        if (!delete_if_empty(HKEY_CURRENT_USER, key))
            return;
}

/* a command that opens this copy's vlc.exe */
static BOOL opens_here(HKEY root, const wchar_t *key)
{
    wchar_t path[LONG_PATH], command[LONG_PATH];
    const size_t n = wcslen(exe);
    return put(path, key, L"\\command", L"") && get_text(root, path, NULL, command) && command[0] == L'"'
           && !_wcsnicmp(command + 1, exe, n) && command[1 + n] == L'"';
}

/* an icon under Software\Classes, for this user: Windows takes it before the
 * one of all users, which stays as Setup wrote it */
static void class_icon(const wchar_t *path, const wchar_t *name)
{
    wchar_t now[LONG_PATH], text[LONG_PATH + 8], key[LONG_PATH];
    if (!get_text(HKEY_CLASSES_ROOT, path, name, now) || !is_our_icon(now)
        || !put(key, L"Software\\Classes\\", path, L""))
        return;
    icon_text(text);
    if (*ico || !get_text(HKEY_LOCAL_MACHINE, key, name, now)) {
        set_text(HKEY_CURRENT_USER, key, name, text);
        return;
    }
    RegDeleteKeyValueW(HKEY_CURRENT_USER, key, name);
    prune(key);
}

/* The small icon Windows draws on the corner of a thumbnail (a video, a song
 * with a cover). A type that names none gets vlc.exe's own, whatever its
 * DefaultIcon says: so the color is named here, for this user, and taken
 * away with it. An empty text is "none at all", someone's own choice */
static void type_overlay(const wchar_t *type)
{
    wchar_t now[LONG_PATH], text[LONG_PATH + 8], key[LONG_PATH];
    const BOOL named = get_text(HKEY_CLASSES_ROOT, type, L"TypeOverlay", now);
    if ((named && !is_our_icon(now)) || !put(key, L"Software\\Classes\\", type, L""))
        return;
    if (*ico) {
        icon_text(text);
        set_text(HKEY_CURRENT_USER, key, L"TypeOverlay", text);
    } else if (named) {
        RegDeleteKeyValueW(HKEY_CURRENT_USER, key, L"TypeOverlay");
        prune(key);
    }
}

/* The context menu, where the install wrote it: never for this user over the
 * one of all users, where Explorer would show what is left of it once Setup
 * takes that one away */
static void verb_icons(HKEY root, const wchar_t *type)
{
    static const wchar_t *const verbs[] = { L"\\shell\\" PROGID L".Play", L"\\shell\\" PROGID L".Enqueue" };
    for (int i = 0; i < 2; ++i) {
        wchar_t key[LONG_PATH], now[LONG_PATH], text[LONG_PATH + 8];
        if (put(key, L"Software\\Classes\\", type, verbs[i]) && opens_here(root, key)
            && get_text(root, key, L"Icon", now) && is_our_icon(now)) {
            icon_text(text);
            set_text(root, key, L"Icon", text);
        }
    }
}

/* every type of VLC Redesign that opens in this copy; all users' install:
 * only the context menu, the icons of the types are each user's own */
static void file_types(HKEY root)
{
    /* (the names first: the keys change while they are read otherwise) */
    static wchar_t names[512][48];
    int count = 0;
    wchar_t name[256];
    for (DWORD i = 0, n = 256; count < 512; ++i, n = 256) {
        const LSTATUS s = RegEnumKeyExW(HKEY_CLASSES_ROOT, i, name, &n, NULL, NULL, NULL, NULL);
        if (s == ERROR_MORE_DATA)
            continue;
        if (s != ERROR_SUCCESS)
            break;
        if (!_wcsnicmp(name, PROGID L".", wcslen(PROGID) + 1) && n < 48)
            wcscpy(names[count++], name);
    }
    for (int i = 0; i < count; ++i) {
        wchar_t path[LONG_PATH];
        put(path, L"SystemFileAssociations\\", names[i] + wcslen(PROGID), L"");
        verb_icons(root, path);
        put(path, names[i], L"\\shell\\open", L"");
        if (root != HKEY_CURRENT_USER || !opens_here(HKEY_CLASSES_ROOT, path))
            continue;
        put(path, names[i], L"\\DefaultIcon", L"");
        class_icon(path, NULL);
        put(path, names[i], L"\\Application", L"");
        class_icon(path, L"ApplicationIcon");
        type_overlay(names[i]);
    }
    verb_icons(root, L"Directory");
}

/* this copy is the one Setup installed (for this user, or for all) */
static BOOL installed_here(HKEY root)
{
    wchar_t folder[LONG_PATH];
    const size_t n = wcslen(app);
    return get_text(root, UNINSTALL_KEY, L"InstallLocation", folder) && !_wcsnicmp(folder, app, n)
           && (!folder[n] || !wcscmp(folder + n, L"\\"));
}

/* Default apps and the list of installed apps: where the install wrote them */
static void app_entries(HKEY root)
{
    wchar_t now[LONG_PATH], text[LONG_PATH + 8];
    if (!installed_here(root))
        return;
    icon_text(text);
    if (get_text(root, CAPABILITIES_KEY, L"ApplicationIcon", now) && is_our_icon(now))
        set_text(root, CAPABILITIES_KEY, L"ApplicationIcon", text);
    if (get_text(root, UNINSTALL_KEY, L"DisplayIcon", now) && is_our_icon(now))
        set_text(root, UNINSTALL_KEY, L"DisplayIcon", *ico ? ico : exe);
}

/* ---- The shortcuts ------------------------------------------------------ */

/* The shortcuts to this copy in a folder and those in it. change: give them
 * the icon; otherwise only count the ones that lack it */
static int shortcuts(const wchar_t *folder, int depth, BOOL change)
{
    wchar_t path[LONG_PATH];
    WIN32_FIND_DATAW found;
    int left = 0;
    if (!put(path, folder, L"\\*", L""))
        return 0;
    HANDLE find = FindFirstFileW(path, &found);
    if (find == INVALID_HANDLE_VALUE)
        return 0;
    do {
        const size_t n = wcslen(found.cFileName);
        if (found.cFileName[0] == L'.' || !put(path, folder, L"\\", found.cFileName))
            continue;
        if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            if (depth && !(found.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
                left += shortcuts(path, depth - 1, change);
            continue;
        }
        if (n < 4 || _wcsicmp(found.cFileName + n - 4, L".lnk"))
            continue;
        IShellLinkW *link = NULL;
        IPersistFile *file = NULL;
        wchar_t target[MAX_PATH] = L"", icon[MAX_PATH] = L"";
        int index = 0;
        if (SUCCEEDED(CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW,
                                       (void **)&link))
            && SUCCEEDED(IShellLinkW_QueryInterface(link, &IID_IPersistFile, (void **)&file))
            && SUCCEEDED(IPersistFile_Load(file, path, STGM_READ))
            && IShellLinkW_GetPath(link, target, MAX_PATH, NULL, 0) == S_OK && !_wcsicmp(target, exe)
            && SUCCEEDED(IShellLinkW_GetIconLocation(link, icon, MAX_PATH, &index)) && !index
            && (!*icon || is_our_icon(icon))
            && (*ico ? _wcsicmp(icon, ico) != 0 : *icon && !is_exe_icon(icon))) {
            if (!change)
                ++left;
            else if (SUCCEEDED(IShellLinkW_SetIconLocation(link, *ico ? ico : L"", 0))
                     && SUCCEEDED(IPersistFile_Save(file, NULL, TRUE)))
                SHChangeNotify(SHCNE_UPDATEITEM, SHCNF_PATHW, path, NULL);
            else
                ++left;
        }
        if (file) IPersistFile_Release(file);
        if (link) IShellLinkW_Release(link);
    } while (FindNextFileW(find, &found));
    FindClose(find);
    return left;
}

static int known_shortcuts(REFKNOWNFOLDERID id, int depth, BOOL change)
{
    wchar_t *folder = NULL;
    int left = 0;
    if (SUCCEEDED(SHGetKnownFolderPath(id, KF_FLAG_DONT_VERIFY, NULL, &folder)))
        left = shortcuts(folder, depth, change);
    CoTaskMemFree(folder);
    return left;
}

/* ---- The run ------------------------------------------------------------ */

/* the files of colors no copy uses any more */
static void remove_unused(HKEY root, const wchar_t *folder)
{
    wchar_t path[LONG_PATH];
    WIN32_FIND_DATAW found;
    if (!put(path, folder, L"\\*.ico", L""))
        return;
    HANDLE find = FindFirstFileW(path, &found);
    if (find == INVALID_HANDLE_VALUE)
        return;
    do {
        if (_wcsnicmp(found.cFileName, L"logo-", 5) && _wcsnicmp(found.cFileName, L"tile-", 5))
            continue;
        BOOL used = FALSE;
        HKEY key;
        if (RegOpenKeyExW(root, STATE_KEY, 0, KEY_READ, &key) == ERROR_SUCCESS) {
            wchar_t name[LONG_PATH], color[LOOK_LENGTH + 1];
            for (DWORD i = 0; !used; ++i) {
                DWORD n = LONG_PATH, size = sizeof(color), type;
                const LSTATUS s = RegEnumValueW(key, i, name, &n, NULL, &type, (BYTE *)color, &size);
                if (s == ERROR_NO_MORE_ITEMS)
                    break;
                if (s == ERROR_SUCCESS && type == REG_SZ && size >= 7 * sizeof(wchar_t)
                    && !color[size / sizeof(wchar_t) - 1])
                    used = !_wcsnicmp(found.cFileName + 5, color, wcslen(color))
                           && !_wcsicmp(found.cFileName + 5 + wcslen(color), L".ico");
            }
            RegCloseKey(key);
        }
        if (!used && put(path, folder, L"\\", found.cFileName))
            DeleteFileW(path);
    } while (FindNextFileW(find, &found));
    FindClose(find);
}

/* The shortcuts of all users, once Windows asked for an administrator. Only
 * from an install for everyone: its folder is the administrators' */
static int ask_shared(const wchar_t *color)
{
    wchar_t self[LONG_PATH], arguments[64] = L"--icons-shared ";
    if (!installed_here(HKEY_LOCAL_MACHINE) || !GetModuleFileNameW(NULL, self, LONG_PATH))
        return LOGO_ICONS_NEED_ADMIN;
    wcscat(arguments, color);
    SHELLEXECUTEINFOW info = { .cbSize = sizeof(info), .fMask = SEE_MASK_NOCLOSEPROCESS, .lpVerb = L"runas",
                               .lpFile = self, .lpParameters = arguments, .nShow = SW_HIDE };
    if (!ShellExecuteExW(&info) || !info.hProcess)
        return LOGO_ICONS_NEED_ADMIN; /* declined */
    DWORD code = 1;
    WaitForSingleObject(info.hProcess, 60000);
    GetExitCodeProcess(info.hProcess, &code);
    CloseHandle(info.hProcess);
    return code ? LOGO_ICONS_NEED_ADMIN : 0;
}

static BOOL is_link(const wchar_t *path)
{
    const DWORD attributes = GetFileAttributesW(path);
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT);
}

int logo_icons(BOOL shared, const wchar_t *color, BOOL ask)
{
    const HKEY root = shared ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER;
    wchar_t kept[LONG_PATH], source[LONG_PATH];
    const DWORD n = GetModuleFileNameW(NULL, app, LONG_PATH);
    if (!n || n >= LONG_PATH)
        return 1;
    *wcsrchr(app, L'\\') = 0;
    if (!put(exe, app, L"\\vlc.exe", L"") || !put(source, app, L"\\vlc.ico", L""))
        return 1;
    if (!color) {
        if (!get_text(root, STATE_KEY, app, kept))
            return 0; /* never colored */
        color = kept;
    }
    const BOOL plain = !wcscmp(color, L"default");
    look_t look;
    if (!plain && !read_look(color, &look))
        return 2;

    if (FAILED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE)))
        return 1;
    /* one at a time: a color chosen while the last one is applied */
    HANDLE turn = CreateMutexW(NULL, FALSE, L"Local\\vlc-redesign-logo-icons");
    if (turn)
        WaitForSingleObject(turn, 30000);

    int result = 0;
    wchar_t *local = NULL, name[48] = L"\\logo-";
    if (SUCCEEDED(SHGetKnownFolderPath(&FOLDERID_LocalAppData, 0, NULL, &local))) {
        wchar_t parent[LONG_PATH] = L"";
        /* (Setup may start this with more rights than the user's: nothing is
         * made, written or deleted through a link put in the user's folder) */
        if (put(parent, local, L"\\VLC Redesign", L"") && put(icons, parent, L"\\Icons", L"")
            && !shared && !plain) {
            CreateDirectoryW(parent, NULL);
            if (!is_link(parent))
                CreateDirectoryW(icons, NULL);
        }
        if (is_link(parent) || is_link(icons))
            *icons = 0;
    }
    CoTaskMemFree(local);
    if (!plain) {
        /* (a name of its own: 0.9.18, in a copy beside this one, deletes every
         * logo-*.ico whose state it cannot read) */
        if (look.shape)
            wcscpy(name, L"\\tile-");
        wcscat(wcscat(name, color), L".ico");
        if ((!shared && !*icons) || !put(ico, shared ? app : icons, name, L"")
            || !make_ico(source, ico, &look))
            result = 1;
    }
    if (!result) {
        if (shared) {
            file_types(root);
            app_entries(root);
            if (known_shortcuts(&FOLDERID_PublicDesktop, 0, TRUE)
                + known_shortcuts(&FOLDERID_CommonPrograms, 3, TRUE))
                result = 1;
        } else {
            file_types(root);
            app_entries(root);
            known_shortcuts(&FOLDERID_Desktop, 0, TRUE);
            known_shortcuts(&FOLDERID_Programs, 3, TRUE);
            /* (the pins of the taskbar are under it) */
            known_shortcuts(&FOLDERID_QuickLaunch, 4, TRUE);
            /* the shortcuts of all users get the icon beside vlc.exe */
            if (plain || put(ico, app, name, L""))
                if (known_shortcuts(&FOLDERID_PublicDesktop, 0, FALSE)
                    + known_shortcuts(&FOLDERID_CommonPrograms, 3, FALSE))
                    result = LOGO_ICONS_NEED_ADMIN;
        }
        if (plain) {
            HKEY key;
            if (RegOpenKeyExW(root, STATE_KEY, 0, KEY_SET_VALUE, &key) == ERROR_SUCCESS) {
                RegDeleteValueW(key, app);
                RegCloseKey(key);
                delete_if_empty(root, STATE_KEY);
            }
        } else
            set_text(root, STATE_KEY, app, color);
        /* (no folder of the user's: nothing of it to look at) */
        if (shared || *icons) {
            remove_unused(root, shared ? app : icons);
            if (!shared)
                RemoveDirectoryW(icons); /* (when empty) */
        }
        SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
    }
    if (turn) {
        ReleaseMutex(turn);
        CloseHandle(turn);
    }
    if (result == LOGO_ICONS_NEED_ADMIN && ask)
        result = ask_shared(color);
    CoUninitialize();
    return result;
}
