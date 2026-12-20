# Roadmap

Where **VLC Redesign** is going, program by program. This page follows the
[roadmap](https://github.com/KuchiSofts/vlc-redesign/blob/main/ROADMAP.md) of the repository, which is updated with
every upload; the full plan, frame by frame, is the
[master plan](https://github.com/KuchiSofts/vlc-redesign/blob/main/docs/MASTER-PLAN.md), and every change is in the
[changelog](https://github.com/KuchiSofts/vlc-redesign/blob/main/CHANGELOG.md).

Status: ✅ done · 🟡 waiting for the reporter · 🔨 in progress · 📋 to do · 💡 idea

## Where each program stands

Updated as the work moves (last: 2026-12-19, 0.9.14 started; 0.9.13 published, an update release of the desktop apps: on Windows a key typed with the extended-key flag works at its first press (a cause of #345), and VideoLAN's master merged up to `c4d6e22b5c` (its audio channel series held back); Android and the Samsung TV app stay at 0.9.8).

| Program | Status | Progress | What is left |
|---|---|---|---|
| **Windows x64** | ✅ released 0.9.13 | ██████████ 100 % | — fixes as the issues bring them |
| **Windows on ARM64** | ✅ released 0.9.13 | ██████████ 100 % | a run by hand on a real ARM64 PC |
| **Linux** (x86_64, ARM64) | ✅ released 0.9.13 | ██████████ 100 % | the Flatpak on Flathub |
| **macOS** (Apple Silicon, Intel) | ✅ released 0.9.13 | ██████████ 100 % | tests on a Mac by hand |
| **Android** (phones) | ✅ released 0.9.8 | ██████████ 100 % | — tested on a real phone (Galaxy class) and emulators |
| **Android** (tablets) | ✅ released 0.9.8 | ██████████ 100 % | — tested on a real tablet (Galaxy Tab class) and emulators |
| **Android TV** | ✅ released 0.9.8 | ██████████ 100 % | — 1:1 with the Figma frames, lighter (no work in the background); tests on more TV boxes |
| **Samsung TV** (*Juxto Media Player*) | ✅ released 0.9.8 | ██████████ 100 % | — tested on a 2017 Samsung TV; the Samsung store (later) |
| **iPhone, iPad** | 💡 later | ░░░░░░░░░░ 0 % | after Android |

## Next: 0.9.14 and after

**0.9.14** is an update release of fixes, made as the issues bring them, and of the next contributions,
each reviewed before it is taken.

- 🟡 macOS: the player stops answering the mouse (#282): three causes fixed in 0.9.4 and 0.9.5; the
  reporter's confirmation is awaited
- 🟡 macOS 27 (Golden Gate): a white screen reported with 0.9.13 (#364). The interface draws on test Macs with
  macOS 15, 26 and 27; their video cannot be judged (no graphics card). A screenshot is asked from the reporter
- 📋 Android: VideoLAN's latest work merged (588 commits since the app's last merge)
- 🟡 VideoLAN's new audio channels (11 commits of 2026-12-19) are held back until three faults found in them
  are fixed upstream: the sound stays as in 0.9.12
- 📋 More view types in the library: smaller and larger grids, a detailed list (discussion #300)
- ✅ The mouse's Back and Forward buttons with an action of the user's choice in the player, such as seeking
  (#361): set in Keyboard Shortcuts; without one they do as before
- ✅ A click, a double click and a middle click on the video with any action of VLC: a double click that plays or
  pauses (#366), a middle click for fullscreen (#367). Set in Settings → Controls → Mouse; the defaults as before
- ✅ The mouse wheel with any action, in any direction, with or without a key held (frame by frame, for example):
  set in Keyboard Shortcuts
- 🟡 The readers of other people's data in Rust, one at a time, each compared with the C++ it replaces: the zip
  of subtitle archives first, in the Windows x86_64 build only for now. No change to what you see
- 🟡 Next frame on the first video with a shuttle (#345): a cause found and fixed in 0.9.13 (a key typed with
  the extended-key flag did nothing until it had been pressed once on the keyboard, a fault of Qt's key table
  on Windows; reproduced in Windows Sandbox); the reporter's key history shows his shuttle types E that way (scan code 112); his word that 0.9.13 works
  with it is awaited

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
