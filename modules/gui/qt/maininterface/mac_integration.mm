/*****************************************************************************
 * mac_integration.mm: the interface in macOS (Now Playing, media keys, Dock)
 *****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * Now Playing and the remote commands follow VLC's own macOS interface
 * (modules/gui/macosx/os-integration/VLCRemoteControlService.m, by
 * Carola Nitz and Felix Paul Kühne).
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

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

/* (the check(), verify() and require() of <AssertMacros.h> would clash with
 * C++ names) */
#ifndef __ASSERT_MACROS_DEFINE_VERSIONS_WITHOUT_UNDERSCORES
# define __ASSERT_MACROS_DEFINE_VERSIONS_WITHOUT_UNDERSCORES 0
#endif
#import <AppKit/AppKit.h>
#import <MediaPlayer/MediaPlayer.h>
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#import <objc/message.h>
#import <objc/runtime.h>

#include <sys/resource.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>

#include "mac_integration.hpp"

#include <QAction>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QGuiApplication>
#include <QLibraryInfo>
#include <QMenu>
#include <QPointer>
#include <QReadWriteLock>
#include <QUrl>
#include <QVersionNumber>
#include <QWindow>

#include "maininterface/mainctx.hpp"
#include "player/player_controller.hpp"
#include "playlist/playlist_controller.hpp"
#include "util/vlctick.hpp"

#if !__has_feature(objc_arc)
# error "mac_integration.mm is built with ARC (-fobjc-arc)"
#endif

/* (the background state of Darwin, <sys/resource.h>: hidden by some
 * feature macros) */
#ifndef PRIO_DARWIN_PROCESS
# define PRIO_DARWIN_PROCESS 4
#endif
#ifndef PRIO_DARWIN_BG
# define PRIO_DARWIN_BG 0x1000
#endif

using vlc::playlist::PlaylistController;

struct MacIntegration::Private
{
    qt_intf_t *intf = nullptr;
    PlayerController *player = nullptr;
    PlaylistController *playlist = nullptr;

    // the targets of the remote commands, removed with this object
    NSMutableArray *targets = nil;
    NSMutableArray *commands = nil;

    // Now Playing: the time told last, to tell it again only on a jump (the
    // system counts it on by the rate in between)
    double toldTime = -1.;
    double toldRate = 0.;
    QElapsedTimer toldAt;
    // the artwork of the item shown (loaded once per file)
    QString artworkPath;
    MPMediaItemArtwork *artwork = nil;

    std::unique_ptr<QMenu> dockMenu;
    QAction *playPause = nullptr;
    QAction *stop = nullptr;
    QAction *previous = nullptr;
    QAction *next = nullptr;
    QAction *mute = nullptr;

    bool playing() const
    {
        return player->getPlayingState() == PlayerController::PLAYING_STATE_PLAYING;
    }

    double timeSeconds() const
    {
        const VLCTime time = player->getTime();
        return time.valid() ? time.asMilliseconds() / 1000. : 0.;
    }

    void addCommand(MPRemoteCommand *command, MPRemoteCommandHandlerStatus (^handler)(MPRemoteCommandEvent *))
    {
        command.enabled = YES;
        id target = [command addTargetWithHandler:handler];
        if (target) {
            [targets addObject:target];
            [commands addObject:command];
        }
    }

    void subscribe()
    {
        targets = [NSMutableArray array];
        commands = [NSMutableArray array];
        MPRemoteCommandCenter *center = MPRemoteCommandCenter.sharedCommandCenter;
        PlayerController *const p = player;
        PlaylistController *const l = playlist;

        // (the ones VLC has no action for: off, as in VLC's macOS interface)
        center.ratingCommand.enabled = NO;
        center.likeCommand.enabled = NO;
        center.dislikeCommand.enabled = NO;
        center.bookmarkCommand.enabled = NO;
        center.enableLanguageOptionCommand.enabled = NO;
        center.disableLanguageOptionCommand.enabled = NO;
        center.seekForwardCommand.enabled = NO;
        center.seekBackwardCommand.enabled = NO;

        addCommand(center.playCommand, ^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent *) {
            if (l->isEmpty())
                return MPRemoteCommandHandlerStatusNoActionableNowPlayingItem;
            l->play();
            return MPRemoteCommandHandlerStatusSuccess;
        });
        addCommand(center.pauseCommand, ^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent *) {
            l->pause();
            return MPRemoteCommandHandlerStatusSuccess;
        });
        addCommand(center.togglePlayPauseCommand, ^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent *) {
            if (l->isEmpty())
                return MPRemoteCommandHandlerStatusNoActionableNowPlayingItem;
            l->togglePlayPause();
            return MPRemoteCommandHandlerStatusSuccess;
        });
        addCommand(center.stopCommand, ^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent *) {
            l->stop();
            return MPRemoteCommandHandlerStatusSuccess;
        });
        addCommand(center.nextTrackCommand, ^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent *) {
            if (!l->hasNext())
                return MPRemoteCommandHandlerStatusNoSuchContent;
            l->next();
            return MPRemoteCommandHandlerStatusSuccess;
        });
        addCommand(center.previousTrackCommand, ^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent *) {
            if (l->isEmpty())
                return MPRemoteCommandHandlerStatusNoSuchContent;
            l->prev();
            return MPRemoteCommandHandlerStatusSuccess;
        });

        // the jumps of the settings ("Short jump"), as the keys of VLC
        const int jump = std::max<int64_t>(1, var_InheritInteger(intf, "short-jump-size"));
        center.skipForwardCommand.preferredIntervals = @[@(jump)];
        center.skipBackwardCommand.preferredIntervals = @[@(jump)];
        addCommand(center.skipForwardCommand, ^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent *) {
            p->jumpFwd();
            return MPRemoteCommandHandlerStatusSuccess;
        });
        addCommand(center.skipBackwardCommand, ^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent *) {
            p->jumpBwd();
            return MPRemoteCommandHandlerStatusSuccess;
        });
        addCommand(center.changePlaybackPositionCommand, ^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent *event) {
            if (!p->isSeekable())
                return MPRemoteCommandHandlerStatusCommandFailed;
            const double seconds = ((MPChangePlaybackPositionCommandEvent *)event).positionTime;
            p->setTime(VLC_TICK_FROM_MS(std::llround(std::max(0., seconds) * 1000.)));
            return MPRemoteCommandHandlerStatusSuccess;
        });
        addCommand(center.changeRepeatModeCommand, ^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent *event) {
            switch (((MPChangeRepeatModeCommandEvent *)event).repeatType) {
            case MPRepeatTypeAll:
                l->setRepeatMode(PlaylistController::PLAYBACK_REPEAT_ALL);
                break;
            case MPRepeatTypeOne:
                l->setRepeatMode(PlaylistController::PLAYBACK_REPEAT_CURRENT);
                break;
            default:
                l->setRepeatMode(PlaylistController::PLAYBACK_REPEAT_NONE);
                break;
            }
            return MPRemoteCommandHandlerStatusSuccess;
        });
        addCommand(center.changeShuffleModeCommand, ^MPRemoteCommandHandlerStatus(MPRemoteCommandEvent *event) {
            l->setRandom(((MPChangeShuffleModeCommandEvent *)event).shuffleType != MPShuffleTypeOff);
            return MPRemoteCommandHandlerStatusSuccess;
        });
        updateOrder();
    }

    // Repeat and shuffle as they are now: what the system shows, and what a
    // remote counts its next mode from (left at "off", it never knew, #102)
    void updateOrder()
    {
        MPRemoteCommandCenter *center = MPRemoteCommandCenter.sharedCommandCenter;
        MPRepeatType repeat = MPRepeatTypeOff;
        switch (playlist->getRepeatMode()) {
        case PlaylistController::PLAYBACK_REPEAT_ALL:
            repeat = MPRepeatTypeAll;
            break;
        case PlaylistController::PLAYBACK_REPEAT_CURRENT:
            repeat = MPRepeatTypeOne;
            break;
        default:
            break;
        }
        center.changeRepeatModeCommand.currentRepeatType = repeat;
        center.changeShuffleModeCommand.currentShuffleType = playlist->isRandom() ? MPShuffleTypeItems
                                                                                  : MPShuffleTypeOff;
    }

    void unsubscribe()
    {
        for (NSUInteger i = 0; i < targets.count; ++i) {
            MPRemoteCommand *command = commands[i];
            [command removeTarget:targets[i]];
        }
        targets = nil;
        commands = nil;
        MPNowPlayingInfoCenter *info = MPNowPlayingInfoCenter.defaultCenter;
        info.nowPlayingInfo = nil;
        info.playbackState = MPNowPlayingPlaybackStateStopped;
    }

    void updateState()
    {
        MPNowPlayingInfoCenter *info = MPNowPlayingInfoCenter.defaultCenter;
        MPNowPlayingPlaybackState state;
        const char *name;
        switch (player->getPlayingState()) {
        case PlayerController::PLAYING_STATE_PLAYING:
            state = MPNowPlayingPlaybackStatePlaying;
            name = "playing";
            break;
        case PlayerController::PLAYING_STATE_PAUSED:
            state = MPNowPlayingPlaybackStatePaused;
            name = "paused";
            break;
        case PlayerController::PLAYING_STATE_STOPPING:
        case PlayerController::PLAYING_STATE_STOPPED:
            state = MPNowPlayingPlaybackStateStopped;
            name = "stopped";
            break;
        default:
            state = MPNowPlayingPlaybackStateUnknown;
            name = "unknown";
            break;
        }
        if (info.playbackState == state)
            return;
        info.playbackState = state;
        // (the launch test looks for it, ci/macos-smoke.sh)
        NSString *title = info.nowPlayingInfo[MPMediaItemPropertyTitle];
        msg_Dbg(intf, "macOS: Now Playing: %s%s%s", name, title ? ", " : "", title ? title.UTF8String : "");
    }

    // the time and rate in a copy of what Now Playing shows
    void putTime(NSMutableDictionary *dictionary)
    {
        toldTime = timeSeconds();
        toldRate = playing() ? player->getRate() : 0.;
        toldAt.start();
        dictionary[MPNowPlayingInfoPropertyElapsedPlaybackTime] = @(toldTime);
        dictionary[MPNowPlayingInfoPropertyPlaybackRate] = @(toldRate);
        dictionary[MPNowPlayingInfoPropertyDefaultPlaybackRate] = @(1.0);
    }

    void updateTime(bool always)
    {
        MPNowPlayingInfoCenter *info = MPNowPlayingInfoCenter.defaultCenter;
        if (!info.nowPlayingInfo)
            return;
        if (!always && toldAt.isValid()) {
            // where the system has it by now: told again past a second off
            const double expected = toldTime + toldRate * (toldAt.elapsed() / 1000.);
            if (std::fabs(timeSeconds() - expected) < 1.)
                return;
        }
        NSMutableDictionary *dictionary = [info.nowPlayingInfo mutableCopy];
        putTime(dictionary);
        info.nowPlayingInfo = dictionary;
    }

    MPMediaItemArtwork *artworkFor(const QUrl &url)
    {
        const QString path = url.isLocalFile() ? url.toLocalFile() : QString();
        if (path == artworkPath)
            return artwork;
        artworkPath = path;
        artwork = nil;
        if (path.isEmpty() || !QFileInfo::exists(path))
            return nil;
        NSImage *image = [[NSImage alloc] initWithContentsOfFile:path.toNSString()];
        if (!image || image.size.width <= 0 || image.size.height <= 0)
            return nil;
        // (the deployment target of the build is older than the app's
        // macOS 12)
        if (@available(macOS 10.13.2, *))
            artwork = [[MPMediaItemArtwork alloc] initWithBoundsSize:image.size
                                                      requestHandler:^NSImage *(CGSize) { return image; }];
        return artwork;
    }

    void updateMeta()
    {
        MPNowPlayingInfoCenter *info = MPNowPlayingInfoCenter.defaultCenter;
        if (!player->isStarted()) {
            info.nowPlayingInfo = nil;
            updateState();
            return;
        }
        NSMutableDictionary *dictionary = [NSMutableDictionary dictionary];
        QString title = player->getTitle();
        if (title.isEmpty())
            title = player->getName();
        dictionary[MPMediaItemPropertyTitle] = title.toNSString();
        const QString artist = player->getArtist();
        if (!artist.isEmpty())
            dictionary[MPMediaItemPropertyArtist] = artist.toNSString();
        const QString album = player->getAlbum();
        if (!album.isEmpty())
            dictionary[MPMediaItemPropertyAlbumTitle] = album.toNSString();
        const VLCDuration length = player->getLength();
        const bool live = !length.valid() || length.asMilliseconds() <= 0;
        if (!live)
            dictionary[MPMediaItemPropertyPlaybackDuration] = @(length.asMilliseconds() / 1000.);
        dictionary[MPNowPlayingInfoPropertyIsLiveStream] = @(live);
        dictionary[MPNowPlayingInfoPropertyMediaType] = @(player->hasVideoOutput() ? MPNowPlayingInfoMediaTypeVideo
                                                                                 : MPNowPlayingInfoMediaTypeAudio);
        if (MPMediaItemArtwork *art = artworkFor(player->getArtwork()))
            dictionary[MPMediaItemPropertyArtwork] = art;
        putTime(dictionary);
        info.nowPlayingInfo = dictionary;
        updateState();
    }

    void updateDockMenu()
    {
        if (!dockMenu)
            return;
        playPause->setText(playing() ? qtr("Pause") : qtr("Play"));
        // (the others too: the language may have changed)
        stop->setText(qtr("Stop"));
        previous->setText(qtr("Previous"));
        next->setText(qtr("Next"));
        mute->setText(qtr("Mute"));
        playPause->setEnabled(!playlist->isEmpty());
        stop->setEnabled(player->isStarted());
        previous->setEnabled(!playlist->isEmpty());
        next->setEnabled(playlist->hasNext());
        mute->setChecked(player->isMuted());
    }

    void makeDockMenu()
    {
        dockMenu = std::make_unique<QMenu>();
        PlayerController *const p = player;
        PlaylistController *const l = playlist;
        playPause = dockMenu->addAction(QString());
        QObject::connect(playPause, &QAction::triggered, l, [l]() { l->togglePlayPause(); });
        stop = dockMenu->addAction(QString());
        QObject::connect(stop, &QAction::triggered, l, [l]() { l->stop(); });
        previous = dockMenu->addAction(QString());
        QObject::connect(previous, &QAction::triggered, l, [l]() { l->prev(); });
        next = dockMenu->addAction(QString());
        QObject::connect(next, &QAction::triggered, l, [l]() { l->next(); });
        dockMenu->addSeparator();
        mute = dockMenu->addAction(QString());
        mute->setCheckable(true);
        QObject::connect(mute, &QAction::triggered, p, [p]() { p->toggleMuted(); });
        updateDockMenu();
        dockMenu->setAsDockMenu();
    }
};

MacIntegration::MacIntegration(qt_intf_t *intf, QWindow *window)
    : QObject(nullptr)
    , d(std::make_unique<Private>())
{
    Q_UNUSED(window);
    d->intf = intf;
    d->player = intf->p_mainPlayerController;
    d->playlist = intf->p_mainPlaylistController;
    if (!d->player || !d->playlist)
        return;

    d->subscribe();
    d->makeDockMenu();

    Private *const p = d.get();
    PlayerController *const player = d->player;
    PlaylistController *const playlist = d->playlist;
    connect(player, &PlayerController::playingStateChanged, this, [p]() {
        p->updateTime(true);
        p->updateState();
        p->updateDockMenu();
    });
    connect(player, &PlayerController::inputChanged, this, [p]() {
        p->updateMeta();
        p->updateDockMenu();
    });
    connect(player, &PlayerController::currentMetaChanged, this, [p]() { p->updateMeta(); });
    connect(player, &PlayerController::nameChanged, this, [p]() { p->updateMeta(); });
    connect(player, &PlayerController::lengthChanged, this, [p]() { p->updateMeta(); });
    connect(player, &PlayerController::hasVideoOutputChanged, this, [p]() { p->updateMeta(); });
    connect(player, &PlayerController::rateChanged, this, [p]() { p->updateTime(true); });
    connect(player, &PlayerController::timeChanged, this, [p]() { p->updateTime(false); });
    connect(player, &PlayerController::soundMuteChanged, this, [p]() { p->updateDockMenu(); });
    if (intf->p_mi)
        connect(intf->p_mi, &MainCtx::interfaceLanguageChanged, this, [p]() { p->updateDockMenu(); });
    connect(playlist, &PlaylistController::countChanged, this, [p]() { p->updateDockMenu(); });
    connect(playlist, &PlaylistController::hasNextChanged, this, [p]() { p->updateDockMenu(); });
    connect(playlist, &PlaylistController::hasPrevChanged, this, [p]() { p->updateDockMenu(); });
    connect(playlist, &PlaylistController::repeatModeChanged, this, [p]() { p->updateOrder(); });
    connect(playlist, &PlaylistController::randomChanged, this, [p]() { p->updateOrder(); });

    // A click on the Dock icon shows the window when it is hidden (started
    // with only the menu bar icon, closed to it), as the taskbar button
    // does on Windows. (Qt tells each click as the application active; the
    // launch's own activation is not one)
    bool launchPending = qGuiApp->applicationState() != Qt::ApplicationActive;
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this,
            [intf, launchPending](Qt::ApplicationState state) mutable {
        if (state != Qt::ApplicationActive)
            return;
        if (launchPending) {
            launchPending = false;
            return;
        }
        MainCtx *const ctx = intf->p_mi;
        if (ctx && ctx->interfaceVisibility() == QWindow::Hidden)
            emit ctx->setInterfaceVisibible(true, true);
    });

    d->updateMeta();
    QStringList items;
    for (const QAction *action : d->dockMenu->actions())
        if (!action->isSeparator())
            items.append(action->text());
    msg_Dbg(intf, "macOS: Now Playing and %lld remote commands ready; the Dock menu: %s",
            (long long)[d->commands count], qtu(items.join(QStringLiteral(", "))));
}

MacIntegration::~MacIntegration()
{
    // (the connections to this object go before what they reach)
    if (d->player)
        QObject::disconnect(d->player, nullptr, this, nullptr);
    if (d->playlist)
        QObject::disconnect(d->playlist, nullptr, this, nullptr);
    if (d->targets)
        d->unsubscribe();
}

void mac_platform::setProcessPriority(int priority)
{
    static int applied = 0;
    static id<NSObject> activity = nil;
    priority = std::clamp(priority, -2, 2);
    // (no lower priority that macOS lets a program take back: normal)
    if (priority == -1)
        priority = 0;
    if (priority == applied)
        return;
    setpriority(PRIO_DARWIN_PROCESS, 0, priority < 0 ? PRIO_DARWIN_BG : 0);
    if (activity) {
        [NSProcessInfo.processInfo endActivity:activity];
        activity = nil;
    }
    if (priority > 0) {
        // kept running at full speed (no App Nap, no timer coalescing),
        // the system still free to sleep when idle
        NSActivityOptions options = NSActivityUserInitiatedAllowingIdleSystemSleep;
        if (priority > 1)
            options |= NSActivityLatencyCritical;
        activity = [NSProcessInfo.processInfo beginActivityWithOptions:options
                                                                reason:@"Process priority of the settings"];
    }
    applied = priority;
}

QStringList mac_platform::graphicsAdapters()
{
    QStringList names;
    for (id<MTLDevice> device in MTLCopyAllDevices()) {
        QString name = QString::fromNSString(device.name).trimmed();
        if (device.removable)
            name += QStringLiteral(" (external)");
        else if (device.lowPower)
            name += QStringLiteral(" (integrated)");
        if (!name.isEmpty() && !names.contains(name))
            names.append(name);
    }
    return names;
}

// (sorted in place: a view taken out and added again may lose the keyboard;
// the other views keep the order they had, whatever the sort does with equals)
namespace {
struct ViewOrder
{
    NSArray<NSView *> * __unsafe_unretained before;
    NSView * __unsafe_unretained last;
};
}

static NSComparisonResult viewLast(__kindof NSView *a, __kindof NSView *b, void *context)
{
    const ViewOrder *order = static_cast<const ViewOrder *>(context);
    if (a == order->last)
        return NSOrderedDescending;
    if (b == order->last)
        return NSOrderedAscending;
    const NSUInteger first = [order->before indexOfObjectIdenticalTo:a];
    const NSUInteger second = [order->before indexOfObjectIdenticalTo:b];
    return first < second ? NSOrderedAscending : (first > second ? NSOrderedDescending : NSOrderedSame);
}

bool mac_platform::keepViewAbove(QWindow *top, QWindow *below)
{
    if (!top || !below || !top->handle() || !below->handle())
        return false;
    NSView *topView = (__bridge NSView *)reinterpret_cast<void *>(top->winId());
    NSView *belowView = (__bridge NSView *)reinterpret_cast<void *>(below->winId());
    NSView *parent = topView.superview;
    if (!parent || belowView.superview != parent)
        return false;
    NSArray<NSView *> *views = parent.subviews;
    const NSUInteger topIndex = [views indexOfObjectIdenticalTo:topView];
    const NSUInteger belowIndex = [views indexOfObjectIdenticalTo:belowView];
    if (topIndex == NSNotFound || belowIndex == NSNotFound || topIndex > belowIndex)
        return false;
    ViewOrder order = { views, topView };
    [parent sortSubviewsUsingFunction:viewLast context:&order];
    return true;
}

void mac_platform::setVideoBackdrop(QWindow *video, bool black)
{
    if (!video || !video->handle())
        return;
    NSView *view = (__bridge NSView *)reinterpret_cast<void *>(video->winId());
    view.wantsLayer = YES;
    view.layer.backgroundColor = black ? CGColorGetConstantColor(kCGColorBlack) : nullptr;
}

QString mac_platform::describeViews(QWindow *top, QWindow *below)
{
    if (!top || !below || !top->handle() || !below->handle())
        return QStringLiteral("no native views");
    NSView *topView = (__bridge NSView *)reinterpret_cast<void *>(top->winId());
    NSView *belowView = (__bridge NSView *)reinterpret_cast<void *>(below->winId());
    NSArray<NSView *> *views = topView.superview.subviews;
    const NSUInteger topIndex = views ? [views indexOfObjectIdenticalTo:topView] : NSNotFound;
    const NSUInteger belowIndex = views ? [views indexOfObjectIdenticalTo:belowView] : NSNotFound;
    NSWindow *window = topView.window;
    NSResponder *responder = window.firstResponder;
    return QStringLiteral("interface view %1 of %2, video view %3, window key %4 on screen %5, keyboard on %6")
        .arg(topIndex == NSNotFound ? -1 : int(topIndex)).arg(int(views.count))
        .arg(belowIndex == NSNotFound ? -1 : int(belowIndex))
        .arg(window.keyWindow ? 1 : 0)
        .arg((window.occlusionState & NSWindowOcclusionStateVisible) ? 1 : 0)
        .arg(responder ? QString::fromNSString(NSStringFromClass([responder class])) : QStringLiteral("nothing"));
}

namespace {
std::atomic<quint64> displaysOffMain { 0 };
// (the layer sampleDisplayLock() looked at last, and its displays on the main
// thread: any other view's display says nothing of this layer's lock)
std::atomic<void *> watchedLayer { nullptr };
std::atomic<quint64> watchedDisplaysOnMain { 0 };
IMP qtDisplayLayer = nullptr;

// The display lock of a Metal layer of Qt (-[QMetalLayer displayLock], a
// QReadWriteLock &: a pointer for the caller); null for any other layer
QReadWriteLock *displayLockOf(CALayer *layer)
{
    static const SEL selector = NSSelectorFromString(@"displayLock");
    if (!layer || ![layer respondsToSelector:selector])
        return nullptr;
    return ((QReadWriteLock *(*)(id, SEL))objc_msgSend)(layer, selector);
}

// -[QNSView displayLayer:] of Qt, then what Qt 6.11.3 adds to it: asked
// outside the main thread, Qt 6.8 only asks for another display on the main
// thread and returns, with the lock that marking the layer took still held.
// One level is given back on the main thread once this turn is over (the lock
// is recursive: the display asked for takes and gives back its own).
void displayLayerGivingTheLockBack(id self, SEL command, CALayer *layer)
{
    const bool onMain = NSThread.isMainThread;
    ((void (*)(id, SEL, CALayer *))qtDisplayLayer)(self, command, layer);
    if (onMain) {
        if ((__bridge void *)layer == watchedLayer.load())
            ++watchedDisplaysOnMain;
        return;
    }
    ++displaysOffMain;
    if (!displayLockOf(layer))
        return;
    dispatch_async(dispatch_get_main_queue(), ^{
        if (QReadWriteLock *lock = displayLockOf(layer))
            lock->unlock();
    });
}

CALayer *layerOf(QWindow *window)
{
    if (!window || !window->handle())
        return nil;
    NSView *view = (__bridge NSView *)reinterpret_cast<void *>(window->winId());
    return view.layer;
}
}

bool mac_platform::installDisplayLockFix()
{
    static bool tried = false;
    static bool installed = false;
    if (tried)
        return installed;
    tried = true;
    // (Qt gives the lock back itself from 6.11.3: twice would be wrong)
    if (QLibraryInfo::version() >= QVersionNumber(6, 11, 3))
        return false;
    Class view = NSClassFromString(@"QNSView");
    if (!view)
        return false;
    // (the method of QNSView itself, not one it inherits: only Qt's is wrapped)
    const SEL selector = @selector(displayLayer:);
    unsigned int count = 0;
    Method *methods = class_copyMethodList(view, &count);
    Method found = nullptr;
    // (the first of that name, as a message finds it)
    for (unsigned int i = 0; methods && i < count && !found; ++i)
        if (sel_isEqual(method_getName(methods[i]), selector))
            found = methods[i];
    free(methods);
    if (!found)
        return false;
    qtDisplayLayer = method_getImplementation(found);
    if (!qtDisplayLayer)
        return false;
    method_setImplementation(found, (IMP)displayLayerGivingTheLockBack);
    installed = true;
    return true;
}

mac_platform::DisplayCounts mac_platform::displayCounts()
{
    DisplayCounts counts;
    counts.offMain = displaysOffMain.load();
    counts.watchedOnMain = watchedDisplaysOnMain.load();
    return counts;
}

bool mac_platform::sampleDisplayLock(QWindow *window, int ms, QObject *context, std::function<void(bool)> done)
{
    CALayer *layer = layerOf(window);
    if (!displayLockOf(layer))
        return false;
    const QPointer<QObject> alive(context);
    watchedLayer.store((__bridge void *)layer);
    // (the layer is kept by the blocks, and its lock with it. The whole time
    // asked for, up to a deadline: the caller counts what the interface got
    // meanwhile, and a slow thread must not make the measurement longer)
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        bool everFree = false;
        // (a clock that only goes forward: a step of the wall clock must not
        // lengthen the measurement. The C++ one: CACurrentMediaTime would
        // need QuartzCore linked, which this plugin is not)
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(ms);
        do {
            QReadWriteLock *lock = displayLockOf(layer);
            if (lock && lock->tryLockForRead()) {
                lock->unlock();
                everFree = true;
            }
            [NSThread sleepForTimeInterval:0.05];
        } while (std::chrono::steady_clock::now() < deadline);
        dispatch_async(dispatch_get_main_queue(), ^{
            if (alive)
                done(everFree);
        });
    });
    return true;
}

bool mac_platform::releaseDisplayLock(QWindow *window)
{
    QReadWriteLock *lock = displayLockOf(layerOf(window));
    if (!lock)
        return false;
    lock->unlock();
    return true;
}

bool mac_platform::displayOutsideMainThreadForTest(QWindow *window)
{
    CALayer *layer = layerOf(window);
    if (!layer)
        return false;
    [layer setNeedsDisplay];
    // (the main thread waits here, two seconds at most: back in its run loop
    // it would display the layer itself, perhaps first, and nothing would be
    // displayed outside it. Not dispatch_sync, which may run the block on
    // this thread. Qt's own path outside the main thread only writes a
    // warning and queues to the main thread: nothing there waits for it.)
    dispatch_semaphore_t displayed = dispatch_semaphore_create(0);
    const quint64 before = displaysOffMain.load();
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        [layer displayIfNeeded];
        // (on the launch test's machines that did not reach the view: the
        // layer is then asked to display outright. Without the wrapper
        // nothing is counted, and it is asked both ways.)
        if (displaysOffMain.load() == before)
            [layer display];
        dispatch_semaphore_signal(displayed);
    });
    return dispatch_semaphore_wait(displayed, dispatch_time(DISPATCH_TIME_NOW, 2 * NSEC_PER_SEC)) == 0;
}

QList<QPair<QPoint, bool>> mac_platform::screensHdr()
{
    QList<QPair<QPoint, bool>> screens;
    NSArray<NSScreen *> *all = NSScreen.screens;
    if (all.count == 0)
        return screens;
    // AppKit counts from the bottom left of the main screen, Qt from its top
    // left
    const CGFloat height = all[0].frame.size.height;
    for (NSScreen *screen in all) {
        const NSRect frame = screen.frame;
        const QPoint topLeft(qRound(frame.origin.x), qRound(height - frame.origin.y - frame.size.height));
        bool hdr = false;
        if (@available(macOS 10.15, *))
            hdr = screen.maximumPotentialExtendedDynamicRangeColorComponentValue > 1.0;
        screens.append({ topLeft, hdr });
    }
    return screens;
}
