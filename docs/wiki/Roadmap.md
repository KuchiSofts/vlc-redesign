# Roadmap

Where **VLC Redesign** is going, program by program. This page follows the
[roadmap](https://github.com/KuchiSofts/vlc-redesign/blob/main/ROADMAP.md) of the repository, which is updated with
every upload; the full plan, frame by frame, is the
[master plan](https://github.com/KuchiSofts/vlc-redesign/blob/main/docs/MASTER-PLAN.md), and every change is in the
[changelog](https://github.com/KuchiSofts/vlc-redesign/blob/main/CHANGELOG.md).

Status: ✅ done · 🔨 in progress · 📋 to do · 💡 idea

## Where each program stands

Updated as the work moves (last: 2026-12-11, 0.9.6 published, a full release of the desktop apps and Android, and its in-app update checked; 0.9.7 started).

| Program | Status | Progress | What is left |
|---|---|---|---|
| **Windows x64** | ✅ released 0.9.6 | ██████████ 100 % | — fixes as the issues bring them |
| **Windows on ARM64** | ✅ released 0.9.6 | ██████████ 100 % | a run by hand on a real ARM64 PC |
| **Linux** (x86_64, ARM64) | ✅ released 0.9.6 | ██████████ 100 % | the Flatpak on Flathub |
| **macOS** (Apple Silicon, Intel) | ✅ released 0.9.6 | ██████████ 100 % | tests on a Mac by hand |
| **Android** (phones) | ✅ released 0.9.6 | ██████████ 100 % | — tested on a real phone (Galaxy class) and emulators |
| **Android** (tablets) | ✅ released 0.9.6 | ██████████ 100 % | — tested on a real tablet (Galaxy Tab class) and emulators |
| **Android TV** | ✅ released 0.9.6 | ██████████ 100 % | — 1:1 with the Figma frames, lighter (no work in the background); tests on more TV boxes |
| **Samsung TV** (*Juxto Media Player*) | ✅ released 0.9.5 | ██████████ 100 % | — tested on a 2017 Samsung TV; the Samsung store (later) |
| **iPhone, iPad** | 💡 later | ░░░░░░░░░░ 0 % | after Android |

## Next: 0.9.7 and after

**0.9.7** is an update release of fixes, made as the issues bring them, and of the next contributions,
each reviewed before it is taken.

- 🟡 macOS: the player stops answering the mouse (#282): three causes fixed in 0.9.4 and 0.9.5; the
  reporter's confirmation is awaited
- ✅ Linux: the .deb, the .rpm and the Flatpak in every release, so a copy from a package gets every fix
  (#298, by @dsrsouza)
- ✅ Linux: the update check of a copy from a package asks for its own package by its full name, and for the
  Live TV package when that is installed (#299, by @dsrsouza)
- 📋 Android: VideoLAN's latest work merged (588 commits since the app's last merge)
- ✅ The time of the play bar: a press anywhere else ends its typing, on the video too, and the length stays
  shown meanwhile
- ✅ Small window: a right click beside the open play queue no longer opens a menu over the queue, and a
  drag on the dimmed page no longer picks up the card under it (discussion #300)
- ✅ A slip on the play bar or on one of its buttons no longer picks up the card hidden under the bar
- ✅ Small window: Esc and the mouse's Back button close the queue or the sidebar that lies open over the
  page
- ✅ "Next" of the header and the mouse's Forward button go to the page left with "Back"
- ✅ Esc goes back when no item has the keyboard (an empty page, or once the queue or a dialog has closed)
- ✅ Esc and F leave the window's fullscreen at the first press after a fullscreen video has ended
- ✅ F11 and the title bar's exit button leave a fullscreen that the video started (F or a double click on the video), with or without a picture
- 📋 Interface sizes under 100% (discussion #300; the sizes go from 100% to 200% today)
- 📋 Folders: a click selects, a double click opens, Ctrl and Shift select more, as Videos and Music do: an
  option, off (discussion #300)
- 📋 More view types in the library: smaller and larger grids, a detailed list (discussion #300)
- 📋 The play queue: a quicker way to take a song off (discussion #300; its author was asked which one)

And as the issues bring them:

- 📋 Hardening still to do, from the reviews of 11-27: the Windows update helper resumes or rolls back after a
  power cut in the middle of an update; subtitle service passwords in the system's keystore on macOS and Linux;
  a long pause of a cast to a Samsung TV (over an hour) keeps the cast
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
