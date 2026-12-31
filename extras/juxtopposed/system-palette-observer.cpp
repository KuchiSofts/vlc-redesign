// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later

// The observer of the "System" palette where there is neither Windows' nor
// GTK's provider, as it stands in systempalettethemeprovider.cpp (the script
// cuts the class out into system-palette-observer.h): does it hear a new
// palette of the application, and is it right about light and dark after it?
// Run twice: plainly, and with the observer deleted and made again inside its
// own call, which SystemPalette::updatePalette() does where its connection
// to the provider is direct (everywhere but on Windows).
#include <QGuiApplication>
#include <QPalette>
#include <QColor>
#include <QEvent>

#include <cassert>
#include <cstdio>

#define vlc_assert(x) assert(x)
struct vlc_qt_theme_provider_t
{
    void (*paletteUpdated)(vlc_qt_theme_provider_t *, void *);
    void *paletteUpdatedData;
};

#include "system-palette-observer.h"

static int heard = 0;
static bool replaceInside = false;
static SystemePaletteObserver *observer = nullptr;

static void onPalette(vlc_qt_theme_provider_t *provider, void *)
{
    ++heard;
    if (replaceInside)
    {
        delete observer;
        observer = new SystemePaletteObserver(provider);
    }
}

static int run(QGuiApplication &app, bool replace)
{
    vlc_qt_theme_provider_t provider { onPalette, nullptr };
    QPalette light, dark;
    light.setColor(QPalette::Base, Qt::white);
    light.setColor(QPalette::Text, Qt::black);
    dark.setColor(QPalette::Base, Qt::black);
    dark.setColor(QPalette::Text, Qt::white);

    heard = 0;
    replaceInside = replace;
    app.setPalette(light);
    observer = new SystemePaletteObserver(&provider);
    int wrong = observer->m_isDark ? 1 : 0;

    const int changes = 64;
    for (int i = 0; i < changes; ++i)
    {
        const bool toDark = (i % 2) == 0;
        app.setPalette(toDark ? dark : light);
        QCoreApplication::processEvents();
        if (observer->m_isDark != toDark)
            ++wrong;
    }

    delete observer;
    observer = nullptr;
    const int before = heard;
    app.setPalette(dark); // nothing listens any more
    QCoreApplication::processEvents();

    printf("%s: %d changes of the palette, %d heard, %d times the wrong light or dark, %d after the end\n",
           replace ? "observer replaced inside its call" : "plain", changes, before, wrong, heard - before);
    return (before == changes && wrong == 0 && heard == before) ? 0 : 1;
}

int main(int argc, char **argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    const int failed = run(app, false) + run(app, true);
    if (failed == 0)
        puts("system palette observer: all passed");
    return failed;
}
