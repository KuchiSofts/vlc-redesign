# Roadmap

Where **VLC Redesign** is going, program by program. This page follows the
[roadmap](https://github.com/KuchiSofts/vlc-redesign/blob/main/ROADMAP.md) of the repository, which is updated with
every upload; the full plan, frame by frame, is the
[master plan](https://github.com/KuchiSofts/vlc-redesign/blob/main/docs/MASTER-PLAN.md), and every change is in the
[changelog](https://github.com/KuchiSofts/vlc-redesign/blob/main/CHANGELOG.md).

Status: ✅ done · 🔨 in progress · 📋 to do · 💡 idea

## Where each program stands

Updated as the work moves (last: 2026-12-07, 0.9.5 test build: the review fixes, every new text translated; the cause of #282's dead mouse found and fixed; Customize Player and the player's library fixed, colors and a theme editor, Delete file, the border around the video).

| Program | Status | Progress | What is left |
|---|---|---|---|
| **Windows x64** | ✅ released 0.9.4 | ██████████ 100 % | — fixes as the issues bring them |
| **Windows on ARM64** | ✅ released 0.9.4 | ██████████ 100 % | a run by hand on a real ARM64 PC |
| **Linux** (x86_64, ARM64) | ✅ released 0.9.4 | ██████████ 100 % | the Flatpak on Flathub |
| **macOS** (Apple Silicon, Intel) | ✅ released 0.9.4 | ██████████ 100 % | tests on a Mac by hand |
| **Android** (phones) | ✅ released 0.9.1 | ██████████ 100 % | — tested on a real phone (Galaxy class) and emulators |
| **Android** (tablets) | ✅ released 0.9.1 | ██████████ 100 % | — tested on a real tablet (Galaxy Tab class) and emulators |
| **Android TV** | ✅ released 0.9.1 | ██████████ 100 % | — 1:1 with the Figma frames, lighter (no work in the background); tests on more TV boxes |
| **Samsung TV** (*Juxto Media Player*) | ✅ released 0.9.0 | ██████████ 100 % | — tested on a 2017 Samsung TV; the Samsung store (later) |
| **iPhone, iPad** | 💡 later | ░░░░░░░░░░ 0 % | after Android |

## Next: 0.9.5 and after

**0.9.5** is an update release of fixes, made as the issues bring them, and of the next contributions,
each reviewed before it is taken.

- 🟡 macOS: the player stops answering the mouse (#282): a third cause found on 2026-12-07 and fixed for
  0.9.5 (the first tool tip of a button left the interface deaf to the mouse, the keyboard still working);
  two others were fixed in 0.9.4
- ✅ Customize Player: spacers can be removed again; a remove button, Undo and Redo; the library beside the
  video follows Edit Sidebar
- 🟡 Colors and a theme editor: Original, Slate or your own theme, every color of the interface as CSS,
  edited live; any accent color (in a test build)
- ✅ A Delete file button for the play bar, added in Customize interface: the file playing goes to the
  Recycle Bin (discussion #288)
- ✅ The border around the video: its width in pixels, kept or hidden with the controls (discussion #285)
- 🟡 The window moved by dragging the video, as an option in Settings, off by default (discussion #285; in a
  test build)
- 🟡 A picture of your own for an artist, as an option in Settings, off by default (discussion #290; in a
  test build)
- 📋 Android: the next release starts with VideoLAN's latest work merged, and brings the thumb that
  scrolls long lists (discussion #269; ready in the Android repository)
- 🟡 Translations: every new text in the 72 languages, the Dutch and Estonian ones by volunteers on Weblate
- 🟡 Safety: a shared theme cannot reach the questions VLC asks; a playlist's guide cannot open a server's
  share; the updater starts only the file it checked (each change reviewed, then checked on the build)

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
