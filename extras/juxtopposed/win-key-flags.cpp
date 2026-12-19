// Copyright (C) 2026 VLC authors and VideoLAN
// SPDX-License-Identifier: GPL-2.0-or-later

// The extended-key flag dropped from the keys that never carry it (#345): the
// messages as Windows gave them in the tests of the issue (lParam: repeat
// count 1, scan code in bits 16-23, extended in bit 24, up in bits 30-31).

#include "modules/gui/qt/util/win_key_flags.hpp"

#include <cassert>
#include <cstdio>
#include <initializer_list>

int main()
{
    using namespace vlc::winkeys;
    constexpr unsigned keyDown = 0x0100, keyUp = 0x0101, character = 0x0102, sysKeyDown = 0x0104, sysKeyUp = 0x0105;

    // E as a driver typed it: extended, no scan code. The flag goes, the rest stays
    assert(hasStrayExtendedFlag(keyDown, 0x45, 0x01000001));
    assert(withoutStrayExtendedFlag(keyDown, 0x45, 0x01000001) == 0x00000001);
    assert(withoutStrayExtendedFlag(keyUp, 0x45, static_cast<std::intptr_t>(0xC1000001)) == static_cast<std::intptr_t>(0xC0000001));
    // with its scan code (0x12), and with Alt held
    assert(withoutStrayExtendedFlag(keyDown, 0x45, 0x01120001) == 0x00120001);
    assert(withoutStrayExtendedFlag(sysKeyDown, 0x45, 0x21120001) == 0x20120001);
    assert(withoutStrayExtendedFlag(sysKeyUp, 0x45, static_cast<std::intptr_t>(0xC1120001)) == static_cast<std::intptr_t>(0xC0120001));

    // E from the keyboard: untouched
    assert(!hasStrayExtendedFlag(keyDown, 0x45, 0x00120001));
    assert(withoutStrayExtendedFlag(keyDown, 0x45, 0x00120001) == 0x00120001);

    // every digit, letter and punctuation key of the main block
    for (std::uintptr_t vk = 0x30; vk <= 0x39; ++vk)
        assert(hasStrayExtendedFlag(keyDown, vk, 0x01000001));
    for (std::uintptr_t vk = 0x41; vk <= 0x5A; ++vk)
        assert(hasStrayExtendedFlag(keyDown, vk, 0x01000001));
    for (std::uintptr_t vk : { 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF, 0xC0, 0xC1, 0xC2, 0xDB, 0xDC, 0xDD, 0xDE, 0xDF, 0xE2 })
        assert(hasStrayExtendedFlag(keyDown, vk, 0x01000001));
    // the keypad's decimal point and separator: Qt's table has no name for them either
    for (std::uintptr_t vk : { 0x6C, 0x6E })
        assert(hasStrayExtendedFlag(keyDown, vk, 0x01000001));

    // the keys whose extended flag is real keep it: the right Ctrl and Alt,
    // Enter of the keypad, the arrows and their block, the keypad's /, Num
    // Lock, the Windows and menu keys, the media keys
    for (std::uintptr_t vk : { 0x11, 0x12, 0x0D, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x2D, 0x2E,
                               0x6F, 0x90, 0x5B, 0x5C, 0x5D, 0xA3, 0xA5, 0xB0, 0xB1, 0xB2, 0xB3, 0xAD, 0xAE, 0xAF })
    {
        assert(!hasStrayExtendedFlag(keyDown, vk, 0x01000001));
        assert(withoutStrayExtendedFlag(keyDown, vk, 0x014D0001) == 0x014D0001);
    }
    // Space, Tab, Escape, Backspace, the keypad's digits and its * + - have
    // names of their own in Qt's table: left as they come
    for (std::uintptr_t vk : { 0x20, 0x09, 0x1B, 0x08, 0x60, 0x69, 0x6A, 0x6B, 0x6D })
        assert(!hasStrayExtendedFlag(keyDown, vk, 0x01000001));
    // the keys next to the ranges are not taken with them
    for (std::uintptr_t vk : { 0x2F, 0x3A, 0x40, 0x5B, 0x6F, 0xB9, 0xC3, 0xDA, 0xE0, 0xE1, 0xE3 })
        assert(!hasStrayExtendedFlag(keyDown, vk, 0x01000001));

    // only key messages: the character of the key and any other message keep
    // their lParam, whatever its bit 24
    assert(!hasStrayExtendedFlag(character, 0x65, 0x01000001));
    assert(withoutStrayExtendedFlag(character, 0x45, 0x01000001) == 0x01000001);
    assert(withoutStrayExtendedFlag(0x0200 /* WM_MOUSEMOVE */, 0x45, 0x01000001) == 0x01000001);
    assert(withoutStrayExtendedFlag(0x0319 /* WM_APPCOMMAND */, 0x45, 0x01000001) == 0x01000001);

    std::puts("win-key-flags: ok");
    return 0;
}
