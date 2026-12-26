/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *****************************************************************************/
#include "screen_fit.hpp"

#include <QtGlobal>
#include <QtMath>

#include <algorithm>
#include <cmath>
#include <iterator>

// (the geometry only: QtCore. The windows are in screen_fit_filter.cpp, so
// that the tests build this file by itself.)
namespace ScreenFit
{

int automaticInterfaceSize(int screenWidth, double systemScale, const QSizeF &physical,
                           double devicePixelRatio)
{
    // scaled by the system: its pixels are the size it wants them
    if (screenWidth <= 0 || devicePixelRatio > 1.01)
        return 100;
    // the width the interface has once the system's text size is applied
    const double scale = systemScale > 0.25 ? systemScale : 1.0;
    const double width = screenWidth / scale;

    // what the monitor says of its size: a laptop panel to a large TV
    const bool sized = physical.width() >= 100. && physical.height() >= 60.
                       && physical.width() <= 3000. && physical.height() <= 2000.;
    if (!sized)
        return 100;
    // pixels per inch as the interface sees them: about 96 on a desktop
    // monitor
    const double density = width / (physical.width() / 25.4);
    if (density <= 150.)
        return 100;
    // dense and left unscaled: the text as on a 120 dpi screen (to 5 %: the
    // sizes stay on whole pixels more often)
    return std::clamp(qRound(density / 120. * 100. / 5.) * 5, 100, 150);
}

int nearestInterfaceSize(double percent)
{
    int nearest = interfaceSizes[0];
    for (int size : interfaceSizes)
        if (std::fabs(size - percent) < std::fabs(nearest - percent))
            nearest = size;
    return nearest;
}

int steppedInterfaceSize(int percent, bool larger)
{
    const int count = int(std::size(interfaceSizes));
    if (larger)
    {
        for (int i = 0; i < count; ++i)
            if (interfaceSizes[i] > percent)
                return interfaceSizes[i];
        return interfaceSizes[count - 1];
    }
    for (int i = count - 1; i >= 0; --i)
        if (interfaceSizes[i] < percent)
            return interfaceSizes[i];
    return interfaceSizes[0];
}

QSize defaultWindowSize(const QSize &available, double scale)
{
    if (available.width() <= 0 || available.height() <= 0)
        return QSize(1280, 720);

    // two thirds of the width, three quarters of the height: the smaller
    // (an ultra-wide screen is not filled from top to bottom)
    double width = std::min(available.width() * 0.66,
                            available.height() * 0.75 * 16. / 9.);
    // the design's window at this scale
    width = std::max(width, 1280. * std::max(scale, 0.5));

    const double maxWidth = std::floor(available.width() * 0.9);
    const double maxHeight = std::floor(available.height() * 0.9);
    width = std::min(width, maxWidth);
    double height = width * 9. / 16.;
    if (height > maxHeight)
    {
        height = maxHeight;
        width = std::min(maxWidth, height * 16. / 9.);
    }
    return QSize(qRound(width), qRound(height));
}

QRect fitted(const QRect &wanted, const QRect &available, const QMargins &frame)
{
    if (!available.isValid() || !wanted.isValid())
        return wanted;

    // the window with its frame
    QRect outer = wanted.marginsAdded(frame);
    outer.setSize(outer.size().boundedTo(available.size()));
    if (outer.right() > available.right())
        outer.moveRight(available.right());
    if (outer.bottom() > available.bottom())
        outer.moveBottom(available.bottom());
    // the top left corner last: the title bar is what must be reached
    if (outer.left() < available.left())
        outer.moveLeft(available.left());
    if (outer.top() < available.top())
        outer.moveTop(available.top());
    return outer.marginsRemoved(frame);
}

QRect beside(const QRect &anchor, const QSize &size, const QRect &available,
             bool onLeft, int gap, const QMargins &frame)
{
    const int leftX = anchor.x() - size.width() - gap;
    const int rightX = anchor.x() + anchor.width() + gap;
    const int preferredX = onLeft ? leftX : rightX;
    if (!available.isValid() || !size.isValid())
        return QRect(QPoint(preferredX, anchor.y()), size);

    const auto fitsHorizontally = [&](int posX)
    {
        const int outerLeft = posX - frame.left();
        const int outerRight = posX + size.width() + frame.right() - 1;
        return outerLeft >= available.left() && outerRight <= available.right();
    };

    const int oppositeX = onLeft ? rightX : leftX;
    const int chosenX = fitsHorizontally(preferredX) ? preferredX
                      : fitsHorizontally(oppositeX)  ? oppositeX
                                                     : preferredX;
    return fitted(QRect(QPoint(chosenX, anchor.y()), size), available, frame);
}

bool reachable(const QRect &geometry, const QRect &available)
{
    if (!available.isValid() || !geometry.isValid())
        return false;
    if (geometry.width() > available.width() || geometry.height() > available.height())
        return false;
    // the strip a window is moved by: its top 40 pixels, at least 120 wide
    // on the screen (and not above it)
    const QRect bar(geometry.left(), geometry.top(), geometry.width(), 40);
    const QRect shown = bar.intersected(available);
    return geometry.top() >= available.top() - 8
           && shown.height() >= 32
           && shown.width() >= std::min(120, geometry.width());
}

QRect normalOfMaximized(const QRect &saved, const QRect &available, const QSize &size)
{
    if (size.isEmpty() || !available.isValid()
        || saved.width() < available.width() || saved.height() < available.height())
        return saved;
    // (`size` is the default of the screen the window was made on: a
    // smaller screen gets its own)
    const bool fits = size.width() <= available.width() * 9 / 10
                      && size.height() <= available.height() * 9 / 10;
    QRect normal(QPoint(), fits ? size : defaultWindowSize(available.size()));
    normal.moveCenter(available.center());
    return normal;
}

QRect pipGeometry(const QRect &available, const QSize &video)
{
    const int gap = 16;
    const QSize shape = video.isEmpty() ? QSize(16, 9) : video;
    const QSize size = shape.scaled(std::clamp(available.width() / 4, 320, 640),
                                    available.height() / 2, Qt::KeepAspectRatio);
    return QRect(available.right() + 1 - gap - size.width(),
                 available.bottom() + 1 - gap - size.height(), size.width(), size.height());
}

QRect withVideoShape(QRect geometry, const QSize &video, int margin)
{
    const QSize seen = geometry.size() - QSize(2 * margin, 2 * margin);
    if (video.isEmpty() || seen.isEmpty())
        return geometry;
    const int side = std::max(seen.width(), seen.height());
    const QSize size = video.scaled(side, side, Qt::KeepAspectRatio) + QSize(2 * margin, 2 * margin);
    geometry.setLeft(geometry.right() + 1 - size.width());
    geometry.setTop(geometry.bottom() + 1 - size.height());
    return geometry;
}

}
