#!/bin/bash
# Copyright (C) 2026 VLC authors and VideoLAN
# SPDX-License-Identifier: GPL-2.0-or-later
#
# The launch test of a macOS build (the macOS build workflow; any Mac):
#   0. the bundle: every Mach-O signed, the icon, the translations, the Live
#      TV add-on (loaded by VLC: --list), the About badge of this Mac's
#      processor ("macOS Apple Silicon" / "macOS Intel"), the designer's
#      credit (CREDITS.txt, Juxtopposed);
#   1. headless: a generated clip played to its end with the dummy
#      interface, video and audio outputs;
#   2. the Qt interface: the app started, still running after 10 s, the
#      unified title bar on its window (the traffic lights in the top bar),
#      Now Playing, the media keys and the Dock menu, two global hotkeys
#      registered with macOS, then asked to quit over the rc interface; no
#      QML warning in its log; the options macOS has as Windows (-H);
#   3. the Qt interface playing the clip (reported, not counted);
#   3b. the picture of a clip on the screen, inside the main window (#364):
#      a clip of one green above one blue, a screenshot while it plays, the
#      two colours counted and the green looked for above the blue. Counted
#      on the CI Macs, which do show the video (it was the video's view that
#      sat outside its container, and this test excused it as a Mac without
#      a GPU); a note elsewhere, where the screen may not be ours to look at;
#   4. screenshots, not counted (kept with the logs): the main window in
#      the light and the dark appearance of macOS (the System theme follows
#      it), and About opened from the application menu (System Events: the
#      runner may refuse the accessibility). Help › Report a problem is
#      clicked the same way, and counted when it could be: its card opens.
#   5. the update in place (with a disk image): the release's checksums
#      checked with the key the app carries (verify-test.c with this Mac's
#      Security framework: good, and bad once changed), then the image's app
#      staged next to a copy and swapped in by the app's own
#      Resources/vlc-redesign-update.sh, as the updater does; the same from
#      the .app.zip beside the image (the updater's first choice, #117);
#   6. a playlist opened as Finder opens it (open -a: an Apple event, #84),
#      its clip opened;
#   6b. one more window (#283): a second copy started while the first runs
#      stays open beside it (the executable, and open -n -a as New Window);
#   6c. quit with the Videos page open (#364): no model of the media library
#      is deleted after it (the library's own line, looked for in every log);
#   7. memory: the Qt interface changing media every 0.6 s for SOAK_SECS
#      (240), its RSS and threads sampled; the trend after the warm-up is
#      reported, a growth of more than 64 MB fails it (a leak).
# A crash report of the app (~/Library/Logs/DiagnosticReports) fails it.
# NO_IPTV=1: a build made without the Live TV add-on (macos-build.sh -t).
#
#   extras/juxtopposed/ci/macos-smoke.sh <VLC Redesign.app | vlc-redesign-*.dmg> [work dir]

set -o pipefail
target=${1:?usage: macos-smoke.sh <app or dmg> [work dir]}
work=${2:-${TMPDIR:-/tmp}/vlc-macos-smoke}
rm -rf "$work"
mkdir -p "$work"
work=$(cd "$work" && pwd)
result=$work/result.txt
: > "$result"
failures=0
note() { echo "$*" | tee -a "$result"; }
fail() { failures=$((failures + 1)); note "FAIL: $*"; }

mount=
cleanup() { [ -z "$mount" ] || hdiutil detach "$mount" -quiet -force || true; }
trap cleanup EXIT

case $target in
    *.dmg)
        mount=$work/mount
        mkdir -p "$mount"
        hdiutil attach "$target" -nobrowse -readonly -mountpoint "$mount" -quiet || { echo "cannot open $target"; exit 1; }
        app=$(find "$mount" -maxdepth 1 -name '*.app' | head -n 1)
        [ -n "$app" ] || { echo "no app in $target"; exit 1; }
        # (run from a copy, as from /Applications; cp -R on purpose: it gives
        # each file a new date, as some ways of installing do, and the plugin
        # cache must hold anyway, checked below)
        cp -R "$app" "$work/"
        app=$work/$(basename "$app")
        hdiutil detach "$mount" -quiet -force || true
        mount=
        ;;
    *) app=$target ;;
esac
exe=$app/Contents/MacOS/$(/usr/libexec/PlistBuddy -c 'Print :CFBundleExecutable' "$app/Contents/Info.plist")
[ -x "$exe" ] || { echo "no executable in $app"; exit 1; }
note "launch test of $app ($(uname -m), macOS $(sw_vers -productVersion))"
codesign --verify --deep --strict "$app" && note "ok: signature" || fail "the signature does not verify"

# 0. The bundle
contents=$app/Contents
plist() { /usr/libexec/PlistBuddy -c "Print :$1" "$contents/Info.plist" 2>/dev/null; }
macho() { file -b "$1" | grep -q 'Mach-O'; }
# every Mach-O signed on its own (a plugin, a Qt plugin, a helper)
machos=0
unsigned=
while IFS= read -r -d '' f; do
    macho "$f" || continue
    machos=$((machos + 1))
    codesign --verify --strict "$f" 2>/dev/null || unsigned="$unsigned ${f#"$contents"/}"
done < <(find "$contents" -type f \( -perm -u+x -o -name '*.dylib' \) ! -path '*/_CodeSignature/*' -print0)
if [ -z "$unsigned" ] && [ "$machos" -ge 300 ]; then
    note "ok: the $machos binaries are signed"
else
    fail "$machos binaries, not signed:${unsigned:- (too few binaries)}"
fi
# the icon (the designer's logo, AppIcon.icns)
icon=$(plist CFBundleIconFile)
icon=${icon%.icns}
if [ -n "$icon" ] && [ "$(stat -f %z "$contents/Resources/$icon.icns" 2>/dev/null || echo 0)" -gt 20000 ]; then
    note "ok: icon $icon.icns ($(( $(stat -f %z "$contents/Resources/$icon.icns") / 1024 )) KB)"
else
    fail "no app icon (CFBundleIconFile \"$icon\")"
fi
note "bundle: $(plist CFBundleIdentifier) $(plist CFBundleShortVersionString), macOS $(plist LSMinimumSystemVersion) or later"
# the local network of macOS 15 (casting, the network's servers): the reason
# shown, and the Bonjour service of the Chromecasts
if [ -n "$(plist NSLocalNetworkUsageDescription)" ] && plist NSBonjourServices | grep -q '_googlecast._tcp'; then
    note "ok: the local network asked for (casting)"
else
    fail "no NSLocalNetworkUsageDescription or NSBonjourServices (casting on macOS 15)"
fi
# the translations (po/, as in the Windows package)
translations=$(find "$contents/Resources/share/locale" -name 'vlc.mo' 2>/dev/null | wc -l | tr -d ' ')
[ "$translations" -ge 20 ] && note "ok: $translations translations" || fail "only $translations translations in Resources/share/locale"

# 5. the update in place (redesign_updater.cpp, macos/vlc-redesign-update.sh)
updater=$app/Contents/Resources/vlc-redesign-update.sh
[ -x "$updater" ] && note "ok: the updater's helper is in the app" || fail "no Resources/vlc-redesign-update.sh"
root=$(cd "$(dirname "$0")/../../.." && pwd)
if [ -f "$root/extras/juxtopposed/signing/verify-test.c" ]     && clang -O2 -Wall -Wextra -I "$root/modules/gui/qt/util" "$root/extras/juxtopposed/signing/verify-test.c"         -o "$work/verify-test" > "$work/verify-test-build.log" 2>&1; then
    latest=https://github.com/KuchiSofts/vlc-redesign/releases/latest/download
    if curl -fsSL --retry 2 -o "$work/SHA256SUMS.txt" "$latest/SHA256SUMS.txt"         && curl -fsSL --retry 2 -o "$work/SHA256SUMS.txt.sig" "$latest/SHA256SUMS.txt.sig"; then
        good=$("$work/verify-test" "$work/SHA256SUMS.txt")
        [ "$good" = good ] && note "ok: the latest release's signature is good (Security framework)"             || fail "the latest release's signature is not accepted on macOS ($good)"
        { printf 'x'; cat "$work/SHA256SUMS.txt"; } > "$work/changed.txt"
        bad=$("$work/verify-test" "$work/changed.txt" "$work/SHA256SUMS.txt.sig")
        [ "$bad" = bad ] && note "ok: a changed SHA256SUMS.txt is refused" || fail "a changed SHA256SUMS.txt is accepted ($bad)"
    else
        note "note: the latest release's checksums could not be downloaded (signature not checked)"
    fi
else
    fail "verify-test.c does not build on macOS (see verify-test-build.log)"
fi
# update_with <dmg or app.zip> <name>: a copy of the app updated from it
update_with() {
    mkdir -p "$work/update"
    installed="$work/update/$(basename "$app")"
    cp -R "$app" "$installed"
    staged=$(/bin/sh "$updater" stage "$1" "$installed" 2> "$work/update-stage-$2.log")
    if [ $? = 0 ] && [ -d "$staged" ] && codesign --verify --deep --strict "$staged" 2>/dev/null; then
        note "ok: the update from the $2 is staged next to the app, its signature intact"
        true & gone=$!; wait $gone
        # (issue #283) one more copy still running from the app: nothing is swapped under it (exit 6, the
        # staged update and the app left as they are); once, with the disk image
        if [ "$2" = "disk image" ]; then
            "$installed/Contents/MacOS/$(basename "$exe")" -I dummy --aout=dummy --no-media-library vlc://pause:120 \
                > "$work/update-busy.out" 2>&1 &
            busy=$!
            sleep 4
            VLC_REDESIGN_UPDATE_NO_OPEN=1 /bin/sh "$updater" apply "$gone" "$staged" "$installed" 2> "$work/update-busy.log"
            busy_code=$?
            if kill -0 "$busy" 2>/dev/null && [ "$busy_code" = 6 ] && [ -d "$staged" ] && [ -d "$installed" ] \
                && grep -q 'another window' "$work/update-busy.log"; then
                note "ok: the update is not swapped in while another copy runs from the app (exit 6)"
            else
                fail "the update did not wait for a copy running from the app (exit $busy_code, the copy $(kill -0 "$busy" 2>/dev/null && echo running || echo gone): $(head -n 2 "$work/update-busy.log" | tr '\n' ' '))"
            fi
            kill "$busy" 2>/dev/null
            sleep 1
            kill -9 "$busy" 2>/dev/null
            wait "$busy" 2>/dev/null
        fi
        if VLC_REDESIGN_UPDATE_NO_OPEN=1 /bin/sh "$updater" apply "$gone" "$staged" "$installed" 2> "$work/update-apply-$2.log"                 && [ ! -e "$staged" ] && [ ! -e "$work/update/.vlc-redesign-old.app" ]                 && codesign --verify --deep --strict "$installed" 2>/dev/null; then
            note "ok: the update from the $2 is swapped in (the old app removed, the new one's signature intact)"
        else
            fail "the update from the $2 was not swapped in (see update-apply-$2.log)"
        fi
    else
        fail "the update from the $2 could not be staged (see update-stage-$2.log)"
    fi
    rm -rf "$work/update"
}
case $target in
    *.dmg)
        if [ -x "$updater" ]; then
            update_with "$target" "disk image"
            # (#117) the application's zip beside it, which the updater takes first
            archive=${target%.dmg}.app.zip
            if [ -f "$archive" ]; then
                update_with "$archive" zip
            else
                fail "no $(basename "$archive") beside the disk image"
            fi
        fi
        ;;
esac
# the About badge of this processor, in the interface (a UTF-16 string of Qt)
case $(uname -m) in
    arm64) badge="macOS Apple Silicon"; other="macOS Intel" ;;
    *) badge="macOS Intel"; other="macOS Apple Silicon" ;;
esac
has_text() {
    python3 - "$1" "$2" <<'EOF'
import sys
data = open(sys.argv[1], 'rb').read()
text = sys.argv[2]
sys.exit(0 if text.encode('utf-16-le') in data or text.encode() in data else 1)
EOF
}
qtplugin=$contents/Frameworks/plugins/libqt_plugin.dylib
# (the other name is in the plugin too, in the platform list About shows:
# about.png below shows the badge drawn)
if has_text "$qtplugin" "$badge"; then
    note "ok: About badge \"$badge\""
else
    fail "the About badge \"$badge\" is not in the Qt plugin"
fi
# the designer's credit (CC BY 4.0), with the app and in About
if grep -q Juxtopposed "$contents/Resources/CREDITS.txt" 2>/dev/null; then
    note "ok: designer credited (CREDITS.txt)"
else
    fail "no Resources/CREDITS.txt naming Juxtopposed"
fi
[ -f "$contents/Resources/licenses/Inter-OFL.txt" ] || fail "no licence of the Inter font (Resources/licenses)"
# the Live TV (IPTV) add-on: there, and a plugin VLC loads
if [ -z "$NO_IPTV" ]; then
    if [ -f "$contents/Frameworks/plugins/libiptv_plugin.dylib" ]; then
        if "$exe" --intf=dummy --no-qt-privacy-ask --list 2>/dev/null | grep -qwE '^ *iptv'; then
            note "ok: Live TV add-on (libiptv_plugin.dylib) loaded"
        else
            fail "the Live TV add-on is in the app but VLC does not list the iptv module"
        fi
    else
        fail "no Live TV add-on (Frameworks/plugins/libiptv_plugin.dylib)"
    fi
elif [ -f "$contents/Frameworks/plugins/libiptv_plugin.dylib" ]; then
    fail "NO_IPTV: the Live TV add-on is in the app"
else
    note "ok: no Live TV add-on (NO_IPTV)"
fi
# the settings Windows has that macOS has too: VLC's own proxy (before the
# system's, src/darwin/netconf.m) and adding the files opened from Finder
# to the playlist
options=$("$exe" --intf=dummy --no-qt-privacy-ask -H 2>/dev/null || true)
for option in http-proxy http-proxy-pwd playlist-enqueue; do
    # (a here-string: with pipefail, grep -q leaving early fails the echo)
    grep -qE -- "--$option[ =,]" <<< "$options" && note "ok: the option $option" \
        || fail "no option $option on macOS"
done

# A clip VLC reads without a decoder: 2 s of 320 x 240 YUV 4:2:0 at 25 fps
# (Y4M), a bar moving across it
clip=$work/clip.y4m
python3 - "$clip" <<'EOF'
import sys
w, h, frames = 320, 240, 50
with open(sys.argv[1], 'wb') as f:
    f.write(b'YUV4MPEG2 W%d H%d F25:1 Ip A1:1 C420jpeg\n' % (w, h))
    chroma = bytes([128]) * (w * h // 4)
    for i in range(frames):
        bar = i * (w - 32) // frames
        row = bytes(235 if bar <= x < bar + 32 else 16 for x in range(w))
        f.write(b'FRAME\n' + row * h + chroma + chroma)
EOF

reports_before=$(ls ~/Library/Logs/DiagnosticReports 2>/dev/null | sort)

# Starts the app in the background: $pid, its log $work/<name>.log
start() {
    local name=$1; shift
    "$exe" --verbose=2 --file-logging --logfile="$work/$name.log" --no-qt-privacy-ask "$@" \
        > "$work/$name.out" 2>&1 &
    pid=$!
}
# Waits for $pid for up to $2 s; its exit code, 124 if it had to be killed
wait_exit() {
    local pid=$1 tenths=$(( $2 * 10 ))
    while [ $tenths -gt 0 ]; do
        if ! kill -0 "$pid" 2>/dev/null; then
            wait "$pid"
            return $?
        fi
        sleep 0.1
        tenths=$((tenths - 1))
    done
    kill "$pid" 2>/dev/null
    sleep 2
    kill -9 "$pid" 2>/dev/null
    wait "$pid" 2>/dev/null
    return 124
}
has() { grep -qF -- "$2" "$work/$1.log" 2>/dev/null; }
qml_warnings() {
    grep -E 'qt (generic )?(warning|error|critical).*qrc:' "$work/$1.log" 2>/dev/null
}

# 1. Headless
start headless --intf=dummy --vout=dummy --aout=dummy --play-and-exit "$clip"
wait_exit $pid 60
code=$?
[ $code = 0 ] && note "ok: headless playback ended (exit code 0)" || fail "headless playback: exit code $code"
has headless 'EOF reached' && note "ok: EOF reached" || fail "headless: the clip did not play to its end"

# 2. The Qt interface
port=4212
# (two global hotkeys: a function key, a letter of the keyboard layout)
start interface --extraintf=rc --rc-host=127.0.0.1:$port --aout=dummy \
    --global-key-play-pause=Ctrl+Alt+F9 --global-key-stop=Ctrl+Alt+s
sleep 10
if kill -0 $pid 2>/dev/null; then
    note "ok: the Qt interface still runs after 10 s"
    # what the window looks like (kept with the logs; not a check: the
    # runner may refuse the screen recording)
    screencapture -x "$work/interface.png" 2>/dev/null || true
else
    wait $pid
    fail "the app ended within 10 s (exit code $?)"
fi
grep -E 'using interface module "qt"' "$work/interface.log" > /dev/null \
    && note "ok: the Qt interface was loaded" || fail "the Qt interface was not loaded"
# the unified title bar (maininterface/macos_titlebar.cpp): the traffic
# lights in the redesign's top bar, the only bar of the window. Waited for
# (up to 20 s more): on the slow Intel runner the window, and its line, came
# after the 10 s above now and then, though the bar was there
for _ in $(seq 1 40); do
    grep -q 'unified title bar:' "$work/interface.log" 2>/dev/null && break
    kill -0 $pid 2>/dev/null || break
    sleep 0.5
done
if line=$(grep -m 1 'unified title bar:' "$work/interface.log"); then
    note "ok: ${line#*: }"
else
    fail "no unified title bar on the window (the system's title bar above the redesign's)"
fi
# the plugin cache of the app read as it is at every start (src/modules/bank.c:
# by size in an app; out of date, every start read all the plugins again)
if grep -l 'stale plugins cache' "$work"/*.log > /dev/null 2>&1; then
    fail "the plugin cache is out of date: $(cat "$work"/*.log | grep -c 'stale plugins cache') plugins read again"
else
    note "ok: the plugin cache holds (no plugin read again)"
fi
grep -E 'Qt check failed|cannot start any interface' "$work/interface.log" "$work/interface.out" \
    && fail "Qt did not start"
# what Windows has in its taskbar and media keys (maininterface/
# mac_integration.mm): Now Playing, the remote commands, the Dock menu
if line=$(grep -m 1 'macOS: Now Playing and' "$work/interface.log"); then
    note "ok: ${line#*macOS: }"
    case "$line" in
        *"the Dock menu: "*Stop*Mute*) ;;
        *) fail "the Dock menu is not complete ($line)" ;;
    esac
else
    fail "no Now Playing, media keys and Dock menu (mac_integration.mm)"
fi
# the global hotkeys (modules/control/globalhotkeys/macosx.c), as on Windows
if line=$(grep -m 1 'global hotkeys registered with macOS' "$work/interface.log"); then
    case "$line" in
        *"2 global hotkeys registered with macOS (of 2)"*) note "ok: ${line#*debug: }" ;;
        *) fail "not every global hotkey was registered ($line)" ;;
    esac
else
    fail "no global hotkeys on macOS (macosx_hotkeys)"
fi
printf 'quit\n' | nc -w 2 127.0.0.1 $port > /dev/null 2>&1 || fail "rc interface: no answer"
wait_exit $pid 30
code=$?
[ $code = 0 ] && note "ok: the interface quit (exit code 0)" || fail "the interface: exit code $code"
if warnings=$(qml_warnings interface); then
    fail "$(echo "$warnings" | wc -l | tr -d ' ') QML warnings"
    echo "$warnings" | head -n 20 | tee -a "$result"
else
    note "ok: no QML warning"
fi

# 3. The Qt interface playing the clip (not counted)
start playback --aout=dummy --play-and-exit "$clip"
wait_exit $pid 60
code=$?
if [ $code = 0 ] && has playback 'Received first picture'; then
    note "ok: the Qt interface played the clip"
    # Now Playing told the system (Control Center, the media keys)
    has playback 'macOS: Now Playing: playing' && note "ok: Now Playing showed the clip playing" \
        || fail "Now Playing was not told the clip plays"
else
    note "note: the Qt interface did not play the clip (exit code $code)"
fi
qml_warnings playback | head -n 20 | sed 's/^/note: /' | tee -a "$result"

# 3b. The picture on the screen, inside the main window (#364)
halves=$work/halves.y4m
python3 - "$halves" <<'PYEOF'
import sys
# 10 s of 320 x 240 at 5 fps, read without a decoder: the top half one green
# (Y 150, U 44, V 21: red 0, green 255, blue 1), the bottom half one blue
# (Y 41, U 240, V 110: red 0, green 0, blue 255)
w, h, frames = 320, 240, 50
luma, chroma = w * h // 2, w * h // 8
frame = (b'FRAME\n'
         + bytes([150]) * luma + bytes([41]) * luma
         + bytes([44]) * chroma + bytes([240]) * chroma
         + bytes([21]) * chroma + bytes([110]) * chroma)
with open(sys.argv[1], 'wb') as f:
    f.write(b'YUV4MPEG2 W%d H%d F5:1 Ip A1:1 C420jpeg\n' % (w, h))
    for _ in range(frames):
        f.write(frame)
PYEOF
# What a screenshot holds of that clip: how much of the screen is its green or
# its blue, in thousandths, and whether the green is above the blue. (A colour
# is taken by how far it stands above the two others, whatever the profile of
# the screen did to it. Without the clip the screens of the CI Macs hold under
# 10, the Dock's icons; the picture in the default window is over 250.)
picture_seen() {
    sips -s format bmp "$1" --out "$1.bmp" > /dev/null 2>&1 || return 1
    python3 - "$1.bmp" <<'PYEOF'
import struct, sys
data = open(sys.argv[1], 'rb').read()
offset, = struct.unpack_from('<I', data, 10)
width, height, _, bits, compression = struct.unpack_from('<iiHHI', data, 18)
if bits not in (24, 32) or compression not in (0, 3) or width <= 0 or not height:
    sys.exit(1)
# the bytes of red, green and blue in a pixel: blue first, or as the masks say
red, green, blue = 2, 1, 0
if compression == 3:
    masks = struct.unpack_from('<III', data, 54)
    if not all(masks):
        sys.exit(1)
    red, green, blue = [(mask.bit_length() - 1) // 8 for mask in masks]
step = bits // 8
row = (width * step + 3) & ~3
greens = blues = total = green_rows = blue_rows = 0
for y in range(0, abs(height), 2):
    line = offset + y * row
    # (the rows are stored bottom first, unless the height is negative)
    top = y if height < 0 else abs(height) - 1 - y
    for x in range(0, width, 2):
        pixel = data[line + x * step:line + x * step + step]
        r, g, b = pixel[red], pixel[green], pixel[blue]
        total += 1
        if g - max(r, b) > 80:
            greens += 1
            green_rows += top
        elif b - max(r, g) > 80:
            blues += 1
            blue_rows += top
way = 'one-colour'
if greens and blues:
    way = 'upright' if green_rows / greens < blue_rows / blues else 'upside-down'
print((greens + blues) * 1000 // max(total, 1), way)
PYEOF
}
start picture --extraintf=rc --rc-host=127.0.0.1:$port --aout=dummy --loop "$halves"
# the first picture, waited for (up to 40 s: the window of the Intel runner
# comes late now and then)
for _ in $(seq 1 80); do
    has picture 'Received first picture' && break
    kill -0 $pid 2>/dev/null || break
    sleep 0.5
done
seen=
for try in 1 2 3; do
    sleep 4
    if ! kill -0 $pid 2>/dev/null; then
        seen=dead
        break
    fi
    perl -e 'alarm 15; exec @ARGV' osascript \
        -e "tell application \"System Events\" to set frontmost of (first process whose unix id is $pid) to true" \
        > /dev/null 2>&1 || true
    sleep 1
    if ! screencapture -x "$work/picture.png" 2>/dev/null; then
        seen=none
        break
    fi
    seen=$(picture_seen "$work/picture.png") || { seen=none; break; }
    [ "${seen%% *}" -ge 60 ] && break
done
printf 'quit\n' | nc -w 2 127.0.0.1 $port > /dev/null 2>&1 || true
wait_exit $pid 30
code=$?
# (counted where the screen is known to be ours: the CI Macs)
missing() { if [ -n "${GITHUB_ACTIONS:-}" ]; then fail "$1"; else note "note: $1"; fi; }
case $seen in
    dead) fail "the app ended while the two-colour clip played (exit code $code)" ;;
    none) missing "the picture on the screen was not looked at (no screenshot that can be read)" ;;
    *)  share=${seen%% *}
        way=${seen##* }
        [ $code = 0 ] || fail "the app playing the two-colour clip: exit code $code"
        if [ "$share" -lt 60 ]; then
            missing "the video area shows no picture ($share/1000 of the screen is the clip's; see picture.png)"
        elif [ "$way" = upright ]; then
            note "ok: the picture of the clip shows inside the main window, the right way up ($share/1000 of the screen)"
        else
            fail "the picture of the clip inside the main window is $way ($share/1000 of the screen; see picture.png)"
        fi ;;
esac

# 4. Screenshots (not counted): the main window in the light and the dark
# appearance (the System theme follows macOS), then About from the
# application menu
appearance=$(defaults read -g AppleInterfaceStyle 2>/dev/null || true)
# (System Events switches the running system and tells every app; the
# defaults key alone changed nothing: "main-dark.png" was light until 0.6.9)
set_appearance() {
    if [ "$1" = dark ]; then on=true; else on=false; fi
    if ! osascript -e "tell application \"System Events\" to tell appearance preferences to set dark mode to $on" \
            > /dev/null 2>&1; then
        if [ "$1" = dark ]; then defaults write -g AppleInterfaceStyle Dark
        else defaults delete -g AppleInterfaceStyle 2>/dev/null || true; fi
    fi
    sleep 2
    now=$(osascript -e 'tell application "System Events" to tell appearance preferences to get dark mode' 2>/dev/null)
    note "note: macOS appearance for the $1 screenshot: dark mode ${now:-unknown}"
}
app_name=$(basename "$exe")
for look in light dark; do
    set_appearance $look
    start "main-$look" --extraintf=rc --rc-host=127.0.0.1:$port --aout=dummy --qt-embedded-open
    sleep 8
    if kill -0 $pid 2>/dev/null; then
        osascript -e "tell application \"System Events\" to set frontmost of (first process whose unix id is $pid) to true" \
            > /dev/null 2>&1 || true
        sleep 1
        screencapture -x "$work/main-$look.png" 2>/dev/null && note "screenshot: main-$look.png" \
            || note "note: no screenshot of the $look window (screen recording refused)"
        if [ $look = light ]; then
            # Help › Report a problem (qt.cpp): the item did nothing until
            # 0.7.1, its object was looked for where it never is. Counted
            # when System Events could click it: the card opens then.
            if osascript -e "tell application \"System Events\" to tell (first process whose unix id is $pid) to click menu item \"Report a problem\" of menu 1 of menu bar item \"Help\" of menu bar 1" \
                    > "$work/report.out" 2>&1; then
                sleep 3
                screencapture -x "$work/report.png" 2>/dev/null && note "screenshot: report.png"
                if has "main-$look" 'macOS: Help menu: Report a problem (no interface yet)'; then
                    fail "Help › Report a problem found no interface to open its card in"
                elif has "main-$look" 'macOS: Help menu: Report a problem'; then
                    note "ok: Help › Report a problem opened its card"
                else
                    fail "Help › Report a problem did nothing"
                fi
                # (the card closed: the dark run starts from the main window)
                osascript -e "tell application \"System Events\" to key code 53" > /dev/null 2>&1 || true
            else
                note "note: Help › Report a problem not clicked (System Events: $(head -n 1 "$work/report.out"))"
            fi
            # Playback › Renderer › <Local> in the bar at the top of the
            # screen (#364: a cast device picked there did nothing, and the
            # Mac stopped answering when the search's countdown ended). A
            # note until a run has shown that System Events reaches an item
            # of a submenu; counted after that. (Bounded: an app that stopped
            # answering in that menu would hold the step for two minutes.)
            if perl -e 'alarm 20; exec @ARGV' osascript -e "tell application \"System Events\" to tell (first process whose unix id is $pid) to click menu item \"<Local>\" of menu 1 of menu item \"Renderer\" of menu 1 of menu bar item \"Playback\" of menu bar 1" \
                    > "$work/renderer.out" 2>&1; then
                sleep 2
                if has "main-$look" 'renderer menu: <Local> picked'; then
                    note "ok: Playback › Renderer › <Local> in the menu bar"
                else
                    note "note: Playback › Renderer › <Local> in the menu bar: clicked, no line in the log"
                fi
            else
                rc=$?
                if [ "$rc" -eq 142 ]; then
                    # (the alarm: the app, or System Events, did not answer)
                    note "note: Playback › Renderer in the menu bar: no answer in 20 seconds"
                else
                    note "note: Playback › Renderer not clicked (System Events: $(head -n 1 "$work/renderer.out"))"
                fi
            fi
            # Media › Open Disc with the file browser inside the window
            # (--qt-embedded-open above): building that browser ended 0.9.18
            # (discussion #381). Counted when System Events could click it.
            if osascript -e "tell application \"System Events\" to tell (first process whose unix id is $pid) to click (first menu item of menu 1 of menu bar item \"Media\" of menu bar 1 whose name starts with \"Open Disc\")" \
                    > "$work/disc.out" 2>&1; then
                sleep 3
                screencapture -x "$work/disc.png" 2>/dev/null && note "screenshot: disc.png"
                if kill -0 $pid 2>/dev/null; then note "ok: Media › Open Disc with the file browser inside its window"
                else fail "Media › Open Disc with the file browser inside its window ended the app"; fi
            else
                note "note: Media › Open Disc not clicked (System Events: $(head -n 1 "$work/disc.out"))"
            fi
        fi
        if [ $look = dark ]; then
            # About: the first item of the application menu (qt.cpp)
            if osascript -e "tell application \"System Events\" to tell (first process whose unix id is $pid) to click menu item 1 of menu 1 of menu bar item 2 of menu bar 1" \
                    > "$work/about.out" 2>&1; then
                sleep 3
                screencapture -x "$work/about.png" 2>/dev/null && note "screenshot: about.png"
            else
                note "note: About not opened (System Events: $(head -n 1 "$work/about.out"))"
            fi
        fi
        printf 'quit\n' | nc -w 2 127.0.0.1 $port > /dev/null 2>&1 || true
        wait_exit $pid 30 > /dev/null || true
    else
        note "note: the $look run ended early"
    fi
done
# the Mac's own appearance again
if [ "$appearance" = Dark ]; then set_appearance dark; else set_appearance light; fi
note "note: $app_name screenshots in $work"

# 6. A playlist opened as Finder opens it (#84, #85): LaunchServices sends
# the file as an Apple event, not as an argument (util/mac_open_documents.cpp,
# util/file_open_spy.hpp); the clip it lists is opened. The app is launched
# as Finder launches it, without arguments (`open --args` makes a launch
# without the file): the log and the remote control come from the settings
# file, put back as it was afterwards
list="$work/finder list.m3u"
printf '#EXTM3U\n#EXTINF:2,Moving bar\nclip.y4m\n' > "$list"
rc_dir="$HOME/Library/Preferences/org.kuchisofts.vlcredesign"
mkdir -p "$rc_dir"
rc_saved=
if [ -f "$rc_dir/vlcrc" ]; then cp "$rc_dir/vlcrc" "$work/vlcrc.saved"; rc_saved=1; fi
printf '\nfile-logging=1\nlogfile=%s\nlog-verbose=2\nverbose=2\nqt-privacy-ask=0\nextraintf=rc\nrc-host=127.0.0.1:%s\naout=dummy\n' \
    "$work/finder.log" "$port" >> "$rc_dir/vlcrc"
played() { grep -q 'clip.y4m'"'"' successfully opened' "$work/finder.log" 2>/dev/null; }
opened() { grep -c 'files opened by the system:' "$work/finder.log" 2>/dev/null || true; }
t0=$(date '+%Y-%m-%d %H:%M:%S')
open -a "$app" "$list" > "$work/finder.out" 2>&1 || fail "open -a: $(head -n 1 "$work/finder.out")"
for _ in $(seq 1 30); do played && break; sleep 1; done
finder_pid=$(pgrep -f "$exe" | head -n 1)
launch_played=
if played; then
    launch_played=1
    note "ok: a playlist opened from Finder (the app not running) played its clip"
else
    fail "a playlist opened from Finder (the app not running) did not play (see finder.log)"
    # where its threads wait (finder-sample.txt)
    [ -n "$finder_pid" ] && sample "$finder_pid" 3 -file "$work/finder-sample.txt" > /dev/null 2>&1 || true
fi
# the same file opened in the copy now running
opens=$(opened)
open -a "$app" "$list" > "$work/finder-again.out" 2>&1 || true
for _ in $(seq 1 15); do [ "$(opened)" -gt "${opens:-0}" ] && break; sleep 1; done
if [ "$(opened)" -gt "${opens:-0}" ]; then
    note "ok: a playlist opened from Finder (the app running) was taken"
else
    fail "a playlist opened from Finder (the app running) did not reach the app"
fi
# the way the opens came (util/mac_open_documents.cpp, util/file_open_spy.hpp)
grep -E 'Apple events:|a file open event|files opened by the system' "$work/finder.log" 2>/dev/null \
    | head -n 20 | while IFS= read -r line; do note "note: finder.log: $line"; done
# what the system did with the launch's open (LaunchServices: the process it
# gave the file to, finder-system.log)
log show --start "$t0" --info --debug --style compact \
    --predicate 'process == "launchservicesd" OR process == "lsd" OR subsystem == "com.apple.launchservices" OR process == "'"$app_name"'"' \
    > "$work/finder-system.log" 2>&1 || true
[ -n "$launch_played" ] || grep -iE 'odoc|aevt|apple ?event|check.?in' "$work/finder-system.log" 2>/dev/null \
    | head -n 25 | while IFS= read -r line; do note "note: system: $line"; done
printf 'quit\n' | nc -w 2 127.0.0.1 $port > /dev/null 2>&1 || true
if [ -n "$finder_pid" ]; then
    for _ in $(seq 1 30); do kill -0 "$finder_pid" 2>/dev/null || break; sleep 1; done
    kill -9 "$finder_pid" 2>/dev/null || true
fi
if [ -n "$rc_saved" ]; then cp "$work/vlcrc.saved" "$rc_dir/vlcrc"; else rm -f "$rc_dir/vlcrc"; fi

# 6b. One more window (issue #283): a second copy of the program started while
# the first runs stays open beside it, started as a command (the executable)
# and as New Window starts it (open -n -a: Launch Services). What the second
# one wrote when it does not stay.
start first --aout=dummy
first_pid=$pid
sleep 8
start second --aout=dummy
second_pid=$pid
sleep 10
ended() { if kill -0 "$1" 2>/dev/null; then echo running; else wait "$1"; echo "ended with $?"; fi; }
if kill -0 "$first_pid" 2>/dev/null && kill -0 "$second_pid" 2>/dev/null; then
    note "ok: a second copy started as a command stays open beside the first"
    if has second 'play queue recovery: kept by the copy that already runs'; then
        note "ok: the second copy leaves the play queue's recovery to the first (no exception)"
    else
        fail "the second copy did not say the play queue's recovery is kept by the first (second.log)"
    fi
else
    fail "a second copy started as a command did not stay (first $(ended "$first_pid"), second $(ended "$second_pid"))"
    for one in first second; do
        grep -iE ' error:| warning:|quit|exit|instance|lock' "$work/$one.log" 2>/dev/null | tail -n 25 \
            | while IFS= read -r line; do note "note: $one.log: $line"; done
        tail -n 12 "$work/$one.out" 2>/dev/null | while IFS= read -r line; do note "note: $one.out: $line"; done
    done
fi
# (the copy open starts is the one whose pid was not there before; its own log,
# given as arguments: the settings file is as it was again)
pgrep -f "$exe" | sort > "$work/copies-before.txt"
open -n -a "$app" --args --verbose=2 --file-logging --logfile="$work/third.log" --no-qt-privacy-ask --aout=dummy \
    > "$work/new-window.out" 2>&1 || note "note: open -n -a: $(head -n 1 "$work/new-window.out")"
sleep 10
pgrep -f "$exe" | sort > "$work/copies-after.txt"
third_pid=$(comm -13 "$work/copies-before.txt" "$work/copies-after.txt" | head -n 1)
if [ -n "$third_pid" ] && kill -0 "$third_pid" 2>/dev/null; then
    note "ok: New Window's way (open -n -a) starts one more copy that stays open"
else
    fail "open -n -a did not leave one more copy running"
    grep -iE ' error:| warning:|quit|exit|instance|lock' "$work/third.log" 2>/dev/null | tail -n 25 \
        | while IFS= read -r line; do note "note: third.log: $line"; done
fi
pkill -f "$exe" 2>/dev/null || true
sleep 2
pkill -9 -f "$exe" 2>/dev/null || true
wait "$first_pid" "$second_pid" 2>/dev/null

# 6c. Quit with the Videos page open (issue #364): the page keeps its models in
# an object that only the QML engine owns, and they were deleted after the
# media library they unregister through (a user's crash report ends there).
# The library says so in its log (looked for in every log, below). The start
# page is a setting of the interface, written here as Qt names it in its own
# file: a setting the app wrote itself shows how
prefs=$(ls ~/Library/Preferences 2>/dev/null | grep -m 1 'vlc-qt-interface\.plist$' || true)
domain=${prefs%.plist}
if [ -n "$domain" ] && defaults read "$domain" 'redesign.whats-new-seen' > /dev/null 2>&1; then
    defaults write "$domain" 'redesign.start-page' -int 1
    start videos --extraintf=rc --rc-host=127.0.0.1:$port --aout=dummy
    sleep 12
    screencapture -x "$work/videos.png" 2>/dev/null || true
    printf 'quit\n' | nc -w 2 127.0.0.1 $port > /dev/null 2>&1 || fail "rc interface (the Videos page): no answer"
    wait_exit $pid 30
    code=$?
    defaults delete "$domain" 'redesign.start-page' 2>/dev/null || true
    [ $code = 0 ] && note "ok: the interface opened on the Videos page quit (exit code 0)" \
        || fail "the interface opened on the Videos page: exit code $code"
elif [ -n "${CI:-}" ]; then
    # (on CI this step is the only proof on a Mac: never skipped quietly)
    fail "the quit from the Videos page was not tried (the interface's settings: ${domain:-not found})"
else
    note "note: the quit from the Videos page was not tried (the interface's settings: ${domain:-not found})"
fi

# 7. Memory: the Qt interface going from one copy of the clip to the next every
# 0.6 s (each a new input, its decoder and video output), as the Windows and
# Linux soaks (memsoak.py, linsoak.sh); the RSS after the first minute (the
# warm-up: caches, the library) compared, first half with second half
soak=${SOAK_SECS:-240}
for n in 2 3; do cp "$clip" "$work/clip$n.y4m"; done
port=4215
start soak --extraintf=rc --rc-host=127.0.0.1:$port --aout=dummy --loop \
    "$clip" "$work/clip2.y4m" "$work/clip3.y4m"
soak_pid=$pid
sleep 8
samples=()
threads=()
changes=0
# (one connection to the rc interface: a fifo read by nc)
rm -f "$work/rc.fifo"; mkfifo "$work/rc.fifo"
nc 127.0.0.1 $port < "$work/rc.fifo" > /dev/null 2>&1 &
nc_pid=$!
# (nc gone, a write would end the script)
trap '' PIPE
if exec 3>"$work/rc.fifo"; then
    t0=$SECONDS
    last=-10
    while [ $((SECONDS - t0)) -lt $soak ] && kill -0 $soak_pid 2>/dev/null; do
        echo next >&3
        changes=$((changes + 1))
        if [ $((SECONDS - t0 - last)) -ge 10 ]; then
            last=$((SECONDS - t0))
            [ $last -ge 60 ] && samples+=("$(ps -o rss= -p $soak_pid | tr -d ' ')") \
                && threads+=("$(ps -M -p $soak_pid | tail -n +2 | wc -l | tr -d ' ')")
        fi
        sleep 0.6
    done
    echo quit >&3
    exec 3>&-
    sleep 1; kill $nc_pid 2>/dev/null || true
else
    fail "memory soak: no rc interface"
fi
trap - PIPE
wait_exit $soak_pid 30
code=$?
if [ ${#samples[@]} -ge 4 ]; then
    half=$(( ${#samples[@]} / 2 ))
    read -r a b ta tb <<< "$(python3 -c '
import sys
s = [int(x) for x in sys.argv[2].split()]; t = [int(x) for x in sys.argv[3].split()]; h = int(sys.argv[1])
print("%.1f %.1f %.1f %.1f" % (sum(s[:h]) / h / 1024, sum(s[h:]) / (len(s) - h) / 1024, sum(t[:h]) / h, sum(t[h:]) / (len(t) - h)))
' $half "${samples[*]}" "${threads[*]}")"
    growth=$(python3 -c "print('%.1f' % ($b - $a))")
    line="memory over $changes media changes: $a MB -> $b MB after the warm-up ($growth MB), threads $ta -> $tb"
    if python3 -c "import sys; sys.exit(0 if $b - $a > 64 else 1)"; then
        fail "$line (a leak)"
    else
        note "ok: $line"
    fi
else
    fail "memory soak: too few samples (${#samples[@]}; the app ended early?)"
fi
[ $code = 0 ] && note "ok: the soak's interface quit (exit code 0)" || fail "the soak's interface: exit code $code"

# No crash
reports_after=$(ls ~/Library/Logs/DiagnosticReports 2>/dev/null | sort)
crashes=$(comm -13 <(echo "$reports_before") <(echo "$reports_after") | grep -iE 'VLC|vlc-' || true)
if [ -n "$crashes" ]; then
    fail "crash reports: $crashes"
    mkdir -p "$work/crashes"
    echo "$crashes" | while IFS= read -r c; do
        cp ~/Library/Logs/DiagnosticReports/"$c" "$work/crashes/" 2>/dev/null
    done
else
    note "ok: no crash report"
fi
# (issue #364: deleted after the library, a model unregisters through an object that is gone)
late=$(cat "$work"/*.log 2>/dev/null | grep -m 1 'listeners of the media library outlive it' || true)
if [ -n "$late" ]; then
    fail "a model of the media library outlived it: ${late##*: }"
else
    note "ok: no model of the media library outlived it"
fi

# After the crash reports were looked at (a throw that is not caught leaves one): an exception thrown in the
# interface is caught. On Apple silicon none was, with AArch64 branch protection on (issue #283: the one of the
# play queue's recovery ended the second copy). The interface throws and catches one at its start when asked to.
# (the same run shows a tool tip inside the interface: VLC_REDESIGN_TEST_TOOLTIP, looked at below)
VLC_REDESIGN_TEST_EXCEPTIONS=1 VLC_REDESIGN_TEST_TOOLTIP=1 "$exe" --verbose=2 --file-logging --logfile="$work/exceptions.log" \
    --no-qt-privacy-ask --aout=dummy --no-media-library > "$work/exceptions.out" 2>&1 &
canary=$!
sleep 12
# (the tool tip is shown a second after the interface loaded, and looked at a second later. Up to 70 s from the
# start for its line: with a shorter wait a slow first start on Windows, 12-11, ended before its line. A start
# that has its line leaves the wait at once)
for _ in $(seq 1 29); do
    has exceptions 'tool tip test:' && break
    kill -0 "$canary" 2>/dev/null || break
    sleep 2
done
if has exceptions 'exceptions: a throw in the interface is caught'; then
    note "ok: an exception thrown in the interface is caught"
elif kill -0 "$canary" 2>/dev/null; then
    fail "exceptions: the test line is not in the log (exceptions.log)"
else
    wait "$canary"
    fail "an exception thrown in the interface ends the program (exit $?): $(tail -n 2 "$work/exceptions.out" | tr '\n' ' ')"
    # (its crash report, written a moment later: where the search for the handler stopped)
    sleep 6
    mkdir -p "$work/crashes"
    comm -13 <(echo "$reports_after") <(ls ~/Library/Logs/DiagnosticReports 2>/dev/null | sort) | grep -iE 'VLC|vlc-' \
        | while IFS= read -r c; do cp ~/Library/Logs/DiagnosticReports/"$c" "$work/crashes/" 2>/dev/null; done
fi
# Issue #282. A tool tip drawn inside the interface leaves the interface taking the mouse: here the interface is a
# child window of the main one, and until 0.9.4 the first such tool tip marked it transparent for input (no click
# or move of the mouse reached it from then on, the keyboard still working).
if has exceptions "tool tip test: shown inside the interface, the interface's window takes the mouse as before"; then
    note "ok: a tool tip shown inside the interface leaves it taking the mouse"
elif has exceptions 'tool tip test:'; then
    fail "the tool tip test: $(grep -F 'tool tip test:' "$work/exceptions.log" | tail -n 1 | sed 's/.*tool tip test: //')"
else
    fail "the tool tip test: its line is not in the log (exceptions.log)"
fi
# (the compositor's own guard took the mark off before the test looked: something marked the interface)
if has exceptions "the interface's window was marked transparent for input"; then
    fail "the interface was marked transparent for input (exceptions.log)"
fi
kill "$canary" 2>/dev/null
sleep 2
kill -9 "$canary" 2>/dev/null
wait "$canary" 2>/dev/null

# The update's check for another copy that runs reads the command lines of ps: a program in a folder named in
# another alphabet must be shown with its letters (in the C locale ps writes them as codes), or the check would
# not see a copy that runs from such a folder.
odd="$work/$(printf 'caf\303\251 \327\227')"
mkdir -p "$odd"
cp /bin/sleep "$odd/sleep" 2>/dev/null
if [ -x "$odd/sleep" ]; then
    "$odd/sleep" 20 &
    odd_pid=$!
    sleep 1
    if ! kill -0 "$odd_pid" 2>/dev/null; then
        note "note: the copy of /bin/sleep did not run from the folder named in another alphabet: ps not checked"
    elif procs=$(LC_ALL=en_US.UTF-8 ps -axww -o command= 2>/dev/null); grep -qF -- "$odd/sleep 20" <<< "$procs"; then
        note "ok: ps shows a program in a folder named in another alphabet (the update's check for a running copy)"
    else
        fail "ps does not show the letters of a folder named in another alphabet: $(LC_ALL=en_US.UTF-8 ps -ww -o command= -p $odd_pid 2>&1 | head -n 1)"
    fi
    kill "$odd_pid" 2>/dev/null
    wait "$odd_pid" 2>/dev/null
else
    note "note: no copy of /bin/sleep could be made for the ps check"
fi

# Issue #282. The lock around the drawing of the interface's layer is given back after a display asked outside
# the main thread (Qt 6.8 keeps it; mac_integration.hpp), and no run above found it stuck.
if has first "display lock of the interface's layer: given back"; then
    note "ok: the display lock fix is in place (Qt older than 6.11.3)"
else
    fail "the display lock fix is not in place (first.log)"
fi
stuck=$(grep -lF 'stayed held' "$work"/*.log 2>/dev/null | wc -l | tr -d ' ')
[ "$stuck" = 0 ] && note "ok: no run found the interface's display lock stuck" \
    || fail "the interface's display lock was found stuck in $stuck run(s): $(grep -lF 'stayed held' "$work"/*.log | xargs -n 1 basename | tr '\n' ' ')"
# The fix and the probe at work, as notes: the interface is asked to display its layer outside the main thread
# four seconds after its start (VLC_REDESIGN_TEST_DISPLAY_LOCK), which is what leaves the lock held in Qt 6.8.
# With the fix the lock should be found free; in a run without it the probe should find it held, give it back
# and find it free. Not counted: on the runners that display does not reach Qt's view (its own warning stays
# at 0), so there is nothing to give back; the lines say what was seen.
VLC_REDESIGN_TEST_DISPLAY_LOCK=1 "$exe" --verbose=2 --file-logging --logfile="$work/lock-fix.log" --no-qt-privacy-ask \
    --aout=dummy --no-media-library > "$work/lock-fix.out" 2>&1 &
lock_pid=$!
# (the line is waited for, 40 s at most: the start takes what the runner gives it)
for i in $(seq 1 40); do
    grep -qE 'interface drawing probed.*displays outside it [1-9]' "$work/lock-fix.log" 2>/dev/null && break
    kill -0 "$lock_pid" 2>/dev/null || break
    sleep 1
done
alive=$(kill -0 "$lock_pid" 2>/dev/null && echo yes || echo no)
kill "$lock_pid" 2>/dev/null; sleep 2; kill -9 "$lock_pid" 2>/dev/null; wait "$lock_pid" 2>/dev/null
last=$(grep -E 'interface drawing probed.*displays outside it [1-9]' "$work/lock-fix.log" | tail -n 1)
warned=$(grep -cF 'Display non non-main thread' "$work/lock-fix.out")
if [ "$alive" = yes ] && [ -n "$last" ] && grep -qF 'display lock free' <<< "$last" \
    && ! grep -qF 'stayed held' "$work/lock-fix.log"; then
    note "ok: after a display asked outside the main thread the interface's display lock is free (Qt's own warning: $warned)"
else
    note "note: display lock, with the fix: no display outside the main thread reached the view, or the lock was not simply free (the app alive: $alive; Qt's own warning: $warned; the test's display: $(grep -cF 'layer was displayed outside' "$work/lock-fix.log")): $(grep -F 'interface drawing probed' "$work/lock-fix.log" | tail -n 1 | cut -c1-200)"
fi
VLC_REDESIGN_TEST_DISPLAY_LOCK=nofix "$exe" --verbose=2 --file-logging --logfile="$work/lock-nofix.log" \
    --no-qt-privacy-ask --aout=dummy --no-media-library > "$work/lock-nofix.out" 2>&1 &
lock_pid=$!
for i in $(seq 1 60); do
    grep -qF "the display lock of the interface's layer is free again" "$work/lock-nofix.log" 2>/dev/null && break
    kill -0 "$lock_pid" 2>/dev/null || break
    sleep 1
done
alive=$(kill -0 "$lock_pid" 2>/dev/null && echo yes || echo no)
kill "$lock_pid" 2>/dev/null; sleep 2; kill -9 "$lock_pid" 2>/dev/null; wait "$lock_pid" 2>/dev/null
warned=$(grep -cF 'Display non non-main thread' "$work/lock-nofix.out")
if [ "$alive" = yes ] && grep -qF 'one level given back' "$work/lock-nofix.log" \
    && grep -qF "the display lock of the interface's layer is free again" "$work/lock-nofix.log"; then
    note "ok: without the fix the probe finds the lock held, gives it back and finds it free again (Qt's own warning: $warned)"
else
    note "note: display lock, without the fix: nothing was held to give back (the app alive: $alive; Qt's own warning: $warned; the test's display: $(grep -cF 'layer was displayed outside' "$work/lock-nofix.log")): $(grep -F 'interface drawing probed' "$work/lock-nofix.log" | tail -n 1 | cut -c1-200)"
fi

# A note, not counted: the report's own setting, the OpenGL video output, with the application hidden and shown a
# few times (the runner may not let a script hide an application). What the probe saw: displays asked outside the
# main thread are what leaves the lock held in Qt 6.8.
"$exe" --verbose=2 --file-logging --logfile="$work/opengl.log" --no-qt-privacy-ask --vout=macosx --aout=dummy \
    --no-media-library --loop "$clip" > "$work/opengl.out" 2>&1 &
opengl_pid=$!
sleep 10
hidden=0
for i in 1 2 3 4 5 6; do
    kill -0 "$opengl_pid" 2>/dev/null || break
    if perl -e 'alarm 15; exec @ARGV' osascript -e "tell application \"System Events\" to set visible of (first process whose unix id is $opengl_pid) to false" >> "$work/opengl-script.log" 2>&1; then
        hidden=$((hidden + 1))
    else
        # (the runner does not let a script hide an application: no more tries)
        break
    fi
    sleep 2
    perl -e 'alarm 15; exec @ARGV' osascript -e "tell application \"System Events\" to set frontmost of (first process whose unix id is $opengl_pid) to true" >> "$work/opengl-script.log" 2>&1
    sleep 3
done
sleep 4
# (an output began to open and did not finish, the first time or at a later turn of the loop: what every thread
# waits for, kept with the logs)
opening=$(grep -cF 'Opening vout display wrapper' "$work/opengl.log" 2>/dev/null)
opened=$(grep -cF 'using vout display module' "$work/opengl.log" 2>/dev/null)
opening=${opening:-0}
opened=${opened:-0}
# (none opened at all counts too: a block before the opening leaves no "Opening" line either)
if kill -0 "$opengl_pid" 2>/dev/null && { [ "$opened" -eq 0 ] || [ "$opened" -lt "$opening" ]; }; then
    perl -e 'alarm 40; exec @ARGV' sample "$opengl_pid" 3 -file "$work/opengl-sample.txt" > /dev/null 2>&1
    if [ -s "$work/opengl-sample.txt" ]; then
        note "note: OpenGL output: an output did not finish opening ($opened of $opening; the threads: opengl-sample.txt)"
    else
        note "note: OpenGL output: an output did not finish opening ($opened of $opening; the threads could not be sampled)"
    fi
fi
if kill -0 "$opengl_pid" 2>/dev/null; then
    outside=$(grep -F 'interface drawing probed' "$work/opengl.log" | sed -n 's/.*outside it \([0-9]*\) in all.*/\1/p' | tail -n 1)
    note "note: OpenGL output, hidden and shown $hidden of 6 times: $(grep -cF 'interface drawing probed' "$work/opengl.log") probes, displays asked outside the main thread: ${outside:-none seen}, lock found held: $(grep -cF 'display lock held' "$work/opengl.log"), levels given back by the probe: $(grep -cF 'one level given back' "$work/opengl.log"), outputs opened: $opened of $opening, Qt's own warning of a display outside the main thread: $(grep -cF 'Display non non-main thread' "$work/opengl.out"), $(grep -oE 'using vout display module "[^"]*"' "$work/opengl.log" | tail -n 1)"
else
    wait "$opengl_pid"
    note "note: OpenGL output: the application ended (exit $?): $(tail -n 2 "$work/opengl.out" | tr '\n' ' ')"
fi
kill "$opengl_pid" 2>/dev/null
sleep 2
kill -9 "$opengl_pid" 2>/dev/null
wait "$opengl_pid" 2>/dev/null

note "$failures failure(s)"
[ $failures = 0 ]
