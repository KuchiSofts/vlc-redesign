# Roadmap

Where **VLC Redesign** is going, program by program. This page follows the
[roadmap](https://github.com/KuchiSofts/vlc-redesign/blob/main/ROADMAP.md) of the repository, which is updated with
every upload; the full plan, frame by frame, is the
[master plan](https://github.com/KuchiSofts/vlc-redesign/blob/main/docs/MASTER-PLAN.md), and every change is in the
[changelog](https://github.com/KuchiSofts/vlc-redesign/blob/main/CHANGELOG.md).

Status: ✅ done · 🟡 waiting for the reporter · 🔨 in progress · 📋 to do · 💡 idea

## Where each program stands

Updated as the work moves (last: 2026-12-16, the wiki and README brought up to date; VideoLAN's master merged and a test of #325 made stricter; two contributions taken for 0.9.9 and VideoLAN's master merged; 0.9.8 published, a full release with Android and the Samsung TV app).

| Program | Status | Progress | What is left |
|---|---|---|---|
| **Windows x64** | ✅ released 0.9.8 | ██████████ 100 % | — fixes as the issues bring them |
| **Windows on ARM64** | ✅ released 0.9.8 | ██████████ 100 % | a run by hand on a real ARM64 PC |
| **Linux** (x86_64, ARM64) | ✅ released 0.9.8 | ██████████ 100 % | the Flatpak on Flathub |
| **macOS** (Apple Silicon, Intel) | ✅ released 0.9.8 | ██████████ 100 % | tests on a Mac by hand |
| **Android** (phones) | ✅ released 0.9.8 | ██████████ 100 % | — tested on a real phone (Galaxy class) and emulators |
| **Android** (tablets) | ✅ released 0.9.8 | ██████████ 100 % | — tested on a real tablet (Galaxy Tab class) and emulators |
| **Android TV** | ✅ released 0.9.8 | ██████████ 100 % | — 1:1 with the Figma frames, lighter (no work in the background); tests on more TV boxes |
| **Samsung TV** (*Juxto Media Player*) | ✅ released 0.9.8 | ██████████ 100 % | — tested on a 2017 Samsung TV; the Samsung store (later) |
| **iPhone, iPad** | 💡 later | ░░░░░░░░░░ 0 % | after Android |

## Next: 0.9.9 and after

**0.9.9** is an update release of fixes, made as the issues bring them, and of the next contributions,
each reviewed before it is taken.

- 🟡 macOS: the player stops answering the mouse (#282): three causes fixed in 0.9.4 and 0.9.5; the
  reporter's confirmation is awaited
- 📋 Android: VideoLAN's latest work merged (588 commits since the app's last merge)
- 📋 More view types in the library: smaller and larger grids, a detailed list (discussion #300)
- ✅ Frame stepping held on a key or a jog/shuttle controller: the message stays on, it no longer blinks off between steps (#326)
- ✅ A build installed in /usr/local is "Built from source" in a problem report (#324, @JBWortley)
- ✅ Why a request or an update download failed is in the log (#325, @JBWortley); no path or query of the address in it, a test checks
- ✅ Windows: with a fixed startup volume, changing the sound device keeps the volume and mute (#327, @JBWortley)
- ✅ The Windows build from a Windows checkout passes the contribs' checksums (#332, @JBWortley)
- ✅ VideoLAN's master merged up to `7eda1c152d` (2026-12-17)
- ✅ The wiki and the README brought up to date, with a footer, a clearer sidebar and GitHub's note boxes
- ✅ Speed: the TV guide fills in without stutter, and "Up one folder" does not wait for the disk; a 20-minute memory soak showed no leak
- ✅ The player no longer freezes when a file ends while the library scans a folder (a lock of medialibrary)
- ✅ Folders page: a folder plays or goes to the queue from its menu (#335, @JBWortley)
- ✅ Live TV guide: the reminder mark says what it is, on hover and to screen readers, and shows at once (#334, @JBWortley)
- ✅ The wiki's Linux pages cover the Flatpak: its file, install, update and removal (#331, @JBWortley)
- ✅ The parser tests no longer fail on one slow moment of a shared CI machine (a slow-looking step is timed twice)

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
