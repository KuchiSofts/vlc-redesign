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
// (Windows' own icons: read and drawn by the update helper, in C)
#include "extras/juxtopposed/updater/logo-look.h"

#include <QFile>
#include <QXmlStreamReader>

#include <cstdio>
#include <cstdlib>
#include <vector>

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

    // the app's icon: logo-icons.c reads this very text
    const auto look = [](const char *properties) {
        return iconLook(parse(QStringLiteral(":root { %1 }").arg(QLatin1String(properties))));
    };
    CHECK(look("") == QString());
    CHECK(look("--logo: #d37918;") == QString());
    CHECK(look("--logo: #6366f1;") == QLatin1String("6366f1"));
    CHECK(look("--logo-background: #191919;") == QLatin1String("d37918-191919-r76"));
    CHECK(look("--logo: #fff; --logo-background: #6366f1; --logo-shape: circle; --logo-size: 50%;")
          == QLatin1String("ffffff-6366f1-c50"));
    CHECK(look("--logo-background: #191919; --logo-shape: none;") == QString());
    CHECK(iconTile(parse(QStringLiteral(":root { --logo-background: #191919; --logo-shape: circle; }")))
          == QLatin1String("191919-c76"));
    CHECK(iconTile(parse(QStringLiteral(":root { --logo: #ffffff; }"))).isEmpty());
    // (one icon: not in the block of a scheme, where the editor could not change it)
    QList<Issue> schemes;
    CHECK(iconLook(parse(QStringLiteral(":root { --logo-background: #191919; } .dark { --logo-background: #ffffff; }"),
                         &schemes)) == QLatin1String("d37918-191919-r76") && schemes.size() == 1);
    QList<Issue> parts;
    CHECK(iconLook(parse(QStringLiteral(":root { --logo-background: #191919; } .dark { --logo-radius: 40%;"
                                        " --logo-gradient: red; --logo-border-width: 4%; }"), &parts))
          == QLatin1String("d37918-191919-r76") && parts.size() == 3);
    // (out of range or unknown: left out, and said)
    QList<Issue> issues;
    const Theme bad = parse(QStringLiteral(":root { --logo-background: #191919; --logo-size: 99%; --logo-shape: star; }"),
                            &issues);
    CHECK(iconLook(bad) == QLatin1String("d37918-191919-r76") && issues.size() == 2);

    // the corners, a second color and a frame: each only when it is not the
    // usual, in one order, and the text of 0.9.19 stays as it was
    CHECK(look("--logo-background: #191919; --logo-radius: 22%;") == QLatin1String("d37918-191919-r76"));
    CHECK(look("--logo-background: #191919; --logo-radius: 30%;") == QLatin1String("d37918-191919-r76-q30"));
    CHECK(look("--logo-background: #191919; --logo-radius: 0;") == QLatin1String("d37918-191919-r76-q00"));
    // (a circle and a square have their own corners)
    CHECK(look("--logo-background: #191919; --logo-shape: circle; --logo-radius: 30%;")
          == QLatin1String("d37918-191919-c76"));
    CHECK(look("--logo-background: #191919; --logo-gradient: #6366f1;")
          == QLatin1String("d37918-191919-r76-g6366f1180"));
    CHECK(look("--logo-background: #191919; --logo-gradient: #6366f1; --logo-gradient-angle: 45deg;")
          == QLatin1String("d37918-191919-r76-g6366f1045"));
    // (the same color twice is one color, and an angle alone is nothing)
    CHECK(look("--logo-background: #191919; --logo-gradient: #191919; --logo-gradient-angle: 90;")
          == QLatin1String("d37918-191919-r76"));
    // (a frame without a color of its own: the logo's)
    CHECK(look("--logo: #fff; --logo-background: #191919; --logo-border-width: 4%;")
          == QLatin1String("ffffff-191919-r76-fffffff04"));
    CHECK(look("--logo-background: #191919; --logo-border-width: 4;") == QLatin1String("d37918-191919-r76-fd3791804"));
    CHECK(look("--logo-background: #191919; --logo-border: #6366f1;") == QLatin1String("d37918-191919-r76"));
    // (inside the app the frame follows the logo of the scheme shown)
    const Theme schemed = parse(QStringLiteral(
        ":root { --logo-background: #191919; --logo-border-width: 4%; } .dark { --logo: red; } .light { --logo: #6366f1; }"));
    CHECK(iconTile(schemed, schemed.dark.logo) == QLatin1String("191919-r76-fff000004"));
    CHECK(iconTile(schemed, schemed.light.logo) == QLatin1String("191919-r76-f6366f104"));
    CHECK(iconTile(schemed) == QLatin1String("191919-r76-fd3791804"));
    CHECK(iconLook(schemed) == QLatin1String("ff0000-191919-r76-fff000004"));
    CHECK(look("--logo-background: #191919; --logo-border: #6366f1; --logo-border-width: 12%; --logo-radius: 40%;"
               " --logo-gradient: red; --logo-gradient-angle: 359deg; --logo-size: 60%;")
          == QLatin1String("d37918-191919-r60-q40-gff0000359-f6366f112"));
    // (taken back with "none", which is no mistake)
    QList<Issue> none;
    CHECK(iconLook(parse(QStringLiteral(":root { --logo-background: #191919; --logo-gradient: red;"
                                        " --logo-gradient: none; --logo-border: red; --logo-border: None;"
                                        " --logo-border-width: 2%; }"), &none))
          == QLatin1String("d37918-191919-r76-fd3791802") && none.isEmpty());
    // (nothing behind the logo: none of it)
    CHECK(look("--logo-background: #191919; --logo-shape: none; --logo-border-width: 4%;") == QString());
    QList<Issue> ranges;
    const Theme wide = parse(QStringLiteral(":root { --logo-background: #191919; --logo-radius: 51%;"
                                            " --logo-border-width: 13%; --logo-gradient-angle: 360deg;"
                                            " --logo-gradient: nocolor; --logo-border-width: -1; }"), &ranges);
    CHECK(iconLook(wide) == QLatin1String("d37918-191919-r76") && ranges.size() == 5);

    // what draws the icon reads that text back, and nothing else
    TileLook tile;
    CHECK(readTile(QStringLiteral("191919-r76"), tile) && tile.shape == QLatin1Char('r') && tile.size == 76
          && tile.radius == 22 && !tile.gradient.isValid() && tile.borderWidth == 0
          && tile.background == QColor(0x19, 0x19, 0x19));
    CHECK(readTile(QStringLiteral("191919-r60-q40-gff0000359-f6366f112"), tile) && tile.size == 60
          && tile.radius == 40 && tile.gradient == red && tile.angle == 359 && tile.border == blue
          && tile.borderWidth == 12);
    CHECK(readTile(QStringLiteral("191919-c50-f6366f101"), tile) && tile.shape == QLatin1Char('c')
          && tile.borderWidth == 1 && tile.radius == 22);
    for (const char *wrong : { "", "191919", "191919-r76-", "191919-x76", "191919-r39", "191919-r86", "191919-R76",
                               "19191G-r76", "191919-r76-q51", "191919-c76-q30", "191919-r76-g6366f1360",
                               "191919-r76-g6366f118", "191919-r76-f6366f100", "191919-r76-f6366f113",
                               "191919-r76-f6366f104-q30", "191919-r76-q30-q30", "191919-r76-q30x",
                               " 191919-r76", "191919-r76\n", "191919-r76/..", "191919-r76-q3" })
    {
        TileLook kept;
        kept.size = 1;
        CHECK(!readTile(QString::fromLatin1(wrong), kept) && kept.size == 1);
        // (and the helper of Windows, which makes a file's name of it)
        look_t refused;
        CHECK(!read_look((QStringLiteral("d37918-") + QLatin1String(wrong)).toStdWString().c_str(), &refused));
    }

    // the icon as a vector (the icon folders of a Linux desktop): the logo's
    // own drawing in the look's color, inside what is behind it
    const QByteArray drawing = "<svg width=\"512\" height=\"512\" viewBox=\"0 0 24 24\" fill=\"none\" xmlns=\"x\">\n"
                               "<!-- the designer's --><path d=\"M1 2Z\" fill=\"#D37918\"/>\n</svg>\n";
    CHECK(tileSvg(drawing, QStringLiteral("6366f1")).contains("fill=\"#6366f1\"")
          && !tileSvg(drawing, QStringLiteral("6366f1")).contains("#D37918")
          && tileSvg(drawing, QStringLiteral("6366f1")).startsWith("<svg width=\"512\""));
    const QByteArray vector = tileSvg(drawing, QStringLiteral("ffffff-191919-r60-q40-gff0000090-f6366f110"));
    CHECK(vector.startsWith("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"256\" height=\"256\" viewBox=\"0 0 100 100\">"));
    // (the frame, the background inside it from left to right, the logo at 60 percent of 24 units)
    CHECK(vector.contains("<rect width=\"100\" height=\"100\" rx=\"40\" fill=\"#6366f1\"/>"));
    CHECK(vector.contains("<rect x=\"10\" y=\"10\" width=\"80\" height=\"80\" rx=\"30\" fill=\"url(#background)\"/>"));
    CHECK(vector.contains("x1=\"0\" y1=\"50\" x2=\"100\" y2=\"50\"><stop offset=\"0\" stop-color=\"#191919\"/>"
                          "<stop offset=\"1\" stop-color=\"#ff0000\"/>"));
    CHECK(vector.contains("<g transform=\"translate(20 20) scale(2.5 2.5)\" fill=\"none\">\n<!-- the designer's -->"
                          "<path d=\"M1 2Z\" fill=\"#ffffff\"/>\n</g>\n</svg>\n"));
    CHECK(tileSvg(drawing, QStringLiteral("ffffff-191919-c76")).contains("rx=\"50\" fill=\"#191919\"/>")
          && !tileSvg(drawing, QStringLiteral("ffffff-191919-c76")).contains("linearGradient"));
    // (not a look, or not such a drawing: nothing, and never a file's text from it)
    for (const char *none : { "", "6366F1", "6366f1-", "ffffff-191919-x76", "ffffff-191919-r76\"/><script>" })
        CHECK(tileSvg(drawing, QString::fromLatin1(none)).isEmpty());
    CHECK(tileSvg("<svg><path/></svg>", QStringLiteral("ffffff-191919-c76")).isEmpty());
    CHECK(tileSvg("no drawing", QStringLiteral("ffffff-191919-c76")).isEmpty());
    for (const char *cut : { "", "<", "<svg", "<svg>", "<svg viewBox=\"0 0 24 24\">", "<svg viewBox=\"0 0 0 24\"></svg>" })
        CHECK(tileSvg(cut, QStringLiteral("ffffff-191919-c76")).isEmpty());
    // (a drawing inside the drawing: all of it, to the last end)
    CHECK(tileSvg("<svg viewBox=\"0 0 24 24\"><svg><a/></svg><b/></svg>", QStringLiteral("ffffff-191919-c76"))
              .contains("><svg><a/></svg><b/></g>"));
    // (the designer's drawing as the packages have it, run from the tree's top
    // folder: what comes out is read as a vector to its end, with the line a
    // writer adds after it)
    {
        QFile file(QStringLiteral("share/icons/scalable/vlc.svg"));
        CHECK(file.open(QIODevice::ReadOnly));
        QXmlStreamReader reader(tileSvg(file.readAll(), QStringLiteral("ffffff-191919-r60-q40-gff0000090-f6366f110"))
                                + "<!-- a line after the end -->\n");
        int parts = 0;
        while (!reader.atEnd())
            parts += reader.readNext() == QXmlStreamReader::StartElement;
        CHECK(!reader.hasError() && parts > 6);
    }

    // Windows' own icons: the helper reads every text the app writes as the
    // app reads it, number for number
    const auto rgb = [](const QColor &color) { return uint32_t(color.rgb() & 0xffffff); };
    int looks = 0;
    for (const char *shape : { "circle", "rounded", "square" })
        for (const char *size : { "", "--logo-size: 40%;", "--logo-size: 85%;" })
            for (const char *radius : { "", "--logo-radius: 0%;", "--logo-radius: 50%;" })
                for (const char *gradient : { "", "--logo-gradient: #6366f1;",
                                              "--logo-gradient: #6366f1; --logo-gradient-angle: 359deg;",
                                              "--logo-gradient: #0a0b0c; --logo-gradient-angle: 7deg;" })
                    for (const char *border : { "", "--logo-border-width: 1%;",
                                                "--logo-border: #abcdef; --logo-border-width: 12%;" })
                    {
                        const QString text = iconLook(parse(QStringLiteral(
                            ":root { --logo: #fedcba; --logo-background: #123456; --logo-shape: %1; %2 %3 %4 %5 }")
                            .arg(QLatin1String(shape), QLatin1String(size), QLatin1String(radius),
                                 QLatin1String(gradient), QLatin1String(border))));
                        look_t c;
                        TileLook q;
                        ++looks;
                        CHECK(text.size() <= LOOK_LENGTH && read_look(text.toStdWString().c_str(), &c)
                              && readTile(text.mid(7), q));
                        CHECK(c.logo == 0xfedcba && c.back == rgb(q.background) && c.shape == wchar_t(q.shape.unicode())
                              && int(c.size) == q.size && int(c.radius) == q.radius
                              && (c.gradient != 0) == q.gradient.isValid() && int(c.angle) == q.angle
                              && (!c.gradient || c.to == rgb(q.gradient)) && int(c.border) == q.borderWidth
                              && (!c.border || c.frame == rgb(q.border))
                              && int(look_logo_percent(&c)) == logoPercent(q));
                    }
    CHECK(looks == 324);
    look_t plain;
    CHECK(read_look(L"6366f1", &plain) && !plain.shape && plain.logo == 0x6366f1);
    CHECK(!read_look(L"6366F1", &plain) && !read_look(L"6366f1-", &plain) && !read_look(L"", &plain));

    // and draws what the app draws for the window: the same shape and colors
    // at every size of an icon (the two smooth an edge in their own way: a
    // pixel of an edge may differ by a part, the picture as a whole hardly)
    // (measured: 1.95 and 37 of 255 at the most. A second color run the
    // other way, or the opacity of a shape counted twice, is far over both)
    const double meanApart = 3;
    const int mostApart = 48;
    double worstMean = 0;
    int worstMost = 0;
    for (const char *drawn : { "191919-r76", "6366f1-c50", "ffffff-s85", "191919-r76-q00", "191919-r76-q50",
                               "f2994a-r76-gc9461a180", "5b7cfa-r76-q34-g8a4fd0135", "000000-s40-gff0000090",
                               "000000-s40-gff0000000", "191919-c76-fd3791804", "ffffff-r76-q12-f19191905",
                               "123456-r60-q40-gff0000359-f6366f112", "123456-c85-g00ff00045-fabcdef01" })
    {
        const std::wstring text = L"fedcba-" + QString::fromLatin1(drawn).toStdWString();
        look_t c;
        TileLook q;
        CHECK(read_look(text.c_str(), &c) && readTile(QString::fromLatin1(drawn), q));
        for (int w : { 16, 24, 32, 48, 64, 256 })
        {
            // (no logo: the largest drawing is empty)
            const std::vector<uint8_t> big(size_t(256) * 256 * 4, 0);
            std::vector<uint8_t> helper(size_t(w) * w * 4);
            look_draw(helper.data(), uint32_t(w), big.data(), 256, &c);
            // (its colors too as they are, not yet times the opacity)
            const QImage app = tileImage(QImage(), QSize(w, w), q).convertToFormat(QImage::Format_ARGB32);
            double sum = 0;
            int most = 0;
            for (int y = 0; y < w; ++y)
                for (int x = 0; x < w; ++x)
                {
                    // (the helper's rows are bottom up, its colors not yet times the opacity)
                    const uint8_t *h = &helper[(size_t(w - 1 - y) * w + x) * 4];
                    const QRgb a = app.pixel(x, y);
                    const int alpha = qAlpha(a), theirs[4] = { qBlue(a) * alpha / 255, qGreen(a) * alpha / 255,
                                                               qRed(a) * alpha / 255, alpha };
                    for (int k = 0; k < 4; ++k)
                    {
                        const int ours = k < 3 ? h[k] * h[3] / 255 : h[3], apart = std::abs(ours - theirs[k]);
                        sum += apart;
                        most = qMax(most, apart);
                    }
                }
            const double mean = sum / (double(w) * w * 4);
            if (mean > meanApart || most > mostApart)
                std::fprintf(stderr, "FAIL %s at %d: mean %.2f, most %d\n", drawn, w, mean, most), ++failures;
            worstMean = qMax(worstMean, mean);
            worstMost = qMax(worstMost, most);
        }
    }
    std::printf("theme-logo: the helper's drawing against the app's: mean %.2f, most %d of 255\n", worstMean, worstMost);

    // A color edited for one scheme (withProperty, the theme editor): that
    // scheme reads the new one and the other keeps its own, wherever the
    // blocks are written
    const QString darkBlock = QStringLiteral("@media (prefers-color-scheme: dark) {\n  :root { --logo: #000000; }\n}\n");
    const QString shared = QStringLiteral(":root { --logo: #6366f1; }\n");
    const auto edit = [](const QString &theme, const char *scheme) {
        return withProperty(theme, QStringLiteral("logo"), QStringLiteral("#ff0000"), QLatin1String(scheme));
    };
    const auto blocksOf = [](const QString &theme) { return theme.count(QLatin1String("{")); };
    // (the usual order: in the scheme's own block)
    Theme one = parse(edit(shared + darkBlock, "dark"));
    CHECK(one.dark.logo == red && one.light.logo == blue);
    CHECK(blocksOf(edit(shared + darkBlock, "dark")) == blocksOf(shared + darkBlock));
    // the block of both schemes after the dark one hides it: the edit was
    // made in the hidden block, and dark went on reading #6366f1
    one = parse(edit(darkBlock + shared, "dark"));
    CHECK(one.dark.logo == red && one.light.logo == blue);
    one = parse(edit(QStringLiteral(".dark { --logo: #000000; }\n") + shared, "dark"));
    CHECK(one.dark.logo == red && one.light.logo == blue);
    // (the same when the hidden block did not have the property)
    one = parse(edit(QStringLiteral(":root.dark { --accent: #000000; }\n") + shared, "dark"));
    CHECK(one.dark.logo == red && one.light.logo == blue);
    // (a scheme with no block of its own: one is added, as before)
    one = parse(edit(darkBlock + shared, "light"));
    CHECK(one.light.logo == red && one.dark.logo == blue);
    // edited again: in the block the first edit added, no third one
    const QString twice = edit(withProperty(darkBlock + shared, QStringLiteral("logo"), QStringLiteral("#00ff00"),
                                            QStringLiteral("dark")), "dark");
    CHECK(parse(twice).dark.logo == red && twice.count(QLatin1String("prefers-color-scheme")) == 2);
    // a later block of both schemes that does not set the property hides
    // nothing: no block is added (not --logo-background for --logo, and not
    // a --logo in a comment)
    for (const char *later : { ":root { --accent: #6366f1; }\n", ":root { --logo-background: #191919; }\n",
                               ":root { /* --logo: #6366f1; */ }\n" })
    {
        const QString theme = darkBlock + QLatin1String(later);
        CHECK(parse(edit(theme, "dark")).dark.logo == red && blocksOf(edit(theme, "dark")) == blocksOf(theme));
    }
    // both schemes: the block of both, the last one
    one = parse(edit(darkBlock + shared, ""));
    CHECK(one.dark.logo == red && one.light.logo == red);

    if (!failures)
        std::puts("theme-logo: ok");
    return failures ? 1 : 0;
}
