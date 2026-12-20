# Roadmap

Where **VLC Redesign** is going, program by program. This page follows the
[roadmap](https://github.com/KuchiSofts/vlc-redesign/blob/main/ROADMAP.md) of the repository, which is updated with
every upload; the full plan, frame by frame, is the
[master plan](https://github.com/KuchiSofts/vlc-redesign/blob/main/docs/MASTER-PLAN.md), and every change is in the
[changelog](https://github.com/KuchiSofts/vlc-redesign/blob/main/CHANGELOG.md).

Status: ✅ done · 🟡 waiting for the reporter · 🔨 in progress · 📋 to do · 💡 idea

## Where each program stands

Updated as the work moves (last: 2026-12-20, 0.9.15 started; 0.9.14 published, an update release of the desktop apps: a click, a double click and a middle click on the video take any action of VLC, and the wheel and the mouse's side buttons take one in Keyboard Shortcuts (#361, #366, #367), and on a Mac the video shows inside the main window (#364); Android and the Samsung TV app stay at 0.9.8).

| Program | Status | Progress | What is left |
|---|---|---|---|
| **Windows x64** | ✅ released 0.9.14 | ██████████ 100 % | — fixes as the issues bring them |
| **Windows on ARM64** | ✅ released 0.9.14 | ██████████ 100 % | a run by hand on a real ARM64 PC |
| **Linux** (x86_64, ARM64) | ✅ released 0.9.14 | ██████████ 100 % | the Flatpak on Flathub |
| **macOS** (Apple Silicon, Intel) | ✅ released 0.9.14 | ██████████ 100 % | tests on a Mac by hand |
| **Android** (phones) | ✅ released 0.9.8 | ██████████ 100 % | — tested on a real phone (Galaxy class) and emulators |
| **Android** (tablets) | ✅ released 0.9.8 | ██████████ 100 % | — tested on a real tablet (Galaxy Tab class) and emulators |
| **Android TV** | ✅ released 0.9.8 | ██████████ 100 % | — 1:1 with the Figma frames, lighter (no work in the background); tests on more TV boxes |
| **Samsung TV** (*Juxto Media Player*) | ✅ released 0.9.8 | ██████████ 100 % | — tested on a 2017 Samsung TV; the Samsung store (later) |
| **iPhone, iPad** | 💡 later | ░░░░░░░░░░ 0 % | after Android |

## Next: 0.9.15 and after

**0.9.15** is an update release of fixes, made as the issues bring them, and of the next contributions,
each reviewed before it is taken.

- ✅ macOS: a white video area inside the main window (#364): fixed in 0.9.14 (the picture was placed below
  its area) and confirmed by its reporter on macOS 27
- 📋 macOS: with *Play video inside main window* off, the video's own window opened behind the main one on
  the test Macs (a clip given at the start): to check with a file opened later, and to bring it to the front
- 📋 Android: VideoLAN's latest work merged (588 commits since the app's last merge)
- 🟡 VideoLAN's new audio channels (11 commits of 2026-12-19) are held back until three faults found in them
  are fixed upstream: the sound stays as in 0.9.12
- 📋 More view types in the library: smaller and larger grids, a detailed list (discussion #300)
- 🟡 The readers of other people's data in Rust, one at a time, each compared with the C++ it replaces: the zip
  of subtitle archives first, in the Windows x86_64 build only for now. No change to what you see
- ✅ A time scale on the seek bar (#371): the setting *Show a time scale on the seek bar*, off by default
  (ticks with their times, as close together as the video's length and the bar's width allow). Run inside
  VLC on Windows: clips of 2 minutes to 2 hours, chapters, both themes, a right-to-left layout, the interface
  at 125 % and 150 %; a click on a tick lands on its time
- 📋 A video started part-way with `--start-time`: the times count from that point, and the gaps between
  chapters on the seek bar then sit at the wrong places (seen with and without the time scale): to compare
  with VLC 4's nightly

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
