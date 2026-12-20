/*****************************************************************************
 * mac_integration.hpp: the interface in macOS (Now Playing, media keys, Dock)
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/
#ifndef MAC_INTEGRATION_HPP
#define MAC_INTEGRATION_HPP

#include <functional>

#include <QObject>
#include <QList>
#include <QPair>
#include <QPoint>
#include <QStringList>
#include <memory>

#include "qt.hpp"

class QWindow;

/* What Windows gives the interface through its taskbar and its media keys
 * (mainctx_win32.cpp), macOS gives through Now Playing and the Dock:
 * - the media keys, the Touch Bar, headphones and the Now Playing of Control
 *   Center (MPRemoteCommandCenter) play, pause, stop, go to the previous or
 *   next item, jump and seek;
 * - Now Playing shows the title, artist, album, artwork, length and time;
 * - the Dock menu has Play / Pause, Stop, Previous, Next and Mute, as the
 *   taskbar thumbnail has its buttons.
 * Made with the interface window (CompositorVideo), gone with it. */
class MacIntegration : public QObject
{
public:
    MacIntegration(qt_intf_t *intf, QWindow *window);
    ~MacIntegration() override;

private:
    struct Private;
    std::unique_ptr<Private> d;
};

namespace mac_platform
{
/* "Process priority" of the settings (-2 ... 2, MainCtx::loadPrefs). macOS
 * lets a program lower its priority and give it back (the background state
 * of Darwin) and ask to be kept responsive (an activity of the user: no App
 * Nap, no timer coalescing), never more without the administrator */
void setProcessPriority(int priority);

/* The graphics processors, by name ("Apple M2", "AMD Radeon Pro 5500M"),
 * for the bug report (util/redesign_feedback.cpp) */
QStringList graphicsAdapters();

/* Every screen, by the top left corner of each in the coordinates of Qt,
 * and whether it can show HDR (extended dynamic range) */
QList<QPair<QPoint, bool>> screensHdr();

// The view of the window `top` put back above the view of `below` in the
// window they share, when it is not (child windows are views on macOS).
// True when it had to be moved.
bool keepViewAbove(QWindow *top, QWindow *below);

// The view of the window that holds the video, black behind the picture, or
// clear again. The display of macOS covers the picture only: the bars beside
// a picture narrower than its area showed the colour of the window (#364).
// On the main thread.
void setVideoBackdrop(QWindow *video, bool black);

// How the two views of a window stand, for the log: which is above, whether
// the window is the key one and shown on the screen, who has the keyboard.
QString describeViews(QWindow *top, QWindow *below);

/* Issue #282. Qt takes a lock when a Metal layer is marked as needing display
 * and gives it back after the view has displayed it. Asked to display outside
 * the main thread (macOS may do so when a video output touches its OpenGL
 * context from its own thread: Qt's own comment), Qt 6.8 declines and keeps
 * the lock. While the main thread holds it, the interface is no longer given
 * its update requests (qcocoawindow.mm: the read lock is refused, to the
 * writer's own thread too) and a frame already rendered is not presented
 * (qrhimetal.mm); clicks still arrive. Qt gives the lock back on that path
 * from 6.11.3 (qtbase ba6380cc446, QTBUG-147933). installDisplayLockFix()
 * does the same for an older Qt, by wrapping -[QNSView displayLayer:]; true
 * when it is in place. Once, whatever the compositor. */
bool installDisplayLockFix();

// How often a view was asked to display outside the main thread, and how
// often the layer last looked at by sampleDisplayLock() was displayed on the
// main thread, since the fix was installed (zeros when it is not)
struct DisplayCounts
{
    quint64 offMain = 0;
    quint64 watchedOnMain = 0;
};
DisplayCounts displayCounts();

// Looks from another thread, for `ms` milliseconds, whether the display lock
// of the window's layer is ever free; `done` is then called on the main
// thread (not when `context` is gone). False, and nothing called, when the
// window has no such lock.
bool sampleDisplayLock(QWindow *window, int ms, QObject *context, std::function<void(bool everFree)> done);

// One level of that lock given back, on the main thread. Held by another
// thread, nothing changes (Qt writes a warning). False without such a lock.
bool releaseDisplayLock(QWindow *window);

// For the launch test: the window's layer is marked as needing display and
// displayed from another thread, as macOS does it in issue #282. True when
// that display was made (within two seconds).
bool displayOutsideMainThreadForTest(QWindow *window);
}

#endif // MAC_INTEGRATION_HPP
