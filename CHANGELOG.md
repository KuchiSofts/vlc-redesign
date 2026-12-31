# Changelog

Changes of **VLC Redesign**, an unofficial VLC 4 build with the interface designed by
[Juxtopposed](https://www.youtube.com/@juxtopposed) ([video](https://www.youtube.com/watch?v=ERFeOgqk324)).
For changes to VLC itself, see [NEWS](NEWS).

The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Each section groups changes by
what you see first, with the technical details after. Based on VLC `4.0.0-dev`, merged up to `ec32a7a4f2` (2026-12-31; its audio channel series of 2026-12-19 is held back, see 0.9.13, and its Explorer verb series of 2026-12-21, up to `2559a4607f`, see 0.9.20).

**Contents:** [Unreleased](#unreleased) · [0.9.23](#0923--2026-12-31) · [0.9.22](#0922--2026-12-30) · [0.9.21](#0921--2026-12-30) · [0.9.20](#0920--2026-12-29) · [0.9.19](#0919--2026-12-25) · [0.9.18](#0918--2026-12-24) · [0.9.17](#0917--2026-12-23) · [0.9.16](#0916--2026-12-23) · [0.9.15](#0915--2026-12-21) · [0.9.14](#0914--2026-12-20) · [0.9.13](#0913--2026-12-19) · [0.9.12](#0912--2026-12-19) · [0.9.11](#0911--2026-12-18) · [0.9.10](#0910--2026-12-18) · [0.9.9](#099--2026-12-17) · [0.9.8](#098--2026-12-14) · [0.9.7](#097--2026-12-11) · [0.9.6](#096--2026-12-10) · [0.9.5](#095--2026-12-07) · [0.9.4](#094--2026-12-02) · [0.9.3](#093--2026-11-30) · [0.9.2](#092--2026-11-30) · [0.9.1](#091--2026-11-29) · [0.9.0](#090--2026-11-28) · [0.8.9](#089--2026-11-27) · [0.8.8](#088--2026-11-26) · [0.8.7](#087--2026-11-26) · [0.8.6](#086--2026-11-26) · [0.8.5](#085--2026-11-26) · [0.8.4](#084--2026-11-26) · [0.8.3](#083--2026-11-25) · [0.8.2](#082--2026-11-23) · [0.8.1](#081--2026-11-23) · [0.8.0](#080--2026-11-23) · [0.7.8](#078--2026-11-22) · [0.7.7](#077--2026-11-22) · [0.7.6](#076--2026-11-22) · [0.7.5](#075--2026-11-18) · [0.7.4](#074--2026-11-17) · [0.7.3](#073--2026-11-17) · [0.7.2](#072--2026-11-16) · [0.7.1](#071--2026-11-16) · [0.7.0](#070--2026-11-16) · [0.6.9](#069--2026-11-15) · [0.6.8](#068--2026-11-15) · [0.6.7](#067--2026-11-15) · [0.6.6](#066--2026-11-14) · [0.6.5](#065--2026-11-14) · [0.6.4](#064--2026-11-14) · [0.6.3](#063--2026-11-13) · [0.6.2](#062--2026-11-12) · [0.6.1](#061--2026-11-12) · [0.6.0](#060--2026-11-11) · [0.5.8](#058--2026-11-08) · [0.5.7](#057--2026-11-08) · [0.5.6](#056--2026-11-07) · [0.5.5](#055--2026-11-07) · [0.5.4](#054--2026-11-06) · [0.5.3](#053--2026-11-06) · [0.5.2](#052--2026-11-02) · [0.5.1](#051--2026-11-01) · [0.5.0](#050--2026-10-31) · [0.4.1](#041--2026-10-30) · [0.4.0](#040--2026-10-30) · [0.3.1](#031--2026-10-25) · [0.3.0](#030--2026-10-25) · [0.2.6](#026--2026-10-22) · [0.2.5](#025--2026-10-22) · [0.2.4](#024--2026-10-22) · [0.2.3](#023--2026-10-20) · [0.2.2](#022--2026-10-20) · [0.2.1](#021--2026-10-20) · [0.2.0](#020--2026-10-20) · [0.1.0](#010--2026-10-20) · [M3](#m3--dialogs-settings-and-playback-tools--2026-10-13) ·
[M2](#m2--library-playlists-and-subtitles--2026-10-13) · [M1](#m1--first-native-shell-and-player--2026-10-12) ·
[M0](#m0--baseline-and-build--2026-10-12) · [Differences from upstream VLC](#differences-from-upstream-vlc)

---

## [Unreleased]

### Fixed

- **Windows:** wide-gamut video (BT.2020, as most HDR films are) on a standard display, and standard video on an
  HDR display, get the right green and blue. The conversion between the two gamuts mixed in the red it had just made.
- A Lua playlist script that gives an item a number key in its `meta` table no longer closes the player: the key is
  skipped, with a line in the log. The custom `meta` of an item marked `trusted` now has the playlist's priority:
  the file's own tags of the same name no longer replace it.
- The search line of the Renderer menu ("Scanning...") can be read in the light theme: it is a row of the menu on
  every system now, in the color of its labels. It was light grey on the menu's grey, with a moving bar under it.
- Playlists: rows that are apart, dragged onto the upper one of them, keep their order. The lower row was
  saved before the upper one.
- An address with a sign-in in it (`ftp://name:password@...`) is shown without its password in the pages
  of the network: in the cards, in the tables and in the second line of a narrow table.
- Theme editor, "Pick an element": on Linux, and on a Mac with the interface's own title bar, it takes the
  control under the pointer. In a window that is not maximized it took the window's border, wherever
  the pointer was.
- Settings, Subtitles: the heading "Languages to search" can be read in the light theme. It was light grey
  on the light page.
- Live TV: a channel without a logo whose name begins with an emoji shows it. It showed half of the
  character, a box.
- **Linux (X11):** no black frame around the window on a desktop that nothing composes, as Xfce with its
  compositor turned off. The window asked for the margin of its shadow there too.
- No black square behind the time over the seek bar, or behind the number over a slider: on such a Linux
  desktop, and on Windows when the interface is drawn without the graphics card (Qt's software renderer).
  The bubble is drawn inside the window there.
- Theme "System" on a Mac, and on a Linux desktop that is not a GTK one, follows a change between light and
  dark while VLC is open. It kept the colors of its start until the next one.
- Touch screens: after a long press on a card had opened its menu, every short tap on that card opened
  the menu again. A long press asks for it once.
- Videos, grouped by folder: a folder that left the library leaves the page at once. Its row stayed until
  the page was loaded again.
- Keyboard: Up and Down on an album heading of an artist's songs go to the song above and below it.
- Screen readers: pressing an artist in the list of artists chooses it. The press did nothing.
- An artist's songs with album headings: a click on a column sorts by that column. It put back the sort from
  before the headings.
- Subtitles: a search asked for in the first moment of a video no longer loses the subtitle remembered for it,
  or the one in its "Subs" folder.
- Hebrew subtitles with vowel points: a text whose only joined letters are the last ones of their table (pe with
  its dagesh, vav with its holam) has them taken apart into the letter and its point like every other.
- Videos: no crash when a group of one video goes while the page loads (during a scan of the library).
- Albums, Artists and Genres: one that left the library leaves the list at once, like a video does.
- "Add Subtitles" and "Add Audio Tracks": a file unchecked by hand stays unchecked when another file is
  added. It was checked again, and saved with the rest.

### Technical

- Version 0.9.24 started.
- VideoLAN's master merged up to `ec32a7a4f2` (6 commits, read before the merge): a file read through
  libavformat waits for the first packet of each sound and picture track before its clock starts, a RealMedia
  file with several bitrates plays the track that has packets, the AV1 reader in the MediaCodec build, and
  VideoLAN's fix of a stop announced twice, which takes the place of ours of 0.9.20.

## [0.9.23] · 2026-12-31

An update release of the desktop apps, with Android 0.9.23: Live TV channels and other network addresses cast from
a phone or tablet to DLNA TVs. The Samsung TV app stays at 0.9.22.

### Added

- **Android: Live TV channels, links and files of the network cast to DLNA TVs** (#364): the phone reads the stream
  and gives it to the TV, so your provider's address stays on the phone. Before, only files on the device could be cast.

### Fixed

- **Android:** a video opened after the TV was chosen starts there at once, from where you left it. It waited for
  Play, and began again from the start.
- **Android:** a list of channels (.m3u) opened by its address while casting plays its items on the TV.
- **Android:** a film of the network cast to a Samsung TV is shown to its end; the TV dropped its last seconds.

### Technical

- Our own helper scripts: eight small faults (the icon comparison looked in the wrong folder, a test server's answer
  to a range outside the file, a check that named the line before the right one, and others).
- Lists: a move past the end of a shortened list asks for the list again.
- VideoLAN's master merged up to `f39ad75cbc` (1 commit, a test's time limit).

## [0.9.22] · 2026-12-30

A full release: every package of the desktop apps, Android 0.9.22 and the Samsung TV app 0.9.22. More ways to sort
your videos, songs and folders, in every app.

### Added

- **More ways to sort, in every app:** by name, by the date of the last change and by size, each both ways. The
  desktop's folders and the Samsung TV app also sort by the date a file was made, where the drive tells it.
  Videos and songs of the library sort by the date they were added too.

### Fixed

- A film with a subtitle file beside it is listed once when the library is sorted by size or by date.
- The albums of a genre by the date they were added no longer stop the list with an error.
- An album sorted by track number keeps its discs apart.
- An artist's albums by release year come in the order you chose; they came the other way round. The
  desktop's grid and list keep the same direction when you switch between them.
- A video that changes its size while it plays is no longer cropped by the size it started with (VideoLAN).
- **Android:** access to your files given after the welcome starts the first scan by itself. It was not scanned
  before.
- **Android TV:** the library loads right after the welcome of a new installation. The pages stayed on "Loading" until
  the app was opened again.

### Technical

- Media library: size and date orders read the main file only, a group counts the files that are present, and a
  genre's tracks take every order (`contrib/src/medialibrary`, a patch with its tests).
- VideoLAN's master merged up to `c7262f316f` (4 commits, read before the merge): the crop above with its test, and two
  fixes of its own macOS interface, which is not in these packages.

## [0.9.21] · 2026-12-30

An update release of the desktop apps (Android and the Samsung TV app stay at 0.9.20). Sound and picture start together
in MP4 files (discussion #413) and with an external sound file, and more checks make the player safer against broken
files and network answers: updating is recommended.

### Security

- **Safer against broken files and network answers:** more checks in the network login, the built-in web server, the
  WAV, raw video, NuppelVideo, Speex, raw audio and G.711 readers, the picture sizes, the subtitle search (VLSub) and
  the installer.
- A rejected web login no longer writes a value made from the password to the log.

### Fixed

- **MP4: sound and picture are together from the start of the file** (discussion #413): files whose tracks begin at
  different points of their edit list played apart until the first jump, by up to 58 ms as measured. Now 0 to 3 ms,
  from the start and after every jump. What a cut file keeps from before its cut is no longer shown at the start.
- **An external sound file plays in sync** with its video, from the start and after every jump (MP4 and MKV with M4A,
  WAV or FLAC, measured: 0 to 3 ms). It played up to 0.3 s apart, by another amount at each start, or stayed silent.
- **Web servers that ask for a Digest login** play again: the player connected again and again and never logged in.
- **Automatic reconnection** to a web stream that ends at once is tried once a second, and no longer thousands of times.
- **Subtitle search (VLSub):** the update of the language list no longer stops at a language it has no name for, and
  a language found on the disk is not listed twice.
- **Jamendo and iCast:** a list that did not load, a shorter one or a station without a logo no longer hides the
  songs and stations after it.
- **Music › Albums has its number of items, Sort, grid or list switch and search again** (seen on Linux; macOS is
  built with the same Qt). The full pages of Favorites, New Music and Listen Again get them too, with
  Home's cards and margins (their covers touched the line under the header).
- **Newest First and Oldest First in Sort** on the full pages of Home (Continue Watching, Favorites, New Videos,
  Recent, Listen Again, New Music): their own order was shown as "Title Z-A" and could not be chosen again.
- A genre's cover no longer closes the app when the library can't list the genre's albums.
- **macOS:** when there is no memory for a video filter's new pictures, the ones in use stay, and its OpenGL context
  is given back at the end.

**From VideoLAN**

- macOS: closed captions inside H.264 and HEVC video show, and a blinking caption is drawn again.
- `--video-x` and `--video-y` place the separate video window again on Windows and macOS.

### Technical

- MP4: every track's times carry one offset, the longest stretch any track is read from before one of its edits, and
  `DEMUX_GET_NORMAL_TIME` reports it. A track that starts with an empty edit is read from the edit after it, not from
  its first sample. Fragmented files are read as before.
- An external sound file: its blocks and its clock are moved to the main file's time from the first one, and what it
  hides after a jump is its own lead-in only. A test of the output covers the clock.
- The build tools' automake 1.19 builds from its package again (macOS builds).
- VLSub keeps the query of a web address in its requests and redirects.
- VideoLAN's master merged up to `0299ae9af2` (10 commits, read before the merge): the lines above, the lengths of
  MPEG-4 stream descriptors, and automake 1.19 in its tools.
- The Linux packages are built without asserts, as the Windows and macOS ones are.

## [0.9.20] · 2026-12-29

### Added

- **Android: cast to DLNA TVs** (#364): the phone and the tablet list the DLNA / UPnP TVs of the network beside the
  Chromecasts. The TV plays the device's own file; pause, seek, the queue and the volume keys work from the phone. A
  link or a channel stays on the phone, and subtitles are not shown on the TV yet.
- **Picture in Picture floats above your other apps** (#410, discussion #280, asked for by @Levi-Stark-17 and
  @charlieboi0): **Ctrl+Shift+P** (**⌘⇧P** on a Mac), or the **Picture in Picture** button of Customize Player,
  makes the player a small window with no controls that stays on top while you do something else. The same key
  brings the window back as it was. The key can be changed in Settings › Shortcuts.
- **The start page can be a folder or a playlist you pinned** (#415, asked for by @georgp85): Settings › General ›
  Start page lists what is pinned to the sidebar after its pages. Unpinned later, the start page is Home again.
- **More of the app's icon is yours** (#442, from an idea of @xmha97): the Logo part of the theme editor gains
  **Radius** for the corners of the rounded shape, **Gradient** for a second color the background runs to, with
  **Rotate** for its direction, and a frame around the icon (**Outline thickness** and **Outline color**). Four
  more designs to start from. The sizes the editor shows are drawn by the code that draws the real icon. The
  designer's icon stays the default, and a theme made in 0.9.19 looks as it did.
- **On Linux the icon you make shows in the launcher and the dock** (the `.deb` and the `.rpm`): VLC Redesign
  writes it to your own icon folder and takes it away when the theme goes back to the designer's icon. The
  AppImage and the Flatpak keep the icon of their package.
  [Where the icon shows on each system](https://github.com/KuchiSofts/vlc-redesign/wiki/Colours-and-Themes#where-the-icon-you-make-shows).

### Changed

- **Updates happen inside the app:** a small update that the daily check finds is downloaded and prepared by
  itself while you watch, with its progress on the card, and you are only asked to restart. VLC Redesign also looks
  again every hour while it stays open, so a copy left open for days gets it too.
- **A copy in `C:\Program Files` takes small updates too**, from this version on: no installer. **Restart now** asks
  Windows for administrator rights once, the update helper takes in only the files that the signed release lists,
  and VLC Redesign opens again. Answer No and it stays open with the update ready; **Skip** on that card gives the
  version up. On an account that is not an administrator the card offers **Update now** first: nothing is
  downloaded before you choose it, because **Restart now** then needs an administrator's password. A copy that was
  installed for everyone in another folder updates as before (in place where your account can write the folder,
  with the installer where it can't), and VLC Redesign started as administrator now takes the installer.
- **A portable copy that is far behind updates in the app too**, from this version on: with no way of small
  updates (more than fourteen releases behind, or a changed file) **Update now** takes the release's zip apart
  itself, instead of opening the release page.
- **After an update VLC Redesign opens again where you were:** the page, the queue, what was playing and its place,
  paused or playing, the speed, the player or the library. The version that is replaced writes this down, so it
  works from the update after this one.
- **The installer that an update runs shows no wizard:** a small window with the logo and a progress bar, until VLC
  Redesign is open again. A copy in `C:\Program Files` of 0.9.19 or older still updates to this version with it.

### Fixed

- **Setup leaves your settings alone when another account installs for everyone** (Windows): it looked for one
  settings file only, so a profile with a library and no `vlcrc` got Setup's answers written into it.
  Setup also no longer shows the Languages page there, whose answers it would not have kept.
- **Android: a video cast while paused stays paused** on the TV or Chromecast, where it was; it started from its
  beginning. A playlist opened while casting plays its files there, another file opened over a paused cast plays, and
  the casting card stays when the controls hide.
- **At a faster or slower speed the sound is no longer late** (discussion #413): from the start of a file and
  after every jump it came about 30 ms after the picture at 1.5x and 20 ms at 2x, and up to 34 ms after a change
  of speed. VLC 4's time-stretch filter dated its sound by the newest it had taken in, two blocks after the
  sound it gave out. A jump no longer plays what the filter kept from before it.
- **Saved logins are kept when a line of their file is damaged** (Linux, macOS; #423): one line that did not
  read emptied or removed the file with every login in it, and a search for a login was enough. The line is passed
  over, as on Windows since 0.9.16.
- **Home: playing a music card leaves no dead step in Back** (#424): a card of Home's music rows opened by a
  double click or Enter added a page that no longer exists to the history, and the first Back did nothing.
  On a touch screen, a double tap on a row of the queue or of a list opens the player again.
- **Live TV: a server's playlist that starts with a byte-order mark** (Tvheadend, Channels DVR; #428) no longer
  gets one channel too many.
- **A web address with an `@` in its query keeps its host as its name** (#426): `http://example.com?x@y` was
  named `y`.
- **About shows its version line again on Windows** ("Version … · based on VLC …"): it was empty since 0.9.8.
- **The step shown for a run of jumps is kept within the media it is pressed in:** when the first press came right
  as a media opened, before the player knew its time, the next one could show "+20 s" with 10 seconds left, or
  count from where an earlier run had started; and a run held into the next media of the queue could show a
  jump forward as "−4:55".
- **A text with a time format that gives nothing no longer stops VLC:** a marquee text or a snapshot name such as
  `100%` on Windows, or `%p` in a language without AM and PM, was tried with ever larger sizes and never came
  back. Such a text now comes out empty.
- **`$L` in a title format shows the time left alone:** `--:--:--` came right after it.
- **A subtitle color with a part missing (`rgb(1,2)`) counts that part as 0,** not as whatever was in memory; and a
  character written `&#0;` in a web radio's name, a playlist or a WebVTT subtitle no longer leaves an `&`.
- **Windows, the separate video window:** a display color profile that cannot be read no longer ends VLC, and a
  profile that is read is given back (it stayed open and its memory was kept at every new window).
- **Shuffle with Repeat all no longer ends VLC:** in a later round, choosing by hand the last song not played yet
  made the next draw divide by zero. So did a song chosen right after the first one of a new round was removed.
  And after two steps back into the last round, removing the song that came next left it as the next to play.
- **The settings file is replaced in one step** (Windows): it was deleted first, so a PC that stopped right
  there was left with no settings. A file that another program holds open is still removed first. A save that
  fails is written in the log.
- **The last line of the settings file keeps its last character** when the file does not end with a line break
  (`network-caching=1234` was read as 123).
- **Stereo mode works:** Mono, Left, Right and Reverse stereo left the sound as it was. On a sound with two
  channels each now does what it says.
- **Previous chapter goes to the start of the chapter** once its first 3 seconds have played, and to the chapter
  before within them. A title without chapters no longer ends VLC.
- **The speed kept for a video of the library comes back with that video,** and its zoom and crop are kept too.
  One set back to its default is forgotten.
- **A WAV file that was cut short plays** up to where it ends (it was refused). After a jump the time is right in
  AU, XA and raw audio files, and the last subtitle of an EBU STL file is shown.
- **A live stream paused for long goes on** when the pause passes into a new temporary file (timeshift).
- **VLC closes** after a step back by one frame, during an add-on search or download, and while a broadcast of
  the stream manager runs: each could wait for ever.
- **A subtitle file you chose stays the first one:** those found beside the video are sorted after it.
- **`--language=fr` on the command line opens the file after it** (Windows): the file was taken for the language
  and never opened. A long language name (`zh_TW.UTF-8`) is no longer cut.
- **What the PC plays can be recorded** (Windows, `wasapi://` with `--wasapi-loopback`): an output device was
  refused, and its sound had no usable time.
- **A part of the screen can be captured** (Windows, `screen://` with `--screen-width` and the like): no picture
  came.
- **Setup asks a running copy to close** before it ends it (Windows). It was always ended by force after three
  seconds, with what it had not saved yet.
- **An HDR screen gets the video's HDR10 values** (Windows): the call that passes them was refused for a wrong
  size.
- **The headphone mode on macOS is chosen by the sound device you picked,** not by the system's default one.
- **A filter that gives two pictures for one** (a deinterlacer that doubles the rate): the second picture goes
  through the filters after it. It left without them, or went again through the filter before.
- **Error messages stay readable when the system language is not installed** (Linux): after the first
  one, each said "Error message unavailable".
- **Tab no longer stops on the empty list of an empty page:** after **Browse** it goes on to the next control.
- **Online subtitles: Addic7ed is searched in every chosen language** (#430): only the first two were asked.
- **Online subtitles: the ad at the start of a short subtitle is taken out** (#432): a subtitle of one or two
  lines kept the line its service adds.
- **Online subtitles: a download that is an empty zip archive, or one with other bytes before its first file**
  (#433), is unpacked or refused with an error. It was saved as the subtitle.
- **Online requests follow a redirect that comes with a large page** (Linux, macOS; #431): a subtitle search or
  an update check sent on that way stopped at the redirect. Windows already followed.
- **Live TV: a channel logo whose server is gone is asked for once an hour** (#434): a logo kept for more than
  a month was asked for again at every row shown, and each row waited for the server.
- **Live TV guide: a show whose start time moved is drawn at its new time** (#437): between two others it kept
  its old place, and its old time under the click and the reminder.
- **The folder beside a file's name follows the file** (#436): a folder or file whose name does not decode (bytes
  of an old code page, a lone `%`) left the folder of the file before in the player's top bar and the small
  player, and the series of a subtitle's saved timing.
- **A duration just under an hour is no longer "00:00"** (#438): from 59:59.5 to the hour the lists showed
  `00:00` and "0 sec".
- **Theme editor: a color edited for dark or light takes effect in a theme that writes its shared block last**
  (#439): the edit went into a block the theme does not read.
- **A subtitle's color with a part over 255** (#440): `rgb(256,0,0)` was black and `rgba(0,0,0,256)` could not
  be seen. A part out of range is the nearest one in range, as in CSS. The same for a WebVTT style's own
  `rgb()` and `rgba()`, which had the fault in a second place.
- **A window closed maximized or in fullscreen keeps the size it had before** (Windows): closed that way twice in
  a row, it came back as large as the screen. A size kept that way is put right at the next start.
- **A window started in fullscreen keeps its frame** (Windows): leaving fullscreen (F11) after such a start cut
  the window's content at the right and at the bottom, and the window could no longer be resized by its edges.
- **The color of the logo is on every logo** (#397, reported by @theanimatorengineer-boop): the small icon that
  Windows draws on a video's thumbnail, the Welcome and About windows, the card of no cover in Media information,
  "Licenses & authors" and the video window of its own had kept the orange cone.
- **A crash while VLC Redesign closes, after the Videos page was open** (#364, from @aussaili-stack's crash report on
  a Mac): the lists of the page were freed after the media library they belong to. The same for the *Add to
  playlist* window and the classic *All VLC options* window left open while closing.
- **macOS: the cast devices of Playback › Renderer in the menu bar** (#364, @aussaili-stack): casting worked from
  the menu on the video, while the list in the bar at the top of the screen took no click, and the app stopped
  answering when the search's countdown ended. Three changes, none confirmed on a Mac yet. The search for devices
  (Bonjour) is closed on the thread that opened it again: since 0.8.0 the end of the countdown closed it on
  another thread, under its own callbacks. The "Scanning..." row was a widget with a moving bar inside the
  system's menu: a plain line of text on a Mac now. And each Playback menu has its own list (one was shared by
  them all). Also: a device's picture is fetched once, not for every menu.
- **A crop together with a forced aspect ratio no longer shrinks the picture to one line** (or stops the app, with
  a crop by borders): each crop is taken from the whole picture. The window's size for a crop by borders is right
  too, and a crop no longer makes the display do its work again for every picture.
- **The equalizer and the visualizations no longer cut the sound when turned on or off**: the audio device was
  closed and opened again for a change of the filters alone.
- **Clearing the queue, or closing, while files are still being scanned**: the scans that were cancelled are
  finished in a safe order (a crash that needed bad timing).
- **macOS: Command+0 belongs to one action** (reset the subtitle text size; "Zoom 1:2" asked for it too and was
  refused at every start). **Linux: "Next frame" no longer lists a key that does not exist.**
- **A damaged plugin cache no longer stops the start**: it is built again.
- **The queue**: sorting by track, disc, date or rating puts a file with no number before a 0 every time, and a
  move of several items whose order changed meanwhile stays inside the list.
- **Scans that waited for a helper that could not start again now end with an error** (the library could wait for
  them with no limit), and no cover search is queued while the app closes.
- **The built-in HTTP server**: a stream's data is copied under its lock, and a `HEAD` for a file says the file's
  size. Linux: the last word of the CPU's feature line is read too.
- **A scene-filter image that could not be encoded is no longer saved as an empty file over the last good one**; a
  snapshot or thumbnail with only one side given keeps the picture's shape exactly.
- **A video effect turned on during play keeps the aspect ratio you chose, and on Windows the crop too** (the
  whole picture came back until the next change, with a green band on its right side when it was cropped).
- **Linux: Video ▸ Crop cuts the picture** (the OpenGL display squeezed the whole picture into the cropped
  size).
- **A cover whose download was cut short is not kept as the cover.**
- **An AIFF file whose name, author or note is old Mac text opens** (the Linux packages stopped on it; elsewhere
  the title could hold broken text).
- **The telnet and command line interfaces survive a narrow `width`** (the next unknown command stopped them
  for good), keep a number setting that was given no number, and `playlist` marks the item that plays.
- **The web interface's `unset_renderer` command works** (it answered with an error page).
- **VLSub**: a redirect keeps its line end and is followed five times at the most, a failed hash no longer
  searches with the hash of the file before, and the translation files in its folder are found.
- **macOS: a password saved by VLC 3 is offered again** (the keychain entry was read, then replaced by a copy
  without its end mark).
- **macOS: a camera picture taller than it is wide stays inside its block of memory**, and the microphone, the
  notifications and the spoken subtitles no longer keep memory for every buffer, item or line.
- **Smaller ones**: H.264 and HEVC data that ends right on a start code is read to its end (x86), a stop is
  announced once when the media was changed right before it, a network item whose folder is gone is not added,
  and three small leaks are closed.

### Security

- **Names and messages from outside are drawn as plain text everywhere** (#425): 58 texts were drawn in the
  default format, where a crafted name is read as HTML and a picture is fetched from an address in it. Among them the folder in the player's top bar and in
  the queue, a playlist's properties, the version and notes of an update, an extension's author, the sound
  device's name in Settings, and error lines.
- **Live TV: Sign Out forgets a login typed inside the server's address** (`http://name:password@host`; #427), in
  the source and in the keystore. It forgot the password and the key and left that one. A keystore that was
  closed at that moment does not give the login back when it opens. A login whose password holds a `/`, a `?`
  or a `#` goes whole (its name and the start of the password stayed in the sources' file), and so do a query
  typed after the address (`get.php?username=…&password=…`) and digits that may be the start of a password. The
  Sign Out button is also there for an account whose login is only in its address. The Android and the Samsung
  app read an address by the same rule. Signing out while the account was updating left its session in memory:
  turned on again and updated, it was signed in with no password until the program was closed. The same when
  Sign Out came while a channel was being opened. The kept lists and the account's channels now go with the
  press, not only when the update in progress has ended (a quit before that left the lists on the disk, and the
  channels stayed in the list meanwhile). A login typed inside the address while the
  keystore was locked was written to the sources' file; it is refused now, as one written `user:password@host`
  already was.
- **A secret named in the last part of a web address stays out of the window's title** and of a subtitle search
  (`http://host/live/password=…`; #426), as it already did for an RTSP address. A login whose password holds a
  `?` or a `#` with a `=` behind it no longer shows its start there (`http://name:pw?a=b@host` was named
  `name:pw`): the name and the log now read a login by one rule.
- **The log leaves logins out in every system language** (Linux): with a system language such as Turkish or
  Azerbaijani, a name written with a capital I (`COOKIE:`, `AUTHORIZATION:`, `X-API-Key:`) kept its value in the
  log, and so did a Live TV address whose folder came in capitals (`/LIVE/…`). A log saved there by 0.9.19 or
  before can hold one: look before you share it.
- **A cookie whose path is empty:** a server that sent `Set-Cookie` with `path=` and nothing after it made VLC read
  one byte before the address it compared. Such a path now counts as no path, as the standard says (RFC 6265).
- **A text setting with a line break in it** is saved up to the break: the rest was read back at the next start
  as a setting of its own.
- **Random numbers that could be guessed** (Linux, macOS): the generator's key was never read from the system, so
  its numbers followed from the time alone. They are in the address of a stream sent to a TV or a Chromecast, in
  the names of temporary files and in the session of VLC's own streaming servers. The key is now read.

### Technical

- The look of the icon (#442) is one short text, such as `ffffff-6366f1-r76-q30-g8a4fd0135-fd3791804`, with a
  strict reader in the app (Qt) and one in the Windows helper (C), and a drawing in each. The `theme-logo` test
  holds each pair together: 324 looks must read the same, number for number, and 13 looks at 6 sizes must draw
  alike (mean difference 1.95 of 255). On Linux the icon files end with a line that says VLC Redesign wrote
  them, so an icon of that name you put there yourself is never touched. No new text to translate: "Radius" was
  empty in 17 of the 72 languages of VideoLAN's catalogue and is filled in.
- The reports #423 to #429 came from [@Adolanium](https://github.com/Adolanium) with patches. Each was read for
  safety, then written again here with its own test: the keystore module's test with lines that do not read, the
  new `test_src_input_name_from_uri` (29 names, run by the Linux build), the Live TV service's Sign Out and
  byte-order-mark cases. Two were
  taken in part: #426 without the change that showed a login whose password holds a `?`, and without hiding in
  the names of files; #429 without its folder names, which matched no copy of the project.
- Eleven more from the same contributor (#430 to #440), handled the same way: read for safety (all clean),
  and ten written again here, each with a test that fails on the code before. #435 is not in: the Subtitle
  Speed box it mends is on a page of VideoLAN's that this interface never opens, so that file stays as
  VideoLAN has it. New tests: the durations of the lists
  (`duration-format.cpp`), a color's text (`test_src_misc_html_color`, also in the unit tests), the theme
  editor's edits, a redirect with a page over the limit, a logo kept past its month, a guide cell that moves,
  a name that does not decode (and a look through every QML file for a bare `decodeURIComponent()`). Taken
  differently from the patch: #432 takes out a block only when it is one subtitle (a file whose line ends do
  not tell its subtitles apart lost everything to one ad); #430 asks once for a language and gives what it has
  after a minute; #439 adds a block only when the later one sets that same property; #440 brings a part into
  range and does not refuse `rgb(255, 255, 0)` for its spaces. Beside #438: one duration less another gave
  their sum (VideoLAN's `VLCDuration::operator-`, not called today). Beside #440: WebVTT reads the `rgb()` of
  its styles itself (`css_style.c`), with the same shift and a number below zero converted to an unsigned one;
  its parts are brought into range too (a test of 14 colors, 8 wrong before).
- `qml-plaintext-check.py` reads a JavaScript `text: { … }` block, an expression written on several lines (also
  behind a comment), a `text:` behind another property on its line and a template string, knows more names
  (`value`, `version`, `author`, `status`, `folder`, `error`, `message`, `detail`, `note`, and a name that ends in
  one), and tests itself at every run.
- A secret named in a web address's last part is hidden in the item's name also when its name or its `=` is
  percent-encoded: there its value runs to the end of the name.
- The release tools (#429): `platforms/render.py --check` no longer reads "Out of date" on a checkout with CRLF
  line ends; `release-check.py` finds the folders beside the clone from a worktree too, lists a check it could
  not make, and fails a release for it.
- Found while VLC's core was read line by line beside a rewrite of it, in VideoLAN's own files and fixed here in a
  few lines each: the list above, the big-endian 15-bit BGR format (`BB15` was taken for the little-endian one), an
  attachment held before the one it replaces is released (`vlc_ancillary_array_Insert`), a file read in pieces on
  Windows continues at the right place (the two halves of the offset were swapped), a file that gets shorter
  while it is read ends the reading (it went round forever), and two small texts are freed (a tag's name when
  metadata is merged, the file's path at every save of its tags).
- A second list from the same reading, fixed the same way: the list above, `vlc_rcu_synchronize` waits for both
  generations (a reader stopped between reading the generation and counting itself was not waited for by the
  second of two calls in a row, as two log switches or two settings written one after the other, and read what
  was freed), `vlc_tick_to_str` fits its buffer at any time (the furthest negative time called itself until the
  stack ended), `vlc_rename` replaces the destination in one step on Windows and no longer reports a failure
  as a success, and the read-only check of the settings file reads a path with non-Latin letters there. An
  RCU reader and a waiting writer can no longer miss each other on ARM64. A write to a pipe closed at its
  other end says so on Linux (it said "try again", and two callers did, for ever). VideoLAN's own tests of
  the shuffle helper now run with the unit tests, with three new cases.
- A third list from the same reading, fixed the same way: the list above, a custom crop whose ratio gives no
  picture is refused, Fill Window and the positions of subtitles are computed in 64 bits, a window that waits
  for the video thread keeps its wake-up, a video filter setting changed between two files is freed once, a
  subtitle source gives its channel back, a plugin found on the first start has its options, one address gets one
  announcement thread, a thumbnail whose input cannot start ends its request, HEVC reads the luma depth from its
  own field, an A-B loop position that is not a number is refused, a timeshift keeps its place after a change of
  speed while the source is paused, a VOC file's silence lasts its own length, DV audio and the end of an AIFF
  file, and some leaks. The stream manager's player callback holds its own instance (it searched the media's
  table without the lock). Previous chapter is decided in one place, by the time that is played: the input reads
  ahead of it. New tests: previous chapter in VideoLAN's player title test (it fails on the code before) and one
  more case of the shuffle helper.
- A fifth list from the same reading, the Lua scripts and the Apple modules: the list above, and beside it the
  volume's sign test, an album's name tidied before it is encoded (last.fm art), a reading loop that stopped at
  the first line (icast), the first track of a Jamendo playlist, the language chosen for the app passed on
  safely at a Mac's start, three unchecked results in the Mac's display, and leaks on failure paths. The Lua
  ones were run on a Windows build before and after; the Apple ones are read and compiled by the macOS build
  of CI, none was run. The four items about VideoLAN's own macOS interface are in no package of ours.
- A fourth list from the same reading, the Windows parts: the list above, `vlc_rewinddir()` rewinds a folder (its
  two cases stood the other way round), the Media Foundation encoders keep the bitrate asked for, nine smaller
  faults of the Direct3D 11 output, the fonts' and the interface's registry readers see a failed reading, the
  updater's helper closes the stage's folder on every way out, and two tests of ours that could not fail. The
  macOS parts: a block of sound could be marked as silence by a value that was never set, the VideoToolbox
  decoder was set up for codecs it cannot decode, its encoder used a freed block when the data came in more
  than one piece, read a value never set for a sample with no attachments and sent a key picture's first block
  out with no time, and a leak in the digital output. More of Windows: the DirectShow capture lists a connected
  pin's media types from the first one, the DMO loader no longer crashes when it loads a codec's library by
  name, and a 12-bit picture is marked as 12-bit for
  Direct3D 11 (the grays of 4:4:4 lost a tint of one step; 4:2:0 and 4:2:2 decoded in software were shown
  through a 16-bit format the shaders do not know, with a warning in the log). The core: a shortcut's list
  with an empty place gives only the keys it names, and the loudness meter takes the true peak of every
  channel. Live
  TV's Sign Out rule is one table of 36 addresses that the three apps run; a sources' file written by 0.9.19 is
  still matched against the keystore (a new test, which fails without that). The service test also signs out
  while an update is signing in, types a login into an address while the keystore is locked, and renames a
  source under a keystore that refuses to store.
- The logo's color: Windows draws a thumbnail's small icon from `vlc.exe` unless the file type names one
  (`TypeOverlay`, written per user by `vlc-redesign-update.exe --icons`; the app runs it once per version, since an
  update inside the app runs no Setup). In the app, `BannerCone` takes the drawing (`svg`), the classic dialogs take
  `MainCtx::logoIcon` (the color of the scheme shown, the design's own in high contrast), and the core's video
  window copies the icon left in the instance's `redesign-window-icon`. The helper is started off the interface's
  thread with `CreateProcessW`: a new file can be held by Windows for seconds, and `QProcess` failing to start
  there ended VLC in a test. One start at a time, each with the look asked last, and no "busy" pointer. The
  512 px size of the logo is made for the dialogs only, not for the windows' icon. A look given to the helper
  counts as the kept one for the rest of the run: the helper writes it at its end, and a color taken back within
  those seconds was not sent (one start per look now, three before for a helper that kept nothing).
- Quit: the compositors that keep the QML engine after the interface is unloaded (macOS, DirectComposition, Wayland)
  run a garbage collection and the deferred deletes there (`CompositorVideo::sweepQmlEngine`), so what only the
  engine owned goes before the media library (collected twice: the first call may only finish a collection that was
  under way). The *Add to playlist* and classic preferences windows go with the dialogs (the preferences window
  not from under one of its own questions: a quit from outside while a hotkey was being chosen ended a test
  copy with an access violation). `MediaLib` counts its
  listeners and logs `listeners of the media library outlive it` when one is left; the launch tests of Windows,
  macOS and Linux fail on that line, and those of Windows (as a window of its own and as a child window) and of
  macOS quit once from the Videos page.
- `extras/juxtopposed/release/threads.py`: the new messages in old and closed issues, pull requests and Discussions
  of both repositories that nobody answered. `release-check.py` lists them and refuses a release while one waits.
  A message changed by its writer counts from the change, a thread closed by someone else is not answered by
  that, and a release reads every thread, an upload the last 45 days.
- Start page as a pin (#415): the setting is a text, a page's number or the key of the pin's row; the Settings model
  lists the pins (a folder named like a page, in the interface's language, or like another pin shows its path), the
  page's folder or playlist is written into the history's first entry, and a pin taken off the sidebar puts the
  start page back to Home.
- Picture in Picture: the window keeps what it was (place, size, maximized, fullscreen, hidden controls) and takes
  it back; its key is the interface's option `qt-key-intf-pip`; its place is `ScreenFit::pipGeometry`, with tests
  in `extras/juxtopposed/screen-fit.cpp`. Under Wayland the system decides the window's place and what is above it.
- Each Windows release carries the list of its package's files with their SHA-256 and size
  (`vlc-redesign-<version>-files.txt`, `-winarm64-files.txt`), named in the signed `SHA256SUMS.txt`. Before it
  writes in a folder that only administrators can change, the update helper checks the signature with the key it
  carries, every file of the update and every file already in place against that list, and that the version is
  newer. It writes nothing in the user's folder and never opens VLC with those rights, whatever it is told: a second
  run with the user's own rights does. The update waits in `%LOCALAPPDATA%\VLC Redesign\update` (a folder of this
  PC, with no link on the way to it). Before one that has waited a week for its restart is offered again, the
  releases are looked at, once a day at most: another version takes its place, the same one is offered as it is.
- The update helper with rights that were asked for takes in only that update, for a copy under Program Files.
  It opens the user's folder one name at a time, each as itself, so a link is never followed, and a run does one
  job: taking in, waiting to open VLC Redesign again, or the plugin cache. The interface asks the same rules
  (`redesign_update_rights.h`), so it never prepares an update the helper would refuse for the rights of the run
  or the place of the copy.
- The automatic check stops in the same session when its switch is turned off, a failed **Restart now** says why
  also when the update was prepared by itself, and a long way of small updates that weighs more than the installer
  is not downloaded by itself.
- The package way of an update stages what a way of small updates would: every file of the release's signed list
  that the copy does not hold yet, taken out of the zip and checked against the list; the files the version in
  place had and the new one has not are removed by that version's own signed list. The zip reader is the subtitle
  downloads' (`zipEntryData`, a list of up to 4096 files).
- The release tools stop on a file name the update helper would not take from the list, and the check of a small
  update compares every byte with the package, as the helper does.
- After an update, *Start paused* gets the user's setting back also when the interface had to be made a second
  time, and a place in the start page that cannot be put back is not kept for later (found by the review).
- Tests: the helper against a good update and the bad ones (a changed file, a wrong signature, another release's
  list, a version that is not newer, a file the list doesn't name, a file one byte longer, links, a stage on a
  share or behind a link, a text that is no version), against the list the release tool itself writes, with a key
  of its own, in the Tests
  workflow; the installer test compares every installed file with the package byte for byte and measures the
  update window.
- VideoLAN's master merged up to `10eb782ba4` (5 commits, read before the merge): the focus goes back to a player
  button as it came when its menu closes, the speed slider follows Shift during a drag, and a frame rate that does
  not fit is never given with a zero denominator (a crafted Ogg file made the reader divide by zero).
- A player button that was hidden or disabled after its menu closed no longer takes the keyboard (found by the
  review of that merge).
- VideoLAN's master merged up to `08bbebb0d2` (14 more commits, read before the merge): an empty page gives the
  keyboard to its button and hides its picture when the window is too low for it, and a list is no longer placed
  with a minimum above its maximum. The video of the mini player keeps its place inside its card: VideoLAN's new
  bounds for a small player are not used there. Closed captions carried in H.264 and HEVC video are passed on by
  NVIDIA's decoder too, and the time type that the play queue's code looks up by name is registered. The last two
  touch only a unit test's set-up and a build file, the launcher no longer hands libvlc an argument it had no
  memory for, and the repeat button reads the queue's own mode, so two quick clicks no longer choose the same
  mode twice. On a Mac, HEVC is refused for a missing hardware decoder only while *hardware decoders only* is on
  (the default). Then up to `fdd7e053e1` (8 more, read first): meson build files, the Linux package's metadata
  falls back to the untranslated file when `msgfmt` writes none, and the license header of the DirectShow input.
  Then up to `2eafffd94a` (4 more, read first): a Video CD's entry points are stored without stopping VLC when
  memory runs out, a CAF file's chunks are taken in their order only (a second or early `kuki` is refused), and
  two arguments of a hardware decoder's allocation in their right order. Then up to `49c60c9992` (3 more, read
  first): meson build files only, which the packages here do not use. Then up to `636352184d` (4 more, read
  first): meson build files again, and the VLM window empties its list before it fills it (no entry twice
  after a configuration is imported). Then up to `53134f7b77` (1 more, read first): Ctrl+C in the Messages
  window copies the selected log lines (it opened the capture device window). Then up to `c1dad2c4ca` (1
  more, read first): on Wayland the video follows the window's frame when it is maximized or tiled (strips
  were left along the top and the left). Then up to `5625512e99` (6 more, read first): with "Resize window
  to fit video" on, a video taller than the screen keeps its shape (the window took the screen's whole
  width); a DVD-Audio demuxer that can be chosen by name (`dvda`); a test of the list of player controls;
  meson build files. Then up to `e4c67a382d` (5 more, read first): the video information panel of the library
  shows the file's size (its label is the play queue's "File size", so there is nothing new to translate); on
  Apple systems two sound outputs play their last sound out at the end of a file, and two fixes of the iOS
  video view. Then up to `3f24066069` (10 more, read first): the OpenGL video output's chain of filters
  (the crop of a 3D video, a renderer behind a scaler) and its tests. Then up to `8da99d8a88` (5 more, read
  first, no conflict): a podcast feed whose items have a link and no enclosed file plays the links, a leak on a
  feed cut short, and three fixes of closing a Lua extension, with their tests. Then up to `129f3eec08` (3
  more, read first, no conflict): a projection that did not change is not sent to the video output again, and
  the OpenGL output's restart flag starts false, with a test. Then `f982116b5a` (1 more, read first, no
  conflict): an H.264 or HEVC picture keeps its time when the packetizer has to copy it. Then up to
  `738b7cca5e` (10 more, read first; one conflict, where both sides had fixed the same assert): a request
  that the `vlc-preparser` process is running can be cancelled (the cancel was lost), the playlist is made
  when its preparser cannot be, 20-bit and 12-bit RTP audio has its surround channels in order, and the
  build declares the helper process only where its program is built. With it here: after a cancelled or
  failed request the helper is started again outside the pool's lock, and a closing pool kills a helper
  that started late, with a test. Then `9134f234bf` (1 more, read first, no conflict): three patches for the
  libssh2 library, for RSA keys in the OpenSSH format where it is built with libgcrypt, with two fixes on its
  error paths. A package has them once the prebuilt libraries it is built with do. Then `59beceb335` (1 more,
  read first, no conflict): one line of VideoLAN's own macOS interface, which our app does not have.
- VideoLAN's Explorer verb series (`e1e59f4e20`, `2c4692f45f`, `2559a4607f`: files chosen in Explorer go to one
  `vlc.exe -Embedding` through a COM server that the installer registers) is recorded as merged and **held
  back**: `bin/winvlc.c`, the two build files beside it and the installer's files stay as they were. It changes
  how Windows starts VLC and what the installer writes to the registry, so it gets a round of its own with
  installer tests (0.9.21).
- An empty page's **Browse** button no longer takes the keyboard while it is hidden (a search that found nothing:
  Enter opened the Network page), and the text of an empty page is wrapped to the view's width, not to the width
  a shorter text left (both found by the review of that merge).
- About's version line: Qt 6.12 (the Windows builds) makes no instance of a QML singleton marked uncreatable,
  so `AboutModel` lost the mark; the release check refuses that pair from now on (found by the update tests).
- The window's own size: the native window exists before its saved state is restored, and Qt called a window
  shown maximized "normal" for a moment with the maximized size in place, which was kept as the size to come
  back to. Windows is asked as well now (`IsZoomed`), and a saved size as large as the screen is replaced by
  the default one (`ScreenFit::normalOfMaximized`, with tests). Found by the Picture in Picture tests.
  Fullscreen: a hidden window given that state has the screen's size at once, so the rectangle to come back to
  is the one `QVLCTools::restoreWindowPosition` gave the window before its state, and the frameless flag is
  taken off outside fullscreen (Qt keeps the style to come back to from the moment fullscreen began). Both
  faults were in 0.9.19.
- `Helpers.localPathFromUrl` returns the text as it is for a link with a damaged percent sign (a session or pins
  file edited by hand); it threw in the sidebar and at the start of the session's page.
- Version 0.9.20 started.

## [0.9.19] · 2026-12-25

A full release: the desktop apps, Android and the Samsung TV app. Every update keeps your settings and stays in the
folder of the copy you use, the app can have an icon of your own, and a check of every part of the apps found and fixed
many faults.

### Added

- **The file's location instead of its title:** a switch in Settings > Interface > Window, off at first
  ([#406](https://github.com/KuchiSofts/vlc-redesign/issues/406)).
- **Smaller and larger cards in the library:** Small, Medium and Large in the view menu, and *Details* for a folder: one
  file a row, with its date and size ([discussion #300](https://github.com/KuchiSofts/vlc-redesign/discussions/300)).
- **Save a downloaded subtitle:** a button in the subtitles menu, offered next to the video under its name
  ([#399](https://github.com/KuchiSofts/vlc-redesign/issues/399)).
- **An icon of your own:** *Logo* in the theme editor has eight designs, and a background with its color, shape and size.
  The window, the taskbar and the tray show it, and on Windows the shortcuts and the icons of your media files too. An
  update keeps it.
- **Android: a list of the channels over the video:** a button on the channel's bar, *Channels* in the player's menu, or
  the blue key of a remote ([discussion #381](https://github.com/KuchiSofts/vlc-redesign/discussions/381)).

### Changed

- **Windows: a new install goes to `C:\Program Files\VLC Redesign`.** Windows asks for an administrator; refuse, and
  Setup installs for you only, as before.

### Fixed

- **Windows: your settings after an install for everyone:** the Setup of 0.9.18 left an empty `portable` folder in
  `C:\Program Files\VLC Redesign`, and VLC Redesign started as if it were new. The settings were never deleted: they are
  in `%APPDATA%\VLC Redesign`, and this version uses them again.
- **Windows: no second copy after an update:** *Update now* in a copy installed for everyone put a new copy beside it,
  for one user. The update now goes into the folder of the copy that asked.

- **No more crash on the *Open* window:** with *Show the file browser inside the open dialog* on, *Open Disc*, *Open
  Capture Device* and *Open Multiple Files* ended VLC Redesign on macOS and Windows. The report came from
  [@aussaili-stack](https://github.com/aussaili-stack)
  ([discussion #381](https://github.com/KuchiSofts/vlc-redesign/discussions/381)).

**Settings and themes**

- *Reset all settings* shows the default theme at once, and a profile that can't be loaded leaves the one you had.
- *Follow accent* and the Slate accent show the right color again.
- Leaving VLC with *Customize Player* open counts as *Cancel*.
- The keyboard focus shows on every control of the settings, and on the classic menu bar.

**Library and playlists**

- *Remove* and *Move* in a playlist never touch a video whose drive is unplugged.
- *Delete* and *Remove* act on the items you chose, even when the list changes meanwhile.
- *Favorite* and *Mark as Watched* act on every selected item, and no longer crash after Ctrl+A.
- A right-click on one of several selected videos keeps them all selected.
- Moving several songs far down a long playlist shows the right order and no longer crashes.
- *Delete File From System* is there in Videos, Music and Downloads on Windows.

**Player and subtitles**

- The player bars hide again when a panel was open as the next video started.
- Both subtitle languages show when they come from the video's `Subs` folder, also when it is played again.
- The player bar shows covers again after one that failed to load.
- Casting: no false "Subtitles off on the TV" between two videos.
- The program button shows as soon as the channel has programs.

**Live TV and online subtitles**

- A wrong or empty answer of the provider never replaces the channels, films, series and guide you have.
- A source edited to another account keeps nothing of the one before.
- A playlist that is not in UTF-8 is read in the encoding of the interface's language.
- The archive plays when the password has special signs, and starts on time across a change of the hour.
- A home server that stops giving its guide is said on the guide's row.
- From the archive of a season, the subtitles of the episode that plays.

**Install and update**

- *Install for everyone*: your settings and library come along, and the old ones are never deleted.
- Setup stopped in the middle puts the version before back.
- *Update now* always updates the copy you are using, even one you moved.
- A small update that can't be put in place gives way to the full installer.
- Updates are checked again after the computer's clock was wrong.

**Android**

- The small window keeps playing after Back in the library, and the next video opens after you close it.
- Subtitles are searched online by themselves only when you say so, and are added only to the video they are for.
- The TV pages keep the language, contrast and font size you chose.
- A library video shared to VLC opens again, and so does a very long link.
- Back works in the player on Android 16, and a very long queue no longer closes the app.

**Samsung TV**

- A video paused by the Home key plays on from its place, and Home cards stay on the screen.
- Back returns to the place a film, a series or a guide row was opened from.
- A file from the computer plays from Continue Watching and Favorites, and goes on after a network error.

**Linux and macOS**

- Linux: settings and library of its own, apart from the distribution's VLC. Yours are copied at the first start.
- Linux: the dock and the desktop's media controls show the app's own name and icon.
- macOS: the menus change language at once, and a click on the menu bar icon no longer hides the window.
- macOS: the startup volume chosen in Settings is kept, and an update that fails opens VLC again.
- Updates, subtitles and Live TV go through your proxy; servers on your own network don't.

**From VideoLAN**

- Windows: system-wide shortcuts work with punctuation keys too.

### Documentation

- The guide says what to do about a black picture in full screen on Hyprland before 0.57 (#404, @mufleh754).

### Technical

- `vlc.exe` and the core take the portable folder of a copy installed for everyone only when it holds settings
  (`src/win32/profile.h`).
- Setup starts itself again for everyone and waits: a refusal changes nothing and opens VLC again; with another
  administrator's account the answers still go to the user who started Setup.
- The install test on ARM64 Windows now also updates the copy as the app does.
- VideoLAN's master merged up to `2701b87b69` (17 commits, read before the merge): hardware decoding on Linux copies
  10-bit video in the right format, and changes to VideoLAN's own Windows installer, which VLC Redesign does not use.
- VideoLAN's master then merged up to `11b3fda80d` (3 commits, read before the merge): the shortcuts above, a smaller
  speed label in *Customize Player*, and on macOS the color space of frames decoded in software.
- VideoLAN's master merged once more, up to `e9e73be411` (7 commits, read before the merge): the video library
  libplacebo 7.387.0 with glslang 16.7.0, and paths with quotes in the VLM window.
- Version 0.9.19 started.

## [0.9.18] · 2026-12-24

An update release of the desktop apps (Android and the Samsung TV app stay at 0.9.17). A theme can give the logo a color
of its own, which on Windows also goes to the shortcuts and the icons of your media files (#397), and the classic menu
bar has a switch in Settings (#399).

### Added

- **The logo in the color of your theme:** *Logo* in the theme editor, `--logo` in a theme (#397,
  @theanimatorengineer-boop). On Windows the shortcuts, the taskbar and the icons of your media files follow it, and an
  update keeps your color.
- **The classic menu bar has a switch in Settings:** Interface > Window > *Show the menu bar*. It was behind F10 only
  (#399, @cipricus).

### Fixed

- **The theme editor in the light theme:** its small buttons, its list of words and the contrast numbers stayed dark, the
  numbers unreadable.
- **Radio and the network folders: the header has the color of its page**, without a gray band and a step in its
  corner.

### Technical

- VideoLAN's master merged up to `22cd4ae19d` (2026-12-23, 10 commits, read before the merge): DVD images read from a
  stream, WebVTT cues that start at the same time kept apart, a leak in TTML styles, and its own MSI installer.

## [0.9.17] · 2026-12-23

A full release: the desktop apps, Android and the Samsung TV app. Radio is a page of its own, under TV, in every app.

### Added

- **Radio in the sidebar, under TV:** internet radio by country, the stations of
  [Radio Browser](https://www.radio-browser.info/). It was in Network > Services only. It can be the start page
  too, and it is in the player's library panel (discussion #381, @aussaili-stack).
- **Android and Samsung TV: internet radio by country**, a page of its own under TV; you choose the countries
  (discussion #381, @aussaili-stack).
- **Full screen: each bar only at its own edge**, an option, off by default (Settings > Interface > Playback
  Controls > *Show each bar only near its edge of the screen*). The seek bar and the buttons show when the mouse
  reaches the bottom, the top bar when it reaches the top, and nothing covers the video in between (discussion
  #388, @thisisxhardik).

### Fixed

- **What's new and the update's card show the security fixes too:** 0.9.16's card named only its other fixes.
- **Live TV: catch-up works with playlists that write `catchup-type="append"`** for `catchup="append"`, as some
  providers do (#392, @Y-Harsha-Vardhan): the address asked for was the `catchup-source` alone, without the
  channel's.
- **macOS, Linux: the subtitle lines on the seek bar are at the right time for a MicroDVD file with its frame rate**
  (`{1}{1}23.976`) where the system's language writes a decimal comma (#393, @Y-Harsha-Vardhan): 25 frames a
  second were counted, two and a half minutes early an hour into a film at 23.976.
- **Live TV: a guide removed while the system's keyring is locked stays removed** once the keyring opens.
- **Android: Live TV opens at once** also when one of your sources does not answer: every list waited for it, about 20
  seconds at each start.
- **Android: the app opens again on the page you left**, also after an update, and Live TV switched off in Settings
  leaves no empty page behind.

### Technical

- VideoLAN's master merged up to `8804eb7c98` (2026-12-23, 19 commits, read before the merge): on macOS, Picture
  in Picture has a timeline and working skip buttons; the other build system (Meson) builds more plugins.
- Version 0.9.17 started (VLC_REDESIGN_VERSION).
- *What's new* puts the lines of a version's Security part under Fixed, before the others (`whats_new_text.cpp`;
  `whats-new.cpp` tests it): no new text to translate.
- A `catchup-source` that is a whole address is used as it is, also in a list that says `append`
  (`iptv-parsers.cpp`). The Android and Samsung TV apps have both catch-up changes in their next version.

## [0.9.16] · 2026-12-23

A full release: the desktop apps, Android and the Samsung TV app. Your logins, tokens and private links stay in the
app, on every platform. Two of the weaknesses were reported in private by @JBWortley.

### Security

- **The log leaves logins and tokens out** (reported by @JBWortley): the login and the query of an address,
  credential and cookie headers, and the login in a Live TV address show as `*`. A log saved by 0.9.15 or
  before can hold them: look before you share one.
- **Windows: a new copy takes the settings only of a copy you started** (reported by @JBWortley), never those
  of a folder that is merely next to it.
- **A link's token is no longer part of its name:** it is not in the window's title or under a link in the
  library (Home, Recent), and no subtitle service gets it.
- **Live TV keeps every login in VLC's keystore:** a source's guide links and the login in a server's address
  too, not only its link and password.
- **Live TV: no login in clear in the channel lists kept on the disk:** a playlist's list, which often has yours in
  every address, is encrypted; an account's is kept without its password. Signing out removes them.
- **Linux: KWallet is used where it is the only keyring**, and the Flatpak reaches the desktop's keyrings. Up to
  0.9.15 both kept the links and passwords in a file (one only your user can read).
- **Linux: other programs no longer get a link with its login** from the media controls.
- **An update opens a link again without naming it to other programs:** its address was on a command line.
- **The play queue's recovery file is for your user alone**, and *Open Network Stream* remembers an address without
  its password.
- **Android: a saved or shared log hides logins and tokens**, those of older logs too, and so do the exported settings
  and the feedback mail.
- **Android: Remote Access talks only to a browser that signed in** with its code.
- **Android: a stream's login stays in the app:** the lock screen, a car, the TV's home screen and other apps get its
  name without it, and a server that sends VLC on to another one does not take the token along.
- **Android: the cloud backup is made only when your screen lock encrypts it** (Android 9 and later; none on older
  ones), and never has the sessions of Remote Access, Live TV's lists or the keys of the subtitle services.
- **Samsung TV: VLC TV Server's code has twelve digits**, and nobody on the network can guess the stream's address.
  Type the new code once on the TV.
- **Samsung TV: a copy of the settings holds no login, token or access code.** A link that has one keeps its
  server's name and is typed again after a restore.

### Fixed

- **Live TV: a keystore that stays locked no longer costs a source its link and password.** An edit stored blanks over
  them. The source now says why it does not load and takes them again, and an account is not asked with an empty
  password meanwhile.
- **Live TV: catch-up works with playlists that write `${timestamp}`, `${now}`, `${duration}` or `${offset}`** in
  `catchup-source` (#391, @Y-Harsha-Vardhan), on Android and the Samsung TV too: a `$` stayed in the address asked
  for, and `${timestamp}` was the programme's start, not the time now.
- **Android: Remote Access opens in the browser:** the app came without its web page, so there was only an error.
- **Live TV: a channel without a logo no longer downloads the whole list again**, kept as its picture.
- **The play queue comes back after a crash for a user name in any alphabet:** one with letters outside English kept
  it from being saved.

Going back to 0.9.15 after this version: a source then lacks its guide links and a server's login until you type them
again, and a playlist's channels are downloaded again.

### Technical

- Version 0.9.16 started (VLC_REDESIGN_VERSION).
- Live TV: `sources.json` names the keystore (`"keystore": true`) and has nothing of a secret; each source has one
  entry there, a JSON with its link, password, key, guide links, server and the key of its kept list. What is stored is
  read back before the file goes without it. The keystore answers in three ways: read, not there, not given; what
  was not given is asked for once more when it is needed and never stored over. On macOS the Keychain does not take these
  entries: they stay in the user's file, as before.
- Live TV: a playlist's kept list is sealed with AES-256-GCM (libgcrypt), a random key for each source and a random
  nonce for each writing (`seal.hpp`); the download goes to memory, no file has it in clear meanwhile. A list an
  earlier version kept is sealed at the first start, with its date.
- Keystore modules: `secret` leaves its place to the next one where no Secret Service runs or can be started (asked for by
  its name it opened without one, and KWallet was never tried), an entry without its secret is no crash, and a write
  KWallet refused is an error.
- Tests: `iptv-service.cpp` looks for the made-up logins of every kind of source in all that is kept (raw, in
  percent form, base64, UTF-16), and has a keystore that refuses, is locked, or opens later. By hand, on Linux: the
  module against a stand-in of the Secret Service and one of KWallet over D-Bus.
- The log: every message passes `vlc_LogHideSecrets()` (`src/misc/log_secrets.c`) before the console, the file,
  the messages window or the system's log gets it. It goes by the shape of the text: a short token in the path
  of an address looks like any other word and stays. Tests: `log-secrets.c` (with the sanitizers), and
  `launch-test.ps1` opens addresses with a made-up login and looks for it in the log and the title. RTSP's
  library no longer prints its requests to the console with `-vv`: that went past VLC's log.
- `bin/winvlc.c`: `LastProfile()` reads the notes under `HKCU\Software\VLC Redesign\Profiles` alone, by the time in
  them; the search of the folders near a new copy, the copy installed for everyone and the dates of files are
  gone. Test: `winvlc-profile.c`, on the CI's Windows runner.
- A rule for every change: no secret of a user leaves the app by itself (CONTRIBUTING.md); `release-check.py`
  checks that its tests are there, and says when a private security report waits.
- The wiki's *Building from source* has the steps of the Linux build (Docker, Qt 6.8.3), which it still called
  unsupported (#390, @Y-Harsha-Vardhan).
- The decoder of a small update's patches (`bspatch`) and the reader of its blocks moved, as they are, out of
  the updater into `util/redesign_delta.cpp`, and have their first test: `update-delta.cpp` in
  `unit-tests.sh` (what a patch gives, what is refused, the two shapes of patch that wrote past the end of
  the new file before 0.9.5) and a target of the fuzz test. A second decoder in Rust (`rd_bspatch` of
  `redesign-bytes`) is compared with it there, and on every patch of the published 0.9.14 → 0.9.15 update
  (493 files, 331 MB): the same bytes from both and from `apply-delta.py`, in the same time.
- Windows x86_64: the updater asks the Rust decoder first for each patched file of a small update, and keeps
  its file only when it is the one the update names by its checksum. When it refuses a patch or makes
  another file, the C++ decoder is asked, the only one up to 0.9.15, and the log says so. The library as
  it is built for Windows was run on Windows over the same 493 patches (`update-delta-native.c`): every
  file as in the release. An update through the app with it is not tried yet: a version's decoder applies
  the update that comes after it, so its first run there is the update from 0.9.16 to the next version.
- Windows on ARM64 builds with the Rust readers too (`aarch64-pc-windows-gnullvm`, llvm-mingw's target):
  the zip of subtitle archives and the decoder of the small updates, as on x86_64. The CI builds
  `update-delta-native.c` with that library and runs it on its ARM64 Windows runner (`--self`: 4,000
  patches made by the program, whose new file is known before the decoder runs, and the ones that must be
  refused). With a decoder that is wrong on purpose, 2,998 of the 3,000 fail.
  Its link needed an empty `rust_eh_personality` in the library: the Qt plugin took its 128-bit division
  from the library's `compiler_builtins`, whose unwinding tables name it.
- macOS (Apple silicon and Intel) builds with the Rust readers too, with the runner's stable Rust and the
  Mac's own target. The proof program, now `update-delta-native.c` (it builds on Windows and on macOS),
  runs with `--self` on both Mac runners after the build.
- Linux (x86_64 and ARM64: the AppImage, the .deb, the .rpm, the folder and the Flatpak made from it) builds
  with the Rust readers too, with Ubuntu's own Rust 1.91 (`rustc-1.91`, `cargo-1.91` in the build image):
  nothing downloaded from outside the distribution. The proof program runs with `--self` on both Linux
  runners. The Flathub manifest, which builds VLC from its source, keeps the C++ readers.
- Live TV: the answers of mDNS (how Channels DVR is found on the local network; anyone on it can send one) are
  read by the Rust library where VLC is built with it: the records of a packet and its names, with their
  pointers (`dns.rs`, `rd_dns_records`, `rd_dns_name`). The Live TV plug-in links the library too. The C++
  readers stay as the reference: the unit test compares the two on 1,836 packets (the fixtures, every cut and
  every changed byte of them, made-up ones) and the fuzz test on each of its inputs.
- In the fuzz test, two readers of the same bytes that answer differently now fail the run as a crash does
  (the zip directory, the patch of an update); it was a note that left the run passed.
- VideoLAN's master merged up to `6aecca3838` (2026-12-21, 1 commit, read before the merge): three lines of
  `.mailmap`, the file that joins an author's addresses in git's lists. Nothing of the build.
- VideoLAN's master merged up to `d629d48f2b` (2026-12-21, 1 commit, read before the merge): *Add to
  playlist* no longer takes a new name made only of spaces. Its file had the redesign's own changes (an
  existing playlist chosen with the keyboard): kept, with VideoLAN's rule added to them.
- VideoLAN's master merged up to `5339c9a9f0` (2026-12-21, 1 commit, read before the merge): the filter of the
  messages window (*Tools → Messages*) ignores upper and lower case for old and new lines alike. It met
  the redesign's own change there (new lines added in one edit, 5b7cf8ea305): both kept.
- VideoLAN's master merged up to `c71895ce1f` (2026-12-22, 1 commit, read before the merge): the lowest level
  of the messages window is named *errors and info*, as it shows both. A text of VLC's own catalogue: renamed
  in `po/vlc.pot` and in the 110 languages by a script (no msgmerge), translated in the 20 complete ones;
  the others keep their old word marked fuzzy, so they show the English text. po/redesign is unchanged.
- VideoLAN's master merged up to `1677ff4551` (2026-12-22, 4 commits, read before the merge): the playback speed
  popup opens with its slider focused; on macOS two leaks of media sources are closed; on X11 the shortcuts work
  when the window was shown before its interface.
- VideoLAN's master merged up to `3c7c890418` (2026-12-22, 1 commit, read before the merge): two lines of its own
  GitLab CI (where the Flatpak summaries go). Nothing of the build.

## [0.9.15] · 2026-12-21

An update release of the desktop apps (Android and the Samsung TV app stay at 0.9.8). The player's seek bar can
show a time scale: ticks with their times, turned on in Settings → Playback → Seeking (#371). With VideoLAN's work
up to 2026-12-20; its new audio channels stay held back.

### Added

- **A time scale on the seek bar** (#371, @fredinGit): *Settings → Playback → Seeking → Show a time scale on
  the seek bar*, off by default. Ticks run along the top of the player's seek bar with the time under the
  labelled ones, as close together as the length of the video and the width of the bar allow.

### Technical

- Version 0.9.15 started (VLC_REDESIGN_VERSION).
- The time scale (#371): its steps and its labels are tested with node (`seek-time-scale-test.mjs`, in
  `unit-tests.sh`). Run inside VLC with the Windows x64 build of its pull request: turned on and off while
  playing and kept over a restart; clips of 2 minutes, 20 minutes and 2 hours, chapters, a song (the
  waveform takes its place once drawn), the mini player (none there); light and dark, a right-to-left
  layout, the interface at 125 % and 150 %; a click on a tick lands on its time. On Linux, the release's
  x86_64 AppImage on Xvfb: the scale with chapters, and a real click on a tick. Not run on macOS, nor in a
  high contrast theme. No item of it exists while the setting is off.
- The Expand/Collapse button of the effects panels is named for assistive tools by the text it shows. Its
  two own texts leave and the new setting's name comes in: po/redesign has 2,190 texts (2,191 before).
- VideoLAN's master merged up to `1a12bfb121` (2026-12-20, 1 commit, read before the merge): builds made
  with meson leave their assertions out in release mode. The packages are built with configure, which
  already did so, and are not changed by it.
- VideoLAN's master merged up to `8f3f0e6f54` (2026-12-20, 2 commits, read before the merge): the list of
  radio stations (`radio://`) can give one page at a time, and the old Open dialog's network field clears
  its address when it is emptied. The interface uses neither.
- VideoLAN's master merged up to `bef1b82482` (2026-12-20, 2 commits, read before the merge): the pictures
  the interface draws through a texture (the blurred background behind the mini player, the fading edges
  of the lists) are sized to whole device pixels at any display scale, where 125 %, 150 % and 175 % were
  the only ones known before. Compared on Windows with the build before it, from the same profile and
  with a control run: nothing changes at 100 % and 200 %; from 120 % to 175 % the library's pictures and
  text move by part of a pixel and stay as sharp; the error `Can not find denominator` that 120 % and
  160 % printed is gone.
- A first reader in Rust, `extras/juxtopposed/rust/redesign-bytes` (no dependency, no standard library, a C
  interface): the directory of a zip of subtitles and its CRC-32. Linked with `--enable-redesign-bytes`, which
  only the Windows x86_64 build turns on for now; every other build keeps the C++ reader, and the unit and fuzz
  tests compare the two. In the app, that build took the same subtitle, byte for byte, out of a real archive
  as a build without the library. The plan is in `docs/MASTER-PLAN.md`, section 14b.
- VideoLAN's master merged up to `d7fd5d864e` (2026-12-20, 1 commit, read before the merge): VideoLAN's
  own macOS interface shares its shuffle and repeat actions between its menu and its play queue. The Mac
  packages are built without that interface (`--disable-macosx`) and are not changed by it.

## [0.9.14] · 2026-12-20

An update release of the desktop apps (Android and the Samsung TV app stay at 0.9.8). The mouse on the video does
what you choose: a click, a double click and a middle click each take any action of VLC, and the wheel and the
mouse's side buttons take one in Keyboard Shortcuts (#361, #366, #367). On a Mac the video shows inside the main
window (#364). With VideoLAN's work up to 2026-12-19; its new audio channels stay held back.

### Added

- **The mouse's Back and Forward buttons do an action of your choice in the player** (#361, @xmha97): in
  *Keyboard Shortcuts*, click an action's key field, then press the side button. Jumping backward and forward, for
  example. Without an action, Back leaves the player as before.
- **A click, a double click and a middle click on the video do the action you choose** (#366, #367, @xmha97):
  *Settings → Controls → Mouse* lists every action of VLC for each of them. A double click that plays or pauses,
  a middle click for fullscreen, a click that mutes. *Middle click on the video* is a new row. The defaults stay
  as they were.
- **The mouse wheel takes any action, in any direction, with or without a key held**: in *Keyboard Shortcuts*,
  click a key field and turn the wheel. *Next frame* and *Previous frame* on it step through a video frame by
  frame.
- **More keys of multimedia keyboards and remote controls can be given to an action**: Record, Rewind, Forward,
  Repeat, Shuffle, Subtitle, Audio Track, Time, Select, View, Menu, Zoom In, Zoom Out and the two Brightness keys.

### Changed

- **Single click on the video applies at once.** A change of this setting used to wait for VLC to start again.

### Fixed

- **macOS: the video shows inside the main window** (#364, @aussaili-stack): its area stayed white while a video
  played, with the sound and the time running. Beside a picture narrower than its area there is black.

### Technical

- Version 0.9.14 started (VLC_REDESIGN_VERSION).
- #364: the display of macOS placed its picture as in a view whose y axis runs up. Qt's view, which holds the
  video under the Qt interface, is flipped, so the display's view sat one container height too low, all of it
  out of sight (seen with lldb in the published 0.9.13 on GitHub's Macs: macOS 15 on Apple Silicon and Intel, 26
  and 27; moved into its container there, the picture appeared). `frameForPlace:` now places it in either kind of
  container, the view that holds the video is black while a video output has it, and the launch test of the Mac
  build plays a clip of green above blue and looks for both, the green above, in a screenshot.
- #366, #367: the three mouse rows of the settings list every action of VLC after their old choices, in the order
  of the shortcuts editor (`ShortcutsModel::actionChoices`). Stored values keep their meaning:
  `redesign/double-click-action` is `0`, `1` or the option of an action; `redesign/middle-click-action` is new;
  the single click's action is `redesign/click-action`, written with `mouse-pause-policy=disabled`. The video
  surface runs the action (`MainCtx::runMouseAction`, the core's `key-action` with no key) where VLC would pause:
  at the release of the left button. A double click stays two clicks plus its action; with the single click's
  action on it the second click is dropped from its press on (`util/mouse_actions.hpp`, unit test
  `mouse-actions`). No action after a drag. A middle button with an action is not passed to the video output.
  No change without an action. Each dropdown leaves out the action its own first choices already are and has a
  search field. The double click's action runs at the release of its second click (run at the double click, an
  action that pauses cancelled that click while it was held back). The names the design gives to the first
  actions moved from the editor's QML to `ShortcutsModel::actionLabel`: the editor, the search of the settings,
  the question about a key in use and the mouse rows show the same names.
- core: `mouse-pause-policy` is read at each click (`es_out.c`), not once per input, and the interface writes
  it to libvlc's variable (a copy of the option made at start, `libvlc.c`) each time the settings are read.
- The shortcuts editor takes the wheel through the player's own converter (`WheelToVLCConverter`): four
  directions, with or without a modifier. A plain wheel direction mapped by `hotkeys-y-wheel-mode` or
  `hotkeys-x-wheel-mode` asks before it is taken (the core keeps an action's own key over the wheel mode). Refused:
  for the interface's zoom a plain wheel and a horizontal one, any wheel for Live TV's keys.
- Qt keys with a VLC key code and no mapping until now are mapped (Record, Rewind, Forward, Repeat, Shuffle,
  Subtitle, Audio Track, Time, Select, View, Menu, Zoom In/Out, Brightness Up/Down). No default hotkey uses them.
- Texts: *Middle click on the video* added, the unused help of the double click's row removed (2,191 texts, as
  before).
- #361: the shortcuts editor takes the mouse's Back and Forward buttons as the Browser Back and Browser Forward
  keys (no new text), wherever the pointer is (an event filter on the window that gets the mouse: the items' own
  child window on macOS). In the player and with its controls hidden the button does what that key does
  (`MainCtx::takeMouseKey`): the subtitles' size and the interface's zoom as from the keyboard, any other action
  through the hotkeys. The player asks Live TV's assigned keys first (not with the controls hidden, as the keys).
- VideoLAN's master merged up to `7f7eceeab0` (2026-12-19, 1 commit, read before the merge): the mysofa contrib
  (the HRTF files of the headphones mode) updated to 1.3.4. It reaches the Windows and macOS packages through
  VideoLAN's prebuilt contrib archive.

## [0.9.13] · 2026-12-19

An update release of the desktop apps (Android and the Samsung TV app stay at 0.9.8). On Windows a key that a
jog/shuttle driver or a macro program types with the extended-key flag works at its first press (found for #345).
With VideoLAN's work up to 2026-12-19; its new audio channels are held back until three faults in them are fixed.

### Fixed

- **Windows: a key typed with the extended-key flag works at its first press**, as some jog/shuttle drivers and
  macro programs may type it (found for #345, @fredinGit). Such a letter, digit or punctuation key did nothing, and
  stopped the same key of the keyboard too, until it had been pressed once on the keyboard. The fault is in Qt's
  key handling on Windows.

### Technical

- Version 0.9.13 started (VLC_REDESIGN_VERSION).
- The cause of #345, in Qt's Windows key mapper: the table of a key is made from the first message of that key;
  with the extended flag ToUnicode is asked with scan code 0xE0xx (bit 15, "key up"), gives no character, and
  an empty key is kept until the input language changes; the shortcut map takes that empty key as a partial match
  of every shortcut and swallows the press and the next one, each time. The flag is dropped from these keys'
  messages before Qt reads them (`util/win_key_flags.hpp`, tested in `win-key-flags.cpp`); at log level 2 a line
  says so, without the key.
- VideoLAN's master merged up to `35e1105ee4c` (2026-12-19, 4 commits): the values in the statistics of the media
  information window are centred in their rows; on Windows the contribs link libgcc statically and the meson build
  its runtimes; the contrib checks for the Vulkan and glslang headers no longer take the ones an earlier build left.
- VideoLAN's master merged up to `fe18a9e272` (2026-12-19, 20 more commits): meson options (D-Bus, the UPnP server,
  udisks, LIRC, KWallet) and the authors list are taken. Its 11 commits of new audio channels
  (`a3b44628634`..`fe18a9e2721`) are recorded as merged and **held back**: their 20 files stay as they were, so the
  sound is as in 0.9.12. Read before the merge, three faults were found in them: `simple.c` remixes every input as
  a 7.x one (`input == AOUT_CHANS_7_0 || AOUT_CHANS_7_0_FRONT` is always true), `remap.c` keeps the old indices of
  centre and LFE after the channel table was reordered, and `trivial.c` takes the wrong pair for the new front
  centre channels. They are taken once fixed upstream (cherry-pick the series, merge, compare the mixers' output).
- VideoLAN's master merged up to `c4d6e22b5c` (2026-12-19, 9 more commits, read before the merge): its macOS
  interface's popovers and play queue (the Mac package here is built with the Qt interface only) and an OS/2 output.

## [0.9.12] · 2026-12-19

An update release of the desktop apps (Android and the Samsung TV app stay at 0.9.8). A video started in full
screen no longer crashes on a PC without a graphics driver, and the debug log shows what each key came as, to
follow a jog/shuttle's keys (#345). With VideoLAN's work up to 2026-12-18.

### Fixed

- **No crash when a video starts in full screen on a PC without a graphics driver** (seen in Windows Sandbox):
  the player was still measuring the music cover while the music view was being closed.

### Technical

- Version 0.9.12 started (VLC_REDESIGN_VERSION).
- VideoLAN's master merged up to `8c0ebc1e4c` (2026-12-18, 3 commits): the interface's colours come from `Theme`,
  an attached property, in place of the `ColorContext` object. Every screen of the redesign is converted the same
  way; windows and popups take their palette from their window now, so the main window, the play queue's window,
  the theme editor and the popups that follow their button set it.
- At log level 2 (debug), each key the main window gets is written with its native code, its scan code and the
  item that had the focus, each key that goes on to the hotkeys too, and on Windows each media key: a key from a
  jog/shuttle or a macro program can be followed (#345). While a text field or a dialog has the keys, only that a
  key was pressed is written, not which one.

## [0.9.11] · 2026-12-18

An update release of the desktop apps (Android and the Samsung TV app stay at 0.9.8). On Windows the plugin cache
is made after an update even when an antivirus slows the plugins down, so later starts stay fast (#346). Karaoke
DVDs name their titles, chapters and audio tracks. With VideoLAN's work up to 2026-12-18.

### Added

- **Karaoke DVDs name their titles, chapters and audio tracks**, and an AC-3 karaoke stream can mix in its guide
  melody and vocal. From VideoLAN.

### Fixed

- **Windows: the plugin cache is made after an update even when an antivirus slows the first load**, so later
  starts stay fast (#346, @JBWortley).
- **An MKV file with a track that fails to start still plays the rest.** From VideoLAN.

### Technical

- Version 0.9.11 started (VLC_REDESIGN_VERSION).
- VideoLAN's master merged up to `97a997b6d6` (2026-12-18, 1 commit): `configure` no longer runs `kde4-config`,
  and KDE's disc actions (Solid) go to `share/solid/actions`. The Linux packages leave that folder out, as they
  left out `share/kde4`: those entries start the distribution's VLC.
- VideoLAN's master merged up to `49bbcc214c` (2026-12-18, 1 more commit): an MKV track that fails to start is kept
  with an unknown codec, so the rest of the file still plays.
- VideoLAN's master merged up to `25931ecef1` (2026-12-18, 11 more commits): karaoke DVDs name their titles, chapters
  and audio tracks, an AC-3 karaoke stream can mix in its guide melody and vocal (a Karaoke tab in VideoLAN's own
  effects window, not in the redesign's Effects panel), the DVD reader stays inside its audio and subtitle tables, and the spatial audio mixer uses the front
  channels only when they are there.
- The local Linux package test takes the package of its container's architecture when the folder holds both.
- `vlc-cache-gen` on Windows ends once no library has loaded for 90 s (10 minutes at most), not after a fixed
  90 s; its clock leaves out the time the PC sleeps. The updater waits for a `vlc-cache-gen` of its folder before
  it replaces files, as for VLC (#346, @JBWortley).
- The Windows build's symbol maps are read once the debug information is gone, and an empty map is named in the
  log with nm's answer: the interface's came out empty (its DLL has no symbol table), so its crashes can't be named yet.

## [0.9.10] · 2026-12-18

An update release of the desktop apps (Android and the Samsung TV app stay at 0.9.8). Next frame (E) works on a
video that opens paused (#345). A long name cut short shows in full under the mouse (#342). The resume prompt
takes Enter and Escape. On Linux (X11) the cat of the empty player moves. With VideoLAN's work up to 2026-12-18.

### Fixed

- **Linux (X11): the cat of the empty player moves**: it stood still there.
- **A long name cut short shows in full under the mouse**: the cards and rows of Folders, the cards of the other
  grids, Home's folders, the queue's folder headings and the player's library panel (#342, @peteruithoven).
- **Next frame (E) works on a video that opens paused**: it said "no video found" until the video had played
  once. The video shows its first picture now (#345, @fredinGit).

### Technical

- Version 0.9.10 started (VLC_REDESIGN_VERSION).
- VideoLAN's master merged up to `22f7f88e9f` (2026-12-17, 4 commits): the Qt interface tests `QT_QUICK_PRIVATE`
  everywhere for Qt Quick's private headers. Two of the places had our own rename since 2026-11 (their lines
  taken); the third builds the X11 compositor's offscreen window class, which was compiled out. The other three
  commits are build files: Qt's sources are fetched from its `official_releases` folder again, and VideoLAN's own
  CI images and Raspberry Pi packaging.
- VideoLAN's master merged up to `7cc2e5cdad` (2026-12-17, 54 more commits): their closed caption (EIA-608)
  decoder follows the standard more closely (each row in its own place, styles, timing), Windows audio keeps its
  channels in order through one shared table, and the resume prompt takes Enter (continue) and Escape (dismiss)
  wherever the keyboard is, except in a text field (adapted to the redesign's one-button panel).
- VideoLAN's master merged up to `0e819a81d0` (2026-12-18, 2 more commits): a build file fix; their 100 % volume
  mark stays hidden in the redesign's volume.
- CI, macOS: a failed job fails its run (it could fail and leave the run green), and before the tools' build
  the GNU servers are asked up to four times, a minute apart.
- Release notes: the newest small update is found by number (0.9.10 after 0.9.9).
- Release tools: a release needs one small update for each Windows architecture, both from the same version, and
  the Linux package test takes the newest package of a folder (by version, not by name).

## [0.9.9] · 2026-12-17

An update release of the desktop apps (Android and the Samsung TV app stay at 0.9.8). The player no longer
freezes when a file ends while the library scans a folder. On the Folders page a folder plays or goes to the
queue from its menu. Stepping frame by frame with a key held or a jog wheel, the "Next frame" message stays
on (#326). On Windows a fixed startup volume is kept when the sound device changes. The TV guide fills in
more smoothly, and a reminder shows its mark at once, with its name on hover. With VideoLAN's work up to
2026-12-17, and with contributions by @JBWortley.

### Added

- **Folders page: a folder plays or goes to the queue**: its menu, and the More options button for the page's
  own folder, start with Play and Add to Queue. The folder goes as a whole, its subfolders too.
- **Live TV guide: the reminder mark says "Reminder Set"** on hover and to screen readers.

### Fixed

- **The player no longer freezes when a file ends while the library scans a folder.**
- **Frame by frame with a key held (or a jog wheel): the "Next frame" message no longer blinks** (#326).
- **Windows: with a fixed startup volume, changing the sound device keeps the volume**: plugging in headphones,
  docking a laptop or picking another device during playback no longer sets it to 100 % (or drops a mute).
- **Linux: a build installed in `/usr/local` says "Built from source"** in a problem report, not "Linux package".
- **The TV guide scrolls more smoothly while it fills in**: it adds rows in slices under half a frame.
- **"Up one folder" in the library no longer reads the disk** on the interface's thread (a slow network folder froze it).
- **Live TV guide: a reminder you set shows its mark at once**, not only when the guide is opened again.

### Technical

- medialibrary built with a fix of its lock (`contrib/src/medialibrary`): when the last reader left, it woke
  one waiter, perhaps one that had to give way to the player's priority access, and every thread waited for
  good. It now wakes them all. Windows and macOS build it from source over the prebuilt one; Linux and the
  Flatpak manifest apply the patch.
- Version 0.9.9 started (VLC_REDESIGN_VERSION).
- The wiki and the README brought up to date: a footer on every wiki page, a sidebar grouped by what you want to
  do, notes and warnings in GitHub's boxes, "On this page" on the long pages, and stale facts fixed (Linux and
  macOS updates, the Flatpak, file names, update sizes). A quick start in the README, and the community credited.
- The wiki's Linux pages: the Flatpak's file, how to install, update and remove it, and its Live TV.
- Linux CI builds and runs the core's subpicture test, with a new case for the frame-step message (#326).
- An asynchronous request of the interface logs why it got no answer (`HTTP request to <host> failed: <error>`,
  a debug line). The updater logs why a download of an update failed too (its checksums, their signature, a
  small update, the installer): the transport's error or the HTTP status. A test checks that neither the
  path nor the query of the address reaches the log.
- VideoLAN's master merged up to `b8eca3d67d` (2026-12-15, 5 commits): the advanced settings save only the
  settings of modules that exist, WASAPI capture orders its channels, the SMB2 share list, a texture cache
  released on error on macOS, and a test helper of VLC's own macOS interface.
- VideoLAN's master merged up to `87566ff59e` (2026-12-16, 29 commits): the video can fade in from black and
  out to black (two options, off by default), an item resumed while held at its end ends, the command line's
  volume up and down take one step by default, and VLC's own macOS controls redrawn. Our top bar keeps its
  own cone; an item resumed after a long hold at its end still gets its fade-out.
- VideoLAN's master merged up to `fedbc1aeb05` (2026-12-16, 8 commits): IPTV playlists whose attributes have no
  spaces between them are read, an empty quoted attribute is ignored, WAV files written with the right speaker
  layout, and the home screen's cone keeps its size at high display scaling (our cone kept).
- VideoLAN's master merged up to `7eda1c152d` (2026-12-17, 6 commits): an audio channel mixer built on FFmpeg's
  swresample (FFmpeg 8 and later; built without it otherwise), the Windows build can put its contribs in another
  folder, and the top and bottom bars of the player fade together (our bars keep their look).
- VideoLAN's master merged up to `0b897afed2` (2026-12-17, 2 commits): ASS subtitles use the fonts attached to a
  Matroska file under any of its font types, and a cleanup of Android's audio output.
- Windows build: a contrib built from source in a Windows checkout no longer stops at its checksum (upnp, and
  Qt's tools for the build machine): `win64-docker.sh` copies the contribs' `SHA512SUMS` with LF line endings,
  and `.gitattributes` keeps them LF in a new checkout.
- Parser fuzz test: a size step that looks slower than linear is timed a second time and the faster time
  kept (marked "best of 2"), so one slow moment of a shared CI machine no longer fails the tests.

## [0.9.8] · 2026-12-14

A full release: every package of every system, with Android 0.9.8 and the Samsung TV app 0.9.8. Smaller
interface sizes (75 % and 90 %), Folders that select with a click (an option) and work with the keyboard,
a held key that acts once, and the services (Radio Browser and others) back on the Network page (#309).
Live TV logins and subtitle keys go only to their own server, updates apply only what VLC checked, VLC
opens faster and frees what it used when windows close. On Android, Live TV accounts stay out of the cloud
backup and subtitles are read in the background; on Samsung TVs, Live TV channels reopen after a network
hiccup.

### Added

- **Smaller interface sizes**: 75 % and 90 % in Settings > Interface > Window (discussion #300).
- **Clear the play queue when its window is closed**: an option in Settings > Interface > Playlist, off
  (discussion #300).
- **Folders: a click selects, a double-click opens**: Ctrl and Shift select more, the right-click menu plays or
  queues the selection; an option in Settings > Library > Opening Files, off (discussion #300).

### Fixed

- **A key held down acts once**: F held a moment too long went in and out of fullscreen (M, L and R the same).
- **Services from the Network page** (#309): Radio Browser and the other services had no way in from the
  library; a "Services" row at the end of the Network page opens them.
- **Enter on a section's ›** opens the section ("Continue Watching ›", "Services ›"): only Space did.
- **A held Enter opens once**: its repeats went on to the page it opened and played what had the focus there.
- **More keys act once when held**: the second subtitle's switch, the disc menu, the boss key and the subtitle
  sync marks.
- **Android: Live TV stays on the device**: its accounts and lists (with the providers' passwords) were in
  the phone's cloud backup.
- **Android: a sign-in goes only to its server**: a Live TV list or a subtitle download sent on to another
  server no longer takes the password or the service's key with it.
- **Android: a subtitle beside the video is read off the main thread**, and never added to the next video.
- **Android: two subtitle files of one name keep their own fixed copy**: a release's right-to-left fix no
  longer overwrote another's while it was read.
- **A minimized window costs no work for a theme's element rules**: they looked through the whole window
  every 2 seconds.
- **Android: subtitles read off the main thread**: one sent from Remote Access, and the check of the files
  beside a video, no longer made the picture stutter.
- **Theme editor: Escape in the colour picker closes only the picker**; a held Escape no longer cancels the editor.
- **Theme editor: a typed value is kept** when Apply, Copy or Export is clicked without Enter first.
- **Theme editor: removing a property removes it everywhere** in the theme, and only real declarations.
- **Theme editor: importing a theme or icon from a device or pipe** is refused; reads are capped.
- **Theme safe mode stays on while you preview**: only Apply trusts the rules again.
- **"Show minor warnings" is kept after a restart**: it applies from when the window opens.
- **Reset all settings resets everything at once**: the sidebar, folders, Live TV and subtitle languages too.
- **The audio device list follows the chosen output** before Apply.
- **Folders work with the keyboard**: the arrows leave the grid, Down reaches a last row with a gap.
- **Selections stay right when a list changes**: Shift+click ranges keep their start.
- **Home scrolls at once after the keyboard was used in Favorites.**
- **Updates are checked on slow links** and the update helper reopens VLC on the right file.
- **No crash on J/K after a language change**: the subtitle sync keys used a freed panel.
- **No leaks when windows close**: the onboarding dialog, the window frame's event filter and Live TV's caches
  are released.
- **VLC opens faster**: the theme editor, theme styler, some menus and the code font load on first use.
- **Updates apply only what VLC checked**: the update helper refuses a stage with a file missing, changed or
  outside VLC's folder.
- **Live TV logins stay on their server**: Tvheadend, HDHomeRun and other server passwords are sent only to
  that server, never to a link it hands out.
- **Live TV guides have limits**: a huge or broken XMLTV guide is cut at a safe size, and what fits is kept.
- **Subtitle search is safer and calmer**: VLC quits at once while a file is hashed, cancelled searches stop,
  and old logins are no longer checked again.
- **Live TV: quitting VLC is safe and quick**: no crash after a failed server request or a local guide
  check, and no wait on a stuck channel logo.
- **Live TV answers while its caches are cleaned**: the channel list no longer waited on old logos being removed.
- **The Play Queue card loads no hidden covers**: its rows show none, so none are read.

### Technical

- Version 0.9.8 started (VLC_REDESIGN_VERSION).
- VideoLAN's master merged up to 9e9e0f04d8 (the native macOS interface's library pages, a chroma probe
  removed, the WAV channel order made public; Qt 6.12.1 in the contribs, which the Windows builds use,
  medialibrary 0.15.0 with utf8proc, named channel masks, librist 0.2.21).
- Windows builds with Qt 6.12.1: its tools for the build machine are built once and kept in a CI cache; the
  Live TV add-on no longer crashes VLC as it quits.
- The release notes of a release without the Android app name its version and link its APK: 0.9.7's got the
  line by hand.

## [0.9.7] · 2026-12-11

An update release of the desktop apps (Android stays 0.9.6, the Samsung TV app 0.9.5). Esc and the
mouse's Back button close the queue or the sidebar that lies over a small window, and Esc goes back on an
empty page and after a dialog closes. "Next" in the header goes to the page you came back from. Esc and
F11 leave fullscreen at the first press. A slip on the play bar no longer drags the card under it, and the
time typed in the play bar ends with a press anywhere else. On Linux the .deb, the .rpm and the Flatpak
come with every release, and a copy from a package is offered a release only when it has its package (both
by @dsrsouza). With VideoLAN's work up to 2026-12-10.

### Fixed

- **Linux: the update check of a copy from the .deb, the .rpm or the Flatpak** (#299, thanks @dsrsouza): a
  release is offered only when it has the copy's own package, by its full name (version and architecture),
  and the Live TV package too when that is installed.
- **Small window: a right click beside the open queue** opened a menu over the queue, as if through it
  (discussion #300): the dimmed page takes every mouse button (any click there closes the queue), and the
  sidebar's own menu waits until the queue is closed.
- **Small window: a drag on the dimmed page beside the open queue** picked up the card under it: the dimmed
  page keeps the press, and the queue closes.
- **A slip on the play bar picked up the card under it**: a press on the bar or on one of its buttons that
  moved a little dragged the card or the row hidden under the bar. Only a press on the item itself drags it.
- **Small window: Esc and the mouse's Back button close the open queue or sidebar**: they went back in the
  dimmed page under it, and the queue stayed open.
- **"Next" in the header goes to the page you came back from**: it opened the current page again. The
  mouse's Forward button too.
- **Esc on the play bar keeps "Next"**: going back from there emptied it.
- **Esc goes back after the queue or a dialog closes**: on an empty page and on Network it did nothing until Tab.
- **Esc leaves fullscreen at the first press after a fullscreen video has ended**: it took two.
- **F11 leaves a fullscreen that the video started**: it did nothing there.
- **F11 held a moment too long** went in and out of fullscreen: it acts once.
- **The queue docked back while the sidebar lay open over a small window** was laid over the sidebar: the
  sidebar closes.
- **Play bar: the time being typed ends with a press anywhere else**, on the video too: the field stayed
  open, and the keys went into it.
- **Play bar: the length stays shown while the time is typed.**
- **Play bar, a theme that colours the time**: the running time no longer shows under the time being typed.
- **Play bar: the time being typed stays still**: it moved a pixel as the seconds ran.
- **The sidebar's menu closes with its sidebar**: a window made small left "Edit Sidebar…" open over the page.

### Changed

- **Linux: the .deb, the .rpm and the Flatpak in every release** (#298, thanks @dsrsouza), not only in a full
  one: a copy from a package gets every fix without changing to the AppImage.
- **The Flatpak button of the README and the website follows the version**: it stood at 0.7.0, written by hand.
- The install page checks a download against `SHA256SUMS.txt`: it named two lists that no release has.

### Technical

- Version 0.9.7 started (VLC_REDESIGN_VERSION).
- The changelog's lines for developers are under Technical again: 0.9.6 had them under Changed, and its
  What's new window and release notes showed them. The release check stops an upload that has one elsewhere.
- VideoLAN's master merged up to `901ca6ed24` (2026-12-10, 7 commits): the About window, the Preferences toolbar
  and the album buttons of VLC's own macOS interface, a job of VideoLAN's own CI, and the speaker layout of
  4-channel sound in PSMF files.
- CI, macOS: the build takes GNU's files from the first server that answers (GNU's own, mirrors.kernel.org,
  GNU's redirector); on 12-10 GNU's server did not answer the Intel job.
- CI: the tool tip test waits for a slow first start (70 s; Windows had 10 s, macOS 32 s), and on Windows
  it looks for VLC's own window, not the remote-control console.

## [0.9.6] · 2026-12-10

A full release: every package of every system (the .deb, the .rpm and the Flatpak too), and Android 0.9.6.
On Linux the update check works on openSUSE, a copy from a package is told of a release that has its
package, and the menu shows one application. On Android the tracks panel fits a phone held sideways. The
volume can follow a trackpad pinch (an option, off). Keyboard shortcuts keep working after "Add subtitles
to the library", and Space pauses again after the time was typed. With VideoLAN's work up to 2026-12-10.
The Samsung TV app stays at 0.9.5.

### Added

- **Change the volume with a pinch** (discussion #297): on a trackpad, over the volume control. An option,
  off (Settings > Controls > Mouse).

### Fixed

- **Linux: the update check on openSUSE** (#293): "Couldn't reach GitHub". The packages now find the
  certificate file of a system that keeps it elsewhere than Ubuntu; subtitle search and HTTPS streams too.
- **Linux: a copy from the .deb, the .rpm or the Flatpak** (#293) is told of a release that has its package,
  and its button opens that release's page.
- **Linux: one application in the menu** (#296): the AppImage, the .deb, the .rpm and the Flatpak no longer
  carry VLC's own desktop entries.
- Linux: a copy from the .deb or the .rpm says "Linux package" in a problem report (it said "Built from source").
- Linux: only the program's own Flatpak is called a Flatpak in About and in a problem report.
- **Android: the tracks panel on a phone held sideways** (#295): wider, long names on two lines, clear of its button.
- **Keyboard shortcuts after "Add subtitles to the library"**: opened from the tracks panel, it left them off until a restart.
- **Space after the time was typed, or after the library panel's search was closed**: it pauses again.
- The tracks panel closes when "Add subtitles to the library" opens (it covered the dialog).
- Library: the "+", "..." and Open media buttons of the headers show a tooltip.

### Technical

- Version 0.9.6 started (VLC_REDESIGN_VERSION).
- VideoLAN's master merged up to `13038e68ad` (2026-12-10, 93 commits): a Matroska fix, ProRes and MPEG-4
  parsing, HDR subtitles and ProRes on Apple systems, font matching and the skins2 interface on macOS, the
  interface's QML types declared in their classes.
- No QML warning from a button's tooltip when the size of the interface changes.

## [0.9.5] · 2026-12-07

An update release of every app: the theme editor (17 themes to start from, your own colors, fonts and icons
for any element, shared as text that can only set looks), Customize Player with Undo, a Delete file button,
your own picture for an artist, a thin border around the video and moving the window by its video (options,
off). Live TV is safer on all of them: a playlist from the internet can no longer make an app read the
device's own files. Android 0.9.5 adds a fast-scroll thumb to long drop-down lists. With VideoLAN's latest
fixes.

### Added

- **Customize Player**: a remove button on each control, Undo and Redo (Ctrl+Z, Ctrl+Y), and a dot on
  the palette's items the player already has.
- **Colors** (Settings > General > Appearance): the design's own greys, Slate (a cool blue-grey), or a
  theme of your own.
- **Theme editor**: on the side of VLC's window. Pick any single element and change its colors, size, font or icon.
- **Themes**: 17 to start from (Indigo, the neons), shown live as you edit.
- **Theme code**: the CSS beside the visual side, with completion; a rule's elements light up in VLC.
- **Theme states**: a rule can hold only while an element is hovered, pressed, focused, checked, selected or disabled.
- **Sharing themes**: Copy, Paste, Import, Export; a theme can only set numbers, colors, fonts and icons.
- **A shared theme cannot hide a question**: what VLC asks and the update's notice take its colors, none of its rules.
- **A theme costs nothing at rest**: its rules are matched only where the interface's elements changed.
- **Any accent color**: a tenth accent cell opens a color picker.
- **Delete file on the play bar** (discussion #288): a button you can add in Customize interface. It asks,
  plays the next item and moves the file to the Recycle Bin (the Trash on macOS and Linux).
- **Border around the video** (discussion #285): its width in pixels in Settings, kept or hidden with the controls
  (Settings > Interface > Playback Controls). 1 pixel by default; Hide UI draws the same border.
- **Move the window by dragging the video** (discussion #285): an option, off (Settings > Interface > Window).
- **A picture of your own for an artist** (discussion #290): an option, off (Settings > Library > Metadata & Artwork).
- **Android: a fast-scroll thumb** on long drop-down lists (discussion #269).

### Fixed

- **macOS: the player no longer stops answering the mouse** (#282): a button's tooltip caused it.
- A spacer added in Customize Player can be removed again.
- The library beside the video follows Edit Sidebar: the rows hidden there no longer come back.
- A tooltip in a second window made that window ignore the mouse.
- Hide UI: the video follows the window's size after it was hidden (started in Hide UI, it kept its first size).
- Theme editor: the code lines newly in view are drawn when its panel grows.
- Theme editor: a picture chosen for an icon (a file named @2x too) fills the icon at its full size.
- Delete file: a file another program holds is retried, then the next item plays; the path in the question copies whole.
- Live TV: Jellyfin, Emby, Tvheadend, NextPVR, Channels DVR and HDHomeRun sources show their guide again.
- Subtitle services: a service that needs a key is saved on only with its key, as its switch shows it.
- Android: Live TV: a source given another address no longer shows the channels of the old one.

### Security

- Live TV: a playlist's download follows a redirection to a web address only, and its address stays out of the log.
- Updater: a damaged small update is refused before it is unpacked; on Linux the AppImage replaced is the one running.
- Themes: a PNG icon is checked chunk by chunk; sizes, gaps and scale have limits of their own.
- A subtitle's language code is checked before it becomes part of a file name.
- Themes: no rule reaches the layer VLC's questions are in or puts anything over them; a crash while a theme's
  rules were new is counted even with two VLC windows open.
- Live TV: a guide named by a playlist on this computer opens only a file of this computer, never a server's share.
- Updater: the installer is started only by a path that leads to the very file that was checked.
- Windows: VLC's messages go to the system's debugger output in debug builds only.
- Themes: no rule can stretch the title bar's drag strip over a question, or follow a tooltip into one.
- Android and Samsung TV: Live TV: a playlist from the internet or a server can no longer make the app read
  the device's own files as its guide (on Android, as a channel's logo either).
- Live TV: a guide named after a Windows device (COM1, NUL, "COM3:") is never opened.

### Technical

- Launch tests on every platform: a tool tip is shown inside the interface, and the interface must take
  the mouse as before (`VLC_REDESIGN_TEST_TOOLTIP`, #282).
- Version 0.9.5 started (VLC_REDESIGN_VERSION).
- Translations: Swedish, by a volunteer on Weblate (five texts of the subtitles' display area).
- Translations: the new texts (theme editor, artist pictures, border, window drag, Delete file) in all 72
  languages; Dutch and Estonian by volunteers on Weblate.
- Weblate: 39 texts that read the same in every language (key names, brands) stay out of it.
- VideoLAN's master merged up to `3c535bf7b7` (2026-12-02, 7 commits): the MKV demuxer handles the
  exceptions of its track parsing; zvbi without its GPL-2-only parts.
- Weblate: the catalogs exported against VideoLAN's master as merged here (`3c535bf7b7`).
- VideoLAN's master merged up to `f3db8b2206` (2026-12-02, 1 commit): FFmpeg 9.1 in the contribs.
- VideoLAN's master merged up to `a446f1d592` (2026-12-03, 2 commits): macOS code signing applies the
  entitlements and the hardened runtime to executables only.
- VideoLAN's master merged up to `dbfa2e7382` (2026-12-03, 2 commits): the game music library 0.6.6, a lock
  removed from the Matroska reader's start.
- VideoLAN's master merged up to `046110d848` (2026-12-03, 1 commit): after a seek the decoder shows every
  frame again when frame dropping is off.
- VideoLAN's master merged up to `3526ec09fc` (2026-12-07, 2 commits): a D3D11 texture leak fixed.
- VideoLAN's master merged up to `277d9be723` (2026-12-07, 133 commits): subtitle, DVD and macOS fixes;
  the redesign's controls keep their look.
- VideoLAN's master merged up to `42652fdd24` (2026-12-03, 1 commit): the old macOS preferences do not ask
  for the web interface's password when that interface is not built.
- VideoLAN's master merged up to `18011914ad` (2026-12-03, 21 commits): channel maps as tables, DVD LPCM 3 and
  5 channels with a centre, VideoToolbox 4:2:2 and 4:4:4 output, Liquid Glass for the macOS video title bar.
  Two of its slips fixed here: Android's channel order skipped every second channel; PSP ATRAC3plus 5.1,
  6.1 and 7.1 had one channel too few.
- The release publisher also asks each workflow's own list of runs when GitHub's list by commit
  leaves a run out (it left out the Windows build of the 0.9.4 release commit).
- The design check fails on a QML file that uses another module's type or singleton without its import.
- Linux builds: the package and Flathub downloads of the images and the Flatpak are tried again when they fail (up to four times).

## [0.9.4] · 2026-12-02

An update release of the desktop apps (Android stays 0.9.1, the Samsung TV app 0.9.0): New Window opens
one more window of the player; on macOS a second copy of the app opens, an error inside the app no longer
ends it on Apple silicon, and the player no longer stops answering with the OpenGL video outputs; the
Open Media dialog no longer squeezes its rows; and a translucent sidebar comes as an option. With
VideoLAN's latest fixes.

### Added

- **New Window** (#283): the ⋯ menu (Media on macOS) opens one more window of the player, Ctrl+Shift+N, to play
  a second thing beside the first (an ambient sound with the music). It opens beside the first window, each
  further one a step further, and shares the settings; the library stays with the first window. An update
  asks you to close the other windows first.
- **Android, in its next release: long lists scroll by a thumb you can drag** (discussion #269): on a touch
  screen, a list the system counts as long (the TV catalog's 200 countries) shows a fast-scroll thumb, as the
  desktop's lists got a bar to drag in 0.9.3. With a remote, it moves row by row as before. Ready in the
  Android repository (PR #32); the Android app itself stays 0.9.1 for now.
- **A translucent sidebar, as an option** (discussion #285): Settings > Interface > Window > Translucent
  sidebar, off unless you turn it on. What is behind the window shows through the sidebar, blurred by the
  system, while the window is the active one. The option shows where the system can blur what is behind a
  window (Windows 10 and 11 with transparency effects on and no contrast theme, KDE Plasma).

### Fixed

- **macOS: a second copy of the app opens** (#283): it ended at once, with a crash report, because the play
  queue's recovery file is held by the first copy and the error that says so was not caught there. A second
  copy now simply runs without a queue to recover, as on Windows and Linux.
- **Apple silicon: an error inside the app no longer ends it** (found with #283): on M-series Macs an error
  that the player's own code reports as a C++ exception was not caught, so it closed the player with a crash
  report (the second copy above; a damaged MKV file). The build marked its return addresses as signed
  (AArch64 branch protection), and the search for the code that handles the error stopped there; it no
  longer does.
- **macOS: the player no longer stops answering with the OpenGL video outputs** (#282, to be confirmed by
  its reporter). Two causes were found for the output chosen in the report:
  - The interface told the player's core the size of the video from the main thread, and waited there while
    a video output was opening. The two OpenGL outputs of macOS wait for the main thread while they open, so
    each waited for the other and the window answered nothing any more (seen in the launch test, with the
    report's setting). On macOS the size is now told from a thread of its own.
  - Qt 6.8 keeps a lock around the drawing of a window when macOS asks for a display outside the main
    thread, which an OpenGL output can bring about; from then on the interface is given no turn to draw,
    while it still takes clicks. The lock is now given back, as Qt does from 6.11.3. Each time the window
    comes back the player also looks at that lock, gives it back if it is stuck, and says so in the log.
- **Open Media no longer squeezes its rows** (#284): with "Show more options", ticking "Play another media
  synchronously" added a row to a dialog that kept its height, and everything above was pressed together.
  The dialog now takes the height its content needs each time a part of it is shown or hidden, and gives it
  back; never taller than the screen.

### Technical

- Version 0.9.4 started (VLC_REDESIGN_VERSION).
- VideoLAN's master merged up to `725c70cd13` (2026-12-02, 33 commits): bearer tokens for HTTP (the keystore,
  libvlc), an endless loop on an unterminated quoted string in an HTTP header fixed, a type for the audio
  channel masks, FreeType 2.15.0, iconv 1.19.1, FriBidi 1.0.18. Our channel mixer (its matrix) kept, with
  their type.
- Translations: "New Window", its shortcut and the two texts of the translucent sidebar in the 72 languages,
  with each catalog's own words for window and sidebar; the template.
- macOS launch test: a second copy started while the first runs must stay open beside it (the executable, and
  `open -n -a` as New Window starts it), and an update is not swapped in under a copy that still runs.
- macOS update: not swapped in while one more window of the app still runs from the bundle (taken the next
  time).
- Launch tests on Windows (x64 and ARM64), Linux and macOS: the interface throws an exception at its start
  and must catch it.
- macOS launch test: the display lock fix is in place and no run finds the lock stuck; notes of what happens
  when the interface is asked to display outside the main thread and of what the OpenGL output does when the
  app is hidden and shown (the test machines have no OpenGL, and the made-up display does not reach Qt's view
  there: the lock's give-back itself is not exercised by the tests); `ps` shows a program in a folder named in
  another alphabet (the update's check for a running copy reads it). The macOS build refuses a build folder
  that was configured with branch protection.
- Every copy of the program holds a place (a lock file per user and per installation): the step of a window
  opened beside the first, and what tells an update that other windows are open.
- Translation: "Close the other VLC windows first, then update." in the 72 languages.
- Each of these changes was reviewed on its own before it went in; what the reviews found is fixed here: the
  Open Media dialog grew twice and never shrank back, New Window did nothing on Linux with "one instance" on
  and started a copy at every key repeat, the sidebar option changed a corner of the default look, the macOS
  update's check for a running copy never fired, a third window opened exactly over the second, an update
  with a second window open closed the first and changed nothing.
- Weblate: the catalogs exported against VideoLAN's master as merged here (`725c70cd13`).

## [0.9.3] · 2026-11-30

An update release of the desktop apps (Android stays 0.9.1, the Samsung TV app 0.9.0): the TV catalog's
Language and Country lists have a search field, long drop-down lists scroll by a bar you can drag (with a
touchpad too), Settings pages open without a pause, and no thin line at the video's left in a maximized
window. With VideoLAN's latest fixes.

### Added

- **Search in the TV catalog's Language and Country lists** (discussion #269): type part of a name, the list keeps
  the ones that hold it; Enter takes the first, the arrows go down the list.

### Fixed

- **No grey line at the left of the video in a maximized window** (#277): at a display scale of 125 % or 175 %
  the video started half a pixel into the screen; once Windows showed it on a hardware plane (a maximized
  window) that half pixel was rounded away and a 1 px line of the window showed beside it (never in a
  screenshot). The video is now placed on whole pixels, over every pixel of its area.
- **Long drop-down lists scroll by their bar** (discussion #269): the bar only showed where the list was, so a
  touchpad without a wheel could not drag it. It is now a bar to hold and drag, wider under the pointer.
- **Settings pages open without a pause**: the first visit to a long page (Subtitles) held the window half a
  second while all its rows were made; the rows below the first screen now come a moment later.

### Technical

- Version 0.9.3 started (VLC_REDESIGN_VERSION).
- VideoLAN's master merged up to `e5aa327883` (2026-11-30, 29 commits): the audio channel mixers and filters
  refuse channel layouts they cannot map (reads past their tables), Android's MediaCodec gets AV1 and a
  hardware-only decoder, and the Apple video output draws subtitles in picture in picture.
- CI: bsdiff4 1.4.4 (its 136 hashes are PyPI's) and SignPath's signing action 3.2 (the commit of its tag), from
  Dependabot #274 and #275.
- CI: the Linux builds read the Ubuntu archive from Azure's mirror, the cloud of the runners: archive.ubuntu.com and
  security.ubuntu.com were out of reach on 2026-11-30 and three x86_64 builds stopped at `apt-get update` (the
  images, the Flatpak's container and the runner's own apt; arm64 reads ports.ubuntu.com, as before).
- Weblate: the catalogs exported against VideoLAN's master merged in 0.9.1 (`c5d6cdb85e`): its new texts of the
  subtitle area take the place of the old ones.

## [0.9.2] · 2026-11-30

An update release of the desktop apps (Android stays 0.9.1, the Samsung TV app 0.9.0): Update All in Live TV
no longer closes the app, and the app no longer freezes when a TV guide comes, when Settings opens or when
you leave the Network page.

### Fixed

- **Live TV no longer freezes the app when a guide comes**: adding or updating a source with a large guide held
  the window for up to two seconds; the guide's rows now take their shows a few at a time and keep what didn't
  change.
- **Update All in Live TV no longer closes the app**: many secure downloads starting at once could crash it
  (a race in VLC's TLS code when a connection had just been opened).
- **Leaving the Network page no longer holds the window**: up to a second while the network discovery stopped;
  it now stops in the background.
- **Settings opens at once**: the lists some options get from VLC's plugins (each loaded to be asked) held the
  window a second and a half the first time; they now come in the background.

### Technical

- Version 0.9.2 started (VLC_REDESIGN_VERSION).
- Live TV: a download's progress reaches the interface four times a second at most (each update made every view of
  the sources be worked out again); the guide's rows wait for an update's guides to settle (one after the other,
  seven for a large playlist) before they ask for their shows again.

## [0.9.1] · 2026-11-29

An update release: the Live TV catalog's language, country and category are picked from a list, VideoLAN's own
fix for pause, seek and play takes the place of ours, and the Android app is in step with VideoLAN's latest
VLC for Android again (shuffle can no longer freeze it, and the repeat mode you choose is the one kept). The
Samsung TV app stays 0.9.0.

### Changed

- **Live TV catalog: Language, Country and Category are lists**: one click picks a value, with names in place of
  codes and yours at the top; before, each click moved one value on, with no way back
  ([#269](https://github.com/KuchiSofts/vlc-redesign/discussions/269), thanks @Dipen425).

### Fixed

- **Android: shuffle can no longer freeze the app** (a fix from VideoLAN).
- **Android: the repeat mode you choose is the one remembered**: it could keep the one before (a fix from
  VideoLAN).

### Technical

- Version 0.9.1 started (VLC_REDESIGN_VERSION).
- Android: VideoLAN's vlc-android master merged up to `17fbcc953` (2026-11-26, 44 commits): their playlist code
  split into smaller parts, with fixes for shuffle, repeat and queue edge cases, and the build moved to Kotlin
  scripts. Our playback, casting, Live TV and history changes moved with the code they touch.
- VideoLAN's master merged up to `c5d6cdb85e` (2026-11-29, 32 commits): their fix of the clock across pause, seek
  and play, the same bug as our fixes of 10-22: their code takes the place of ours where both do the same; our rate
  points (a new speed heard when its sound plays) stay. Subtitles can be kept inside a cropped video.

## [0.9.0] · 2026-11-28

A release of every app (desktop, Android, Samsung TV) after a long bug hunt: Live TV, casting, online subtitles and
updates were gone through for anything a playlist, a TV or a server could abuse, and Windows updates now survive a
power cut. The light theme's lists are readable again and the start-up busy cursor is gone (thanks @yamtartunga).

### Fixed

- **Live TV playlists can no longer write files on your computer**: a provider's stream options are only the safe
  ones, and the guides it names come only from web addresses.
- **Live TV texts from a provider are plain text**: a guide's description can no longer load an image from the web.
- **Live TV channel switching no longer waits** behind logos from a server that doesn't answer.
- **The TV banner's programme browsing** follows the programme on air, and works once the guide arrives.
- **Live TV reasons in your language**: a refused sign-in, no channels or no guide yet.
- **Subtitles in your language** when several subtitle files sit beside a video.
- **Add Subtitles**: a file name with < and > in it shows as it is.
- **Light theme lists**: the chosen item in Settings' lists, the equalizer and the video options is readable again
  ([#266](https://github.com/KuchiSofts/vlc-redesign/issues/266)).
- **Casting is safer**: a TV's name can no longer change what VLC does with the stream, and the firewall rule it asks
  for opens only the casting ports, to your own network.
- **Updates are always checked against their signature**, and the Windows update helper never follows a folder link.
- **Online subtitles are safer**: a crafted release name can't hang a search, a service's text can't load images,
  and a sign-in is never sent on to another server.
- **A subtitle named like a Windows device** ("Aux.Some.Film…") is saved, and a readme in an archive no longer wins over the
  real subtitle.
- **Settings' equalizer** follows the light theme and your accent colour.
- **No more busy cursor at start (Windows)**, nor for five seconds at each song with waveforms on
  ([#266](https://github.com/KuchiSofts/vlc-redesign/issues/266)).
- **Lighter start on Windows**: one graphics device instead of two at each start, and the graphics choice found
  last time is used for the window again.
- **Windows updates survive a power cut** in the middle, and an update missing a file is never half applied.
- **A cast paused for over an hour** keeps going on Samsung TVs.
- **Android: adding a subtitle from a link** no longer closes the app on Android 5 and 6.
- **Android: Live TV** takes only the stream options a playlist really needs.
- **Android: Check for updates** only ever opens this project's release page.
- **Android: older phones** show the TV welcome screen and the library's headings as designed.
- **Samsung TV: long songs** no longer use up the TV's memory for their waveform.
- **Samsung TV: a video opening when you press Home** no longer plays behind the TV's menu.
- **Samsung TV: the queue** keeps the page you played from when you sort it or remove a song.
- **Samsung TV: a subtitle linked in Add subtitles** is used again when the video opens.
- **Samsung TV: a smoother start**: the first presses no longer wait for the Live TV guide.

### Technical

- Version 0.9.0 started (VLC_REDESIGN_VERSION).
- VideoLAN's master merged at a75e766d82 (14 commits: channel maps, ARIB subtitles in MKV, VideoToolbox, the
  main source's origin before external subtitles); input.c keeps the slaves following the demux that reads.
- The summary of 0.8.9 is the one of its release page, written for people.

## [0.8.9] · 2026-11-27

This update is for the desktop apps (Android stays at 0.8.8 and the Samsung TV app at 0.8.6). It brings
twenty-two changes from a contributor, all reviewed and a few polished: VLC now shows up in the Windows media
controls and follows Windows contrast themes, holding for 2× speed lets go when you do, the Folders page and the
TV Guide work with the keyboard, and the Play Queue, Add Subtitle File, the history filter and small windows got
fixes.

### Added

- **Windows media controls**: VLC is in the media flyout and on the lock screen, and the media keys reach it in
  the background.
- **Windows contrast themes**: the main interface and the dialogs follow the contrast palette live.
- **Folders and the TV Guide with the keyboard**: the arrows, Enter and the Menu key work on their cards and
  programmes.
- **The control bar's time with the keyboard**: Tab reaches it, and a time past the end stays in the box to fix.

### Changed

- **Holding for 2× speed is temporary**: release, another video, Stop or Quit bring back the speed from before.
- **Open with on macOS** replaces the queue when "Add to the playlist" is off, as on Windows.
- **Subtitle services that say "too many requests"** are left alone until they are ready again (an hour at most).
- **Faster start and smoother grids**: popups and the Home rows out of sight are made later, grid cards before
  they scroll in, and hidden controls no longer follow every tick.

### Fixed

- **Play Queue with a filter or a multiple selection**: Remove, the menu and drag and drop act on the right items.
- **Add Subtitle File** no longer attaches the file to the next video.
- **"Never remember items matching"** also applies to files opened from Explorer.
- **Linux: queue entries on an unmounted volume** are no longer removed as deleted.
- **Effects opened before a video** preview once one starts.
- **Settings at 150–175 %**: the shortcut fields and the equalizer's outer bands fit.
- **Mini player in small windows** stays below the top bar.
- **Controls with a panel open** stay up after going fullscreen.
- **Browse Back** keeps the row picked while a slow folder loads.

### Technical

- Version 0.8.9 started (VLC_REDESIGN_VERSION).
- The macOS update test checks that the installed copy was replaced (its program file a new one), not only its
  version: on main after a release the build is the latest version from the start, and the test passed before the
  update had happened.

## [0.8.8] · 2026-11-26

An update release of the desktop apps and the Android app (the Samsung TV app stays 0.8.6): the Android player
on a phone held sideways blends its controls into the video, and the macOS build now proves the update of an
installed copy through the app itself.

### Changed

- **Android: on a phone held sideways, the controls blend into the video**: two slimmer rows, a thin seek bar,
  and a dark fade in place of the solid bar ([#213](https://github.com/KuchiSofts/vlc-redesign/issues/213)).

### Technical

- Version 0.8.8 started (VLC_REDESIGN_VERSION).
- VideoLAN's master merged up to `562a3049df` (2026-10-27 to 11-03, 6 commits): DVD menus keep the clock on
  seamless cell changes, CD+G pictures, a decoder test driver.
- The macOS build checks the update of an installed copy through the app itself: a build that takes itself for
  an older version updates to the latest release with its own updater, helper and restart
  ([#117](https://github.com/KuchiSofts/vlc-redesign/issues/117)). Two test switches of the updater
  (`VLC_REDESIGN_UPDATE_TEST_AS`, `VLC_REDESIGN_UPDATE_TEST_AUTO`) make it run without a click; the
  workflow's token goes with its requests to GitHub's API (the CI machines' shared addresses reach the anonymous limit).

## [0.8.7] · 2026-11-26

An update release of the desktop apps and the Android app (the Samsung TV app stays 0.8.6): the page the library
opens on can be chosen, the mini player's queue scrolls with a bar, six more changes from a contributor, the
follow-ups of three of 0.8.6's, and VideoLAN's latest changes on both.

### Added

- **Start page**: Settings › General › Startup chooses the page the library opens on: Home, Videos, Music,
  Folders, Network, TV, Playlists or Recent ([#258](https://github.com/KuchiSofts/vlc-redesign/issues/258)).

### Fixed

- **The mini player's queue, Bookmarks and Chapters** have the library's scroll bar, shown while they scroll
  ([#259](https://github.com/KuchiSofts/vlc-redesign/issues/259)).
- **Home search with no matches**: "No results" shows, and the search field keeps the keyboard while you type.
- **Export Playlist**: a playlist with no files is exported as an empty playlist.
- **Default Preset in Effects** also removes a crop chosen in the Video menu.
- **Reset all settings**: the default accent comes back at once.
- **A subtitle link that answers with a web page** is no longer saved as a subtitle.
- **The built-in file browser setting** takes effect the next time Open Multiple Files opens.
- **Discard changes in Settings** no longer saves the subtitle forms' defaults.
- **Discover › Services**: the home button of a service's folders goes to the service again.

- **Android: the first subtitles** no longer wait long for the fonts.

### Technical

- Six more pull requests by the same contributor (#249, #250, #252 to #255), each read in full; three reuse texts
  that are already translated (#252, #254, #255), and #250's one new text is in 72 languages.
- The ten pull requests of 0.8.6, rebased by their author after the release: seven are the same change (recorded
  in the history as they are), three bring a follow-up each (#238, #241, #246).
- `po/POTFILES.in` lists `medialibrary/medialib.cpp`: its texts were never in the template.
- VideoLAN's master merged up to `c584554672` (2026-11-20, 11 commits): a colour context is inherited across
  popups and windows. This interface's own dialogs, tracks menu, search box and floating Play Queue keep theirs.
- Android: VideoLAN's vlc-android master merged up to `6f06739a8` (2026-11-25, 18 commits): the fonts cache,
  the playback service followed only while the app is in front, libvlc 3.7.8. The media library stays our
  0.13.24-rd1 (VideoLAN's 0.13.25 is the same library).

## [0.8.6] · 2026-11-26

An update release of every app: ten more changes from a contributor (Browse, the equalizer, subtitle
settings, saved queues), and what a review of the Android app and the Samsung TV app as a whole found.

### Fixed

- **Save play queue**: a file that cannot be created no longer crashes, and a failed save says so.
- **Media Library folders (classic settings)**: Reload rescans the folder, also after another one was removed.
- **Services**: the address bar shows the service and the folders above again, and they can be clicked.
- **Recent**: a new video thumbnail appears without reloading the page.
- **Browse**: Back returns to the folder you had opened.
- **Browse sort**: ascending File size and File modified start with the smallest and the oldest.
- **Add subtitles to the library**: closing it cancels the request in flight.
- **Settings › Discard changes**: a subtitle language or service change is no longer saved.
- **Effects › Audio**: Cancel removes a previewed compressor also when a negative preamp is saved.
- **Equalizer preset from Settings**: it loads at the next start.

- **Android: a lyrics file with a bad offset** no longer closes the app when its song plays.
- **Android: Folders**: a folder of more than 2,000 files is listed and played in full, and Back works after its
  drive is taken out.
- **Android: Export playlist** writes its file also when the phone is turned while the save dialog is open.
- **Android TV**: Back leaves the app with Home hidden, and Left in a Home row goes one card back.
- **Android: Check for updates** finds the newest app file after many desktop-only releases.

- **Samsung TV: closing the player** returns the focus to the item it was opened from, and Back to a folder to
  the row you left.
- **Samsung TV: Remove** in the Queue and Bookmarks tabs removes the row you choose.
- **Samsung TV: quick presses of Fast Forward and Rewind** add up.
- **Samsung TV: Repeat all** works with one item and with "autoplay next" off.
- **Samsung TV: a playlist named in Open Network Stream** is kept.
- **Samsung TV: mute and the volume shown** follow the TV, and the TV's screen saver is allowed again while a
  video is paused.
- **Samsung TV: a channel** stops when the app is hidden and comes back with it.

### Technical

- Ten pull requests by a contributor (#236, #238 to #244, #246, #247), each read in full, then read together
  by a reviewer before the release, with two small fixes of ours: a page restored by its row number (the
  services' pages) waits for its rows, and the equalizer preamp that was saved stays the one applied when a
  preset is loaded at the start.
- One new text ("The playlist could not be exported to %1.") in 72 languages, each from the language's own
  wording of the sister text that ends with the reason.
- VideoLAN's master merged up to `3d86ce421d` (2026-11-26, 10 commits): their update button in the side pane and
  its badge (this interface keeps its own side pane and its own update), button colours of the GTK and system
  palette theme providers.
- Android: the app beyond the player read as a whole by a reviewer (the update check, Folders, the TV window,
  lyrics, playlist export): nine findings fixed. The update check takes only addresses of the project's own
  release files and reads up to three pages; the Folders page takes its two layout listeners off the window
  again (every visit kept the page alive). Unit tests for the update check and the lyrics reader.
- Samsung TV: the app read as a whole by a reviewer (everything but the deleted-file flow): ten findings fixed,
  among them the `tv.audio` privilege the volume control needs and the no-answer timeout running again after a
  network retry. `tools/tvplayer.js` runs seventeen checks of them in the local preview; the focus, the queue's
  Remove and the screen saver were also run on a 2017 TV.

## [0.8.5] · 2026-11-26

An update release of the desktop apps and the Android app (the Samsung TV app stays 0.8.4): forty-four changes
from a contributor, most of them for the keyboard, screen readers and the small faults of windows, the tray and
the older dialogs, the floating Play Queue redrawn as the design's queue card, and the Android player after
a review of 0.8.4's change for phones held sideways.

### Added

- **Library search with / or Ctrl+K**: the search of the page shown opens.
- **Sidebar with the keyboard**: Enter opens the highlighted page, pin or Add item.
- **Pane edges with the keyboard**: Tab reaches the edge of the sidebar, the play queue and the artists pane, and
  the arrows resize it.
- **About with the keyboard**: Tab reaches its links, Enter opens them.
- **Decimal comma in Settings**: "0,5" is accepted in the languages that write it so.

### Changed

- **Floating Play Queue**: it is the design's queue card (Queue, Bookmarks, Chapters) in a window of the main
  window's style, and it opens beside the window inside the screen, on the other side when there is no room.
- **A file opened from Explorer while nothing plays (Windows)** plays, also with "Add to the playlist".
- **Setup and "close to system tray" (Windows)**: setup asks a running copy to quit for real, so it saves its
  settings, window position and queue.
- **A file opened from Explorer**: the library's rescan waits 10 seconds.
- **Faster start**: the Inter font is read once.

### Fixed

- **Video information**: the Audio track column shows the audio track.
- **Play media key (Windows)**: it resumes a paused media.
- **Play button with the keyboard**: Enter or Space starts a stopped queue.
- **Compact Library search**: the app's shortcuts wait while you type.
- **Music › Tracks**: Play All and Shuffle no longer freeze a large library.
- **Subtitle services**: a late sign-in answer no longer erases the saved logins.
- **Light theme**: the ON word of the toggles reads clearly, and Increase text contrast reaches the Compact Library.
- **Effects with the keyboard**: the focused tab and section are framed.
- **Subtitles while casting a video**: the Tracks popup keeps its Subtitles tab.
- **Right-to-left languages**: the texts left in English keep their punctuation in place when the direction changes.
- **Taskbar buttons (Windows)**: rebuilt cleanly after Explorer restarts; Play is greyed with an empty queue.
- **A file opened while VLC starts** can no longer crash it.
- **Screen readers**: the chosen theme, accent colour and Settings page are announced, and the sliders give
  their range.

- **A-B Loop**: the button is off on playback that cannot seek, and no longer sticks on A.
- **Advanced preferences**: the search stays when "Only show current" is switched.
- **Messages**: new lines no longer copy the selection to the clipboard, and the filter treats new and old lines
  alike.
- **Bookmarks**: Create at the same position keeps the bookmark's name.
- **Add to Playlist**: an existing playlist can be chosen with the keyboard.
- **Open Disc**: Blu-ray menus are no longer forced off.
- **Continue Watching**: a card that timed out does not come back, and after Stop then Play it is offered again.
- **Tray**: restoring keeps the window maximized, and the menu offers Show after closing to the tray.
- **Window position**: kept on its monitor after the displays were rearranged; a monitor unplugged in fullscreen
  is no longer used on the way out.
- **Exit Fullscreen** in the title bar always leaves fullscreen.
- **Clear history** in Settings › Privacy finishes also when you leave the page at once.
- **Pause when minimized**: restoring the window resumes only the video VLC paused itself.
- **Convert / Save**: a raw dump asks before it overwrites a file.
- **Saved playlists**: Remove, Move and Add files wait while the list is filtered by a search.
- **Media Information**: after the queue is cleared, Save Metadata can no longer write empty tags to the last
  file.

- **Android: Customize Player's Landscape layout on a phone held sideways** is shown again, on the row under the
  seek bar.
- **Android: turning the phone with the controls up** keeps the top bar's buttons.
- **Android: subtitles drawn into the picture** stay above the controls of a phone held sideways.
- **Android: Bookmarks opened before the controls were ever shown** no longer close the app.

### Technical

- Forty-four pull requests by a contributor (#177 to #186, #193 to #203, #205, #206, #208, #209, #214 to #216,
  #218, #220 to #234), each read in full, the fault looked for in 0.8.4 and the change shown before and after where it can be
  seen, with our fixes on seven of them: the shortcuts come back whenever the Compact Library's search loses the
  keyboard (#180), Enter on Add item and one focus rule for pins and pages (#184), the Compact Library's rows as
  listed exceptions of the light map (#202), a translation again on every direction change (#206), setup still
  closing the copies of every Windows session (#209), Convert and Stream starting a Blu-ray without menus (#228),
  and a double click in place of "activated" in Add to Playlist (#229).
- The "continue watching" action checks that there is a media to go back to (it could be asked after Stop).
- The 0.8.5 branch read as a whole by reviewers before the release: the floating Play Queue (Escape, Close
  above the resize grips, resizing where the system does not do it), the time editor giving the shortcuts
  back, the boss key's pause kept apart from "pause when minimized", the A-B button able to clear a loop.
- Android: a 600 dp tablet held sideways is not taken for a phone; the top bar's fade is measured on the
  warning when a file has no title.

## [0.8.4] · 2026-11-26

An update release of every app: nine changes from a contributor (the music seek bar, folders, Live TV,
playlists, the update), a waveform that is there at once, music folders that keep their order, the remote
reaching every part of the Android TV app, and the "deleted or moved" message put right on the Samsung TV.

### Added

- **Music seek bar: the waveform is there at once**: a song heard before keeps its waveform between runs, and the
  next song's is prepared while this one plays.
- **Saving queue items with playback options** offers an M3U playlist so settings like start and stop times are kept.
  Items without options of your own are added as before.

### Changed

- **Music folders keep their order**: a song you played no longer moves to the end of its folder's list, in the
  player's library panel and on the Folders page.
- **Music seek bar**: drawing the waveform takes less work, and songs are analyzed one at a time so playback has priority.
- **Smoother browsing in large folders** when searching or changing the sort order.
- **Live TV with large channel lists**: programme updates refresh only the rows and fields that changed.
- **Long queues**: the total length is updated as items come and go, without adding it all again.
- VLC opens without waiting for old update files to be cleaned up.

### Fixed

- **The update card lists what concerns your system**: lines about the other apps (Samsung TV, Android, another
  operating system) are left out, as in What's new, and a long line is no longer cut in the middle.
- **Updates you start**: a failed download now shows its error with Retry, and the download stays in view after the banner was closed.
- **Channel up/down**: quick presses each move one channel, even before the previous channel answered.
- **Add subtitles to a playlist**: the dialog is centred on the window and no longer squeezed into the page.
- **Linux: sound on Fedora and other systems with a newer PipeWire**: the app uses the system's PipeWire
  library, its own copy only where there is none ([#207](https://github.com/KuchiSofts/vlc-redesign/issues/207)).
- **A second VLC window no longer closes when Settings › Library is opened** ([#211](https://github.com/KuchiSofts/vlc-redesign/issues/211)).
- **Android: the player on a phone held sideways**: the seek bar on a row of its own, and a slim top bar that
  fades into the video ([#213](https://github.com/KuchiSofts/vlc-redesign/issues/213)).
- **macOS: an update that takes too long stops cleanly**: its disk image is released and no partial copy stays.
- **Android TV: Play all is offered only where there is something to play**.
- **Android TV: the Network page's Favorites are reached with Up from Storages**, and a folder row is one stop.
- **Android TV: the focus returns to the file you played**, also far down a long list.
- **Android TV: Up from a page reaches the nearest button of the header** instead of the search box.
- **Samsung TV: Back closes the player from the "deleted or moved" message**; a file that is there but can't be
  read is no longer called deleted.
- **Samsung TV: Shuffle goes on correctly after a deleted file**, and a failure while the player is behind the
  library brings it back with its message.

### Technical

- Version 0.8.4 started (VLC_REDESIGN_VERSION).
- The updater's clean-ups never go through a link or a Windows junction (QDir::removeRecursively() follows one).
- A saved playlist file: a title, an artist or an option with a line break in it no longer writes lines of its own.
- A song without a cover is a debug line in the log, no longer a warning of Qt at each picture.
- VideoLAN's latest changes merged (0741280a41, 14 more commits: the interface's QML types are registered at
  build time).
  Their Makefile rules were carried into the split build files and checked line by line.
  Then 865394f5d5 (4 more: FLAC channel mapping).
- A review of 0.8.3's own changes and of the contributed ones: the cleanup of old update files never follows a
  link, the waveform's Windows code includes config.h first (ARM64), a folder's rows are moved only up to 1000
  rows, the M3U writer leaves out empty options and any with a line break.

## [0.8.3] · 2026-11-25

An update release of every app: macOS updates install from inside the app, the speaker button brings the
sound back, eleven fixes from a contributor (Live TV, folders, the audio output, lyrics), a scroll bar in the
player's library panel, and on Android TV every folder of a list within reach of the remote.

### Added

- **A scroll bar in the player's library panel** ([#143](https://github.com/KuchiSofts/vlc-redesign/discussions/143)), as on the library pages.
- **Samsung TV: the queue into a playlist** from the queue panel ([#135](https://github.com/KuchiSofts/vlc-redesign/issues/135)).
- **Android TV: Play all in the menu of a folder** ([#132](https://github.com/KuchiSofts/vlc-redesign/discussions/132)).

### Fixed

- **macOS: in-app updates install** instead of stopping after minutes on "Preparing the update"
  ([#117](https://github.com/KuchiSofts/vlc-redesign/issues/117)).
- **macOS: the waveform seek bar appears** instead of "Waveform analysis did not complete" after a minute.
- **Unmuting brings sound back at the previous volume**, even after restarting the player
  ([#145](https://github.com/KuchiSofts/vlc-redesign/issues/145)).
- **TV guide keeps its place when you resize the window**.
- **Deleting from the library uses the file you picked**, even if a scan rearranges the list while you confirm.
- **Folder breadcrumbs work on Windows network shares** in the library and the player's library panel.
- **Resync refreshes the open folder** so added, renamed, or removed files show up correctly without leaving the page.
- **TV guide shows corrected programme titles after a refresh**, even when the guide is already open.
- **TV searches by channel number** update when a source changes its channel numbers.
- **The current audio output device stays selected** when you switch Settings pages and close Settings.
- **Audio Settings can select either output device when two have the same name.**
- **Opening or skipping songs on slow drives keeps the player responsive** while it looks for lyrics beside the file.
- **Live TV keeps your latest selection** when a channel you picked earlier takes longer to open.
- **Samsung TV: a deleted or moved file leaves the queue and the history**, with one message.
- **Android TV: every folder and file of a folder list can be reached with the remote**: only the first
  column could.
- **Android TV: a folder list keeps the focus** after playback or a jump along the path.
- **Android: the Videos page no longer keeps drawing itself while nothing moves**: less battery used.

### Technical

- macOS: VLC blocks SIGCHLD in all its threads, so Qt never saw a program it started end. One thread of the
  Qt interface now takes that signal; the update's helper runs through `vlc_spawn()` and `waitpid()`, its
  signals unblocked (inherited, a blocked SIGTERM made every step of the helper wait out its two minutes).
- Version 0.8.3 started (VLC_REDESIGN_VERSION).
- VideoLAN's latest changes merged (d3f8b7afff): AV1 on VideoToolbox with HDR metadata and closed captions,
  dav1d 1.5.5, HTTP/2 and Chromecast fixes, the fading edges of the lists.
- Translations from Weblate: Slovak; the example addresses of Swedish and Brazilian Portuguese keep the
  reserved example.com.
- The release tooling's bsdiff4 1.4.3 and the SignPath signing action 3.1 (Dependabot #141, #142; their hashes and
  commit checked against PyPI and SignPath's own tag).

## [0.8.2] · 2026-11-23

An update release of every app: Repeat and Shuffle take effect at once, Folders in the player's library
panel, a full check of the macOS version (its audio errors, a faster start, the plugin cache kept), readable
dialogs on Android and the song's cover on Samsung TVs.

### Added

- **Folders in the player's library panel** ([#139](https://github.com/KuchiSofts/vlc-redesign/issues/139)), as in the sidebar.

### Fixed

- **Repeat and Shuffle take effect at once** ([#138](https://github.com/KuchiSofts/vlc-redesign/issues/138)): the next song followed the old mode.
- **macOS: no audio errors in the log** each time a device comes or goes, a faster start, and the app's signature kept intact.
- **Android: dialogs readable in the light theme**: their lists and messages were grey on grey.
- **Samsung TV: the song's cover in the music view** (it showed none), the texts over it readable.

### Technical

- Version 0.8.2 started (VLC_REDESIGN_VERSION).
- VideoLAN's latest changes merged (5589a060d4): yt-dlp (adaptive formats, the original audio language,
  the preferred resolution), HLS alternative renditions, a video converter use-after-free.

## [0.8.1] · 2026-11-23

An update release: a deleted or moved file leaves the queue and the history, the queue goes into a playlist
from its menu, Android sorts its folders and plays them all, and macOS updates from a zip of the app.
Windows, ARM64, Linux, macOS and Android; the Samsung TV app stays 0.8.0.

### Added

- **The queue into a playlist** ([#135](https://github.com/KuchiSofts/vlc-redesign/issues/135)): *Add queue to playlist* in the queue's menu, *Add to playlist* for the selected items.
- **Android: sort and Play all in Folders** ([#132](https://github.com/KuchiSofts/vlc-redesign/discussions/132)): by name, recently added, modified or length, both ways; Play all with or without subfolders.
- **Android: *Sort by…* in the menu** of the Videos and Music lists.

### Fixed

- **macOS: the update needs no disk image** ([#117](https://github.com/KuchiSofts/vlc-redesign/issues/117)): from 0.8.1 on the app updates from a zip of itself.
- **A deleted or moved file no longer fails again and again**: it leaves the queue, Continue Watching and Recent,
  the library reads its folder again, and one message says it was deleted or moved (desktop and Android).

### Technical

- Version 0.8.1 started (VLC_REDESIGN_VERSION).
- The wiki's About clip recorded again on the released 0.8.0.
- The Samsung TV app's 0.8.0 joined the 0.8.0 release after its run on a real TV.
- macOS builds download the build tools from GNU's own server: the random mirror of
  ftpmirror.gnu.org with an expired certificate failed two macOS x86_64 builds.

## [0.8.0] · 2026-11-23

A full release, every package: a check of every app, a Folders tab on Android, Play all and Shuffle on Tracks,
the window buttons in full screen, fixes to the TV guide, the subtitles and the accent colour, sharper clips in the
README, and VideoLAN's latest changes. Windows, ARM64, Linux, macOS and Android; the Samsung TV app follows.

### Added

- **Android: a Folders tab in Videos and Music** ([#132](https://github.com/KuchiSofts/vlc-redesign/discussions/132)): folder by folder, only the folders that hold media.
- **Play all and Shuffle on the Tracks page**, and Shuffle in the player sidebar's menus of albums, artists, playlists and folders ([#130](https://github.com/KuchiSofts/vlc-redesign/discussions/130)).
- **Android TV: the keyboard shortcuts list is one stop** of the remote that scrolls, not 37 rows that did nothing.

### Fixed

- **Cancel in Effects leaves the video alone**: it showed "Crop: Default" over the picture although the crop was never changed.
- **TV guide updates at once**: after Update the grid stayed on "No guide" until you left the tab.
- **TV guide says Today in the evening**: from 23:15 it read "Tomorrow" over tonight's shows (desktop, Android and the Samsung TV app).
- **Full screen has the window buttons too**: minimize, exit full screen (lit, in place of maximize) and close, at the top right of the bar.
- **No invisible Close at the top right**: with the bar hidden (full screen) or gone, Windows still found the window buttons there, and a click in that corner could close the player.
- **The accent colour reaches every part of the library** ([#131](https://github.com/KuchiSofts/vlc-redesign/issues/131)): an artist's Play all, an album's Play and the play icon over a cover stayed orange.
- **Ctrl+0 resets the subtitle size again**: the shortcut of the tenth recent media took the key first (and did nothing with fewer than ten).
- **Play all and Add all to queue work in the player panel** for an album, an artist, a genre or a playlist: they added nothing (the place kept a reference to a row of the list it came from).
- **The player's messages keep their size when the subtitles are made larger**: at 300 % a "Subtitle position" message covered the picture.
- **The next subtitle line no longer goes missing after a track switch** (V, the tracks panel): a subtitle file beside the video is read again from what plays, so the line on screen also changes language.
- **No more short freeze about 20 s after a video starts** (0.5 to 4.6 s, desktop and Android): the search for cast devices was closed on the interface's thread.
- **The player panel's menus open under their button**, from the keyboard too: they opened wherever the mouse pointer was.
- **A click on a folder of the Network page** no longer stops halfway: the grid had not made the folder's item yet.
- **The player's library panel keeps its buttons inside** with a long address (… › Artists › an artist): the last one was cut at the edge.
- **Interface languages in the order of their names**, in Settings and the welcome, as on Android: Greek stood after British English.
- **Android TV: the remote stays on the colour, theme or contrast you changed** in Settings: it jumped to the top of the page.
- **Translations: 24 texts that said the opposite** (a backwards jump that read "forward" in Hebrew, Page Up as "down" in Kazakh …) in 12 languages.

### Technical

- VideoLAN's master merged up to `391a3bf873` (2026-11-20, 2 commits): libsmb2 7.0.0 in the contribs and the SMB
  module's support for it.
- Android: VideoLAN's vlc-android master merged up to `2066508dd` (2026-11-19, 18 commits): Remote Access pinned to 0.28.0.
- The README's clips recorded again on 0.8.0: animated WebP, sharper and lighter than the GIFs, a 1080p MP4 behind each.
- The release check reads the Discussions and the Android app's issues too.

## [0.7.8] · 2026-11-22

An update release of fixes found in a sweep of every page: the queue panel keeps its width, the queue's
total length is right, Home in the player's library panel no longer says it is empty, and a library page
loads fully after Stop. Windows, Linux and macOS; Android stays 0.7.5 and the Samsung TV app 0.6.8.

### Fixed

- **The queue panel keeps its width** when the queue empties or fills: its edge moved by about 15 pixels.
- **The queue's total length is right** when a media's length is read after it was added: it read "1 item - -1 ms".
- **Home in the player's library panel** no longer says *Nothing here yet.* and "0 items" over what it shows.
- **Back from the player, the library page loads fully**: a saved state of another page could stop it halfway.

## [0.7.7] · 2026-11-22

An update release: Escape closes the welcome dialog again (0.7.6 gave the keyboard to the library while the
dialog opened). Windows, Linux and macOS; Android stays 0.7.5 and the Samsung TV app 0.6.8.

### Fixed

- **Escape closes the welcome dialog again** (0.7.6): the library took the keyboard from it while it opened.

## [0.7.6] · 2026-11-22

An update release: the keys work again after Stop, at the start and after a dialog or a menu (Space, Q,
Ctrl+1 … Ctrl+0), Space starts the queue when nothing plays, and the player bar stays with a Play Queue button,
so the queue fills before anything plays (#124); the blurred cover art is back with the software renderer.
Windows, Linux and macOS; Android stays 0.7.5 and the Samsung TV app 0.6.8.

### Changed

- **The player bar stays while nothing plays, with a Play Queue button** (#124): the queue opens and fills before
  anything plays. Settings › Interface › *Always show the player bar* hides it again.

### Fixed

- **Space, Q and the shortcuts work after Stop, at the start and after a dialog closes** (#124): they did
  nothing until a click.
- **Space starts the queue when nothing plays** (#124), as the Play button does.
- **Space plays and pauses after a menu or a button was clicked** (#124): it opened the menu again.
- **Ctrl+1 … Ctrl+0 play the media played last again** (#124): they showed *Your media can't be opened*.
- **The blurred cover art behind the player shows again with the software renderer** (a PC without a graphics
  driver): the volume slider's colours were drawn there.

### Technical

- VideoLAN's master merged up to `5c415c4ef8` (2026-11-21, 26 commits; the last, their GitLab CI's image): two use-after-free fixes in the Qt
  interface, VA-API surfaces at the pictures' size, Lua extensions that close their state, ggml 1.0.0 and nfs
  8.0.1, raw audio decoder tidied, carousels of the native macOS interface, Windows XP and Vista leftovers removed; its Windows installer
  writes the install folder in quotes (VLC Redesign's own installer and updater already did).
- Code signing: SignPath Foundation accepted the project; the setup is in place, no release is signed yet.
- Windows installer: its version details (name, version, publisher) without trailing spaces.
- Code signing: a test-signing run signs the package and the installer of x64 and ARM64.
- README build badges: only the builds of main's pushes, not the runs started by hand.

## [0.7.5] · 2026-11-18

An update release: on macOS, an update that can't be prepared says so within minutes and offers the download, where
it stayed on "Preparing the update" and ended as "damaged"; the redesign's texts complete in the 72 languages of
Weblate, and in 61 languages of the Android app. Windows, Linux, macOS and Android; the Samsung TV app stays 0.6.8.

### Fixed

- **macOS: an update that can't be prepared says so within minutes and offers the download** (#117): it stayed on
  "Preparing the update" for ten minutes, then read "The update is damaged."
- **Translations: all 72 languages of Weblate at 100 %**: forty texts added in 53 languages, three in the other
  19, a wrong Portuguese (Portugal) text corrected. Swedish from a volunteer on Weblate.
- **Android: the redesign's texts in 61 languages**, 41 more than in 0.7.4. The texts that come from VLC for Android
  keep VideoLAN's translations, which no language has in full.

### Technical

- Version 0.7.5 started (VLC_REDESIGN_VERSION).
- VideoLAN's master merged up to `c48b46e97f` (2026-11-18, 16 commits): its native macOS interface's Music
  overview (not the interface of VLC Redesign), an off-by-one in the simple channel mixer, Matroska seek points,
  the dump module's default file name.
- CI: "macOS update" (#117): a released version installed in /Applications and updated with its own helper, on
  macOS 15 and 26 (`extras/juxtopposed/ci/macos-update-test.sh`); the launch test staged an update on one macOS
  only, in a temporary folder.
- macOS update helper (#117): each step (the image attached, its contents listed, its application copied, its signature checked)
  ends
  by itself after two minutes, with a code of its own (7 no answer in time, 8 the image open but no application
  to read in it) and the step's own words on the error output; nothing is read from the input. The app closes the
  helper's input, waits six minutes at most, writes what the helper said in the log (an error when it failed: the
  log of a report keeps errors only), and keeps "damaged" for a
  signature that isn't intact: anything else of this kind reads "The update couldn't be prepared on this Mac.
  Download it from the release page.", and the button then offers the download. On the CI Macs (15 and 26) the
  released helper updates 0.7.2 to 0.7.4 in ten seconds: what blocked a step on the reporter's Mac is not known,
  the next log will name the step.
- weblate-sync.py export keeps the header Weblate wrote (the volunteer who translated last), instead of the full
  catalog's.

## [0.7.4] · 2026-11-17

An update release: Folders in the sidebar, the library's folders opened one inside the other; Home's list view
with room under its titles, songs' own covers and real lengths; the songs that versions before 0.6.2 listed as
videos read again once. Windows, Linux, macOS and Android; the Samsung TV app stays 0.6.8.

### Added

- **Folders in the sidebar** (#112): the library's folders, opened one inside the other, videos and songs alike.

### Fixed

- **Home's lists** (#111): room under each section's title, songs with their own covers, "--:--" for a length not
  read yet instead of "0ms", a video icon over the lists of videos.
- **Songs an older version listed as videos are read again, once** (#111): they leave Videos and New Videos.

### Technical

- Version 0.7.4 started (VLC_REDESIGN_VERSION).
- VideoLAN's master merged up to `d07ac7a224` (2026-11-17, 7 commits): Matroska fixes (extra data that cannot
  fit, VobSub extra data, empty blocks, blocks of invalid tracks, EBML binary data read whole) and an OpenCV
  build patch.
- The folder page without a folder lists the library's folders (LocalFolderModel `roots`, looked at on the
  thread pool); the Folders row and pinned folders take the icon set's filled folder when shown. A folder page's
  address starts at Folders ("Folders ▸ media ▸ shows", the library folder's own name included; the first part
  opens Folders), and the Folders row shows its grey filled folder there, as the design's Videos did. The sidebar's
  folder rows take an icon that exists (VLCIcons.folder did not: a QML warning with every pinned folder).
- TableColumns.titleHeaderIcon: the video lists show a video over their pictures' column.
- MediaLib::reparseSongsListedAsVideos: once (`redesign/ml-songs-as-videos-reread`), each video whose file is a
  song's kind (cover_track.h) has its type set to Unknown and back, which makes the library read it again and
  give it the type of its tracks.

## [0.7.3] · 2026-11-17

An update release: episodes grouped by their show's name and played in order, lyrics without times that follow the
song to their last line, the wheel at the end of the queue no longer changing the volume, compact mode and turning
off last.fm fixed, every choice of the lists named for screen readers. Windows, Linux, macOS and Android; the Samsung
TV app stays 0.6.8.

### Changed

- **Episodes grouped by their show's name, in order** (#108): Videos › Group by name shows "My Show", not
  "My Show S01E", and plays Episode 2 before Episode 10 (Windows, Linux, macOS, Android).

### Fixed

- **Lyrics without times follow the song to their last line** (#109); on Android they now move with the song too.
- **Compact mode without a video shows the cone** (the window was empty).
- **Turning off last.fm no longer shows an error or freezes** (a VideoLAN fault: its thread unlocked twice and kept
  running).
- **Screen readers name every choice of the drop-down lists** and say which setting a language picker sets.
- **Linux: Default optical drive lists the computer's drives** (/dev/sr0, /dev/sr1...).
- **Scrolling past the end of the queue no longer changes the volume** (#113), nor in the library beside the player.
- **Screen readers hear whether Shuffle, Record, the queue and the library are on.**
- **Android: What's new no longer shows an old list in other languages.**

### Technical

- `LyricsFlickable.qml`: lyrics without times keep the middle of the view at the part of the lyrics the part played
  gives (their end shown as the last half page is sung).
- `mlgroup.cpp`, `mlvideomodel.cpp`, `medialib.cpp`, `mlhelper.cpp`: a group's name without what is left of an
  episode's number; its videos by title in their natural order (`naturalCompare`), in the group and when played.
- Every on/off option, drop-down list and number field of Settings tried one by one (91, 46, 12): each saves and
  comes back.
- Version 0.7.3 started (VLC_REDESIGN_VERSION).

## [0.7.2] · 2026-11-16

An update release: the music player's lyrics button stays in a smaller window and opening the lyrics takes a third of
the memory it took for a moment; on macOS and Linux the System theme draws no box behind the icons of the bars.
Windows, Linux, macOS and Android (no change of its own); the Samsung TV app stays 0.6.8.

### Fixed

- **macOS and Linux, System theme: no box behind the icons of the bars** (the library's arrows among them).
- **Music player: the lyrics button stays in a smaller window**: it was hidden for lack of room, and nothing else
  shows or hides the lyrics.
- **Music player: opening the lyrics takes a third of the memory it took for a moment.**

### Technical

- `systempalettethemeprovider.cpp`: a tool button at rest or disabled is transparent, as in VLC's own palettes; the
  system's button colour stays for hover, focus and press.
- `AudioContent.qml`: the cover leaves the room of the rows that will show under it (the current line, the lyrics
  button, Sync lyrics to playback), measured in the place it is centred in, not a fixed 170 px.
- `LyricsFlickable.qml`: the layer of the fading edges waits for the lyrics column to be open (a texture a frame
  while it opened: 230 to 377 MB for three seconds, now 237 to 284).
- Version 0.7.2 started (VLC_REDESIGN_VERSION).

## [0.7.1] · 2026-11-16

An update release of fixes, from four reports of one day: the music player's texts stay readable over a bright
cover, lyrics without times show as a page, Repeat one has its own icon, and Reverse scroll direction turns the
volume wheel round too. With VideoLAN's latest work, among it VLC 3.0's volume slider as a control of Customize
Player. Windows, Linux, macOS and Android; the Samsung TV app stays 0.6.8.

### Added

- **Classic Volume**: VLC 3.0's volume slider, a control of Customize Player (from VideoLAN).

### Fixed

- **Music player: the title and the lyrics stay readable over a bright cover** (#100, #101).
- **Lyrics without times show as a page that moves with the song** (#101).
- **Repeat one has its own icon** (#102).
- **Reverse scroll direction turns the volume wheel round too** (#103).
- **macOS: Help › Report a problem and Suggest an idea open again** (#100).
- **A Settings search names the page of each group it finds** (#100).
- **Android: the player's texts stay readable over a bright cover too.**

### Technical

- The music backdrop dims by the brightness of the cover's bright parts (`MainCtx::imageBrightParts`, white text
  at 4.5:1), only as much as needed: a dark cover stays as the design draws it.
- Lyrics without times (an ID3 USLT text) become a line an entry with no current line (`Player.lyricsTimed`);
  `syltLyrics()` no longer reads an empty value when the lyrics go.
- `qt-wheel-reverse`: one option for every plain wheel of the player (`WheelToVLCConverter`); the core's
  "Position control reversed" of an older configuration is moved to it at the start.
- macOS: Now Playing is told the repeat and shuffle modes; the launch test clicks Help › Report a problem.
- VideoLAN's master merged (b970733b26, [#105](https://github.com/KuchiSofts/vlc-redesign/issues/105)): 30 commits, nine files met ours. VLC 3.0's
  slider (`VOLUME_LEGACY`) is saved as 0x51 here: its 0x2B is the redesign's Settings button in every saved
  profile. The default profiles keep the design's volume control; the slider's two texts are in the 20 complete
  languages.
- `release-check.py`: VideoLAN's commits that block an upload are those this PC had fetched when the commit was
  made (the reflog of `origin/master`), not those dated before it: a commit dated an hour before 0.7.1's merge
  and pushed three hours after it stopped the release.
- Version 0.7.1 started (VLC_REDESIGN_VERSION).
- `release-notes.py` leaves the Technical part of the changelog out of a release's notes (a link to it instead)
  and says which copies follow the way of small updates (0.7.0 and later).

## [0.7.0] · 2026-11-16

A full release. Updates on Windows are smaller and smarter: a release carries one small update, and a copy that is
several versions behind takes the ones between by itself. About no longer shows an error of the daily update check.
Windows, Linux (the .deb, .rpm and Flatpak packages again, with everything since 0.6.0), macOS and Android; the
Samsung TV app stays 0.6.8.

### Changed

- **Smaller, smarter updates on Windows.** A release now carries one small update, from the version before it, and
  a copy that is several versions behind takes the ones between by itself, one after the other, with one restart.
  The same update is a fifth of the size (0.8 MB where 0.6.9's was 4.0 MB): a file that only changed its version
  number is no longer sent whole.
- **A release page with few files**: no more list of a small update for every older version (0.6.9 had 18), and
  short notes with one table of the downloads.

### Fixed

- **About no longer shows an error of the daily update check.** Offline at the start, or GitHub asked too often
  from the network, About showed a red line to someone who asked for nothing; only a check you start shows its
  result there, as the banner does.

### Technical

- The version prepared as 0.6.10 is 0.7.0 (VLC_REDESIGN_VERSION).
- The updater finds a way of small updates through the newest fifteen releases (`findSteps`: the lightest one),
  checks each against the signed `SHA256SUMS.txt` of its own release and stages them in order
  (`stageBegin`, `stageStep`, `stageFinish`); a way heavier than the installer, or none, is the installer as before.
  Checked on Windows against a local test server: two updates in a row put in place with one restart, a wrong
  signature and a changed update file each refused with nothing installed.
- `make-delta.py`: one small update (from the release before), a file that kept its size and changed in a few
  places gets its patch without bsdiff's suffix sort, small files are patched too: 0.6.8 to 0.6.9 in 48 s and
  0.82 MB (the nine of 0.6.9 took 25 minutes for each architecture). `apply-delta.py` copies unchanged blocks.
- `release-check.py`: VideoLAN's commits made after the commit being uploaded are named, not a stop.
- `release-notes.py`: one table of the files of each system, no SHA-256 column.
- The macOS build keeps the compiler's output from one run to the next (ccache, VLC's own
  `VLC_CCACHE_BINS_PATH`): it was the hour every release waited for.
- `publish-release.py`: a release from a pull request whose checks passed, in one command (its builds, both
  Windows packages, the checksums and their signature, the notes; with `--publish` the tag, the merge, the draft,
  its digests against the signed list, the release).
- VideoLAN's master merged to `c13b3f29cd`: the simple channel mixer sets the 5.1 output's LFE only when it is
  there; `PlayCover` (the play button over a cover) and `ButtonExt` derive from `RoundButton`.
- The macOS launch test switches the Mac to dark mode through System Events for its dark screenshot (the
  defaults key it set changed nothing: the "dark" screenshot was light) and notes the mode it got.

## [0.6.9] · 2026-11-15

An update release of fixes: pointing at a pane's edge no longer resizes it (a fault of 0.6.8), and on Android the
More page's Edit Sidebar lines up with the other rows and its window speaks of the arrows it has. Windows, Linux,
macOS and Android; the Samsung TV app stays 0.6.8.

### Fixed

- **Moving the pointer over a pane's edge no longer resizes it.** Since 0.6.8 the sidebar, the side panel and the
  artists list grew a little each time the pointer passed over their edge; only a drag resizes them again.
- **Android: Edit Sidebar lines up with the More page's other rows**, and its window says the pages move with
  the arrows (it spoke of a drag handle the phone doesn't have), in every language.

### Technical

- Version 0.6.9 started (VLC_REDESIGN_VERSION).
- VideoLAN's master merged to `ed6d4aa119`: the MPEG audio demuxer checks that an ID3 chapter's ID leaves room for
  its times (a read past the frame); its macOS interface's lyrics, hotkeys and sidebar titles (not the Qt interface the apps use);
  Meson options. Its three newer commits (`b607e73df3`, `cffc1352cd`: the simple channel mixer's 5.1 LFE;
  `c13b3f29cd`: the Qt interface's `PlayCover` and `ButtonExt` from `RoundButton`) came during the builds and go
  into 0.7.0, after their own build and tests.

## [0.6.8] · 2026-11-15

An update release from the ideas of the Discussions: Delete File From System moves the file to the Recycle Bin (on
Android 11+ to the system trash), lyrics from an `.lrc` file next to the song in every app, the Samsung TV app's too,
and the sidebar's resize edge shows itself. Windows, Linux, macOS, Android and the Samsung TV app.

### Added

- Lyrics from an `.lrc` file next to the song, as on Android; the Samsung TV app's music view shows them too ([#60](https://github.com/KuchiSofts/vlc-redesign/discussions/60)).

### Changed

- Delete File From System moves the file to the Recycle Bin (the Trash on macOS and Linux), and on Android 11+ to
  the system trash ([#46](https://github.com/KuchiSofts/vlc-redesign/discussions/46)).
- The sidebar's resize edge shows itself when pointed at and is easier to grab ([#45](https://github.com/KuchiSofts/vlc-redesign/discussions/45)).

### Technical

- Version 0.6.8 started (VLC_REDESIGN_VERSION).
- A drive with no Recycle Bin (a network share) is asked about before a permanent delete; the `.lrc` parser has
  its unit test (times, offset, encodings).
- Android: a deletion of several files ran once per file selected.

## [0.6.7] · 2026-11-15

An update release of fixes: on Android a video opened while a song plays is the one played, About keeps its
buttons in a low window, Hebrew and Arabic texts read from the right, and Android's Portuguese and Traditional
Chinese texts left in English are translated. Windows, Linux, macOS and Android; the Samsung TV app (0.6.6) is
unchanged.

### Fixed

- About: in a low window its buttons stay under the scrolling text.
- Hebrew and Arabic: texts that began with a Latin word read from the right (desktop and Android).
- Android: the texts European Portuguese and Traditional Chinese still had in English.
- Android: a video opened from another app while a song plays is the one played (it played the song).

### Technical

- Version 0.6.7 started (VLC_REDESIGN_VERSION).
- macOS CI: a memory soak of the Qt interface (media changes every 0.6 s, a growth over 64 MB fails it).

## [0.6.6] · 2026-11-14

An update release: Android gets the computer's last options it could have (lyrics, effect presets, Keyboard
Shortcuts, more player bar buttons and more), Live TV says why a source could not be loaded in your language on
every app, and What's new lists this system's changes only. Windows, Linux, macOS, Android and the Samsung TV app.

### Added

- Android: subtitle lines on the seek bar, Add Subtitles from a link, Add Audio Tracks.
- Android: Show feedback for shortcuts and its duration, a default subtitle delay.
- Android: Increase text contrast, Always show the player bar, Ignored file extensions.
- Android: the welcome's Subtitle languages step, Keyboard Shortcuts, Hide a cast device.
- Android: effect presets, lyrics in the music player, Repeat and subtitle size in pixels in Settings.
- Android: the player bar's other buttons (Stop, Snapshot, Favorite, long jumps...) and Clone of a profile.
- Linux: the HTTP proxy settings, as on Windows and macOS.

### Fixed

- Updates: GitHub's limit of requests is said as such, with when to try again.
- Android: the tracks panel's Audio options open; a video keeps its name with a sound file added.
- Android: a crowded player bar held upright no longer draws buttons over each other.
- Live TV: why a source could not be loaded is said in the interface's language, without addresses.
- Live TV: the Channels tab no longer says audio channels in Chinese.
- What's new: this system's changes only, without the other apps' lines.
- Android TV: the music player's Bookmarks no longer close the app; the mini player shows the cover and artist.

## [0.6.5] · 2026-11-14

An update release: Android gets the computer's options it lacked (nearly 40 settings, the queue's Sort and Add files,
Export Playlist, the check for updates in About, the computer's keys), and every app now updates from the newest
release made for it. Windows, Linux and macOS are rebuilt with that; the Samsung TV app (0.6.1) is unchanged.

### Added

- Android: nearly 40 settings of the computer it lacked (playback, subtitles, audio, network, video, privacy).
- Android: Sort and Add files for the queue, Export Playlist, Secondary subtitle delay.
- Android: the sleep timer can pause instead of stopping.
- Android: About checks for updates, suggests an idea and reports a problem.
- Android: the computer's keys for the four skips, snapshot, record and sync by ear.
- Bug report: Android and the Samsung TV app as kinds of copy.

### Fixed

- Updates: a release for some systems only is no longer offered to the others and no longer hides the last one of
  this system.
- Android: subtitle files beside a video open in the preferred language.
- Android: the tracks panel's Audio options (Audio delay) open again.

### Technical

- Release notes: an update release without the Android app no longer says Android updates with its file.

## [0.6.4] · 2026-11-14

An update release: macOS gets every feature of Windows: the media keys and Now Playing, the Dock menu, global
hotkeys, Process priority, its own HTTP proxy, Show in folder in Finder and casting on macOS 15. Windows and Linux
are rebuilt with them; Android (0.6.3) and the Samsung TV app (0.6.1) are unchanged.

### Added

- macOS: media keys and Control Center's Now Playing (title, artwork, time, seeking).
- macOS: Dock menu with Play / Pause, Stop, Previous, Next and Mute.
- macOS: Process priority, VLC's own HTTP proxy and "Add to the playlist instead of replacing it" in Settings.
- macOS: Show in folder selects the file in Finder.
- macOS: the menu bar icon has Show VLC Redesign, and the Dock icon shows a hidden window.
- macOS: casting asks for the local network with its reason (macOS 15 and later).
- Bug report: the graphics processors and HDR screens on macOS, VLC's revision on macOS and Linux.

### Fixed

- macOS: global hotkeys work from any app (the keys set did nothing).

### Technical

- Releases: the Windows packages are made from the Windows workflow's release build (docs/RELEASE-CHECKLIST.md).
- macOS launch test: Now Playing, the remote commands, the Dock menu, two global hotkeys and the new options checked.

## [0.6.3] · 2026-11-13

An update release: on macOS, files opened from Finder or the Dock play (#84, #85), the menu bar has every menu (#88) and
video shows again after a failed graphics check (#89); the start is faster,
on Windows, Linux and macOS. The Android app has its own fixes; the Samsung TV app is unchanged (0.6.1).

### Fixed

- macOS: files opened from Finder or dropped on the Dock icon play ([#84](https://github.com/KuchiSofts/vlc-redesign/issues/84), [#85](https://github.com/KuchiSofts/vlc-redesign/issues/85)).
- Screen readers name every text field and settings toggle.
- Subtitle languages: Move and Remove keep the keyboard focus on the list.
- Closing never hangs on an internal check's message box (a media library check left on in release builds).
- macOS: video shows again after a start whose graphics check failed (Metal is used before the software renderer) ([#89](https://github.com/KuchiSofts/vlc-redesign/issues/89)).
- Customize Player: Languages and tracks keeps its place while customizing, also when the media has nothing to choose ([#87](https://github.com/KuchiSofts/vlc-redesign/issues/87)).
- Android: no crash in Hindi when adding items already in a playlist.
- Android: Korean texts show the remote access code, names and numbers again.

### Changed

- Faster start: the window is up about 0.2 s sooner.
- macOS: the menu bar has the full menus: Media, Playback, Audio, Video, Subtitle, Tools, View and Help ([#88](https://github.com/KuchiSofts/vlc-redesign/issues/88)), with Report a problem and Suggest an idea in Help.

### Technical

- Merged VideoLAN's master up to `914c465b0c` (FTP passive mode only to the server's own address, libarchive 3.8.11, the volume reported as soon as it is known, Qt on Windows built with FreeType).
- make-release: a file the antivirus holds a moment after its copy is tried again.
- Bug form: macOS and Linux install options, and the system field named for every system.

## [0.6.2] · 2026-11-12

An update release: songs whose picture is stored as a video track are listed as music, not as videos, and
Settings › Library lists the library's folders with Remove and Add folder (#81), on Windows, Linux and macOS.
The Android app has the same fix (its media library built with it, in the same release); the Samsung TV
app never had the bug and stays at 0.6.1.

### Fixed

- Songs whose picture is stored as a video track (.m4a and others) are listed as music, not as videos ([#81](https://github.com/KuchiSofts/vlc-redesign/issues/81), by @decider07).
- Settings › Library lists the library's folders, each with Remove, and Add folder ([#81](https://github.com/KuchiSofts/vlc-redesign/issues/81)).
- Indonesian: the interface size's texts (Arif Budiman, on Weblate).

### Technical

- Merged VideoLAN's master up to `6b5f85b1d1` (artwork of VLC's own macOS interface).
- CI: the ARM64 screenshots show VLC's window (the Start menu closed, no console over it).
- The notes of an update release name only its own Linux files.

## [0.6.1] · 2026-11-12

An update release of fixes: closing on Windows never waits for a slow graphics driver, every control of Settings
answers (from a screen reader too), the remote of an Android TV reaches the mini player and its queue, and small
fixes on Android and the Samsung TV app.

### Fixed

- Windows: closing never waits for a graphics driver that is slow to start (the close could hang).
- What's new: headlines without the changelog's issue references.
- Settings: lists, sliders and the start-up volume choice work from a screen reader.
- Settings: Rescan plugins shows that it is scanning.
- Settings: Add and Remove of Extensions are greyed until an add-on is selected.
- "Unknown Artist" of the media library is translated (72 languages).
- Subtitle services' hints: a sentence shown twice (12 languages).
- Android: an empty Home says why and asks for access to your files.
- Android TV: menus show the remote's focus line.
- Android TV: confirmations and small forms have the design's width.
- Android TV: the remote reaches the mini player and its queue button.
- Android TV: the queue opens as a panel over the mini player, not as a full page.
- Android: a screen reader says whether a subtitle service or language is on.
- Android: the feedback page reports to the project's GitHub issues, not by mail to VideoLAN.
- Samsung TV: the catch-up mark no longer covers a channel's logo.
- Samsung TV: a guide download that is cancelled stops at once.
- Hebrew: one word for a playlist in every app.

### Technical

- Merged VideoLAN's master up to `82ca0542a1`: two Qt patches for Direct3D 11 on Windows 7, nine changes to VLC's
  own macOS interface.
- Android: merged VideoLAN's vlc-android up to `14a7422459` (Play all for video folders).
- CI: a start that does not end keeps its evidence (log, threads, a small dump); the ARM64 screenshots show VLC.
- The steps of closing the interface are in the debug log.
- What's new's text rules have a test (`extras/juxtopposed/whats-new.cpp`).
- The small updates are made with bsdiff4 1.4; the format of a `.vrdelta` is unchanged.

## [0.6.0] · 2026-11-11

**A full release of every app**, with every installer and package again (the .deb, .rpm and Flatpak packages too):
keys in full screen without the controls, as in VLC 3 ([#72](https://github.com/KuchiSofts/vlc-redesign/issues/72));
a round of stability in every app; smarter automatic subtitles; online
subtitles for videos from the network on Android ([#73](https://github.com/KuchiSofts/vlc-redesign/issues/73)); the
same Subtitles panel on every device; an interface size made for the screen; and Android TV gone through option by
option with the remote alone. Android 0.6.0 (versionCode 13106000) and the Samsung TV app 0.6.0 come with it.
VideoLAN merged to `fb39292a88`.

### Added

- **Interface size** (Settings › Interface › Window): how large the pages, texts and controls are drawn.
  *Automatic (N %)* picks the size that suits the screen the window is on and says which, then *100 %* (the design's
  own size), *110 %*, *125 %*, *150 %*, *175 %* and *200 %*. A choice applies at once, without a restart, and is
  kept. Automatic is 100 % whenever the system already scales the screen or the screen is of an ordinary density,
  whatever its size (a small screen has less room, not more); it goes above only on a dense screen reported
  unscaled (4K at 100 % on X11), from its physical size, never over 150 %; it is
  found again when the window moves to another screen or the screen's settings change. The same setting, with the
  same choices, in the Android and Samsung TV apps. It replaces the scale VLC kept: a scale you had changed becomes
  the nearest choice, the zoom keys (Ctrl + and Ctrl −) and a pinch step through the choices.
- In full screen, a shortcut no longer has to show the playback controls, as in VLC 3
  ([#72](https://github.com/KuchiSofts/vlc-redesign/issues/72), by [@BarbodF](https://github.com/BarbodF)'s
  request; Fixes #72): **Settings › Interface › Playback Controls › When you use a shortcut in full screen**:
  *Show the controls* (as before, the default), *Show only the progress* (a thin line of the progress on the bottom
  edge, in your accent colour, with a message at the top, readable from the sofa (it grows with the screen: 24 px
  text at 1080p): what the key did and the time, "+30 s  00:02:50 / 00:25:40"), or *Show only a message*. Every key of VLC's shortcuts counts (seek, jump, pause, speed,
  frame step, delays, tracks, subtitle size and position, aspect ratio, zoom...): jumps in a row add up ("+1:10")
  and say how far they really went (three jumps back at 0:05: "−5 s"),
  the message goes 1.5 s after the last key, the volume keys show the volume indicator, and what VLC would have
  written on the video ("Subtitle track: English", "Aspect ratio: 16:9") shows in the message instead, never both.
  Moving the mouse or pressing Tab, Enter or the menu key still shows the controls; a key a panel uses is as before;
  the window is unchanged. Right to left too, read out by screen readers. On the desktop; Android and the Samsung TV
  app have the same setting.

### Changed

- Music's Artists, Albums and Genres and the Recent page use the cards of Home and Videos (the design's sizes, type
  and margins; rows that fill the page), and every list (Tracks, the list views) the design's type from the page's
  margin, its columns at most 1200 wide. Tracks no longer has a Disc column. The page of the side bar's Network
  entry is named Network.
- The cards of a row that fills the page grow in gradually beside the design's own page width (no jump of their
  size one pixel outside it).
- Every grid ends its rows at the page's margin at every window width, the design's own too: Artists, Albums,
  Genres, the Network folders and Live TV's channel and film grids (whole cards, grown by a third at most). Only
  Home's rows, which scroll sideways, keep the design's card sizes at the design's page width.
- A row or a grid with fewer cards than a row holds keeps the design's card size: three music cards were grown
  beside an empty half row, and Home's music cards were 220 instead of the design's 200 in the design's own window.
- Android TV: Live TV shows its channels as the desktop's cards (the logo on a 16:9 tile, the channel's number, what
  is on now and how far it is), as many in a row as the screen and the interface size hold; the header's button
  switches to the list and back, with the remote too, and the page opens on the channel you watched.
- Empty pages and a search without results show the page's icon, large and bare, instead of the old grey box.
- The search field has a clear button while it holds text. Tracks shows its count and its Sort menu in the header.
- Menus keep a small margin from the window's edge (the page menu's corner and shadow were cut by it).
- The first window is sized from the screen: 16:9, about two thirds of it (1280 × 720 on Full HD as before, larger
  on a 1440p, 4K or ultra-wide screen, never more than nine tenths of a small one), larger with a larger interface
  size. A window whose saved place no longer fits (a monitor unplugged, another resolution, a taskbar moved) opens
  at its size where it can be reached, not out of sight or back at the default size; at the largest interface sizes
  the window's smallest size never exceeds the screen.
- Every dialog and window opens inside its screen: the dialogs of the interface are sized from the window and scroll
  when it is too low for them (Open Network Stream put its name field under the buttons in a small window or at a
  large interface size), and the windows of their own (Media Information, Messages, the advanced preferences, the
  detached play queue...) are moved and, if larger, shrunk into the area of the screen a window may use, on a
  screen at the left of or above the main one too.
- The rows and grids of cards fill the page: as many cards as fit at the design's size, which then grow by up to a
  third so that the row ends at the page's margin (Home's rows, Videos, a folder's page, the playlists); a wider page
  gets more cards in a row, not larger ones. At the design's own page width (a 1920 wide window) every card has the
  design's size, the music cards of 200 too.
- 0.6.0, a full release of every app: a round of stability, start-up speed and memory in every app, smarter
  automatic subtitles, the Subtitles panel the same on every device, and keys in full
  screen without the controls if you choose ([#72](https://github.com/KuchiSofts/vlc-redesign/issues/72)).
- Live TV's catalog of free guides has EPG.team's: about 3,800 channels (Russian, Ukrainian, Israeli, Polish,
  Turkish, Georgian, Armenian, Baltic and Western European ones and more), in every app.

### Fixed

- Online subtitles for videos played from the network (a link, a share, UPnP/DLNA): on Android the search, manual
  and automatic, now works for them as it does on the desktop, where a video opened from a link is searched by its
  name and, when the server allows reading parts of the file, by its hash
  ([#73](https://github.com/KuchiSofts/vlc-redesign/issues/73), reported by [@Elshepl](https://github.com/Elshepl)).
- Live TV's guide: the line of now ends with the last channel's row (it ran on to the window's bottom under a short
  list), and the time scroll bar shows while the time moves instead of sitting under the grid as a stray mark.
- A 1920 wide window at 200 % no longer breaks the page header into two lines when one holds it.
- Home: a music card without an artist keeps its title right under the picture, as the cards beside it.
- Network: the Folders heading and its cards start at the page's margin, under the header as on the other pages.
- Settings in Hebrew at 200 %: the Theme choice shows "System" whole. What's new in a right-to-left language: the
  English notes read left to right with their bullets on the left.
- The Languages panel of the player fades where it scrolls (a row of buttons looked cut by its footer) and stays
  under the window's bar in a small window.
- Live TV: Update downloads the guide again (it kept a guide younger than the refresh period, so a guide whose
  programmes had ended stayed blank), and a guide with nothing for the hours shown says so with an Update button.
  The TV header stays on one line in a 1024 wide window; a channel's name has more room beside the guide.
- Settings: a label is never cut with an ellipsis at a large interface size or in a long translation: it wraps and
  its row grows. About, What's new, dialog bodies and the Settings pages fade at the edge they continue under.
- Light theme: Home's folder cards are as light as the covers beside them. A selected card's highlight follows its
  rounded corners; a grid ends with the page's margin under its last row; a search with no result offers no Browse.
- Open Recent, the Recent page, Ctrl+1 to Ctrl+0 and Recent of the library beside the video list the last played
  first (they showed the oldest of the history, and never what was just played once it held more than ten). The
  Recent page has the header of the library's pages, and its side bar entry shows it is open.
- The subtitle language lists no longer say "American English" as the own name of Herero, Haitian or Hiri Motu, and
  list what you type in alphabetical order.
- The welcome's Browse opens in the folder it suggests (Videos), the other folder choosers in your home folder, not
  in the folder VLC was started from.
- Music's pages (Artists, Albums, Tracks, Genres, Playlists) and Network have the header of Home and Videos (the
  arrows, the count, the sort, the grid or list switch, the search field): they kept an older one with a bold title
  at other margins. Home's folder cards are as large as its music cards, a card whose media has no known length
  shows no "--:--", and a search that finds nothing says "No results", not "Please try adding sources".
- Home no longer says "0 items" over rows full of media while the library has none of its own (or is still read).
- Less work on the interface's thread: changing page no longer rewrites the settings file there (each page left
  saved its unchanged sort, flushed to the disk: a hitch on a slow disk), the subtitle services of Settings are
  read when their page shows, not at every opening of Settings, and Qt no longer asks the system whether controls
  react to the pointer for every control it makes.
- Live TV's guide no longer piles up the start times of programmes that ended on the left edge of the grid (two
  could overlap on one row). Checked with the largest free guides of the catalog (553 MB of XML, 572,000
  programmes, 2,000 of your channels): read in 9.6 s in the background, the window answering all along.
- Quitting VLC no longer waits for Live TV: the calls of your servers stop at once (a Jellyfin guide held by
  its server made VLC wait 2 minutes), the network discovery too, and the add-on is kept loaded when it had to
  let go of a download it could not stop (it would have crashed at the very end).
- Live TV is sturdier with odd sources and servers: downloads have a size limit (a TV stream added as a playlist
  filled the disk), answers cut short or broken no longer replace what was kept, a source that fails is tried
  again after 15 minutes, then less often (a refused Xtream Codes account was signed in every minute), the
  automatic guide no longer brings back a guide you removed meanwhile, and guides of many channels of one name,
  huge names or texts, or numbers out of range are read quickly and safely.
- Live TV: a server that stops sending no longer holds it: a download with nothing new for 30 s (a channel's logo
  15 s) stops and is tried again later, and the other sources are still updated (one stalled playlist stopped
  every update). A locked keyring no longer freezes VLC as it starts: your sources' passwords and keys are read in
  the background, and only the source you changed has its secrets saved again.
- Live TV guide: the automatic guide finds a channel with or without its "TV" ("Arte" is iptv-org's "Arte TV",
  "Rai 1 TV" its "Rai 1"; "MTV" stays MTV), and a long programme that contains shorter ones (a film interrupted
  by the news) shows around them: what is on now and next, the guide's rows and the descriptions follow the
  shorter ones in their slots; where two as long overlap, the later one starts on time (a programme that runs
  over), as on Android and the Samsung TV app; the half hours of the guide's timeline fall on the clock's half
  hours in every time zone (in UTC+5:45 they showed :15 and :45).
- Online subtitles: a preferred or second language you choose in Settings is searched, the preferred first (one
  turned off in Languages to search stayed off).
- A jump to the very start shows 00:00 on the seek bar and in the message, not "--:--".
- Online subtitles for a video played from the network: one on a web server is recognised by its hash as a file is
  (its first and last bytes read by range), so the subtitles made for that very file are found; a stream whose
  address names no film ("500.mp4", "index.m3u8") is searched by its own title and year; and a subtitle file of
  yours beside the video whose name says no language ("Film.srt") counts as your language: nothing is searched over
  it. The same rules on Android and the Samsung TV app.
- Automatic subtitles, smarter:
  - **An advert or forced lines are not your subtitles.** A file beside the video that is only an advert (a few
    lines for a whole film), or only the forced lines ("forced" in its name), no
    longer counts as your subtitles, so the search still runs. A short film's own small subtitle still counts.
  - **The video's own Subs folder is used.** When the video is alone in its folder, a file in your language in its
    Subs or Subtitles folder ("Hebrew.heb.srt", "English (SDH).eng.srt") is shown by itself, with nothing searched
    online; the plain one comes before the one for the hearing impaired.
  - **Slow starts still get subtitles.** A film opened from the file manager while the app starts, or from a slow
    server, used to get no automatic subtitles when its picture took more than a moment to come; the search now
    waits for the picture.
  - **Hebrew and Arabic punctuation in its place.** Many subtitle sites write a line's final mark first and its
    dialogue dash last (".כדי להשיב", "?מה-") for players that lay every line out left to right; laid out right to
    left they showed at the wrong end. Such lines are now put right ("כדי להשיב.", "-מה?"), and correct files
    are left as they are (Text direction set to left to right keeps them as written).
  - The same on the Samsung TV app and Android.
- Samsung TV app: the Subtitles panel is the desktop's own: the languages with how many subtitles each has beside
  the subtitles of the one chosen (where each comes from, how many downloads, made for this very file), the search
  by title in the panel, the services and what each found, the timing with its two marks, the size and position;
  with the remote, Left and Right go between the two lists (mirrored in Hebrew and Arabic).
- Android: no crash on Android TV boxes and Android 5 at the start, in Home, in the update and when a key opens the
  options early; on Android 5.1 the player no longer waits for a media library that can't start (dead keys, the
  loading cone for ever); subtitles survive a full disk or a huge download; Live TV's worker stops for good and
  reads nothing on the main thread; a guide that fails or comes cut short keeps its channels' programmes; Addic7ed's
  error pages are its failure; the preferred and second subtitle language are always searched first; on Android
  TV, TV Sources opened with the remote has its tab focused and one Back closes it; a phone's Settings shows only
  its own line under the #72 setting. Memory after 50 rounds of every page: 187 → 171 MB.
- Android TV, Settings with the remote: opening Controls › Remote access no longer closes the app. The page follows
  the row the remote is on in the sidebar; Left or Right into a page lands on its first row, and back on the
  sidebar's row of that page; Down on the last row, and Left or Right on a row with nothing beside it, stay where
  they are (they jumped to the other side of the window or up to the close button). The accent colours and the
  choices of a row are reached at once (the row itself was a stop that did nothing), and the theme row is gone from
  the TV, which has one look. A sub-page (Remote access) takes the focus when it opens and gives it back to its row
  on Back; a slider keeps Left and Right at its ends. Only the window in use shows the focus frame, the title bar's
  menu has an edge and a focused row that can be seen from the sofa, and the last row of a page no longer stands
  on the window's edge.
- Android TV, dialogs with the remote: a confirmation, the update's offer and the other sheets start on a button
  (Cancel when there is one), not on their title, where OK did nothing; alerts show the focus frame; the number
  picker has its row's title, is as wide as its wheel and takes the number on OK; the colour picker shows which
  colour the remote is on, and its words follow the interface's language on every device (they were English).
  The sleep timer's number pad reads 1 2 3 in Hebrew and Arabic too.
- Live TV: the channel banner said "Loading the guide…" for good on a channel whose guide says nothing about
  this hour; it says so only while a source is being read ("No guide for this channel" otherwise). On the
  desktop, Android and the Samsung TV app.
- The Queue's count is never cut beside its buttons ("No ite…" at the panel's own width): the count alone where
  the length does not fit, and the panel is never narrower than the count and its buttons need (in Hebrew it was
  as narrow as its shorter words: the count did not show at all).
- Translations: Estonian by its volunteer on Weblate, and "Discover network shares" in the complete languages (the
  merge with VideoLAN had left it with another text's translation, so it showed in English).
- Android phones: a Settings page whose title is too long for the bar ("Network Connections & Securi…") shows the
  page's short name.
- Android TV, Live TV: the Cards / List button is always in the header (it was missing when the page was opened
  before the sources were read); the remote stays on its channel while a source updates and the list is made
  again (it was thrown to the title bar's menu); in TV Sources, Left and Right keep to their row (the end of a
  source's buttons led up to a tab of the window). In a Hebrew or Arabic interface a channel's name and a
  programme's title keep their own direction ("Friends!", "CNN (US)"; the Samsung TV app too), and the sidebar has
  its margin from the screen's edge as in the other languages.
- Android TV without a browser: "Get a free key", "Create a free account", the update's page and the catalog's
  suggestion form show the address to open on a phone or a computer (with a QR code where the page has one); the
  TV only showed "You don't have an app that can do this". The update dialog's "open in the browser" no longer
  closes the app where nothing opens links.
- Online subtitles: a service that answers an error page, a browser check (Cloudflare and the like), nothing or a
  JSON error shows as that service's failure, with its message, instead of "nothing found", and such a page is
  never saved as a subtitle. A search always finishes (a service that answered a byte at a time kept it searching),
  answers of an older search or video are dropped, archives are used only whole, Test / Sign in keeps nothing,
  and the key of a service travels over HTTPS only. Subtitle files: VobSub, SAMI and long tags read safely and
  quickly.
- Security: when a subtitle service or another web request of the interface is redirected to another server, your
  API keys, password, sign-in and cookies are no longer sent there (a download that redirected elsewhere took your
  key along), and a redirect from HTTPS to HTTP is refused.
- The interface no longer waits on the network or the disk: the subtitle search, the subtitle files next to a video,
  the folder Add Subtitles reads (a network share held VLC for seconds), the services' long answers and the
  updater's work run in the background, and quitting waits for them 5 s at most.
- Windows: quitting VLC while Live TV was asking a server can no longer crash it at the very end (the network's
  last notice could come after the add-on was unloaded).
- Updates: every file of an update is on the disk before it is marked ready (a power cut could leave a "ready"
  update with files cut short); a new AppImage or installer is saved the same way.
- Frame previews of an odd video are bounded in size; the updater checks the publisher before an update is
  marked ready and cleans up old installers.
- No QML warning left on any page, dialog or the player (a connection could outlive its page), the Live TV
  guide with a source included.

### Technical

- Windows that fit their screen are in `util/screen_fit.cpp` (the size Automatic finds, the first window, a
  rectangle put inside a screen, a saved geometry still reachable), tested in `unit-tests.sh` (`screen-fit`: negative
  coordinates, portrait, ultra-wide and tiny screens).
- Tests, in `unit-tests.sh` under ASan and UBSan: the Live TV service with a fake network (`iptv-service`), the
  parsers against malformed and huge input (`parsers-fuzz`: 69 parsers), and more checks in the existing ones.
- VideoLAN's master merged up to `fb39292a88` (2026-11-10, 6 commits): Qt 6.8 is now VideoLAN's minimum too (it
  already was the redesign's), its workarounds for older Qt are gone (the `DoubleClickIgnoringItem` wrapper of the
  cards, the table rows, the queue rows and the small player; our changes kept on VideoLAN's handlers), the video
  surface tells when the pointer is over it. The split build lists follow: the removed header taken out, the cache
  generator's basic-block check always on.
- VideoLAN's master merged up to `7712870d59` (2026-11-10, 5 commits): the pages assign their content item
  (`contentItem:`; `PageExt` reads a page's own item either way, so the redesign's pages with plain children keep
  their header, sort and keyboard path), the Qt dependency files are always rewritten (ported to
  `buildsystem/rules.am`), the old HTTP access no longer sends its own User-Agent and Referrer, two fixes of VLC's
  own macOS interface (not used by the redesign).
- VideoLAN's master merged up to `2eba4cdf90` (4 commits): MKV's "mkv-seek-percent" made obsolete, an error path
  of the Linux EGL/GBM display, two fixes of VLC's own macOS interface (not used by the redesign).
- The interface's HTTP client follows redirects itself with one set of rules on every system, and on Windows uses
  WinHTTP's asynchronous mode: a request cancelled from another thread is closed by its own thread, never while a
  call uses it. `http-request-test` (local servers on two addresses; 1,200 requests cancelled at random moments),
  `iptv-idle` (stalled servers) and `savefile-sync-test` (what reaches the disk before a rename) are new.

## [0.5.8] · 2026-11-08

An update release: more subtitle services in every app (SubSource and SubDL with your free key, OpenSubtitles.com,
seven more with a free account or key), the languages to search, and Live TV from your own servers (Jellyfin,
Emby, Tvheadend, NextPVR, Channels DVR, HDHomeRun), with Schedules Direct and an automatic guide, on the desktop,
Android and the Samsung TV app.

### Added

- SubSource in the online subtitle search, with your own free key, for its Arabic subtitles in particular
  ([#70](https://github.com/KuchiSofts/vlc-redesign/issues/70), by [@Elshepl](https://github.com/Elshepl)'s
  idea); SubDL (the Subscene archive, many languages) and OpenSubtitles.com (the newer OpenSubtitles) too, each with
  your own free key. They are off until you give them one; **Test** checks it (*Key works*, *Key refused*) and turns
  the service on the first time it works. The line under the search's title lists every service asked (a dash, with
  the reason in its tooltip, for one that refused your key). On the desktop; Android and the Samsung TV app next.
- Seven services with your own free account or key, each asked only when one of its languages is to be searched:
  **Titlovi** (Croatian, Serbian, Bosnian, Slovenian, Macedonian; your account), **Assrt** (Chinese; your token),
  **Jimaku** (anime in Japanese; your key), **BetaSeries** (French, series; your key), **Subs.ro** (Romanian; your
  key), **Napisy24** (Polish, those made for your very file; your account) and **Legendas.net** (Portuguese of
  Brazil; your account). A service with an account has **Sign in** (*Signed in as …*, *Wrong user name or
  password*) and **Sign out**; a search that finds the account refused says *Sign-in refused: check it* on its
  row. Off until you sign in or give the key; **Create a free account** or **Get a free key** opens its page.
- **Languages to search** in Settings › Subtitles: the languages the services are asked for, in the order of the
  results (your preferred and second languages, and any you add), each on or off, moved or removed. **Every other
  language too** is off at first: the services are asked only for your languages, a faster search; the search that
  runs by itself uses the same list.
- **Live TV: your own servers and tuners**, in TV Sources › **Accounts**: **Jellyfin** and **Emby** (their Live TV,
  channels and guide; your user and password or an API key), **Tvheadend** (with its user, Basic or Digest),
  **NextPVR** (its PIN), **Channels DVR** and **HDHomeRun** tuners (their channels and free guide). **Test** or
  **Sign in** (*Signed in as …*, *Server found*, *Wrong user name or password*), **Sign Out**; a server that refuses
  the sign-in says *Sign-in refused: check it* on the source's row. Those on your network are offered by themselves
  (*Found on your network*: Jellyfin and Emby, HDHomeRun, Channels DVR). Plex is left out: its Live TV needs a Plex
  Pass and plays only through its transcoder's sessions.
- **Schedules Direct**, a paid guide (the US, Canada and more), for the channels of every source: the stations of
  your account's lineups, matched by their names and call signs. Only the SHA-1 of the password is kept.
- An **M3U behind a login**: Add a Link takes its user name and password (Basic or Digest), optional.
- **The automatic guide**: a source whose guides miss channels has them matched to iptv-org's database of channels
  (their guide id, else their name and country, without "HD", accents or country prefixes; a "+1" channel gets the
  guide of the one it repeats, an hour later) and the free guides of the catalog for their countries attached:
  *Guide found for 112 of 130 channels*, with **Undo**. By itself after an update, once a week at most, or **Find a
  Guide**. **Guide Id…** in a channel's menu: the id you give it comes first.
- **Guides** in TV Sources: each source's guides with their state (programmes, error, *Off*) and where each comes
  from (*Added by you*, *From the playlist*, *Found for you*), **Turn Off** / **Turn On**, **Remove**; per source
  **Find a Guide**, **Update** and **Edit**.
- **A smarter catalog**: 460 free, legal sources, with iptv-org's lists of every country (180) and category (29)
  that has channels, made from its API, each country's with the guide that names its channels by iptv-org's ids.
  **For you** first (your country and languages) and **Recommended**; every list and guide is checked every day,
  and one that fails twice says *Not answering* and comes last. The app fetches the catalog checked last from the
  project's website once a day (offline: the one built in).
- **Android and the Samsung TV app** have the same subtitle services as the desktop: SubSource, SubDL,
  OpenSubtitles.com and the seven services with a free account or key (Napisy24 needs your free account), each
  with its switch, Test or Sign in, and Remove; the four free services on by default, a service with a key turning
  on by itself once its key works; keys and passwords kept apart from the exported settings (Android: encrypted by
  the keystore, Android 6 and later); and **Languages to search**, with "Every other language too" off by default.
- **Live TV accounts on Android and the Samsung TV app** too: Jellyfin (password or Quick Connect), Emby,
  Tvheadend, NextPVR, Channels DVR, HDHomeRun, Schedules Direct and an M3U behind a login; the automatic guide,
  the Guides tab and the catalog with your country first. Android finds HDHomeRun, Jellyfin, Emby and Channels DVR
  on your network and offers them. Every control is reached with the TV remote, right to left too.

### Changed

- **Settings › Subtitles › Subtitle services**, a page of its own: each service with what it has and its switch;
  the fields of the key or account it takes (hidden, with **Show**), **Test** or **Sign in**, **Clear** or **Sign
  out**, and **Get a free key**; **Remove** takes a service out of the list and **Add a service** brings it back;
  a service whose key a search found refused says *Key refused: check it* on its row, and one of one language says
  when it is asked (*Asked only when Hebrew is one of your subtitle languages*: Wizdom is asked only then). On at
  first: OpenSubtitles, Wizdom, Addic7ed and YIFY Subtitles. The keys stay on the computer, on Windows sealed for
  your user (a copy of the settings elsewhere can't read them), and are never written to the log; the library's
  **From OpenSubtitles** uses the same OpenSubtitles.com key and account.
- VideoLAN's master merged up to `978212a42d` (2 commits): contrib updates, png 1.6.59 and zlib 1.4.
- VideoLAN's master merged up to `f94b611735` (2 commits): a race in the Qt interface's MediaTreeListener destructor
  fixed; the Record item of the playlist's menu takes its icon as the other items do.

- Translations: the texts of the TV menu of the library next to the video are on Weblate too (`po/redesign`),
  with their translations.
- Live TV, technical: the servers' APIs (`modules/misc/iptv/servers.cpp`) and the automatic guide
  (`autoguide.cpp`) are pure parsers with fixtures (`iptv-servers`, 135 checks; `iptv-autoguide`, 47 checks, in
  `unit-tests.sh`); the HTTP client of the interface (WinHTTP, curl) gained Basic and Digest sign-in and a blocking
  call, used by the add-on's worker. The network discovery sends from the address of the default route (Windows
  otherwise sends on a virtual adapter of Hyper-V, Docker or WSL). `iptv_org.py` makes the catalog's iptv-org lists
  and checks every list and guide; the website's workflow runs it every day and publishes `tv/catalog.json`.

### Fixed

- Android: subtitles found online are saved in the app's own storage. On Android 14 the system's media provider
  crashed when the player read them from the shared storage, and took the player with it (0.5.7 too).
- Android: password fields showed what was typed (the Xtream Codes form too); the TV remote's focus jumped back to
  the tabs after Update, Test or Add; a source turned off kept showing its loading error; the catalog's "Country"
  was translated as the music genre in 50 languages; Arabic has the right word for a password.
- Seek bar: the frame preview showed the same frame everywhere when VLC was started with `--start-time`
  (or `--stop-time`/`--run-time`): the thumbnailer inherited it. Every preview now shows its own moment.
- macOS: VLC could hang at quit after an HTTPS download (Live TV's catalog, a guide, a playlist, a logo).
  SecureTransport kept its session lock while reading or writing, and a thread cancelled there (the HTTP/2
  receive thread, as the connection closes) ended with the lock held; the HTTP/2 output thread then waited for
  it forever. Reading and writing are no longer cancelled while the lock is held (an upstream VLC bug).
- Live TV never makes quitting wait without bound: what is in progress (downloads, the calls of your servers)
  is stopped first; the add-on waits for its worker 5 s and its threads 3 s at most, and lets go of one it
  could not stop instead of hanging (a Jellyfin guide held by its server made VLC wait 2 minutes). The
  catalog's newer copy is no longer downloaded at the start: 10 minutes later, or when the catalog is shown.

## [0.5.7] · 2026-11-08

An update release: subtitles from the internet in every app, Android and the Samsung TV app search them as the
desktop does, every free service asked for any file; Live TV in the library next to the video; holding Space
or the video plays at 2×. With fixes from [@SHR1F](https://github.com/SHR1F)'s pull requests.

### Added

- Hold Space or the left mouse button over a playing video for a temporary 2× speed; releasing it brings back
  the speed before (by [@SHR1F](https://github.com/SHR1F), [#64](https://github.com/KuchiSofts/vlc-redesign/pull/64)).
- Subtitles from the internet in every app ([#67](https://github.com/KuchiSofts/vlc-redesign/issues/67)): the
  Android app (phones, tablets, Android TV) and the Samsung TV app search them as the desktop does, with the same
  free services and no account (OpenSubtitles, Wizdom, Addic7ed, YIFY Subtitles), list them by language and load
  one in a tap; when a video has none in your languages the best one loads by itself, if you said so in the
  welcome or in Settings › Subtitles (with a second language there too). With your own free OpenSubtitles.com key
  they ask OpenSubtitles.com as well. The key's steps are in every app: on the desktop under the fields of **Add
  subtitles to the library › From OpenSubtitles** (with a link to the page), on Android and the Samsung TV in
  Settings › Subtitles, and on the wiki ([Subtitles](https://github.com/KuchiSofts/vlc-redesign/wiki/Subtitles#a-free-opensubtitlescom-key)).
- **Live TV in the library next to the video**: with the Live TV add-on on, the player's library (the Library
  button, or L) has *TV* after *Network*. Its channels show their number, logo, name and what is on with its
  progress, under the provider's groups with All, Favorites and Recently Watched; the panel's search finds a
  channel by name or number among all of them. A click or Enter switches channel while the video stays, the
  right-click menu is the TV page's (Favorite, Show in the Guide, What's On…), and Up, Down, Left and Right move
  through the channels and groups. Opened while a channel plays, the library lands on TV at that channel, in the
  group chosen there or else the channel's own.
  Without a source yet, *Add a Link* and *Browse the Catalog* open the TV sources over the player. The channel's
  banner and the channel list over the video now sit beside the library instead of over it, and a channel made a
  favourite shows its heart in the list over the video at once.

### Changed

- Subtitles from the internet: every free service is asked for any file, also one whose name says nothing
  ("VID_20241108.mp4"). When the name doesn't identify the video, or only guesses it, the file's fingerprint
  tells OpenSubtitles what it is (the title most of the subtitles made for that very file name, an episode's
  series, season and episode), and Wizdom, YIFY Subtitles and Addic7ed are asked with it too (they go by the IMDb
  id). Under the title of the search, what each service found ("OpenSubtitles 87 · Wizdom 4 · YIFY Subtitles 0",
  a dash for one that didn't answer, its reason in the tooltip). On the desktop, Android and the Samsung TV app.
- The design check (`design/tools/sync_assets.py`) passes on Windows checkouts with CRLF line endings
  (by [@SHR1F](https://github.com/SHR1F), [#62](https://github.com/KuchiSofts/vlc-redesign/pull/62)).
- VideoLAN master merged to `2cb78ca89c` (Qt's contrib built without tablet events).
- The player stays responsive in folders with many subtitle files: their source labels are refreshed once per
  folder scan (by [@SHR1F](https://github.com/SHR1F), [#63](https://github.com/KuchiSofts/vlc-redesign/pull/63)).
- The release check stops a release until every platform in `platforms.yml` is at its version: About's "Also on"
  line is built from that file, and in 0.5.6 it still named 0.5.5 for the other platforms.

### Fixed

- In Hide UI, pressing Space toggles playback once, and double-clicking the video respects the player's
  double-click setting (by [@SHR1F](https://github.com/SHR1F), [#65](https://github.com/KuchiSofts/vlc-redesign/pull/65)).
- Android: the Live TV information bar on a phone held upright had a few letters of the programme between the
  channel's column and the side; narrower than 600 dp it is stacked (the channel, the programme across the whole
  width, then the time with the arrows). Landscape, tablets and TVs keep one row.
- Android TV: the remote reaches the videos of the Videos page, and goes past the player's seek bar (OK holds it
  to seek with Left and Right, OK or Back lets go), so Tracks, the subtitle search, Settings and the queue are
  reachable with the remote.
- The search of the library next to the video showed nothing of what was typed, nor its *Search* placeholder (the
  field had no height); it filtered all the same.
- The player's control bar took the keyboard focus whenever a new media started (its buttons are made again, and
  each one removed handed the focus to a neighbour even when it did not have it): a channel tuned with Enter from
  the library next to the video left the list. The focus moves on only when the button removed had it.

## [0.5.6] · 2026-11-07

An update release: the apps update themselves to it, and the Windows installers come with it from now on.
Android runs from Android 5.0 without the crashes of Android 5 to 10, and VideoLAN's latest fixes.

### Fixed

- Android 5 to 10: playing any video crashed on Android 5 and 6 (the subtitles' language hints used an Android 7
  call), Settings crashed on every Android 10 or older (an Android 11 call), and a subtitle line mixing directions
  with brackets crashed on Android 7 to 9. Every call of a later Android is checked now (lint finds none left),
  and the app installs from Android 5.0, Android TV's first version (it said 4.2, where it could not run).
- Windows: the portable copy's README no longer names the version it came with (the in-app updates never touch
  that folder, so it named the old version's source after an update).
- Samsung TV: the app is now named **Juxto Media Player** (it was *Redesign Player for TV*), 0.5.6
  (`Juxto-Media-Player-TV-0.5.6-source.zip`); it installs over the earlier versions, which find the update.
- Releases: an update release carries the Windows installers too. A copy installed for every user (in Program Files,
  which the small update can't write) and a copy older than the small updates had only a release page without an
  installer; the app now updates them with the installer. Checked first: the published 0.5.4 updated itself to 0.5.5
  from the app (5.6 MB, 475 files, every file as in the 0.5.5 zip).
- VideoLAN master merged to `5e2c7454ec`: the video surface no longer maps its position in the hot path,
  the update pane's dismissal, Dolby Vision profiles and VP9 hardware decoding on macOS.
- Android: a screen closed by a rotation was kept in memory by the playback service's last message (its
  snackbar held the screen); the message now lets it go.

## [0.5.5] · 2026-11-07

**macOS updates itself**, Android TV is lighter, and VideoLAN's latest fixes. The last full release (installers and
every package) before update releases: from 0.5.6 a version of fixes carries the portable copies and what the apps
update from. Android 0.5.5 (versionCode 13105050) and the Samsung TV app 0.5.5 come with it.

### Added

- macOS: VLC Redesign updates itself, as on Windows and the Linux AppImage. When a new version is out the app offers
  it (*Update now*, with its size): the release's disk image for this Mac (Apple Silicon or Intel) is downloaded,
  checked against the release's signed `SHA256SUMS.txt` (now checked on macOS too, with the system's Security
  framework), its app copied next to this one and its code signature checked, then the two are swapped once VLC
  Redesign closes, and it opens again on what was playing, where it was. An app that can't be replaced (run from
  its disk image, or in a folder you can't write to) opens the release page, as before. The first version with it
  is 0.5.5: install it from its disk image once.

### Changed

- Releases: a version with fixes and improvements is now an **update release**: the apps update themselves to it
  (Windows with the small updates, from every version since the last full release; the Linux AppImage; macOS and
  Android), and it carries the portable copies; the installers and the .deb, .rpm and Flatpak packages stay those of
  the last full release (README, the website and the release notes link there). Full releases, with every package,
  come with the big changes.
- The README's download buttons follow the published version by themselves (they still named 0.5.3 after 0.5.4).

### Fixed

- Windows: the library's lists (Home, the media pages, network folders) and the programme guide no longer build the
  system's time zone again for every item: on Windows each one read the registry and kept its own copy, at every
  refresh (a media change refreshes Home's recent lists). The dates shown are the same (local time). Found with a
  heap walk over 900 media changes; what is left per change is the graphics driver's (about 2 KB, VideoLAN closes
  the video display between media on purpose).
- Android TV: the mini player no longer checks the player every half second while the app is in the background,
  and the library's header follows the window's layout once per frame instead of at every layout pass. A menu or a
  dialog asked for while the page is closing is no longer shown (it could close the app on a slow TV box).
- Android: VideoLAN's latest Android code merged, with a new version code (13105050 for 0.5.5, from the version
  itself), so every later version installs over the one before.
- Translations: every catalog follows the interface's current texts again. 89 languages had been left on an older
  template, so the volume meter's texts and a few newer ones were not offered to translators on Weblate, and the
  Estonian translation of the volume meter ([#53](https://github.com/KuchiSofts/vlc-redesign/pull/53)) did not reach
  the app. `po/vlc.pot` is made again from the source (the player's page is `PlayerView.qml` since VideoLAN's
  rename), every catalog merged with it, Weblate's translations kept, and Weblate updated with the new texts.

## [0.5.4] · 2026-11-06

**Android TV, 1:1 with the design:** the TV layout now draws the desktop's window at the design's size, page by page,
checked against the Figma frames (most within 1–3 %). Desktop, Linux and macOS: VideoLAN's latest fixes and the
Estonian translation.

### Changed

- Android TV: the library is the design's window at its real size: the title bar (the cone, the main menu, the
  title, the clock), the sidebar with the design's icons (Home, Videos, Music, Network, Playlists, TV, Recent, Add
  item) and the header (back, the address, the item count, sort, view, search, ⋯), as in the Figma frames.
- Android TV: Home, the Videos grid and its folders, Music, Network and Playlists in the design's cards and rows;
  the list view is the design's four columns of rows. A playlist's, an album's or an artist's page opens inside the
  window with its address (*Playlists › name*), not as a page of its own. No letter headers (A, B, C) on the TV.
- Android TV: the design's menus everywhere (items, sort, the page's ⋯, the main menu): a panel of 265, rows of 48,
  the two-colour icons. Hold OK (or press Menu) on an item to open its menu; OK opens or plays it. The view button
  switches between the grid and the rows at once, the sort button opens the design's Sorting Options.
- Android TV: Settings is the design's dialog over the library; the video player's top bar and control bar (the
  volume wedge, the equalizer, the queue) and the music player's bar (its waveform, 15 s jumps, the folder in the top
  bar) are the frames'; the mini player is the design's card.

### Added

- Android TV: **New Playlist** (Figma *new playlist*): the name, the files chosen with the TV's file picker, the first
  file's picture as the thumbnail. In the Playlists page's ⋯.
- Android TV: **Open Network Stream** as the design's dialog (several links, a playlist name to keep them), from the
  title bar's menu and the sidebar's *Add item*.
- Estonian: the Live TV's day abbreviation and the guide's matching text corrected (Weblate, Priit Jõerüüt, [#53](https://github.com/KuchiSofts/vlc-redesign/pull/53)).

### Upstream

- VideoLAN master merged up to `da8cf042aa` (32 commits): audio filters no longer output empty blocks, the grid
  views' initial focus, dav1d's multi-message closed captions, Android's native window released on close, macOS
  fixes. The player page's file is now `PlayerView.qml`.

## [0.5.3] · 2026-11-06

**Everything together:** the desktop, Android on phones, tablets and **Android TV in the design**, and the first
**Samsung TV app** (*Juxto Media Player*, then named *Redesign Player for TV*).

### Added

- **Samsung TV: Juxto Media Player** (named *Redesign Player for TV* until 0.5.5), a media player for Samsung TVs (Tizen 3.0 and later) **inspired by VLC**, in
  Juxtopposed's design, driven by the remote: the library, the player, Live TV (M3U and Xtream Codes, the guide, catch-up, films and
  series), 17 languages, right to left, the colour keys and the designer's cat. The TV's own player plays the video,
  so the app has none of VLC's code: it is a player of its own with features like VLC's, not VLC, and does not carry
  VLC's name or cone: its mark is the designer's pixel cat. Its
  source is attached to the release with a step-by-step guide to install it from a computer (developer mode and a
  free Samsung certificate; it is not in Samsung's store).
- Android TV: every page in the design, with the remote: the welcome steps, Settings, the video player's bar and
  its focus, the music player (the large cover, the title under it and the player's bar at the bottom; the queue on
  demand), details, search, the folder and playlist pages, the dialogs and About (every row of it is reachable). The
  language row of Settings is called *Interface language*.
- The idle screen's cat lives, as on the Samsung TV: its eyes blink every 6 s, its tail goes up a block and back
  every 2.4 s, its right ear twitches every 9 s. In whole blocks, as it is drawn (still sharp), and only while the
  scene is on screen: nothing runs when it is hidden or the window minimized.
- The volume shows in a meter of its own when it changes (the wheel, the keys, mute, the bar's slider while the
  bar is hidden): a card with the speaker of the level, the design's volume wedge and the percentage, at the side
  of the window for 1.5 s, sliding in and out. It replaces the "Volume" message and the key name ("Mouse Wheel
  Up") on the video. Settings > Audio > Volume indicator: Automatic (the right side, the left in a right-to-left
  language), Right side, Left side, Top right corner or Top left corner. Translated in the 20 complete languages.

### Changed

- Live TV: the channel banner is the TV's information bar, like a cable box's: the whole width of the player, flush
  with the bottom of the window or sitting right on the control bar (its colour, a thin line on top, a soft shade
  above it over the picture), in three columns: the channel (its logo big, number, name, a star for a favourite, its
  group), the programme (Live, Earlier, Later or Archive; its title; its hours, progress and time left; the episode
  and category; two lines of its description; what is next) and the side (the time now, the catch-up days, Watch,
  Remind Me or Back to Live, the keys of the shortcuts; under the pointer, the buttons that do the same). Mirrored
  in right-to-left languages; the banner modes and the description, progress and next settings work as before.
- Settings > Video as the design: the Picture rows (hue, brightness, contrast, saturation, gamma, Reset) are there
  without a video too, set on the saved values ("Play video to adjust and preview the picture" before); "Stop the
  screensaver during playback" is a toggle (on: always, off: never).
- Settings opens faster: the subtitle fonts and the optical drives are listed only when their rows ask for them
  (by [@SHR1F](https://github.com/SHR1F), [#51](https://github.com/KuchiSofts/vlc-redesign/pull/51)).
- Windows: a video no longer waits for the graphics driver's warm-up (started while the interface loads) before it
  starts ([@SHR1F](https://github.com/SHR1F), [#50](https://github.com/KuchiSofts/vlc-redesign/pull/50)).

### Fixed

- **Windows: grey strips on the right, left and bottom of the window, and no window buttons, after VLC was closed
  in full screen** ([#48](https://github.com/KuchiSofts/vlc-redesign/issues/48)): a window closed in the interface's
  full screen (F11, a double click on the video) opened in full screen again without the full screen being held, so
  the window's frame kept the room of its resize borders inside the screen. The restored full screen is now held from
  the start: it fills the screen, and Escape, F or F11 leave it with the title bar and its three buttons. Reported and
  fixed by [@SHR1F](https://github.com/SHR1F) ([#49](https://github.com/KuchiSofts/vlc-redesign/pull/49)).
- Live TV: in right-to-left languages the hours of a programme read from its start ("22:00 – 23:30") in the banner
  and in the programme's details (they could show the end first next to Hebrew or Arabic text).
- Android: back from a video in a light theme, the library's cards keep their light colours (the player's night
  mode changed the resources the whole app shares).
- Android: a folder's card counts its contents with the design's folder icon, read out in words by screen readers
  (a placeholder was read aloud).

### Technical

- VideoLAN's VLC merged up to `1e8e165eb6` (2026-11-05: the list models' limit and offset, a medialibrary option to
  turn network discovery off, which the redesign's own rule now respects: discovery only with a folder on the
  network and never with the option off).
- Volume meter: `maininterface/qml/VolumeMeter.qml` (over the whole window: player, fullscreen, library with
  the mini player), `redesign/volume-meter-position` (0 to 4, `MainCtx.volumeMeterPosition`). The interface sets
  `intf-volume-meter` on the instance and `vlc_player_osd_Volume()` (src/player/osd.c) then draws nothing on the
  video; `MainCtx.volumeSliderActive` (a bar's slider under the pointer or dragged) keeps the meter away while
  the slider shows the value itself. The wheel's volume steps still come from whole notches (120 units summed):
  a touchpad's smooth scrolling makes no jumps.
- `MainCtx.tvKeyText(action)`: the name of the first key the shortcuts give to an action of live TV, for the bar's
  key hints. `IdleScene.qml`: three timers (no animation runs between two steps).
- `win64-docker.ps1 -Lint`: one changed QML file was splatted letter by letter ("not part of any QML module"); new
  `-LintFiles` (the files to lint) and `-LintBase` (lint what changed since a revision, such as `main`).
- Android: the app is 0.5.3, its *What's new* card in 62 languages. Samsung TV: Juxto Media Player (then Redesign Player for TV) 0.5.3
  (`Redesign-Player-for-TV-0.5.3-source.zip`; the app's update check reads this project's releases).

## [0.5.2] · 2026-11-02

### Added

- Linux: the AppImage updates itself from the app, as on Windows: the release's AppImage of the same architecture is
  downloaded, checked against the release's SHA256SUMS.txt (its signature checked with the system's GnuTLS, the same
  ECDSA P-256 key as Windows), put in place of the running one, and VLC opens again where it was. The other Linux
  packages (tar.xz, Flatpak, distribution packages) still open the release page.
- Android TV (and Settings > TV interface): the first pass of the design: the sidebar, the page and the cards in the
  design's dark palette, Inter, and an accent frame around the focused card (it was VLC's orange and blue).

### Fixed

- Android: the mini player's buttons (shuffle, previous, play, next, repeat) stay left to right in right-to-left
  languages, as the design has them, without covering the title.
- Android: a video file opened from Open Network Stream (or Recent streams) showed no subtitles: it started without
  video and libvlc chose no subtitle; the player also restored a "no track" id as the subtitle track. Both fixed.
- Android: the subtitle font of Settings (serif, monospace, casual, cursive) had no effect: libvlc finds fonts through
  fontconfig, by their own names; the generic name is now resolved from the device's font list.
- Android: a long press on a stream of Open Network Stream played it instead of opening its menu.

### Technical

- VideoLAN's VLC merged up to `8a47770f63` (2026-11-02: a check of HEIF grid offsets).
- Android: the app is 0.5.2 (versionCode 3070270), its *What's new* card in 62 languages.

## [0.5.1] · 2026-11-01

### Fixed

- **Linux: no stop with hardware decoding on a system without libEGL** (a server, a minimal install, X11 through
  GLX): VA-API's link to OpenGL called EGL functions that GLX only pretends to have, and VLC stopped at the first
  H.264, HEVC or VP9 video. It now leaves that link out there and decodes as it can. Found on an Intel UHD 600
  server with `--dec-dev=vaapi_drm`.
- **Windows: the window no longer shrinks at each start when VLC is started minimized** (a shortcut set to *Run:
  Minimized*): it lost 16 × 8 px and moved 8 px every time, as its borders were never measured. Started normally it
  kept its size.
- **The switches of Settings are real switches for screen readers.** Narrator and other tools read them as check
  boxes without a state and could not switch them; they now say ON or OFF and switch them (UI Automation's Toggle),
  and the choices of two or three (theme, layout direction, startup volume, the TV groups) are radio buttons. A
  change refused by VLC shows the state it kept.
- **Android: TalkBack reads the switches of Settings** as switches, ON or OFF (they said nothing of their state).

### Added

- **Android: the app tells you when a new version is out.** Once a day it looks at the latest release here; when
  it is newer, *Download* gets the APK (Android installs it over the app, your settings and library stay), *What's
  new* opens the release page, *Skip* leaves that version out. Nothing is downloaded by itself. Switch it in
  *Settings › General* or in the welcome's privacy step. (0.5.0 has no such check: install 0.5.1 by hand once.)

### Technical

- Android: VideoLAN's VLC for Android merged up to `b52bd1585` (its remote access 0.26.0); the app is 0.5.1
  (versionCode 3070260), its *What's new* card in 62 languages.
- The release notes tool writes the tables of every platform (Windows, Linux, macOS, Android) from the files of
  the release, with an optional intro (`release-intro-X.Y.Z.md`): 0.5.0's Linux, macOS and Android tables were added by hand.
- A test round of 0.5.0 on Windows: 41 files of 35 formats play (first picture in about 0.3–0.5 s, a seek in
  0.2 s, 4–13 % of one core with hardware decoding), it starts in 0.7–0.8 s with 168 MB and quits in 0.2 s, the 14
  pages of Settings show in 50–180 ms and their 83 switches switch and save.
- Checked after 0.5.0: the small update from 0.4.1 in the app (Update now, Restart now: 499 files, the folder then
  identical to 0.5.0's, reopened by itself); the Linux AppImage plays H.264, HEVC, VP9 and AV1 on an Intel UHD 600
  server; the menus' dialogs open and close with no QML warning.
- The Windows and Linux builds free disk space on GitHub's runner first (an ARM64 Windows build and a Linux
  Flatpak export ran out of it).
- The Apple Silicon build runs on GitHub's `macos-15` (`macos-14` is retired on 2026-11-02).

## [0.5.0] · 2026-10-31

### Added

- **The Android app, VLC Media Player Redesign for Android** (its first release, an APK on this release's page; not
  on Google Play): VLC for Android with the design's Home, library, player bar, Customize Player, casting, effects,
  recording, Live TV and the tablet layout, and the designer's ideas (the subtitle sync timeline, subtitle settings
  per series, the waveform seek bar, frame previews, pins in *Edit Sidebar*). Its package
  `org.kuchisofts.vlcredesign` installs beside VLC; its source is
  [vlc-redesign-android](https://github.com/KuchiSofts/vlc-redesign-android).
- **Pin a folder or a playlist to the sidebar** (proposed by Juxtopposed): *Pin to Sidebar* in the menu of a
  folder (and of the folder page) and of a playlist. A pinned one is a row of its own, opened in one click, moved
  or hidden in *Edit Sidebar* like the other pages; *Unpin from Sidebar* in its right-click menu.
- **The on-screen messages name the shortcut that made them** (proposed by Juxtopposed): "Volume: 115%" with
  "Up" under it, "Aspect ratio: 16:9" with "A", "Subtitle size 110%" with "Ctrl+Mouse Wheel Up". A change made
  from a menu or a button shows no shortcut.
- **Choose the audio output device on Linux and macOS too**: *Settings › Audio › Output device* lists the devices
  of the output in use (PulseAudio, PipeWire, ALSA, Core Audio), as Windows had them.
- **Subtitles from the internet for a whole folder, season or playlist** (proposed by Juxtopposed). *Add Subtitles →
  From the Internet* searches every video the way the player searches the one playing, two at a time, in your
  subtitle language (else the second one): each shows the subtitle made for that very file, or the best one for
  its title and episode with the others in a dropdown, or that none was found. *Download* links the chosen ones to
  their videos: they load when each one plays, shown as found online with their service.

### Fixed

- **The startup volume goes up to 200 %** ([#30](https://github.com/KuchiSofts/vlc-redesign/issues/30)). In
  Settings › Audio › Startup volume, "Always start at" fell back to 125 % on Windows; it now keeps any value up to 200 %.
- **AV1 closed captions** (from VideoLAN): AV1 videos decoded by dav1d show their CEA-608/708 captions again.
- **Linux: H.264 no longer closes VLC on some Intel graphics** (seen with an Intel UHD 600 and the iHD driver). When the
  hardware could not decode the video, VLC went on in software with several threads, but tried the hardware
  again in that mode, which the system's FFmpeg refuses by stopping the program. Once the hardware failed for a
  video, it is now decoded in software.
- No warning about a missing graphics cache at the first start of a profile (`pipelines.bin`).
- A rare stop at quit in debug builds (2 runs in 10, after the library pages): a binding gave the library's models
  an empty library while the interface went down; it is ignored now.
- **Linux, the AppImage and the folder: a clear message when the graphics libraries are missing.** On a system
  without them (libEGL: a server, a minimal install) VLC fell back to the terminal and said only "Error opening
  terminal"; it now says what to install (libegl1, mesa-libEGL), also in a dialog on a desktop.
- **Windows: the firewall rule for casting runs Windows' own netsh by its full path.** It was named alone, and
  Windows also looks for a program of that name in the current folder (the folder of a video opened from
  Explorer), where another file of that name would have run with the administrator's approval. A folder name with
  `%` no longer makes the rule for a wrong path.
- **Windows: quitting no longer waits for Windows' question about the firewall** when it was left behind other
  windows: VLC stayed open, unseen, and the next file opened went to it.
- **Updates:** after an update, a very long address of the media to resume (a deep folder in Hebrew, for instance)
  is no longer cut into another file's: VLC opens without it. The list of files an update removes can't name the
  update's own folder (as the interface already checked). A signed update must come from the same publisher and
  the same certificate authority, not only a publisher of the same name.

- **The app names itself VLC Media Player Redesign**: the window and taskbar title, the top bar when nothing
  plays, the tray icon and its menu, About, *What's new*, the title of message boxes and the welcome step said
  *VLC media player* or *VLC* alone. VideoLAN's trademark policy allows a free (GPL) build to use VLC's marks, and
  allows no one to use the name VideoLAN: the README says how VLC Redesign keeps to it. The texts with the name
  keep their translations in every language; the installation's folders, keys and shortcuts keep their names.
- **Linux: the programs VLC opens work again** (the browser, the file manager, D-Bus for the media keys and the
  screen saver). They inherited the libraries of VLC's own folder, and on a newer system than Ubuntu 24.04 some
  failed to start (`dbus-launch`: "version LIBDBUS_PRIVATE… not found"). VLC now finds its libraries without
  changing the environment, and brings fewer of them: D-Bus, ALSA, fontconfig, X11 and the other libraries every
  desktop has come from the system. The AppImage and the folder also play videos on a system without VA-API (they
  did not decode H.264 there: no video), on the CPU.

### Security

- Private vulnerability reporting is turned on for the repository, as `SECURITY.md` says.
- The workflows' actions are pinned to commits (Dependabot keeps them current), the release job's Python packages
  and Inno Setup are checked against their hashes, and the jobs get a read-only token unless they need more.
- Code signing, once it starts: both Windows architectures (x64 and ARM64), and a release-signing run accepts
  only a valid signature by the expected certificate (`SIGNPATH_CERT_THUMBPRINT`).

### Technical

- The version being prepared is 0.5.0.
- New workflow *Tests*: the parsers of Live TV's playlists, guides and Xtream answers, of the subtitle cues and of
  the subtitles' encodings run under the address and undefined-behaviour sanitizers, and the updates' signature
  check is tried against the latest release and a changed copy of it. A failed test of the Windows launch tests
  shows its reason on the run's page.
- The weekly VLC merge builds every platform (it built Windows only).
- Merged VLC master up to `c7834066e2` (2026-10-31): AV1 closed captions (above); before it, up to `5ccc5fa83f`, 2 commits: the native macOS interface shows a no-results view
  for an empty group search (not used by VLC Redesign, whose macOS app draws the Qt interface), and DVD-Video
  folders and images opened with dvdread show and seek the time from the disc's timeline and time map.
- The Linux workflow builds the Flatpak (`vlc-redesign-X.Y.Z-ARCH.flatpak`, x86_64 and ARM64) from the same tarball
  as the other packages, and its test installs it with its runtime from Flathub, prints the version and plays a clip.
- The roadmap has the progress of each program and the Android app's next steps, and the wiki has a *Roadmap*
  page with the same; the upload check keeps the two word for word alike.
- Android: a link to a network stream opened from another app plays without the storage permission (it opened
  Android's *All files access* settings first).
- A new README: download buttons for every file of the release, the tour, a grid of ten highlights, the films of
  each platform, the download table, the platforms and the roadmap, then documentation, building and credits.

---

## [0.4.1] · 2026-10-30

Windows on ARM64 joins Windows, Linux and macOS: a native ARM64 build for Snapdragon PCs, and the fix that made
it start.

### Added

- **Windows on ARM64.** A native ARM64 build for Windows 11 on ARM64 (Snapdragon PCs), as an installer
  (`vlc-redesign-0.4.1-winarm64-setup.exe`) and a portable zip (`vlc-redesign-0.4.1-winarm64.zip`). Tested on
  GitHub's ARM64 Windows runner: every binary of the package is ARM64, the plugin cache builds, the window opens, a
  clip plays to its end and VLC quits cleanly; the installer installs, starts, plays and uninstalls. It has not
  been run by hand on an ARM64 PC yet. This first ARM64 release has no small update from earlier versions; the
  next versions will offer one.

### Fixed

- **Windows on ARM64: VLC no longer stops a few seconds after it starts.** The ARM64 build (llvm-mingw, with
  Control Flow Guard) had a table of the allowed `longjmp` targets that the compiler never fills, so Windows ended
  VLC at the first `longjmp`, the one of Qt's rasterizer (`FAST_FAIL_INVALID_LONGJUMP_TARGET`). It is linked without
  that table now (`-Wl,--no-guard-longjmp`); the other checks of Control Flow Guard stay. The ARM64 install test no
  longer counts Inno Setup's uninstaller, which is always x86, as a binary of the package.

### Technical

- Merged VLC master up to `9a02ea9b6c` (2026-10-30), 1 commit: the last overflow check of the audio conversion
  filters fixed (`src/audio_output/filters.c`).
- The release check of a `vX.Y.Z` tag compares with the release before it: pushed after `main`, a tag found nothing
  "in this upload" and was refused.

---

## [0.4.0] · 2026-10-30

The first release for Linux and macOS too, next to Windows: Live TV, the designer's icon everywhere, buttons that
show what they opened, Ctrl+wheel for the subtitle size, a border on every window, sharp icons at every scale, and
signed updates.

### Added

- **Live TV.** Watch the channels of your own IPTV provider like on a TV box: **TV** in the sidebar lists them
  with their logos, numbers and groups, what is on now (with its progress) and what is next, your favourites and
  the ones watched last; **Guide** shows the programmes of every channel across the hours, with the line of now.
  Add a playlist link or file (M3U, its guide found in it), an Xtream Codes login (with its films and series), or
  a guide link of your own (XMLTV, several merged), or one of the free, legal channel lists of the **catalog** in a
  click; *Suggest a Service* proposes a new one on GitHub. While watching: Page Up and Page Down change channel,
  type a number, Backspace goes back to the last channel, Enter shows the channel list over the video, and a
  banner shows what is on at every switch. Past programmes play from the archive when the channel keeps one
  (catch-up), *Watch from the Start* restarts the one on now, and a reminder tells when a programme starts. The
  channels and the guide update in the background and work offline; links and passwords stay in VLC's keystore.
  Live TV is an add-on of its own, on by default: *Live TV (IPTV) add-on* in Settings, General turns it off, the
  installer can leave it out, and without it nothing of it shows. Settings, TV has its sources and options. A guide
  is read once into an index kept beside it: VLC starts with the guide ready in about half a second, even for a
  guide of 200 MB. See [Live TV](https://github.com/KuchiSofts/vlc-redesign/wiki/Live-TV).
- **Edit Sidebar.** Put the pages of the sidebar in your order (drag them, or the arrows), hide the ones you do
  not use, or reset them: right-click the sidebar, or Settings, Interface, Sidebar.
- **Subtitles for films only.** A live TV channel or music shows no subtitle files, online search or sync; the
  tracks button only shows when there is a track to choose.
- **Suggest an idea and Report a problem**, at the end of the ⋯ menu and in About. *Suggest an idea* opens a new
  discussion in the Ideas category of GitHub Discussions, with the version. *Report a problem* first shows what the report contains (versions,
  install type, Windows, CPU, graphics adapter and driver, video output and decoding, screens, theme, accent,
  language), with *Copy* and *Open GitHub*, which opens the bug form filled in. Nothing is sent by VLC, and no
  personal data goes in: no file names or paths, no user or computer name, no library, no log.
- **What's new after an update.** The first time VLC opens after an update (the installer, a small update, or a
  new portable copy that took the settings of an older one), a card lists the highlights of the version, from
  this changelog, with *Full changelog* for the release notes on GitHub. It shows once per version, on the
  library: a file opened with VLC plays first, and a new install shows the welcome instead. *Show what's new
  after an update* in Settings, General turns it off. The notes are in English.
- **Follow the Windows accent color**: a switch in Settings > Appearance, under the accent colours (off by
  default). On, the interface, the classic windows, the right-click menus and the two-tone icons take the accent
  colour of Windows and follow it at once when it changes in Personalization > Colors; picking a colour turns it
  off. A colour too dark or too light is brought to the range of the built-in accents so it stays as readable.
  Outside Windows it follows the system accent (the desktop's, or the orange). Profiles keep the choice.
- **Subtitle lines on the seek bar.** While a subtitle file is shown (one you added, one found next to the video, or
  one downloaded by the subtitle search), thin marks on the seek bar show where its lines are, so you can see where
  people talk. The marks follow the subtitle delay, close lines join into one mark, and the part already played
  covers them. Hovering the bar shows the line at that time in the frame preview (or under the time). SRT, WebVTT,
  ASS/SSA, MicroDVD, SubViewer/SBV, SAMI and VobSub (`.idx`) files are read once, in the background, and kept for
  the next time. Subtitles inside the video file and streams that cannot seek have no marks. Settings, Subtitles,
  Timing: *Show subtitle lines on the seek bar* (`qt-seek-subtitle-cues`, on by default, applies at once).
- **Linux (x86_64 and ARM64).** VLC Redesign for Linux, from the same code as on Windows, for any distribution
  with glibc 2.38 or later (Ubuntu 24.04 and later, Debian 13, Fedora 39 and later): a .deb
  (`vlc-redesign_0.4.0_amd64.deb`, 155 MB), an .rpm (`vlc-redesign-0.4.0-1.x86_64.rpm`, 156 MB), an AppImage
  (`vlc-redesign-0.4.0-x86_64.AppImage`, 166 MB, with its `.zsync`) and a folder to run from
  (`vlc-redesign-0.4.0-linux-x86_64.tar.xz`, 126 MB), the same for ARM64 (`_arm64.deb`, `-1.aarch64.rpm`,
  `-aarch64.AppImage`, `-linux-aarch64.tar.xz`), and the checksums in `SHA256SUMS-linux-x86_64.txt` and
  `SHA256SUMS-linux-aarch64.txt`. The .deb and .rpm install next to the distribution's own `vlc`
  (`/opt/vlc-redesign`, the command `vlc-redesign`, the menu entry *VLC Redesign*) and replace nothing of it.
  Live TV is the package `vlc-redesign-livetv` (`vlc-redesign-livetv_0.4.0_amd64.deb`,
  `vlc-redesign-livetv-0.4.0-1.x86_64.rpm`), optional and removable alone, as the installer's component on Windows;
  in the AppImage and the folder it is turned off in Settings. Older systems are refused with a clear message. No
  in-app updater on Linux: install the new package to update. No Flatpak in this release; it comes next. Tested in
  containers on 7 distributions (Ubuntu 24.04 and 26.04, Debian 13, Fedora 41 and 43, Arch with the AppImage) and on
  GitHub's x86_64 and ARM64 runners. See [Install and update](https://github.com/KuchiSofts/vlc-redesign/wiki/Install-and-Update#linux).
- **macOS (Apple Silicon and Intel).** A disk image for each: `vlc-redesign-0.4.0-macos-arm64.dmg` and
  `vlc-redesign-0.4.0-macos-x86_64.dmg`, for macOS 12 Monterey or later; drag *VLC Redesign* to Applications. Its
  settings, library and caches stay apart from an official VLC's. The app is signed ad hoc, not by Apple (no
  developer account yet), so macOS refuses to open it the first time: open it once, then *System Settings ›
  Privacy & Security › Open Anyway* (on macOS 12 to 14, right-click the app › *Open* works too). One unified title
  bar: the red, yellow and green buttons sit at the start of VLC Redesign's own top bar. The Live TV add-on comes
  in the app (Settings turns it off), and About shows *macOS Apple Silicon* or *macOS Intel*. No in-app updater on
  macOS: download the new disk image to update. Tested on GitHub's Macs, both architectures. See
  [Install and update](https://github.com/KuchiSofts/vlc-redesign/wiki/Install-and-Update#macos).
- **Windows on ARM64: built, not released.** In the 0.4.0 tests on a real ARM64 Windows runner it opened its
  window and stopped a few seconds later (a crash in the Qt interface after the media library started), and one of
  the installer's 400 binaries was not ARM64. It comes in a later version; until then the x64 build runs on
  Windows 11 ARM64 under emulation.

### Changed

- **One app icon everywhere: the designer's.** The icon of VLC Redesign is now Juxtopposed's own logo from the
  Figma file (the orange cone), as drawn, on no card: `vlc.exe` and its taskbar button, shortcuts and files, the
  installer and uninstaller, the macOS app, the Linux menus (hicolor 16 to 512 px and the SVG), the UPnP server
  as TVs see it, the web interface, the site's favicon and the README. The small sizes (16 to 40 px) are hinted so
  the cone stays sharp; `.ico` has 16, 20, 24, 32, 40, 48, 64, 96, 128 and 256 px, `.icns` 16 to 512@2x, all from
  the vector (`extras/juxtopposed/make-app-icon.py`). The start page, the player's background and the update
  notice draw the same logo in place of upstream's cone, and the seasonal cones (Christmas, April Fools) are gone.
- **A button shows when what it opens is open** (suggested in [#10](https://github.com/KuchiSofts/vlc-redesign/issues/10)).
  Settings, Languages and tracks, Chapters, Bookmarks, Programs, Cast, HDR, Effects, Zoom, the ⋯ menu, the top
  bar's menu and library buttons and Live TV's channel list light up while their panel, popup or menu shows: the
  accent icon on a tint of the accent, with no border, the same look as a toggle that is on (the small line under
  toggles is gone). On Android the player's buttons and toggles do the same.
- **Ctrl+wheel over the video changes the subtitle size** (suggested in [#10](https://github.com/KuchiSofts/vlc-redesign/issues/10)),
  as in classic VLC, instead of zooming the whole interface. It goes by 10 % near 100 %, then by 25 %, from 25 % to
  500 %, and a short *Subtitle size 120%* message shows it; Ctrl+0 goes back to 100 %. Elsewhere in the window
  Ctrl+wheel still zooms the interface. Both are shortcuts in Settings, Keyboard Shortcuts (*Scale up/down subtitles
  text*, and the new *Zoom the interface in/out* in the Interface group), which can now take a turn of the wheel
  with Ctrl, Alt or Shift. The size stepper of the subtitles panel uses the same steps, and ASS/SSA subtitles now
  follow the size while they play. On Android: Ctrl + mouse wheel over the video, Ctrl+0, and a *Subtitle size*
  slider with Reset in the subtitles tab (ASS/SSA keep their size there).
- **Every window and popup has a border like the main window.** Dialogs (Restore the play queue, confirmations,
  Go to Time, Media Statistics, Plugins, Folder information, What's new, Settings, Keyboard Shortcuts, the welcome),
  menus, the panels that open from the player's buttons (tracks and subtitles, the queue card, cast, sleep timer,
  speed, effects), dropdown lists, tooltips and the seek preview now have the same thin 1 px frame as the main
  window, so they stand out from the dimmed interface instead of melting into it. The classic windows, the
  right-click menus and the "VLC could not start" message take the same colour. It is the grey Windows 11 draws
  around the main window (`#4C4A48`, in the dark and the light theme), now set on every window so that the frame
  looks the same whatever the Windows colour settings. On Linux (X11 and Wayland), where the system draws no frame
  around VLC's own title bar, the main window and the menus draw the same border themselves.
- **Sharp icons at every size.** Every icon of the interface is drawn from an SVG of the design, at the size it
  is shown: sharp at 100, 125, 150 and 200 % Windows scaling and when the interface is zoomed (Ctrl + mouse wheel),
  where they were blurry or stayed small. The player bar's buttons now grow with the zoom like the rest. Some icons
  are a little lighter or heavier than before: they now match the Figma design. The app icon (`vlc.exe`, the
  taskbar, the title bar, the tray) has every size Windows asks for.
- **Every message and question looks like the rest of VLC Redesign.** The ones that were plain Windows boxes are
  drawn as the redesign's dialogs (title bar with its close button, heading, the Cancel button on the left and the
  action in the accent on the right), in the window when it shows:
  - after VLC closed unexpectedly: *Restore the play queue?* ("VLC Redesign closed unexpectedly on 28 October 2026
    at 10:16. Restore the play queue it had?") with *Restore* and *Don't restore*, instead of "The application
    closed abruptly" and Yes / No;
  - the confirmations of the library (delete a file, a playlist, remove from a playlist, discard the filtered out
    items) name their action (*Delete*, *Remove*, *Discard*); renaming a playlist and pasting several links use
    the redesign's field;
  - the login, question and progress dialogs VLC asks for while playing (a password for a share or a stream, a
    certificate), and the error banner at the bottom;
  - the warnings of the classic windows (Media Information, Messages, Convert profiles, media library folders,
    Reset Preferences), as a frameless dialog of the same look;
  - before the interface exists: "VLC Redesign could not start" (invalid options, no plugins) and the Windows
    version check, in a small window of the same design, dark or light as Windows is.
- **The classic windows have the redesign's title bar** (Open, Convert, Media Information, Messages, Bookmarks,
  Advanced preferences, VLM, Program Guide, extensions…): the dark bar of the dialogs with the title in Inter and
  the redesign's icons, minimize and maximize only where the window has them. Moving, snapping, double-click to
  maximize, resizing from every edge, the shadow and the rounded corners of Windows 11 work as before.
- **Go to Time, Plugins and extensions, Media Statistics and Folder information are redrawn** as dialogs of the
  redesign, opened from the same places:
  - *Go to Time* (Ctrl+T) takes a time as the control bar does (1:02:10, 62:10 or 130), with *Start* to go back to
    the beginning;
  - *Plugins and extensions* lists the modules, searchable and sorted by name, capability or score (their
    description on hover), and the Lua extensions with their version, author and link;
  - *Media Statistics*, new in the Tools menu: input, video and audio live, with a graph of the input bitrate over
    the last two minutes, and a button to turn statistics on when they're off;
  - *Folder information* (Info in a folder's menu, which only opened File Explorer): where the folder is, its date
    and size, and how many files, videos, music, subtitles and folders it holds.

- **macOS: one title bar.** On a Mac the window had two bars, the system's title bar and VLC Redesign's own
  below it. Now there is one: the red, yellow and green buttons sit at the start of VLC Redesign's top bar, as in
  other Mac apps, and the window keeps everything macOS gives it (full screen in its own Space, tiling, resizing
  from every edge, its shadow). Drag the top bar to move the window, double-click it to zoom. *Show window
  decorations* in Settings, Presentation brings the separate title bar back.

### Fixed

- Windows: VLC no longer crashes while it quits with the mouse resting over its window (the window's title-bar
  handling read the interface after it was gone; it ended with `0xC000041D` or a heap corruption).
- **Icons sharp at 125, 150 and 200 %.** Every icon of the redesign was drawn for 100 % and stretched at a higher
  Windows scaling (the 1.5 px lines of the queue icon came out 76 % strong over four to six pixels at 200 %): Qt
  draws an image at the screen's density only when the name written in the interface ends in `.svg`, and the icons
  were still named by the PNG files they once were. Now named by their SVG: at 200 % the lines are three pixels,
  two of them full, as the design draws them; at 100 % they match Figma (1.5 px, `#737373` on the dark bar,
  `#4D4D4D` on the light one).
- **Icons as crisp at 125 and 150 % as Qt draws them.** At these scalings an icon whose place falls between two
  screen pixels (a logical pixel is 1.25 or 1.5 of them) was blurred by half a pixel: the queue icon's lines at
  150 % read `32 81 81 32` instead of the `63 100 63` of the drawing. The icons drawn at their size are now copied
  pixel for pixel wherever they sit (no filtering when the size divides into whole screen pixels), without moving
  them; 100, 175 and 200 % unchanged. The Settings sidebar icons and the crop panel's link icon were measured
  against Figma at 100 %: the same amount of ink (not heavier).
- **Cast panel: the arrows no longer stop at *Show the video here too*.** Down from it goes round to the first
  row, Up goes back up the list; opened from the keyboard, the panel puts the keyboard on its first row.
- **Live TV on a DLNA TV: one stream per channel, with its picture and its sound.** A channel restarting its
  picture a few seconds in (after an advert, or the adaptive stream changing its format) made a second stream,
  which the TV loaded again; now the new picture goes on in the same stream. A cast started on a channel already
  playing made a stream with the picture or the sound alone, then another with both (or sent the sound only):
  the first stream of a channel now waits up to 3 s for both.
- **Settings, Audio: *Maximum volume* is drawn as the design draws it again.** Since the slider was made to cover
  VLC's whole range (60 to 300 %), its scale started at 60 % under a label reading 100 %, and 200 % stood right of
  the middle. The slider keeps the design's 100 to 300 % and widens only for a value set below 100 % elsewhere (the
  same for the OSD duration). Found by the final 1:1 check against the Figma frames (Settings - audio, 3073:15879).
- **Online subtitles are loaded by themselves only for the right film.** The automatic search took the title it
  guessed from the file name: a clip named `silent.mp4` got the subtitles of *Silent Hill*. A subtitle now loads by
  itself only when it was made for that very file (the services know it by its fingerprint) or the title is sure:
  one you chose, or the same title with its year, its episode, or of two words or more. A guess from a name alone
  stays in the subtitles panel's list, to pick if it is right.
- **Live TV leaves nothing in the library, also for channels behind a playlist.** A channel whose address is
  itself a playlist (some Plex channels) was saved to the library under the address it pointed to, and showed in
  *Continue Watching* named by that address's query (its access token). What a channel opens now stays out of the
  library and the history, as the channel itself.
- **Screen readers and the keyboard.** Every button and field of the main window, the player bar, its panels, the ⋯
  menu, the library, the TV page and the dialogs has a name (the Settings search field had none); the redesign's
  dialogs are announced by their title (they were unnamed windows); and Tab no longer stays in the multi-line fields
  of *Open Network Stream* and Live TV's sources: Tab and Shift+Tab move to the next and the previous control.
- **Live TV: *All* counts the channels shown.** The *All* group read 5,891 while the page and its list had 5,881:
  it also counted the adult channels, which only show when *Settings › TV* shows them. *All* and the groups now
  count what the list shows, and follow that switch at once.
- **Casting a live TV channel crashed VLC.** A live channel (or any HLS or DASH stream) cast to a Chromecast crashed
  VLC when it ended: changing channel while casting, stopping the cast, quitting. Zapping while casting now works,
  and a channel that restarts its picture after an advert makes the TV reload it once, not twice in a second
  (once with the sound only).
- **Quitting while casting took 16 seconds** and left the Chromecast playing on its own. VLC now quits in about
  2 s and the TV goes back to its idle screen; a playlist cast to its end still shows each film to its last picture.
- **The cast list keeps looking while it is open**: a TV turned on shows up, one turned off goes (it searched for
  20 s only, then showed what it found until it was opened again). After a few seconds with no device it says so.
  A device hidden from the list stays hidden when the network finds it under its short name (a Chromecast is named
  with and without its model). With *Discover cast devices* off, VLC no longer searches by itself while a video
  plays.
- **The casting screen**: on the window's dark (or light) background instead of a flat grey, with the file name
  when the media has no title; the subtitles button stays in the bar while a video plays on the TV (the subtitles
  are chosen here and the TV follows).
- **The cast list in Hebrew and by keyboard**: a device name in Latin letters sits on the reading side with the
  Hebrew rows (it sat at the far end); the arrow keys move from row to row; *Show the video here too* is greyed
  while a Chromecast plays (it has no picture here).

- **Live TV: Page Up, Page Down, the numbers and Backspace change the channel.** VLC's own shortcuts got these
  keys first: Page Up restarted the stream instead of going to the next channel. While a channel plays, the keys
  of the TV now come first; every other key keeps its shortcut, and outside Live TV nothing changes. The keys of
  the channels (next, previous, last channel, channel list, banner) are in **Settings › Shortcuts**, group *Live
  TV*, and can be changed there.
- **Backspace no longer closes VLC** when the player was opened with a file and a message (such as *Restore the
  play queue?*) was over it: the player's "back" went back from a history that was still empty.
- **Hebrew and Arabic: a text not yet translated keeps its punctuation at its end.** *Advanced options...* showed
  its dots first, a label its colon first; such texts now read left to right inside the right-to-left layout.
- **Open Media › Capture Device: the video and audio device lists line up.**
- **Live TV guide: no air date where the episode goes.** Pluto TV's guide showed *19990101080000 +0000* under its
  programmes; the episode (*S17E52*) shows now.
- **No QML error when *Open File(s)* or *Open Folder* is chosen from the ⋯ menu** (seen at zoom 2): the system's
  dialog opens once the menu has closed.
- **No QML warning when Customize Player opens at zoom 1.5 or 2** (`QQuickItem::stackAfter: Cannot stack ...`):
  the lines drawn above the rows of the player bar while it is customized are made inside the bar's background.
- **The classic windows are translated again, and Live TV can be.** In every language, the texts of the classic
  windows read English (Open Media's *Capture mode*, *Device Selection*, *Options*, *Show more options*, *Advanced
  options...*, Convert, Media Information...): the list of texts to translate was made without them, so their
  translations were dropped. The texts of Live TV (the TV page, the guide, the TV sources and their catalog, the
  banner over the video), *Go to Time*, *Plugins and extensions*, *Media Statistics*, *Folder information* and
  *Edit Sidebar* never reached that list. All of them are in it now, and the new texts of 0.4.0 are translated in
  the 72 languages, the five Live TV shortcuts included.
- **No QML error when the player closes while its library panel opens** ("Object destroyed while one of its QML
  signal handlers is in progress", seen in Hebrew): the panel is made in the background.
- **The mouse wheel changes the volume again, and the volume never reads "-100 %".** With an audio output that
  has no volume of its own (the *File* and *Dummy* outputs of Settings, Audio), the wheel over the video and over
  the volume slider did nothing and the slider's value read *-100 %*. Those outputs now apply the volume to the
  sound themselves, so the wheel, the keys and the slider work from 0, and a volume not known yet shows as a dash.
- **About: the name is never cut.** *VLC Redesign* read *VLC Redesi…* (and *VLC …* in German); the update button
  now goes under the name when a translation needs the room. The credit lines wrap as sentences with their links,
  and the system badge is readable in the light theme.
- **Buttons no longer melt into their dialog.** *Cancel*, *Close*, *Licenses & authors*, *GitHub*, *Don't
  restore*, the Settings buttons (*Browse*, *Reset*…) and the classic windows' buttons drew in the colour of the
  panel under them; they have the window's frame colour around them now, in both themes. Icon buttons stay as
  they are. In the light theme the classic windows' selected tabs, rows and main buttons write their text in a
  darker accent, readable on the pale tint.
- **Subtitles in every language read right, whatever their encoding.** A subtitle file saved in an old encoding
  (Hebrew Windows-1255, Arabic 1256, Russian 1251 or KOI8, Greek, Turkish, Polish and Czech, Baltic, Vietnamese,
  Thai, Japanese Shift-JIS, Chinese GBK or Big5, Korean…) showed as gibberish unless the interface was in that same
  language. VLC now recognises the encoding by itself, from the text, the language in the file name
  (`movie.he.srt`) and your preferred subtitle language; UTF-8, UTF-16 and UTF-32 files are read as before. It
  works for SRT, MicroDVD, ASS/SSA, SAMI, WebVTT, the text tracks inside videos and the subtitle lines on the seek
  bar, on every system. *Settings › Subtitles › Encoding* still forces one when you choose it. A character that
  cannot be read shows as `�`, never as a wrong letter.
- **Hebrew and Arabic ASS/SSA subtitles in the right order.** Their full stops, question marks, brackets and
  numbers showed on the wrong side of the line (ASS subtitles were laid out left to right, as the old VSFilter did);
  they now read as SRT subtitles always did.
- **Picture subtitles (DVD, Blu-ray, DVB) stay smooth** on Windows when the video is scaled with the *Point*,
  *Video processor* or *Super Resolution* upscaler: they were blocky there. Text subtitles were already drawn at the
  size of the screen and are unchanged.
- **Light theme: the classic windows' title bar matches the other dialogs.** The classic windows (the
  ones from VLC's older interface, in the redesign's look) had a darker grey title bar (`#9C9C9B`) than the
  redesign's own dialogs; it is the same light grey now (`#DEDEDE`). Nothing else looks different: the 228 places
  where a part of the interface asked for its own light colour and the general light colours won were each checked
  against the Figma *Player - Light* frame, which draws the general colour wherever it shows one (for example
  *15 items* `#6B6B6B`, the times and the folder name `#2E2E2E`), so they now ask for that colour. A light colour a
  part asks for now wins over the general ones, and `design/tools/check_qml.py` fails when one differs from them
  without being listed. The decisions, with the Figma evidence: [design/light-theme.md](design/light-theme.md).
- **The playback speed button can be added to the bar again** ([#9](https://github.com/KuchiSofts/vlc-redesign/issues/9)).
  Dropped on a bar in Customize Player, it left an empty slot that could be neither seen nor removed. The teletext
  button had the same fault. A control that ever fails to load now shows a placeholder that can be dragged out.
  Thanks to @Brackets124 for the report. Every control type was then put in the bar: the folder name after the
  thumbnail stayed hidden (the centre zone measured its room by its own shown controls), the aspect ratio box was
  empty, and the zoom icon was stretched; all three are fixed.
- **Colours of SD video on Windows.** Untagged or BT.601 SD video showed shifted colours with Direct3D 11 (pure red
  came out as (239,4,0)); it now shows as the source, as with OpenGL. HD and HDR are unchanged.
- **Subtitles in older encodings** (Windows-1255 Hebrew, 1251 Russian, 1256 Arabic, Shift-JIS…) downloaded online
  show correctly again instead of as garbage.
- **Installer:** after an all-users install or update, VLC no longer restarts as administrator, and such an install
  no longer creates one shared profile every user can write to (each user gets their own). "Install for everyone"
  keeps the command-line switches; an upgrade keeps your default-app choice working; uninstall removes every file.
- **Updates:** a failed roll back is no longer reported as success; long paths, case-only renames and "nothing to
  apply" are handled; downloads must come from this project's releases, and a signed copy only accepts updates
  signed by the same publisher.
- **Updates are signed by the project.** From 0.4.0 on, every release's checksums carry a signature by the
  project's own release key, and the app installs an update only when that signature is good: a release put on
  GitHub by anyone else (a stolen account or token) is refused with a message, never installed.
- **Casting:** a TV marked unreachable can be retried; a failure to build the stream shows a message instead of
  "connecting" for ever; one file the TV couldn't read no longer makes every later one be converted; quitting
  right after a TV disappears is much quicker; a Chromecast seen two ways no longer vanishes when one goes;
  devices can be hidden from the Cast list (right-click) and shown again.
- **Profiles and settings:** switching profile applies its hotkeys, repeat and shuffle at once; one failed write no
  longer breaks saving for the rest of the session; "Reset all settings" also resets the profiles; sliders cover
  the whole valid range (maximum volume, OSD duration); a refused value in a text field is put back.
- **Library and dialogs:** Open Network Stream saves its links into the named playlist; the folders row of Home
  works with the keyboard; "See all" on folders no longer changes the Videos grouping for good; the waveform
  follows the pointer while dragging; delete and remove always ask first; menus are mirrored in right-to-left
  languages; menus follow the interface scale.
- **Windows proxy:** LAN and localhost addresses go direct again, and exceptions with `*` work as in Windows.
- **Translations:** the 72 languages on Weblate have every text of VLC Redesign again, the settings' help of
  VLC's newer options included; about 80 wrong translations fixed where they show (Hebrew "decoding" that said
  encoding, Persian and Malay key names in English, a reversed Arabic help text…); the Cast list's "Show N hidden
  devices" has its plural forms. The Estonian and Swedish translations made on Weblate are in: thank you, Priit
  Jõerüüt and bittin. Everyone who reported or translated is credited in [CREDITS.md](CREDITS.md#community).
- **Linux:** the zoom control's list showed its levels cut ("1:..."), now their names; with the System theme on a
  desktop that tells no light or dark (no portal setting, X11 window managers) the menus and dialogs were dark over
  a light interface, now they follow it; on X11 the shadow around the window no longer catches the clicks meant
  for the windows below. Going from file to file no longer makes VLC's memory grow by about 90 MB a minute
  (360 MB to 1 GB in 8 minutes): glibc kept the freed pictures of every thread; it now stays near 480 MB.
  An AV1 file no longer makes VLC quit on Ubuntu 24.04 with a recent Intel GPU: VA-API decoding of AV1 crashed
  inside FFmpeg 6, so dav1d decodes AV1 there. On Wayland with Intel or AMD graphics the video was drawn from
  the left with no black bars, the desktop showing through beside it; it is now centred over black.
  The packages: on Debian 13 (and any distribution with a newer Wayland) VLC quit at start on Wayland, as it
  brought Ubuntu 24.04's Wayland libraries, older than the ones the system's graphics driver needs; it now uses
  the system's. On a minimal install without the VDPAU library nothing played; it comes with VLC now. Removing the
  .rpm on Fedora no longer leaves empty icon folders behind. A TV channel without a logo no longer puts a warning
  in the log. On Wayland with Weston 14 or later (Debian 13, Ubuntu 26.04, Fedora 41 and 43, Arch) VLC hung at
  the end of every video, waiting for a picture the compositor never gave back; it now closes at once. The
  Flatpak checked all its plugins again at every start (its plugin list was out of date); no longer. The
  packages bring the system's certificates (on a minimal install every HTTPS access, the TV catalog among them,
  asked about an insecure site), and on Ubuntu 22.04 or Debian 12 the AppImage and the folder say that they need
  glibc 2.38 instead of failing with the loader's error.
- **Smaller fixes:** idle HTTP stream clients time out (DLNA streams excepted), stopping a stalled network stream no
  longer hangs, the VU meter reads the whole signal, Lua scripts saved with a BOM load, a TS stream's clock no
  longer jumps when a track is removed, and more (the full list: the review report).

### Technical

- CI: the launch test keeps a full crash dump, and the build keeps the symbol maps of the stripped binaries.
- `win64-docker.ps1 -Quick` after a new prebuilt contrib archive: the contribs were removed and not unpacked again, so
  configure stopped without Lua; such a run is now a full one.
- Merged VLC master up to `9f393e5719` (2026-10-29), 6 more commits: HDR static metadata through the Windows swap
  chain and the VideoToolbox decoder, and the end of a legacy MinGW check in `d3d11_surface` (its `CAN_PROCESSOR`
  switch is gone: the processor scaler and the release of its output view now always build).
- Merged VLC master up to `12023233ef` (2026-10-29), 4 commits: mpg123 1.33.7 in the contribs (and its FPU code on
  every ARM64), the Qt build's moc include folders (`static_dirs.py`) and a missing medialibrary header in
  `Makefile.am`. Nothing of the redesign needed a change; built and tested again (tours, subtitles, Live TV).
- **The icons ship as SVG only.** The 303 PNG files of `pixmaps/redesign` (every one had its SVG, of the same
  size) are gone from the app: the icon interceptor and the image provider go by the SVG alone, the `.png` names
  stay the icons' ids. The PNG exports of Figma are kept in `design/icons`, where `sync_assets.py` and
  `icon_svgs.py` read them.
- **The source of every release.** `make-release.ps1` writes `vlc-redesign-X.Y.Z-source.tar.gz` (the commit
  packaged, `git archive`), lists it in the signed `SHA256SUMS.txt` and stops if the tree has changes or the tag
  names another commit; the release notes link it, the portable zip says where it is, and
  [SOURCE.md](docs/SOURCE.md) has the libraries of `contrib/` and the written offer for their source.
- **`DEMUX_GET_LENGTH` with its second argument.** Since upstream's d3a2408afa the adaptive demux writes the live
  state through a second `bool *` whether the caller passed one or not. The Chromecast demux filter (and the chained
  demux) asked with one argument: the bool went to whatever followed, the filter's own logger pointer, and the
  input crashed in `module_unneed()`'s log at its end (found with cdb: the filter's logger read as `0xabababab`;
  a hardware write breakpoint showed `PlaylistManager::doControl` writing it). Both now pass it.
- **Chromecast output: held again after a stream restart.** When the picture or the sound is removed while the
  other stays (an ES restart), the blocks wait as at the start of a media until both are back (`held_again`): one
  new chain, one `LOAD`. The end of the media plays to the end only after the input's EOF (`cc_eof`): at quit
  the interface goes before the input and could not say that the user stopped.
- **Renderer list**: `StartScan()` clears what the previous discoveries found (`ItemEntry::copies`: they do not
  remove their items when they close), so a device a new discovery loses goes during the scan; `isDevice()`
  matches a hidden name either way round (with or without the model in parentheses); `prepare()` honours
  `redesign/discover-cast-devices`.

- **`po/vlc.pot` with the `.ui` forms and every file of the redesign.** xgettext cannot read Qt Designer forms;
  VideoLAN's `vlc.pot` takes their texts from the `ui_*.h` of a build. `extras/juxtopposed/translations/ui-pot.py`
  writes them as a POT of their own (references to the `.ui` file and line), merged with xgettext's by
  `msgcat --use-first`: 375 texts of 22 forms, whose translations `msgmerge` brings back from the catalogs'
  obsolete entries. `po/POTFILES.in` lists the 37 files with translatable texts that VLC Redesign added or
  changed and that were missing (Live TV, `SettingsTv.qml`, the redesigned dialogs, `SidebarEditDialog.qml`,
  `navigationmodel.cpp`, `modules/misc/iptv/iptv.cpp`...). A `qsTr()` of two concatenated literals is one literal
  (xgettext only reads the first). `po/vlc.pot`: 8,290 texts.
- **Keys before the hotkeys** (`MainCtx.keysBeforeHotkeys`): an item of the interface may take keys before VLC's
  hotkeys and the focused item; the window's event filter asks its `takeKey(key, modifiers)` (done there) and
  `wantsKey(key, modifiers)` (sent on to the items). Live TV over the video is that item while a channel plays.
  Its keys are options of the Qt interface (`qt-key-tv-channel-up`, `-channel-down`, `-previous`, `-list`,
  `-info`, hidden in the classic preferences), listed by the shortcuts model in their own group, without a global
  key, in conflict only with one another. `NavigationHistory::previous()` returns on an empty history.
- **Untranslated texts in a right-to-left interface**: the Qt translator puts a left-to-right mark at both ends of
  a text gettext returned untranslated when it starts or ends with punctuation; the `.ui` texts go through it
  (`Q_` is `QObject::tr` in `Makefile.am`, as uic does for meson).
- **Encoding detection of text subtitles** (`modules/codec/subs_charset.c`): a byte order mark, UTF-16 without
  one, valid UTF-8, else the legacy encoding whose decoding reads most like text (letters of the encoding's script,
  one script per word, letter case, marks after letters, Hebrew final letters, Russian and Greek letter
  frequencies, Thai vowel order, the frequent rows of the CJK encodings, no control characters or undefined bytes),
  the languages of the file name, the track and `sub-language` and the interface code page breaking ties. The
  subtitle demux and the WebVTT demux convert whole files to UTF-8 (`subs_charset_LoadUTF8`, so libass gets UTF-8
  too), subsdec detects the packets of a track that are not UTF-8 (a Matroska "UTF-8" track in Windows-1255), the
  seek bar's cue reader uses the same detection. Test: `extras/juxtopposed/subtitle-charset-test.py` over the corpus
  of `extras/juxtopposed/fixtures/subtitles` (28 encodings, 19 languages and mixed lines, BOM or not, CRLF or LF, five formats,
  files without a language in their name, one-line cues): 212/212 decoded right with glibc iconv (Linux) and with
  GNU libiconv as VLC uses it on Windows.
- **libass: base direction from the text** (style Encoding -1, `ASS_FEATURE_WHOLE_TEXT_LAYOUT`,
  `ASS_FEATURE_BIDI_BRACKETS`): right-to-left lines follow the Unicode bidi algorithm, as freetype does;
  left-to-right lines are unchanged.
- **direct3d11: subpicture regions get a bilinear sampler of their own**; they were drawn with the sampler the video
  quad left bound (a point one with the point, processor and super resolution upscalers). Measured on captures:
  text subtitles are pixel for pixel the same (they are rasterised at the display size and drawn 1:1), PGS drawn
  with `--d3d11-upscale-mode=point` now matches the linear mode.
- **Every upload checked for the whole project.** `extras/juxtopposed/release/release-check.py` checks the version,
  the changelog, the roadmap and the plan, the README, the platforms and the website, the wiki, the design tokens,
  the translations, VideoLAN's master, the credits and every open issue; the pre-push hook runs it for every push
  to this repository (a `vX.Y.Z` tag as the release of X.Y.Z) and `make-release.ps1` before packaging.
  [docs/RELEASE-CHECKLIST.md](docs/RELEASE-CHECKLIST.md) lists the steps around it.
- **macOS port started.** `extras/juxtopposed/macos-build.sh` builds VLC Redesign on a Mac: VideoLAN's prebuilt
  macOS contribs of the newest upstream contrib commit (from source when none), the official Qt 6.8.3 by
  aqtinstall (upstream's macOS contribs have no Qt), VLC configured by upstream's `configure.sh` with
  `--disable-macosx --enable-qt` (the native interface has the higher priority) and libcurl of macOS, then
  `VLC Redesign.app` (`org.kuchisofts.vlcredesign`, macOS 12+, Qt deployed by `macdeployqt`, every library found
  inside the bundle, the icon drawn from the redesign's logo) and `vlc-redesign-X.Y.Z-macos-<arch>.dmg`. It signs
  ad hoc, or with a Developer ID, the hardened runtime and notarization when given one (decision 3).
  `make-info-plist.py` takes upstream's file types, imported rather than exported, with the rank *Alternate*.
  The workflow `build-macos.yml` builds both architectures on every pull request (`macos-14`, `macos-15-intel`:
  GitHub retired `macos-13`) and runs `ci/macos-smoke.sh` (headless playback, the Qt interface for 10 s, no crash,
  no QML warning); it doesn't block a pull request yet. On macOS the window has one unified title bar (below), a
  minimal menu bar sits at the top of the screen, ⌘ reaches VLC's hotkeys as `Command+` (they never
  matched with the Qt interface), CJK text takes the fonts of the interface language, and the updater never
  offers a Windows file outside Windows. The analysis and what is left: `extras/juxtopposed/macos/README.md`.
  Both architectures built and passed the launch test on GitHub's Macs (28 October).
- **Windows on ARM64 build.** `win64-docker.ps1 -Arch aarch64` builds the redesign for ARM64 Windows in VideoLAN's
  llvm-mingw image (`winarm64.Dockerfile`, `vlc-debian-llvm-ucrt:20260611225331`, the image of upstream's
  `win64-arm-llvm` job) with that job's prebuilt contribs (Qt included), UCRT and the Windows 10 API
  (`build.sh -a aarch64 -u -S 0x0A000006`), in the volume `vlc-winarm64-build`, to
  `~\source\vlc-redesign-build-arm64`; a full build takes about 9 minutes here. The redesign's code built for
  ARM64 with clang unchanged; the build scripts no longer assume x86_64 (`win64-docker.sh` reads `ARCH`: build
  and contrib folders, the GCC-only `-lgcc_s` fix, the updater helper built with the toolchain's compiler), a
  git worktree builds too (its main `.git` is mounted), `-Jobs` limits the compile jobs, and a release-mode build
  (`-r`, x64 too) no longer fails at its end on upstream's zip of a folder `-o` never writes. Every `.exe` and
  `.dll` of the package is ARM64 (PE machine `0xAA64`); it has no OpenGL plugins (upstream's ARM64 contribs have
  no OpenGL: video goes through Direct3D 11) and no plugin cache when made on an x64 PC (the copy makes it at its
  first start; an install for everyone makes it during Setup). `make-release.ps1 -Arch aarch64` makes
  `vlc-redesign-X.Y.Z-winarm64.zip` (80 MB for 0.4.0; x64 0.3.1: 107 MB), `vlc-redesign-X.Y.Z-winarm64-setup.exe`
  (45 MB; x64: 59 MB) (the same `.iss` with `/DArm64`:
  `ArchitecturesAllowed=arm64`, the same AppId) and `vlc-redesign-X.Y.Z-winarm64-delta-from-<old>.vrdelta`
  (`make-delta.py --platform winarm64`); `SHA256SUMS.txt` lists the files of both architectures of the version,
  signed as before. The app's updater takes the installer and the small update of its own architecture only (an
  x64 copy keeps the names it always used). The Windows build workflow builds the ARM64 package and runs
  `ci/arm64-smoke.ps1` on a `windows-11-arm` runner (the binaries, the plugin cache, then the launch test); it has
  not run yet, and no ARM64 PC has run the package.
- **macOS unified title bar.** `maininterface/macos_titlebar.cpp` keeps the main window's system frame and makes
  its title bar transparent and untitled, the content under it (`NSWindowStyleMaskFullSizeContentView`), through
  the Objective-C runtime (Qt 6.8 has no flag for it; the Qt plugin links `libobjc` on macOS). The content keeps its
  place on the screen when the style changes, so a saved geometry never grows by a title bar. The top bars (library,
  player, menu bar) start after the traffic lights (`MainCtx.windowButtonsInsetLeft/Right`, read from AppKit, on
  the right in a right to left system language); the redesign's own window buttons are not made on macOS and the
  system draws the resize edges, shadow and border. `qt-titlebar` is now off by default on macOS too. Compiled
  for macOS only for syntax here (Qt 6.8.3 headers, both branches of `objc_msgSend`); the first run on a Mac is the
  public CI at the upload.
- **macOS app and launch test complete for 0.4.0.** `macos-build.sh` requires the Live TV add-on in the app (`-t`
  builds without it; a disk image has no components, Settings turns Live TV off), at least 20 translations, and
  puts the README, licences, credits (Juxtopposed) and the fonts' OFL in `Resources` as the Windows package does;
  it verifies every Mach-O of the bundle is signed. `ci/macos-smoke.sh` also checks the signatures one by one, the
  icon, the translations, the Live TV plugin (loaded: `--list`), the About badge of the processor (*macOS Apple
  Silicon* / *macOS Intel*), the credits and the unified title bar, and captures the main window light and dark
  and About. `build-macos.yml` runs on every pull request and push to main of the public repository (free), and on
  a private one only by hand, Apple Silicon only, within 40 minutes (macOS minutes count ten times there: about
  150-250 of the free 2,000 a month).
- **Windows ARM64 package checks.** `ci/pe-check.py` checks a package without running it: every `.exe` and
  `.dll` has the package's PE machine, every imported DLL (delay-loaded too) is in the package or in Windows, Qt
  and its QML are built into the interface, the About badge, the Live TV add-on, the translations, the credits and
  licences. On the 0.4.0 integration build: the 399 binaries ARM64, every import found (Vulkan's loader comes with
  a graphics driver, as for x64); the x64 build passes too. The Windows build runs it on the ARM64 package. A new
  job `install-test-arm64` makes the ARM64 installer and runs `ci/arm64-install-test.ps1` on `windows-11-arm`:
  silent install, every file of the package installed, the ARM64 smoke test on the installed copy (plugin cache,
  window, a clip played silently), screenshots of the main window and About, uninstall. The `windows-11-arm` jobs
  run on public repositories only, where they are free.
- **Platforms in one file, and a website.** `platforms.yml` is the single source of every platform (status, latest
  version and date, the next version, the files of a release, its page). `extras/juxtopposed/platforms/render.py`
  (standard library only, with a reader for the file's YAML) writes the platform bar and table at the top of the
  README (between `<!-- platforms:start -->` and `<!-- platforms:end -->`), `site/platforms.json` and the platform
  list and download box of `site/index.html`; `--check` fails when they are out of date, `--also-on <id>` prints
  the line `release-notes.py` now ends the notes with, `--build DIR` adds the screenshots of `docs/media` for
  publishing. `site/` is the website: plain HTML, CSS and JavaScript in the app's colours and Inter (a 40 KB
  Latin subset of the app's font), light and dark from the system, the download for the visitor's system (Windows
  on ARM through the client hints; `?os=` to preview another), the design credit, every platform and the project's
  links; no cookies, trackers or requests to other sites. `.github/workflows/platforms.yml` checks pull requests,
  renders on `main` and deploys `site/` to GitHub Pages. About shows *Also on: …* (the other platforms) from
  `site/platforms.json`, built in as `:/redesign/platforms.json` (`RedesignUpdater.alsoOn`): nothing is fetched.
- **Design tokens, icons and fonts in `design/` (`design-1.0`)**, for the other platforms. `design/tokens.json`
  (W3C Design Tokens format, 203 tokens) holds the colours of both themes, the 9 accents and their Dim/Bright
  rule, fonts and line metrics, sizes, radii, icon boxes, shadows, opacities and window sizes, each with its Figma
  node and the places in the code that hold it. `design/icons/` has every icon the app ships (614 files: the Icon
  set's PNG per state with `@2x` and their SVG sources, the SVG and two-tone icons) with `index.json` and a preview; `design/fonts/` the
  modified Inter, DM Mono and their OFL licenses. `design/tools/export.py` writes `design/build/tokens.css`,
  `colors.xml` (Android) and `Tokens.swift`; `sync_assets.py` copies the icons and fonts from the app.
  `design/tools/check_qml.py` (a *Design tokens* job in the Windows build workflow, on every pull request) fails
  when a value in `VLCStyle.qml`, the menu and widget styles or the QML components differs from `tokens.json`
  (205 places), when the light colour map or the accents do not match, or when `design/` is stale.
- **Every icon from an SVG of the design.** Each raster of `pixmaps/redesign` now has its SVG next to it (368):
  the 224 states of the 116 glyphs of the Figma Icon set (42:356), cut from Figma's SVG export of the set by
  `design/tools/icon_svgs.py` (the symbol of the icon's name, the part a two-tone icon shows, Figma's colours of
  the state), and the 41 other pieces (player and window buttons, track, volume and list/grid icons, onboarding
  masks, window corners), each from its Figma node (`design/tools/raster_svgs.json`). Boolean shapes Figma's export
  draws as their outline (save, subtitle, video, window) take the outline Figma fills; cast, absent from the file,
  is drawn after the app's picture. [`design/tools/icon_svgs_report.md`](design/tools/icon_svgs_report.md) compares
  each glyph with its PNG and with Figma's render (51 states are Figma's render, 131 the same drawing, 42 close: the
  PNG was drawn heavier or lighter than Figma, the SVG follows Figma). `icon_svgs.py register` lists them in
  `assets.qrc` and `resources.am`; `design/icons/` carries them. The URL interceptor sends every icon to its SVG
  (the light theme through its provider, with an `.svg` id so Qt asks the size times the device pixel ratio), the
  images showing one draw it at their `sourceSize` (now set from the size shown on the 38 that had none or a fixed
  small one, `Impl.IconImage` and `Impl.ColorImage` included), and the menus, window buttons and message boxes
  draw them through an icon engine (`RedesignIcons`) at each size and scale, cached per size. The PNGs stay as a
  fallback. The unused `grid.svg` (a line) is `line-vertical.svg`.
- **App icon at every size.** `share/icons/vlc.ico` has 16, 20, 24, 32, 40, 48, 64, 96, 128 and 256 px, each
  rendered from the vector (`share/icons/scalable/vlc.svg`, `extras/juxtopposed/make-app-icon.py`); the window,
  taskbar and tray icons take the SVG; the installer's `setup.ico` draws each size at its own size (96 added).
- **Signed checksums (security).** Releases have `SHA256SUMS.txt.sig`: an ECDSA P-256 signature (SHA-256, raw
  r‖s, 64 bytes) of `SHA256SUMS.txt`. The updater downloads it with the checksums and checks it with Windows' CNG
  (`BCryptImportKeyPair` / `BCryptVerifySignature`, `bcrypt.dll` loaded from System32) against the public key in
  `modules/gui/qt/util/redesign_update_key.h` before it reads any checksum. For a release at or after
  `FIRST_SIGNED_VERSION` (0.4.0) a missing or bad signature refuses the update, and the signed checksums must
  name files of that very version; older targets keep the earlier checks. The same-publisher Authenticode check
  stays. `extras/juxtopposed/signing/release-key.ps1` makes the key (`new`; kept DPAPI-encrypted for the
  release PC's user in `%USERPROFILE%\source\vlc-redesign-keys`, outside every repository), signs, verifies and
  exports a backup; `make-release.ps1` signs `SHA256SUMS.txt` (`-NoSumsSignature` in the GitHub workflow, which
  never has the key). `.gitignore` and the pre-push hook refuse key files. `signing/verify-test.c` tests the
  verifier as the app compiles it.
- The button, the placeholder and the high resolution time used the `Popup` and `Control` types without importing
  them (upstream dropped `QtQuick.Controls`); the static Qt of Windows doesn't know them. They come from
  `QtQuick.Controls.Basic` now.
- A two-round code review (105 findings) was checked finding by finding against the code: about 90 were fixed,
  the rest were already fixed, not bugs, or only partly fixable (for instance updates still have no signature of
  their own while the releases aren't code-signed). The build now fails on any `build.sh` error and checks the
  package; the weekly upstream merge gets the Windows build; `.gitattributes` keeps scripts in LF; the minimum Qt
  is 6.8, as the code needs; the Linux and macOS ports get the HTTP backend (libcurl), code-page decoding and the
  language picker.
- Messages: `DialogsProvider::showRedesignMessage()` / `execRedesignMessage()` show a message in the window
  (`RedesignMessageDialog.qml`, hosted by `SetupDialogs.qml`) or, without the interface or while it is hidden, as
  `RedesignMessageBox` (frameless widgets in `RedesignDialog`'s sizes and colours). `questionDialog()`,
  `messageDialog()` and `getTextDialog()` go through it and keep their answers. Before Qt, `bin/winvlc_message.c`
  draws the same design with GDI and DWM (linked with `dwmapi` and `gdi32`). The extension and fingerprint windows
  get `RedesignWidgetTheme`.
- Title bars: `util/redesign_window_frame.cpp`, installed by `RedesignWidgetTheme` on every classic window: a
  widget bar over the window's top contents margin; on Windows a native event filter takes the caption out of the
  frame (`WM_NCCALCSIZE`) and hit-tests the bar as the caption (`WM_NCHITTEST`), as `CSDWin32EventHandler` does for
  the main window. Other systems keep their title bar.
- Tool windows: `dialogs/dialogs/redesign_tools.cpp` (`MediaStatistics`, `PluginListModel`, `ExtensionInfoModel`,
  `FolderInformation`), the dialogs in `SetupDialogs.qml`; `DialogsProvider::gotoTimeDialog()`, `pluginDialog()`,
  `statisticsDialog()` and `folderInfoDialog()` open the classic windows only without the interface (skins).
- **Linux build of the current code** (x86_64, Qt 6.8.3, Docker, `extras/juxtopposed/linux-qt68.sh`): builds with
  no warning from the redesign's code; `linux-bundle.sh` makes a self-contained tarball (VLC, Qt 6.8.3 and the
  libraries of Ubuntu 24.04 it needs) for test PCs, `linux-wslg.sh` runs it on the Windows desktop through WSLg.
  Every control of the player bar (59) was put in the bar, shown and clicked during playback: no QML warning.
- **Linux packages.** `extras/juxtopposed/linux-packages.sh [--arch x86_64|aarch64]` makes from the bundle an
  AppImage (`vlc-redesign-X.Y.Z-ARCH.AppImage`, with update information for the GitHub releases and its `.zsync`),
  a .deb (`vlc-redesign_X.Y.Z_amd64.deb`), an .rpm (`vlc-redesign-X.Y.Z-1.x86_64.rpm`), the versioned tarball,
  `SHA256SUMS-linux-ARCH.txt` and a Flatpak manifest (`org.kuchisofts.VLCRedesign`, KDE 6.8 runtime, written only),
  with appimagetool 1.9.1 and nfpm 2.47.0 checked by SHA-256. The .deb and .rpm install VLC in `/opt/vlc-redesign`
  with the command `vlc-redesign`, a desktop entry with VLC's media types, AppStream metainfo and the logo of
  `design/icons` in the hicolor sizes, so they install next to the distribution's `vlc`; their dependencies come
  from the libraries the bundle takes from the system (glibc 2.38, GL/EGL/GBM/DRM, VA-API, VDPAU). For 0.4.0 on
  x86_64: AppImage 165 MB, .deb and .rpm 155 MB. The bundle no longer has Qt's SQL drivers for database servers
  (their client libraries were missing), is named after its architecture, and `linux-qt68.Dockerfile` takes Qt's
  ARM64 build on aarch64. A new workflow (`build-linux.yml`) builds on x86_64 and ARM64 runners and tests the
  packages on a clean runner: the .deb installed with apt next to the distribution's VLC, the AppImage, and the
  .rpm in Fedora 44, each printing its version and playing a clip to its end without a window or sound.
- Merged VLC master up to `12023233ef` (2026-10-29), 123 commits ([#8](https://github.com/KuchiSofts/vlc-redesign/issues/8)):
- **Linux packages, 0.4.0.** Live TV is its own package (`vlc-redesign-livetv`, .deb and .rpm, recommended by the
  main one); the packages depend on ca-certificates (and hicolor-icon-theme on Fedora) and take libwayland from
  the system; the launcher of the folder and the AppImage checks glibc (2.38) first. `linux-flatpak.sh` makes the
  Flatpak as one file from the same tarball (KDE 6.8 runtime, its plugin cache made with OSTree's file times).
  `linux-pkg-test.sh` installs a package in a clean container, checks its files and libraries, runs a UI tour
  under Xvfb (`linux-pkg-tour.txt`: onboarding, themes, About, Live TV with Pluto TV, a Hebrew subtitle, Hebrew
  right to left), plays a clip on headless Weston, removes Live TV alone, uninstalls and lists what was left;
  every package passed it on Ubuntu 24.04 and 26.04, Debian 13, Fedora 41 and 43, Arch (AppImage) and the
  Flatpak, and apt refuses the .deb on Ubuntu 22.04 and Debian 12 ([the table](docs/qa/0.4.0-ui-audit.md)).
- Merged VLC master up to `6836ae77ae` (2026-10-27), 110 commits ([#8](https://github.com/KuchiSofts/vlc-redesign/issues/8)):
  upstream's own fix for stopping the Windows audio output under its lock, the playlist recovery question shown
  without blocking, the picture-in-picture player aligned to the screen's pixels, a placeholder for a bar control
  that fails to load, mpg123 1.33.7 in the contribs, and the rest of upstream's work.

---

## [0.3.1] · 2026-10-25

Panels that open above their button, subtitle languages that learn, a Languages page in Setup, and a round of
fixes found by documenting every option.

### Added

- Merged VLC master up to `32b160d9e9` (2026-10-28), 9 more commits: VideoLAN fixed the same missing imports of
  #9 with `QtQuick.Templates` and added a *broken control* indicator to `Fallback.qml`; their fix replaces ours
  (our own fallback switch in `ControlRepeater` removed, our hidden-control fix kept).
- **Subtitle languages that learn.** Each subtitle you pick counts for its language. The languages panel lists your
  default and second language, then the ones you pick, the most picked first (marked *Often used*), then the
  video's own. A language you pick about three times is then chosen by itself after your default and second ones:
  VLC shows its track, and the online search looks for it. Older choices fade, so recent habits count most.
- **Setup asks for the languages.** A new *Languages* page: the language of the interface (English, British English and the 72 others) and the default
  language of the subtitles, which follows the interface's until you choose it apart. Right to left, the layout
  toggle is there too. A silent install takes `/UILANG=` and `/SUBLANG=` (for instance `/UILANG=he /SUBLANG=en`).

### Changed

- **Effects, VLC Settings and HDR open above their button**, as the languages and tracks do: a click outside
  closes them, and so does the button, and opening one closes the other. The bar stays while one is open, and
  the video isn't dimmed. The menu and the keyboard shortcuts still open them in the middle of the window.

### Fixed

- **"Subtitl…"**: the name of a tab of the languages and tracks panel was cut short even with room for it.
- **A button removed from the bar can come back.** Customize Player's palette now also offers the bar's own controls
  (Play, Previous, Next, Volume, Languages and tracks, Effects, Play Queue, Fullscreen, A-B Loop, the frame steps and
  the menu), after the design's items: once removed, they could not be added again.
- **Settings that said more or less than they did**: an empty HTTP proxy now uses Windows' proxy, as its field says;
  "Apply to files opened from the file manager" is no longer dimmed (it works alone); choosing a snapshot width no
  longer stretches the picture, and the height's label says that 0 keeps the proportions; "Give VLC real-time
  priority" is named as what it does, *Increase the priority of the process*; *Stop the screensaver* keeps its
  *When fullscreen* choice; the click on the video offers one *Play / Pause* (there were two that did the same).
- **The title of a song stays readable on a bright cover**: the design's grey on dark artwork, near white or dark
  on the rest, measured behind the title.
- **The effects button is named Effects**: it opens the audio and the video effects.
- **The library's title bar kept the last song's name** after playback stopped; it shows *VLC Media Player* again.
- **Windows paths written with "/"** ("C:/Videos/film.mkv", as some apps and scripts pass them) were refused by
  VLC's core; "/" is a separator on Windows too.
- **The welcome's subtitle and online steps** showed an empty player frame behind them; they are drawn on the
  dialog, as the shortcuts step.
- **A log file written with *Log to a file* keeps its last lines when VLC crashes.** Windows wrote the log in blocks
  of 4 KB, so a crash lost the lines that say where it happened; each line is now written at once.

### Technical

- The launch test on GitHub keeps a crash dump of `vlc.exe` (Windows Error Reporting) and uploads it with the logs.
  It crashed once at shutdown on GitHub's runner (exit code `0xC000041D`, Windows Server 2022 without a GPU), and
  passed on the next attempt; 110 runs on this PC and in Windows Sandbox didn't crash.

## [0.3.0] · 2026-10-25

Every language at once (right to left too), surround sound, casting to a TV, memory over long sessions, and the
file name of the player bar.

### Fixed

- **No more "restart VLC" after changing a setting**: 21 of the 24 settings that applied only after a restart apply
  when the settings are saved: the log (on, file, format, details), the web remote (on, port, password, address),
  Last.fm, the keyboard shortcuts and the global hotkeys, the tray icon, the track-change popup, the file name in
  the title bar, the window opacity, pausing when minimized, resizing the window to the video, and the default
  playback speed (also for what plays). The output of HDR applies to the next media. Three need VLC to start
  again, as they decide what it is made of (extra command-line options, a skin, the media library), and say so.
  Settings that needed a restart without saying so apply at once too (the wheel modes, start paused, pause when
  another app plays sound, pause on the last frame), and the classic settings no longer ask for a restart after
  Reset.
- **"Give VLC real-time priority" did nothing** from the settings (VLC read it before loading them): it raises the
  priority of VLC now.
- **"Save a log" stopped after the Messages window was opened once**: the window took the log for the rest of the
  session. It takes it only while open.
- **The log file was emptied** each time it opened again: changing its details or format, closing the Messages
  window, or starting VLC wiped what it had (and the file output's *append* overwrote). It adds to the end now, as
  on other systems (an upstream VLC 4 bug of Windows, since `vlc_open()` uses CreateFileW).
- **Video late after a pause at a speed other than 1x**: at 1.5x, 2x or 0.5x (or after any change of speed), the
  picture ran as long behind the sound as the pause had lasted, dropping frames until the next seek. It stays in
  sync now (an upstream VLC 4 bug: the audio output dated its first report after the pause as if it had played
  through it).
- **Changing the speed no longer skips or freezes the picture**: the video changed speed up to a second before or
  after the sound did, dropping frames when faster and holding one when slower; pressing *faster* a few times
  quickly left the picture almost a second behind the sound until the next seek. The picture changes speed with
  the sound now (upstream VLC 4: the clock learned the new speed only from the next report of the audio output).
- **Settings changed outside the Settings window are kept**: each start put back the settings saved with the
  player profile in use, so the subtitle position and size set from the player (or Shift+Up and Shift+Down), the
  classic preferences, and anything changed before VLC ended unexpectedly, went back at the next start.
- **A language chosen after another one shows all its texts**: from Arabic to British English (or between any two
  translated languages) the interface kept the texts of the first one; only the layout changed.
- **Keyboard Shortcuts and Settings open faster**: Keyboard Shortcuts froze the window for about 140 ms as it
  opened, now about 20 ms (it read its options twice, and its sort translated group names thousands of times);
  Settings about 155 ms, now about 135 ms.
- **Casting: the picture area works with the mouse**: while a film plays on a TV, a click on the player pauses or
  plays it, a double click goes fullscreen, and the wheel changes the volume (they did nothing there).
- **Casting: subtitles change more smoothly**: taking the subtitles off no longer makes a Chromecast load the film
  again, a subtitle chosen goes into the running conversion, and the look chosen in Settings (font, colours,
  outline, shadow, bold, position) reaches the TV while the film plays. A note in the top corner (top right, right
  to left) says which subtitles are now on the TV.
- **Messages on the video in one language**: "Piste Subtitle", "Дорожка Audio" and "Audio delay" in a translated
  interface: the kind of track and of subtitles was inserted in English. Each message is a whole sentence in the
  language now. The shortcuts that make subtitles bigger and smaller also had each other's name.
- **The confirmations of Settings in the theme**: *Reset all settings* and *Clear history* opened a light box
  with OK and Cancel over the dark settings; they are the dialogs of the redesign now, with the action named.
- **Chinese in one font**: Simplified Chinese on an English (or Japanese) Windows drew the characters Windows'
  own fallback font lacked in a thinner, greyer one, in the middle of words. Chinese, Japanese and Korean take
  the fonts of their language now, whatever the language of Windows. Hindi and the other Indian scripts, Sinhala, Thai, Lao, Khmer,
  Myanmar and Ethiopic take the fonts of Windows' own interface (Nirmala UI, Leelawadee UI...): Hindi was drawn in
  a thin serif font where Office had installed Arial Unicode MS.
- **Long translations in Settings**: the two choices of the layout direction were cut in Portuguese; the choice
  widens into the row now, and a long name in the menu ("Конфиденциальность") is drawn a little smaller before
  it is cut. The list of languages names each language as it names itself ("Українська", "Slovenčina",
  "العربية"), no longer with stress marks or in lower case.
- **VLC Redesign kept files in the folders of an installed VLC**: Qt's caches (%LOCALAPPDATA%\vlc\cache) and the
  subtitles downloaded from a link of the subtitle associations (%APPDATA%\vlc\subtitles). They are in its own
  profile now, removed with it.
- **"Install for everyone" in the installer did nothing**: Inno Setup 6.7 refuses to start its own program from
  its code before installing, which that link relied on. It goes through Windows now and reopens the installer
  for all users (Program Files).
- **Long translations no longer break the interface**: texts that are longer in German, Russian or Portuguese, or
  written in other scripts, were cut in the middle or ran over the next control. They shorten with "…" and show
  in full in a tooltip, wrap where there is room, or their button, switch, tab or menu widens; checked on every page
  with a test language 40 % longer than English. The four labels of the player palette with a line break could not
  be translated at all.
- **The wheel over an open dropdown moves it by whole rows**: a notch moved the list by about half a row and it
  stopped between two. It moves one row per notch now, in a short glide, always stopping on a row, in every
  dropdown (languages, presets, audio devices, aspect ratio, zoom...).
- **5.1 and 7.1 sound jumped between speakers**: on a surround device (or a virtual one, such as SteelSeries Sonar),
  voices moved between the centre and the side or rear speakers many times a second, heard as a stutter. Every
  channel stays in its place now (checked for mono, stereo, quad, 5.1, 6.1 and 7.1 sources). 6.1 sound on a 7.1
  device also lost its rear centre channel; it plays on both rear speakers now.
- **Surround films on stereo headphones or speakers**: 6.1 sound came out with channels on the wrong sides, the
  centre of 3.0 and 4.0 sound drowned the front, and the rear speakers of quad, 4.1 and 6.0 sound were lost. Every
  layout is mixed the same way now, as 5.1 already was.
- **A file opened from Explorer while VLC played waited its turn**: double-clicking a second video added it to the
  end of the playlist instead of playing it. It plays at once now (in 0.1 s), and the window comes back in front,
  even minimized. Several files selected together played the last one: the first plays now, the others follow.
- **The first film after installing played under two questions**: Windows Firewall asked to let VLC on the network,
  and the welcome dialog covered the picture. VLC no longer opens network ports at start (the media library looked
  for network shares even with none in the library), and the welcome waits for the next time VLC opens without a
  file. Checked on a clean Windows without a graphics card (Windows Sandbox, 2 GB).
- **Opening a file never hangs, and the first one after installing is quick**: a VLC that stopped answering made
  every file opened from Explorer do nothing; the file opens anyway now. Windows checks a new program for up to 10
  seconds the first time it runs, which held the first window after an install or update: the installer has it
  checked right away, and the preparser no longer holds the window (a file opens in 0.75 s).
- **Memory grew with every media change**, about 70 KB each time: over a day of playlists that is hundreds of MB. The
  interface now stays flat over 400 changes.
- **The file name in the player bar was one media behind**: it showed the previous file for as long as the next one
  played. The title, artist and album of a song no longer stay on the next media when it has none.
- **Starting a video is quicker** when it is decoded by the processor (older formats, or PCs without hardware
  decoding): the video output keeps its Direct3D device for the next video instead of making a new one each time.
- **The TV missed the end of a film**: the last seconds a film had (5.6 s, 11 s with subtitles) were dropped when it
  ended. When the next film of a playlist came while the TV still played (VLC sends ahead of it), VLC moved on and
  cut the end the TV had not shown yet (all of a short film). With a subtitle file beside the film, the TV got
  nothing after the last subtitle, often minutes before the end of the film, when the film started while casting
  (the next one of a playlist, or one opened during a cast). The TV now shows every film to its last picture.
- **Casting started twice**: the TV loaded a film, then loaded it again a moment later and missed its first second,
  at the start of every cast, for the next film of a playlist, and when a film went on from where it was left. Cast
  from the middle of a film, the TV got the sound alone first, and the picture only from the next key frame (4 s
  later in a 4K film). The TV now starts once, with the picture and the sound together.
- **Converting a video crashed VLC**: *Media › Convert/Save* of a video with its sound (any format: MP4, MKV, TS,
  AVI, WebM…) ended in a crash and left a broken file. It is the same in VLC 4 itself; VLC 3 was fine. Every
  format converts to the last picture now.
- **Some video effects crashed VLC**: *Edge detection* always, and *Anaglyph*, *Anti-flicker*, *Motion detection*,
  *Ripple* and *Waves* after the *Puzzle* or *Waves* effect, with a video decoded by the graphics card (most videos).
  It is the same in VLC 4 itself. Edge detection showed nothing; it shows the edges now. 40 effects checked alone and
  in chains.
- **A damaged file stopped the playlist**: a video with broken timestamps played to its end and stayed there, and the
  next file never started (the same in VLC 4 itself). It ends now. 148 cut and damaged copies of 35 formats play
  without a crash or a hang.
- **Quitting after a film took up to 10 seconds** right after installing or updating: when a film stopped, the
  progress bar started its sound analyzer (made for songs) on it, and Windows checks a new program before it runs.
  It runs only for a song now, without holding the window, and the installer has it checked.
- **Films of 50 and 60 frames per second juddered on the TV** when they are converted (shown subtitles, or a format the
  TV can't play): they were brought to 24 frames per second; they go at 25 and 30 now, every other picture.
- **A Samsung TV stopped when a cast was paused**: about 10 seconds into a pause, the TV left the film with an
  error. A paused Samsung TV goes on reading the stream until it has about 5 seconds of the film ahead, and gives
  up when nothing comes for 10 seconds. While paused, the stream now gets a trickle of empty packets (which the TV
  drops), and the TV stays paused. Found and checked on a 2017 Samsung UE55MU8000.
- **A film cast as it is played one second on a Samsung TV**: a film the TV can play without conversion (no
  subtitles shown) went as a fragmented MP4, which the TV took for a one-second file. It goes as MPEG-TS now, and a
  TV that stops such a film right after it began gets it converted instead of an error.
- **A cast started in the middle of a film was timed from the wrong picture**: when the film is converted for the TV
  (subtitles shown, or a format the TV can't play), VLC counted the TV's position from the key frame before the
  place the cast started, a picture the TV never gets. The time shown ran behind the TV by up to a key frame
  interval (6 s in a test film), and at the end the TV stayed on its last picture as long before VLC stopped it.
  VLC now counts from the first picture the TV gets: the time matches the TV, which is stopped right after it
  shows the end.
- **The last fifth of a second was missing in MPEG-TS**: a film converted or saved to a .ts file, or cast to a TV,
  lost its last 0.2 s of picture and sound (894 of 900 pictures, the TV stopped on a picture before the last one).
  They are all there now.
- **The player stopped while the TV still showed the end of a film**: VLC reads ahead of the TV, and it reached the
  end of a cast film about 6 s before the TV showed it: the time went blank (--:--), the seek bar stopped working
  and VLC went back to the library, or on to the next film, while the TV still played. The player now plays on,
  at the TV's time, until the TV has shown the last picture; the next film of a playlist starts after that. Paused
  in those last seconds, the TV keeps them for after the pause (it was stopped during the pause).
- **The subtitles window opened again when its button was clicked to close it**, and so did the menus of the ⋯
  button and of the library's Sort, View and More buttons. A click on their button opens and closes them now. A
  click outside a window or a list only closes it: a click on the video no longer pauses the film at the same time,
  and a click on another button does nothing more (the cast window, the sleep timer, the visualizer, HDR, every
  list of the settings, the language list).
- **The light theme left some windows dark or hard to read**: the tracks and subtitles window, the profiles list,
  the welcome screens, the shortcut windows, the cast and visualizer windows, the mini queue, selected text, the
  player customization and the effect sliders follow the theme now (the dark theme looks the same).
- **Keyboard shortcuts with several keys were cut short**: *Next track* has three keys (N, Shift+>, >) and showed
  "N Shif… >". Each key now shows whole, apart from the others.
- **A stray line in the Disc tab of Open Media**: half a separator under *No disc menus* is gone.
- **Thumbnails never came while VLC was set to start paused** (*Start paused* in the advanced preferences, or
  `--start-paused`): each picture of the library's folders, of the list next to the video and of the seek bar's
  previews waited 10 seconds and gave up. They come at once now. It is the same in VLC 4 itself.
- **Changing some video effects removed all of them**: moving the strength of the spatial blur (and any effect option
  read only as the effect starts) turned every video effect off. It is the same in VLC 4 itself.
- **A file opened paused showed no time**: with *Start playing as soon as a file opens* off, the bar read "--:--" for
  the time and the length until Play. It shows 00:00:00 and the length now.
- **The seek bar of paused music stood still on a jump**: the time changed, the waveform's position did not.
- **Listen Again listed the songs played first first**: the last played comes first now, as in Continue Watching.
- **The rows of the player's menu were not in line** (*Hide player UI* further in than the others).
- **HDR10+ and Dolby Vision said nothing about why they cannot be chosen**: the reason now shows under the pointer
  (Windows offers no way for a player to send them to a display).
- **Settings changed just before quitting were lost**: Settings keeps its changes when it closes (there is no Apply
  button), but quitting VLC with the window still open dropped them. They are kept now.
- **The library beside the video listed Home backwards**: Continue Watching and Listen Again showed the media played
  first first; they come in Home's order now, the videos by their file name as Home names them. *Videos* listed the
  music folders of the library too: it lists the folders holding videos, *Music › Songs* the ones holding songs.
- **Raw video files did not open**: a headerless raw file (.yuv, .cif, .qcif...) never played, and a YUV4MPEG2
  file (.y4m) logged an error before another reader took it: VLC lost the frame rate of the file. It is the
  same in VLC itself. Both open now.
- **The hover of the player's buttons and the time of the seek preview, as the design draws them**: the hover box
  was 2 px short and darker than the design's (white at 6 %), the preview's time 1 px small. Both were the last
  two frames of the design not compared pixel for pixel: all 103 are now.
- **The library panel in a small window**: under about 470 px of height its section icons ran over the player's bar
  (the + over the previous button), and in a narrow window the panel was cut on the right. The icons scroll in
  their column now, and the panel is no wider than the window.
- **The buttons of a narrow player's bar changed from one start to the next**: when the bar had no room for all of
  them, which ones stayed depended on timing (full screen there one time, gone the next). They go from the inside
  out now, the same every time: full screen and the playlist stay the longest.
- **The main menu in a small window**: under about 620 px of height (a maximized window on a 1366 x 768 laptop at
  125 %), its last rows were cut off with no sign that it scrolls. A thin bar now shows that it does.
- **The library was listed backwards**: artists, albums, tracks, genres, the playlists, videos and network folders
  started Z-A until another order was picked. They start A-Z now, also where an earlier version kept Z-A; Home's
  lists keep the newest first. An order you picked stays.
- **A folder of the library opened from *Videos* had its path as its name**, without its separators
  ("C:VideosFilms").
- **A time typed to go to went after the time shown**: the field opened with the cursor after the time, so 1:30
  became 00:02:101:30. The whole time is selected now, as in any time field: what you type replaces it.
- **The last rows of a long list in Settings were out of sight**: a dropdown shows eight rows, and the next ones
  (the last equalizer presets, most languages) were cut off where a row ends, with no sign that the list scrolls. A
  thin bar now shows that it does, as in the menus.
- **Two visualizations showed nothing**: projectM and the 3D OpenGL spectrum were offered in the player's
  visualizer, but they draw with OpenGL, which the video of this interface can't take on Windows (it is shown with
  DirectComposition): the music played on a black picture. Neither the player nor Settings offers them any more;
  the five of the design and Goom remain.
- **The resume card covered the subtitles**: for the 10 seconds it offers to continue a film, the card and the
  controls under it hid the start of a long subtitle line. The subtitles rise above them while it shows, and
  go back down when it closes.

### Added

- **Every language at once, right to left too**: choosing the interface language in Settings shows the whole
  interface in it immediately, without a restart: the side bar, the pages, the player, the settings, the menus and
  the dialogs (the classic ones when they open next). Save keeps it, Cancel goes back, as for the theme; the
  welcome and the classic settings do the same. Under the language, *Layout direction* lays the interface out left
  to right (the default, whatever the language) or right to left: everything mirrors at once, the arrows point the
  way one reads, and the playback bar keeps its order as on YouTube (time runs left to right).
- **The translations are in the program** (issue #5): the releases had none, so the language chosen in Settings
  did nothing. 100 languages ship now, and 72 cover every text of the interface: Afrikaans, Albanian, Arabic,
  Armenian, Basque, Belarusian, Bengali, Bosnian, Bulgarian, Catalan, Central Kurdish, Chinese (simplified and
  traditional), Croatian, Czech, Danish, Dutch, Estonian, Finnish, French, Galician, Georgian, German, Greek,
  Gujarati, Hebrew, Hindi, Hungarian, Icelandic, Indonesian, Irish, Italian, Japanese, Kannada, Kazakh, Khmer,
  Korean, Latvian, Lithuanian, Macedonian, Malay, Malayalam, Marathi, Mongolian, Nepali, Norwegian (Bokmål and
  Nynorsk), Occitan, Persian, Polish, Portuguese (Brazil, the redesign's texts contributed by @Kinglucas962 in #6,
  and Portugal), Punjabi, Romanian, Russian, Scottish Gaelic, Serbian, Sinhala, Slovak, Slovenian, Spanish (Spain
  and Latin America), Swedish, Tamil, Telugu, Thai, Turkish, Ukrainian, Urdu, Vietnamese, Walloon and Welsh, with
  British spelling for English (UK). Every language of the list is complete; VLC's other catalogs (Asturian,
  Kabyle, Uzbek...) are listed after them, marked "(partial)": VLC's own texts are translated there, the
  redesign's are in English.
- **Right-to-left languages are laid out right to left**: choosing Hebrew, Arabic, Persian or Urdu in Settings
  (or in the classic settings, or installing in it) mirrors the interface at once; *Layout direction* under the
  language still changes it, and a choice made there is kept. Each language file says which way it is written,
  so a new translation can be right to left too.
- **Anyone can translate**: a language file put in `locale\` appears in the language list by itself (by its own
  name, "(partial)"), and [Translating](docs/TRANSLATING.md) explains how to translate, try and send a language.
- **Move and resize the subtitles while watching**: the subtitle panel of the player has *Position* and *Size*,
  with − and + (and Reset). The subtitles move and grow on the video as you click, and stay so for the next
  videos and the next starts, as Shift+Up and Shift+Down already kept the position; the menu fades while they
  move so they show behind it (Ctrl+wheel's size is kept now
  too). The font, colours, outline, shadow and size chosen in Settings now reach the video already playing, from
  its next line (before: from the next video, the size after a restart). The font of the subtitles is picked in a list of the
  fonts installed (it was a field to type a font name in).
- **The translations read right**: over 700 wrong or outdated texts of the old catalogs were corrected (Arabic
  "OK" said "Yes", "Pause" an obscure word; Ukrainian "Space" was outer space; Page Up and Page Down were swapped
  in Ukrainian and Traditional Chinese), and the counts take the plural form of their number in every language
  ("2 элемента", "5 элементов"). A word with two meanings is translated once per meaning: the German side bar said
  "Pos 1" (the Home key) for Home, and the key names in the shortcuts now follow the keyboards (Entf, Suppr, Canc).
  Minutes and milliseconds are written in each language (5 мин, 5 dk, 5 分钟). The texts of VLC's core the
  interface shows are translated too: the explanations and choices of the settings, the names of the shortcuts,
  the messages on the video, the names of tracks and media information, the dialogs of the player, the network
  and casting.
- **The installer offers the language of Windows**: on a Windows in one of 27 languages (Arabic, Bulgarian,
  Catalan, Czech, Danish, Dutch, Finnish, French, German, Hebrew, Hungarian, Italian, Japanese, Korean, Norwegian,
  Polish, Portuguese of Brazil and of Portugal, Russian, Slovak, Slovenian, Spanish, Swedish, Tamil, Thai, Turkish,
  Ukrainian) it asks first, in that language and in English, whether to install VLC Redesign in it; yes, and the
  installer and the program are in it (Arabic and Hebrew right to left, the program too unless the Layout page
  is turned off; `/LEFTTORIGHT` for a silent install). An English Windows, or a language without a full
  translation, is not asked. An update keeps the language, a silent install is never asked (`/LANG=hebrew`,
  `/RIGHTTOLEFT`). The portable zip starts in English, left to right. Every text of the installer, its license
  notice included, is in each of these languages.
- **Subtitles in the computer's language from the first film**: until subtitle languages are chosen, a film's own
  subtitle track in the language of Windows is shown (not for English, where every English film would show its
  English subtitles), as the online search already looked for it.

- **Asked before going online**: the two features that connect by themselves, the daily update check (GitHub) and
  the automatic online subtitles (the film's name and a fingerprint of the file to subtitle services), are asked
  first. The installer has a *Privacy* page with both, on to begin with, what each one sends and to whom, and a link
  to the privacy and code signing policy (a silent install takes `/NOUPDATECHECK` and `/NOONLINESUBS`); the portable
  zip's first-run setup asks the same on a step of its own, and neither goes online before the answer. An update
  keeps the answers, and both stay in Settings. With online subtitles off, the subtitles menu searches only when its
  search button is clicked.
- **An update keeps your settings, the portable zip too**: a new version unpacked into another folder started with
  the default settings, an empty library and no history. It starts with those of the copy you used last now (the
  installed one or a portable one, 0.2.4 and later), once, when its own are still empty: settings, theme and
  accent, library, playlists, history and downloaded subtitles. The copy it came from stays as it was. The
  installer already kept them. VLC's own settings (VLC 3 included) are never taken. A copy with an empty file
  named `standalone` in its `portable` folder keeps to itself.
- **Always show the player bar** (*Settings › Interface › Player Bar*): the bar stays at the bottom of Home and the
  library while nothing plays; its Play starts the play queue, or opens files when the queue is empty.
- **Increase text contrast** (*Settings › Interface › Accessibility*): the dim texts of the design (hints,
  descriptions, watched videos, the (i) icons) are drawn brighter, to the contrast the WCAG accessibility
  guidelines ask for (AA, 4.5:1). Off by default: the colours of the design stay as they are.
- **A picture for a playlist**: *New playlist* takes a thumbnail of your own, and a playlist can be saved with only
  its title, to fill it later.
- **The library's menus of the design**: a right-click on a video, a song, a folder, a file or a playlist opens the
  menu card of the design, with *Mark as Watched* / *Unwatched* and *Show in File Explorer*.
- **More settings**: *Show confirmation and error dialogs*, *Show controls in fullscreen*, *Show cover art in the
  window when playing audio* and *Additional command line options*.
- **More video effects**: the *Geometry* (transform, rotate, interactive zoom, puzzle), *Overlay* (logo, text, logo
  erase) and *Advanced* (anaglyph 3D, mirror, psychedelic, waves, water, motion detect, blur, motion blur,
  anti-flickering, denoiser) effects of the classic dialog, in the effects of the redesign.
- **Properties of a playlist**: *Properties & Metadata* of a playlist's menu shows its name, its media, its length
  and its file.
- **Type a time to go to**: a click on the time of the bar makes it a field; type 1:02:10, 62:10 or 130 and press
  Enter (as the design draws it).
- **The visualizations of the design in Settings**: *Settings › Audio › Visualizer* offers Spectrometer, Scope,
  Spectrum, Waveform and VU meter with their icons (before: only "Visualizer filter"; the VU meter, which the design
  doesn't draw, with the gauge of its icons), then Goom. projectM and the 3D spectrum are left out: they draw with
  OpenGL, which the video of this interface can't take on Windows.
- **The library beside the video goes everywhere the library does**: Home with the sections of the library's Home
  (a section's arrow lists all of it), *Videos* and its folders, *Music* with Songs, Albums, Artists and Genres, and
  *Network* with Add Network Stream and the Internet services, each with its ⋯ menu (*Rescan library*, *Add folder
  to library*, *Add network stream*).
- **The queue of the mini player is part of its card**, as the design draws it: drag a row by its handle to move it.
- **Show the playlist as a tree** (*Settings › Interface › Playlist*, the last row of the design): the queue shows its
  media under the folder (or the website) they come from.
- **Effect presets** (Figma *Setting Preset*): the Effects window keeps sets of audio and video effects under a name.
  *New Preset* saves the effects playing, a preset applies them (Save keeps them, Cancel drops them), its ⋯
  renames, updates or deletes it, and *Default Preset* turns every effect off.

### Changed

- **Faster to start and to open Settings**: Settings opens in about 0.1 s instead of 1.3 to 1.8 s (a closed
  language list no longer loads the fonts of every script). The window
  shows 0.06 s sooner and is drawn 0.07 s sooner (0.33 s and 0.46 s here): the graphics driver starts while the
  interface loads, and no second graphics device is made at each start to check the one that works. In Hebrew,
  Arabic or Chinese the fonts are read while the interface is created.
- **The file name at the start of a film no longer covers its first subtitle**: it shows at the top of the picture
  now, clear of the subtitles at the bottom (a position you chose yourself in the settings stays).
- **VLC Redesign and an installed VLC share nothing any more**: the volume Windows keeps for the app was the one of
  VLC (VLC 3 too), a copy without its `portable` folder used VLC's settings folder and its language in the
  registry, and the old *File associations* button of the classic settings changed VLC's file types. VLC Redesign
  keeps its own volume, always has its own profile (it makes its `portable` folder, or uses
  `%APPDATA%\VLC Redesign` where it can't), and leaves VLC's files and registry alone. After the update its volume
  starts at 100 %, as any new app's in Windows; the one you set is kept from then on.
- **Uninstalling removes the settings**: the program goes with its settings, library and history, without asking
  (an update keeps them, a new version in another folder starts with them). Portable copies that no longer exist
  are dropped from the list the next copy reads its settings from.
- **Windows 10 version 1809 or later, the portable zip too**: the interface (Qt 6.8) needs it, and the installer
  already asked for it. A portable copy on an older Windows 10 (such as LTSB 2016) now says so when it starts.
- **The settings start as the design draws them**: on the Subtitles page, *Preferred language* picks the language of
  the subtitles, and the second language, the online search and the subtitle services come after the sections of
  the design. Every page was compared with its frame of the design, pixel for pixel.
- **The accent colour everywhere**: check marks, the icon of the current page and of the current settings section
  take the colour chosen (green, blue…), not always orange.
- **The older windows look like the rest**: *Open Media*, *Convert*, *Media Information* and the other classic
  windows are drawn in the dark or light colours of the redesign.
- **The resume card reads as in the design**: "You've watched till 00:45:08 already." and one *Continue Watching*
  button.
- **Videos stopped partway stay bright** in the library: only the ones watched to the end are dimmed, as the design
  shows them.
- **Home, the music player, the library next to the video and Customize Player as the design draws them**: Home's
  header shows the count and Sort, its pictures are no longer dimmed; the music player's cover and title sit where
  the design has them and its waveform is as high; a folder of songs lists "title - artist" with Add; Customize
  Player lists its items in the design's order with its title alone (a profile is renamed, cloned or deleted from
  its row in the profiles' list). A row of a folder shows the pointer, not the media playing.
- **HDR, the visualizer and the equalizer presets choose as the design's dropdowns**: the HDR and visualizer popups
  of the player are the field and list of the design, and the equalizer presets (Settings and the effects) start
  with *None* and draw the curve of each preset.
- **The effects panels as the design draws them**: each opens and closes as a panel, its sliders are the ones of the
  settings, the equalizer has its fields of values, Crop its fields of pixels. *Reset* was cut to "Rese" and
  *Two-pass* had no name: both read in full now.
- **The volume shows its value as the design does**: "100 %" in a box over the slider, while the pointer is on it,
  while it is dragged and a moment after the wheel or the keys change it.
- **The frame preview of the seek bar is the design's thumbnail**: a larger frame (252 px) with the time under it.
- **No light squares in the dark theme**: music, videos and artists without a picture showed VLC's light grey
  placeholder; it is dark now, its note in the accent.
- **The empty player shows Figma's pixel cat**: the player with nothing to play shows the picture of the design,
  the white cat on the floor of a dark room, drawn sharp at any size (it uses no picture file or memory).

- **4K films go to the TV four times faster**: a 4K film converted for the TV is made smaller by the graphics card
  instead of the processor (6 times faster than it plays on an RTX 4090, 2.5 times on an AMD Radeon built into the
  processor, instead of 1.3 to 1.5 times), so slower PCs keep up too.
- **Casting is lighter**: when a film is converted for the TV, each picture goes out as soon as it is made (the
  encoder held a number of them first), and the conversion takes half the memory (280 MB instead of 570 for a 1080p
  film with subtitles).
- **The TV is in the list before you open it**: once you have cast, VLC looks for your TVs quietly while a video plays,
  so they are listed as soon as you click the cast button, with the one you used last at the top.
- **Every program and plugin says VLC Redesign**: Task Manager and a file's Properties showed *VLC media player*,
  *VideoLAN* and 4.0.0.0 for every file of the package, and nothing at all for `vlc-waveform.exe` and
  `vlc-redesign-update.exe`. They all show *VLC Redesign*, *KuchiSofts* and the version of the release now, each with
  its own description, as code signing requires; the copyright of VideoLAN and the VLC authors stays.

### Technical

- Settings at once: `intf_DestroyByName()` stops the interfaces of one module (the web remote, Last.fm, the global
  hotkeys) for `intf_Create()` to start them again; `vlc_LogReload()` opens the log again from the settings;
  `vlc_actions_reload()` makes the key map again. `maininterface/live_settings.cpp` applies what changed after each
  save. The Windows global hotkeys unregister before their window goes (their atoms were never deleted).
- Qt's caches: `QML_DISK_CACHE_PATH` and the pipeline cache files point to the profile's `qtcache` (Qt names its
  cache folder after the program, `vlc`).
- Interface language at runtime: `vlc_settextlanguage()` (core) sets LANGUAGE, which gettext reads at each lookup;
  `MainCtx::applyInterfaceLanguage()` sets it and the default QLocale, sends QEvent::LanguageChange and emits
  `interfaceLanguageChanged()`, on which the QML engine retranslates and the C++ models, the side bar, the shortcuts,
  the tray menu and the classic dialogs refresh (hidden dialogs are made again; `markTranslationBinding()` lets a
  binding reading a C++ text retranslate). `MainCtx::rightToLeft` (redesign/right-to-left) sets the direction; the
  main interface, every popup and every other window bind `LayoutMirroring` to it.
- Translations: built with `-l` (`--enable-nls`); `po/vlc.pot` made again from the tree (it was VLC's of 2017; 7,823
  strings) with the 19 files of the redesign missing from `po/POTFILES.in` and the `tr()` keyword missing from
  `po/Makevars`; the catalogs are made again at each build (gettext remakes them only when vlc.pot changes).
- Translation contexts: the key names of `src/misc/actions.c` are `NC_("key", ...)`, looked up as "key\004Home" by
  `vlc_keycode2str()`; the translator of the Qt interface reads `qsTr(text, context)` as a msgctxt (xgettext
  keyword `qsTr:1,2c,2t`); `%1x`, `%1m` and `%1ms` are marked `xgettext:no-c-format`. Every catalog is merged with
  the new vlc.pot; the Kabyle catalog compiles again (a stray line since 2020, `%.lf` for `%.1f`).
- RowSnapWheel (widgets): the wheel over a list in whole rows, put over the list of every dropdown popup.
- The version is 0.3.0 from now on (`redesign_version.hpp`): it was raised only when a release was cut, so every
  build made since 0.2.6 called itself 0.2.6 in About, in the settings and in the file properties.
- Subtitle clearance: a `sub-clearance` variable on the video output (the bottom of the window the interface
  covers, in 1/10000 of its height; not an option) keeps the subtitles above it, only as high as needed: the
  space under a subtitle counts (4 % of the height for text), the window under the picture too for those placed
  in it, and lines stacked together move as one. When VLC blends them into the picture, in its pixels.
  `Player.subtitleClearance` sets it on every video output, and on new ones.
- Windows file errors (upstream): `vlc_open()` and `vlc_opendir()` set no `errno` (CreateFileW, FindFirstFileExW),
  so every first start logged "cannot open config file (vlcrc): No error" and "cannot open file" gave whatever
  reason was last. The Win32 error becomes `errno` now, as in `vlc_stat()`.
- QML: the `Qt.callLater()` that turn on a transition once a component is complete ran after it was gone when VLC
  quit right after making it (`--play-and-exit`): seven TypeErrors at each such quit, which the launch test missed
  (Qt logs them as `qt warning: (default)`). They check the object first, and the test looks for both forms.
- Settings carried over (`bin/winvlc.c`, before `libvlc_new()`): every start notes its portable profile with the
  time under `HKCU\Software\VLC Redesign\Profiles`. A profile with no `vlcrc`, no `vlc-qt-interface.ini` and no
  `ml.db` gets a copy of the one with settings written last: of the noted ones, the installed copy (the
  `InstallLocation` of its uninstall key) and the copies with "vlc" in their folder's name next to this one, up to
  two folders up (older versions noted nothing: a copy of VLC Redesign has `vlc-redesign-update.exe` or
  `vlc-waveform.exe`). No file is copied over another, lock files and `cache` folders stay behind, the paths of
  the old profile in `vlcrc` and the ini (as is, with doubled `\`, with `/`) name the new one, and the crash
  recovery (`RecoveryFilePath`) of the old copy is dropped. The uninstaller removes only `Capabilities` now, and the
  noted profile of the copy only when its data is removed.
- WASAPI (upstream since 2022): when the device buffer had no room for a whole block, the rest was retried and
  `aout_ChannelReorder()` ran on it again. The 5.1 and 7.1 reorders are involutions, so the rest went out in VLC's
  order, for about 150 blocks a second once the buffer was full (measured from what the device got: the centre
  tone was in the centre 56 % of the time and in the side-left 51 %). Retries have no date: the reorder runs on the
  first pass only. The pts of the rest moves on too, for a stream that starts from it after a device switch.
- `simple` channel mixer: stereo and mono come from a matrix built from the input layout (centre and surrounds -3 dB,
  side and back surrounds together -6 dB each, rear centre -6 dB on both sides, no LFE; mono is the mean of the two
  sides). The per-layout routines read 6.1 in another channel order and had none for quad, 4.1 and 6.0. Measured
  from what VLC writes for 15 layouts.
- `win_msg`: a file opened from Explorer is played with `vlc_playlist_PlayAt()` (`Start()` went on with the current
  item) and raises the window (`intf-show`). `system_Configure()`: the second instance waits 10 s at most, skips a
  hung window (`IsHungAppWindow()`, `SendMessageTimeout()`) and then opens the file itself; the mutex and window are
  named "VLC Redesign ipc", an official VLC 4 took the files. Files that arrive within 0.8 s of the previous ones
  (Explorer starts one VLC per selected file; they arrive 10–20 ms apart) are queued.
- Preparser: the pool thread spawns `vlc-preparser`, not `Submit()`, which runs with the playlist locked (0.5–10 s
  measured for a never-seen executable). The installer runs `vlc.exe --prewarm` (returns at once; `--version`
  opens a console and waits for a key), `vlc-preparser.exe --help` and `vlc-waveform.exe` once.
- Media library: `setDiscoverNetworkEnabled(true)` (every LAN services discovery: mDNS, SAP, UPnP) only when a root
  is not a `file://` folder or is not present, or when such a folder is added. MainCtx and the setup dialog don't
  open the welcome when the core playlist has media at start.
- `trivial` channel mixer: a rear centre goes to the rear left and right of an output that has no rear centre.
  `spdif` waits for the packetizer's sample rate: it asked for a 0 Hz output first, which logged "too low audio
  sample frequency (0)" at the start of every A/52, E-AC-3, DTS and TrueHD media.
- Qt 6.8 `QQuickScrollBar` connects its accessibility actions again on every `QAccessible::setActive(true)`, which
  Windows triggers through UI Automation all the time: `ScrollBarAccessibilityFix` (MainUI) removes the copies, at
  most once a second. `ControlRepeater` connected `forceUnlock` without a receiver, so it was never disconnected.
- `d3d11_fmt`: a device made for an output without a decoder device (default adapter, no decoding) is kept for 5 s
  after its release and handed to the next one with the same creation flags, unless it was removed or its DXGI
  factory is no longer current (HDR switched, a screen plugged in). The Direct3D 11
  output is no longer unloaded, for its timer. NVIDIA's driver kept about 22 KB per device.
- `PlayerController::UpdateName` emitted `nameChanged` before storing the name, and QML reads the property again when
  the signal comes. `UpdateMeta` clears the meta when the media has none yet, and meta changes of a media that is no
  longer current are ignored.
- Windows sockets: `recvfrom`, `sendto`, `send` and `accept` set `errno` when they fail (`EAGAIN` or the Winsock
  code). It kept the thread's previous value: logs said "read error: No error", and a stale `EAGAIN` or `EINTR` made
  `net_Read()` or the file output retry a dead socket forever.
- HTTP output: a stream with DLNA headers and an MPEG-TS type gets null packets (PID 0x1fff, 1.5 KB every 100 ms,
  64 MB at most per wait) when nothing was written for 0.5 s, from a thread of its own; blocks written are never
  split. The Samsung TV read 2 MB of them at once while paused and failed 10 s after they stopped (captured with
  pktmon: no request, no reset, the connection open; the same bytes replayed with more ahead did not fail).
- DLNA stream output: how far ahead of the media's pace it sends is a setting, `sout-dlna-lead` (1000 ms), and the
  input reads that plus 0.5 s ahead while it casts to a DLNA renderer (`UpdatePtsDelay()`, also when the renderer
  is set during playback): with `file-caching` the input had nothing more to send than 1 s. A video profile in
  MPEG-TS is preferred to the first one the renderer lists, and a stream copied as it was that the renderer stops
  within 15 s counts as unreadable (converted).
- Chromecast stream output: at the end of the media the chain is closed first (its muxer and transcoder write what
  they hold), then the TV reads until the fifo is empty or it stops reading for 15 s. At the start of each media the
  first blocks wait until the sound and the picture both sent some (at most 10 s of media or 3 s of waiting): the
  chain made with the first stream was made again with the next, and the TV loaded twice. A stream is added with
  its first block (a subtitle stream before any), and an MP4 file gives about a second of sound before its first
  picture after a seek.
- Input: the wake-up of the main loop is 10 s ahead at most (a broken PCR hours ahead made it wait for that, and the
  rest, whose PCR resets the clock, was never read), and at the end of the media the decoders are waited for twice
  the buffering delay (at the rate), 10 s at least: a picture or a sound with a broken date kept them from emptying.
- Filter loading (`vlc_filter_LoadModule()`): a module that opens with pictures in memory as input and a hardware
  format (no planes) as output, without a video context of its own, is closed and the next candidate tried (`chain`,
  which puts a converter after it). Filters are appended with the chain's output format, and those that don't check
  it (anaglyph, antiflicker, motiondetect, ripple, wave) wrote their pixels into D3D11 pictures without planes.
  `ripple` and `wave` copy no more lines, bytes or planes than both pictures have. `gaussianblur` reads its scale with
  the luma pitch (it used the chroma pitch times 2, past the end) and makes its buffers again for another picture
  size. `edgedetection` takes pictures in memory with the same format out, its internal chain gets pictures of its
  own format (it got the display's), and its output gets the date of its input (it had none: nothing was shown) and
  neutral chroma.
- `d3d11_surface` converter: a D3D11 picture to a CPU picture of another size (or 10 bits to 8: I420, YV12, NV12
  out) is scaled by the video processor into an NV12 texture of the output size, which is copied; the source and
  destination rectangles are the visible areas, and the stream and output color spaces are set the same. It was
  copied at its size (24 MB a 4K P010 picture) and scaled by swscale on one thread. The processor's output view is
  released on close (it was never released).
- Transcode `pcr_sync` (upstream since 2022): a PCR event holds one entry per ES id (it pushed the live ES only, read
  them by id, and the last ES wrote past the vector after a deleted one); the ES waiting for an event that is freed
  go to the next one (it was read after `free()` through their `last_pcr_event`, the heap corruption 0xC0000374 of
  every audio + video conversion); an ES with no frame when the PCR came is not counted and its passing no longer
  decrements the count. The discontinuity of an ES is cleared once recorded (it was cleared on a copy).
- `sout_MuxDeleteStream()`: what the input still has is muxed before it goes, the empty inputs skipped
  (`b_add_stream_any_time` for that call). Muxers wait until every input has a block, so the end of the stream that
  went past the others was dropped: the last pictures of a film converted for a TV.
- `demux_chromecast`: the drain result of `ES_OUT_DRAIN` was assigned to a `ret` declared in the EOF block (upstream
  since `1ebb26bbc9`, 2025), so the demux's EOF was returned and the input ended as soon as all was read, instead of
  when the TV reported FINISHED.
- Input: a renderer's demux filter is put on the master source only. A subtitle slave got `demux_chromecast` too when
  the input started with a renderer set, and its EOF was sent to the stream output as the end of the media. Seeks
  queued before the first `demux_Demux()` (start time, the position to resume from) are done before it: about 250 ms
  were read from the start, decoded and flushed, and a renderer had loaded them. Going to a renderer from here, the
  input seeks (not precisely) to where it played here (`vlc_player_SetRenderer()` gives the player's time in
  `renderer-enter-time`; else where the input read): the streams were started again from where the input read, in
  the middle of a group of pictures, so the video waited for the next key frame while the sound went on.
- Renderers: x264 conversions use `tune=zerolatency` (sliced threads, no lookahead or B-frames): 287 MB instead of
  571 MB, the same processor time and 4.2 Mb/s instead of 2.5 (measured, 1080p with a subtitle). Above 31 fps the
  frame rate is halved (50 to 25, 59.94 to 29.97, 120 to 30) instead of forced to 24; 30 fps comes as 1000000/33333
  from Matroska.
- Qt `Waveform`: the source is a media playing or paused with audio and no video, analyzed after it stays 1 s.
  `vlc-waveform` runs on a `QThread` per analysis (`QProcess` there with `waitForFinished()` steps and a cancel flag),
  joined by a `qAddPostRoutine()`. `CreateProcessW` held the interface thread for 6–10 s for a new executable.
- `RendererManager::prepare()`: one scan per session, 3 s into a playing video, when a scan was done before
  (`redesign/cast-scanned`: Windows asked for the firewall then). Opening the list during a scan gives it 20 s from
  then. The device cast to last (`redesign/cast-last-device`) is inserted at row 0.

## [0.2.6] · 2026-10-22

Fixes from [#4](https://github.com/KuchiSofts/vlc-redesign/issues/4): menus that kept old check marks, the
Visualizer and the right-click menu of the music player, and what *Open Network Stream* takes as a link.

### Fixed

- **Menus kept the check marks of earlier choices**: choosing one profile after another left all of them checked in
  the main menu. A check mark that goes now goes, in every menu of the redesign.
- **The Visualizer could not be changed or turned off** once its window was closed: a visualization plays in the
  video layout, which had no Visualizer button. The button stays above the controls while a music file shows a
  visualization.
- **No menu on a right click** over the music player, nor over a visualization. Both open the player's menu now.
- **Open Network Stream** took anything typed in *Network URL* as links: "my channels" became two broken items of the
  playlist. Only links and paths are taken now, and the dialog says which word isn't one.
- **Profiles no longer turn the media library off**: a profile saved with *Use the media library* off turned it off
  when chosen, and Home, Videos, Music, Playlists and Recent stayed greyed out.

### Technical

- `RedesignMenuItem`: the check mark is hidden (opacity) rather than unloaded: an `IconImage` whose `source` becomes
  empty keeps showing its last image. `marked` and `markable` show a choice kept by a model without making the row
  checkable.
- The visualization's vout is made by the audio filter (`aout_filter_GetVout()`), not through the player: no module
  listened to its mouse. A `TapHandler` on the video surface opens the player's menu when the media has no video track.
- `media-library-enabled` joins the installation's keys that profiles neither capture nor apply.

## [0.2.5] · 2026-10-22

Switching the sound to other speakers or headphones while playing is now seamless, and VLC Redesign starts in
English. The first small update: from 0.2.4 it downloads only what changed.

### Fixed

- **Changing Windows' default sound device while playing** ([#3](https://github.com/KuchiSofts/vlc-redesign/issues/3)):
  - VLC Redesign could close by itself after a few switches, or when the device changed while paused (0.2.3; 0.2.4
    already holds).
  - Every switch kept the second of sound decoded ahead for the previous device, never freed: up to 9 MB each time
    (with a 7.1 device). That sound is now played on the new device.
  - So there's no more gap of over a second at every switch: the sound goes on after a fifth of a second, still in
    sync with the picture. Choosing another device in VLC Redesign's own menu is as smooth.
- **English by default**: VLC Redesign and its installer start in English until you choose a language in Settings,
  whatever the language of Windows (they took it from Windows, or from an installed VLC). *Reset all* comes back to
  English.

### Technical

- `modules/audio_output/mmdevice.c`: `Stop()` no longer drops the stream's queued blocks (never freed); during an
  output restart (`aout-restarting`, set by the core around it) they go to the next `Start()` when the format is the
  same, and are freed otherwise. `src/audio_output/dec.c` keeps the clock across an output restart (only a flush
  resets it), so their dates stay right.
- `src/input/decoder.c` reloads an audio decoder for a new output only for the codecs that can be passed through
  (MPEG audio, AC-3, E-AC-3, DTS, TrueHD, MLP): for any other one the reload restarted the output a second time.
- `bin/winvlc.c` and `interfaceLanguage()`: `portable\language` missing means English; the installer has
  `LanguageDetectionMethod=none`.

## [0.2.4] · 2026-10-22

Updates without the installer: a few hundred kilobytes in the background, and a restart of a second or two. Setup
no longer gets stuck, pausing and seeking no longer freezes the video, and coming back from a TV is clean.

### Added

- **Small updates**: a release carries the changes from each of the three releases before it, most files as binary
  patches, so an update downloads only what changed (0.2.2 → 0.2.3 would have been 1.9 MB instead of the 55 MB
  installer). It downloads in the background with its progress in the card and in About, is checked against the
  release's `SHA256SUMS.txt`, and the new files are written next to the old ones, each checked against its SHA-256,
  on a worker thread: the player never waits.
- **Restart now** or **Later**: *Restart now* puts the update in place and opens VLC Redesign again on what was playing,
  where it was, in about two seconds. *Later* puts it in place when you close VLC Redesign, or the next time.
- **The portable copy updates itself too**, its `portable` folder (your settings and library) left as it is.
- **Nothing half-done**: if a file can't be replaced (another program holds it), every file goes back as it was and
  the update is tried again next time. If a file of VLC Redesign was changed since it was installed, the update says
  so and the installer does it instead. When no small update fits (more than three releases behind, or installed for
  everyone in Program Files), *Update now* uses the installer, as before.
- Earlier versions can't apply a small update, so the update to 0.2.4 itself comes with the installer (or the zip):
  small updates start with the release after it.

### Fixed

- **Setup stuck on "Preparing VLC Redesign for a fast start"** ([#2](https://github.com/KuchiSofts/vlc-redesign/issues/2)):
  it waited, with no limit, for the plugin cache to be made again, which loads every plugin, and on some PCs one never
  finished loading (another program holding or injecting into it). Setup no longer needs that step: the files keep
  their times in every time zone, so the cache of the package is right as installed. The cache tool gives up after
  90 seconds and leaves the user's settings out. Thanks for the report!
- **Slow starts** after unzipping in another time zone, or after plugins changed: the plugin cache no longer matched
  the files, and every start loaded all the plugins. VLC Redesign now saves it again by itself; the next start is fast.
- **Playback**:
  - After a pause, a seek and play, the video stayed frozen while the sound went on (VLC 4's clock).
  - A seek while paused landed elsewhere or showed no picture, and said *Next frame*. The picture of the seek is shown.
  - A previous-frame step could hang the media, and a subtitle shown while paused read the file ahead: play then
    jumped forward.
  - The time stood still for a moment after a seek or a start.
  - The sound could break up while the computer was busy: the Windows audio buffer was 22 ms, it is 200 ms now.
  - Subtitles of a music file could hold VLC Redesign open after quitting.
- **Casting**:
  - Casting asked about the Windows firewall in the app first: Windows now asks at once, only when the rule is
    missing or blocked, and the window doesn't freeze meanwhile.
  - Stopping a cast in the middle showed broken pixels and flickered: playback goes on here where the TV was, with a
    clean picture, for Chromecast and DLNA TVs.
  - A DLNA TV that can't read a file as it is gets it converted, instead of an error.
  - Back from a paused cast, the picture, play and quit work; the time stays while the TV pauses; subtitles come back.
  - The conversion for a TV takes 8 threads at most, and a Chromecast is listed with its name.
- **Interface**:
  - Icons are sharp at 150 % and 200 % display scale, and follow a scale changed while VLC Redesign runs.
  - The last Settings editors that needed the mouse (equalizer, startup volume, colour swatches, the shortcut list)
    work with the keyboard.
- **Reopening after an update** started the media as a clip from where it was: the time began at 0:00, the length was
  shortened, and the part before couldn't be reached (VLC 4's `:start-time`). It now seeks there, without the
  *Continue where you left off?* card.
- A binding loop in the keyboard shortcut dialog's layout.
- **Memory and threads growing with every video**: each video opened (the next item of a playlist, the next episode)
  left its Direct3D 11 device behind, with its driver's threads and memory (about a hundred threads on an NVIDIA
  card). A playlist of short clips reached 7,000 threads and closed after a few minutes. The device now goes with the
  video: the count stays flat, and VLC starts with 40% fewer threads. VLC 4's own nightly builds do the same.
- **A crash when changing tracks quickly**: the Windows audio output was stopped while its thread still played the
  stream (in VLC 4 itself), and VLC closed after a few seconds of skipping through short items.
- **A video output that can't work here** (Direct3D 9 or OpenGL chosen in *Settings › Video*) showed no picture and
  kept a processor core busy trying again for every frame. The outputs that work are tried next.
- **Folders named in another alphabet** (a Windows user name in Hebrew or Chinese, where VLC Redesign installs): the
  Lua scripts didn't load from there (YouTube and other links, artwork from the web, the services of the sidebar).
- **Hardware decoding first** didn't hold for conversions (casting with subtitles, mosaics): without a hardware decoder
  they lost the picture. It now only applies to playback.
- **Casting**:
  - Stop or Next as the Chromecast paused could freeze the player.
  - A TV that was off was reported as having refused, after a long wait for every step.
  - A TV that joined an MP4 or Ogg stream from its start got its header twice and could refuse it.
  - A subtitle chosen for a sound cast restarted the TV's stream.
  - A Chromecast found over IPv6 hid its working address.
  - Stopping one media also cut the end of the next ones.
  - *Allow* in the cast panel on a Public network asked again and again: it now allows public networks too (the
    button says so) and never adds the rule twice. The firewall check no longer holds up the interface.
- **Subtitles from the services**:
  - An archive could unpack to gigabytes: only its subtitles are unpacked now, 16 MB at most, away from the
    interface.
  - A file name from a service could point outside the cache.
  - A subtitle stayed "loading" when another title was chosen.
  - A search could end before every service had answered.
  - The cache keeps the last 500 media, and drops subtitles unused for 60 days.
- **Updates**: a stalled download waited 30 minutes, and couldn't be cancelled. Now each step waits 30 seconds, and the
  card's × cancels it. Downloads follow the system's proxy, only HTTPS files from GitHub are used, and a small update
  that failed isn't tried again: the installer is.
- **Interface**:
  - In fullscreen, "f" or Esc typed in the library search left fullscreen.
  - The folder panel froze while a network drive didn't answer; it is listed in the background now.
  - *Favorite* on all the playlists crashed with more than a hundred of them.
  - Closing VLC while customizing the player saved what *Cancel* would have dropped.
  - Choosing another toolbar profile changed the privacy settings.
  - *Reset all* forgot the window's place at exit.
  - The OpenSubtitles password showed in clear text in the subtitle association dialog.
  - Tab typed a tab in the one-line fields instead of moving on.
  - Left or Esc in the queue card lost the focus.
  - The minimize, maximize and close buttons answered at their old place after the title bar changed.
  - Scrolling Settings over the equalizer changed its bands.
  - About couldn't scroll in a small window.
  - Some effect options showed sliders from −9 quintillion to 9 quintillion.
- **Lighter and smoother**: the Customize outlines, about 220 hidden editors on the first Settings search keystroke,
  the dialogs kept after closing, the track menus of the toolbar previews and both layouts of each folder entry are no
  longer built for nothing. The music waveform is analysed once per file (it was once per slider, hidden ones
  included), the mini player's bar seeks by key frames while dragged, and seek bar previews skip network files and
  keep 48 MB at most.
- Windows: VLC Redesign needs Windows 10 version 1809 or later (as Qt 6.8 does). The installer says so, and on an older
  Windows `vlc.exe` shows a message instead of nothing.

### Technical

- `vlc-redesign-update.exe` (`extras/juxtopposed/updater`) puts a staged update in place once VLC has quit, keeps the
  old files until all new ones are in, rolls back on failure, refreshes the plugin cache and the version in *Apps*.
- `extras/juxtopposed/release/make-delta.py` builds the `.vrdelta` files (bsdiff patches, zlib blocks, a JSON index
  with every file's SHA-256), `apply-delta.py` is a reference applier, and `make-release.ps1` checks each delta by
  applying it to the old release and comparing every file. Binaries get a PE time stamp of 0, so a file whose code
  didn't change is the same from one release to the next.
- The download reports its progress (`HttpRequest::progress`), and the hidden `--redesign-resume-time` option reopens
  the media at a time.
- Direct3D 11: the DirectComposition visual lets go of the swapchain when the display closes, `UpdateStaging()`
  releases the staging textures of the format before, and `ReleaseD3D11PictureSys()` clears what it releases.
  `vout_wrapper.c` tries the other outputs after a forced one fails; `src/input/decoder.c` marks its decoders as
  reloadable (`decoder-reload`), which avcodec's hardware-first path needs; `modules/lua/vlc.c` reads the scripts and
  their `require`d modules with `vlc_fopen` on Windows.
- `HttpRequest` has a deadline for the whole request besides the timeout of each step, and `httpRequestAsync()` returns
  a function that cancels it.
- The installer sets `TimeStampsInUTC` and runs no `vlc-cache-gen`; `bin/cachegen.c` passes `--ignore-config` and
  ends itself after 90 s (a watchdog thread started before the plugins load); `src/modules/bank.c` saves the cache
  again when a plugin had to be loaded from its file or an entry no longer had one.
- `src/clock/clock.c`: the main clock's time stays at the pause date while paused (`vlc_clock_main_now()`), across a
  reset, so the first picture after a paused seek isn't dated in the past. `es_out` shifts the input clock and the
  main clock in the order of the pause; `decoder.c` keeps the frame-step countdown quiet for the picture a paused seek
  asks for, waits for video only for `next_frame_need_data`, and lets an SPU decoder waiting for a vout be interrupted.
- WASAPI: a 200 ms shared-mode buffer (the device's minimum when refused), the first time reported right after a
  start, and the log says when the device ran out of audio.
- Back from a renderer, `INPUT_CONTROL_SET_RENDERER` seeks precisely to the renderer's time (`renderer-time`, in
  stream time) after the ES restart; the DLNA output asks for a conversion when the TV refuses a stream copied as it
  is.

---

## [0.2.3] · 2026-10-20

A new installer drawn like the app, which can open your media files; seek bar previews decoded ahead; a wiki.

### Added

- **A new installer, drawn like the app**: the library's sidebar with the steps, Inter, the dialogs' buttons, the
  settings' ON / OFF toggles and an orange progress bar, in English and Hebrew (right to left). Three clicks from
  *Welcome* to *Done*: no more "Select install mode" dialog or *Ready* page.
- **Open media files with VLC Redesign**: the installer's *Options* can make it the player of video, music and
  playlists (the ~130 formats VLC plays), wherever no other app was chosen by you; the *Done* page opens Windows'
  *Default apps* for the rest. VLC Redesign is always offered in *Open with* and in *Default apps*.
- **Right-click menu**: *Play with VLC Redesign* and *Add to VLC Redesign queue* on media files and folders
  (an option of the installer).
- **Install for everyone** from the *Options* page: Setup starts again with administrator rights, for Program Files.
- The installer remembers the options of the last install, and the uninstaller removes all of it and gives every file
  type back to the app it had before (checked against a snapshot of the registry, in English and in Hebrew).
- **A [wiki](https://github.com/KuchiSofts/vlc-redesign/wiki)**: every screen and every option of the Settings window
  (with its default and its VLC option), installation, updates, shortcuts, troubleshooting, with screenshots.

### Changed

- **Seek bar previews come much faster**: the frames are kept, a frame the pointer has left behind is still decoded for
  later instead of being thrown away, and while you hover the bar the frames around the pointer are decoded ahead.
  Positions snap to 1/200 of the length (the preview seeks to the nearest key frame anyway).

### Fixed

- **A time of hundreds of hours**: playback started paused at a time (`:start-time` with `--start-paused`) showed a
  time like 623:17:44, as the player's last timer point was read before VLC had sent one (it was never initialized).
  The time now waits for the first point, and a time past the end of the media is taken from the position.

### Documentation

- README: the player in the nine accent colours and the light theme, *Settings and smart features* with screenshots of
  the Subtitles and Playback settings, and the new installer. The compact library's *Home* is no longer a known
  limitation: it lists the recent media.

---

## [0.2.2] · 2026-10-20

The fullscreen button moves to the control bar, and the control bar is easier to customize.

### Changed

- **Fullscreen button in the control bar**: it left the title bar, where it sat next to *Close*, for the right end
  of the bottom bar (suggested in [#1](https://github.com/KuchiSofts/vlc-redesign/issues/1)). Saved profiles get it
  once, at the same place; take it out with *Customize Player* and it stays out. The title bar keeps minimize,
  maximize and close.

### Fixed

- **Customize Player**: a button let go in the gap between two controls of the bar was ignored. It now goes between
  them, like a drop on either control.
- **Updates**: a check made from About no longer pops up the update card behind the About window too, nor again
  once About is closed. A download started from About still shows its progress in the card.

### Documentation

- README: *Customize the interface* (now the wiki page [*Customize the player*](https://github.com/KuchiSofts/vlc-redesign/wiki/Customize-the-Player)), with a 44-second video.

---

## [0.2.1] · 2026-10-20

Fullscreen fixes, reported in [#1](https://github.com/KuchiSofts/vlc-redesign/issues/1). Thanks!

### Fixed

- **Leaving fullscreen**: fullscreen entered without a video (the title bar's button in the library or for music,
  or F11) could only be left with F11, since the title bar hides in fullscreen and the fullscreen keys only drive
  the video's fullscreen. The *Fullscreen* and *Leave fullscreen* shortcuts (F, Escape, or whatever you set them to)
  now leave it too, from any view.
- **No frame in fullscreen**: the 10 px frame and rounded corners around the video are kept for the window; in
  fullscreen the video fills the screen and the bars float over it.

### Notes

- The fullscreen button sits next to the window buttons as in Juxtopposed's design. To keep it away from *Close*,
  drag it into the control bar: ⋯ → *Customize Player*. F and a double-click on the video also toggle fullscreen.
- CI: the Windows build workflow now completes (the package step could not write its output).

---

## [0.2.0] · 2026-10-20

**Solid on every Windows PC, and it keeps itself up to date.** A full audit of every button, menu and setting,
an installer in the redesign's look, updates from GitHub, and the latest VLC 4 fixes.

### Highlights

- 🚀 **Starts every time, fast**: a second copy no longer hangs on start (it used to wait forever with no window),
  and a fresh install or unzipped copy no longer rescans its ~600 plugins on each start (≈0.4 s to the window).
- 📦 **Installer**: per-user, no administrator rights, styled like the redesign, closes and reopens a running copy.
- 🔄 **Updates from GitHub**: a card when a release is out; an installed copy updates itself after checking the
  installer's SHA-256, and reopens on what was playing.
- ℹ️ **New About window** in the redesign's style, with the design credit and links to Juxtopposed.
- 🧹 **~80 fixes** from an audit of the whole interface, including one crash.
- 🆙 **VLC 4 merged** up to 2026-10-19 (110 commits), and every pull request is now built automatically.

### Added

- **Installer** (`vlc-redesign-<version>-win64-setup.exe`, Inno Setup): installs per user by default (or for all users),
  keeps settings, library and history across updates, regenerates the plugin cache, optional desktop shortcut and
  *Open with* entries for video and audio files that don't change the default player; English and Hebrew.
  A running copy is closed politely (forced after 15 s if needed) and reopened afterwards.
- **Updates**: once a day (Settings → General → *Check for updates automatically*, option `redesign-update-check`) or
  from About, VLC Redesign reads the latest GitHub release. A card offers *What's new*, *Skip*, and *Update now*
  (installed copy) or *Download* (portable copy). Classic menus' *Check for Updates* opens About.
- **About** redrawn in the redesign's style: version and update check, the CC BY 4.0 design credit with links
  (channel, the redesign video, Figma file, website), first implementation, VideoLAN, and the classic lists behind it.
- **Profiles**: New, Rename, Clone and Delete in *Customize Player*; the design's **Movies, Shows, Music and Work**
  profiles for new installs.
- **Settings**: search finds the labels you see (and matching shortcuts); an *Applies after restart* hint on the rows
  that need it; errors are shown and a failed save no longer loses your changes; developer mode reveals the expert
  options and *All VLC options*; process priority is a list; night mode restores the compressor it replaced.
- **Library**: a *Recent* page with recently played videos and songs; *Playlists* shows every playlist; video grouping
  (by name, by folder) is back in the sort menu; the back/forward arrows both work.
- **Player**: the visualizer can be opened from the music view; the right-click *Repeat* is an Off / All / One choice;
  the maximize button shows a restore icon when maximized; Shift+F1 opens About.
- **Shortcuts editor**: a key is added to an action (each key has its own remove), and Escape cancels a capture.
- **Release tooling**: `make-release.ps1` builds the zip, the installer and `SHA256SUMS.txt`; a GitHub workflow builds
  every pull request and `main` for Windows; issue forms for bugs and suggestions; a [roadmap](ROADMAP.md).

### Fixed

**Startup and stability**
- A second VLC Redesign hung on start while another one ran: pipe names collided between processes, so its preparser
  and then its interface failed (`src/win32/filesystem.c`); the preparser now also falls back to in-process parsing.
- An unzipped copy rescanned all plugins on every start (zip stores times in 2-second steps): release files get one
  even-second time before the cache is made, and the installer rebuilds the cache.
- A crash (use-after-free) in the video effects after toggling a filter.
- With the media library off, the whole window stayed blank.
- Playlist export no longer creates a player on the interface thread (a freeze risk): the file is written directly.
- Download threads are cancelled and waited for when VLC quits.

**Player and menus**
- The sleep timer was cancelled at the start of each new track.
- Q (queue) and L (library) never reached the player.
- The Quit button did nothing; the Library button did nothing in the mini player.
- The top bar used the video layout in the music player (⋯ and Library missing or doubled).
- The subtitle *None* check stayed on after picking a track.
- Repeat All came back as Repeat One after a restart (and is repaired for those affected).
- HDR choices left VLC on the libplacebo output for good.
- PiP hid the video where picture-in-picture isn't available; the mini queue's − removed the playing track.
- *Open Recent* ignored *Save recently played items*; *Open Location from Clipboard* now matches Ctrl+V.
- *Customize Player* opened from the library left the player stuck in edit mode.
- Tooltips: "Back 15 seconds" / "Forward 15 seconds", Fullscreen naming and icon; the sleep timer and player menu in the
  light theme.

**Library and subtitles**
- Stream and Convert were swapped in the context menus.
- OpenSubtitles needed a second click (and a second download) to save; your account is kept for the session.
- File names with `( ) ' ! & + , ; = @ $` missed their resume point, artwork and subtitles.
- Creating a playlist without the media library could crash; onboarding without it came back at every start.
- Onboarding overwrote the metadata network access setting; the suggested folder can be cleared.
- Folder menu labels, *Frequently Visited Folders ›*, the new playlist thumbnail, network links without a scheme,
  and search text carried between sections of the compact library.

**Settings and effects**
- Compressor, Spatializer and Stereo Widener sliders stopped after one step.
- Saving video effects made the current crop the default for every video.
- Effects tabs cancelled each other's preview; the dialog didn't wake up when playback started.
- Rows that did nothing were removed or wired (*Ignore ASS/SSA styling*, error dialogs, playlist tree); the cone and
  cast quality rows show the right labels; the web remote warns without a password; saving no longer shows a UI hidden
  with Ctrl+H.
- Profiles: switching to a default profile no longer reverts your theme and settings, and a profile that fails to
  apply at startup no longer replaces your saved ones.
- Readable error messages instead of raw option names, and typos ("kHz", "changes", the Last.fm password label).

### Changed

- New interface strings are listed for translation (`po/POTFILES.in`), and C++ strings use VLC's `qtr()`.
- The default profile of new installs is named *Default*.
- The fork's original M0 CI workflow is replaced by the Windows build workflow.

### Upstream VLC

- Merged 110 commits of VLC master (up to `942cdaea17`, 2026-10-19). The window buttons register themselves for Windows
  11 snap layouts; VLC's new split button is built but the redesign keeps its own buttons.

---

## [0.1.0] · 2026-10-20

**The first Windows release.** The redesign now builds and runs on real Windows, matches the Figma
frames down to the pixel on the measured screens, and no longer freezes.

### Highlights

- 🪟 **Runs on Windows**: a reproducible Docker build and a portable zip.
- 🎯 **Pixel-matched to the design**: text renders like Figma (Inter, same spacing), the light theme follows the *Player - Light* frame.
- 🧊 **No more freezes**: three deadlocks between the interface and the core are fixed.
- 📚 **New library spots**: *Listen Again*, *Frequently Visited Folders*, a folder browser, and a compact library over the video.
- 🎛️ **Settings rebuilt** with the design's controls and many more VLC options.
- 🖼️ **Frame previews** when hovering the seek bar.

### Added

**Player**
- A compact library sidebar over the video: sections, folder breadcrumb, search, sorting, progress and play counts.
- A queue card with *Queue*, *Bookmarks* and *Chapters* tabs.
- Frame previews when hovering the seek bar, for local seekable videos (option `qt-seek-thumbnail`).
- 12 new control bar buttons: ±10 s, picture-in-picture, right sidebar, home, thumbnail, folder name, playlist name, replay, chapters, bookmarks, playlists, main menu, library.
- Control bar editing by drag and drop on the player itself. The timeline can sit on its own row.
- **Q** toggles the queue and **L** the library (only when no VLC hotkey uses the key).
- An *External Tracks* group in the subtitle panel; a refresh for the audio device list; a *None* video track.

**Library**
- *Listen Again* on Home (recently played audio) and *Frequently Visited Folders* (ranked from recent history).
- A folder page with breadcrumbs.
- Playlists: favourite, shuffle play, export to a file.
- Add and remove bookmarks from the interface.
- The subtitle dialog can also attach external audio tracks, and target a whole folder or playlist.

**Settings**
- A settings window without an Apply button: changes are saved when it closes. Search, sidebar, and an *Advanced Options* block on every page.
- The design's controls: toggle, dropdown, segmented control, slider, text field, startup volume, inline equalizer.
- Many more VLC options, regrouped like the design, including repeat / loop, play and exit, fast seek, skins, mouse wheel direction, web remote, night mode, caching presets and post-processing.
- Language list (ISO 639-2), optical drives and x264 presets in dropdowns.
- Actions: rescan plugins, open the configuration folder, reset everything.
- Window geometry memory, notification duration, cast device discovery, process priority (Windows), double-click action, a filter for the recent items list, subtitle size mode and background opacity.
- Interface language for the portable copy, kept in `<vlc folder>\portable\language` instead of the registry an installed VLC uses.

**Dialogs and menus**
- A redesigned **Network Stream** dialog: several URLs at once, optionally saved as a playlist.
- A redesigned right-click menu: playback, *Hide UI* (Ctrl+\\), playback / video / audio / subtitle submenus, playlist, open media, quit. Shortcut labels come from your actual hotkeys.
- A **⋯ main menu**: open actions, *Open Recent*, profiles, keyboard shortcuts, customise player, settings, about.
- Classic VLC menus are redrawn to the design, with two-tone icons.

**Credits and packaging**
- The design credit (CC BY 4.0) in **About**, in its Credits page, and in [CREDITS.md](CREDITS.md).
- The Windows package ships `CREDITS.txt`, `CHANGELOG.txt`, `COPYING.LIB.txt` and the font licenses (`licenses/`).

### Changed

- The video is framed between the bars, with a 10 px inset and rounded corners; a redesigned top bar.
- The skip buttons jump ±15 s.
- Times are always shown with hours; the resume prompt is a compact card; record shows the accent colour instead of blinking.
- The volume slider goes up to 200 %, with fill states to match.
- The bars auto-hide in fullscreen.
- Onboarding: keycaps show your real shortcuts, the theme previews live, and it can be cancelled with *Cancel* or Escape.
- The toolbar editor became a *Customize Player* panel that edits the bar in place.
- The subtitle association and new playlist dialogs use the shared redesign dialog.
- Video cards use file names as titles, dim watched items and show progress as an accent line.
- The library header has an address bar, named sort options and a *View Options* menu.
- Without the main interface (skins), the classic Preferences and Effects windows open.

**Visual fidelity**
- Inter is the application font, rendered with distance fields, no hinting and greyscale antialiasing, the combination that matches Figma's text.
- The bundled Inter has every advance width one unit wider: Qt truncates advances to 1/64 px, and the extra unit gives back the design's spacing.
- DM Mono for keyboard shortcuts.
- Light theme: icons are recoloured to the *Player - Light* frame's greys.
- Most icons re-exported; new player corners and theme preview images; restyled checkboxes, scroll bars, headers and sidebar rows.
- Rounded video and artwork textures crop correctly at any aspect ratio.

### Changed defaults

| Option | Before | Now | Why |
|---|---|---|---|
| `qt-pin-controls` | off | **on** | The design keeps the bars beside the video |
| `qt-video-autoresize` | on | **off** | The window keeps its size when a video starts |
| `qt-max-volume` | 125 | **200** | The design's volume control goes to 200 % |
| Loop hotkey (`key-loop`) | `L` | **Shift+L** | `L` opens the library |
| Next / previous | | also **`<` `>`** | |
| Next / previous frame | | also **`.` `,`** | |
| OSD message duration | fixed | **`osd-duration`** (1000 ms) | Set from the notification duration setting |
| Update checks (`qt-updates-notif`) | on | **off** | VideoLAN's update feed offers the official VLC, not this build |

### Fixed

**Freezes and crashes**
- The interface froze when a hotkey waited on the video output: hotkeys now go to the core from their own thread.
- A deadlock between the player, the input resource and the interface thread: `input_resource_SetInput` now runs in the input thread's `Init`.
- A deadlock when the video window was enabled or disabled: `vlc_window_Enable` / `Disable` are called outside `window_lock`, and `Enable` gets a copy of the configuration.
- A crash on exit with MinGW (Qt's thread-local timer outlived the libstdc++ destructor key).
- An assertion on iPhone HEIC photos (`ES_OUT_DRAIN`); HEIF images show the primary grid instead of each tile.
- Wrong colours and Direct3D 11 device removal when switching video filters; a plane overrun in the interactive filter picture pool.
- Video filters (extract, gradfun, gradient, grain, invert, sepia, sharpen) refuse to open when input and output formats differ, instead of producing garbage.

**Interface**
- The window shrank by 16×8 px on every restart (Windows' resize borders weren't counted). It now opens at 1280×720, centred, the first time, and restores maximised and fullscreen windows to their normal size.
- The waveform seek bar and cover corners were rebuilt without Canvas, which VLC's Qt Quick lacks; the waveform helper gets native paths on Windows.
- Rate and delay changes are announced after the player lock is released.
- Developer mode was on whenever the setting read back as the text `"false"`.
- Importing a profile with a setting that no longer exists failed: the setting is now skipped.
- The effects dialog no longer cancels itself while closing; popups are centred on whole pixels; the title bar stays draggable while a dialog is open.
- The audio effects hint showed an internal name (`audioBridge`).
- The registry language read is type-checked and the key is closed.

### Build

- **Windows Docker build**: `extras/juxtopposed/win64-docker.ps1` (host) runs `win64-docker.sh` in VideoLAN's official `vlc-debian-win64-posix` image with prebuilt contribs. Objects persist in a Docker volume; `-Quick` skips configure; `-Lint` runs qmllint on changed QML; `-Volume` and `-Strip` make a separate stripped release build.
- The SRT, x265 and GME plugins link the static unwinder, so they don't import `libgcc_s_seh-1.dll`, which the plugin loader can't find.
- `vlc-waveform` links its runtime statically on Windows.
- OpenSubtitles uses a WinHTTP client on Windows, so the QtNetwork dependency is gone.
- License headers on every new source file; Meson and Autotools list the same QML files and resources; line endings normalised to LF.

---

## M3 · Dialogs, settings and playback tools · 2026-10-13

*By MrDouglax, in [JuxtopposedVLC](https://github.com/SrDouglax/JuxtopposedVLC).*

### Added
- Redesigned settings on a staged QML model: startup, file logging and diagnostics, Last.fm, developer mode, add-ons, audio device preview with rollback, DPI-scaled navigation, clearing history under Privacy.
- A three-step onboarding: welcome, theme, shortcuts.
- A keyboard shortcut editor with staged changes and a confirmed reset.
- Transactional audio and video effects, equalizer preset curves, effects inline in settings.
- Sleep timer (stop or pause), control bar profiles and a personalisation menu.
- Control bar customisation on the live player; profiles keep a safe subset of settings.
- New controls: favourite, file and artist name, frame rate, resolution, zoom, HDR, divider.
- Mini player with a live queue, picture-in-picture, a dedicated music view, a blurred backdrop.
- A **waveform seek bar** computed by the isolated `vlc-waveform` helper, and a *waveform* audio visualisation.
- HDR output selection, depending on the video backend.
- Advanced subtitle sources (OpenSubtitles, links), series timing presets and a sync timeline in the tracks menu.

### Fixed
- QML delegates, series lifetime, light theme contrast, popup checkmarks, video resizing during effect rollback.

## M2 · Library, playlists and subtitles · 2026-10-13

*By MrDouglax.*

- A compact tracks and playback panel with chapters and bookmarks.
- Create and edit playlists from the library; native *Open media* actions.
- Subtitle choices remembered per media, restored for direct playback too.
- Header layout for narrow windows; video cards, header, sidebar and floating player aligned to the design.

## M1 · First native shell and player · 2026-10-12

*By MrDouglax.*

- The redesigned window shell and player controls (window buttons, adjacent playback controls, design defaults).
- The redesign icon set and the four volume states exported from Figma.
- Fixed opening videos through nested navigation.

## M0 · Baseline and build · 2026-10-12

*By MrDouglax.*

- Linux Docker build, smoke tests and launcher (`extras/juxtopposed/`).
- A Windows CI workflow with MinGW runtime packaging.
- Plans, Figma coverage maps and validation evidence under `.specs/`.

---

## Differences from upstream VLC

Most of the work is in the Qt interface (`modules/gui/qt`). These changes touch the rest of VLC; they're
the ones to watch when merging upstream, and the candidates to propose to VideoLAN.

| File | Change |
|---|---|
| `src/input/input.c` | `input_resource_SetInput` moved to the input thread's `Init` (deadlock) |
| `src/video_output/video_output.c` | Window enable/disable outside `window_lock` (deadlock); pool fallback for other chromas |
| `src/video_output/window.c` | `vlc_window_Enable` passes a copy of the configuration |
| `src/video_output/video_text.c` | OSD duration from `osd-duration` |
| `src/libvlc-module.c` | `osd-duration` and `media-library-enabled` options; hotkey changes (see *Changed defaults*) |
| `src/libvlc.c` | The media library is created only when `media-library-enabled` is on |
| `src/player/medialib.c` | External subtitle and soundtrack files from the media library attached before playback |
| `src/audio_output/filters.c`, `output.c` | The *waveform* visualisation choice |
| `modules/visualization/visual/` | Oscilloscope code moved to its own file; waveform effect |
| `modules/demux/mp4/heif.c` | Primary grid shown; PCR reset after drain (assert) |
| `modules/video_output/win32/direct3d11.cpp` | Unsupported CPU chromas and mismatched pictures refused |
| `modules/video_filter/{extract,gradfun,gradient,grain,invert,sepia,sharpen}.c` | Refuse differing input/output chromas |
| `modules/text_renderer/freetype/freetype.c` | `freetype-fontsize` brought back; default text direction |
| `bin/winvlc.c` | Portable language file read before the registry |
| `src/misc/log_secrets.c`, `src/misc/messages.c` | Logins and tokens left out of every log message |
| `src/input/item.c` | An address's name without its query, login and passwords |
| `modules/access/http.c`, `modules/access/live555.cpp`, `src/config/chain.c` | Log lines in a form the log recognises a login in; no request printed past the log |
| `modules/keystore/{secret,kwallet}.c`, `src/misc/keystore.c` | No Secret Service: the next keystore; an entry without its secret; a refused write is an error |
| `modules/control/dbus/dbus.c` | A link's address, and a picture's with a query or a login, stay off the session bus |
| `bin/cachegen.c` | Windows: a watchdog ends vlc-cache-gen once no plugin has loaded for 90 s (10 minutes at most), so a hung plugin can't keep it running |
| `src/win32/filesystem.c` | `vlc_pipe()` names pipes per process (`vlc-<pid>-<n>-<time>`), first instance only, no remote clients |
| `src/preparser/preparser.c` | Falls back to the in-process preparser when the external one can't start |
| `bin/Makefile.am`, `bin/meson.build` | Build the `vlc-waveform` helper |
| `extras/package/win32/package.mak` | Credits, changelog and font licenses in the package |
| `modules/misc/gnutls.c` | No TLS False Start: HTTP/2's sending thread encrypted with a cipher state its receiving thread had just replaced (crash) |

[Unreleased]: https://github.com/KuchiSofts/vlc-redesign/compare/v0.5.7...main
[0.4.1]: https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.4.1
[0.4.0]: https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.4.0
[0.3.1]: https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.3.1
[0.3.0]: https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.3.0
[0.2.6]: https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.2.6
[0.2.5]: https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.2.5
[0.2.4]: https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.2.4
[0.2.3]: https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.2.3
[0.2.2]: https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.2.2
[0.2.1]: https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.2.1
[0.2.0]: https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.2.0
[0.1.0]: https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.1.0
