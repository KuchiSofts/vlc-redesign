// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later

// The mouse on the video (#366, #367): what the stored values of "Single
// click on the video" and "Double click on the video" mean.

#include "modules/gui/qt/util/mouse_actions.hpp"

#include <cassert>
#include <cstdio>

int main()
{
    using namespace vlc::mouseactions;

    // the values a profile had before there were actions keep their meaning:
    // 1 toggles fullscreen (what the reader gives when nothing is stored),
    // 0 does nothing, and so does an empty text, read as 0 before
    assert(!doubleClickTogglesFullscreen(""));
    assert(doubleClickTogglesFullscreen("1"));
    assert(doubleClickTogglesFullscreen("2"));
    assert(!doubleClickTogglesFullscreen("0"));
    assert(doubleClickActionName("").empty());
    assert(doubleClickActionName("0").empty());
    assert(doubleClickActionName("1").empty());

    // an action: no fullscreen, its name
    assert(!doubleClickTogglesFullscreen("key-play-pause"));
    assert(doubleClickActionName("key-play-pause") == "key-play-pause");
    // neither a number nor an action: nothing, as a text read as 0 was
    assert(!doubleClickTogglesFullscreen("true"));
    assert(doubleClickActionName("true").empty());
    assert(doubleClickActionName("key-").empty());
    assert(!doubleClickTogglesFullscreen("-1"));

    // what a single click does
    assert(clickDoes(true, "") == "key-play-pause");
    assert(clickDoes(false, "").empty());
    assert(clickDoes(false, "key-vol-mute") == "key-vol-mute");
    // (an action chosen turns VLC's own pause off; were it still on, the action is what is named)
    assert(clickDoes(true, "key-vol-mute") == "key-vol-mute");

    // #366: a double click plays or pauses while a single click does too.
    // The first click toggled: the second is dropped, the pair toggled once
    assert(secondClickDropped(true, "", "key-play-pause"));
    // the same action chosen for both
    assert(secondClickDropped(false, "key-vol-mute", "key-vol-mute"));
    // a single click that does nothing: the double click runs its action
    assert(!secondClickDropped(false, "", "key-play-pause"));
    // different actions: the second click stays a click, as with fullscreen
    assert(!secondClickDropped(true, "", "key-vol-mute"));
    assert(!secondClickDropped(false, "key-vol-mute", "key-play-pause"));
    // no action on the double click: never dropped (fullscreen, nothing)
    assert(!secondClickDropped(true, "", "1"));
    assert(!secondClickDropped(true, "", "0"));
    assert(!secondClickDropped(true, "", ""));

    std::puts("mouse-actions: ok");
    return 0;
}
