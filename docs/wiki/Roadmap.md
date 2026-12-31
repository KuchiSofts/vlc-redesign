# Roadmap

Where **VLC Redesign** is going, program by program. This page follows the
[roadmap](https://github.com/KuchiSofts/vlc-redesign/blob/main/ROADMAP.md) of the repository, which is updated with
every upload; the full plan, frame by frame, is the
[master plan](https://github.com/KuchiSofts/vlc-redesign/blob/main/docs/MASTER-PLAN.md), and every change is in the
[changelog](https://github.com/KuchiSofts/vlc-redesign/blob/main/CHANGELOG.md).

Status: ✅ done · 🟡 waiting for the reporter · 🔨 in progress · 📋 to do · 💡 idea

## Where each program stands

Updated as the work moves (last: 2026-12-31, 0.9.23 published, an update release of the desktop apps with Android 0.9.23: Live TV channels and other network addresses cast from a phone or tablet to DLNA TVs (#364); the Samsung TV app stays at 0.9.22; 0.9.22 published, a full release with Android and the Samsung TV app: more ways to sort in every app; 0.9.21 published, an update release of the desktop apps: sound and picture together from the start in MP4 files (discussion #413) and with an external sound file, and more checks against broken files and network answers; Android and the Samsung TV app stay at 0.9.20; 0.9.20 published, a full release with Android and the Samsung TV app: updates inside the app, Picture in Picture above other apps, casting to DLNA TVs from Android, more of the icon in the theme editor; 0.9.19 published, a full release with Android and the Samsung TV app: updates keep the settings and the folder, an icon of your own, many fixes; 0.9.18 published, an update release of the desktop apps: the color of the logo in a theme, on Windows also in the shortcuts and the icons of media files (#397), and a switch for the classic menu bar (#399); Android and the Samsung TV app stay at 0.9.17; 0.9.17 published, a full release: Radio, a page of its own in every app; 0.9.16 published, a full release with Android and the Samsung TV app: logins and tokens stay in the app; the Rust readers in every desktop package (Windows x64 and ARM64, macOS, Linux); VideoLAN's work up to 2026-12-22; 0.9.15 published, an update release of the desktop apps: a time scale on the player's seek bar, as a setting (#371); Android and the Samsung TV app stay at 0.9.8).

| Program | Status | Progress | What is left |
|---|---|---|---|
| **Windows x64** | ✅ released 0.9.23 | ██████████ 100 % | — fixes as the issues bring them |
| **Windows on ARM64** | ✅ released 0.9.23 | ██████████ 100 % | a run by hand on a real ARM64 PC |
| **Linux** (x86_64, ARM64) | ✅ released 0.9.23 | ██████████ 100 % | the Flatpak on Flathub |
| **macOS** (Apple Silicon, Intel) | ✅ released 0.9.23 | ██████████ 100 % | tests on a Mac by hand |
| **Android** (phones) | ✅ released 0.9.23 | ██████████ 100 % | — tested on a real phone (Galaxy class) and emulators |
| **Android** (tablets) | ✅ released 0.9.23 | ██████████ 100 % | — tested on a real tablet (Galaxy Tab class) and emulators |
| **Android TV** | ✅ released 0.9.23 | ██████████ 100 % | — 1:1 with the Figma frames, lighter (no work in the background); tests on more TV boxes |
| **Samsung TV** (*Juxto Media Player*) | ✅ released 0.9.22 | ██████████ 100 % | — tested on a 2017 Samsung TV; the Samsung store (later) |
| **iPhone, iPad** | 💡 later | ░░░░░░░░░░ 0 % | after Android |

## Next: 0.9.24 and after

- 🔨 0.9.24, in a pull request: the right green and blue for wide-gamut video on Windows, a Lua playlist
  script that closed the player, the search line of the Renderer menu in the light theme, the order of rows
  dragged in a playlist, a network address shown without its password, the theme editor's "Pick an
  element" on Linux, no black frame round the window and no black square behind the time over the seek bar
  on a Linux desktop that nothing composes, the System
  theme following light and dark while the program is open, lists of the library that drop what was removed,
  three fixes of subtitles (Hebrew with vowel points, a search in the first moment of a video, "Add
  Subtitles"), and three of an artist's page (a clicked column keeps its sort, the arrow keys from an album
  heading, the press of a screen reader)
- ✅ Updates inside the app (0.9.20): a small update downloads by itself with its progress on the card, a copy in
  Program Files takes small updates with one question from Windows and no installer, an update through the
  installer shows no wizard, and VLC opens again where you were
- ✅ VideoLAN's master merged up to `ec32a7a4f2` (2026-12-31)
- ✅ At a faster or slower speed the sound is no longer late (discussion #413; measured on Linux)
- ✅ Linux with Hyprland before 0.57: a black picture in full screen (#404) is Hyprland's, fixed there in 0.57;
  the way round it for older ones is in the guide
- ✅ Picture in Picture as a small window that floats above your other apps, with its own key (#410,
  discussion #280): Ctrl+Shift+P or the button of Customize Player; the video in a small card over the library
  and the Pop-Up player on Android stay as they are
- ✅ The color of the logo on every logo: the small icon on a video's thumbnail in Explorer, the Welcome and
  About windows, Media information and the video window of its own (#397)
- ✅ A crash while closing after the Videos page was open, found in a crash report from a Mac (#364)
- ✅ macOS: casting from Playback › Renderer in the menu bar, as from the menu on the video (#364: fixed in 0.9.20, its
  reporter confirmed it on 2026-12-30)
- ✅ VLC's core read line by line (2026-12-28): the log leaves logins out in every system language (Linux, a
  Turkish or Azerbaijani system kept some), a text with a time format that gives nothing no longer stops VLC,
  a cookie with an empty path, the display's color profile on Windows, and small fixes beside them
- ✅ VLC's core, the second list (2026-12-28): shuffle with Repeat all no longer ends VLC, the settings file is
  replaced in one step (Windows), random numbers that could be guessed (Linux, macOS), and small fixes beside
  them
- ✅ Seven reports with patches from a contributor (#423 to #429), written again here with tests: saved logins
  kept when a line of their file is damaged (Linux, macOS), names from outside drawn as plain text everywhere,
  Sign Out of Live TV forgets a login typed inside the address, and small fixes beside them
- ✅ Ten of eleven more from the same contributor (#430 to #440), written again here with tests: online subtitles
  (Addic7ed in every chosen language, the ad of a short subtitle, odd zip downloads; on Android and the Samsung
  TV app too), Live TV (a logo whose server is gone, a guide cell whose start moved),
  durations just under an hour, a theme color edited for one scheme, and small fixes beside them
- ✅ VLC's core, the third list (2026-12-28): stereo mode works, previous chapter goes to the start of the
  chapter, the speed kept for a video comes back with it, a cut WAV file plays, VLC closes where it could wait
  for ever, and small fixes beside them
- ✅ VLC's Lua scripts and Apple modules, the fifth list (2026-12-29): the telnet and command line interfaces
  survive a narrow width, the web interface's `unset_renderer` works, VLSub's redirects and hash, and on a Mac
  a VLC 3 password is offered again and a tall camera picture stays inside its memory
- ✅ VLC on Windows, the fourth list (2026-12-29): `--language=fr` opens the file after it, what the PC plays and
  a part of the screen can be recorded, Setup asks a running copy to close, an HDR screen gets the HDR10 values
- ✅ VLC's core, the rest of the fourth list (2026-12-29): a crop with a forced aspect ratio keeps the picture, a
  video effect turned on during play keeps both, the equalizer no longer cuts the sound when it is turned on or
  off, the queue's moves and sorts, and small fixes beside them
- ✅ The start page can be a folder or a playlist pinned to the sidebar (#415)
- ✅ Linux: Video ▸ Crop cuts the picture (VideoLAN's OpenGL display squeezed it into the cropped size;
  2026-12-29)
- ✅ Android: casting to DLNA TVs from the phone and the tablet (#364), tried from a phone with a Samsung TV: play from
  where the video was, pause, seek, stop. The TV plays the device's own files as they are.
- ✅ Android: Live TV channels, links and files of the network cast to DLNA TVs too (#364; 0.9.23), tried from a
  phone with a Samsung TV. The channel's address stays on the phone.
- 📋 Android, DLNA TVs: subtitles on the TV, and files it can't play converted
- 📋 An external MP3 beside a video in sync too (it is about 0.07 s late), and an external TS played without choosing
  its program
- 💡 Save the part between A and B as a file without converting it (discussion #414): today **Record** does it
  while the part plays
- ✅ More of the app's icon in the theme editor (0.9.20, #442): the corners, a second color and a frame, and on
  Linux (`.deb`, `.rpm`) the icon you make in the launcher and the dock; the cone alone stays the default, as it
  was designed. Next: the Mac's icon in the Finder and the closed Dock
- 🔨 The same features and options in every app: the desktop, the phone, the tablet and the TVs compared option by
  option, the gaps closed one by one (themes and the start page first), and what a device cannot do written down
- 📋 macOS: with *Play video inside main window* off, the video's own window opened behind the main one on
  the test Macs (a clip given at the start): to check with a file opened later, and to bring it to the front
- 📋 Android: VideoLAN's latest work merged (588 commits since the app's last merge)
- 📋 Windows: files chosen in Explorer open in one go, in their order (VideoLAN's Explorer verbs, 3 commits of
  2026-12-21, held back for a round with installer tests)
- 🟡 VideoLAN's new audio channels (11 commits of 2026-12-19) are held back until three faults found in them
  are fixed upstream: the sound stays as in 0.9.12
- 📋 Reading text out of the picture (OCR), a button for the play bar (discussion #387): asked whether it
  means the text of a paused picture or picture subtitles turned into text
- 🟡 The readers of other people's data in Rust, one at a time, each compared with the C++ it replaces: the zip
  of subtitle archives first, in the Windows x86_64 build since 0.9.15; then the decoder of the small
  updates, tried first with the C++ one behind it, and the mDNS answers by which Live TV finds servers;
  all in every Windows, macOS and Linux package this project builds (not the Android and Samsung TV
  apps). No change to what you see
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
