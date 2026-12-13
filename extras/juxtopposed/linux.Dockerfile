# Copyright (C) 2026 VLC authors and VideoLAN
# SPDX-License-Identifier: GPL-2.0-or-later
FROM ubuntu:24.04@sha256:534baea6a22c03a63003dbc8dbe78fe34bc0d7e595d9a9dc9834884ff530eb55

ENV DEBIAN_FRONTEND=noninteractive
# the archive from a mirror, when one is given (CI: the one of the runners' cloud, archive.ubuntu.com
# and security.ubuntu.com out of reach on 2026-11-30); arm64 reads ports.ubuntu.com, left as it is
ARG UBUNTU_MIRROR=
RUN if [ -n "$UBUNTU_MIRROR" ]; then \
        sed -i "s|http://archive.ubuntu.com/ubuntu|$UBUNTU_MIRROR|g; s|http://security.ubuntu.com/ubuntu|$UBUNTU_MIRROR|g" /etc/apt/sources.list.d/ubuntu.sources; fi
# Each package step is tried up to four times, half a minute apart, its lists read again each time: a
# mirror that is being updated answers 404 for a package its list names (ports.ubuntu.com, 2026-12-02: the
# arm64 image, and with it the build, failed on one such answer).
RUN sed -i 's/^Types: deb$/Types: deb deb-src/' /etc/apt/sources.list.d/ubuntu.sources \
    && for attempt in 1 2 3 4; do \
        apt-get update \
        && apt-get build-dep -y --no-install-recommends vlc \
        && apt-get install -y --no-install-recommends \
           git curl ca-certificates autoconf automake libtool autopoint \
           build-essential pkg-config flex bison nasm meson ninja-build cmake \
           python3 qt6-base-dev qt6-base-private-dev qt6-declarative-dev \
           qt6-declarative-private-dev qt6-svg-dev qt6-shadertools-dev \
           qt6-tools-dev-tools qt6-wayland qt6-wayland-dev \
           qml6-module-qtquick qml6-module-qtquick-controls \
           qml6-module-qtquick-layouts qml6-module-qtquick-templates \
           qml6-module-qtquick-window qml6-module-qtqml-workerscript \
           qml6-module-qttest libsqlite3-dev xvfb xauth xdotool \
           ffmpeg pulseaudio-utils imagemagick \
        && break; \
        if [ "$attempt" = 4 ]; then exit 1; fi; \
        echo "packages: attempt $attempt failed, trying again in 30 s" >&2; sleep 30; \
    done \
    && rm -rf /var/lib/apt/lists/*

RUN for attempt in 1 2 3 4; do \
        apt-get update \
        && apt-get install -y --no-install-recommends qml6-module-qtqml-models \
           libxcb-xkb-dev libxcb-damage0-dev libxkbcommon-x11-dev pulseaudio openbox \
        && break; \
        if [ "$attempt" = 4 ]; then exit 1; fi; \
        echo "packages: attempt $attempt failed, trying again in 30 s" >&2; sleep 30; \
    done \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /work
USER ubuntu
