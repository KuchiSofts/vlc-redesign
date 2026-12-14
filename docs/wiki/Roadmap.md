# Roadmap

Where **VLC Redesign** is going, program by program. This page follows the
[roadmap](https://github.com/KuchiSofts/vlc-redesign/blob/main/ROADMAP.md) of the repository, which is updated with
every upload; the full plan, frame by frame, is the
[master plan](https://github.com/KuchiSofts/vlc-redesign/blob/main/docs/MASTER-PLAN.md), and every change is in the
[changelog](https://github.com/KuchiSofts/vlc-redesign/blob/main/CHANGELOG.md).

Status: ✅ done · 🔨 in progress · 📋 to do · 💡 idea

## Where each program stands

Updated as the work moves (last: 2026-12-12, 0.9.7 published, an update release of the desktop apps, and its in-app update checked; Android stays at 0.9.6 and the Samsung TV app at 0.9.5; 0.9.8 started).

| Program | Status | Progress | What is left |
|---|---|---|---|
| **Windows x64** | ✅ released 0.9.7 | ██████████ 100 % | — fixes as the issues bring them |
| **Windows on ARM64** | ✅ released 0.9.7 | ██████████ 100 % | a run by hand on a real ARM64 PC |
| **Linux** (x86_64, ARM64) | ✅ released 0.9.7 | ██████████ 100 % | the Flatpak on Flathub |
| **macOS** (Apple Silicon, Intel) | ✅ released 0.9.7 | ██████████ 100 % | tests on a Mac by hand |
| **Android** (phones) | ✅ released 0.9.6 | ██████████ 100 % | — tested on a real phone (Galaxy class) and emulators |
| **Android** (tablets) | ✅ released 0.9.6 | ██████████ 100 % | — tested on a real tablet (Galaxy Tab class) and emulators |
| **Android TV** | ✅ released 0.9.6 | ██████████ 100 % | — 1:1 with the Figma frames, lighter (no work in the background); tests on more TV boxes |
| **Samsung TV** (*Juxto Media Player*) | ✅ released 0.9.5 | ██████████ 100 % | — tested on a 2017 Samsung TV; the Samsung store (later) |
| **iPhone, iPad** | 💡 later | ░░░░░░░░░░ 0 % | after Android |

## Next: 0.9.8 and after

**0.9.8** is an update release of fixes, made as the issues bring them, and of the next contributions,
each reviewed before it is taken.

- 🟡 macOS: the player stops answering the mouse (#282): three causes fixed in 0.9.4 and 0.9.5; the
  reporter's confirmation is awaited
- 📋 Android: VideoLAN's latest work merged (588 commits since the app's last merge)
- ✅ A key held down acts once (F went in and out of fullscreen at the key's repeat rate; volume and seek keys still repeat)
- ✅ The services (Radio Browser, podcasts) open from the Network page (#309; they had no way in from the library)
- ✅ A held Enter opens once; the second subtitle's switch, disc menu, boss key and sync marks act once when held
- ✅ Android: Live TV out of the cloud backup; a sign-in or a subtitle service's key is never sent on to another server
- ✅ A minimized window does no work for a theme's element rules; Android's right-to-left subtitle copies kept apart
- ✅ Android: subtitles read off the main thread (one sent from Remote Access, the files beside a video)
- ✅ Settings that stay (Show minor warnings, Reset all settings, the audio device list); keyboard and selection fixes in the library; update checks on slow links
- ✅ Faster start-up (theme editor, styler, menus and the code font on first use); leak and crash fixes at close; the update helper applies only a whole, checked stage
- ✅ Live TV: logins sent only to their own server; guides cut at a safe size; subtitle search quits, cancels and names files safely
- ✅ Live TV: quitting VLC is safe and quick (two crashes and a wait on a stuck logo fixed); its answers no longer wait on the cache cleaning
- ✅ Theme editor: Escape in the colour picker, typed values on Apply, removing a property everywhere, imports from devices refused, safe mode kept during a preview
- ✅ Interface sizes under 100%: 75% and 90% (discussion #300)
- ✅ Folders: a click selects, a double click opens, Ctrl and Shift select more, as Videos and Music do: an
  option, off (discussion #300)
- 📋 More view types in the library: smaller and larger grids, a detailed list (discussion #300)
- ✅ The play queue: an option in Settings, off at first, to clear it when its × closes it (discussion #300)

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
