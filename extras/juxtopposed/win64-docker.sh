#!/bin/sh
# Copyright (C) 2026 VLC authors and VideoLAN
# SPDX-License-Identifier: GPL-2.0-or-later
# Windows build of the redesign; run inside the official image of
# extras/ci/gitlab-ci.yml (see win64-docker.ps1):
#   ARCH=x86_64   vlc-debian-win64-posix (GCC), as the win64 job
#   ARCH=aarch64  vlc-debian-llvm-ucrt (llvm-mingw), as the win64-arm-llvm
#                 job: UCRT and the Windows 10 API (-u -S 0x0A000006), as
#                 the prebuilt contribs of that job are built
#   /src    repository, read-only
#   /cache  prebuilt contrib archive ($CONTRIB_ARCHIVE)
#   /build  persistent volume: source copy, tools, contribs, objects
#   /out    portable package destination on the host
set -eu
# STRIP=1: strip debug information from the packaged binaries (release zip)
jobs=${JOBS:-$(nproc)}
arch=${ARCH:-x86_64}
case $arch in
    x86_64)
        triplet=x86_64-w64-mingw32
        builddir=win64
        contribdir=contrib/contrib-win64
        prefix=contrib/$triplet
        archflags= ;;
    aarch64)
        triplet=aarch64-w64-mingw32
        # (the names build.sh gives them with -u)
        builddir=winarm64-ucrt
        contribdir=contrib/contrib-winarm64-ucrt
        prefix=contrib/${triplet}ucrt
        archflags='-u -S 0x0A000006' ;;
    *)
        echo "Unknown ARCH $arch (x86_64 or aarch64)" >&2
        exit 1 ;;
esac

# Build inside the volume: the host mount is too slow for compiling and
# bootstrap writes into the source tree. Only files git knows about
# (tracked, or new and not ignored) are synced, so build products in the
# volume survive. Files are compared by content and changed ones get the
# time of the copy: keeping the host mtime would leave a file edited during
# a previous build older than the outputs made from its former content.
mkdir -p /build/vlc
git -C /src -c safe.directory='*' ls-files -z --cached --others --exclude-standard \
    > /build/files.new
# The contribs' checksum lists are copied apart, with LF line endings: the
# contribs' check (CHECK_SHA512) greps them for "<tarball>$", which no line
# of a CRLF checkout (a Windows one) matches, and a contrib built from
# source here stopped at its checksum. Written only when they differ, so
# their time (a prerequisite of the .sum-* stamps) stays.
grep -zv '^contrib/src/[^/]*/SHA512SUMS$' /build/files.new > /build/files.rsync || true
rsync -rl --checksum --ignore-missing-args --from0 --files-from=/build/files.rsync /src/ /build/vlc/
tr '\0' '\n' < /build/files.new | grep '^contrib/src/[^/]*/SHA512SUMS$' | while read -r f; do
    # (one deleted in the checkout but not in git: left out, as rsync does)
    [ -f "/src/$f" ] || continue
    tr -d '\r' < "/src/$f" | cmp -s - "/build/vlc/$f" 2>/dev/null && continue
    mkdir -p "$(dirname "/build/vlc/$f")"
    tr -d '\r' < "/src/$f" > "/build/vlc/$f"
done
if [ -f /build/files.old ]; then
    tr '\0' '\n' < /build/files.old | sort > /build/files.old.txt
    tr '\0' '\n' < /build/files.new | sort > /build/files.new.txt
    comm -23 /build/files.old.txt /build/files.new.txt \
        | (cd /build/vlc && xargs -r -d '\n' rm -f --)
fi
mv /build/files.new /build/files.old
cd /build/vlc

strip_package() {
    # Windows loads no image of 2 GB or more (error 193, "not a valid Win32
    # application"): with Qt 6.12 the interface's debug build is 2.2 GB. Such
    # a file loses its DWARF first and keeps its symbols, for gdb and for the
    # map below (nm read nothing from the whole one)
    find /build/package -name '*.dll' -size +2000M | while read -r f; do
        echo "Over 2 GB, debug info dropped: $f"
        $triplet-strip --strip-debug "$f"
    done
    [ "${STRIP:-}" = 1 ] || return 0
    # SYMBOLS=<dir>: first keep the function addresses of each binary there
    # (<path>.map: sorted, demangled), so that the offsets in a crash dump of
    # the stripped package can still be named
    if [ -n "${SYMBOLS:-}" ]; then
        # (read once its DWARF is gone, which the strip below removes anyway:
        # nm of the interface's whole debug build gave nothing, so its
        # crashes could not be named. An empty map is said in the log, and
        # never stops the build)
        (cd /build/package && find . -type f \( -name '*.dll' -o -name '*.exe' \)) | while read -r f; do
            mkdir -p "$SYMBOLS/$(dirname "$f")"
            $triplet-strip --strip-debug "/build/package/$f" || true
            $triplet-nm -C -n --defined-only "/build/package/$f" \
                >/tmp/symbols.txt 2>/tmp/symbols.err && rc=0 || rc=$?
            grep -E '^[0-9a-f]+ [Tt] ' /tmp/symbols.txt > "$SYMBOLS/$f.map" || true
            [ -s "$SYMBOLS/$f.map" ] \
                || echo "No symbols for $f (nm exit $rc): $(head -c 300 /tmp/symbols.err)"
            rm -f /tmp/symbols.txt /tmp/symbols.err
        done
    fi
    find /build/package -type f \( -name '*.dll' -o -name '*.exe' \)         -exec $triplet-strip --strip-unneeded {} +
}

# The program that applies an update once VLC has quit (see
# extras/juxtopposed/updater); no PE time stamp, so an update leaves it alone
# when it didn't change. Its version resource is filled by VLC's
# config.status, with the version of the other binaries. It carries the
# release key and its check, the ones the interface has (modules/gui/qt/util).
build_updater() {
    (cd $builddir && ./config.status \
        --file=bin/vlc-redesign-update.rc:/src/extras/juxtopposed/updater/vlc-redesign-update.rc.in)
    $triplet-windres -i $builddir/bin/vlc-redesign-update.rc -o $builddir/bin/vlc-redesign-update-rc.o
    $triplet-gcc -O2 -municode -mwindows -static -Wl,--no-insert-timestamp \
        -I /src/modules/gui/qt/util \
        -o /build/package/vlc-redesign-update.exe \
        /src/extras/juxtopposed/updater/vlc-redesign-update.c \
        /src/extras/juxtopposed/updater/logo-icons.c $builddir/bin/vlc-redesign-update-rc.o \
        -ladvapi32 -lshell32 -lole32 -luuid -lwindowscodecs
}

# The prebuilt libupnp never returns from its HTTP requests (pupnp renames
# the MinGW string functions into ones calling themselves, see
# contrib/src/upnp): build it from source with the fix, once per contrib
# prefix (a prebuilt archive brings the old one back), and link the UPnP
# plugin again.
# The prebuilt medialibrary can lock up for good when a media ends while the
# library scans: its lock wakes one waiter where the one with priority (the
# player saving the position) needs it (see contrib/src/medialibrary). Same
# remedy.
from_source() {
    pkg=$1
    stamp=$prefix/.$pkg-from-source
    sum=$(cat contrib/src/$pkg/rules.mak contrib/src/$pkg/*.patch | sha1sum | cut -d' ' -f1)
    [ "$(cat "$stamp" 2>/dev/null)" = "$sum" ] && return 1
    # (set -e does not apply in a function called as a condition)
    # (unpacked again: a tree unpacked before a new patch would be built without it)
    (cd $contribdir && rm -rf $pkg .$pkg && make .$pkg) || exit 1
    echo "$sum" > "$stamp"
    rm -f $builddir/modules/lib${2}_plugin.la
}

# 0 when one of them was built again (the plugins need a new link)
contribs_from_source() {
    rebuilt=1
    from_source upnp upnp && rebuilt=0
    from_source medialibrary medialibrary && rebuilt=0
    return $rebuilt
}

# The copy has no .git: src/Makefile then reads the version from revision.txt.
git -C /src -c safe.directory='*' describe --tags --long --match '?.*.*' --always \
    > /build/revision.txt
cmp -s /build/revision.txt src/revision.txt || cp /build/revision.txt src/revision.txt
# The worktree's git variables were for the two commands above only: contribs
# that fetch with git (fxc2, for the Qt tools a new Qt needs) refuse a
# GIT_WORK_TREE without their own GIT_DIR
unset GIT_DIR GIT_WORK_TREE

# Qt's tools for this machine (moc, qmlimportscanner, qsb...) at the version
# of the contribs' Qt. VideoLAN's images carry 6.8.3 in /opt/tools; the
# prebuilt contribs of Qt 6.12 were built against tools of their own, looked
# for in /build/vlc/contrib (their target_qt.conf: HostPrefix=../../), which
# the archive leaves out. Built once (about 15 minutes) into QT_TOOLS (the
# volume, or a folder the CI keeps between runs) and linked into
# /build/vlc/contrib; `make prebuilt` only replaces contrib/<triplet>.
qt_host_tools() {
    tools=${QT_TOOLS:-/build/qt-tools}
    want=$(sed -n 's/^QTBASE_VERSION_MAJOR := //p' contrib/src/main.mak).$(sed -n 's/^QTBASE_VERSION := $(QTBASE_VERSION_MAJOR)\.//p' contrib/src/main.mak)
    case $want in
        [0-9]*.[0-9]*.[0-9]*) ;;
        *) echo "Qt's version not read from contrib/src/main.mak ($want)" >&2; return 1 ;;
    esac
    if [ "$("$tools/bin/qmake6" -query QT_VERSION 2>/dev/null)" != "$want" ] \
        || [ ! -x "$tools/libexec/qmlimportscanner" ] || [ ! -x "$tools/bin/qsb" ]; then
        echo "Building Qt $want's tools for this machine (once)"
        rm -rf /build/qt-host "${tools:?}"/*
        mkdir -p /build/qt-host "$tools"
        (cd /build/qt-host \
            && /build/vlc/contrib/bootstrap --host=$triplet --prefix=/build/qt-host/$triplet > /build/qt-host.log 2>&1 \
            && make -j"$jobs" BUILDPREFIX="$tools" TARBALLS=/build/vlc/contrib/tarballs \
                .qt-tools .qtshadertools-tools .qtdeclarative-tools >> /build/qt-host.log 2>&1) \
            || { tail -40 /build/qt-host.log >&2; echo "Qt $want's tools failed (/build/qt-host.log)" >&2; return 1; }
        have=$("$tools/bin/qmake6" -query QT_VERSION 2>/dev/null || true)
        [ "$have" = "$want" ] || { echo "Qt's tools are $have, not $want" >&2; return 1; }
        # (the sources and build trees: several GB the build needs no more)
        rm -rf /build/qt-host
    fi
    for d in "$tools"/*; do
        dst=/build/vlc/contrib/${d##*/}
        case ${d##*/} in src|tarballs|bootstrap|contrib-*|*-w64-mingw32) continue ;; esac
        # (a folder of tools installed there directly by an older run)
        [ -L "$dst" ] || rm -rf "$dst"
        ln -sfn "$d" "$dst"
    done
    # What moc, qmlcachegen and rcc made with tools of another version does not
    # compile against this Qt, and make never remakes it (its rules know the
    # sources, not the tools): the interface's objects go
    if [ "$(cat /build/.qt-tools-used 2>/dev/null)" != "$want" ]; then
        rm -rf "$builddir/modules/gui/qt"
        echo "$want" > /build/.qt-tools-used
    fi
}
qt_host_tools

archive=${CONTRIB_ARCHIVE:?prebuilt contrib archive of extras/ci/get-contrib-sha.sh}
if [ ! -s "$archive" ]; then
    echo "Missing $archive" >&2
    exit 1
fi
mkdir -p $contribdir
latest=$contribdir/vlc-contrib-$triplet-latest.tar.zst
if ! cmp -s "$archive" "$latest"; then
    cp "$archive" "$latest"
    rm -rf $prefix
fi

# The catalogs (po/*.gmo) are made again only when vlc.pot changes: a
# translation changed alone kept its previous catalog. Always made again
# (seconds).
rm -f po/*.gmo po/stamp-po $builddir/po/*.gmo $builddir/po/stamp-po

# A package that lacks a part (an install that stopped half way) never
# passes: the programs, the core, the translations, the Lua scripts and the
# plugins every copy needs, and most of the others
check_package() {
    for f in vlc.exe libvlc.dll libvlccore.dll vlc-cache-gen.exe vlc-preparser.exe \
             plugins/gui/libqt_plugin.dll plugins/codec/libavcodec_plugin.dll \
             plugins/demux/libmkv_plugin.dll plugins/video_output/libdirect3d11_plugin.dll \
             plugins/audio_output/libmmdevice_plugin.dll plugins/access/libfilesystem_plugin.dll \
             plugins/lua/liblua_plugin.dll plugins/misc/libmedialibrary_plugin.dll; do
        test -s "/build/package/$f" || { echo "Not in the package: $f" >&2; return 1; }
    done
    plugins=$(find /build/package/plugins -name '*.dll' | wc -l)
    [ "$plugins" -ge 300 ] || { echo "Only $plugins plugins in the package" >&2; return 1; }
    translations=$(find /build/package/locale -name '*.mo' 2>/dev/null | wc -l)
    [ "$translations" -ge 20 ] || { echo "Only $translations translations in the package" >&2; return 1; }
    test -d /build/package/lua/intf || { echo "No Lua scripts in the package" >&2; return 1; }
}

# QUICK=1: the tree is configured already, only rebuild what changed. A full
# build.sh run bootstraps and configures again, which takes minutes. A new
# contrib archive removed the contribs above: only a full run unpacks them
# (a quick one went on without them and configure found no Lua).
if [ "${QUICK:-}" = 1 ] && [ -f $builddir/Makefile ] && [ -d $prefix/include ]; then
    export PATH="/build/vlc/extras/tools/build/bin:$PATH"
    contribs_from_source || true
    make -C $builddir -j"$jobs"
    make -C $builddir package-win-common
    check_package
    build_updater
    strip_package
    rsync -rt --omit-dir-times --delete --checksum --exclude=/portable --exclude='*.old-*' \
        /build/package/ /out/
    echo "Package ready: $(du -sh /out | cut -f1)"
    exit 0
fi

# The prebuilt srt, x265 and gme pkg-config files list -lgcc_s, so their
# plugins would import libgcc_s_seh-1.dll, which the plugin loader never
# finds (it only searches System32). Resolve -lgcc_s to the static unwinder,
# as -static-libgcc does; this -L comes before the contrib one. (GCC only:
# llvm-mingw has no libgcc and links its own unwinder statically, build.sh.)
if [ "$arch" = x86_64 ]; then
    mkdir -p /build/static-libgcc
    cp "$($triplet-gcc -print-file-name=libgcc_eh.a)" /build/static-libgcc/libgcc_s.a
    export LDFLAGS="${LDFLAGS:-} -static-libgcc -L/build/static-libgcc"
fi
export JOBS="$jobs"
# The Rust readers of bytes from other people (redesign-bytes): x86_64
# since 0.9.15, ARM64 since 0.9.16. The Rust target is configure's (GCC's
# MinGW: -gnu; llvm-mingw, the ARM64 image: -gnullvm). A tree configured
# before this needs one build without -Quick to take the option.
# REDESIGN_BYTES=off builds without them (the C++ readers). Asked of the
# stable toolchain: rust-toolchain.toml at the root of the tree asks for
# nightly, for VideoLAN's Rust modules.
case "$arch" in
    x86_64) rust_target=x86_64-pc-windows-gnu ;;
    aarch64) rust_target=aarch64-pc-windows-gnullvm ;;
esac
if [ "${REDESIGN_BYTES:-on}" != off ]; then
    if command -v cargo >/dev/null 2>&1 \
       && RUSTUP_TOOLCHAIN=stable rustup target list --installed 2>/dev/null | grep -qx "$rust_target"; then
        export CONFIGFLAGS="${CONFIGFLAGS:-} --enable-redesign-bytes"
        echo "redesign-bytes: on, $rust_target ($(RUSTUP_TOOLCHAIN=stable cargo --version))"
    else
        echo "redesign-bytes: this image has no stable Rust with the $rust_target target" >&2
        echo "(REDESIGN_BYTES=off builds with the C++ readers)" >&2
        exit 1
    fi
else
    echo "redesign-bytes: off (the C++ readers)"
fi
rm -rf /build/package
# Fail instead of silently rebuilding every contrib from source.
sed 's/|| PREBUILT_FAILED=yes/|| exit 1/' extras/package/win32/build.sh \
    > extras/package/win32/build-prebuilt-only.sh
# -l: with the translations (--enable-nls), or the language chosen in the
# settings does nothing (issue #5); a tree configured without them needs a
# build without -Quick once.
# With -o and no installer (-i) build.sh only installs the package
# (package-win-common): any failure is a real one. Release mode (-r) also
# asks for upstream's zip, 7z and NSIS installer (INSTALLER=r), which make
# package-win32 look for a vlc-<version> folder that -o never writes, and the
# build failed at its very end: an -i that names none of them comes after it.
release_only=
for a in "$@"; do
    case $a in
        -r) release_only='-i none' ;;
        -i*) release_only=; break ;;
    esac
done
status=0
# shellcheck disable=SC2086 # (archflags, release_only: several options)
sh extras/package/win32/build-prebuilt-only.sh -a $arch $archflags -p -l -o /build/package "$@" $release_only || status=$?
rm -f extras/package/win32/build-prebuilt-only.sh
if [ "$status" -ne 0 ]; then
    echo "build.sh failed ($status)" >&2
    exit "$status"
fi

check_package
if contribs_from_source; then
    make -C $builddir -j"$jobs"
    make -C $builddir package-win-common
fi
build_updater
strip_package
# The host mount refuses owner/group/permission and directory time changes.
# portable/ holds the test profile (VLC uses it instead of %APPDATA%\vlc).
# *.old-* are DLLs win64-docker.ps1 moved aside because a dead VLC maps them.
rsync -rt --omit-dir-times --delete --checksum --exclude=/portable --exclude='*.old-*' \
    /build/package/ /out/
echo "Package ready: $(du -sh /out | cut -f1)"
