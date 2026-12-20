/*****************************************************************************
 * Copyright (C) 2026 VLC authors and VideoLAN
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * ( at your option ) any later version.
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
#ifndef VLC_QT_MOUSE_ACTIONS_HPP
#define VLC_QT_MOUSE_ACTIONS_HPP

#include <string_view>

/* VLC Redesign: the mouse on the video (Settings, Controls, Mouse; issues
 * #366 and #367). A click, a double click and a middle click can each run an
 * action of VLC, named as its option ("key-play-pause"). Without one they
 * do what they always did. Only what is decided from the stored values is
 * here, so that it is tested without Qt (extras/juxtopposed/mouse-actions.cpp). */
namespace vlc
{
namespace mouseactions
{

/* "Double click on the video" is one stored value: "0" nothing, "1" toggle
 * fullscreen (the default), else the option of an action. A number is what
 * it was before there were actions: 0 nothing, any other fullscreen. */
inline bool isNumber(std::string_view stored)
{
    if (stored.empty())
        return false;
    for (const char c : stored)
        if (c < '0' || c > '9')
            return false;
    return true;
}

inline bool isZero(std::string_view stored)
{
    return isNumber(stored) && stored.find_first_not_of('0') == std::string_view::npos;
}

/* An action is an option of a hotkey: "key-" and its name */
inline bool isActionName(std::string_view stored)
{
    return stored.size() > 4 && stored.substr(0, 4) == "key-";
}

inline bool doubleClickTogglesFullscreen(std::string_view stored)
{
    // (a profile with nothing stored gets "1", the default, from its reader)
    return isNumber(stored) && !isZero(stored);
}

inline std::string_view doubleClickActionName(std::string_view stored)
{
    return isActionName(stored) ? stored : std::string_view();
}

/* What a single click does, as the option of an action: the action chosen,
 * else Play / Pause while VLC pauses on a click, else nothing */
inline std::string_view clickDoes(bool clickPauses, std::string_view clickAction)
{
    if (isActionName(clickAction))
        return clickAction;
    return clickPauses ? std::string_view("key-play-pause") : std::string_view();
}

/* A double click is two clicks: the first has done the single click's action
 * by the time the second comes. With the same action on both, the second
 * click is dropped and the pair has run the action once: a double click that
 * plays or pauses does not pause, play and pause again. With any other
 * action the second click stays a click, as it always was: a click that
 * pauses and a double click for fullscreen pause, go fullscreen and play. */
inline bool secondClickDropped(bool clickPauses, std::string_view clickAction,
                               std::string_view doubleClickStored)
{
    const std::string_view action = doubleClickActionName(doubleClickStored);
    return !action.empty() && action == clickDoes(clickPauses, clickAction);
}

} // namespace mouseactions
} // namespace vlc

#endif // VLC_QT_MOUSE_ACTIONS_HPP
