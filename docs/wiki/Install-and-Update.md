# Install and update

VLC Redesign 0.9.23 is released for **Windows**, **Linux** and **macOS**, every file on the
[latest release](https://github.com/KuchiSofts/vlc-redesign/releases/latest). So is the app for **Android** (phones,
tablets and TV). The app for **Samsung TVs** stays at 0.9.22, on the
[0.9.22 release](https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.9.22).

- **Windows 10 (version 1809 or later) or Windows 11, 64-bit**: an **installer** and a **portable zip**. It installs
  next to an official VLC without touching it: its settings, library and history are its own.
- **Windows 11 on ARM64** (Snapdragon PCs): a native ARM64 installer and portable zip. See
  [Windows on ARM64](#windows-on-arm64).
- **Linux, x86_64 or ARM64, with glibc 2.38 or later** (Ubuntu 24.04 and later, Debian 13, Fedora 39 and later): a
  .deb, an .rpm, an AppImage, a Flatpak and a folder to run from. They install next to the distribution's own `vlc`:
  see
  [Linux](#linux).
- **macOS 12 Monterey or later, Apple Silicon or Intel**: a disk image for each. See [macOS](#macos).
- **Android 5.0 or later**, phones, tablets and Android TV: an APK, installed beside VLC. See [Android](#android).
- **Samsung TVs** (Tizen 3.0, 2017 models, or later): *Juxto Media Player*, the design's own player for the TV,
  installed from a computer. See [Samsung TV](#samsung-tv).

This page goes through the Windows installer page by page, the switches of a silent install, the portable copy, the
updates and uninstalling, then Linux, macOS, Android and Samsung TVs.

**On this page:** [The release files](#the-release-files) · [The installer](#the-installer) · [The portable zip](#the-portable-zip) · [Small updates](#small-updates) · [Uninstalling](#uninstalling) · [Linux](#linux) · [macOS](#macos) · [Android](#android) · [Samsung TV](#samsung-tv)

## The release files

The files of version 0.9.23 ([release page](https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.9.23)), an
update release of the desktop apps, with every package, and the Android app. Their sizes are on the release page.
The Samsung TV app is unchanged: its file is the one of 0.9.22.

**Windows** (x64, and ARM64 for Snapdragon PCs):

| File | What it is |
|---|---|
| `vlc-redesign-0.9.23-win64-setup.exe` | **The installer.** Recommended: in `C:\Program Files`, or for you only without administrator rights, a Start menu entry, file types, small updates. Every release has it, update releases too: a copy installed for every user updates with it. |
| `vlc-redesign-0.9.23-win64.zip` | **The portable copy**: unzip anywhere and run `vlc.exe`. |
| `vlc-redesign-0.9.23-winarm64-setup.exe` | **The installer for Windows 11 on ARM64** (see [Windows on ARM64](#windows-on-arm64)). |
| `vlc-redesign-0.9.23-winarm64.zip` | **The portable copy for Windows 11 on ARM64.** |
| `vlc-redesign-0.9.23-delta-from-0.9.22.vrdelta` | The small update, used by the app itself (see [Small updates](#small-updates)): one a release, from the release before it. |
| `vlc-redesign-0.9.23-winarm64-delta-from-0.9.22.vrdelta` | The small update of Windows on ARM64. |
| `vlc-redesign-<version>-files.txt`, `vlc-redesign-<version>-winarm64-files.txt` | From 0.9.20 on: the list of the package's files with their SHA-256. The small update of a copy in `C:\Program Files` is checked against it. |
| `vlc-redesign-0.9.23-source.tar.gz` | The source code of this release. |
| `SHA256SUMS.txt` | The SHA-256 of every file of the release, to check a download. |
| `SHA256SUMS.txt.sig` | The signature of `SHA256SUMS.txt`: from 0.4.0 on, the app installs only an update whose list is signed. |

You never need to download a `.vrdelta` file yourself: the app picks the one for your version.

### Windows on ARM64

On a Windows 11 PC with an ARM64 processor (Snapdragon), take `vlc-redesign-0.9.23-winarm64-setup.exe` (or the
portable `vlc-redesign-0.9.23-winarm64.zip`): a native ARM64 build, not the x64 one run in emulation. It installs and
works like the x64 build. Its first release was 0.4.1; from 0.5.1 on, the app updates it with small updates as on x64. It was tested on GitHub's ARM64 Windows runner (the window
opens, a clip plays to its end, the installer installs, starts, plays and uninstalls), not yet by hand on an ARM64
PC.

**Linux** (x86_64; the ARM64 files are in [Which file](#which-file)):

| File | What it is |
|---|---|
| [`vlc-redesign_0.9.23_amd64.deb`](https://github.com/KuchiSofts/vlc-redesign/releases/download/v0.9.23/vlc-redesign_0.9.23_amd64.deb) | **For Ubuntu 24.04 and later and Debian 13.** Installs in `/opt/vlc-redesign`, the command `vlc-redesign`. |
| [`vlc-redesign-livetv_0.9.23_amd64.deb`](https://github.com/KuchiSofts/vlc-redesign/releases/download/v0.9.23/vlc-redesign-livetv_0.9.23_amd64.deb) | The Live TV add-on for the .deb (optional). |
| [`vlc-redesign-0.9.23-1.x86_64.rpm`](https://github.com/KuchiSofts/vlc-redesign/releases/download/v0.9.23/vlc-redesign-0.9.23-1.x86_64.rpm) | **For Fedora 39 and later.** Installs in `/opt/vlc-redesign`, the command `vlc-redesign`. |
| [`vlc-redesign-livetv-0.9.23-1.x86_64.rpm`](https://github.com/KuchiSofts/vlc-redesign/releases/download/v0.9.23/vlc-redesign-livetv-0.9.23-1.x86_64.rpm) | The Live TV add-on for the .rpm (optional). |
| `vlc-redesign-0.9.23-x86_64.AppImage` | **One file for any distribution with glibc 2.38 or later** (Arch among them), with its `.zsync`. |
| `vlc-redesign-0.9.23-linux-x86_64.tar.xz` | A folder to run from, nothing installed. |
| [`vlc-redesign-0.9.23-x86_64.flatpak`](https://github.com/KuchiSofts/vlc-redesign/releases/download/v0.9.23/vlc-redesign-0.9.23-x86_64.flatpak) | **A Flatpak** (its runtime comes from Flathub): `flatpak install --user ./vlc-redesign-0.9.23-x86_64.flatpak`. |
| `SHA256SUMS.txt` | The SHA-256 of every file of the release, signed by the project, to check a download. |

**macOS** (12 Monterey or later):

| File | What it is |
|---|---|
| `vlc-redesign-0.9.23-macos-arm64.dmg` | **For a Mac with Apple Silicon.** |
| `vlc-redesign-0.9.23-macos-x86_64.dmg` | **For a Mac with an Intel processor.** |
| `vlc-redesign-0.9.23-macos-arm64.app.zip` | The app itself (Apple Silicon), which the app downloads to update in place (from 0.8.1 on). Install from the `.dmg`. |
| `vlc-redesign-0.9.23-macos-x86_64.app.zip` | The same for Intel. |

**Android** (5.0 or later):

| File | What it is |
|---|---|
| [`vlc-redesign-0.9.23-android.apk`](https://github.com/KuchiSofts/vlc-redesign/releases/download/v0.9.23/vlc-redesign-0.9.23-android.apk) (0.9.23) | **For phones, tablets and Android TV** (ARM64, ARMv7, x86 and x86_64 in one file). |

`SHA256SUMS.txt`, signed by the project, lists every file of the release (Windows, Linux, macOS, and Android when it is in it). The small
updates in the app are for Windows; the AppImage on Linux and the app on macOS update themselves from the app with the
release's full file (from 0.5.6); the other Linux packages are updated by installing the new version's file
over the old one, the Live TV package with it when you have it (About says when a release with your package
is out, and **Download** opens its page).

**Samsung TV** (Tizen 3.0 or later):

| File | What it is |
|---|---|
| [`Juxto-Media-Player-TV-0.9.22-source.zip`](https://github.com/KuchiSofts/vlc-redesign/releases/download/v0.9.22/Juxto-Media-Player-TV-0.9.22-source.zip) (0.9.22) | **Juxto Media Player**: the app's source and its install guide (see [Samsung TV](#samsung-tv)). |

> [!WARNING]
> Windows SmartScreen may warn about an unknown publisher the first time, because the releases are
> not code-signed yet: see
> [Troubleshooting and FAQ](Troubleshooting-and-FAQ#windows-protected-your-pc-smartscreen). To check a download, in
> PowerShell: `Get-FileHash .\vlc-redesign-0.9.23-win64-setup.exe`, and compare with `SHA256SUMS.txt`.

## The installer

Drawn like the app: the steps in a sidebar card on the left (**Welcome, Options, Privacy, Install, Done**), Inter,
the ON / OFF toggles of the settings, the orange accent, always dark. A new install takes a few clicks and about a
minute.

| Page | Shown | What it asks |
|---|---|---|
| [Welcome](#welcome) | Always | Nothing: the credit, the notice, the version |
| [Options](#options) | Always | The folder, file types, right-click menu, desktop shortcut |
| [Languages](#languages) | Once per copy (a new install, or a copy with no language yet) | Interface and subtitle language; right to left |
| [Privacy](#privacy) | Once per copy (skipped when the choices were made before) | The update check and online subtitles |
| [Installing](#installing-and-done) | Always | Nothing: the progress and a tip |
| [Done](#installing-and-done) | Always | Default apps; open VLC Redesign now |

![The installer's Welcome page, with the design credit](images/installer-welcome.png)

### Welcome

*Welcome to VLC Redesign. The real VLC 4 engine with the interface designed by Juxtopposed. Setup takes about a
minute.*

- A card **Interface designed by Juxtopposed**: *Every screen comes from the "VLC Redesign (Community)" Figma file,
  licensed under CC BY 4.0. Juxtopposed does not endorse this project.*, with links to **Watch the video**, the
  **YouTube channel** and the **Figma file**.
- The notice: *An unofficial build, not made or endorsed by VideoLAN. VLC and the cone logo are trademarks of
  VideoLAN. It installs next to an official VLC without touching it.*
- Links to **Notice and licenses** (shown in the installer) and **Source code**.
- *Version 0.9.23 · free software under the GNU GPL v2 or later.*

### Options

*Where it goes, and what it opens.*

| Row | What it does | New install |
|---|---|---|
| **Install to** + **Browse** | The folder. Default: `C:\Program Files\VLC Redesign`: Windows asks for an administrator when Setup starts. Refuse, and Setup goes on for you only, in `%LOCALAPPDATA%\Programs\VLC Redesign`. An update shows *Updates the copy in this folder.* | |
| **Install for everyone** | A link under the folder, when Setup installs for you only: Setup starts again with administrator rights (`/ALLUSERS`) to install in `C:\Program Files\VLC Redesign` (*For everyone on this PC.*). | |
| **Open videos with VLC Redesign** | Makes it the player of the video types VLC plays (64 types: MP4, MKV, AVI, WebM, MOV, TS...), wherever you have not chosen another app yourself. | ON |
| **Open music with VLC Redesign** | The same for music (51 types: MP3, FLAC, M4A, Opus, WAV...). | ON |
| **Open playlists with VLC Redesign** | The same for playlists (14 types: M3U, M3U8, PLS, XSPF, CUE...). | ON |
| **Play with VLC Redesign in right-click menus** | Adds *Play with VLC Redesign* and *Add to VLC Redesign queue* to the right-click menu of media files and of folders. | ON |
| **Desktop shortcut** | A shortcut on the desktop. | ON |

VLC Redesign is always offered in *Open with* and in Windows' *Default apps* for the types VLC plays, whatever you
choose. Windows keeps the default apps you chose yourself: Setup never takes a type away from another app you
picked. An update shows the choices of the last install. A folder that is not a full path (such as `C:\...` or
`\\server\...`) is refused with *Choose a folder to install to.*

### Languages

*The language of the app and of your subtitles.* Shown once per copy: on a new install, and on an update of a copy
that has no interface language yet (an install from before 0.3.1). A copy that has a language keeps it.

![The installer's Languages page: interface language and subtitle language](images/installer-languages.png)

| Row | What it does | To begin with |
|---|---|---|
| **Interface language** | The language of the app: *English*, *English (United Kingdom)* and the 72 other complete languages, each by its own name. | Setup's language (or `/UILANG=`) |
| **Subtitle language** | The default language of the subtitles. *Subtitles in this language show by themselves: from the video, a file next to it, or online. Change both any time in Settings.* | The interface language, until you choose another |
| **Right-to-left layout** | Only shown when the interface language is written right to left: **Hebrew, Arabic, Persian, Urdu or Central Kurdish**. *The sidebar on the right and the controls in reverse order, for reading from right to left. Off: the design's layout, from left to right.* | ON (OFF with `/LEFTTORIGHT`) |

All three can be changed later in **Settings → General → Appearance** (interface language, layout direction) and
**Settings → Subtitles** (the subtitle language): see [Languages](Languages) and
[Settings: Subtitles](Settings-Subtitles).

### Privacy

*Two features go online by themselves. Each sends only this:*

| Toggle | What it sends | New install |
|---|---|---|
| **Check for updates once a day** | *A request for the latest release, to GitHub (api.github.com).* | ON |
| **Find subtitles online automatically** | *The film's name and a fingerprint of the file, to subtitle services (OpenSubtitles.org, Wizdom, Gestdown, YIFY); its name to IMDb, Wikidata and Cinemeta.* | ON |

A card says *No telemetry, no ads, no account. Nothing else goes online unless you ask for it. Change both later in
Settings.*, with a link to the **Privacy and code signing policy**. An update skips the page when the choices were
made before (in Setup or in the welcome steps of the app). Both stay in Settings:
[General](Settings-General#startup) for the updates, [Subtitles](Settings-Subtitles) for the subtitles. The answers
are written to `portable\setup-choices.ini`, which VLC Redesign reads into its settings at its next start and then
deletes; the welcome steps then do not ask them again.

### Installing and Done

*Installing. This takes about a minute.*, with a progress bar and a tip: *Make the player yours. Drag buttons into
and out of the control bar with ⋯ → Customize Player, and keep your layouts as profiles.*

If VLC Redesign is open from the folder being installed to, Setup says *VLC Redesign is open. Setup will close it now
and open it again when it's done.* It asks VLC to close, ends it after 15 seconds if it has not, and opens it again
afterwards on what was playing. If it still does not close: *VLC Redesign didn't close. Close it and click Retry.*

Before anything changes, Setup looks for 450 MB of free space. An update keeps the programs and plugins of the version
before next to the new ones until it is done: when it stops in the middle, they are put back, and an update started in
the app opens VLC Redesign again. After a power cut in the middle, run the installer again.

*VLC Redesign is ready. Find it in the Start menu.*

- A card **Make it your default player**: *Windows keeps the apps you chose before. Open Default apps and choose VLC
  Redesign for your media.*, with the button **Open Default apps**.
- **Open VLC Redesign now** (ON): starts it when you click Finish.
- *Enjoy the design by Juxtopposed.* and a **Subscribe on YouTube** link.

At the end Setup also starts VLC Redesign and its helpers once, hidden, so that Windows' first check of a new
program happens then and not when you open your first file.

### The language of Setup

Setup starts in English. When Windows is shown in one of the languages Setup speaks, it first asks, in that
language and in English side by side (*Windows is in German. Install VLC Redesign in German?*); **Yes** starts Setup
again in it, and the app is then installed in that language too. Hebrew and Arabic are laid out right to left.

Setup speaks **29 languages**: English, Arabic, Armenian, Brazilian Portuguese, Bulgarian, Catalan, Czech, Danish,
Dutch, Finnish, French, German, Hebrew, Hungarian, Italian, Japanese, Korean, Norwegian, Polish, Portuguese, Russian,
Slovak, Slovenian, Spanish, Swedish, Tamil, Thai, Turkish and Ukrainian. The app itself speaks more (see
[Languages](Languages)): the *Interface language* list offers all of them, whatever the language of Setup. An update
and the uninstaller run in the language of the install.

### Per user or for everyone

| | For everyone (default) | For you |
|---|---|---|
| Folder | `C:\Program Files\VLC Redesign` | `%LOCALAPPDATA%\Programs\VLC Redesign` |
| Administrator rights | Yes (asked when Setup starts) | No (refuse them, or start Setup with `/CURRENTUSER`) |
| Settings | Each user's own, in `%APPDATA%\VLC Redesign` | In the `portable` folder of the install |
| File types | For every account | For your Windows account |
| Updates | Small updates from 0.9.20 on (**Restart now** asks for the rights once); the installer for a copy of 0.9.19 or older | Small updates |

**Install for everyone** into the folder of a copy that was yours (installed for you, or portable) moves your settings
and library to `%APPDATA%\VLC Redesign`, unless you have settings there already. The same happens when an update finds
settings in the `portable` folder of an install for everyone, where 0.9.18 kept them if you had chosen a folder outside
`C:\Program Files`. Another Windows account that used that copy gets them at its own first start.
Setup shows the language and the privacy choices of those settings, and changes only what you change.

The old settings are never deleted, not by an update and not by the uninstaller: they stay in the folder of the program
as `portable-shared` (then `portable-shared-2`, and so on). In a folder that only an administrator can change they are
kept but not copied when any user of the PC could have written to them (0.3.1 and before), or when your account is not
an administrator's; Setup then keeps the language
and the privacy choices that were off. Delete the folder yourself once every account
has its settings.

An update keeps the mode of the install, its folder and your settings. **Update now** updates the copy it was clicked
in (from 0.9.19 on):

- An installed copy whose folder you moved is updated where it is now, and Windows' list of apps, the Start menu and
  the file types then lead to it.
- A copy made of an installed one that is still there is updated in its own folder, and nothing else changes: the
  list of apps, the Start menu and the file types stay those of the installed one. To remove such a copy, delete its
  folder. Don't run the `unins000.exe` in it: that one removes the installed copy.

### Silent install

The standard switches of Inno Setup work (`/SILENT`, `/VERYSILENT`, `/SUPPRESSMSGBOXES`, `/DIR="..."`, `/ALLUSERS`,
`/CURRENTUSER`, `/LOG="..."`). Without `/ALLUSERS` a silent install is for you only. A silent install asks nothing: a new copy starts in English, with both privacy features on; a copy
that already has settings keeps them. These switches change that:

| Switch | What it does |
|---|---|
| `/UILANG=he` | The interface language of the app: a code of its languages (`he`, `de`, `pt_BR`, `en_GB`, `zh_CN`...). A copy that has a language already keeps it. |
| `/SUBLANG=en` | The default language of the subtitles (the same codes). |
| `/LANG=hebrew` | Setup in that language, and the app too (a copy that has a language keeps it). The names: `english`, `hebrew`, `arabic`, `german`, `french`, `brazilianportuguese`, `portuguese`... |
| `/RIGHTTOLEFT` | The app laid out right to left. |
| `/LEFTTORIGHT` | The app laid out left to right. Without either, the app follows its language. |
| `/NOUPDATECHECK` | No daily update check. |
| `/NOONLINESUBS` | No automatic online subtitles. |

Examples:

```
vlc-redesign-0.9.23-win64-setup.exe /VERYSILENT /UILANG=he /SUBLANG=en
vlc-redesign-0.9.23-win64-setup.exe /VERYSILENT /ALLUSERS /NOUPDATECHECK /NOONLINESUBS
```

On a Setup that shows its pages, `/UILANG=` and `/SUBLANG=` preselect the lists, `/LEFTTORIGHT` starts the
right-to-left toggle off, and `/NOUPDATECHECK` and `/NOONLINESUBS` start their toggles off.

## The portable zip

1. Unzip it anywhere (a USB drive works).
2. Run `vlc.exe`.

Nothing is installed: the settings, library and history go in the `portable` folder next to `vlc.exe`. It starts in
English, left to right, and its welcome steps ask for a media folder, the theme and accent, the subtitle languages
and the two online features, and show the basic keys. File types are not registered; use *Open with* in Explorer, or
the installer, for that. To remove it, delete its folder.

### Settings carried over

A new copy (installed or portable) whose `portable` folder is still empty starts with the settings of the copy you
used last: settings, theme and accent, library, playlists, history and downloaded subtitles. The copy it came from
stays as it was. If that copy is still open then, everything comes over but the library: the new copy starts its
own (add your media folders to it). Each copy notes its profile under `HKCU\Software\VLC Redesign\Profiles` when it starts, and only
those count: a copy you never started on this account (one from another PC, a folder you moved or renamed since, a
stick under another drive letter, or version 0.2 and older) gives nothing by itself. To use its settings, copy what is
in its `portable` folder into that of the new copy before the first start (installed for everyone: into
`%APPDATA%\VLC Redesign`), and only when you trust where it came from: settings can name scripts that VLC runs.

> [!TIP]
> An empty file named `standalone` in a copy's `portable` folder keeps that copy to itself: it
> neither takes the settings of another copy nor gives its own.

## Small updates

VLC Redesign looks for a new release at most once a day, a few seconds after it starts (**Check for updates
automatically**, [Settings: General](Settings-General#startup), on by default), and whenever you click **Check for
updates** in **⋯ → About VLC**. When one is out, a card offers it. From 0.9.20 on it also looks again every hour
while it stays open, and a small update that this check finds is downloaded by itself: the card starts at
*Downloading*. A check by hand, an update that needs the installer, or a copy in `C:\Program Files` on an account
that is not an administrator, starts at *is available*:

| Card | Buttons |
|---|---|
| *VLC Redesign 0.9.23 is available* · *You have 0.9.22.* | **What's new**, **Skip**, **Update now** with the size of the download (or **Download**) |
| *Downloading VLC Redesign 0.9.23… 40%* · *Only what changed: keep watching, it's checked in the background.* | **×** (cancels) |
| *Preparing VLC Redesign 0.9.23…* | |
| *VLC Redesign 0.9.23 is ready* · *It takes a few seconds: restart now, or it's done when you close VLC Redesign.* (a copy installed for everyone: *VLC Redesign will close, update and open again where you were.*) | **Restart now**, **Later** (a copy installed for everyone: also **Skip**) |
| *Couldn't update* and why | **Retry**, **Release page** |

**Skip** hides that version from the daily check; a newer one, or **Check for updates** by hand, shows it again.

### What happens

- **A small update** (a copy installed for you, a portable copy and, from 0.9.20 on, a copy in
  `C:\Program Files`): only
  what changed, as binary patches. A release
  carries one small update, from the release before it; from 0.7.0 on, a copy that is several versions behind
  takes the ones between, one after the other, by itself, and restarts once (0.7.0 → 0.7.1 → 0.7.2). Each
  `.vrdelta` file is downloaded in the background and checked against the signed `SHA256SUMS.txt` of its own
  release, and every new file is checked against its own SHA-256. **Restart now** puts it in place in about two
  seconds and opens VLC Redesign again on what was playing, where it was; **Later** puts it in place when you close
  VLC Redesign. Your `portable` folder is never touched. From the update after 0.9.20 on, VLC Redesign also comes
  back on the page you were on, with the queue, paused or playing, at the same speed.
- **A copy installed for everyone** in `C:\Program Files` (from 0.9.20 on): the small update is prepared in your
  own folder (`%LOCALAPPDATA%\VLC Redesign\update`), and
  **Restart now** asks Windows for administrator rights for the update helper, once. The helper trusts nothing in
  that folder: it checks the signature of `SHA256SUMS.txt` with the key it carries, takes a file in only when the
  release's list of files names it with that SHA-256, checks every other file of the program against the same
  list, and refuses a version that is not newer. Answer **No** and VLC Redesign stays open with the update ready.
  When you only close VLC Redesign, nothing is asked and nothing changes: the card is there at the next start.
  **Skip** on that card gives the version up and removes what was prepared. Before an update that has waited a
  week is offered again, the releases are looked at, once a day at most: another version takes its place. On an account that is not an
  administrator nothing is downloaded by itself: the card offers **Update now** first, because **Restart now**
  then needs an administrator's password. A copy installed for everyone in another folder that your account can't
  write, and VLC Redesign started as administrator, take the installer.
- **A portable copy with no way of small updates** (from 0.9.20 on; more than fourteen releases behind, or one of
  its files was changed): **Update now** downloads the release's zip, checks it against the signed
  `SHA256SUMS.txt`, and takes out of it only the files your copy doesn't hold yet, each checked against the
  release's signed list of files. What the old version had and the new one has not is removed, as the list of the
  old version's own release says; nothing else in the folder is touched. Then **Restart now**, as for a small
  update. It is never downloaded by itself: the zip weighs over a hundred MB.
- **If anything goes wrong** (a file held by another program, for example), every file goes back as it was, and the
  next start offers the installer for that version instead (**Download** in a portable copy). If a file of VLC Redesign was changed since it was installed, the card says the
  small update can't be used: **Retry**, then **Update now**, takes the installer, or in a portable copy the zip.
- **The installer** is used when no small update fits: a copy installed for everyone that is 0.9.19 or older, or
  outside `C:\Program Files` in a folder your account can't write; VLC Redesign started as administrator; a
  version with no way of
  small updates to the newest (more than fourteen releases behind; a copy of 0.6.8 or older, whose updater takes
  one small update only, when the newest release is 0.7.0 or later), or a way that weighs more than the installer.
  The card then says *VLC Redesign will close, update and open again where
  you were.* The installer is downloaded, checked against its checksum, and run without questions; it reopens VLC
  Redesign where you were. The installer of 0.9.20 or later shows no wizard then: a small window with its progress.
- **Download** (a portable copy of 0.9.19 or older with no small update to take, or one whose zip couldn't be
  used): opens the release page.

Only HTTPS files from GitHub are used, downloads follow the system's proxy settings (on macOS and Linux the proxy of
VLC's settings first), and each step gives up after 30 seconds without data. Running a newer installer by hand works too: it closes a running VLC Redesign politely and
opens it again afterwards.

| Your copy | How it updates |
|---|---|
| Installed for you | Small update; the installer when too far behind |
| Installed for everyone | In `C:\Program Files`: small update from 0.9.20 on (Windows asks for administrator rights at **Restart now**). The installer from 0.9.19 or older, in another folder your account can't write, or when too far behind |
| Portable | Small update; otherwise the release's zip, taken apart in the app (from 0.9.20 on; before that, download the new zip from the release page) |

## Uninstalling

**Windows Settings → Apps → Installed apps → VLC Redesign → Uninstall** (or *Add or remove programs* on Windows 10).

- If VLC Redesign is open, the uninstaller closes it first.
- It removes the program **with its settings, library and history** (the `portable` folder), without asking, and
  the files that small updates added.
- It gives every file type back to the app it had before, and removes the right-click menu entries and the
  *Default apps* entry.
- The copy is taken out of the list a new copy reads its settings from (`HKCU\Software\VLC Redesign\Profiles`).

To keep your settings, copy the `portable` folder somewhere else before uninstalling. A portable copy: delete its
folder.

An update never removes your settings, and a new version in another folder starts with them (see
[Settings carried over](#settings-carried-over)).

## Linux

VLC Redesign for Linux needs **glibc 2.38 or later** (Ubuntu 24.04 and later, Debian 13, Fedora 39 and later), on
x86_64 or ARM64. Older systems (Ubuntu 22.04, Debian 12) are refused: apt does not install the .deb, and the AppImage
and the folder say which glibc they need instead of starting. The Flatpak does not use the system's glibc: it
brings the KDE 6.8 runtime from Flathub. On those older systems it is untested.

The .deb and the .rpm install VLC Redesign **next to the distribution's own `vlc`** and replace nothing of it: the
program goes in `/opt/vlc-redesign`, the command is `vlc-redesign`, and the menu entry is *VLC Redesign*.

Its settings and library are its own too, in `~/.config/vlc-redesign` and `~/.local/share/vlc-redesign` (up to 0.9.18
they were in the distribution VLC's folders, `vlc` in the same places). The first start copies what is in those older
folders, once, and leaves them as they are. If VLC Redesign is still open from before the update just then, or another
VLC has the media library open, the older folders are used as they are, and copied at the first start without one.
(The distribution's VLC 3 has no such library: it can stay open.) The Flatpak has folders of its own and keeps them.

### Which file

| Your system | x86_64 (most PCs) | ARM64 |
|---|---|---|
| Ubuntu 24.04 or later, Debian 13 | `vlc-redesign_0.9.23_amd64.deb` (+ `vlc-redesign-livetv_0.9.23_amd64.deb`) | `vlc-redesign_0.9.23_arm64.deb` (+ `vlc-redesign-livetv_0.9.23_arm64.deb`) |
| Fedora 39 or later | `vlc-redesign-0.9.23-1.x86_64.rpm` (+ `vlc-redesign-livetv-0.9.23-1.x86_64.rpm`) | `vlc-redesign-0.9.23-1.aarch64.rpm` (+ `vlc-redesign-livetv-0.9.23-1.aarch64.rpm`) |
| Any other distribution with glibc 2.38 or later (Arch…) | `vlc-redesign-0.9.23-x86_64.AppImage` | `vlc-redesign-0.9.23-aarch64.AppImage` |
| A folder to run from, nothing installed | `vlc-redesign-0.9.23-linux-x86_64.tar.xz` | `vlc-redesign-0.9.23-linux-aarch64.tar.xz` |
| Any distribution with Flatpak | `vlc-redesign-0.9.23-x86_64.flatpak` | `vlc-redesign-0.9.23-aarch64.flatpak` |
| Checksums | `SHA256SUMS.txt` | `SHA256SUMS.txt` |

The ARM64 files are about the same size as the x86_64 ones. To check a download, in the folder of the files:
`sha256sum --check --ignore-missing SHA256SUMS.txt` (one list for every file of the release).

### Installing

In a terminal, in the folder of the downloads (ARM64: the same with the ARM64 file names):

- **Ubuntu, Debian:**
  `sudo apt install ./vlc-redesign_0.9.23_amd64.deb ./vlc-redesign-livetv_0.9.23_amd64.deb`
- **Fedora:**
  `sudo dnf install ./vlc-redesign-0.9.23-1.x86_64.rpm ./vlc-redesign-livetv-0.9.23-1.x86_64.rpm`
- **The AppImage:** `chmod +x vlc-redesign-0.9.23-x86_64.AppImage`, then run it
  (`./vlc-redesign-0.9.23-x86_64.AppImage`).
- **The folder:** `tar -xf vlc-redesign-0.9.23-linux-x86_64.tar.xz`, then run `vlc-redesign/vlc`.
- **The Flatpak:** its runtime comes from Flathub, so add Flathub first (the command does nothing if you have it):
  `flatpak remote-add --user --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo`,
  then `flatpak install --user ./vlc-redesign-0.9.23-x86_64.flatpak`. Start **VLC Redesign** from the menu, or
  `flatpak run org.kuchisofts.VLCRedesign`.

After a .deb or .rpm, start **VLC Redesign** from the menu, or `vlc-redesign` in a terminal.

**Hardware decoding with the AppImage and the folder** uses the system's VA-API (Intel, AMD): install
`libva2 libva-drm2 libva-x11-2 libva-wayland2` (Ubuntu, Debian), `libva` (Fedora, Arch) and the driver of your
graphics card. Without them VLC still plays every video, decoded on the CPU (on a Wayland desktop without
`libva-wayland2`, the VA-API decoder for Wayland is the one left out). The .deb and the .rpm recommend these packages,
so apt and dnf install them by default. The AppImage and the folder use the libraries every desktop has (graphics,
X11, D-Bus, ALSA, fonts) from the system; if one is missing (a server, a minimal install), VLC says which to
install instead of starting.

**Live TV is an add-on you can leave out**, as in the Windows installer. With the .deb and .rpm it is the package
`vlc-redesign-livetv`: leave its file out of the command above, or remove it later
(`sudo apt remove vlc-redesign-livetv`, `sudo dnf remove vlc-redesign-livetv`); VLC then has no TV page, button or
setting. The AppImage and the folder carry it, and so does the Flatpak: turn it off in *Settings › General › Live TV
(IPTV) add-on*.

### Updating

The AppImage updates itself from the app: **Update now** downloads the new AppImage, checks it against the release's
`SHA256SUMS.txt` and puts it in its place. The .deb, .rpm, Flatpak and folder update by installing the new
version's files: apt and dnf replace the older version, and the new Flatpak is installed with `--reinstall`
(`flatpak install --user --reinstall ./vlc-redesign-0.9.23-x86_64.flatpak`).

### Uninstalling

- **Ubuntu, Debian:** `sudo apt remove vlc-redesign vlc-redesign-livetv`
- **Fedora:** `sudo dnf remove vlc-redesign vlc-redesign-livetv`
- **The Flatpak:** `flatpak uninstall --user org.kuchisofts.VLCRedesign` (with `--delete-data`, its settings too);
  `flatpak uninstall --user --unused` then removes the runtime, if no other app uses it.
- **The AppImage or the folder:** delete it.

The distribution's own `vlc` is not touched. Your settings and library stay for a later install; to remove them too,
delete `~/.config/vlc-redesign`, `~/.local/share/vlc-redesign` and `~/.cache/vlc-redesign` (in the Flatpak they are
under `~/.var/app/org.kuchisofts.VLCRedesign`).

Up to 0.9.18 the settings and sign-ins were in `~/.config/vlc` and `~/.local/share/vlc`, and they are still there after
the update. The distribution's VLC uses these two folders too, so don't delete them whole if you use it. VLC Redesign's
own in them are `~/.config/vlc/vlc-qt-interface.conf` (the interface's settings, with the accounts of the subtitle
services) and `~/.local/share/vlc/iptv/` (Live TV's sources and their sign-ins): delete these two to remove the sign-ins.

## macOS

VLC Redesign for macOS needs **macOS 12 Monterey or later**. Take the disk image of your Mac (*Apple menu › About
This Mac* shows its chip or processor):

| Your Mac | File |
|---|---|
| Apple Silicon | `vlc-redesign-0.9.23-macos-arm64.dmg` |
| Intel | `vlc-redesign-0.9.23-macos-x86_64.dmg` |

### Installing

1. Open the disk image and drag **VLC Redesign** to **Applications**.
2. Open VLC Redesign from Applications.

**The first time, macOS refuses to open it.** The app is signed ad hoc, not by Apple (the project has no Apple
developer account yet), so macOS says Apple cannot check it for malicious software. Open it once this way:

- **macOS 15 Sequoia and later:** after the refusal, open **System Settings › Privacy & Security**, click **Open
  Anyway**, and confirm with your password.
- **macOS 12 to 14:** Control-click (or right-click) the app in Applications, choose **Open**, then **Open** again.

After that it opens like any other app. Because the signature is ad hoc, the Mac may ask again for access to folders
and the microphone after an update.

VLC Redesign has its own bundle id (`org.kuchisofts.vlcredesign`): its settings, library and caches stay apart from
an official VLC's, and both can be installed side by side. The Live TV add-on comes in the app; *Settings › General ›
Live TV (IPTV) add-on* turns it off.

### Updating

From 0.5.5, VLC Redesign updates itself on macOS: when a new version is out, the app offers it (**Update now**, with
its size). It downloads the release's disk image for your Mac (Apple Silicon or Intel), checks it against the
release's signed `SHA256SUMS.txt`, copies the new app next to the old one and checks its code signature, then swaps
them once VLC Redesign closes and opens again on what was playing, where it was. Your settings and library stay.

The update in the app needs an app you can replace: VLC Redesign in **Applications** (or another folder you can
write to), not run from its disk image. Otherwise *Update now* opens the release page: download the disk image and
drag VLC Redesign to Applications, replacing the old one. Versions before 0.5.5 have no update in the app: install
0.5.5 that way once.

### Uninstalling

Drag **VLC Redesign** from Applications to the Trash. Its settings, library and caches stay under the name
`org.kuchisofts.vlcredesign` in `~/Library/Preferences`, `~/Library/Application Support` and `~/Library/Caches`;
delete those too to remove everything.

---

[Languages](Languages) · [Platforms](Platforms) · [Troubleshooting and FAQ](Troubleshooting-and-FAQ) · [Settings: General](Settings-General) · [Home](Home)

## Android

VLC Media Player Redesign for Android is a separate app: VLC for Android with the design
([source](https://github.com/KuchiSofts/vlc-redesign-android)). It is not on Google Play.

1. On the phone, download `vlc-redesign-0.9.23-android.apk` from the
   [0.9.23 release](https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.9.23).
2. Open it. Android asks once to allow installing apps from your browser (or file manager): allow it, then *Install*.
3. The app is *VLC Media Player Redesign* (package `org.kuchisofts.vlcredesign`). It installs **beside** VLC from
   Google Play, which stays as it is, with its own settings and library.

To update, install the newer APK over it: your settings and library stay. Every release is signed with the same key,
so Android accepts it as an update. Uninstall it like any app.

**Android TV and Google TV.** The same APK has the TV layout, driven by the remote. A TV has no browser to download
it: install a file manager or the *Downloader* app from the TV's store, open the APK's link there (the 0.9.23
release's `vlc-redesign-0.9.23-android.apk`) and install it, allowing installs from that app once. From a computer
with the TV in developer mode, `adb install vlc-redesign-0.9.23-android.apk` does the same. The app shows on the
TV's home screen.

## Samsung TV

**Juxto Media Player** is a player of its own for Samsung TVs (Tizen 3.0, the 2017 models, and later), **inspired by
VLC** and in the design, not VLC itself: the
library, the player, Live TV, 17 languages, driven by the remote. The TV's own player plays the video, so it has
none of VLC's code (it has features like VLC's), and it is called by its own name, **Juxto Media Player** (its mark is the
designer's pixel cat).

Samsung TVs install apps from Samsung's store, or from a computer when the TV is in developer mode. The app is
not in the store, so it is installed from a computer, once (about 20 minutes):

1. Download `Juxto-Media-Player-TV-0.9.22-source.zip` from the
   [0.9.22 release](https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.9.22) and unzip it.
2. Install [Tizen Studio](https://developer.tizen.org/development/tizen-studio/download) and, in its Package
   Manager (*Extension SDK*), **Samsung Certificate Extension** and **TV Extensions**.
3. On the TV open *Apps*, press **1 2 3 4 5** on the remote, turn *Developer mode* on with the computer's IP
   address, and turn the TV off and on.
4. In Tizen Studio's *Device Manager*, add the TV by its IP address and connect it.
5. In *Certificate Manager*, add a **Samsung** profile for **TV** (a free Samsung account; the connected TV is
   added to it).
6. From the unzipped folder: `tizen build-web -- app`, then
   `tizen package -t wgt -s <your profile> -- app/.buildResult`, then
   `tizen install -n <the .wgt file> -s <TV address>:26101`.

The app then shows in the TV's *Apps*. The guide in the zip (`README.md`) has the same steps in more detail. The
app tells when a new version is out (Settings > General); to update, repeat step 6 with the new source.

---

**See also:** [Platforms](Platforms) · [Troubleshooting and FAQ](Troubleshooting-and-FAQ) · [Settings: General](Settings-General) · [Building from source](Building-from-Source)
