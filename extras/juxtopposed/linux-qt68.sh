#!/bin/sh
# Copyright (C) 2026 VLC authors and VideoLAN
# SPDX-License-Identifier: GPL-2.0-or-later
# Linux build against Qt 6.8.3; run inside the image from linux-qt68.Dockerfile
# after linux.sh has built build-m0/deps (medialibrary, wayland-scanner).
set -eu
cd /work
jobs=${JOBS:-$(nproc)}
export PKG_CONFIG_PATH="/work/build-m0/deps/lib/pkgconfig:${PKG_CONFIG_PATH:-}"
export LD_LIBRARY_PATH="/work/build-m0/deps/lib:${LD_LIBRARY_PATH:-}"
export PATH="/work/build-m0/deps/bin:$PATH"
mkdir -p build-qt68/linux build-qt68/logs
# (a fresh checkout or worktree has no configure yet)
[ -x configure ] || ./bootstrap > build-qt68/logs/bootstrap.log 2>&1
# A git worktree's .git names a Windows path git can't follow here: the
# version comes from src/revision.txt, written by `git describe` on the host
if ! git -C /work rev-parse >/dev/null 2>&1 && [ ! -s src/revision.txt ]; then
    echo 'Write src/revision.txt first (git describe --tags --long --match "?.*.*" --always).' >&2
    exit 1
fi
cd build-qt68/linux
# The Rust readers of bytes from other people (redesign-bytes), as on Windows
# and macOS: with Ubuntu's own Rust (rustc-1.91 and cargo-1.91 of the image,
# linux-qt68.Dockerfile), nothing downloaded. REDESIGN_BYTES=off builds without
# them (the C++ readers). An image made before them has no such folder.
redesign_bytes=
rust_bin=/usr/lib/rust-1.91/bin
if [ "${REDESIGN_BYTES:-on}" != off ]; then
    if [ -x "$rust_bin/cargo" ]; then
        export PATH="$rust_bin:$PATH"
        redesign_bytes=--enable-redesign-bytes
        echo "redesign-bytes: on ($(cargo --version))"
    else
        echo "redesign-bytes: this image has no $rust_bin/cargo (REDESIGN_BYTES=off builds with the C++ readers)" >&2
        exit 1
    fi
else
    echo "redesign-bytes: off (the C++ readers)"
fi
configured_bytes=
[ -x config.status ] && ./config.status --config 2> /dev/null | grep -q -- --enable-redesign-bytes \
    && configured_bytes=--enable-redesign-bytes
# With the translations (as the Windows build's -l): the interface
# language chosen in the settings needs them; configured again when the
# Rust readers are not as the tree was configured. Without asserts
# (--disable-debug), as the Windows and macOS packages are built: an assert
# that fails stops the player where the other systems play on
if [ ! -f Makefile ] || grep -q -- "--disable-nls" config.log || [ "$configured_bytes" != "$redesign_bytes" ] \
    || ! ./config.status --config 2> /dev/null | grep -q -- --disable-debug; then
    /work/configure --disable-debug --enable-nls --disable-skins2 --disable-rust --enable-wayland $redesign_bytes \
        --enable-qt --enable-medialibrary QMAKE6="$QTDIR/bin/qmake6" \
        CFLAGS='-O1 -g0' CXXFLAGS='-O1 -g0' > ../logs/configure.log 2>&1
fi
grep -q '^[^#].*-DQT_HAS_X11_COMPOSITOR' modules/gui/qt/Makefile
grep -q '^[^#].*-DQT_HAS_WAYLAND_COMPOSITOR' modules/gui/qt/Makefile
make -j"$jobs" > ../logs/build.log 2>&1
echo "BUILD OK"
