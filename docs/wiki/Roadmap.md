# Roadmap

Where **VLC Redesign** is going, program by program. This page follows the
[roadmap](https://github.com/KuchiSofts/vlc-redesign/blob/main/ROADMAP.md) of the repository, which is updated with
every upload; the full plan, frame by frame, is the
[master plan](https://github.com/KuchiSofts/vlc-redesign/blob/main/docs/MASTER-PLAN.md), and every change is in the
[changelog](https://github.com/KuchiSofts/vlc-redesign/blob/main/CHANGELOG.md).

Status: ✅ done · 🟡 waiting for the reporter · 🔨 in progress · 📋 to do · 💡 idea

## Where each program stands

Updated as the work moves (last: 2026-12-18, 0.9.11 started with VideoLAN's master merged up to `25931ecef1`; 0.9.10 published, an update release of the desktop apps: next frame on a video opened paused (#345), long names in full under the mouse (#342), the resume prompt's Enter and Escape, the moving cat on Linux (X11), a stricter macOS CI and VideoLAN's master merged up to `0e819a81d0`; Android and the Samsung TV app stay at 0.9.8).

| Program | Status | Progress | What is left |
|---|---|---|---|
| **Windows x64** | ✅ released 0.9.10 | ██████████ 100 % | — fixes as the issues bring them |
| **Windows on ARM64** | ✅ released 0.9.10 | ██████████ 100 % | a run by hand on a real ARM64 PC |
| **Linux** (x86_64, ARM64) | ✅ released 0.9.10 | ██████████ 100 % | the Flatpak on Flathub |
| **macOS** (Apple Silicon, Intel) | ✅ released 0.9.10 | ██████████ 100 % | tests on a Mac by hand |
| **Android** (phones) | ✅ released 0.9.8 | ██████████ 100 % | — tested on a real phone (Galaxy class) and emulators |
| **Android** (tablets) | ✅ released 0.9.8 | ██████████ 100 % | — tested on a real tablet (Galaxy Tab class) and emulators |
| **Android TV** | ✅ released 0.9.8 | ██████████ 100 % | — 1:1 with the Figma frames, lighter (no work in the background); tests on more TV boxes |
| **Samsung TV** (*Juxto Media Player*) | ✅ released 0.9.8 | ██████████ 100 % | — tested on a 2017 Samsung TV; the Samsung store (later) |
| **iPhone, iPad** | 💡 later | ░░░░░░░░░░ 0 % | after Android |

## Next: 0.9.11 and after

**0.9.11** is an update release of fixes, made as the issues bring them, and of the next contributions,
each reviewed before it is taken.

- 🟡 macOS: the player stops answering the mouse (#282): three causes fixed in 0.9.4 and 0.9.5; the
  reporter's confirmation is awaited
- 📋 Android: VideoLAN's latest work merged (588 commits since the app's last merge)
- 📋 More view types in the library: smaller and larger grids, a detailed list (discussion #300)
- 🟡 Frame stepping with a key held (#326): fixed in 0.9.9; the reporter's confirmation is awaited
- 🟡 Next frame on the first video (#345): the case of a video opened paused fixed in 0.9.10; the reporter's
  confirmation is awaited
- ✅ VideoLAN's master merged up to `25931ecef1` (2026-12-18)
- ✅ Windows: the plugin cache is made even when an antivirus slows the plugins down (#346, by JBWortley)
- 🟡 A crash in software drawing (no graphics driver, as in Remote Desktop) when the window is resized while a video opens in full screen: being traced

And as the issues bring them:

- 📋 Hardening still to do, from the reviews of 11-27: subtitle service passwords in the system's keystore on
  macOS and Linux; a long pause of a cast to a Samsung TV (over an hour) keeps the cast
- 📋 Windows: the media controls (#210) on Windows 10 1809, and the contrast themes (#261, #212) with a real
  contrast theme turned on (both were checked on Windows 11 with the theme off)
- 📋 Live TV: the servers tried on real ones (Tvheadend, NextPVR, Channels DVR, an HDHomeRun tuner) and a paid
  Schedules Direct account; on Android and the Samsung TV app a Tvheadend server that takes only Digest sign-in
  plays with its access code (their players send Basic)
- 📋 The subtitle services with keys and accounts tried with real keys (SubSource, SubDL, OpenSubtitles.com and the
  seven others)
- 📋 Linux: the first update of the AppImage from the app, checked from one version to the next on real desktops
- 📋 Samsung TV: a USB drive played on a real TV (the folders of the TV's own storage are checked)
- 📋 Android TV: tests on more TV boxes (Google TV, Fire TV)

After it:

- 📋 Linux: the Flatpak on Flathub
- 📋 macOS and Windows on ARM64: a round by hand on a real Mac and a real ARM64 PC (both are tested on GitHub's
  machines at every build)
- 📋 Windows: tests on more real PCs (Windows 10, Intel graphics, screens of different scales)
- 📋 Code-signed Windows releases (no SmartScreen warning): SignPath Foundation accepted the project (11-20); the
  test signing works on x64 and ARM64; SignPath reviews the setup (11-20), then the release certificate
- 💡 The Samsung TV app in Samsung's store; the TV side of casting (drawn in the design); then iPhone and iPad
