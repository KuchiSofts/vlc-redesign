#!/bin/sh
# Copyright (C) 2026 VLC authors and VideoLAN
# SPDX-License-Identifier: GPL-2.0-or-later
#
# The tests of the redesign's parsers that read what comes from outside,
# built with the address and undefined-behaviour sanitizers: Live TV's
# playlists, guides and Xtream answers (fixtures/), the subtitle cues of the
# seek bar, the subtitle services asked with the user's key or account (their
# addresses and answers, fixtures/subtitle-services), and the encoding
# detection of text subtitles (the corpus); what a shortcut shows in
# full screen (the kinds of the actions, the jumps added up, their texts);
# the headlines "What's new" makes of a changelog, folder breadcrumbs, the
# waveform analysis queue with a stand-in for the decoder, the custom meta
# of an item a Lua script gives, the rows of a playlist dragged elsewhere, an
# address shown without its password, what the theme editor's picker takes, the
# menu of a long press, the observer of the System palette, the ids of the
# media library's events, the files of "Add Subtitles" and the key of a media
# for its subtitles.
# Run by .github/workflows/tests.yml; on Linux, from the root of the tree,
# with g++, Qt 6 Base and Declarative development files, zlib, libgcrypt,
# Lua 5.4's development files, Python 3 and Node.js:
#   sh extras/juxtopposed/ci/unit-tests.sh
set -eu
out=${OUT:-build-tests}
mkdir -p "$out"
san="-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer -g"
export ASAN_OPTIONS=detect_leaks=1:abort_on_error=1
export UBSAN_OPTIONS=print_stacktrace=1

# The Rust library of the byte readers (extras/juxtopposed/rust/redesign-bytes):
# its own tests, then the static library the C++ tests below link, so that
# they compare its readers with the C++ ones. Without cargo (a local run on
# a machine with no Rust) the C++ tests run alone; on the CI it must be there.
rustdef=""
rustlib=""
if command -v cargo >/dev/null 2>&1; then
    echo "== redesign-bytes (Rust): its tests, and the library for the tests below"
    rusttarget="$(cd "$out" && pwd)/rust"
    # (the stable toolchain: rust-toolchain.toml at the root of the tree asks
    # for nightly, for VideoLAN's Rust modules)
    (cd extras/juxtopposed/rust/redesign-bytes \
     && CARGO_TARGET_DIR="$rusttarget" RUSTUP_TOOLCHAIN=stable cargo test --offline --locked \
     && CARGO_TARGET_DIR="$rusttarget" RUSTUP_TOOLCHAIN=stable cargo build --release --offline --locked)
    rustdef="-DHAVE_REDESIGN_BYTES -Iextras/juxtopposed/rust/redesign-bytes"
    rustlib="$rusttarget/release/libredesign_bytes.a"
elif [ -n "${CI:-}" ]; then
    echo "cargo is missing: the Rust library would go untested" >&2
    exit 1
fi

echo "== subtitle cues"
g++ -std=c++17 -O1 -Wall -Wextra $san -I. extras/juxtopposed/subtitle-cues-parser.cpp \
    modules/gui/qt/player/subtitle_cues_parser.cpp -o "$out/subtitle-cues-parser"
"$out/subtitle-cues-parser"

echo "== logins and tokens left out of the log"
gcc -std=gnu11 -O1 -Wall -Wextra $san extras/juxtopposed/log-secrets.c src/misc/log_secrets.c -o "$out/log-secrets"
"$out/log-secrets"
# (again without the sanitizers: theirs is the strncasecmp() of such a build,
# and it compares the same in every language, which hid "COOKIE:" left in the
# log of a Turkish system)
gcc -std=gnu11 -O1 -Wall -Wextra extras/juxtopposed/log-secrets.c src/misc/log_secrets.c -o "$out/log-secrets-plain"
"$out/log-secrets-plain"

echo "== shuffle: VideoLAN's own tests of the helper, with the last item of a later round chosen by hand"
gcc -std=gnu11 -O1 $san -DTEST_RANDOMIZER -D__LIBVLC__ -Iinclude -Isrc/playlist \
    src/playlist/randomizer.c extras/juxtopposed/randomizer-rand.c -o "$out/randomizer"
"$out/randomizer"

echo "== the custom meta of an item a Lua script gives (VideoLAN's reader, as it stands in modules/lua/vlc.c)"
# (its two functions cut out of the file: the rest of it needs the whole of
# libvlccore. Without Lua's development files, a local run, it is left out;
# on the CI they must be there)
if pkg-config --exists lua5.4 2>/dev/null; then
    sed -n -e '/^static bool file_is_playlist/,/^}/p' -e '/^#undef vlclua_read_custom_meta_data/,/^}/p' \
        modules/lua/vlc.c > "$out/lua-item-meta-fns.c"
    gcc -std=gnu11 -O1 -Wall -Wextra $san -I"$out" $(pkg-config --cflags lua5.4) \
        extras/juxtopposed/lua-item-meta.c -o "$out/lua-item-meta" $(pkg-config --libs lua5.4)
    "$out/lua-item-meta"
elif [ -n "${CI:-}" ]; then
    echo "Lua 5.4's development files are missing: the reader of an item's meta would go untested" >&2
    exit 1
fi

echo "== the profile, copied once from the one shared with the distribution's VLC (Linux)"
gcc -std=gnu11 -D_GNU_SOURCE -O1 -Wall -Wextra $san -Iinclude extras/juxtopposed/profile-copy.c -o "$out/profile-copy"
"$out/profile-copy"

echo "== shortcut feedback in full screen (the kinds, the jumps added up, the texts)"
g++ -std=c++17 -O1 -Wall -Wextra $san -I. extras/juxtopposed/shortcut-feedback.cpp \
    modules/gui/qt/player/shortcut_feedback.cpp -o "$out/shortcut-feedback"
"$out/shortcut-feedback"

echo "== playlist duration total (unknown lengths, metadata updates and removals)"
g++ -std=c++17 -O1 -Wall -Wextra $san -I. extras/juxtopposed/playlist-duration-total.cpp \
    -o "$out/playlist-duration-total"
"$out/playlist-duration-total"

echo "== audio output selection (same names, reordered and removed devices, default)"
g++ -std=c++17 -O1 -Wall -Wextra $san -I. extras/juxtopposed/audio-output-device.cpp \
    -o "$out/audio-output-device"
"$out/audio-output-device"
echo "== Windows key messages (the extended-key flag dropped from letters, digits and punctuation, kept on the others)"
g++ -std=c++17 -O1 -Wall -Wextra $san -I. extras/juxtopposed/win-key-flags.cpp -o "$out/win-key-flags"
"$out/win-key-flags"
echo "== mouse on the video (stored values keep their meaning, a double click with the single click's action runs once)"
g++ -std=c++17 -O1 -Wall -Wextra $san -I. extras/juxtopposed/mouse-actions.cpp -o "$out/mouse-actions"
"$out/mouse-actions"
echo "== player time display (seconds, milliseconds and invalid time)"
g++ -std=c++17 -O1 -Wall -Wextra $san -Drestrict=__restrict__ -I. -Iinclude extras/juxtopposed/time-display.cpp -o "$out/time-display"
"$out/time-display"

echo "== windows that fit their screen (the first size and scale, a saved geometry, negative coordinates)"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -I. $(pkg-config --cflags Qt6Core) \
    extras/juxtopposed/screen-fit.cpp modules/gui/qt/util/screen_fit.cpp \
    $(pkg-config --libs Qt6Core) -o "$out/screen-fit"
"$out/screen-fit"

echo "== local folders (search, natural names, dates and watched order)"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -I. $(pkg-config --cflags Qt6Core) \
    extras/juxtopposed/local-folder-order.cpp $(pkg-config --libs Qt6Core) -o "$out/local-folder-order"
"$out/local-folder-order"

echo "== What's new (the headlines of a changelog: no issue references, a long lead's colon, whole words)"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -I. $(pkg-config --cflags Qt6Core) \
    extras/juxtopposed/whats-new.cpp modules/gui/qt/dialogs/firstrun/whats_new_text.cpp \
    $(pkg-config --libs Qt6Core) -o "$out/whats-new"
"$out/whats-new"

echo "== The logo's color in a theme (its own, the default accent stays orange)"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -I. $(pkg-config --cflags Qt6Gui) \
    extras/juxtopposed/theme-logo.cpp modules/gui/qt/util/redesign_palette.cpp \
    $(pkg-config --libs Qt6Gui) -o "$out/theme-logo"
"$out/theme-logo"

echo "== .lrc lyrics beside a song (the times, the offset, the encodings, the form the player reads, the file)"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -I. $(pkg-config --cflags Qt6Core) \
    extras/juxtopposed/lrc-parser.cpp modules/gui/qt/player/lrc_parser.cpp \
    $(pkg-config --libs Qt6Core) -o "$out/lrc-parser"
"$out/lrc-parser"

echo "== files opened from Finder (macOS's open events reach the playlist, the ones of a launch too)"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -I. $(pkg-config --cflags Qt6Gui) \
    extras/juxtopposed/file-open-spy.cpp $(pkg-config --libs Qt6Gui) -o "$out/file-open-spy"
"$out/file-open-spy"

echo "== the System theme hears a new palette of the application"
# (the observer cut out of the provider as it stands there: the rest of the file is a VLC module)
sed -n '/^class SystemePaletteObserver/,/^};/p' modules/gui/qt/style/systempalettethemeprovider.cpp \
    > "$out/system-palette-observer.h"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -I"$out" $(pkg-config --cflags Qt6Gui) \
    extras/juxtopposed/system-palette-observer.cpp $(pkg-config --libs Qt6Gui) -o "$out/system-palette-observer"
"$out/system-palette-observer"

echo "== subtitles: the file is hashed once, and a search asked for meanwhile waits for it"
# (prepare() and the line that tells one is going on, cut out of the class as they stand there)
sed -n '/^    bool preparing() const/p' modules/gui/qt/player/subtitle_search.hpp > "$out/subtitle-prepare-is.h"
sed -n '/^void SubtitleSearch::prepare(std::function<void()> next)$/,/^}$/p' \
    modules/gui/qt/player/subtitle_search.cpp > "$out/subtitle-prepare-code.h"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -I"$out" $(pkg-config --cflags Qt6Core) \
    extras/juxtopposed/subtitle-prepare.cpp $(pkg-config --libs Qt6Core) -o "$out/subtitle-prepare"
"$out/subtitle-prepare"

echo "== Add subtitles: a file unchecked by hand stays unchecked"
# (the two structs, the names and the two functions cut out of the class as they stand there)
sed -n -e '/^    struct Destination {$/,/^    };$/p' -e '/^    struct Source {$/,/^    };$/p' \
    modules/gui/qt/medialibrary/mlsubtitleassociations.hpp > "$out/subtitle-match-structs.h"
sed -n -e '/^QString baseName(const QUrl& url)$/,/^}$/p' -e '/^QString baseName(const QString& filename)$/,/^}$/p' \
    modules/gui/qt/medialibrary/mlsubtitleassociations.cpp > "$out/subtitle-match-names.h"
sed -n -e '/^void MLSubtitleAssociations::match()$/,/^}$/p' \
    -e '/^void MLSubtitleAssociations::assign(int sourceIndex, int destinationIndex)$/,/^}$/p' \
    modules/gui/qt/medialibrary/mlsubtitleassociations.cpp > "$out/subtitle-match-code.h"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -I"$out" $(pkg-config --cflags Qt6Core) \
    extras/juxtopposed/subtitle-match.cpp $(pkg-config --libs Qt6Core) -o "$out/subtitle-match"
"$out/subtitle-match"

echo "== a media library event carries the id of a folder too"
g++ -std=c++17 -O1 -Wall -Wextra $san -Drestrict=__restrict__ -I. -Iinclude \
    extras/juxtopposed/ml-folder-events.cpp -o "$out/ml-folder-events"
"$out/ml-folder-events"

echo "== the media library's task runner (VideoLAN's test: tasks, queues, cancels, objects destroyed while they wait)"
moc=$(pkg-config --variable=libexecdir Qt6Core 2>/dev/null)/moc
[ -x "$moc" ] || moc=/usr/lib/qt6/libexec/moc
mkdir -p "$out/thread-runner"
"$moc" modules/gui/qt/medialibrary/mlthreadpool.hpp -o "$out/thread-runner/moc_mlthreadpool.cpp"
"$moc" modules/gui/qt/tests/test_thread_runner.cpp -o "$out/thread-runner/test_thread_runner.moc"
g++ -std=c++17 -O1 -Wall $san -fPIC -I. -I"$out/thread-runner" -Imodules/gui/qt/medialibrary \
    $(pkg-config --cflags Qt6Core Qt6Test) \
    modules/gui/qt/tests/test_thread_runner.cpp modules/gui/qt/medialibrary/mlthreadpool.cpp \
    "$out/thread-runner/moc_mlthreadpool.cpp" \
    $(pkg-config --libs Qt6Core Qt6Test) -o "$out/thread-runner/test"
"$out/thread-runner/test" -silent

echo "== waveform analysis (sharing, cancellation and serial helpers)"
mkdir -p "$out/waveform"
"$moc" $(pkg-config --cflags Qt6Qml) modules/gui/qt/player/waveform.hpp -o "$out/waveform/moc_waveform.cpp"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -I. $(pkg-config --cflags Qt6Qml) \
    extras/juxtopposed/waveform-analysis-test.cpp modules/gui/qt/player/waveform.cpp \
    "$out/waveform/moc_waveform.cpp" $(pkg-config --libs Qt6Qml) -o "$out/waveform/test"
ln -sf test "$out/waveform/vlc-waveform"
"$out/waveform/test"

echo "== durations in the lists (one that rounds up to an hour is an hour, not \"0 sec\"; a duration less another)"
# (the interface's own header is not needed for this: its qtr() alone, in a
# folder of its own)
mkdir -p "$out/duration/stub"
printf '#include <QObject>\n#define qtr(...) QObject::tr(__VA_ARGS__)\n' > "$out/duration/stub/qt.hpp"
"$moc" $(pkg-config --cflags Qt6Qml) -Iinclude modules/gui/qt/util/vlctick.hpp -o "$out/duration/moc_vlctick.cpp"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -Drestrict=__restrict__ -I. -Iinclude -Imodules/gui/qt/util \
    -I"$out/duration/stub" $(pkg-config --cflags Qt6Qml) \
    extras/juxtopposed/duration-format.cpp modules/gui/qt/util/vlctick.cpp "$out/duration/moc_vlctick.cpp" \
    $(pkg-config --libs Qt6Qml) -o "$out/duration/test"
"$out/duration/test"

echo "== the color a subtitle names (a part of rgb() over 255 is 255, not a bit of the part beside it)"
gcc -std=gnu11 -D_GNU_SOURCE -O1 -Wall -Wextra $san -D__LIBVLC__ -Iinclude \
    test/src/misc/html_color.c src/misc/text_style.c -o "$out/html-color"
"$out/html-color"

echo "== the color a WebVTT style names (the same for its own rgb() and rgba())"
gcc -std=gnu11 -D_GNU_SOURCE -O1 -Wall -Wextra $san -D__LIBVLC__ -Iinclude -Imodules/codec/webvtt \
    extras/juxtopposed/webvtt-color.c modules/codec/webvtt/css_style.c src/misc/text_style.c -o "$out/webvtt-color"
"$out/webvtt-color"

echo "== Cover tracks (a song's picture kept as a video track is its cover, not a video)"
g++ -std=c++17 -O1 -Wall -Wextra $san -I. extras/juxtopposed/cover-track.cpp -o "$out/cover-track"
"$out/cover-track"

echo "== Playlists: rows shown and real positions (media whose file is missing)"
g++ -std=c++17 -O1 -Wall -Wextra $san -I. extras/juxtopposed/playlist-rows.cpp -o "$out/playlist-rows"
"$out/playlist-rows"

echo "== Playlists: rows dragged to another place end up together, in the order they had"
# (the struct of the ranges and the lines that split the chosen rows, cut out
# of the model as they stand there: the rest of it needs the media library)
sed -n '/^    struct HighLowRanges {/,/^    };/p' modules/gui/qt/medialibrary/mlplaylistmodel.hpp \
    > "$out/playlist-move-ranges.h"
sed -n '/^    HighLowRanges highLowRanges;/,/^    highLowRanges.highRangeIt = 0;/p' \
    modules/gui/qt/medialibrary/mlplaylistmodel.cpp > "$out/playlist-move-split.h"
g++ -std=c++17 -O1 -Wall -Wextra $san -I"$out" extras/juxtopposed/playlist-move.cpp -o "$out/playlist-move"
"$out/playlist-move"

echo "== Live TV: searches after channel numbers change"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -I. $(pkg-config --cflags Qt6Core) \
    extras/juxtopposed/iptv-channel-rows.cpp $(pkg-config --libs Qt6Core) -o "$out/iptv-channel-rows"
"$out/iptv-channel-rows"
echo "== Live TV: only the latest selection can act on its reply"
g++ -std=c++17 -O1 -Wall -Wextra $san -I. extras/juxtopposed/iptv-tune-requests.cpp -o "$out/iptv-tune-requests"
"$out/iptv-tune-requests"

echo "== Live TV parsers"
# (Qt's own allocations are not ours: only the parsers' leaks count; a
# number out of range made an int or a qint64, tvg-shift="1e9", aborts too)
fcast="-fsanitize=float-cast-overflow"
g++ -std=c++17 -O1 -Wall -Wextra $san $fcast -fPIC -DHAVE_ZLIB -I. $(pkg-config --cflags Qt6Core) \
    extras/juxtopposed/iptv-parsers.cpp modules/misc/iptv/playlist.cpp \
    modules/misc/iptv/guide.cpp modules/misc/iptv/xtream.cpp \
    $(pkg-config --libs Qt6Core) -lz -o "$out/iptv-parsers"
"$out/iptv-parsers" extras/juxtopposed/fixtures

echo "== Live TV: the user's servers and tuners (the Rust reader of mDNS beside the C++ one)"
g++ -std=c++17 -O1 -Wall -Wextra $san $fcast -fPIC -DHAVE_ZLIB $rustdef -I. $(pkg-config --cflags Qt6Core) \
    extras/juxtopposed/iptv-servers.cpp modules/misc/iptv/servers.cpp \
    modules/misc/iptv/playlist.cpp modules/misc/iptv/guide.cpp \
    $rustlib $(pkg-config --libs Qt6Core) -lz -o "$out/iptv-servers"
"$out/iptv-servers" extras/juxtopposed/fixtures/iptv-servers

echo "== Live TV: the automatic guide"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -I. $(pkg-config --cflags Qt6Core) \
    extras/juxtopposed/iptv-autoguide.cpp modules/misc/iptv/autoguide.cpp \
    $(pkg-config --libs Qt6Core) -o "$out/iptv-autoguide"
"$out/iptv-autoguide" extras/juxtopposed/fixtures/iptv-autoguide

echo "== Live TV: quitting never waits without bound"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -DHAVE_ZLIB -I. $(pkg-config --cflags Qt6Core) \
    extras/juxtopposed/iptv-stop.cpp modules/misc/iptv/service.cpp modules/misc/iptv/servers.cpp \
    modules/misc/iptv/autoguide.cpp modules/misc/iptv/playlist.cpp modules/misc/iptv/guide.cpp \
    modules/misc/iptv/xtream.cpp $(pkg-config --libs Qt6Core) -lz -o "$out/iptv-stop"
# (the service a stuck download keeps is let go on purpose: not a leak of the code)
ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 "$out/iptv-stop"

echo "== Live TV: downloads that stall (a local server that sends a few bytes, then nothing)"
g++ -std=c++17 -O1 -Wall -Wextra $san -pthread -I. extras/juxtopposed/iptv-idle.cpp -o "$out/iptv-idle"
"$out/iptv-idle"

echo "== Live TV: the service (limits, failures, back-off, answers cut short, removals, the keystore)"
gcrypt=
if pkg-config --exists libgcrypt; then gcrypt=libgcrypt; fi
g++ -std=c++17 -O1 -Wall -Wextra $san $fcast -fPIC -DHAVE_ZLIB ${gcrypt:+-DHAVE_GCRYPT} -I. $(pkg-config --cflags Qt6Core $gcrypt) \
    extras/juxtopposed/iptv-service.cpp modules/misc/iptv/service.cpp modules/misc/iptv/servers.cpp \
    modules/misc/iptv/autoguide.cpp modules/misc/iptv/playlist.cpp modules/misc/iptv/guide.cpp \
    modules/misc/iptv/xtream.cpp $(pkg-config --libs Qt6Core $gcrypt) -lz -o "$out/iptv-service"
"$out/iptv-service"

echo "== subtitle services (keys and accounts, YIFY's page, the archives)"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -DHAVE_ZLIB $rustdef -I. -Imodules/gui/qt $(pkg-config --cflags Qt6Core) \
    extras/juxtopposed/subtitle-services.cpp modules/gui/qt/player/subtitle_services.cpp \
    $rustlib $(pkg-config --libs Qt6Core) -lz -o "$out/subtitle-services"
"$out/subtitle-services" extras/juxtopposed/fixtures/subtitle-services

echo "== the interface's HTTP client (redirects, deadlines, cancels) and its work off the thread"
# with libcurl (its development files), through local servers; without,
# the rules of its redirects only
if pkg-config --exists libcurl; then
    http="-DQT_HAS_LIBCURL $(pkg-config --cflags libcurl)"
    httplibs=$(pkg-config --libs libcurl)
else
    http=
    httplibs=
fi
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC $http -I. -Imodules/gui/qt $(pkg-config --cflags Qt6Core) \
    extras/juxtopposed/http-request-test.cpp modules/gui/qt/util/http_request.cpp \
    $(pkg-config --libs Qt6Core) $httplibs -o "$out/http-request-test"
"$out/http-request-test" python3 extras/juxtopposed/http-test-server.py
# quitting: a stuck worker is let go on purpose (not a leak of the code)
ASAN_OPTIONS=detect_leaks=0:abort_on_error=1 "$out/http-request-test" python3 extras/juxtopposed/http-test-server.py --shutdown

echo "== Linux updater packages (the main package and the installed Live TV add-on)"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC -I. $(pkg-config --cflags Qt6Core) \
    extras/juxtopposed/linux-update-package-test.cpp \
    $(pkg-config --libs Qt6Core) -o "$out/linux-update-package-test"
"$out/linux-update-package-test"

echo "== the patch of a small update (bsdiff's three parts; the Rust decoder beside the C++ one)"
g++ -std=c++17 -O1 -Wall -Wextra $san -fPIC $rustdef -I. -Imodules/gui/qt/util $(pkg-config --cflags Qt6Core) \
    extras/juxtopposed/update-delta.cpp modules/gui/qt/util/redesign_delta.cpp \
    $rustlib $(pkg-config --libs Qt6Core) -o "$out/update-delta"
# (without Qt's warnings: qUncompress says of each damaged block of the test that it is damaged)
QT_LOGGING_RULES="default.warning=false" "$out/update-delta"

echo "== the updater's files: on the disk before they take their name (QSaveFile)"
# (no sanitizer: the probe of the system's calls is preloaded first)
gcc -shared -fPIC -O1 -Wall extras/juxtopposed/sync-probe.c -o "$out/sync-probe.so" -ldl
g++ -std=c++17 -O1 -Wall -Wextra -fPIC $(pkg-config --cflags Qt6Core) extras/juxtopposed/savefile-sync-test.cpp \
    $(pkg-config --libs Qt6Core) -ldl -o "$out/savefile-sync-test"
LD_PRELOAD="$(cd "$out" && pwd)/sync-probe.so" "$out/savefile-sync-test"

echo "== the parsers against malformed and huge input (fuzz)"
g++ -std=c++17 -O1 -g $san $fcast -fPIC -DHAVE_ZLIB $rustdef -I. -Imodules/gui/qt $(pkg-config --cflags Qt6Core)     extras/juxtopposed/parsers-fuzz.cpp modules/misc/iptv/playlist.cpp modules/misc/iptv/guide.cpp     modules/misc/iptv/xtream.cpp modules/misc/iptv/servers.cpp modules/misc/iptv/autoguide.cpp     modules/gui/qt/player/subtitle_services.cpp modules/gui/qt/player/subtitle_cues_parser.cpp     modules/gui/qt/util/redesign_delta.cpp     $rustlib $(pkg-config --libs Qt6Core) -lz -o "$out/parsers-fuzz"
"$out/parsers-fuzz" extras/juxtopposed/fixtures

echo "== subtitle encodings"
python3 extras/juxtopposed/subtitle-charset-test.py --cc "gcc $san"

echo "== folder breadcrumbs (network shares, drive roots, encoded paths)"
node extras/juxtopposed/folder-breadcrumbs-test.js
echo "== an address is shown without the password of a sign-in that is in it"
node extras/juxtopposed/address-text-test.js
echo "== the theme editor's picker takes what is under the frame of a window"
node extras/juxtopposed/theme-picker-test.mjs
echo "== a long press on a card asks for its menu once"
node extras/juxtopposed/touch-menu-test.mjs
echo "== grid cards prefetched on a frame budget"
node extras/juxtopposed/expand-grid-prefetch-test.js

echo "== outside text is never drawn as HTML (QML textFormat)"
python3 extras/juxtopposed/qml-plaintext-check.py

echo "== every text field and settings toggle has an accessible name"
python3 extras/juxtopposed/qml-a11y-name-check.py

echo "== file deletion keeps its target through library refreshes"
node extras/juxtopposed/delete-file-confirmation.cjs
echo "== TV guide refresh keeps the corrected programme"
node extras/juxtopposed/tv-guide-refresh.js
echo "== Home sections that can fit in the first frame"
node extras/juxtopposed/home-startup-test.mjs
echo "== seek bar time scale (the steps for a length and a width, its labels)"
node extras/juxtopposed/seek-time-scale-test.mjs
echo "all passed"
