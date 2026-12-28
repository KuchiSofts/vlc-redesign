/* Copyright (C) 2026 VLC authors and VideoLAN. GPL version 2 or later.
 *
 * A theme property edit (modules/gui/qt/util/redesign_palette.cpp,
 * withProperty): the block that wins in parse() is the one changed, in
 * whichever order the blocks are written.
 *   g++ -std=c++17 -O1 -Wall -Wextra -fPIC -I. $(pkg-config --cflags Qt6Gui) \
 *       extras/juxtopposed/theme-property.cpp modules/gui/qt/util/redesign_palette.cpp \
 *       $(pkg-config --libs Qt6Gui) -o theme-property && ./theme-property
 */
#include "modules/gui/qt/util/redesign_palette.hpp"

#include <QColor>
#include <cstdio>

static int failures = 0;
#define CHECK(condition) do { if (!(condition)) { \
    std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #condition); ++failures; } } while (0)

static QColor background(const RedesignPalette::Theme &theme, bool dark)
{
    for (const RedesignPalette::Role &role : RedesignPalette::roles())
        if (QString::fromLatin1(role.name) == QLatin1String("background"))
            return dark ? theme.dark.roles.value(role.dark) : theme.light.roles.value(role.light);
    return {};
}

int main()
{
    using namespace RedesignPalette;
    const QColor dark1(0x11, 0x11, 0x11), dark2(0x22, 0x22, 0x22);
    const QString canonical = QStringLiteral(
        ":root { --background: #111111; }\n"
        "@media (prefers-color-scheme: dark) {\n  :root { --background: #000000; }\n}\n");
    const QString reversed = QStringLiteral(
        "@media (prefers-color-scheme: dark) {\n  :root { --background: #000000; }\n}\n"
        ":root { --background: #111111; }\n");

    const Theme edited = parse(withProperty(canonical, QStringLiteral("background"),
                                            QStringLiteral("#222222"), QStringLiteral("dark")));
    CHECK(background(edited, true) == QColor(0x22, 0x22, 0x22) && background(edited, false) == dark1);

    // a later top-level :root shadows the dark block: a dark block is added,
    // leaving the shared block (and light) as it was
    const Theme shadowed = parse(withProperty(reversed, QStringLiteral("background"),
                                              QStringLiteral("#222222"), QStringLiteral("dark")));
    CHECK(background(shadowed, true) == dark2 && background(shadowed, false) == dark1);

    const Theme both = parse(withProperty(reversed, QStringLiteral("background"),
                                          QStringLiteral("#222222"), QString()));
    CHECK(background(both, true) == dark2 && background(both, false) == dark2);

    // a missing scheme block is added at the end
    const Theme added = parse(withProperty(QStringLiteral(":root { --background: #111111; }\n"),
                                           QStringLiteral("background"), QStringLiteral("#222222"),
                                           QStringLiteral("dark")));
    CHECK(background(added, true) == dark2 && background(added, false) == dark1);

    if (!failures)
        std::puts("theme-property: ok");
    return failures ? 1 : 0;
}
