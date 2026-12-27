/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
#pragma once

#include <QMargins>
#include <QRect>
#include <QSize>
#include <QSizeF>

class QObject;

// Windows that fit the screen they open on: the size of the main window and
// the scale of the interface at the first start (from the screen, not a
// fixed size that is tiny on a large screen and too large on a small one),
// a saved geometry that no longer fits (a monitor unplugged, another
// resolution), and every other window of the interface (the dialogs), which
// open inside the area of the screen a window may use.
// The rectangles are in Qt's coordinates (device independent pixels); a
// screen at the left of or above the main one has negative ones.
namespace ScreenFit
{

// "Interface size" of the settings (Settings > Interface > Window):
// Automatic, or one of these, in percent of the design's own size (100 %: a
// pixel of the design is one of the system's scaled pixels). The TV apps
// have the same from 100 % (under it, too small to read from the sofa).
inline constexpr int interfaceSizes[] = { 75, 90, 100, 110, 125, 150, 175, 200 };

// The size Automatic finds for a screen, in percent: 100 whenever the system
// already scales the screen (a device pixel ratio over 1: Windows, macOS,
// Wayland) or the screen is of an ordinary density, whatever its size: a
// screen small in pixels has less room, not more. Above 100 only for a
// dense screen reported unscaled (4K at 100 % on X11), from its physical
// size when the monitor gives one; never over 150.
// `screenWidth` is the width of the screen in Qt's pixels, `systemScale`
// what the interface is already multiplied by for the system's text size
// (the logical DPI over 96), `physical` the size of the screen in
// millimetres (empty or absurd when the monitor does not say: ignored),
// `devicePixelRatio` the screen's.
int automaticInterfaceSize(int screenWidth, double systemScale, const QSizeF &physical,
                           double devicePixelRatio = 1.0);

// The choice nearest to a size in percent (a scale kept by an older
// version, a pinch)
int nearestInterfaceSize(double percent);

// The next larger (or smaller) choice, the same at the ends (the zoom keys)
int steppedInterfaceSize(int percent, bool larger);

// The size of the main window at the first start: 16:9, about two thirds of
// the screen, never under the design's 1280 x 720 at this scale when it
// fits, never over nine tenths of the area a window may use.
QSize defaultWindowSize(const QSize &available, double scale = 1.0);

// `wanted` inside `available`: moved in, and made smaller only when it is
// larger. `frame` is what the system draws around the rectangle (the title
// bar and the borders of a window given by its client area).
QRect fitted(const QRect &wanted, const QRect &available, const QMargins &frame = {});

// `size` placed beside `anchor` (on its left when `onLeft`, else its right,
// `gap` away) inside `available`: flipped to the opposite side when there is
// room there, else fitted inside `available` (overlapping the anchor's edge).
// `frame` is the window's decorations, as in `fitted()`.
QRect beside(const QRect &anchor, const QSize &size, const QRect &available,
             bool onLeft, int gap = 10, const QMargins &frame = {});

// Whether a window at `geometry` can be used on a screen whose usable area
// is `available`: not larger than it, its title bar on the screen (it may
// hang over an edge, as a window the user moved there).
bool reachable(const QRect &geometry, const QRect &available);

// The geometry a window saved maximized (or in fullscreen) comes back to:
// `saved`, unless it is as large as the area a window may use (0.9.19 and
// older kept the maximized size there when a copy was closed maximized
// twice in a row): then `size` in the middle of `available`, or the default
// size of that area when `size` takes more than nine tenths of it. A window
// sized by hand to fill that area and closed maximized or in fullscreen
// gets it too: the two cannot be told apart.
QRect normalOfMaximized(const QRect &saved, const QRect &available, const QSize &size);

// The small window of "Picture in Picture" (#410): at the bottom on the
// right of `available`, 16 from its edges, a quarter of it wide (never under
// 320 or over 640) and at most half as high, of the shape of `video` (16:9
// when it has none).
QRect pipGeometry(const QRect &available, const QSize &video);

// `geometry` in the shape of `video`: its longer side kept (a tall video
// after a wide one is as high as that one was wide, and the next wide one
// gets its size back), its bottom right corner kept (the small window sits
// in that corner of the screen). `margin` is the window's own on each side
// of what is seen of it (client side shadows).
QRect withVideoShape(QRect geometry, const QSize &video, int margin = 0);

// Every window of the application other than the main one (the dialogs of
// the interface, the detached play queue) is put inside its screen when it
// shows. `parent` owns the filter.
void install(QObject *parent);

}
