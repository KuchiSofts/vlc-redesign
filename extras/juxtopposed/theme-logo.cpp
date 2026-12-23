/* Copyright (C) 2026 VLC authors and VideoLAN. GPL version 2 or later.
 *
 * The logo's color in a theme (modules/gui/qt/util/redesign_palette.cpp,
 * issue #397): --logo is the logo's alone. Its orange is the default
 * accent's too, which must stay as it is.
 *   g++ -std=c++17 -O1 -Wall -Wextra -fPIC -I. $(pkg-config --cflags Qt6Gui) \
 *       extras/juxtopposed/theme-logo.cpp modules/gui/qt/util/redesign_palette.cpp \
 *       $(pkg-config --libs Qt6Gui) -o theme-logo && ./theme-logo
 */
#include "modules/gui/qt/util/redesign_palette.hpp"

#include <cstdio>

static int failures = 0;
#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); ++failures; } } while (0)

int main()
{
    using namespace RedesignPalette;
    const QColor orange(0xD3, 0x79, 0x18), blue(0x63, 0x66, 0xF1), red(0xFF, 0, 0);

    const Theme both = parse(QStringLiteral(":root { --logo: #6366f1; }"));
    CHECK(both.dark.logo == blue && both.light.logo == blue);
    CHECK(!both.isEmpty());
    CHECK(apply(orange, both.dark) == orange);

    const Theme dark = parse(QStringLiteral(
        ":root { --logo: #6366f1; } @media (prefers-color-scheme: dark) { :root { --logo: red; } }"));
    CHECK(dark.dark.logo == red && dark.light.logo == blue);

    CHECK(!parse(QStringLiteral(":root { --accent: #6366f1; }")).dark.logo.isValid());

    if (!failures)
        std::puts("theme-logo: ok");
    return failures ? 1 : 0;
}
