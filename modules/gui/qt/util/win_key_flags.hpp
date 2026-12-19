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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/
#ifndef VLC_QT_WIN_KEY_FLAGS_HPP
#define VLC_QT_WIN_KEY_FLAGS_HPP

// (VLC Redesign) A letter, digit or punctuation key that comes with the
// extended-key flag, as some jog/shuttle drivers and macro programs type it.
//
// Qt's Windows key mapper builds its table of a key from the first message it
// sees of that key (qwindowskeymapper.cpp, updatePossibleKeyCodes) and keeps
// it until the input language changes. For a message with the extended flag
// it asks ToUnicode with the scan code 0xE0xx, whose bit 15 means "key up" to
// ToUnicode: no character comes back, and Qt's own table has no name for
// these keys, so their base key stays empty. The shortcut map takes an empty
// key as a partial match of every shortcut and swallows that press and the
// one after it, without a key event, each time the key is pressed: the key
// did nothing until it had been pressed once on the keyboard first (#345).
//
// No keyboard sends these keys extended (the flag tells the right Ctrl and
// Alt, the arrows and their block, and the keypad's Enter and / from their
// twins), so the flag is dropped from their messages before Qt reads them.
//
// Plain integers, no Windows header: tested on every platform
// (extras/juxtopposed/win-key-flags.cpp).

#include <cstdint>

namespace vlc {
namespace winkeys {

// WM_KEYDOWN, WM_KEYUP, WM_SYSKEYDOWN, WM_SYSKEYUP
constexpr bool isKeyMessage(unsigned message) noexcept
{
    return message == 0x0100 || message == 0x0101 || message == 0x0104 || message == 0x0105;
}

// The keys that give a character, that Qt's table (KeyTbl) leaves without a
// name, and that have no extended twin: the digits and the letters (their
// virtual keys are their ASCII codes), the punctuation of the main block
// (VK_OEM_1 to VK_OEM_3, the two more of the Brazilian layout, VK_OEM_4 to
// VK_OEM_8, VK_OEM_102), and the keypad's decimal point and separator (the
// extended key at the decimal point's place is Delete, another virtual key)
constexpr bool isCharacterKey(std::uintptr_t virtualKey) noexcept
{
    return (virtualKey >= 0x30 && virtualKey <= 0x39)
        || (virtualKey >= 0x41 && virtualKey <= 0x5A)
        || virtualKey == 0x6C || virtualKey == 0x6E
        || (virtualKey >= 0xBA && virtualKey <= 0xC2)
        || (virtualKey >= 0xDB && virtualKey <= 0xDF)
        || virtualKey == 0xE2;
}

// The extended-key flag in the lParam of a key message (KF_EXTENDED << 16)
constexpr std::intptr_t extendedKeyFlag = 0x01000000;

// Whether this key message carries an extended flag no keyboard gives it
constexpr bool hasStrayExtendedFlag(unsigned message, std::uintptr_t virtualKey, std::intptr_t lParam) noexcept
{
    return isKeyMessage(message) && isCharacterKey(virtualKey) && (lParam & extendedKeyFlag) != 0;
}

// The lParam Qt may read: the same, without a stray extended flag
constexpr std::intptr_t withoutStrayExtendedFlag(unsigned message, std::uintptr_t virtualKey, std::intptr_t lParam) noexcept
{
    return hasStrayExtendedFlag(message, virtualKey, lParam) ? (lParam & ~extendedKeyFlag) : lParam;
}

} // namespace winkeys
} // namespace vlc

#endif // VLC_QT_WIN_KEY_FLAGS_HPP
