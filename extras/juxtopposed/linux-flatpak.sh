#!/bin/sh
# Copyright (C) 2026 VLC authors and VideoLAN
# SPDX-License-Identifier: GPL-2.0-or-later
# The Flatpak of VLC Redesign as one file to install,
# vlc-redesign-X.Y.Z-ARCH.flatpak, made from the tarball of linux-packages.sh
# (the same build as the AppImage, .deb and .rpm) on the KDE 6.8 runtime.
# flatpak/org.kuchisofts.VLCRedesign.yml, the manifest that builds VLC from
# its source (for Flathub), stays as linux-packages.sh writes it.
# flatpak-builder needs its sandbox (bubblewrap): a privileged container.
#   docker run --rm --privileged -v "$PWD:/work" -v vlc-redesign-flatpak:/root/.local/share/flatpak \
#       ubuntu:24.04 sh /work/extras/juxtopposed/linux-flatpak.sh
# Options: --arch x86_64|aarch64, --out DIR (default build-qt68/packages)
set -eu
src=$(cd "$(dirname "$0")/../.." && pwd)
arch=$(uname -m)
out=
while [ $# -gt 0 ]; do
    case "$1" in
        --arch) arch=$2; shift 2 ;;
        --out) out=$2; shift 2 ;;
        *) echo "unknown option: $1" >&2; exit 2 ;;
    esac
done
out=${out:-$src/build-qt68/packages}
hpp="$src/modules/gui/qt/util/redesign_version.hpp"
version=$(sed -n 's/^#define VLC_REDESIGN_VERSION "\(.*\)"$/\1/p' "$hpp")
# (the id the program knows its own Flatpak by: one place for both)
id=$(sed -n 's/^#define VLC_REDESIGN_FLATPAK_ID "\(.*\)"$/\1/p' "$hpp")
[ -n "$id" ] || { echo "no Flatpak id in $hpp" >&2; exit 1; }
tarball="$out/vlc-redesign-$version-linux-$arch.tar.xz"
fp="$out/flatpak"
[ -f "$tarball" ] && [ -f "$fp/$id.desktop" ] \
    || { echo "no $tarball or $fp/$id.desktop: run linux-packages.sh first" >&2; exit 1; }

# A step that downloads, tried up to four times, a minute apart: Flathub's servers answered 503 for minutes
# at a time on 2026-12-04 (the runtime's download stopped the build), and a package mirror being updated
# answers 404 for a package its list names. $1 names the step in the log, the rest is its command.
again() {
    what=$1
    shift
    attempt=1
    until "$@"; do
        [ "$attempt" -lt 4 ] || { echo "$what: failed $attempt times" >&2; return 1; }
        echo "$what: failed (attempt $attempt), trying again in 60 s" >&2
        attempt=$((attempt + 1))
        sleep 60
    done
}
# (the lists are read again at every try)
packages() {
    apt-get update -qq \
        && DEBIAN_FRONTEND=noninteractive apt-get install -y -qq --no-install-recommends \
            flatpak flatpak-builder ca-certificates xz-utils librsvg2-common > /dev/null
}

# (librsvg: appstream compose reads the SVG icon through gdk-pixbuf)
if ! command -v flatpak-builder > /dev/null; then
    if command -v apt-get > /dev/null; then
        # (the archive from a mirror, when one is given: linux.Dockerfile)
        if [ -n "${UBUNTU_MIRROR:-}" ] && [ -f /etc/apt/sources.list.d/ubuntu.sources ]; then
            sed -i "s|http://archive.ubuntu.com/ubuntu|$UBUNTU_MIRROR|g; s|http://security.ubuntu.com/ubuntu|$UBUNTU_MIRROR|g" /etc/apt/sources.list.d/ubuntu.sources
        fi
        again "the packages of the Flatpak build" packages
    else
        dnf install -y -q flatpak flatpak-builder xz librsvg2
    fi
fi
again "Flathub, its address added" \
    flatpak remote-add --user --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo

stage=${STAGE:-/tmp/vlc-redesign-flatpak}
rm -rf "$stage"
mkdir -p "$stage"
cp "$tarball" "$stage/vlc-redesign.tar.xz"
cp "$fp/$id.desktop" "$fp/$id.svg" "$stage/"
# without the screenshots: flatpak-builder's appstream compose fetches them
# with no network in its sandbox and fails ("file-read-error"); Flathub
# mirrors them from the manifest of the source build
sed '/<screenshots>/,/<\/screenshots>/d' "$fp/$id.metainfo.xml" > "$stage/$id.metainfo.xml"
cat > "$stage/$id.yml" <<EOF
# VLC Redesign $version from its Linux build (linux-flatpak.sh)
id: $id
runtime: org.kde.Platform
runtime-version: '6.8'
sdk: org.kde.Sdk
command: vlc
finish-args:
  - --share=ipc
  # streams, casting, subtitle search, updates of the lists
  - --share=network
  - --socket=wayland
  - --socket=fallback-x11
  - --socket=pulseaudio
  # video decoding and drawing on the GPU
  - --device=dri
  # the media folders; other files are opened through the portal
  - --filesystem=xdg-videos
  - --filesystem=xdg-music:ro
  - --filesystem=/media:ro
  - --filesystem=/run/media:ro
  # the passwords in the desktop's keyring (GNOME, KDE), else in a file
  - --talk-name=org.freedesktop.secrets
  - --talk-name=org.kde.kwalletd5
  - --talk-name=org.kde.kwalletd
  - --own-name=org.videolan.kwallet.*
  # no screen saver while a video plays, the media keys (MPRIS)
  - --talk-name=org.freedesktop.ScreenSaver
  - --own-name=org.mpris.MediaPlayer2.vlc
modules:
  - name: vlc-redesign
    buildsystem: simple
    # (built already, without debug information)
    build-options:
      strip: false
      no-debuginfo: true
    build-commands:
      - mkdir -p /app/vlc-redesign
      - cp -a vlc-redesign/. /app/vlc-redesign/
      - rm -rf /app/vlc-redesign/include /app/vlc-redesign/lib/pkgconfig
      # the plugins cache again, with the times of the files once installed:
      # OSTree gives every file the time 0, and the bundle's cache, of their
      # build times, was stale at every start (each plugin loaded to check)
      - "find /app/vlc-redesign/lib/vlc/plugins -name '*.so' -exec touch -h -d @0 {} +"
      - LD_LIBRARY_PATH=/app/vlc-redesign/lib:/app/vlc-redesign/syslib /app/vlc-redesign/libexec/vlc/vlc-cache-gen /app/vlc-redesign/lib/vlc/plugins
      # VLC's own entries name the distribution's VLC
      - rm -rf /app/vlc-redesign/share/applications /app/vlc-redesign/share/kde4 /app/vlc-redesign/share/solid /app/vlc-redesign/share/metainfo
      - printf '#!/bin/sh\nexec /app/vlc-redesign/vlc "\$@"\n' > vlc && install -Dm755 vlc /app/bin/vlc
      - install -Dm644 $id.desktop /app/share/applications/$id.desktop
      - install -Dm644 $id.metainfo.xml /app/share/metainfo/$id.metainfo.xml
      - install -Dm644 $id.svg /app/share/icons/hicolor/scalable/apps/$id.svg
    sources:
      - type: file
        path: vlc-redesign.tar.xz
      - type: shell
        commands:
          - tar -xJf vlc-redesign.tar.xz && rm vlc-redesign.tar.xz
      - type: file
        path: $id.desktop
      - type: file
        path: $id.metainfo.xml
      - type: file
        path: $id.svg
EOF
cd "$stage"
# The runtime and the SDK from Flathub first, on their own: only that download is tried again. The build
# that follows reads no network (its sources are the files above), so a failure of it is the build's own,
# shown once and never passed over by a second try.
again "Flathub, the runtime of the Flatpak build" \
    flatpak-builder --user --install-deps-from=flathub --install-deps-only --arch="$arch" build "$id.yml"
flatpak-builder --user --disable-rofiles-fuse --force-clean --arch="$arch" --repo=repo build "$id.yml"
bundle="vlc-redesign-$version-$arch.flatpak"
flatpak build-bundle --arch="$arch" --runtime-repo=https://dl.flathub.org/repo/flathub.flatpakrepo \
    repo "$out/$bundle" "$id"
# with the checksums of the other packages
sums="$out/SHA256SUMS-linux-$arch.txt"
touch "$sums"
sed -i "/  $bundle\$/d" "$sums"
(cd "$out" && sha256sum "$bundle" >> "$sums")
rm -rf "$stage"
ls -l "$out/$bundle"
