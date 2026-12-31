# VLC Redesign: master plan

What is finished, what is left, and in which order, for every program, platform and screen of VLC Redesign.
It is the source for the [roadmap](../ROADMAP.md), the [README](../README.md), the wiki (with its *Design check*
page) and the release notes. Last updated: 2026-10-25, build 195 of the `redesign` branch.

**Status:** 🟢 done · 🟡 in progress or partly done · 🔴 to do or missing · ⚪ idea or research
**Pixel check:** 🟢 measured identical to the Figma frame · ⏳ not measured yet
**In the app ⏳:** merged and built, not yet checked in the running program (6 lines today)

## Now

What is being worked on, updated as it changes (2026-12-27):

- 🔨 **Round of 2026-12-27, before 0.9.20.** Three rules from the owner, kept from now on. (1) Every feature and
  option is in every app on every device, or the reason a device cannot have it is written down. (2) A request
  for a feature is judged before anything is built: is it good for the program, can it hurt what exists, and
  does it belong in a plugin, behind an option that is off, or on for everyone; security comes first. (3) A
  version is published only when no issue, pull request, Discussion or task is open; `release-check.py` now also
  names a new message in an old or closed thread (`extras/juxtopposed/release/threads.py`).
  #364, 2026-12-28: its reporter cast to the TV from the menu on the video; the same list in the Mac's menu bar
  showed the TV, took no click, and the app stopped answering when the search's countdown ended. Not
  reproduced (no Mac here), so three candidates are changed, the best fit first. (1) The end of the countdown
  closes the searches, on a thread of their own since 0.8.0 (the UPnP one waits for the network), and the Mac's
  Bonjour search lives on the run loop of the thread that opened it: it was stopped, and its lists emptied,
  under its own callbacks. It is closed on its own thread again (`renderer_manager.cpp`). (2) The "Scanning..."
  row was the one widget inside a menu of the system: a line of text on a Mac (`custom_menus.cpp`). (3) One
  Renderer menu was shared by every Playback menu: each makes its own now (`menus.cpp`); the menu on the video
  that worked was that same shared one, drawn by Qt, so this one is tidiness more than a cause. With them: a
  device's picture is kept once fetched (each new menu asked every device again; 256 pictures at most, each
  cut to 64 by 64 since the picture comes from the network; not in Qt's picture cache, which lets go of a
  picture half a minute after the menu's rows are gone), and a list's rows have no menu role (a
  precaution: Qt gives a role by name only to items one level under the Mac's menu bar, and no list is there).
  The Mac launch test picks the bar's item and notes whether it acted, or that it got no answer in 20 seconds.
  On the arm64 runner it acted (2026-12-28: "ok: Playback › Renderer › <Local> in the menu bar"); that run
  has no cast device and does not wait for the countdown, so the freeze itself is still unproven.
  Open until its reporter confirms; a sample of the frozen app would name the cause.
  Done in this round: the logo's color on every logo (#397: the thumbnail's small icon in Explorer, Welcome,
  About, the classic About, Media information, the video window of its own), and the crash at quit of #364's
  report from a Mac (what only the QML engine owned was freed after the media library: the compositors that
  keep the engine sweep it when the interface is unloaded; the order was reproduced on Windows, one late
  listener from the Videos page before, none after on any page; no Mac was at hand).
  Each change was reviewed on its own and the findings taken: the engine is collected twice (a collection under
  way frees nothing new), the classic *Add to playlist* window left open at quit had the same fault (seen in the
  log's new line, fixed: it goes with the dialogs), the Windows launch test quits from the Videos page on both
  window paths, and the macOS step fails on CI where it would be skipped. Left open from that review, not
  reproduced: the cover threads of Qt's picture reader, which unregister from the library on their own thread
  (`mlcustomcover.cpp`); the log's line names it if it ever happens. The icon helper is started off the
  interface's thread with Windows' own call (a `QProcess` that failed to start there ended VLC in a test).
  The fixes were reviewed again: the classic *All VLC options* window had the *Add to playlist* fault too (one
  listener in the log before, none after), the classic About follows high contrast, a cover is not read again
  at each color dragged in the theme editor, the helper's starts keep their order, and the start page's list
  compares a folder's name with the pages' translated names. Not found: why `QProcess` ends VLC there.
  A third round, each fix tried before and after: a quit from outside while a hotkey is being chosen in the
  classic preferences ended the copy with an access violation (the window was deleted under its own key
  dialog; left to the closing of all windows there, exit code 0); a logo color taken back while the helper
  was still starting was never sent to Windows (a stand-in helper that records its calls: one call and no
  reset before, the color then `default` after); a link with a damaged percent sign no longer throws.
  Window checks before the upload found two faults that 0.9.19 has too: a copy closed in fullscreen twice came
  back as large as the screen, and a copy started in fullscreen left it without its frame, its content cut and
  its place saved 8 pixels off (measured: style `0x96000000` before, `0x96cf0000` after; all five parts of
  the window script give the expected rectangles, maximized and fullscreen together included). Not taken
  from the reviews, with the reason: a wait of up to 5 s for the helper's process (it would delay a quit) and
  one more kept icon for the classic About. Left open, not run: a quit from outside while a file picker of
  the classic preferences is up (a native picker runs no loop of Qt's, so the window is deleted; choosing a
  file afterwards would write to a control that is gone). The window work was reviewed as one change: the
  test for a held fullscreen is for Windows only now (a Mac's green button leaves the hold behind, and the
  window's later moves would not have been kept), and the fullscreen start also gives the right rectangles
  with the `win7` and `dummy` compositors. Still owed: the choice of the rectangle that is saved as a
  function with tests of its own (the window script is not in the repository), and the script at 125 % and
  175 % and on a second screen. Windows only: nothing of the window work ran on Linux or a Mac.
  The first CI run of the round failed in the ARM64 install test, and the fault was the test's: its new
  step (quit with the Videos page as the start page) wrote the start page into the copy's portable
  folder, and a copy installed for everyone keeps its settings with the user's. On a runner the step
  now edits those; on a person's PC it never does.
  After the merge (pull request #416, 2026-12-28): the launch test and the ARM64 check end before they
  write anything when the copy they are given is installed (`installed-copy.ps1`: the installer's
  registry entry, for everyone or for one user, or an uninstaller beside it), unless they run on a
  runner or `VLC_REDESIGN_TEST_INSTALLED=1` says the machine is made to be thrown away; tried on a
  made-up installed folder (ended, nothing written) and on an unpacked copy (29 lines, 0 failures).
  The Videos-page step keeps a picture (`videos.png`, with the run's logs), since an exit code does not
  say which page had opened; on the Mac runs of #416 both pictures show the Videos page. On Windows it
  is the window's own picture (`PrintWindow`), not the screen's: in the runs of #417 the x64 picture
  showed the Videos page, and both ARM64 ones showed Windows' first-run privacy screen, which covers
  the desktop of that runner for a while. The window's own picture shows the page on a hidden desktop
  too (tried on this PC), and never anything of a person's screen. Linux had no such step: one is added to its test job (the installed .deb, the Videos page
  as the start page, the signal VLC sends itself to quit, exit code 0, no model left, a picture); tried
  by hand on the AppImage of #416 in a container, where the picture shows the Videos page.
  Read from CI and no more than that: Linux runs on X11 (Xvfb) only, nothing on Wayland. So VideoLAN's
  Wayland change of that day (`c1dad2c4ca`, the video's place after the window is maximized or tiled) is
  merged as read, compiled by CI and not seen on a screen.
  Six more the same day, up to `5625512e99`: the window resized to a video keeps the video's shape when
  the video is larger than the screen (VideoLAN's new code, with the redesign's two changes kept: the
  setting is read at each video, and a size difference below zero counts as zero where VideoLAN asserts),
  a DVD-Audio demuxer by name, a test of the list of player controls (added to `buildsystem/rules.am`,
  where the redesign keeps the interface's build lists) and meson files. Merged as read. CI compiles its C
  and C++ but the new test program, which only `make check` builds; the meson files are not used by our
  builds. The window was measured on the Linux package before and after (X11, a 1280x720 screen, 100 %
  scale): a 1080x1920 video gave a 1280x720 window with black bars beside it and now gives 323x720; 1600x1600
  gave 1280x720 and gives 573x720; 2560x1080 gave 1280x720 and gives 1280x634; 640x360 gives 642x509 as
  before. On Windows (2560x1440 at 100 %, a work area of 2560x1400): 1080x1920 gave 2576x1400 with black bars
  and gives 717x1400; 1600x1600 gave 2576x1400 and gives 1315x1400; 2560x1080 gave 2578x1183 and gives
  2576x1182; 640x360 gives 658x517 as before. The window is resized where it stands, so a tall one can end
  below the screen's bottom edge, before and after alike. Not seen on macOS, nor at another scale.
  Five more the same day, up to `e4c67a382d` (read first: nothing that runs at build time, no network, no new
  dependency): the library's video information panel shows the file's size, two Apple sound outputs play
  their last sound out at the end of a file (`drain`), two fixes of the iOS video view. One change on our
  side: the panel's label is the play queue's "File size" with a colon in place of VideoLAN's new "File
  Size:", which would be one more text in each language. Qt's size formatter takes the number as a double
  (read in Qt 6.12's source), so a file above 2 GiB is shown right.
  Three more late on 2026-12-28, up to `129f3eec08` (read first, no conflict, no new text): the display is not
  sent a projection it already has (`src/video_output/display.c`), the OpenGL output's restart flag starts
  false, and a case in VideoLAN's video output test, which passes here with the merged files (core test
  container, AddressSanitizer).
  One more on 2026-12-29, up to `59beceb335` (read first): one line of VideoLAN's own macOS interface, which
  our app does not have.
  Ten more on 2026-12-29, up to `738b7cca5e` (read first and checked as a download: clean; no new text). A
  request that a `vlc-preparser` process is running can be cancelled (the serializer retried on `EINTR` and
  lost the cancel; `src/preparser/external.c` now fails the reads and writes of a cancelled request and
  calls the callback after the task left the running list), the playlist is made when its preparser cannot
  be, the helper's JSON reads a seek position only for position seeks, 20-bit and 12-bit PCM from RTP has
  its surround channels reordered in `araw.c`, and the build declares the external preparser only where
  `vlc-preparser` is built (not with `--disable-vlc`, not for the Windows Store). The thumbnail tests run
  their helper-process passes now: their condition was inverted, so those passes never used a helper.
  One conflict, in `src/preparser/external.c`: both sides had fixed the entry assert of
  `preparser_pool_JoinStoppedThreadsLocked`; VideoLAN's form is kept. One change of ours on top: with the
  cancel kept, a cancelled request ends as a failure, and the pool then stops its helper and starts a new
  one. That was done under the pool's lock, which `Submit()` and `Cancel()` take with the playlist locked,
  so the thread gives up the lock for it, as it does for its first process. Its review found one
  regression, taken: a pool closed while a helper was being started found none to kill, and then waited
  for that helper to start and leave by itself, so the closing pool kills at its last step too (about
  0.1 s over a run of the test in the container, where a helper starts that fast; a new program on
  Windows can take seconds). A restart that fails is logged. Left from that review: the callbacks of
  what is still queued when the last thread ends run under the pool's lock (older; the playlist's returns
  at once on a failure). Tests in the core container (ASan): the thumbnail test with its helper-process
  passes and a case of ours (a request cancelled while the helper runs it, twice in a row, then the pool
  deleted at once), 15 runs of 15, no helper left behind; a temporary mark showed three restarts a run
  (VideoLAN's timeout case and the two cancels). The playlist test passes; the internal against external
  comparison passes with the leak check off (the test does not release its own two items, VideoLAN's
  and older than this range); the thumbnail-to-files test skips there (no swscale). On Windows (the
  tests are not built there) one silent VLC was driven over its rc socket: 30 items queued and the
  playlist cleared at once, five times, gave a new `vlc-preparser.exe` each time and never two; a clear
  and a quit together ended VLC in 0.8 s with no helper left and no warning in the log. Not run: macOS.
  One more on 2026-12-29, `9134f234bf` (read first and checked as a download: clean; no conflict, no new
  text): three patches to the libssh2 of the contribs, for RSA keys in the OpenSSH format where that
  library uses libgcrypt, with two fixes on its error paths. Sources of a library only: a package has
  them once the prebuilt libraries it is built with do (the Windows and Mac builds take VideoLAN's newest
  archive that exists for the tree).
  One more on 2026-12-29, `f982116b5a` (read first and checked as a download, no conflict, no new text): the
  H.264 and HEVC packetizer keeps a block's times, flags and side data when it must copy the block to convert
  it (`modules/packetizer/hxxx_nal.c`); VideoLAN saw undated pictures dropped with VideoToolbox. Read here:
  only VideoToolbox (macOS) and the MP4 muxer convert this way; MediaCodec, the Windows MFT decoder and NVDEC
  ask the helper for the other form, so nothing changes for them.
  Five more on 2026-12-28, up to `8da99d8a88` (read first, no conflict, no new text): a podcast feed whose items
  have a `<link>` and no enclosure plays its links (the links of a feed with enclosures stay web pages), a leak
  on a feed cut short, and closing a Lua extension (the descriptor table destroyed under the command lock, the
  player listener removed once), with a podcast test and a Lua test.
  Ten more the same day, up to `3f24066069` (read first, the same result; no new text): the OpenGL video
  output's chain of filters. The crop of a side-by-side or top-bottom 3D video moved from the renderer to the
  importer, a renderer put in behind a scaler takes the scaler's size (it took the source's), a filter is told
  when its output is flat, and two test programs that only `make check` builds.
  Measured and fixed: discussion #413, the sound after the picture at a higher speed (the reporter,
  2026-12-28: at 1.5x, seen at once on lectures whose words light up as they are spoken, and VLC 3 does not do
  it; three values of the time-stretch filter in vlcrc help them: stride 22, overlap 0.25, search 10 where the
  defaults are 30, 0.20, 14). A clip with a flash and a beep every 0.96 s was played on Linux into a sound
  device that plays nothing; one program recorded the screen and the sound, and the time from each flash to
  its beep was taken (15 to 38 pairs a run, spread 5 ms; two starts of one case differ by up to 3 ms). At 1x:
  VLC 3.0.20 +7 ms, 0.9.20 +1, VideoLAN's own VLC 4 (their daily build of 2026-05-01) +1. At 1.5x from the
  start: +11, +31, +30. At 2x: +5, +22, +25. After a jump at 1.5x: 0.9.20 +39, VideoLAN's +40. At 1.5x without
  time-stretch: 0.9.20 +3. With the reporter's values: +19. The lag does not grow. It is VideoLAN's VLC 4's,
  and the time-stretch filter's: `scaletempo.c` gives nothing out while its queue fills (VLC 3 gave an empty
  block dated by its input) and dates its output by the newest block it took in, two blocks after the sound it
  gives out; the output starts its device and its clock at the first date it gets. With 21 ms blocks that is
  43 ms of the file: 28 ms at 1.5x and 21 ms at 2x, as measured. The change: the output is dated by the frame
  at the front of the queue; the queue is emptied at a jump (the filter had no flush, so up to 50 ms from
  before the jump was played after it); back at 1x the queue is played out before the next block (it was
  dropped, which made all that followed early by its length: a first version that dated right and still
  dropped it gave -19 ms after 1.5x to 1x). Before and with the change, the filter built from it and put in
  the Linux package of main: 1x +1 and +2; 1.5x from the start +31 and +6; 2x +22 and +3; after a jump at 1.5x
  +39 and +6; after a pause at 1.5x +31 and +9; 1x to 1.5x while playing -7 and +6; 1.5x to 1x +7 and 0; 2x
  to 1x +14 and 0; 3x to 1x +18 and +1; 2x to 1.5x +28 and +6; 3x to 1.5x +34 and +8; the reporter's values at
  1.5x +19 and +6. With AAC in an MP4, after a jump: 1.5x +39 and +7, 2x +34 and +1. The pitch filter
  (`scaletempo_pitch`, 2 semitones, off unless chosen) shares the code: 1x +62 and +9, 1.5x +90 and +26; its
  queue is dropped, not played out, when the shift is back at 0.
  After the review of the change: a change between two speeds keeps the frames still to be skipped (VideoLAN's
  line forgot them, and the sound stayed late by them after a change from 2x and more: 4x to 2x +23 and +1, 3x
  to 1.5x +34 and +6), and the filter's state is emptied too when the skipped frames end exactly with a block.
  Two limits are written in the code as shortcuts: there is no drain, so the queue (50 ms) is lost at the end of
  a stream, as before, and now at a discontinuity that the core flushes; and the pitch filter counts its queue
  in what comes in, which is not the stream's time when the speed filter runs before it (the +26 above). Slower
  than 1x a moment of sound is played twice, a stride apart, and its first time is ahead of the clock: 0.5x from
  the start +56 and -30, after a jump +62 and -27; 0.75x -8. 1.25x +4, 3x from the start +12. Dating a stride by
  its middle was tried and not kept: 1.5x from the start +1 in place of +7, then -3 in place of 0 back at 1x,
  where it stays.
  Windows, Linux and macOS share the file; the
  Android app (VLC 3's core) and the Samsung TV app do not have the fault. Not measured: Windows and macOS,
  where a real sound device is needed.
  Found on the way, measured, not in this change: an MP4's edit list is not applied at the start of a file.
  `MP4_MapTrackTimeIntoTimeline` takes the start of a track's edit off its times only when the track does not
  begin before it (VideoLAN's `7acbebf3ec` of 2021): at the start of a file no track passes that, after the
  first jump every track does. So two tracks whose edits start at different times are apart from the start of
  the file until the first jump. A file from ffmpeg with B-frames (the video's edit starts at 80 ms, the AAC
  sound's at 23 ms) plays its sound 56 ms early at 1x, in 0.9.20 and in VideoLAN's VLC 4 alike (VLC 3: 0); one
  without B-frames (0 and 23 ms) 25 ms late, and 52 ms late at 1.5x before this change, where the time-stretch
  fault came on top: the likely case of the report, a recorded lecture. A fix is written on the branch
  `work/0.9.20-mp4-start`, replaced in 0.9.21 by another one (the start always taken off, as VLC 3 does; a sample from before its edit dated at the
  start and marked as pre-roll) and measured with the reader built from it: with B-frames, 1x from the start -56
  and +2, a jump back to the start -56 and 0; without B-frames +25 and +1; a fragmented MP4 without an edit list
  +3 and +1. Its review asked for more before it goes in: AAC with a longer start than ffmpeg's (2112 samples
  from Apple's encoder, 2048 from fdk-aac), where the decoders keep their own count and the sound would still be
  23 to 48 ms late; a sample that begins before the edit and ends after it; a start trimmed in the middle of a
  video; an edit that begins after the track's end; a fragmented file with samples and an edit in its header.
  Its own pull request. A start with the speed already set (`--rate`, or the speed kept from the last media)
  showed two values from run to run, 8 to 13 ms apart, in main as well (the B-frame file at 1.5x from the start:
  -8, -9, 0): the first block of sound is decoded, waits for the buffering, and was played at 1x, because the
  speed reached the sound output on the decoder thread's next turn. A pending speed is now applied before the
  block is played (`decoder.c`).
  Judged and built: #415, the start page as a pinned folder or playlist (a small extension of the existing list
  with the existing pins, no new text to translate, a pin that was removed falls back to Home; the setting is a
  text now, a page's number or the pin's key, and the Settings model lists the pins so its own check takes them;
  on the desktop, the other apps have no start page yet). Judged, not built: discussion #414, the part between A and B saved without converting (Record already does it
  while the part plays; a button that is off the bar by default is worth it on the apps with VLC's core, the
  Samsung TV app has none: not promised); #364's second half, casting from the phone and the tablet finds no device: the
  Android app's libvlc (3.7.8 from Maven) carries one finder of cast devices, `microdns_renderer`, and one output,
  `stream_out_chromecast`, and the app has no SSDP search of its own, so it lists Chromecast devices only. The
  desktop also casts to DLNA TVs: a missing feature on Android, first in the list below.
  Built on 2026-12-29 in the Android app: the TV plays the device's file itself (SSDP search, a description read with
  limits, a file server for one file, one address and the time of the cast, AVTransport and RenderingControl
  commands), and its reports go through the player's own events, so the queue, the service and the screens are the
  ones of Chromecast. Three reviews, their findings fixed; 24 unit tests; run in a phone (Android 14) and a tablet
  (Android 16) emulator against a software receiver. A Samsung TV (2017) played, paused, resumed
  and seeked an MP4 served the same way by a script, and played the desktop's own cast; then the app itself, on a
  phone (Android 17), found that TV and cast to it: play from the middle, pause, seek back, stop, on here from there.
  Left: a long film with the screen off (Android 14 and later keep the Wi-Fi lock only while the
  screen is on), unplugging headphones pauses the TV, DLNA.ORG_PN for older TVs, ACCESS_LOCAL_NETWORK once the app
  targets Android 17. Limits: not
  converted, no subtitles on the TV, one speed; a long pause with the screen off may end the app's part.
  The apps compared option by option (2026-12-27): `platforms.yml` records nothing per feature yet. Missing
  outside the desktop, by weight: themes (Colors, Edit theme, the 17 themes, any accent, the logo's color and
  an icon of one's own); the start page; card sizes and the folders' Details view; updates inside the Android
  app; pinned folders and playlists on the Samsung TV; different defaults for options the apps share. Next: a
  table per feature in `platforms.yml` that `release-check.py` reads, then the gaps in that order.
  Read on 2026-12-28: VLC's core was read line by line beside a rewrite of it, which gave a list of 26
  suspected defects, each checked against the code again before anything was changed. Two were ours and are
  fixed with tests: the log's names of secrets were compared through the C library, which in a Turkish or
  Azerbaijani system language does not match `COOKIE:` with `cookie:` (the test now runs in that language, and
  once without the sanitizers, whose own comparison hid it), and the step shown for a run of jumps could count
  from another run's start or another media's. The others are in VideoLAN's own files; fixed here, a few lines
  each, are those a user, a file or a server can reach (a time format that gives nothing, `$L`, a cookie's
  empty path, an unset subtitle color, `&#0;`, the display's color profile on Windows, `BB15`) and four that
  are one or two obvious lines. Left as they are: what needs memory to run out, what no caller reaches, and
  two where a fix would change how sloppy addresses and option chains are read today. Two of the fixes in
  VideoLAN's files were run on their own, from the file's real lines, before and after: the time format (in
  German `%p` gives nothing, the old loop was still going after 15 s, the new one returns an empty text) and
  the character codes (7 of 12 texts came out wrong before, none after). The others were read by a second
  reviewer and are compiled by the CI; on Windows the fix of the time format rests on the handler that the
  start-up code of `vlc.exe` sets for a call the C library refuses (it is there in the x64 and ARM64 builds).
  That was then run on the Windows x64 build of the CI: a marquee text of `100%`, `%p %H:%M` and
  `50% off %Q` each played and ended in 4.3 s, where the build before never returned from `100%` (still
  running after 40 s), and the log shows the window's color profile read (3,144 bytes).
  The other apps, for these fixes: the Samsung TV app has readers of its own and was read for the same faults (a
  character code of 0 stays as text, a color needs its three numbers, it keeps no cookies and has no time
  formats): nothing to fix. The Android app carries VideoLAN's built core (libvlc 3.7.8), which a fix here does
  not reach; its own log filter never used the C library's comparison.

  The second list, the same day (later items of that reading, all in VideoLAN's files). Fixed: the shuffle
  helper (shuffle with Repeat all, the last unplayed item of a later round chosen by hand: the next draw
  divided by zero; the review of that fix and random steps with removes found two more: a selection while
  the whole list is history, and the last item removed while it was next on the way back, which was then
  given as the next one), the second picture of a filter that gives two (it skipped the filters after),
  `vlc_rcu_synchronize` (it waits for both generations, and a fence on each side keeps a reader and a
  waiting writer from missing each other on ARM64), the settings file (a last line with no line break lost
  its last character; a value with a line break wrote a line of its own; on Windows the file was deleted
  before the new one replaced it) and `vlc_tick_to_str` (the furthest negative time). How they were
  checked: the core was built on Linux with the address and undefined-behavior sanitizers, and one program
  ran each case against that library with VideoLAN's lines and then with the fixed ones. Before: second
  pictures that missed a filter or passed one twice, `network-caching=1234` read as 123, an injected line in
  the saved file, a stack that ran out; after: none of them. The shuffle helper ran 8 sizes of 400,000
  random steps (next, previous, select, remove, add) with its indexes checked after each: two faults before;
  after, no crash and no fault of these two kinds, and each new test fails without its fix. Three steps in
  VideoLAN's unchanged functions still leave "next" outside the range the file's own comment gives (with
  Repeat all, Previous on a list that has played nothing; a removal of the current item after going back;
  Previous after Repeat all was turned off in a later round); none of them crashes, and they are left to
  VideoLAN. For the RCU a reader is held between its two steps
  while two waits pass: the second wait returned while the reader still held the data 5 times of 5 before,
  never after. VideoLAN's own 30 core tests pass on the fixed library, and the shuffle helper's tests, with
  the new cases, now run with our unit tests. The Windows rename was tried first outside VLC, with both C
  libraries of our builds: a rename over an existing file fails with EEXIST in each, the one-step
  replacement works when nobody holds the file and is refused when any program does, even one that shares
  it for delete. So a held file is still removed first, as before (on Windows 11 that works with such a
  holder), and a failure of both is reported. The removal is tried only when Windows answers "access
  denied" (error 5, its answer when the settings file is held): with the temporary file held instead it
  answers 32, nothing more is tried and the settings file is not touched. A review found that it was
  removed there, as in VideoLAN's code: on the build before this change, a program that held the temporary
  file during a save cost the settings file 5 times of 5. The replacement may copy, as the C library's
  rename does: without that a destination on another drive is refused (error 17), measured between two
  drives. On the build with the change the same program left the settings file there and unchanged 6
  times of 6, with the refusal in the log.
  Three more came later that day: the random generator's key was never read on Linux and macOS (the loop
  that reads it started with a condition that was false; VideoLAN's 3.0 branch reads it), and on Linux a
  write to a closed pipe reported "try again" and, with a system language that is not installed, every
  error message after the first was "unavailable".
  Against the same library: two processes held at one clock time got the same 16 bytes before and different
  ones after; the write gave EAGAIN before and EPIPE after; three messages read "Permission denied", then
  twice "unavailable" before, three times "Permission denied" after.
  The third list, the same day (items 55 to 135 of that reading: the player, the video and audio outputs, the
  plain demuxers, the timeshift, the stream manager). Each item was first judged by reading (real, already
  fixed, wrong, or needing memory to run out) and only the real ones were changed. Fixed, with how each was
  checked: stereo mode (a file with a tone on the left only, played into a WAV file per mode: before, every
  mode gave the same two channels; after, Left is the tone alone, Right is silence, Reverse swaps them, Mono
  is both at half level; not in bit-exact mode and not on more channels mixed down to two), previous chapter
  (the player decides with the time that is played and tells the input, which reads ahead of it by the
  buffering; a new case in VideoLAN's player title test, 10 chapters of 10 seconds, fails on the code before),
  the shuffle helper (an item added after the start of its history was removed: a new test that fails with
  the old condition), a cut WAV (500,000 bytes of a 10 second file: refused before, 5.8 seconds played after),
  the time after a jump in AU and raw audio (the same as in WAV after, another before). Read and built, not
  run: the states restored from the media library (the test build has no media library; the speed goes to the
  input that starts, a state back at its default has its row removed, the zoom and the crop are saved), the
  stream manager, the timeshift, the add-ons manager, VOC, XA, STL, DV and AIFF. The core was built with the
  address and undefined-behavior sanitizers after each group, and VideoLAN's 30 core tests pass. Each group
  had its own review; what the reviews found is in the commits after them (a download that held the add-ons
  thread at closing, two kinds of waiters on one condition, a user's subtitle file that must stay first, a
  crop that could never be taken back, the saved speed given to the wrong input, the read-ahead in the
  3 second rule). Known and left: the zoom, the aspect ratio and the crop of the first video played after a
  start are not put back (there is no video output yet when the states are read), and a looping broadcast
  whose only input is missing starts again at once.
  The fourth list (2026-12-29, items 145 to 164 of that reading: the Windows modules, the installer, the
  updater, our tests). Judged by reading first, as before; then a Windows build was made of the branch and each
  fix was run where the test PC allows, against a 0.9.19 copy. `--language=fr -I dummy file`: before, the
  option after it was dropped and its value opened as a file; after, the file alone is opened. Recording
  what an output device plays: before, "cannot get capture client"; after the first fix it opened with a time
  some 58,000 years back at every packet (an unsigned difference, found by this run and fixed); then no clock
  reset. A 320 by 200 part of the screen with the GDI capture: before, "cannot create bitmap" at every
  picture (the bit count was the whole screen's pitch divided by the part's width, found by this run); after,
  pictures, and the whole screen too. The Lua playlist scripts, which are listed by the rewound folder: 21
  before and after. The interface starts and answers, and a video plays on Direct3D 11 with a text over it,
  with no error of the output in the log. By reading only: the HDR10 values (no HDR screen), the Media
  Foundation encoders (the hardware encoder of the test PC refuses its output type before and after), Setup's
  request to close (it needs Setup run over a running copy), the registry readers, the list of sound devices.
  Dropped after a try: a change to the cast menu's icon cache and to its fallback icon, because that menu
  could not be looked at; both files are as before.
  The macOS modules of that reading (item 158) were read whole. Five faults are fixed by reading and are
  compiled by the macOS build of CI; none was run, there is no Mac: the silence mark of a block of sound,
  the device asked about for the headphone mode, the VideoToolbox decoder's answer for a codec it cannot
  decode, the encoder's block of parameter sets (used after it was released, read unset after a jump, and
  its times given to the picture), a leak in the digital output. Left to VideoLAN: the cursor's picture of
  the screen capture, which is never released (the function that makes it is a private one of the system:
  whether its answer is the caller's to release cannot be shown without a Mac, and a wrong release would
  crash at every captured picture), the cases that need memory to run out, a function nobody calls, and
  the gamma of sRGB video passed as 2 for 2.2 (a change of color that cannot be looked at here).
  The fifth list (2026-12-29, items 165 to 170 of that reading). Four of the six are VideoLAN's own macOS
  interface (`modules/gui/macosx`), which no package of ours has: the Mac app is built with
  `--disable-macosx` and the build stops if that plugin exists. They were not gone through line by line.
  The Lua scripts (item 169, 31 claims): 23 are fixed in 11 files, 4 were false, 4 are left (one is a
  name, one loop is needed as it is, one retry is VideoLAN's to shape, one is the ending of a temporary
  file's name). Run on a Windows
  build before and after, with the telnet interface and the web interface, no window and no sound:
  `playlist` marked no item and marks the one that plays; `set width abc` left the width as nothing and now
  keeps 70; after `set width 5` the next unknown command stopped the interface for good (a loop with a
  step of zero; it had to be killed) and now lists the choices and still answers `shutdown`;
  `unset_renderer` answered with an error page and now with the status. By reading, with a syntax check and
  a small self-check of the two text rewrites: VLSub (its window sits in the classic menu bar and was not
  opened; no search was made, a search sends the file's name and hash to a service), last.fm art, icast,
  Jamendo. Their review found three things the fixes had opened and they are closed: a failed hash kept the
  hash of the file before, an album whose whole name is in brackets became an empty name, and a number
  below zero changed from a step to a level in `common.volume`.
  The Apple modules (item 166, 18 claims): 11 files fixed by reading, among them the camera's block sized
  by the width (a frame taller than wide was copied past its end; sized by the rows now, a larger frame is
  dropped with one warning), the keychain's third write of a secret (a VLC 3 entry lost its end mark and
  was never offered), `putenv` of an array that was gone, leaks in the microphone capture, the
  notifications and the speech module. Their review: sound, with one warning line added. Nothing was run:
  the macOS build of CI is the only compiler these files have here. Not built in our app: the iOS sound
  output, the minimal interface, skins2, the watchOS test. Listed, not done, each needs a Mac to try: the
  OpenGL provider never releases its context and skips a release on two failure paths; the old OpenGL
  display flushes twice on a forced redraw; a block of sound is kept when Core Media refuses it (whether
  the system frees it then is not known here); the layer display deletes its renderer before the layer is
  closed, never frees its own memory, and recomputes a place without the flip. Older small faults the two
  reviews named in these files (unchecked results, a sort with two equal entries, a queued block that
  outlives its module) are for a later round.
  Live TV's Sign Out on the desktop got the rule of the two other apps: where a login ends, what is left of an
  address, and which address holds a login are one table (36 and 22 rows) that the Android unit test, the
  Samsung test and the service test run. Its review found that a save cut an address with a port and an `@`
  in its path down to its host while the keystore did not have it whole (a source made by 0.9.15, whose
  entry holds no address; a keystore locked at the first start; an entry that is missing): the port and the
  path were then nowhere. The file now gets such an address back as it had it until the keystore has it
  whole, and never more than it had; a new test with those three sources fails on the code before. The same
  review found why the service test crashed now and then: one check walked from the start of one list to the
  end of another. The desktop keeps a switched-off guide as a hash and writes an
  account's guide to a file of its own, so the two faults the reviews found on Samsung (a switched-off guide's
  link kept with its login, and the old address's guide links asked while the new one gave no answer) do not
  exist there.
  The next reviews, one per app, found more, and each finding was then checked in the two other apps:
  - Sign out while an update of the account is signing in. Desktop: the session that update got was kept in
    memory, and the account turned on again and updated was signed in with no password until the program
    was closed (fixed, a test holds the sign-in open across the sign out). Android: the guides left on the
    update's list were still asked, and an account with no password signed itself in again.
  - A save with another address, list or user. Samsung sent the old server's token to the new address with
    the first request and showed the old channels until the new one answered; Android kept the old channels'
    file. The desktop already dropped everything of the account before.
  - A login typed inside the address while the keystore's entry cannot be read. Desktop only: it went to the
    sources' file in clear (`http://bob:pa/ss@host`); refused now, as a login the older rule found
    (`user:password@host`) already was. A new
    address that reads as a host with a port and an `@` in its path is still saved as typed: nothing tells
    its digits from a port, and such a kind may have no password field.
  - A keystore that refuses to store: a form saved with nothing typed took the keystore's guide links into
    the file (desktop only, from the change that keeps the file's address; the store is no longer asked).
  - `http://bob@mail.example:2024?Summer@host`: the `@` behind the port in a query or a fragment counts as
    one in the path does, in the three apps (four more rows).
  - The first start after 0.9.19 on Samsung and Android: its Sign out forgot the password alone, and the
    channels and guide links the server had given stayed, a code inside. The desktop removed that folder
    already.
  - The name a form makes of an address whose password holds an `@`: Android put the end of the password in
    it. The desktop and Samsung read the host after the login is cut.
  - The next reviews (12-29): on the desktop a channel being opened signs in on the thread of its request,
    so a Sign Out pressed meanwhile got that session back after its clean-up had run; a session is now kept
    only for the account as it is when the server answers, and the kept lists go at once, not only when the
    update in progress ends (a quit before that left them). On Samsung a Save with another address while an
    update waited sent the name, password and token of the server before to the new address (the address
    was set before the old server's things were forgotten); a token from Sign in inside the form went with
    whatever address was typed after it; another API key, PIN or code is another sign-in; the first start's
    clean-up skipped a playlist with a sign-in whose link has a query and dropped plain guide switches of
    accounts that never had a login; guide switches were pruned at every start.
  - When is an account "another one" (what its server gave is forgotten)? Another address, link or user name
    in every app. Another password, PIN, API key or code too on Samsung and Android, where the kept lists
    lie in the app's storage as they came, with what the account was signed in with inside their links. Not
    on the desktop: its kept lists are sealed with a key from the keystore, a server's stream link is asked
    for when the channel is opened, and a film list of tens of thousands is not read again for a password
    typed again (pinned by `testAnotherAccount`). A name typed again loses nothing anywhere.
  - The second round on Android and Samsung (12-29). Android: every save of an account dropped the switch
    of a guide its server gave (a rename turned a switched-off guide on again); what the server before gave
    left the disk only in a job behind the update in progress, so the app closed before it showed the old
    lists under the new address at the next start; an Xtream update on its way was not checked; a link typed
    anew after a sign out that could not read the old one was cut at the next start; the name clean-up
    rewrote a typed name that ends in the host; Sign out stopped the update of every source; a job that
    still ran after the add-on was switched off could write an empty sources file. Samsung: Sign in pressed
    again kept the answer of the press before, and a save asked the server before for its guide once more.
    All fixed, each with a test that fails on the code before where a test can reach it.
    On an Android 16 emulator with a made-up server: a rename keeps the switch and asks nothing; a save with
    another password, and one with another server, user and password, each stopped at once: the source's
    folder is empty at once and after the next start only the new server is asked, with the new login only;
    Sign out while an update waits: the folder is gone at once and nothing comes back; turned on again: one
    request without a login, "Sign-in refused"; an account 0.9.19 left with a login in its address: its name
    is cleaned at the first start, Sign out is offered and cuts the login.
  - Known and left (small, none keeps a login where it should not be): on Android an account's request that
    is already waiting for its server when Sign out is pressed still answers a sign-in challenge, to that
    same server, and its answer is dropped (an account's load cannot be cancelled); a refresh queued before
    a save with another address can download the new lists twice; the programme data of a signed-out
    account's guide stays in the cache while no other source has channels; an account 0.9.19 signed out
    of with a login only inside its list's link needs Sign out pressed once more (it cannot be told from
    an account that never had a password). On Samsung a Tvheadend with no login reads its channels again
    once at the first start, and a Tvheadend typed in 0.9.19 with a login and no port gets the default port
    at its next save, which is another address.
  - The third round on the desktop (12-29). Sign Out removed the kept lists with the press but left the
    account's channels in the list until its queued job ran, behind whatever the worker was doing (a list
    with the login in its links stayed playable meanwhile): the list is built again with the press, and a
    test holds the worker to prove it (it fails on the code before). The film list of an account signed out
    of while it downloaded is not kept. `--language ""` in two arguments is no choice either, as
    `--language=`. Listed, not fixed (older, small): an update of the account itself that is in progress puts
    its state back until the queued job runs, seen only when the account is turned on again within that
    time; the programme data of a signed-out account's guide stays in the guides' cache while it is the only
    source (no login in it).
  - #442, the app icon on a tile: built 12-29, as the owner decided: the icon editor as it is, only smarter.
    The cone alone stays the icon as it was designed; what grew is the choice. The Logo part of the theme
    editor gains the corners of the rounded shape (Radius), a second color for the background (Gradient,
    Rotate) and a frame (Outline thickness, Outline color), with four more designs. Five optional theme
    properties (`--logo-radius`, `--logo-gradient`, `--logo-gradient-angle`, `--logo-border`,
    `--logo-border-width`); left out, a 0.9.19 theme reads and draws as before. One look text, a strict
    reader in Qt and one in C for the Windows helper, and a drawing in each: `theme-logo` holds both pairs
    together (324 looks read alike; 13 looks at 6 sizes drawn alike, mean 1.95 and most 37 of 255; turned
    the wrong way on purpose, the test fails). The editor's four sizes are drawn by the real drawing. No
    new text to translate: every word is in VideoLAN's catalogue in our 72 languages ("Radius" was empty
    in 17 of them and is filled in; "Angle" has 63, so the slider says Rotate).
    Where it stands in each app:
  The sixth list (2026-12-29, items 171 to 173). Setup: two places asked only for `vlcrc` when they asked
  whether the user has settings (now `vlcrc`, the interface's file or the library, as everywhere else),
  the Languages page is not shown to a user whose settings stay as they are, and the function and the 116 texts of the Layout page, which the Languages page replaced, are gone. Compiled
  with Inno Setup; the command that writes the answers was run with no profile and with each of the three
  files. Left: the number of a profile set aside after the 99th, and the reader of the servers' DNS names,
  which takes a length of 0x40 to 0xBF on purpose (bounded, tested, the same in Rust).

    | | The editor and the logos in the app | The system's own places | Checked |
    |---|---|---|---|
    | Windows x64 | yes | shortcuts, taskbar pin, file types (the update helper) | a build: the editor's screens; the helper's icon files beside the app's drawing, 16 to 256 px |
    | Windows ARM64 | yes, the same code | the same helper | CI: the build and the helper's test |
    | Linux `.deb`, `.rpm` | yes | the user's icon folder (new) | Docker: nine cases, then eleven after the review, GTK asked for the icon at every size, the pictures looked at |
    | Linux AppImage, tarball | yes | not changed: no entry of their own in the list of applications | the cases without an entry and without `package-kind` write nothing |
    | Linux Flatpak | yes | not changed: the package's permissions do not reach the user's icon folder | the case inside Flatpak writes nothing |
    | macOS | yes, and the Dock while it runs (Qt gives the Dock the window's icon) | Finder, Launchpad and the closed Dock keep the designer's icon | CI build only, never looked at on a Mac |
    | Android phone, tablet, TV | no theme editor | the launcher shapes the package's icon | nothing to change |
    | Samsung TV | no theme editor | the TV shows its own tile | nothing to change |

    The Linux files: `~/.local/share/icons/hicolor/scalable/apps/<id>.svg` and PNGs of nine sizes, written
    only by the package's own copy (the `package-kind` file beside its folders) and beside an installed
    `<id>.desktop`, each file whole or not at all, taken away with their empty folders when the look is
    the designer's again. The SVG ends with a line that says VLC Redesign wrote it and for which look: a
    file of that name without the line is the user's own, and nothing is touched.
    The review (12-29) and what it changed: the number beside a slider had no plain-text format, which
    the lint of the unit tests refuses (would have failed CI); the SVG is now written first for no look
    and again for the look once every size is there, and removed last, so a run that stops half-way
    leaves a set the next start finishes (before: pictures without their SVG read as the user's own for
    good, and look A's pictures passed for look B's); a copy run from a folder beside another copy's
    desktop entry (the Flatpak's, exported to the host) wrote the icon that entry then showed; a data
    folder with `%2` in its name sent the PNGs elsewhere (`arg()` called one after the other); a design
    that leaves a part out now finds a property written in capitals too; the previews keep the last
    picture while the next is drawn. Proof: eleven file cases in Docker (stopped writes and removals
    included), the unit test now reads the designer's real drawing through `tileSvg` as XML to its end.
    Listed from the review, not done: a folder of one size that can never be written means the set is
    written again at every start; the Size slider moves without effect once the frame's limit is
    reached (said in the wiki); the unit test's count of looks cannot fail, and its drawing comparison
    uses an empty logo; no test of the `icon-` file name in the Windows helper's test; the Linux cases
    are a scratch script and not part of `linux-pkg-test.sh`; a package removed while a look is set
    leaves its files (said in the wiki).
    Listed, not done: the Mac's icon at rest (a custom icon on the bundle adds a file to a signed app, so it
    is tried in CI first: a broken seal can stop the app from opening); a running GNOME Shell's refresh was
    not watched live (the folder's time stamp is set, as the icon theme rules ask); the helper's test
    writes a made-up file type to the registry, so it runs in CI and not on this PC; "Logo" has 64 of the
    72 languages (older); a Flatpak would need a permission for the icon folder; in the Mac's Dock a tile
    fills the whole square, where other apps leave a margin around theirs (not looked at on a Mac).
    Traps: Qt 6.4's `QByteArray::lastIndexOf` reads outside a text shorter than what it looks for (search
    forwards); `QImage::pixel()` on a premultiplied image is the raw value; a pattern's `$` takes a line
    end before the end (`\z`); the plugin builds with QT_USE_QSTRINGBUILDER, the unit test does not.
  - The third round on Android (12-29, in Android #43). The form of a link offered the M3U/Xtream switch
    while editing too, and a source saved as the other kind kept the server, the user and the password of the
    kind before, its lists, and a guide link asked with the old login. A save that changes the kind now
    forgets everything of the kind before. Run on a phone (Android 16), a tablet layout (Android 11),
    Android TV with the remote's keys only, and Android 5.1: after Sign out and after the change of kind the
    kept sign-in is gone, the folder is empty at once, only the new address is asked, with no login, and
    nothing stops. On the TV the focus reaches Sign out, Edit, the switch and Save, and each acts. The
    desktop and Samsung offer the switch only while adding. Listed, not fixed (older, small): an update of
    an Xtream source that is already running writes its old lists back until the queued clean-up, with no
    secret in them; the answer of a Sign in or Test can arrive after a save with another sign-in.
  - The fourth list, the rest of the reading round (12-29). The equalizer or a visualization turned on or
    off closed the audio device and opened it again (the test for "the output too" was true for a request
    for the filters alone): the filters are made again and the device stays open. Run on Windows with the
    sound written to a file: before, two restarts of the output and a file cut at each; after, none.
    Cancelling every scan (the queue cleared, the media library stopped, the player closed) ran the
    callbacks from inside a walk of the list with its lock released, so a scan that ended meanwhile was
    freed under the walk: the cancelled ones go to a list of the function's own and their callbacks run
    after the unlock. macOS: "Zoom 1:2" and "Reset subtitle text scale" both had Command+0; the zoom has no
    default key there now, as "Zoom 1:4" (what happened already, without the refusal at each start). Linux:
    "Next frame" listed "Browser Next", which is no key name. A `plugins.dat` with an option of no name is
    taken as damaged and built again (it stopped the start). The image helpers: an image that could not be
    encoded was reported as written, with an empty file (the scene filter renamed it over the last good
    one); a converter leaked its input's palette; an export with one side given scaled by the padded size.
    A crop with a forced aspect ratio (Video ▸ Aspect ratio and Video ▸ Crop, their two keys, the sides in
    Video effects, or both options at start): the pixel shape was made from the cropped size, the new shape
    made the crop by ratio again from the picture that was cropped already, and 1920x1080 with 4:3 and 16:9
    went 810, 607, 455 ... down to one row (seen in the log of a Windows run; a crop window or borders could
    end with a height of 0 and a division by it). Every crop is made from the rectangle the decoder gave,
    which is kept; a forced aspect is the shape of the whole picture (what the window's size already
    assumed) and a crop by ratio is measured in it; with "fill" the crop is measured in the decoder's pixels.
    The same pair in either order gives the same picture now, a new scenario of the vout test sets them
    (it fails on the code before: "1x600, not 600x600"), and a picture counts as a change of the crop only
    when the decoder's rectangle changed (with a crop set, every picture did, and the display cropped again
    each time). The window's size for a crop by borders was "right - left". The art fetcher takes no new
    task while it closes (a search that was running queued its next step in an executor deleted next: an
    assert on Linux), and the external scanner's pool fails what is queued when its last worker cannot
    start the process again, as it did for the first start. The HTTP server copies a stream's data under
    the stream's lock, answers a `HEAD` for a file with the file's size, and logs before it unlocks; Linux
    reads the last word of the `flags` line of the CPU. The queue: a move of several items given out of
    order moved the group's head back before it updated the indices still to regroup, so an item right
    before the head kept its old index and the group was taken one item too far (past the end of the list;
    the interfaces send sorted indices, so it needed the queue to change between the drag and the move);
    and a sort by track, disc, date or rating compared the value where it meant "has a value", so a 0
    against none was "less" whichever came first. Each has a case in the playlist test that fails on the
    code before. Linux: a wait whose deadline is before 0 returns as timed out (the kernel refuses such a
    time, and the wait took that for a case that cannot happen).
    A video filter that changes the pixel format, added during play (Video effects, or the `video-filter`
    variable), gave the display a new format, and with it the whole picture and the decoder's pixel shape:
    the crop and the aspect the user chose were gone until the next change. They go over the new format
    now. Run on Windows with VLC's own snapshots and the display's log: a 4:3 crop of 1920x1080 was
    1440x1080 before the invert filter and 1920x1080 after it, now 1440x1080 both times; with a forced
    4:3 the build before placed the picture as 1440x810 after the filter, the new one leaves it at
    1440x1080. (A first start right after a copy is slow here, and the filter then arrives before the
    video: such a run proves nothing and is repeated.)
    Those snapshots read the source, not what is drawn, so the same case was captured from the screen (the
    video window's own pixels; a clip with a white square in the middle and a bar outside a 4:3 crop;
    Direct3D 11 with hardware decoding, the default). The build before: after the filter the crop is gone
    and the right quarter of the picture is green. With the core's fix alone: the whole picture squeezed
    into the cropped place (the square 134x178) and the same green quarter. Two faults of the display,
    both older: the rectangle it takes from the texture was uploaded only together with the quad's
    position, when the place moved, so a crop that leaves the place as it was (the same crop over a new
    format, or any crop change under "fill") was not drawn; and its staging planes took their visible size
    from a source that holds the user's crop, while the copy starts at column 0, so the last columns were
    never copied. A crop has its own operation in the display now, which uploads, and the staging planes
    are the texture's size. After: the square is 178x178 before and after the filter, the bar outside the
    crop stays hidden, nothing is green. With software pictures (`--dec-dev=none`; `--avcodec-hw=none`
    turns nothing off in VLC 4) the filter changes no format and both builds keep the crop. From the
    review of this round: the format change runs under the display's lock (it had the filter lock only), a
    forced aspect that reduces to a pixel shape of 0 is taken as square (an assert on Linux, a division by
    0 in the placement elsewhere), the window size's guard against 0 sits after the pixel shape's scaling,
    a failed image write to a URL removes its empty file, the native macOS interface's key reader takes a
    hotkey with no default, and the preparser's test cancels three requests at once and again from the
    first callback (a use after free in 4 runs of 4 on the code before, under ASan). The player tests were
    run on the STOPPED change: 16 pass before and after, and the same 4 stop before and after for modules
    the test build does not have.
    A display that cannot open gives back its hold on
    the video context. The copy of the window's settings (ours, from the window size fix) is made and
    written under the window's lock. The decoder releases the rest of a block on the two early exits of
    the packetizer loop. A network item announced under a parent that is not in the tree is refused (it
    was added to a NULL node), and a subtree whose item is gone is freed. A cover that came back empty,
    or shorter than the size the server gave, is not saved. The player announces STOPPED once when the
    media was changed before the first event of the one before. The SSE2 start code search tests the last
    place of a block when it falls on a 16-byte boundary (a case in the helpers' test fails on the code
    before). The text chunks of an AIFF go through `EnsureUTF8` (the Linux packages have asserts, and an
    old Mac Roman name stopped them). A `0` given where a tick is read from the argument list is a tick.
    The OpenGL display (the default on Linux) did not crop at all, VideoLAN's and older than this round:
    it placed the picture by the cropped size and drew the whole texture into it, so Video ▸ Crop squeezed
    the picture. Its importer took the rectangle to show from each picture, which carries what the decoder
    gave, and the user's crop is in the display's source only. The four displays that draw through the
    OpenGL helper (Linux and Android, Windows with `--vout=glwin32`, the two of macOS) give it their
    source with each picture now. Seen on the screen in the 0.9.9 Linux package and on Windows with
    `--vout=glwin32` and software pictures: a 4:3 crop of 1920x1080 in a 640x480 window drew the test
    clip's square 134x178 with the bar outside the crop in view; now 178x178 and the bar hidden, the same
    with the crop set during play, with a crop window (the square 267x267), and with a forced 4:3 beside a
    16:9 crop (134x178, as Direct3D 11 draws it). The Linux package that CI built from the fix draws
    the same (the AppImage with `--vout gl` under Xvfb, software pictures): 178x178 with the 4:3 crop and
    the bar hidden, 266x266 with the crop window (0.9.9: 134x178, and the crop window not applied),
    178x178 with `--projection-mode=1`. From its first review: a picture above the largest
    texture is made smaller for the display while the source is not, so the source's rectangle is scaled
    to the picture (without that, such a picture was drawn in a part of its place with no crop set at
    all); a 360 video keeps its own rectangle, since a crop would go into the sphere or cube mapping; and
    the importer's "matrix changed" flag, cleared at each update, is kept until the filters have drawn
    (two updates before one draw lost the change: a display that draws from another thread, as the macOS
    layer does). From the second review: the 360 test read the view the user asked for, while the renderer
    draws by the picture's own projection and the core places by the source's, so a flat video with
    `--projection-mode=1` was squeezed again (seen on the screen, the square 134x178) and a 360 video seen
    flat was cut while its place stayed the whole window; the test is the core's own now, on the source's
    projection, and a crop of a few pixels of a picture made smaller keeps a size of 1. The display's own
    test did not compile after the first commit (a fifth caller) and has cases now: a crop to each half
    and to the middle half, the same from top to bottom, a source larger than the picture by two factors,
    two updates before a draw, a flat video with a 360 view asked for, a 360 video whose frame a crop must
    not change, and the same seen flat; each fails on the variant it guards against (the picture's own
    rectangle, no scaling, a wrong ratio, an offset not scaled, the flag cleared at each update, the old
    360 test). They run in the test container with Mesa's software renderer under Xvfb and ASan, where
    VLC's EGL display module had to be opened without `EGL_KHR_display_reference` in the container's copy
    (its Mesa does not list it) and the `gl` plugin built for the options the helper reads: 20 runs of 20
    with the test's time limit raised to 60 s (a run takes 7 to 9 s there, the limit is 10); with the 10 s
    limit, 5 of 38 earlier runs hit it on a busy machine, and now and then the offscreen context does not
    open at all, in VideoLAN's own cases as well. The `gl-upscaler=1` variant ran without its scaler there
    (no libplacebo in the container). The CI does not build this test: listed. Known and left: the
    libplacebo display (`--vout=libplacebo`, nobody's default) and the DRM display read the picture's
    rectangle the same way and were not captured, so they are not changed; the macOS sample buffer display
    reads no crop from the source and was not captured; hardware pictures on Linux (VA-API) go through the
    same importer and were not captured; a picture made smaller can differ by one row from its own
    rectangle (10000x7008 with 7000 visible at a limit of 8192: 5733 against 5734); the VDPAU and DXVA2
    interops keep only the visible part of a picture, which is wrong for a decoder offset that is not 0,
    before and after alike.
    Listed from the reviews, not fixed: the window's size for a crop by ratio ignores a forced pixel
    shape, and a crop window is taken as given (a giant one asks for a giant window); no test covers the
    format change itself, nor the STOPPED race (a rule "no two equal states in a row" in the player tests'
    end would); a display resized between the copy of its settings and its start; the external scanner's
    pool runs its callbacks under its lock when the last worker cannot be started again (as its own cancel
    does), fails what is queued with "not found" where the cause may pass, and a cancel from another
    thread can return while callbacks are pending; a cover is checked against the announced size only, so
    a server that announces too large a size loses its cover each time; a refused `plugins.dat` leaks the
    plugins read before the refusal; the preparser does not free a subtree delivered to a request that was
    interrupted; a network item refused for its missing parent logs an error when the module removes it;
    and a stop that arrives in the STOPPED race now announces nothing, where a build without asserts
    announced a second STOPPED.
    Known and left, ours in effect: with a Chromecast and a DLNA renderer chosen one after the other in
    one play, the demux filter of the first stays in the chain, disabled, until the input ends (no fault;
    the walk that would remove it is the risky part).
    Where each one is: all of them are in the shared core, so Windows (x64, ARM64), Linux and macOS; Android
    and Samsung do not use this code (Android's player library is VideoLAN's own build). Read and left as
    they are: what only a failed allocation or a plugin written by hand can reach, what no code in the
    tree calls, and what needs a decision of VideoLAN's (the window's size for a crop by ratio on a picture
    with pixels that are not square, how a running scan is told to stop, the jitter kept over a frame
    step).
  What stays as it is on the desktop: once the keystore has an address whole, the file has its host alone,
  so an entry lost later takes the port and the path along (the test pins that end); Sign Out keeps the user
  name in the form, which the two other apps forget.
  Looked at in the running program on Windows: an account whose address ends in `?x=1` shows Sign Out in its
  form, the press leaves `http://192.0.2.8:8089/` in the field and in the file, and the button is gone when
  the form is opened again.
  The DirectShow capture of that reading (item 147) got five fixes by reading, none run (it needs a capture
  device): a connected pin listed its media types from the second one and read one past the last, Skip()
  ended that list after one entry, QueryId() gave a constant where the caller frees the text, the TV tuner
  was released twice, and the crossbar checked its argument the other way round.
  The rest of the Windows modules of item 156 were read whole. Built and run: a 12-bit 4:4:4 clip of color
  bars, decoded in software (`--dec-dev=none`; the graphics card decodes it otherwise and that row of the
  format table is not used), shows white as 254, 254, 254 where it was 253, 254, 253, with no error line.
  By reading, compiled by the Windows build: the DMO loader's NULL object and the buffers it left behind, the
  Direct3D 9 adjust filter's callbacks and its built-in shader, the offscreen OpenGL handle, two small
  leaks. Two faults of the core's shortcuts and the loudness meter's true peak (items 40 and 54) are one line
  each and were read, not run.
  The reviews of those fixes took one back: the two AMD filters (frame rate and enhancer) keep their context
  at close, as they did. A picture the frame-rate filter made holds a surface whose release is code of AMD's
  library, a picture of the enhancer holds a texture that library made, and such a picture can outlive the
  filter: with the library unloaded its release could crash, and there is no AMD-driven screen here to try it
  on. The leak stays, as a note for VideoLAN (the context needs a count of its own). The same review: a shortcut's value of tabs
  alone gives no list (the macOS global keys left on a count of 0 and never freed it), the Direct3D 9 adjust
  filter adds its callbacks after the last step that can fail, and the 12-bit row is also taken for 4:2:0
  and 4:2:2 decoded in software. Those two were played before and after (`--dec-dev=none`): the log names
  I444_12 where it named I444_16 with "unsupported YUV bitdepth 16", and the seven color bars are the same
  within one step.
  Left to VideoLAN: "Next" pressed in shuffle while the player is stopped passes over one song per press (the
  player's notice and the playlist both step the shuffle; a fix changes who does, in three places), the
  cases that need memory to run out or a caller that does not exist, a decoder that reports a visible size
  larger than its picture, and a test of theirs that fails on a loaded machine. These fixes are desktop only
  for the same reason as the first list: the Android app carries VideoLAN's built core, which a fix here does
  not reach, and the Samsung app has its own shuffle, settings and filters.
  Seven pull requests from one contributor the same day (#423 to #429). Each was saved as text and read line by
  line, with a second reading for safety, before anything of it was built; none was merged as it came. Four
  read clean (#423, #424, #427, #428) and three had a line that would have done harm: #425 made the plain-text
  check pass over a `text:` whose expression starts on the next line, #426 dropped the rule that keeps a login
  out of an item's name when its password holds a `?` (the name is the window's title) and hid named secrets in
  the names of plain files too ("The Secret: ..." lost its end), and #429 pointed the release check at folder
  names that exist nowhere, so two checks would have been passed over without a word. All seven were written
  again here with tests of our own, those three without the harmful line. What was measured: the keystore test
  and the name test fail on the code before and pass after (29 names: the code before gives 16 of them
  differently, 15 wrong, two of those showing the start of a login, and one right, `monkey=1.mkv` in a web
  address, which is `monkey=*` now: a limit the test pins); the Live TV service passes 3,007 checks, nine of them failing before; the wider plain-text
  check reports 58 texts on the code before and none after; `render.py --check` on CRLF copies read "Out of date" before and "Up to date"
  after.
  Seen on the Linux packages of before and after (2026-12-28, both in one container image, the same steps):
  #425, a folder named `<b>Bold<u>folder` is bold and underlined in the player's top bar before and as typed
  after; #424, a double click on a card of Home's "New Music" row writes "unable to load view player" to the log
  before, the first Back then shows Home again and the second leaves it, and after there is no such line and
  the first Back leaves Home. The first looks at #424 showed no difference and proved nothing: they were
  taken on "Continue Watching", which is another component (`VideoGridDisplay`, not `MediaView`) and never had
  the fault, and the log was searched for an error that row cannot give. The lesson kept: a look starts with
  the fault seen on the code before. The play button's call to the missing function runs only for a video in
  a row of mixed media (Favorites); the video opens the player by itself, so that error changed nothing on
  screen. The touch double tap was not tried (no touch screen in the container).
  The same faults on the other apps, by reading their code: a playlist that starts with a byte-order mark is
  read right on Android and on the Samsung TV already. Sign Out of a Live TV account left a login typed
  inside the address on both, as the desktop did: fixed in each app's branch for its next version, with a test
  (Android: 19 account tests pass; Samsung: its 32 test files). The Samsung app makes a name from an address
  itself: a secret named in the last part stayed in it, and a login whose password holds a `?` showed its
  start; fixed in the same branch. The Samsung app writes no outside text as HTML (its own icons and bars only). 📋 The Android app has one line of
  VideoLAN's, the summary of a subtitle search, that reads the media's name as HTML (formatting only, nothing is
  fetched). On Android an item's name and the saved logins belong to VideoLAN's built core.

  Eleven more from the same contributor that evening (#430 to #440), handled the same way: saved as text, each
  read line by line and by a second reader for safety (all eleven clean), none merged as it came, all written
  again here. Each has a test that fails on the code before: the durations of the lists (5 checks: "0 sec" and
  "00:00" from 59:59.5 to the hour, and a subtraction that added), a color's text (27 texts, 8 wrong before),
  the theme editor (4), a redirect with a page over the limit (4 of the client's 233), a logo kept past its
  month (5 of the Live TV service's about 3,030), a guide cell whose start moved, a name that does not decode
  (the test also looks through every QML file for a bare `decodeURIComponent()` and names `TopBar.qml` before).
  The subtitle services' test has 574 checks; the old ad remover and zip test were not reachable from it, so
  those have no number before. #435 is not in. Its page (`TracksPageSubtitle.qml`, the Subtitle Speed box) is
  VideoLAN's, and nothing in this interface opens it: the tracks button opens the redesign's own panel, and
  the old menu's pages are only compiled in. The change was written, reviewed twice and pushed before
  anyone tried to open the box; the first try showed that there is none. It was taken out again and the
  file is VideoLAN's as before, with nothing to merge around later. The same rule as for #424: a fix starts
  with its fault seen in the running program on the code before. Not tried in the running program when
  this was written: the guide cell and the theme editor; both tests run the real code (the guide's own
  functions read out of its QML file, the editor's `withProperty()`).
  The second reading changed three of the versions written here: an ad is taken out only as a subtitle of its
  own (a file whose line ends do not tell its subtitles apart was one block, and one ad emptied it), Addic7ed is
  asked once for a language and gives what it has a minute after its search started (its answer comes after
  the last language, and a search waits 90 s), and a block is added to a theme only when the later one sets
  that same property. The reviews of these versions (four reviewers, each "approve with nits") changed more:
  the minute counts from the start of the search and a request ends with it (it counted from the first
  language, and a request could run 45 s past it); the subtitles are joined by empty lines also when no ad was
  found, as before the round (a line of spaces between two subtitles is no end of the first for VLC's reader);
  one subtitle is told by its line of times, since an ad's words may hold an arrow; Reset of the Subtitle
  Speed sets the speed, not the box (out again with #435); the redirect's address is read from the header only for the page over the
  limit; and the color fault of #440 was in a second place, WebVTT's own reader of `rgb()` in a style
  (`modules/codec/webvtt/css_style.c`, VideoLAN's), fixed the same way with a test of 14 colors (8 wrong
  before). Both new parts of the unit tests were also run with Ubuntu 24.04's own Qt (6.4), as the CI job has
  it. The color test now says what a refused text gives the seven callers that do not ask: the parts read so
  far, opaque (not black).
  The same faults on the other apps, by reading their code: the two-language limit, the three-block floor of
  the ad remover and the zip test by its first bytes were in the Android app and in the Samsung TV app too, and
  are fixed in each app's branch with tests (Samsung: its 32 test files pass). An Android archive with other
  bytes before its first file is refused with an error, not unpacked: its reader takes files in order. The
  others are the desktop's own (its HTTP client with curl, its QML, its theme editor, the Live TV service's
  logo cache). 📋 The color of #440 is in VideoLAN's core: the Android app's built core (3.7.8) reads
  `rgb(256,0,0)` as before.

  Counted on 2026-12-28: the desktop's 550 features and options (259 features, 291 options of Settings)
  were looked for in the code of each app, one row each with the line that shows it (the tables are kept
  with the tests, not here). Android phone and tablet: of the features 85 are there, 96 in part, 49
  missing and 26 belong to a desktop system (the tray, Setup, the taskbar); of the options 96 are the
  same, 61 are there with other choices or another default, 106 are missing and 28 are not for the
  device. Android TV: 79, 91, 55 and 31, then 91, 51, 118 and 31 (casting is hidden there on purpose).
  Samsung TV: 97 there, 29 with other choices, 95 in part, 97 missing, 221 that the TV's own player or a
  TV cannot have (no audio or video filters, no second window, no pointer) and 11 not settled. The other
  way round, Android has 88 options the desktop lacks. Another default is not a gap: an app keeps the
  habit of its platform (Continue where you left off is Always on Android and Ask on the desktop, the
  long skip 20 s and 300 s). A row is read again by hand before anything is built on it. Order of work:
  faults first (on the Samsung TV a switch for subtitle marks on the seek bar that nothing reads, a
  Chapters tab that nothing fills, Live TV options that are read but have no row), then casting to DLNA
  TVs on Android, the start page, themes, and the options Settings lacks, page by page.

- 🟡 **Safety pass before 0.9.5** (2026-12-07): the new code of this version read again for what a
  shared theme, a playlist's server or a damaged download could do. Changed: the questions VLC asks and
  the update's notice take a theme's colours and none of its rules (`themeProtected`,
  `MainCtx::paletteProtected`); each kind of number a rule sets has its own limits; a theme's PNG is
  walked chunk by chunk (pixels only, 8 bits, nothing compressed beside them) and a picture picked in
  the editor keeps its pixels alone; the theme guard counts from each time rules are given to elements
  that came, so a page that breaks later is counted, and its number is written off the interface's
  thread. Delete file: no button for an archive's entry, the Recycle Bin's own settings read first, the
  queue untouched until the file is held or gone, the disk never read on the interface's thread. Live TV
  downloads follow a redirection to the web only (`redesign-web-redirects-only`, a variable the core's
  `access.c` reads: kept on merges), write no address in the log, and keep their folders to the user.
  Updater: the delta's numbers compared without sums, a small update over 256 MB not taken, `APPIMAGE`
  trusted only from inside its image, the installer started by the path of the handle that holds it, the
  CI's test switches in the macOS build only. Theme editor: the code's lines newly in view are drawn when
  its panel grows (Qt's text field cuts its text to the view when it draws, and draws again on a scroll
  or a change, not when the view grows). Each change has its own review; builds and tests follow.
  Second round (the reviews of these fixes): no rule reaches the dialogs' layer, the window or the
  places the questions are put (`MainCtx::paletteRuleScope`), the questions are placed in that layer
  and checked on the build against backdrop, order, turn and opacity rules; the guard's mark is one
  file per running VLC, held open (`util/theme_guard_mark.cpp`), so a second window is never taken for
  a crash and a killed one is counted at the next start (checked); a guide named by a local playlist
  must be a full path of this computer (`iptv::guideAddress`, a table in the parser tests; checked on
  the build: a `server/share` guide is never opened); the installer path is checked to lead to the
  held file when Windows gives no final path; a theme's picture is decoded once; Translations: 59 new
  texts in the 72 languages (Weblate 159,651 strings of 160,000, 39 same-everywhere texts left out).
  Third round: the title bar's drag strip over dialogs takes no rule (a stretched one took every click:
  reproduced and fixed on the build); tooltips inside what takes no rules are their own, with their
  colours; server sources (Jellyfin to HDHomeRun) have their guide again (lost in 0.9.0; checked with a
  made-up Channels DVR server); a guide turned off before stays off under its new address (a service
  test); device names ending in ":" refused. A Settings sweep (94 switches on the build) found one bug:
  a subtitle service that needs a key was saved on without it; fixed and checked on the build. Android
  5.1 emulator: the dropdown thumb works. Memory soak 30 min: flat at the end.
- 🟡 **VideoLAN's master merged up to `3526ec09fc`** (2026-12-07, 2 commits, checked first: a D3D11
  texture leak; their Android channel-order fix was already here, ours kept).
- 🟡 **VideoLAN's master merged up to `277d9be723`** (2026-12-07, 133 commits from `18011914ad`; read
  commit by commit for anything harmful before it was taken: nothing found). 14 conflicts. Their Qt build
  changes are carried into the fork's split lists by hand (`buildsystem/qml.am`, `rules.am`,
  `qml/meson.build`): `ShaderEffectExt` (C++ with Qt Quick's private headers, QML without),
  `DefaultShaderEffect.qml`, `TexturedPoint2D.vert`, and their rule that makes the types of a QML module
  again only when they change, taken in place of ours (the same aim; ours used GNU make's filter). Their
  flag for Qt Quick's private headers has a new name, `QT_QUICK_PRIVATE` (`QT_DECLARATIVE_PRIVATE`
  before): the theme editor's watcher and two places their rename left (the X11 compositor's
  accessibility, `accessible_compat_attached.cpp`) use it, or they would have gone quiet. Kept as the
  redesign has them: the look of the tool buttons (their new `flat` look, no background until hovered, is
  their design's; the property is there and nothing of ours reads it), See All as a chevron, the tracks
  panel and its button (ours opens, closes and places the panel itself), the play button without a hover
  shadow, the mixer's matrix to mono and stereo. Taken: a second click closes a toolbar popup,
  PropertyChanges in Qt 6's form (but for a chapter's two states in `SliderBar.qml`: they name the seek
  bar, the root of another component, and Qt 6.8 answered "Cannot assign to non-existent property" each
  time the pointer went over a chapter, so those name it as a target again), an arrow key with nowhere to
  go is left to the hotkeys. The review of
  the merge found two halves of their `flat` change that had merged in without a conflict, both taken out
  again: the palettes' new colours for a hovered and a pressed tool button (`systempalette.cpp`, the
  System and the GTK palettes: a box under the pointer of every plain button of the bars, and with the
  System colours a 5 % box at rest), kept out by a new check in `design/tools/check_qml.py`; and the
  player view's hotkey flag bound to "no menu of the control bar is open": it is set for as long as the
  player is shown, as before. (The redesign's own panels, Effects, Settings, HDR and the tracks, turn the
  shortcuts off themselves while they are open, so the line only reaches the speed and teletext popups;
  with the Effects or the tracks panel open Space does nothing on the build of before, on the merge as
  first made and on this one.) Checked on the builds of
  `9d799d663f`: Windows (x64, ARM64), Linux (x64, ARM64), macOS (x64, arm64) and the tests green, the
  launch tests without a QML warning; on Windows the player is the same picture, pixel for pixel, as the
  build of before the merge, at rest, with the pointer on Next and with it on a chapter of the seek bar
  (the merge as first made drew a box there and logged the warning); 8 starts each in turns, the window
  after 0.6-1.4 s (before: 0.7-2.2 s on the same busy PC); a 6 minute soak of clip changes and seeks
  +4.5 MB and no more handles (before: +4.9 MB, +3 handles); playing 5 %, paused and stopped under 1 % of
  one core.
- 🟡 **The window moved by a drag on the video** (discussion #285, its author's second request, 12-03; written
  2026-12-07): `redesign/video-drag-window`, off by default (Settings > Interface > Window). VideoSurface keeps
  a plain left press (as the hold for 2x does) until it is known what it is: a release is the click the video
  output always got, a move past the drag distance asks for the window to be moved (`windowDragRequested`,
  `startSystemMove()` on the main window, PlayerView and MinimalView) and the video output sees none of it.
  Never in fullscreen. A press with a modifier key still goes straight to the video output (a 360° video
  turned with the mouse; the option's description says so). After its review (12-07): the press is given up
  the moment the drag starts (the item's mouse grab too) and nothing waits for a release, which may never
  come after a window move (macOS; the moves after the drag were swallowed until the next press); a hold for
  2x that turns into a drag ends and moves the window too. Shift is the key named for a drag inside the
  video: Ctrl+click is the right button on macOS, Alt+drag moves windows on some Linux desktops. To check on a build: Windows, Linux (X11, Wayland),
  macOS.
- 🟢 **Customize Player and the player's library** (the owner's reports, 0.9.5): a spacer had no width in the bar
  it was added to (only the palette drew it), so it could not be dragged away; while customizing it now shows with
  its glyph (`SpacerWidget.shown`), the design's lone center spacer excepted (`centerDesignSpacer`). Each control
  gets a remove button; Undo and Redo through the session (`ControlbarProfile::layout()`/`setLayout()`); the
  palette marks what the player has. The rail of the library beside the video was a fixed list: it is now the
  sidebar's (`SidebarItems.shown`: order, rows hidden, pins).
- 🟡 **Colors and a theme editor** (0.9.5, in a test build for the owner): Settings > Appearance > Colors offers
  Original, Slate (each grey of the design given a cool hue, its OKLab lightness kept: every contrast stays) and
  Custom, a theme written as CSS custom properties (`--background`, `--surface`, `--text`... and any single color
  of the design as `--design-rrggbb`), the greys between the roles mixed in OKLab. The theme editor docks on the
  end side, Settings hidden behind it, the interface drawn live: a visual side (a sample, palettes to start from,
  each role with a color picker, its hex and its text contrast) and a code side (colors, line numbers, the lines
  it cannot read), import and export. QML, the native dialogs and the menus follow. A tenth accent cell takes any
  color. v2 (the owner's 12-03 list): the editor is a window of its own stuck to VLC's side (follows it, the other
  side when there is no room, dragged away it stays, back near the side it sticks), Pick (ThemeElementPicker
  over the interface: the element under the pointer outlined and named, a click opens its background and text
  colors: its role, or that color alone as --design-rrggbb), 10 built-in themes (themes/*.css: Midnight, Graphite,
  OLED Black, Ocean, Forest, Rose, Sandstone, Paper, Aurora, Neon). v3 (12-03, the owner's "everything
  editable"): element rules in the theme (`PlayButton { scale: 1.2; }`, `Sidebar Text { ... }`,
  `#name { ... }`: any property of any element; `ElementRule`, `withElementProperty`), applied by
  `ThemeStyler.qml` through Bindings that give each property back when the rule goes; Pick shows the element and
  what holds it with their properties, each editable, and any other by its name. VLC's older color system
  (ColorContext, the player bar and 225 other places) is drawn in the theme too (`SystemPalette::getColor`). The
  editor is always on the main window's side with its title bar and card look; maximized or full screen, the
  interface makes room for it inside (`VLCStyle.themeEditorInset`). 17 themes (Indigo, Synthwave, Cyber, Matrix,
  Crimson, Sunset, Arctic added), vivid accents in the picker, `--glass: on`, Ctrl+Alt+Shift+T puts the design's
  look back. Next: sharing (a Themes gallery from the repository), glass for more than the side bar. Engine: `util/redesign_palette.*`, editor: `dialogs/preferences/theme_editor.*`, `ThemeEditor.qml`,
  `ColorPickerPopup.qml`. 25 new texts, not sent to Weblate until the owner chooses it. v4 (12-03): a rule names one element (`A > B`,
  `:nth(n)`, `:index(n)`; ThemeStyler writes the selector of what is picked, "All alike" keeps the rule of its
  kind); the code sits under the visual side and changes with it, with completion (elements on screen, their
  properties and values, VLC's icons) and the elements of the rule under the pointer shown in VLC
  (ThemeHighlight); icons (`source: icon(name)` or a PNG of 512 px at most written in the theme); Copy and Paste
  for sharing. A theme is a shared file: 512 KB, 300 rules, 48 properties a rule, numbers kept in range, no
  text, address or file; a start that did not finish with element rules leaves them off the next time
  (`redesign/theme-guard`, Settings tells). Fixed on the way: ToolTipExt marked any window but the main one
  transparent for input (meant for its own popup window), so the first tooltip in the editor made it ignore the
  mouse. v5 (12-03, no work at rest): the rules were matched against the whole interface every 350 ms (0.8 % of
  one core with nothing happening, and a page opened showed up to 350 ms without its theme). `ThemeItemWatcher`
  (theme_editor.*) keeps the interface as it last saw it and looks when the window draws a frame (20 times a
  second at most, 2 s apart when nothing is drawn, a row's new index is a reason too); it tells ThemeStyler the
  elements that changed, and only those are matched (`passAt`), before that frame is drawn. A 6,100-element
  interface: a look 0.2 to 0.4 ms, a changed part of four elements 0.01 ms, everything 10 to 30 ms (once, when
  the rules change). ThemeHighlight finds its elements when they change and only places them at each look.
  v6 (12-03, after three reviews): the watcher looks only at a frame in which Qt marked an element's children
  as changed (the window's list of marked elements, read before the renderer takes it), so an interface that
  only moves (a film playing, a spinner) is not looked at: 20 looks a second had come back there. `:nth(n)`
  counts the elements that are no row of a list (a fixed element after a list's rows changed number with the
  rows), `:index(n):nth(k)` the ones of a row; a row its list keeps hidden to use again is not a second row of
  that number for Pick. A rule never binds a read-only property (the side bar's `color`, a cover's `padding`:
  Qt warned once an element and took the property's own binding off). A width, a height or a text's side
  that had no value of its own follows again when the rule goes (asked of Qt, not guessed from the numbers: a
  centered text went left, a Hebrew one changed side). A theme's picture asked with one side is drawn at that
  size. The editor writes and completes `AlignHCenter` by its name.
  The code's line numbers stay at the view's edge when the code is moved sideways (they went with it), and only
  the lines in view have one (each line had its item: a pasted text of half a million lines, as many). Each number
  sits on its line at every size (the step was the font's line spacing, 16.92 pixels where the text field uses 17:
  a line off 200 lines down); in a right-to-left interface the numbers keep their side and the scroll bar stays
  off them.
  v7 (12-03, after the fourth review): an element still being made is given nothing until it is whole (a list's
  row beyond its edge is among its parent's children before its own bindings are on it: a rule's width set then
  made Qt drop the row's own width for good); the watcher tells it once it is whole. A value given back never
  takes the element's own binding off (`width: wide ? 300 : undefined` lost its binding when the rule went while
  it gave no value): the watcher's `follow` resets only a value the theme left there. The watcher reads the marks
  again right before the renderer takes them (`beforeSynchronizing`), so a child that a rule's own value made, or
  one made just before a picture of the window, has its rules at once and not at the two-second look. Built
  without Qt's private headers (`QT_QUICK_PRIVATE` not set) the watcher still works: it looks while the
  window draws. The line numbers are read from the text's own layout (`linesInView`): a line with Hebrew or an
  emoji is drawn in another font and can be taller, and every number under it was off. A theme's picture that
  cannot be scaled and is larger than asked is not drawn (it was cropped, or stretched its element).
  State rules (12-03, branch work/states): a step of a selector can end in `:hover`, `:pressed`, `:focus`,
  `:checked`, `:selected` or `:disabled` (`PlayButton:hover { scale: 1.25; }`, `SideNavigationDelegate:hover
  Label { color: #fff; }`). The state is read on the element its step names (`hovered` or `containsMouse`,
  `pressed` or `down`, `activeFocus`, `checked`, `selected`, `enabled`), a rule with a state goes before one
  without, and the value is switched by one object for a property (`stateBinding`: a plain `Binding` inside an
  object that holds the state; properties declared on a `Binding` itself are set late and its `when` has no
  change signal). Nothing is matched again when a state changes: only that property's value is switched. The
  editor completes the state names after a colon. After the review: the value is given on the next turn of the
  event loop (given while Qt set the state, `:pressed { visible: false }` looped and stayed hidden); more than 8
  changes in a row (each within 1.5 s) that the value caused itself (a `:hover` that shrinks the element under the pointer
  flips every frame; a change counts only when no mouse, key, wheel or touch input came since the value was
  given, `ThemeItemWatcher::input()`) and the states are let go until the user changes the state, so fast
  clicks always show their state; a forward-only clock; no `x`/`y` in a state rule, nor offered by the
  completion there. Tests: made.cpp section 4 (the flipper, the hider, 8 fast clicks on a hover+pressed pair).
- 📋 **Move to the Recycle Bin** (discussion #288): a play bar button, off until added in Customize interface; it
  asks, stops the file, moves it to the Recycle Bin (the Trash on macOS and Linux) and plays the next item.
- 🟢 **Delete file on the play bar** (discussion #288, 0.9.5): `TRASH_BUTTON` (id 0x52), off until added in
  Customize interface. It asks with the library's texts, plays the next item (or stops on the last one), takes
  the file out of the queue and moves it to the Recycle Bin, trying again for ten seconds while Windows still has
  it open; a drive without a Recycle Bin deletes it only after a second yes. The library's Recycle Bin check is
  shared (`util/file_trash.*`), the helper is `player/trash_state.*`.
- 🟢 **The border around the video** (discussion #285, the owner's request): `redesign/video-frame-size`, its
  width in pixels (0 to 40; 1 by default (the owner, 12-03), Figma "Player" Frame 312 uses 10), and `redesign/video-frame-autohide`
  (off by default: the border stays when the controls hide, as Figma "Player - hide UI" keeps it, so the picture
  does not change size each time they show; on: it goes with them and the video fills the window). The corners
  follow the width (one more than it, 9 at most, none without a border). Hide UI (Ctrl+\\, MinimalView) had its
  own 12 px: it follows the same two settings. MainCtx videoFrame/videoFrameAutoHide, PlayerView, MinimalView.
  One drawing for both (12-03, the owner: Hide UI's border was not the player's): `VideoBorder.qml` draws the
  bands and the corners for PlayerView and MinimalView (Hide UI had square corners). The corners stay the
  SVG pictures drawn 1:1: drawn as a ring cut to its square they stepped at 125 % and 150 % (Qt cuts a clip to
  whole pixels), and a ring without the cut reaches under the control bar, 70 % opaque with transparency
  effects. In Hide UI the border comes after the VideoSurface (it clears its own rectangle; the player's does
  not). A bar colour other than the pictures' #1B1B1B / #ABABAA (high contrast, a theme) recolours them through
  `image://svgcolor` (VLC.Util's SVGColorImage); the default look keeps the plain pictures. A Canvas corner was
  tried and dropped: up to 171 levels off the pictures at 125/150/175 %. design/tools/check_qml.py now checks
  that qml.am and qml/meson.build list the same QML files and that a file using another module's singleton
  or type (C++ or QML) imports it (the review caught both in this change; neither shows before the app runs).
  Hide UI started with the video kept its first size: Qt does not call updatePaintNode() when an item is only
  shown again, so the video surface now asks for a full resync then. One more frame asked for after it (where
  the size is sent at afterAnimating: X11, the platform compositor, Windows 7) was tried and dropped: on the
  platform compositor it set the video window while the video output was opening, and the picture stayed 10 px
  short in 8 of 17 Hide UI starts (0 of 17 without it).

- 🟡 **A picture of the user's for an artist** (discussion #290, "Ability to change profile picture for
  artists"; written 2026-12-07): `redesign/artist-pictures`, off by default (Settings > Library > Metadata &
  Artwork > Choose pictures for artists). On: the menu of an artist in Music > Artists has Change Picture…
  (the system's file window: PNG, JPEG, BMP) and Remove Picture. The library keeps one picture per artist,
  taken from an album, and no way back to it once another is set (IArtist::setThumbnail), so the chosen ones
  are kept beside it, by the artist's name: `<user data>/artist-pictures/<32 digits of the name's
  SHA-1>-<time>.png`, at most 1024 px (a rebuilt library keeps them; Remove gives the album's back).
  The folder is read once, on the library's thread (a table in memory: an artist costs nothing while no
  picture is chosen);
  the file is written on the library's thread, whole or not at all. After its review (12-07): a list read
  again shows nothing new (it is compared with the one on screen by the ids of its rows), so the picture is
  no longer kept in the artist: the lists read it when they show the artist (`MLArtistModel`, the `cover`
  role) and the views are told that the pictures of their rows changed (`dataChanged`: place and selection
  kept). The option off is the feature off: the pictures are kept, not shown, and the folder is not read
  (one flag read per artist shown). Unknown Artist and Various Artist keep theirs across languages (a fixed
  name, their own being a label). Save and remove run one after the other and belong to the library, not
  to the page; a file that cannot be removed stays the picture; a picture that is no JPEG is refused above
  64 million pixels (read whole, it would take 256 MB and more). The store checked alone on Qt 6.8.3 with
  the build's Qt defines (39 checks). To check on a build: the menu, the grid, the list and the banner.

- 🟢 **Screenshot pass of the desktop, second round** (10 Nov): Artists/Albums/Genres/Recent on the redesign's cards,
  lists in the design's type (max 1200 wide), the TV guide's Update + empty state (D08), TV header at 1024, Settings
  labels that wrap, the scroll fade of dialogs, light folder cards, the cards' growth ramp beside the design width.
  Each seen in an after-shot (`shots-060/desktop/defects.md`).
- 🟢 **Screenshot pass of the desktop, third round** (10 Nov): every grid fills its rows at every width (Artists at
  1920 left 140 px empty; one helper, `VLCStyle.redesign.gridCardWidth`, the TV grids included), the guide's line of
  now ends with the grid, Network's cards and heading from the page's margin (D07, V006), the bare-icon empty state
  (V005), the search field's clear button (V012), menus clear of the window's edge (V011), the header on one line
  at 200 % (D18), Tracks' count and Sort, What's new's English notes left to right in Hebrew (D13), Home's music
  cards without an artist (V001). The player captured with a film at 100 % and 200 %, English and Hebrew: the
  Languages panel fades where it scrolls and stays under the window's bar. VideoLAN merged up to `7712870d59`, then
  to `fb39292a88` (Qt 6.8 required; build 29: the pages, a track's click / menu / double click and a video card's
  double click seen, 0 QML warnings). Home's cards: the design's sizes at the design's width, no growth in a row
  that isn't full (seen at both widths).
  Open, low: menus' translucency (V010, the design's 95 %), "Unknown Artist" untranslated (D12, the library's own
  name), the dash icon of Delete (D21, the design's remove glyph), no New playlist button in the empty state (D09).
- 🟡 **Every option does something, with the remote too**. Android TV
  Settings done: all 12 pages walked with the remote's keys alone, about 170 focus stops each pressed, on the TV
  emulator in Hebrew and checked again in the signed build in English. Fixed: the crash on Controls › Remote
  access, the two panes' focus rules (the page follows the sidebar, in and out land where they should, nothing
  leaks to the other pane or the close button), sub-pages, sheets that started on their title, alerts without a
  focus frame, the number picker, the colour picker (its words, its selection), links on a TV without a browser,
  the sleep timer's number pad in Hebrew. 164 unit tests pass. Checked and left as they are: sliders (Left and
  Right, not OK), the history switch's two forced companions and the bookmark markers that go with their buttons
  (VideoLAN's rules). Next: the library pages, the player and Live TV's windows the same way, then the phone and
  tablet layouts, the desktop and the Samsung TV app.
- 🟢 **Interface size** (desktop; the TV apps have the same from 100 %): Settings › Interface › Window ›
  *Interface size*: Automatic (N %), 75, 90, 100, 110, 125, 150, 175, 200 %, applied at once; the one setting of the scale
  (VLC's kept factor migrates to the nearest choice, the zoom keys step through the choices). Automatic follows the
  screen of the window (`util/screen_fit.cpp`): 100 % whenever the system scales the screen or its density is
  ordinary (a small screen never gets a larger interface), more only for a dense screen
  reported unscaled. Checked on Windows at a simulated 1280 × 720 and 960 × 540 screen
  (QT_SCALE_FACTOR) and 2560 × 1440; Linux and macOS wait for their builds.
- 🟢 **Windows and dialogs inside the screen** (desktop): the first window from the screen, a saved geometry that
  no longer fits corrected, every dialog and separate window fitted into its screen when it shows, the dialogs'
  body scrolling in a low window. 7,688 checks of the geometry in `unit-tests.sh` (negative coordinates included);
  a second monitor itself could not be tried on the build PC.
- 🟡 **Dead space** (desktop, first part): the rows and grids of cards fill the page's width
  (the cards grow by up to a third; more cards on a wider page). Still to do: empty states with an icon and an
  action, Home's short sections side by side, the TV pages' grids, a content column for wide lists.
- 🟢 **The six faults of the first QA pass** (desktop): Recent the newest first with the library's header, the
  language lists, Browse's start folder, Home's "0 items".
- 🟡 **Responsiveness** (desktop): measured with a ping of the interface's thread (the longest wait per step) and
  a stack sampler, old build against new, twice each: pages open with 20-60 ms waits and scroll with under 20 ms,
  Settings takes about 1 s to open the first time (0.9-1.2 s in both builds: the making of its page, not one
  cause). Removed: the settings file rewritten at each change of page, the subtitle services read at every
  opening of Settings, a system call per control made. No gain shows in the numbers (they are within the noise);
  resizing the window costs more since the cards grow with it (a longest wait of 50-57 ms, 6-9 ms before).
  Measured again 2026-12-17 on main (`6e503125e1`), the longest wait of the interface's thread over six openings:
  Settings opens with 0.13-0.18 s (0.30 s once); its pages wait 20-50 ms, but Interface and Video 60-95 ms, Audio
  90-100 ms and Subtitles 110-170 ms. (The "about 1 s" above was the time until the picture stopped changing, with
  the test's own 0.6 s pause between its two clicks in it.) A build with timers: the dialog is made at each
  opening, before its opened handler (3 ms); the services of the Subtitles page take 25-33 ms of its wait. A
  resize of Home and Videos with three cards waits 10-11 ms; with a large library it is still to measure.
- ✅ **0.6.0** published 2026-11-11 (a full release of every app, with every package; VideoLAN merged to `fb39292a88`): the
  work planned as 0.5.9 (the stability round, #72's keys without the controls, the subtitle work below, the
  interface size) with Android TV gone through option by option with the remote; Windows x64 and ARM64, Linux and
  macOS, Android (versionCode 13106000) and the Samsung TV app at 0.6.0 together. Next: 0.6.1, an update release.
- ✅ **0.6.1** published 2026-11-12 (an update release of fixes; VideoLAN merged to `82ca0542a1`): Windows x64 and
  ARM64 (installers, portable copies, small updates from 0.6.0), Linux (AppImage, a folder to run from), macOS,
  Android (versionCode 13106010) and the Samsung TV app's source. Next: 0.6.2, fixes as the issues bring them. The
  small updates of 0.6.0 were made with bsdiff4 1.4 (its control bytes converted, the diff on a large stack).
  - 🟢 VideoLAN merged twice more at the upload, to `3494ac3b92` and then `82ca0542a1` (9 commits, all in VLC's
    own macOS interface, which the redesign does not show: folder streams, radio country counts, the grid's menu,
    the playback state of media items). After the release was built VideoLAN added `6b5f85b1d1` (artwork of the
    macOS interface): merged for the next version.
  - 🟢 Checked at the release: 15 CI checks green on the release's tree (the ARM64 install test passed at once;
    its close-step logs are there); the Windows x64 package's launch test and a run in Windows Sandbox without a
    graphics card; every binary of the ARM64 package; macOS on both processors (21 checks each); the Android APK
    updated over 0.6.0 on a real phone; the Samsung app's round on a real TV. After publishing: the signature of
    the list is good, GitHub's digests of the 21 files equal it, and a fresh copy of 0.6.0 found 0.6.1, took the
    small update and restarted itself as 0.6.1 (495 files, the folder equal to the package).
- ✅ **0.6.2** published 2026-11-12 (an update release: #81 on Windows, Linux and macOS; the Android app at
  0.6.2 with the same fix: VideoLAN's media library built here with it, buildsystem/redesign/MEDIALIBRARY.md;
  the Samsung TV app never had the bug, it stays at 0.6.1). Checked: CI 18 green, a fresh 0.6.1 copy updated
  itself to 0.6.2 (423 files), 0.6.1 -> 0.6.2 on the Android emulator, the signed list's digests.
- ✅ **0.6.3** 2026-11-13, published 2026-11-14 (an update release): macOS opens files from Finder and the Dock
  (#84, #85: Qt's QFileOpenEvent reached nobody, util/file_open_spy.hpp and a unit test; and the files of a
  launch went to vlc-qt-check: started before VLC checked in with LaunchServices, it was taken for the app
  being launched and got its open-documents event. On macOS the check that Qt works is now a window server
  session (CGSessionCopyCurrentDictionary), and util/mac_open_documents.cpp takes the event itself, each step in
  the debug log. Step 6 of CI's macOS smoke test opens an .m3u as Finder does, the app closed and running); the
  start about 0.2 s sooner (the fonts read in the background for every language); screen-reader names; the bug form for every system; macOS (#87, #88, #89, @xITmasterx): the full menu bar from
  VLCMenuBar's menus, Metal before Qt's software renderer and a cached "software" probed again, hidden buttons keep
  their place while customizing; VideoLAN merged to 914c465b0c. Android 0.6.3 (Hindi crash,
  Korean texts, check_string_formats.py). Samsung unchanged (0.6.1). Next: 0.6.4.
  The close that never ended on CI's ARM64 runner (since 0.6.1): its dump showed an assert's message box
  (mlthreadpool.cpp, `assert(task)`): files that include <cassert> before config.h kept their asserts in
  release builds (29 files). The Qt module passes -DNDEBUG in such builds; ThreadRunner changes its task
  lists under its lock and skips a stale entry; VideoLAN's ThreadRunner test runs in unit-tests.sh.
  The Windows files of 0.6.3 are packaged from CI's release build (make-release -SkipBuild): those of 0.5.8 to
  0.6.2, made with -Quick here, were debug builds; make-release now refuses a Qt plugin that keeps asserts.
  Checked after publishing: the 22 files on GitHub have the digests of the signed list; issues #84, #85, #87,
  #88 and #89 answered and closed.
- 🟢 **0.6.4** (2026-11-14, an update release of the desktop; Android stays on 0.6.3, Samsung on 0.6.1): macOS
  with every feature of Windows (owner, 2026-11-14), PR #90 (branch `feature/macos-parity`): `maininterface/mac_integration.mm` (Objective-C++, ARC) gives what Windows has in its
  taskbar and media keys (mainctx_win32.cpp): Now Playing and MPRemoteCommandCenter (play, pause, stop, previous,
  next, skip by the short jump, seek, repeat, shuffle; title, artist, album, artwork, length, time, rate), the Dock
  menu (Play / Pause, Stop, Previous, Next, Mute). The global hotkeys, which the Shortcuts dialog offered on macOS
  with nothing behind them: `modules/control/globalhotkeys/macosx.c` (autorun as win32.c; RegisterEventHotKey of
  Carbon on the main queue, no Accessibility right needed; the key of a character found in the keyboard layout
  of now with UCKeyTranslate; the media keys left to Now Playing). The tray icon (the menu bar's on macOS) gets
  *Show VLC Redesign* while the window is hidden, and a click on the Dock icon shows it (Qt's applicationStateChanged
  of each reopen; the launch's own skipped). The local network of macOS 15 (what the firewall rule is on Windows):
  `NSLocalNetworkUsageDescription` and `NSBonjourServices` (the services of bonjour.m, Chromecast among them) in
  the Info.plist (macos/make-info-plist.py). Also: *Show in folder* with `open -R`; *Process priority* on
  macOS (Idle = the background state of Darwin, Above normal / High = an NSProcessInfo activity: no App Nap,
  latency critical; no Below normal: macOS can't take a lowered nice back); `http-proxy`/`http-proxy-pwd` on macOS
  before the system's proxy (src/darwin/netconf.m, as win32/netconf.c); `playlist-enqueue` on macOS for the files
  of Finder (qt.cpp's FileOpenSpy sink: added while something plays); the bug report's GPUs (Metal) and HDR
  screens, VLC's revision by dlsym on macOS and Linux. *Rescan plugins* stays off on macOS (its cache is in the
  signed app). Left as the systems differ: one-instance (macOS gives the files to the running app itself), the
  volume keys (system-wide on macOS), the casting firewall rule (macOS asks by itself), the sealing of the
  subtitle-service passwords (DPAPI; the Keychain would ask again after every update of an ad-hoc-signed app),
  the acrylic blur (DirectComposition), small updates (macOS downloads the whole disk image). The launch test
  checks the Now Playing line, the Dock menu, two global hotkeys registered, Now Playing while the clip plays and
  the three options.
  Published 2026-11-14 (tag v0.6.4 = 6762f298b2, PR #90 merged as 06093cd885), packaged from the PR's CI build
  (its tree = the tag's): the 23 files on GitHub have the digests of the signed list; the small update from 0.6.3
  is 3.8 MB (4.5 MB on ARM64), those from 0.6.0 to 0.6.2 about 23 MB (debug to release build). No APK in it: the
  Android app's update check reads only the latest release (RdUpdateCheck.kt), so an app on 0.6.2 or older is
  not offered 0.6.3 while 0.6.4 is the latest.
- 🟢 **#124** (Discussions, 11-21, 0.7.5; PR #125 merged 11-22 as 506a1d2215, in 0.7.6): after S (Stop) and at the start no item of the window had the keyboard
  (UI Automation: no element with the focus; Tab gave it back), so Space, Q and the library's keys did nothing; the
  core's Play/Pause only pauses or resumes, so Space never restarted a stopped queue; the queue opened only from the
  player (no button in the mini player). Owner 11-21: fix in 0.7.6, the bar shown by default, hiding it a setting
  that is remembered. Done on fix/124-keys-queue: MainDisplay takes the focus when it loads, MainCtx::sendHotkey
  starts the queue for Play/Pause while nothing plays, *Always show the player bar* on by default, Play Queue in every
  preset's mini player and once in saved profiles (redesign/queue-in-miniplayer). Reproduced on 0.7.5 with posted
  keys and WM_ACTIVATE/WM_SETFOCUS. On #125's first build: the bar and its queue button (saved profile migrated),
  focus after S, Space plays again, Q opens the queue; but after What's new closed no item had the keyboard (a
  Popup gives it to the window's content item): MainDisplay now takes it whenever the active window's focus is on
  none of its items or on a container of it (checked on the second build: What's new closed, focus on the
  library, Q closed the queue; Search still takes typing; the bar's option shown on by default, turned off it
  hides the bar and stays off after a restart). There also: after the menu was used with the mouse, the Menu
  button kept the keyboard and Space opened the menu again; in the library Play/Pause now goes to the player
  while the focused item has it from a click (no visual focus, no text field, not in a popup); checked on the
  third build. Ctrl+1 (Ctrl held in the test window's own key state, never the user's): the key arrives, but
  every Ctrl+1 … Ctrl+0 showed *Your media can't be opened*: MLRecentMediaModel.MEDIA_ID is no enum QML sees
  (undefined, so the URL text came back and played as the address `c:/...`, log: no access module "c"); the
  shortcut now reads the id with getData, as the context menu does (a VideoLAN line). Checked on that build:
  Windows, Ctrl+1 at the start and after S plays the last media; Linux (the AppImage on Xvfb in a throwaway
  container, real X input): Ctrl+1 after S plays it, a card dragged from Videos or Recent lands in the queue
  (also an empty one, nothing playing), then Space plays the queue. The Windows drag (OLE) is not checked yet:
  it needs real input, i.e. Windows Sandbox, which was busy. Checked later the same day in Windows Sandbox (real
  mouse and keys inside it only: qa\sandbox\d124.wsb): a Home card dragged into the empty queue is added, Space
  plays the queue, S stops, Ctrl+1 plays the media played last.
- ✅ **0.9.10** (2026-12-18, an update release of the desktop apps; Android and the Samsung TV app stay at 0.9.8): fixes as the issues bring them; #282 and #326 wait for their reporters; discussion #300 (more view types in the library). VideoLAN's master merged up to `22f7f88e9f` (2026-12-17, 4 commits in two rounds, each read for safety: clean). The second round is three commits of build files (Qt's sources fetched from `official_releases` on the same host again, every download still checked against its SHA-512; VideoLAN's CI image tags and Raspberry Pi packaging, neither used by our builds; our Dockerfiles keep their pinned images). The first, `37bd9ab301`: their Qt code tests `QT_QUICK_PRIVATE` in the four places that still had an older name. Two of them (the X11 compositor's accessibility, `accessible_compat_attached.cpp`) had our own rename, dropped for their lines; `accessible_compat_attached.cpp` no longer tests the Qt version (6.8 is our minimum) and tests `QT_NO_ACCESSIBILITY`. In `compositor_common.cpp` the name tested (`QT5_DECLARATIVE_PRIVATE`) had not been defined since VideoLAN's Qt 6 port of 2024-01, so in no VLC Redesign build: the X11 compositor's offscreen window class (a `QQuickWindowPrivate` subclass that reports shown and hidden without showing its native window) was compiled out and is built now, on every system; only the Linux X11 compositor uses it. Reviewed (sound; `MainCtx.intfMainWindow` is the real window on every compositor, so the full screen, tray and window tests of the interface do not change). One reader of the offscreen window was ours: the idle scene's cat tested the attached `Window.visibility`, Hidden on X11 (always before the merge, and after it until the interface has been hidden and shown once) and never Minimized: the cat stood still there; it tests the main window's now. Looked at on X11 (the AppImage of the merge alone against 0.9.9, Xvfb with openbox, `--qt-compositor=x11`): start, full screen, the shortcut card in full screen, the bars with the mouse, minimize and restore, quit: the same window tree, pictures and warnings. The cat, 20 grabs 0.4 s apart: one picture on X11 in 0.9.9 and with the merge alone, also after minimize and restore; three pictures in 0.9.9 with `--qt-compositor=dummy` (qa `tools-341`: `x11look.sh`, `x11idle.sh`, `idlecount.py`). CI: a failed macOS job fails its run now (`continue-on-error` dated from 0.4.0; main's macOS jobs failed on 2026-12-17 on a runner that could not reach the GNU mirrors, and the run read green); on GitHub's runners `macos-build.sh` asks the three GNU servers up to four times, a minute apart, before the tools' build. The release notes pick the newest small update by number. Then VideoLAN up to `7cc2e5cdad` (54 commits, read for safety in two parts: clean): the EIA-608 caption decoder (cc.c, 42 commits; tx3g and T.140 encoders join every region), Windows audio channel order (wasapi, waveout, one table), and Enter/Escape shortcuts on the resume prompt, which named a close button our panel does not have: adapted (one button; not while a text field has the keyboard). #342 (@peteruithoven): a long name cut short had no tooltip in Folders (`FolderDisplay.qml`, the cards and the list rows), the other grids (`GridItem.qml`: the title, only the subtitle had one), Home's folders, the queue's folder headings and the player's library panel (`CompactLibrary.qml`, cut in the middle); all show the full name under the mouse now, only when it is cut short (no new text to translate). #345 (@fredinGit): next frame (E) on a video opened paused (Start paused) said "no video found": the input paused after its buffering, before the video decoder had a picture ("buffer deadlock prevented" in the log), and a paused decoder decodes nothing, so there was no video output to step. VideoLAN's core does the same. `vlc_input_decoder_ChangePause` now asks a video decoder paused before its first picture for that one picture (the quiet one-picture countdown a seek while paused already uses), so it is shown at once and E steps from it. VideoLAN up to `0e819a81d0` (2 commits, read: clean): a comma in `m4/dolt.m4`; their 100 % volume mark colour, our mark stays transparent (the design has none). Release tools (owed from the 12-17 reviews): `publish-release.py` requires one x64 and one ARM64 small update from the same version (it counted two in all, so two of one architecture passed, and the notes could mix the version of one with the size of the other); `linux-pkg-test.sh` takes the newest package by version (`sort -V | tail -n 1`; `ls | head -n 1` took the first by name).
- 🔨 **0.9.24** (started 2026-12-31): what users report next. From the lists above, by weight: casting from Android
  (the same address opened again after "stopped playing", a TV that says no time with a low-bitrate film, a real
  tablet and other TV brands), an external MP3 beside a video in sync, a table header click against the Sort menu,
  the release script reading the APK's languages itself, and the translation export. Run after this release
  it took 42 of VLC's own texts for ours ("Stereo mix", "WebDAV input", "Win32 window"...): texts of files this
  fork changed in its December fixes that VideoLAN's committed catalog does not have. With them Weblate would
  hold 163,009 strings of the 160,000 its plan allows, so the export was undone: none until it tells them apart.
  Done: a Lua playlist script whose item has a number key in `meta` closed the player ("invalid key to 'next'",
  raised outside any protected call; seen with the 0.9.23 AppImage), and the meta of a `trusted` item never got the
  playlist's priority (`modules/lua/vlc.c`; a test of the function as it stands in the file fails 5 of 13 cases
  before and none after, with Lua 5.2 and 5.4; the test runs on the CI as `extras/juxtopposed/lua-item-meta.c`).
  Left in the Lua module, there before and for local scripts only: the result of a playlist script is still
  walked after its protected call has returned (`stream_filter.c`), so any other Lua error in an item (a table
  whose `__index` raises) ends the program; through `vlc.playlist.add()` such an error leaves the playlist's lock
  taken; and `luaL_check*()` is called outside a protected call for an extension's `capabilities` and menu and
  for a services discovery's `capabilities`. Known limit, measured with the 0.9.23 AppImage on glibc 2.39: where the system's
  message locale is C, POSIX or C.UTF-8 (containers, a new WSL system) glibc gives no translation at all, so a
  language chosen in Settings mirrors the layout and the texts stay English; with a real locale in `LC_MESSAGES`
  alone they follow the choice. The search line of the Renderer menu (Playback > Renderer) was a widget inside the
  menu that drew its own text, in the system's grey for disabled texts: about 1.2 to 1 on the light theme's menu,
  seen with the 0.9.23 AppImage. It is one disabled row on every system (it already was on a Mac, #364), and the
  menu style draws a row marked as a line to read in the color of the labels (seen with the pull request's
  AppImage in the light and the dark theme: the text at 46 on the light menu's 171, where it was 190).
  Direct3D 11's gamut conversion
  (`d3d_shaders.c`) multiplied the matrix it was writing into: `MultMat43()` writes each row before the next reads
  the right operand, so green and blue came from the new red row. For BT.2020 to BT.709 the green row's Cr term was
  -1.01 where -0.83 is right; with the function as it stands in the file against a plain product, before and
  after. On a screen, 0.9.23 on Windows with four patches tagged BT.2020 on a standard display: green is 10 of
  255 off in the three coloured patches (48 where 58 is right, 172 for 162, 198 for 189), red, blue and the grey
  patch are right, and the same patches tagged BT.709 are shown as they are. The build of the pull request, same
  clips, same screen: 59, 163 and 190, within 1 of the right values, and the BT.709 clip is unchanged.
  From the other session's tables (item 184), each claim read again in the code: a playlist's `move()` sent the
  ranges under the range that touches the target to before that range's last row (`highTo = it->second`): with
  the lines as they stand in the model, every selection and target of lists up to 7 rows, 504 of 1,757 moves ended
  in the wrong order, none with `+ 1` (`extras/juxtopposed/playlist-move.cpp`, on the CI). The network pages
  printed `model.mrl` whole: `Helpers.urlWithoutPassword()` for the four places that show it; the role itself
  keeps the password, a drag needs it. The theme editor's picker took `RedesignWindowBorder` (z 100, as large as
  the window, `color` set) wherever the pointer was in a window that is not maximized on Linux: `frameOnly`, taken
  on its line only (`theme-picker-test.mjs`; seen on Linux: over Videos in the side bar the picker marks "Side
  navigation delegate", where 0.9.23 marks the whole window as "Redesign window border").
  `SettingsSubtitleLanguages.c()` took one argument and was given two since #266, so the light value was
  dropped (seen: the heading can be read in the light theme now). Read, true, left: `ListCache::queryCount()` during
  `partialUpdate()` (a selection lost when a list is loaded again with fewer rows), `VLCVarChoiceModel::
  resetObject()` with no object (the Zoom box of the bar stays enabled, the aspect ratio's text stays),
  `ThreadRunner::tryTake()` erasing a queue's entry, `QVLCVariable::value_modified()` not forwarding to the
  interface's thread, `ColorSchemeModel::setCurrentIndex()` comparing before it corrects, and the installer's
  `RetireProfile` after 99 set-aside profiles. Not true by the code: the text on the accent not following a new
  accent (`onAccent` is a binding on it). True, and waits for the next template of the translations (a changed
  `qsTr(` line asks for one): the equalizer's panel prints " dB" as it is, where the page of the settings
  translates it. On X11 the test whether anything composes the
  desktop was skipped on the first screen (`compositor_x11_renderwindow.cpp`: the screen's number, 0, read as
  "no screen"; the same line in VideoLAN's master), so the window asked for the 30 px margin of its shadow on
  a desktop that cannot show it. Seen with the 0.9.23 AppImage under xfwm4 with its compositor off: nothing
  owns `_NET_WM_CM_S0`, the window has `_GTK_FRAME_EXTENTS = 30, 30, 30, 30` and a black band of 30 px round it;
  with the plain compositor of the interface (`--qt-compositor=dummy`) it has none. With the pull request's
  build: compositor off, the window has no `_GTK_FRAME_EXTENTS` and no band (seen on the blue root); compositor
  on, it has 30 on each side. The time over the seek bar (`PointingTooltip.qml`, VideoLAN's: a window of its
  own everywhere but on Wayland; the bookmarks, the volume and every slider use the same one) had a black
  square behind it on that kind of desktop: a window cannot be see-through where nothing composes, so its
  round corners and the room beside its arrow were black. Seen with the AppImage on Xvfb over a purple cover,
  a black rectangle of 40 x 34 round the bubble; under xfwm4 with its compositor on the bubble is see-through,
  and on Windows too (the real screen read back under the three compositors of the interface: the four
  corners of the bubble's window carry what is behind it). Windows with Qt's software renderer
  (`QT_QUICK_BACKEND=software`, or the last resort of the start when neither Direct3D 11 nor WARP works) has
  the square too, seen on the real screen (four corners 0, 0, 0): that renderer draws through a backing
  store, which Windows blends per pixel only for a window with the frameless hint, and a popup's window has
  none; Linux with a compositor and the same renderer is see-through. `MainCtx::hasSeeThroughWindows()` asks
  Qt's X11 plugin (`compositingenabled`: the owner of `_NET_WM_CM_Sn`, followed through XFixes), and on
  Windows the renderer of the interface's window; where the answer is no the bubble is an item of the
  window, as on Wayland. It is asked when the bubble is made and after each closing. With the build of
  `5e6eca6013` on Xvfb: no compositor, the bubble is inside the window and no pixel round it is black (405
  before); xfwm4's compositor on, it is a window of its own and see-through. Direct3D 11 on WARP is
  see-through too (the real screen). The other tool tips are items of the window already and the menu of the right click has
  square corners there: nothing else was black. Android and the Samsung TV draw their seek preview inside
  their one surface (a view with a round background, a `div`). Not seen on a Mac. The provider of the
  "System" palette where there is neither Windows' nor GTK's (`systempalettethemeprovider.cpp`, VideoLAN's)
  waited for the new palette in an `event()` of its own, which the application never sends to it: with the
  class as it stands in the file and Qt 6.4, none of 64 changes of the application's palette was heard, all 64
  as an event filter of the application, also when the provider is closed and opened again inside the call
  (what `SystemPalette::updatePalette()` does where its connection is direct), with the address and undefined
  behaviour checks on. Not seen on a Mac. `DelegateTouchTapHandler` (VideoLAN's) set `pendingContextMenu` at a
  long press and cleared it only when the press was canceled (`touch-menu-test.mjs`, on the CI). Read in the
  same tables and left: the pages `TracksPageSubtitle`, `TracksPageAudio` and `TracksListPage` are shown by
  nothing here; `NavigableRow._applyFocus()` names a variable it has not, and nobody sets `indexFocus`;
  `PlaylistController::setRandom()` does not save the option, and the screens call `toggleRandom()`;
  `m_stats` is read only after it was set. True and cosmetic, VideoLAN's lines: the seek bar compares its
  state with `fsm.fsmHeld`, an id read as a property, and the blurred backdrop is moved by a maximized
  window's frame in full screen too (`visibility() & QWindow::Maximized`). Not true by a run: the lyrics
  following the song again after a step of the wheel (0.9.23 on Linux and on Windows, a song with an `.lrc`:
  the wheel turns "Sync lyrics to playback" off and the page stays). Not run yet: the gap before a control of
  the bar after one was put before it (`repeater.itemAt(index - 1)` tells no change), a right click on a
  selection in a row of cards. `MLEvent` (VideoLAN's) copied the id of every kind of event but a folder's, so
  `MLVideoFoldersModel` looked for a removed folder by whatever the memory held and kept its row
  (`extras/juxtopposed/ml-folder-events.cpp`, on the CI: the three folder cases fail with the header as it was).
  "Add Subtitles": `match()` runs after every file added and took a file unchecked by hand for one not matched
  yet (`unchecked` in `Source`, cleared when the video changes; `extras/juxtopposed/subtitle-match.cpp`, on the
  CI: four lines fail with the class as it was). A removed album, artist or genre was looked up as a media
  (`VLC_ML_PARENT_UNKNOWN`) while its row's id says `VLC_ML_PARENT_ALBUM`, `_ARTIST` or `_GENRE`, and
  `deleteItemInCache()` compares both, so the row stayed until the next load (VideoLAN's lines; the lists of
  playlists and of groups already pass their own kind): by reading, not seen on a screen, like the folder's.
  `MLVideoGroupsModel::Loader::load()` read `list->i_nb_items` of a list that is null when the group is gone
  (`listGroup()` returns an error for a group it does not find): a check, by reading.
  `subs_charset.c` (ours) looked for a Hebrew presentation form by the bytes `EF AC` only, so a text with
  none before U+FB40 (`EF AD 80` to `8E`) kept them: the corpus has such a text now (`he-forms`, written as it
  is) and the test looks for a form left in, which its NFC comparison could not see (2 of 214 fail before).
  `SubtitleFinder::prepareMedia()` set the media again for a search asked for while its file was still
  hashed, which dropped the answer `onStarted()` waited for (the remembered subtitle, the one of the "Subs"
  folder, the search by itself): `SubtitleSearch::prepare()` keeps the ones that ask meanwhile and answers
  them with the first (`extras/juxtopposed/subtitle-prepare.cpp`, on the CI: one read of the file where there
  were two). The finder's branch is read, not run: the press has to fall inside the read of the hash.
  `MusicArtist.qml` (VideoLAN's lines): a column clicked while the album headings are on turns them off, and
  turning them off put back the sort remembered from before them, over the click: the remembered one is
  dropped first. Seen on Linux (six tagged songs, one artist, two albums): sorted by title, the headings
  turned on again, a click on Duration; before, the table is sorted by title again; with the build of
  `5fa7d3dfa9`, by duration. `MusicArtistDelegate.qml` (VideoLAN's line): the press of
  an assistive tool called `root.itemClicked()`, which the row does not have; it does what a click does. By
  reading: no screen reader was run. The Up and Down of an album heading asked `tableView_id.listView` for the
  row beside it, which the table does not have since it is the list itself (VideoLAN's lines). Seen on
  Linux from the Play of an album heading: before, Down and Up leave the focus on it (the log names
  `PlayButton` for both keys); with the build of `5fa7d3dfa9`, Down goes to the album's first song.
  Left there: `changeSection()` reads the same and no button calls it; `_onNavigationCancel()` names the
  table outside of its component after the half that does the work (an error line in the log).
  Read in the same table and left: a thumbnail asked for at each read of a card
  whose thumbnail failed (VideoLAN's line); a folder with a space reloads fine (the library decodes and encodes
  the address again).
  VideoLAN's master merged up to `ec32a7a4f2` (2026-12-31, 6 commits: the PCR of libavformat's demuxer held
  until every sound and picture track has started, the RealMedia track that has packets, `av1_obu.c` in the
  MediaCodec module of meson, the stop of a media that had not started, and their tests). Read line by line
  before the merge and scanned for hidden text: plain demuxer and player logic, the tests build their small
  files in memory. One conflict, `src/player/input.c`: their fix of the stop announced twice is ours of
  0.9.20 (`5619a6b619`) with the stopping state added, so theirs was taken and ours dropped.
  Keyboard, read and true, left for a round of its own (each needs its keys tried on a screen): the queue card
  of the player stays open at Escape (seen on Linux with the pull request's build, after Ctrl+L, after a click
  in it and after six Tabs; its panes do not name the card as their `Navigation.parentItem`, so the card's
  `cancelAction` and arrows are never reached, and without a visual focus the key is a hotkey first); Page
  Down and Page Up of a list do nothing when the row ten further is not built yet (a short window; VideoLAN's
  `ListViewExt.qml`); Up from the first song of an artist's album goes to the buttons of the page, past the
  album heading (seen on Linux); the buttons of `LibraryHeader.qml` take Tab and no arrow key; the automatic scroll of a
  drag held at the end of a list goes about 20 dp past it (VideoLAN's `ViewDragAutoScrollHandler.qml` adds an
  inline header and footer to an extent that holds them). The GTK theme provider of the Linux packages
  (VideoLAN's `gtkthemeprovider.cpp`) listens to no signal of GTK, so the System scheme takes a new desktop
  theme at the next start only: left until it can be tried on a desktop with a settings daemon.
  #364 (channels cast from the phone and the tablet, 0.9.23): its reporter wrote on 2026-12-31 that all is
  done; closed, and off `waiting.txt`.
- ✅ **0.9.23** (2026-12-31, an update release of the desktop apps with Android 0.9.23; the Samsung TV app stays at 0.9.22): #364's second half on Android, channels and other network addresses to a DLNA
  TV. libvlc reads the address on the phone and writes sound and picture as they are into MPEG-TS, which the TV gets
  from the phone's one-media server: the address and its sign-in never reach the TV, one connection to the provider
  at a time, HLS works on a TV that knows none. A paused channel is let go and Play begins it again; another place in
  a film of the network is another start of the stream. Run in a phone emulator against a software receiver: an HLS
  channel, a channel that wants its user agent, a change of channel, a film with a jump, radio, a broken address, a
  stream that ends, Stop casting, the TV switched off; the end of a film and the next one of a list; channels in a
  tablet emulator, with the TV chosen first (that opened paused since 0.9.20: fixed). Then from a phone with a 2017
  Samsung TV: channels, an HLS channel, a film of the network with pauses and jumps, a file of the phone. That TV
  takes a film's last seconds at once and drops what it has not shown when the connection closes, so the stream's
  connection now closes when the TV's time stands still (three answers near the known end, fifteen without a length
  or a time) or runs well past the length: 13.3 s of a film's last 14 shown, 9.2 before. Left: up to a second of
  the end may still be missing; a TV that says no time at all is cut after fifteen answers with a low-bitrate film;
  one lab run of a film's end said "stopped playing" and did not come back; the same address opened again after
  "stopped playing" does nothing; a TV that drops the connection in a long pause gets the film from the last place
  chosen; a user agent written in a plain .m3u opened by its address is not used (casting or not); a jump to the
  last 20 s of a long film of the network was not tried on a real TV.
- ✅ **0.9.22** (2026-12-30, a full release with Android 0.9.22 and the Samsung TV app 0.9.22): more sort orders in every app, asked by the owner: name, date added, date
  changed, size, and the date made where a file gives it, each both ways. Desktop: the folder pages (all of them) and
  the library's videos, songs and groups (all but the date made: the library does not keep it). Samsung TV: folders
  of a PC and of a USB drive, the date made only where the drive tells it. Android: library and folders, not the
  date made; a network folder by name only. Library patch: the main file only (a film with a subtitle file was
  listed twice), groups by the files present, 573 of its tests pass. Seen on the phone and TV emulators: videos,
  songs and folders by size and by date, both ways. Android TV: after the welcome of a new installation the pages
  stayed on "Loading" until the app was opened again (the library was never started): fixed.
  Left for later: a click on a table's column header takes the order away from the Sort menu until the page is
  opened again; an order chosen on Android during a search is gone when the search is cleared; files of a network
  share have no size or date in the library; folders as a grouping sort by name only.
- ✅ **0.9.21** (2026-12-30, an update release of the desktop apps; Android and the Samsung TV app stay at 0.9.20): a hardening round of the core, the network code and several readers (built and
  tested under AddressSanitizer on Linux; the player and output tests pass), the MP4 start (discussion #413), items 174 and 175 of the second bug list, and
  VideoLAN's master up to `0299ae9af2`. MP4, sound after picture in ms on Linux (`av413`, before and now; from the
  start / after a jump back to 0): B-frames -58 / -52 and +2 / +1; no B-frames +23 / +28 and +2 / +1; cut with
  `-c copy` +8 / +15 and +2 / +3; a priming of 2112 samples +44 / +50 and +3 / +2; an empty edit and then one at 28.8 s
  +22 / +27 and +2 / +3; a fragmented file 2 to 10 in both. The review found chapters late by the offset and a long
  wait at the start of a file with an empty first edit: both fixed. An external sound file
  (`--input-slave`, three pairs; `rs.sh`): the clock references of both files went to one clock, each step back from
  one to the other started it again (100 to 370 times in 22 s) and the difference was another one at each start
  (0.9.20: M4A -123 ms, FLAC mostly silent); the main file alone drives it now: M4A 2 / 2, FLAC 1 / 2, WAV 2 / 0,
  MKV with M4A 2 / 2. FLAC was one block (96 ms) late beside that: the reader sends whole frames and a second
  packetizer dated each with the time of the next (also in what is recorded or cast: the packetizer keeps the time of
  the block a frame begins in now). Left: an external MP3 is 72 ms late from the start and up to 127
  after a jump (its encoder delay is not taken off, the jump lands by bit rate). An external TS is silent until
  its program is chosen, as in 0.9.20; a slave's clock reset clears the main file's preroll (an external WMA, precise
  jumps). Digest logins in
  the old HTTP access: 12 cases against a small server that counts requests (before, about 11,000 in 12 s and no
  login; now 3 and it plays; the login prompt, a stored login and a proxy were read, not run); a stream that ends at
  once is reconnected once a second (31 requests in 14 s, about 7,000 before). macOS: automake 1.19 writes the tags
  OBJC and OBJCXX, which our compile wrapper (`m4/dolt.m4`) gave to the compiler: it drops them now. The
  first try (`work/0.9.20-mp4-start`: early samples dated at the start and marked) was dropped for one offset that
  all tracks share. Android (VLC 3's core) and the Samsung TV app do not have the fault. Not measured on Windows and
  macOS. The Mac fix is read and compiled, not run: a failure for lack of memory cannot be made here.
  Music › Albums had no count, Sort, view switch and search on Linux (seen in the package; macOS has the same Qt
  6.8.3): its content item had no id, so Qt made it late and `PageExt._firstChild` kept the empty item the page
  had first (shown with a page of a few lines in Qt 6.8.3: with an id it is right). Favorites and New Music (Home, See
  all) were written the same way, and Listen Again had its view as a child only; all three have an id now. Every other
  page has an id in there or names these properties itself (all 27 listed by a script). Their Sort menu, seen now,
  lacked the date order they start with: it is first in it (`dateCriteria`). Left: in the list view a click on a
  column header sets the model itself, and the Sort menu no longer reaches it until the page is opened again. A library list that comes back
  empty-handed (NULL) is an empty list in `ml_range_iterate` now, for all its 30 callers.
- ✅ **0.9.20** (2026-12-29, a full release with Android 0.9.20 and the Samsung TV app 0.9.20; VideoLAN's master merged up to `59beceb335`; its Explorer verb series `e1e59f4e20`, `2c4692f45f`, `2559a4607f` recorded with `git merge -s ours` and held back: to take it, cherry-pick the three onto a branch, resolve `bin/winvlc.c`, `bin/Makefile.am` and `bin/meson.build` against the update helper's code, then test the installer in the Sandbox: verbs registered, a selection of several files, the update from inside the app): the update system: an update from inside the app shows no Setup window, and VLC opens again where it was; Picture in Picture as a small window above other apps with its own key (#410, discussion #280). 0.9.19 was published 2026-12-25 14:33Z from pull request #408 (29 files in the signed list); the in-app update from 0.9.18 was checked.
- ✅ **0.9.19** (2026-12-25, a full release with Android 0.9.19 and the Samsung TV app 0.9.19; VideoLAN's master merged up to `e9e73be411`): Windows Setup: updates of a copy installed for everyone stay in its folder, no empty `portable` folder hides the settings, new installs go to Program Files (merged in pull request #403). The icon editor in Edit theme and the fixes of a check of every part of the app (settings, player, library, updates, Live TV, Linux and macOS) are joined and reviewed; clean Windows, a phone, a 2017 Samsung TV and Linux over the settings of 0.9.18 were tried. #404 (Hyprland, black in full screen) is Hyprland's own fault, fixed in its 0.57: it is in the guide. Next: small updates for Program Files copies. Decided 12-24: no release while anything users asked for is left (release-check.py --release, waiting.txt). So 0.9.19 also has #406 (`redesign/title-location`, off; local files only, an address can hold a login), the sizes of the library's cards and the details of a folder (discussion #300: `MainWindow/grid-size`, `MainWindow/folder-details`), the button that saves a downloaded subtitle (#399), and for Android the list of channels in the player and picture-in-picture (Discussion #381). 0.9.18 was published 2026-12-24 03:33Z from pull request #402 (27 files in the signed list); the in-app update from 0.9.17 was checked.
- ✅ **0.9.18** (2026-12-24, an update release of the desktop apps; Android and the Samsung TV app stay at 0.9.17): #397, the color of the logo in the window: `--logo` in a theme and a row in the theme editor, a color of its own beside the accent (theme-logo.cpp); on Windows the shortcuts, the taskbar pin and the media files' icons follow (`logo-icons.c` in vlc-redesign-update.exe, per user; Setup runs it again after an update). #399: `qt-menubar` has a switch in Settings > Interface > Window. 0.9.17 was published 2026-12-23 16:34Z from pull request #396 (29 files in the signed list), with the Android app (its own pull request #39 and tag) and the Samsung TV app; the in-app update from 0.9.16 and the Radio page after it were checked.
- ✅ **0.9.17** (2026-12-23, a full release with Android 0.9.17 and the Samsung TV app 0.9.17): no issue is open. Discussion #388: `qt-fs-edge-bars`, off: in fullscreen each bar shows near its own edge (PlayerView.qml `_edgeBar`); its text took the place of the long help of the legacy volume slider's colours in po/redesign (2,191 texts as before). Discussion #381: Radio, a page of its own under TV in every app (desktop: `RadioDisplay.qml`, the Radio Browser service's root; Android `TvFragment.radio()` and Samsung `livetv.js`: Live TV sources of the kind `RadioBrowser`, kept out of the TV page, its numbers and zapping). Android keeps the last page by its key, not by a resource id that moves with each build. 0.9.16 was published 2026-12-23 05:16Z from pull request #394 (29 files in the signed list), with the Android app (its own pull request #38 and tag) and the Samsung TV app. Checked after it: main green by job (macOS arm64 and x86_64 too); the published files' digests and signature; the update inside the app from the published 0.9.15 zip to 0.9.16. Its *What's new* card left out the Security part: fixed here. The Linux ARM64 test of the release stopped at its 30 minute limit while Fedora's mirror was silent (package 73 of 74), before anything of ours was installed; run again, 4.5 minutes. Pull requests #392 (`catchup-type`) and #393 (MicroDVD frame rate in any locale), by @Y-Harsha-Vardhan: read for safety, merged; with #392 a whole address marked `append` keeps working. A guide removed before the keystore was read is remembered by its hash (`epgGone`) and left out when the keystore opens (`iptv-service.cpp`). Looked at and left: a Keychain on macOS that refuses to be read, for Live TV does not use the Keychain there (`VlcHost::keystore`). A double click on a tile of Home plays a file and a link (published 0.9.16, looked at on screen).
- ✅ **0.9.16** (2026-12-23, a full release with Android 0.9.16 and the Samsung TV app 0.9.16), decided 12-22: everything found on users' secrets goes into it. No issue is open. A rule for every change: no login, token, key, cookie or private link of a user leaves the app by itself (CONTRIBUTING.md, RELEASE-CHECKLIST.md, release-check.py; tests: `log-secrets.c`, `winvlc-profile.c`, the login run of `launch-test.ps1`, which fails on 0.9.15). Live TV: every secret of a source in one entry of the system's keystore, read back before the file goes without it; what the keystore did not give is asked for once more when it is needed and never stored over; an unread account is never asked with an empty password; an M3U's kept list sealed with a key from the keystore, an account's kept without its password. Linux: tried against a stand-in of the Secret Service and one of KWallet over D-Bus (locked, dismissed, unlocked later, refusing, absent), which showed that on a KDE with KWallet alone nothing had ever reached the wallet. Left as they are, with the reason: the log's filter goes by the shape of the text, so a short token in the path of an address looks like any word; ordinary links stay in the history, as in a browser; on macOS the entries stay in the user's own file (the Keychain module takes network protocols only, and macOS asks again after each update of an app Apple did not sign); a portable copy's folder has the permissions of the folder it was put in; the subtitle services' passwords are in a file of the user alone outside Windows; the page of a source shows the user's own link again, to correct it; on Android a browser that signed in to Remote Access gets the address of what plays, as it lists and plays the same media, and an export of the settings keeps the options the user typed (not the account of OpenSubtitles.com, nor the login in the address of a pinned folder). Discussion #381 (Radio, an idea from the Android app 0.9.8): asked whether it means a directory of internet stations or a list of one's own links, and for which app; on the roadmap. Answered 12-21: the stations the desktop app lists (Radio Browser), in the Android app. New on 12-22, both on the roadmap: #388 (in full screen each bar only at its own edge; today any mouse movement shows both) and #387 (OCR; which text is meant is asked). VideoLAN's master merged up to `6aecca3838` (1 commit, read for safety: clean; three lines of `.mailmap`), then up to `d629d48f2b` (1 commit, read for safety: clean; Add to playlist refuses a new name of spaces; its conflict with our keyboard change of 095b1aa0a82 resolved by keeping ours and adding the trimmed test to updateOkButton), then up to `5339c9a9f0` (1 commit, read for safety: clean; the messages window's filter ignores case), then up to `c71895ce1f` (1 commit, clean: the messages window's level 0 named errors and info), then up to `3c7c890418` (1 commit, clean: two lines of VideoLAN's own GitLab CI), then up to `1677ff4551` (4 commits, clean: the playback speed popup focuses its slider; two leaks of media sources on macOS; two lines of the X11 compositor). Pull requests #390 (the wiki's steps of the Linux build) and #391 (catch-up addresses with `${timestamp}`, `${now}`, `${duration}`, `${offset}`), both from @Y-Harsha-Vardhan, read, scanned and tested; Android and the Samsung TV app had the fault of #391 too, corrected with their own tests. Kodi's date formats with an argument (`${end:YmdHM}`) are still not filled in. The Rust readers are now in every package this project builds (Windows x64 and ARM64, macOS, Linux; PRs #378, #380, #382, #383). The second Rust reader, the decoder of the small updates, is written and compared, and not switched on (section 14b). 0.9.15 was published 2026-12-21 01:02Z from pull request #375 (27 files in the signed list). Checked before it: main green by job after the Rust reader's merge; the unpacked Windows zip of the release (About names 0.9.15, the time scale shows, and it took the same Hebrew subtitle out of the service's zip as the builds before: the service's answer was fetched and read, a zip of 72,074 bytes holding that one file); both Mac launch tests (the picture inside the main window, the pictures opened); the release's x86_64 AppImage in a throwaway container on Xvfb with the time scale on (labels and chapters right, a real click on the 10:00 tick lands on 00:10:00). After it: the in-app update 0.9.14 to 0.9.15 on a copy of the published 0.9.14 zip (Update now, Restart now, What's new 0.9.15); #371 answered and closed; the welcome post's Latest line; the README and the website show 0.9.15. Two old mistakes of the release texts were corrected in that release: the wiki named the small update from two releases back, and the day of the desktop programs in `platforms.yml` had stayed at 0.9.13's. Next for Rust (section 14b): the update's delta decoder, on a branch of its own, the comparison with the C++ built first (the published 0.9.14 to 0.9.15 delta as ground truth, `apply-delta.py` as a third reader, the input of `9aad12ac940` as one that must be refused); a wrong answer there falls back to the installer, so the Rust function must never abort.
- ✅ **0.9.15** (2026-12-21, an update release of the desktop apps; Android and the Samsung TV app stay at 0.9.8): fixes as the issues bring them. #364 (macOS, a white video area inside the main window): fixed in 0.9.14 and shown by both Mac builds of its CI (macOS 15, no Retina screen); confirmed by its reporter on his Mac (macOS 27, Retina) with 0.9.14, and closed 12-20. His photo of 12-20 shows the main window with *Play video inside main window* off: the placeholder, as meant; on the test Macs the video's own window opened behind the main one (a clip given at the start), to check with a file opened later. #371 (a time scale on the seek bar): built on the branch work/371-seek-scale as the setting *Show a time scale on the seek bar* (`qt-seek-time-scale`, off; Settings > Playback > Seeking, no help text). `SeekTimeScale.qml` imports Qt Quick only (the seek bar passes the length, the colours, the font and the sizes in): ticks along the top of the bar, the time under the labelled ones, over the fill and the chapters and under the handle; in a high contrast theme ahead of the played part only; not in a bar thinner than the player's and not over the waveform of a song; a Loader, so nothing of it exists while the setting is off. The labelled step is the smallest round step (1 s to 12 h, then days doubled) whose labels keep 16 px between them, the ticks the largest round step that divides it and stays 6 px apart: in the 530 px bar of a 1280 px window a 2 minute video has a time every 10 s and a tick every 5 s, 20 minutes a time every 2 min and a tick every minute, 2 hours a time every 15 min and a tick every 5 min (the request asked for ticks every 10 s, 1 min and 5 min). Times are m:ss, h:mm:ss from one hour up. Tested: the step choice and the labels with node (`seek-time-scale-test.mjs`). Looked at: a Qt Quick prototype (PySide6 6.10) that loads the real component, 5 lengths x 4 widths, light and dark. Run inside VLC on 12-20, with the Windows x64 build of PR #373 on the hidden desktop: nothing drawn by default; `--qt-seek-time-scale`; the row found by the settings search, turned on and off while playing, kept over a restart; clips of 2 minutes, 20 minutes and 2 hours, a clip with chapters, a song (the scale shows until the waveform is drawn, then leaves), the mini player (none); light and dark; a right-to-left layout (the seek bar keeps its direction); a narrow and a wide window; 125 % and 150 %; a click on the 10:00 and 16:00 ticks lands on 00:10:00 and 00:16:01, and the preview over a tick shows its time. Not done: Linux, macOS, a high contrast theme. Found on the way and not from this change: started with `--start-time`, the times count from that point (the scale agrees with them) and the chapter gaps sit at the wrong places, with the scale off too (roadmap). The text: the accessible name of the Expand/Collapse button of the effects panels now is the text it shows, which frees its two own texts ("Collapse settings", "Expand settings"); the setting's name is translated in the 72 languages (mine, for the volunteers to better): po/redesign has 2,190 texts. A row's help text is NOT free to take even with `info: false`: it shows when the pointer rests on the row's label, and the settings search reads it. #345 confirmed by its reporter with 0.9.13 and closed 12-20; #282 closed 12-19 (no word since 12-07). In-app update 0.9.13 to 0.9.14 checked on a copy of the published zip. VideoLAN's master merged up to `bef1b82482` (2026-12-20, 5 commits in three rounds, each read for safety: clean): assertions off in meson release builds, which the packages (built with configure) do not use, one page of radio stations at a time, the old Open dialog's network field cleared when emptied, and the interface's layer textures sized to whole device pixels at any display scale (PR #374: 23 screens at 100 % to 175 %, then 120 %, 160 % and 200 %, compared with the build before it from one profile, with a control run of the same build twice: 100 % and 200 % within the control's noise of 1 level; at the fractional sizes the library's content moves by part of a pixel, as sharp; the logs are the same but for `Can not find denominator`, gone. #373 and #374 went in as one merge, main e01f17f94b4); its audio channel series of 2026-12-19 stays held back. VideoLAN's master then merged up to `d7fd5d864e` (1 commit, read for safety: clean): VideoLAN's own macOS interface, which the Mac packages do not build. The Rust reader (PR #369) went in after it, brought up to main: its Windows x86_64 build is built with `--enable-redesign-bytes` (the log: `redesign-bytes: on`, the crate compiled for `x86_64-pc-windows-gnu`, the Qt plugin linked against `libredesign_bytes.a`), and from a new profile it found a Hebrew subtitle by itself, took it out of the service's zip archive and loaded it: the same result of the same service and the same file, byte for byte (71,864 bytes, 984 cues), as a build of main without the library. One job of its CI (macOS x86_64) stopped on a download of GNU gettext that timed out before any of our code; run again.
- ✅ **0.9.14** (2026-12-20, an update release of the desktop apps; Android and the Samsung TV app stay at 0.9.8): fixes as the issues bring them; #282 waits for its reporter; #345: the reporter's AutoHotkey key history (12-19) shows his shuttle's E with scan code 112, the extended flag fixed in 0.9.13, and his confirmation with 0.9.13 is awaited; #361 (an action of the user's choice for the mouse's Back and Forward buttons in the player): built without a new text, the shortcuts editor takes the two buttons as the Browser Back and Browser Forward keys (not for global hotkeys), from the window's event filter so the pointer may be anywhere; in the player and in Hide player UI the button does what that key does (`MainCtx::takeMouseKey`: the subtitles' size and the zoom as takeSizeKey, the rest as a hotkey; the player asks Live TV's assigned keys first, `TvPlayerOverlay.takeAssignedKey`, not in Hide player UI, where the keyboard does not run them either), else Back leaves the player as before; two reviews' findings taken (rows of Live TV and zoom that would not run, the capture only inside its box, the minimal view; then the platform compositor of macOS, where the items are in a child window that gets the mouse: the filter is on it too). Checked 12-20 on the CI build of Windows with posted side-button clicks (the hidden desktop, the debug log): Back captured with the pointer far from the box and Forward over it, shown as Browser Back and Browser Forward and saved; in the player each click is one "key to the hotkeys" line and one jump (00:08, 00:05, 00:02, 00:05), the player stays; the same in Hide UI; in the library Back and Forward move between Home and Videos with no hotkey; after a restart the buttons still act; on a fresh profile Forward does nothing and Back leaves the player. The child-window case was run on Windows with `QT_QUICK_BACKEND=software --qt-compositor=platform` (the clicks posted to the child Qt Quick window): the saved buttons act and a Forward press outside the box is captured (the question about its assignment appears). Not run: a real mouse on macOS, X11 and Wayland, and Ctrl/Shift with a side button (posted clicks carry no keyboard state). Seen on the way: two keys in one field shorten both names ("Browser Ba…"); VideoLAN's audio channel series is held back until fixed upstream; VideoLAN's master merged up to `7f7eceeab0` (1 commit, read before the merge: clean; libmysofa 1.2.1 to 1.3.4 in the contribs, used only by the spatialaudio plugin of the headphones mode; to check on the next Windows and macOS builds: the plugin and share/hrtfs are in the package, Stereo mode Headphones on a 5.1 file); discussion #300 (more view types in the library). #364 (12-19, "white screen" on macOS 27 Golden Gate with 0.9.13, no details): the Mac app is started in CI on macOS 15 only, where 0.9.13 draws as 0.9.11 did (the screenshots of the launch test compared); a screenshot is asked from the reporter. Tried 12-19 on GitHub's macOS 26 and macOS 27 runners (label `xcode-27`, really 27.0.1) with a throwaway workflow on a diag/ branch: the launch test of the published 0.9.13 passes on both and the interface draws in the light and the dark appearance; with a clip playing the video area is flat in every version tried (0.9.9, 0.9.11, 0.9.12, 0.9.13) on both, so these Macs (a paravirtual graphics device) show no video at all and cannot tell a regression; what shows there instead is the system's window colour, white in the light appearance (on Windows that area is black), which fits the report if the video does not reach his screen: not proven, nothing is changed for it without his screenshot and then a log. Worth its own change later: the launch test on macOS 26 and 27 for every build; the 0.9.13 Mac build took a newer prebuilt contrib archive than 0.9.12 (`d97d6acbca` after `22f7f88e9f`). #366 and #367 (asked 12-20: a double click that plays or pauses, a middle click for fullscreen), with the owner's request that the mouse and the keys take any action: the three mouse rows of Settings, Controls list every action of VLC after their old choices (a search field, the editor's names: `ShortcutsModel::actionLabel` is now the one source), Middle click on the video is a new row, the stored values keep their meaning (`redesign/double-click-action` 0, 1 or an option; `redesign/click-action` beside `mouse-pause-policy=disabled`), and the shortcuts editor takes the wheel in four directions with or without a key held (a plain direction used by the wheel mode asks first) and 15 more keys of multimedia keyboards and remotes. One text in, one unused help text out (2,191 texts: Weblate has room for none). Two review rounds taken: VLC keeps a copy of `mouse-pause-policy` on libvlc from the start (libvlc.c), so a change never reached the core (seen on the build: a click with the Mute action muted and paused until a restart): the interface tells that copy when the option changes and the core reads it at each click; the second click of a pair is dropped at its press (Qt's mark, or the time and place since the press before where the mark is lost: X11 compositor, touch); no action after a drag; a command-line policy stays. Found on the build: a double click's action that pauses cancelled the held-back second click, so it runs after that click now. Checked 12-20 on two local Windows builds (posted clicks on the hidden desktop, the debug log): defaults unchanged (click pauses, double click fullscreen and back, middle click nothing seen); double click = Play / pause with the default click pauses once, plays once, no fullscreen and no "double click" line (dropped); middle click = Toggle fullscreen goes fullscreen and back; click = Mute mutes only, also right after the change at run time, and back to Play / Pause at run time; the values in the ini and vlcrc as designed; the plain wheel up captured after the "assigned to Volume up" question, saved as `f<tab>Mouse Wheel Up`, toggles fullscreen over the video while wheel down stays the volume. Not run yet: the last fixes (on the CI build), the card while casting, the X11 compositor, the platform compositor, a real mouse on macOS and Linux, touch. Checked again 12-20 on the pull request's Windows x64 build (`eaae52635b5`, the first CI build stopped on a variable named `near`, a macro of the Windows headers): defaults unchanged and no mouse line in the log; double click = Play / pause with the default click: one pause, then one play, no fullscreen, the second click dropped; click = Mute, double click = Play / pause, middle click = Toggle fullscreen: a click mutes only, a double click is two clicks then one pause, the middle click goes fullscreen and back, the same with the platform compositor (three child windows listed) and in Hide player UI; `--mouse-pause-policy=disabled` on the command line stays; the rows and the editor show the same names. #364: the reporter's screenshot (12-20) shows the interface drawn in the light theme and fullscreen, the library beside the video, the video area white, the title a number and the time 499377:05:25 with no length: a live network stream whose times are the clock's. Asked (issuecomment-7885545554) whether an ordinary file shows its picture and for a log, with a warning about the address of a camera. Rust: an inventory of our own readers was made 12-20 and a first one is in its own pull request (#369). #364, the cause (12-20): the display of macOS (`VLCSampleBufferDisplay.m`, `frameForPlace:`, there since VideoLAN's video placement of 2026-06-18, `da8b3130c0f`) turned the place of its picture to a bottom-left origin, as for a view whose y axis runs up; Qt's view, which holds the video under the Qt interface, is flipped, so the display's view sat one container height too low, all of it outside its container. Seen with lldb (`_subtreeDescription` of the windows' content views, a throwaway workflow on a diag/ branch) in the published 0.9.13 with a clip playing inside the main window, on GitHub's macOS 15 (Apple Silicon and Intel), 26 and 27: the display view at y = its container's height on all four, the video area the window's colour; given its container's bounds with lldb, the picture appeared on all four. Every version tried there showed that flat area (0.8.3 to 0.9.13), and the launch test had excused it as a Mac without a graphics card: those Macs do show video. Fixed in the display (the place scaled by the size of one pixel, the turn only for an unflipped container) and in the compositor (the view that holds the video is black between the window's enable and disable, set on the main thread: the display covers the picture only, the bars beside it were the window's colour). The launch test now plays a clip of green above blue inside the main window and looks for both colours, the green above, in a screenshot (step 3b, counted on the CI Macs; the reader was run here on made-up screens: upright, upside down, one colour, no picture, three BMP layouts). Not checked: a screen with two pixels per point, a real Mac, the reporter's Mac (his confirmation is asked). #371 (12-20, a time scale on the seek bar) is on the roadmap for 0.9.15, as a setting that is off.
- ✅ **0.9.13** (2026-12-19, an update release of the desktop apps; Android and the Samsung TV app stay at 0.9.8): fixes as the issues bring them; #282 waits for its reporter. #361 (asked 12-19 while 0.9.13 was being released: an action of the user's choice for the mouse's Back and Forward buttons in the player) is planned for 0.9.14, as a setting that leaves today's behaviour as the default. #345: the reporter's log (0.9.12, debug) had no key line at all; reproduced in Windows Sandbox with 14 ways of typing E: only E sent with the extended-key flag as the first E of the session does nothing, and from then each E and the press after it are swallowed (Qt's Windows key mapper keeps an empty key for it, the shortcut map takes the empty key as a partial match of every shortcut); a real E first prevents it, Shift+E passes, as the reporter described; the flag is now dropped from letter, digit and punctuation keys before Qt reads them, to be confirmed by the reporter; discussion #300 (more view types in the library). VideoLAN's master merged up to `35e1105ee4c` (4 commits, each read for safety before its merge: clean; the statistics' values centred, libgcc linked statically in the Windows contribs, the meson runtimes, the contrib header checks), then up to `fe18a9e272` (20 commits, read before the merge: no malware, three faults in the audio channel series): the 9 commits of meson options and authors are taken; the 11 of the audio series (`a3b44628634`..`fe18a9e2721`) are recorded as merged with `git merge -s ours` and held back, their 20 files unchanged (simple.c's always-true 7.x test, remap.c's stale indices of centre and LFE, trivial.c's wrong pair). To take them once fixed upstream: cherry-pick `a3b44628634^..fe18a9e2721` (trivial.c conflicts with our rear centre fix), merge master, and compare the mixers' output for 5.1, 6.1 and 7.1 files on stereo, 4.0 and 5.1 outputs with the build before. Then up to `c4d6e22b5c` (9 commits, read before the merge: clean; VideoLAN's own macOS interface, not built in the Mac package here, and an OS/2 output).
- ✅ **0.9.12** (2026-12-19, an update release of the desktop apps; Android and the Samsung TV app stay at 0.9.8): fixes as the issues bring them; #282 and #345 wait for their reporters; discussion #300 (more view types in the library). VideoLAN's master merged up to `8c0ebc1e4c` (3 commits, read for safety: clean): ColorContext became the attached `Theme`; 51 files in conflict, 102 of the redesign's QML files converted (75 by script, 12 by hand), the palette of windows and popups set explicitly; checked with a build, the screens on the hidden desktop and the QML warnings. Crash fixed: a video started in full screen with software drawing (Windows Sandbox) crashed in Qt's render thread (5 of 10 starts) because QML's grabToImage made the grab a child of the music cover, so it was deleted with the cover while the render thread was still finishing it; MainCtx.measureBrightParts grabs through Qt's shared C++ grab (0 of 20 starts). #345: E sent six ways in Windows Sandbox (virtual key with and without scan code, scan code only, Unicode, key down only, posted) acts at the first press; the debug log now writes each key the window gets (native key, scan code, focused item) and each key sent to the hotkeys, for the reporter's shuttle.
- ✅ **0.9.11** (2026-12-18, an update release of the desktop apps; Android and the Samsung TV app stay at 0.9.8): fixes as the issues bring them; #282 and #345 wait for their reporters (#326 confirmed fixed and closed 12-18); discussion #300 (more view types in the library). VideoLAN's master merged up to `97a997b6d6` (1 commit, read for safety: clean): `configure` no longer runs `kde4-config` and puts KDE's Solid disc actions in `${datadir}/solid/actions`; `linux-packages.sh` (AppImage, .deb, .rpm, the Flatpak manifest it writes) and `linux-flatpak.sh` remove `share/solid` as they removed `share/kde4` (those `.desktop` files start the distribution's VLC, and the bundle check refuses any `.desktop` left). Review nit of the 0.9.10 tools: `linux-pkg-test.sh` picks the package of the container's architecture (`uname -m`, amd64/arm64 for the .deb). #346 (@JBWortley, read as text: clean; reviewed): `vlc-cache-gen`'s Windows watchdog counts the libraries the loader maps (`LdrRegisterDllNotification`) and ends after 90 s without one or 10 minutes in all (a plugin that hangs is still cut after 90 s; without the notification, 90 s as before), so an antivirus that scans each new plugin after an update no longer leaves a copy without its cache. My review fixes: the clock is `QueryUnbiasedInterruptTime` (a sleep during the scan ended it at once), the updater counts a `vlc-cache-gen` of its folder as in use before it replaces files (not when it decides to open VLC again), the changelog line in Unreleased. ARM64 CI tests wait 660 s for it. VideoLAN up to `49bbcc214c` (1 commit, read: clean): an MKV track whose setup throws is kept as `VLC_CODEC_UNKNOWN` instead of failing the file. Found 12-18 while testing #345 in Windows Sandbox (no GPU, Remote Display Adapter): 0.9.10 crashes (c0000005, `QSGRenderThread`, libqt_plugin+0x25c8ea0, a garbage object pointer) in 2-3 of 5 starts with `--fullscreen` when the window is resized during the start; 0 of 6 with a GPU, 0 of 3 without the resize. The CI symbol map of libqt_plugin was empty (0 bytes), so `win64-docker.sh` now runs nm on a `--strip-debug` copy and logs an empty map; its log then showed why: the CI-built `libqt_plugin.dll` has no COFF symbol table at all ("nm: no symbols"), a link-level matter still to find; a local build with symbols is the next step (parked while WSL, and with it Docker, doesn't answer). VideoLAN up to `25931ecef1` (11 commits, security check CLEAN; dvdread's karaoke chapter index is bounded by `end_cell = nr_of_cells - 1`): DVD karaoke names, AC-3 karaoke guide mixing + a Karaoke tab in the upstream Effects dialog (its texts are VideoLAN's, not po/redesign), spatialaudio checks.
- ✅ **0.9.9** (2026-12-17, an update release of the desktop apps; Android and the Samsung TV app stay at 0.9.8): fixes as the issues bring them; #282 waits for its reporter; discussion #300 (more view types in the library). 2026-12-15: two contributions of @JBWortley taken, each read for safety before its CI was approved (both clean) and reviewed: #324 (a build in /usr/local is "Built from source" in a problem report) and #325 (the host and error of a failed request in the log, the updater's failed downloads too; a test checks that no path or query reaches the log). VideoLAN's master merged up to `b8eca3d67d` (2026-12-15, 5 commits, each checked to be in VideoLAN's master: extended settings of missing modules not saved, WASAPI capture channel order, SMB2 share list, cvpx texture cache, a macOS test helper). 2026-12-16: VideoLAN's master merged up to `87566ff59e` (29 commits, read for safety: clean; video fade in/out options, off by default; our top bar keeps its cone; the drain wait of an input restarts when its fade-out starts and counts the fade's length, decoders that did not empty end without a fade; reviewed), and the #325 test checks that the query stays out of the log too. Also 2026-12-16: the wiki and README audited page by page (no broken links; stale facts fixed, footer, sidebar by task, GitHub alerts, "On this page" on long pages, quick start, @JBWortley credited). A bottleneck audit: the TV guide adds rows in slices of at most 6 ms (was 12), and "Up one folder" works out the parent from the path alone (it read the disk on the interface's thread); a 20-minute soak of ~600 media changes: threads, handles and GDI flat, private memory +14 MB, no leak. #327 of @JBWortley taken (read for safety: clean; reviewed): with a fixed startup volume (volume-save off), the volume and mute of the old sound device carry over to the new one; with Remember on, each device keeps the volume Windows saved for it. #332 of @JBWortley taken (read for safety: clean; reviewed): a Windows checkout's contrib SHA512SUMS kept LF, so contribs built from source pass their checksum. VideoLAN's master merged up to `fedbc1aeb05` (8 commits, read for safety: clean; m3u IPTV attributes without spaces, WAV speaker layout, macOS generics, the home cone's size at high scaling, taken with our cone). A freeze found while testing #335 (on main too): a file that ends while the library scans waits forever, the player holding its lock and medialibrary's priority access to save the position. medialibrary's SWMRLock::unlock_read woke one waiter (notify_one), which could be one that gives way to the priority; patched to notify_all (0.15.0 and its master both have it), built from source on Windows and macOS, applied on Linux and in the Flatpak manifest; proven by stacks (cdb) and a hidden-desktop repro: froze 3 of 3 before, 10 files ended during a scan after. VideoLAN's master merged up to `7eda1c152d` (2026-12-17, 6 commits, read for safety: clean; reviewed): the swresample channel mixer (auto: our contribs and Ubuntu's FFmpeg build without it), CONTRIB_PATH in the win32 build.sh (unset in our builds), and one fade for both player bars: FadeControllerStateGroup no longer sets its target, so PlayerView has one toolbarVisibility group that the top and bottom bars follow and every read of the bars' state uses; the redesign's fade rectangles and translucent small-window backgrounds kept (VideoLAN's one full-height gradient not taken); checked on a build against main in fullscreen: the bars hide together and Tab shows both, the same. The parser fuzz test times a step that looks superlinear twice and keeps the faster time (main's Tests failed once on parseM3u's "many channels" ladder: 64K 0.085 s, 256K 0.614 s under the sanitizers, linear before; the rerun passed); reviewed, run in Docker with the sanitizers: 269,771 inputs, PASS. ✅ #326: frame stepping with the key held (a jog/shuttle controller) made the "Next frame" message blink. Reproduced 2026-12-17 on main (`6e503125e1`): the message's white pixels over the black bar beside the video, a grab every 25-35 ms, 15 to 100 steps a second; the message was missing from 0.6-2.1 % of the grabs in five runs of five, each time until the next step. Cause: a message was replaced in steps a frame could be rendered between. The player flushed the channel before the put; the put cleared the channel before it took the lock it pushes under; and the new message starts when it is put, after the time the frame being rendered had taken, so that frame left it out as too early. Frame by frame, the frame is rendered just as the player says "Next frame". Fixed in the core (`src/player/osd.c`, `src/video_output/vout_subpictures.c`): the player leaves the message to the put, the put clears and pushes under one lock, and a message on the OSD's channel is never too early (a subtitle left on that channel keeps its start); a case of `test/src/video_output/spu.c` checks the last. Reviewed (sound, two nits taken: a message that goes to the interface is flushed from the video where that is decided, in `vout_OSDMessageVa`, not by a second test in the player). After the fix, on the pull request's Windows build with the same runs: 0 of 2,969 grabs without the message (eight runs, 15 to 100 steps a second); one item right after another (message, play and pause icons, the time of a jump, the speed) takes the old one's place with no grab holding both or neither; and in full screen with "Show only a message" the interface's card stays up (155 grabs) and the core draws nothing on the video. Not run on a build: the volume message (the test player has no audio device with a volume) and Shift+E (posted keys carry no modifier). The size of that message is not changed (an option for it would be a new text). Two proposals of @JBWortley written again in our own code, each read for safety first (clean), with credit: #334 (the Live TV guide's reminder mark says "Reminder Set" on hover and to screen readers; the cell tests its reminder once, the mark is made only where one is set, and a reminder set with the guide open shows its mark at once: on main it showed only when the guide was opened again, seen on a build) and #331 (the wiki's Linux pages cover the Flatpak: file, install with Flathub added first, update, removal, Live TV). VideoLAN's master merged up to `0b897afed2` (2026-12-17, 2 commits, read for safety: clean): libass takes every Matroska font type, and Android's audio output drops `AndroidDevice_GetChanOrder` (their version taken: the function our 12-03 fix corrected is gone, the full channel table is used).
- ✅ **0.9.8** (2026-12-14, a full release with Android 0.9.8 and the Samsung TV app 0.9.8): fixes as the issues bring them; #282 waits for its reporter; ✅ VideoLAN merged to 9e9e0f04d8 (librist 0.2.21; Qt 6.12.1 on Windows from the contribs, Linux and macOS keep Qt 6.8.3; medialibrary 0.15.0 + utf8proc; Qt 6.12.1's host tools built once by win64-docker.sh into QT_TOOLS, a CI cache; checked on a build: Home, Settings, the old library database migrated, no QML warnings; an unstripped interface DLL is 2.2 GB and Windows refuses images of 2 GB or more, so builds drop its debug info first, and the CI symbol map is read from that; with Qt 6.12 the Live TV add-on crashed VLC as it quit: GCC MinGW emulates thread_locals with a thread key made before the one of the C++ thread_local destructors, so Qt's thread cleanup read null; the add-on now makes that list's key first, when it loads, and is never unloaded; checked: quit 0xC0000005 every time before, exit 0 after); ✅ "Clear the play queue when its window is closed" (Settings > Interface > Playlist, off; the × of the queue's own window only, not keys or quitting; discussion #300; one Weblate string, 159,870 of 160,000); ✅ "In folders, a click selects and a double-click opens" (Settings > Library > Opening Files, off; VLC's ListSelectionModel: Ctrl toggles, Shift the range; the right-click menu's Play, Add to Queue, Stream and Convert take every selected file; discussion #300; one Weblate string, 159,943 of 160,000); ✅ a key held down acts once (F went in and out of fullscreen; every sender of the hotkeys passes the repeat flag to MainCtx::sendHotkey, which drops the repeats of the keys of switching actions; volume and seek keep theirs; checked on a build: F press + 3 repeats → fullscreen, again → window; Right + 5 repeats seeks 63 s); ✅ #309 the services from the Network page (a "Services ›" row at its end opens Discover's services; the sidebar keeps Network lit there)); ✅ a held Enter opens once (its repeats are dropped in the main window, a text field still takes them); ✅ the second subtitle's switch, disc menu, boss key and the subtitle sync marks act once when held (from a combined review of 0.9.6-0.9.8). Android (branch work/0.9.8-android): ✅ files/livetv out of the cloud backup and device transfer; ✅ Live TV sign-in and the subtitle services' keys not sent on to another host by a redirection; ✅ the subtitle beside the video read on a background thread, checked against the media still playing; ✅ the right-to-left copies of two subtitle files of one name kept apart, each written once (PR #35); ✅ subtitles read off the main thread: Remote Access upload/pick and the check of the files beside a video (PR #36). ✅ The theme watcher does not walk the window's elements while the window the user sees is minimized or in the tray (X11: the real window, not the offscreen one; macOS: the top window; Wayland reports no minimize). ✅ Live TV at quit (found by a second reviewer, checked here): no regular expression left in the add-on (a local guide's device-name check), a failed server request no longer leaves a dangling call for the quit to cancel, Stop() interrupts the logo lane too; the guide reading holds its lock only for the guide lists, not the cache sweeps; the queue card's compact rows load no hidden covers (their drag preview loads its own); checked on a build: quit exit 0 three times with Live TV loaded, queue card and drag, no QML warnings. ✅ Theme editor (second reviewer's mission M-1, reviewed here): Escape in the colour picker accepted at ShortcutOverride (plain Escape only, the editor's Escape not repeated); the focused field committed before Apply/Copy/Export; removing a property removes every declaration of it in every block of the selector, matched only where a declaration starts; theme and icon imports refuse non-regular files and read at most the limit + 1; the safe-mode preview uses a session-only flag, the guard trusted and armed on Apply only, restorePalette ends the preview; checked on a build: accent picker Escape → picker closed, colour back, Settings open; editor Escape → theme restored; no QML warnings. ✅ Live TV and subtitle security (second reviewer's missions M-2 and M-3, reviewed here): server logins (Tvheadend, HDHomeRun's LineupURL, curl Basic|Digest) sent only on the server's own origin, an http link of an https server's host upgraded; XMLTV guides capped (programmes, text lengths, names) and cut, not dropped, at the cap, logged without the URL; the WinHTTP reserve capped at 4 MiB; Range kept on a cross-origin redirect; subtitle hashing quits at once, superseded searches cancelled, stale credential checks ignored, release names without format characters and at most 120 UTF-8 bytes in file names; checked on a build: quit exit 0 three times, guides load from the index, the services section of Settings > Subtitles, no QML warnings. ✅ Leaks, start-up and updater (second reviewer's missions M-4 to M-6, reviewed here): the sync controls' and window-close connections bound to their receivers (J/K after a language change used a freed ExtendedDialog), the onboarding dialog released on close, the window frame's native event filter removed with it, Live TV's now/next cache bounded (evicted rows told, rows just fetched kept) and cleared on unload; start-up: ThemeEditor, ThemeStyler/picker/highlight and four popups loaded by URL on first use (type loading saved, QML load 44-54 ms → 27-39 ms), the theme guard told when no styler is made, DM Mono registered on first use; deferring the LiveSettings snapshot was dropped (under 1 ms saved, a save before it would restart every interface); the update helper checks every staged path like VLC and applies only what manifest.txt lists with its size (tested on a folder with a space and non-ASCII letters: whole stage applied; missing manifest, wrong size, a ..\ path → nothing applied; unsafe removals ignored), VLC checks the helper's publisher once it is signed; the macOS second codesign check before the swap was dropped (no time limit, the old VLC could start and be deleted); checked on a build: quit exit 0 six times, Shortcuts and the theme editor in DM Mono, element picking, no QML warnings. ✅ Updater, Settings and library (second reviewer's missions M-6 to M-8, reviewed here): the Windows helper starts VLC with lpApplicationName, refuses quotes and option-like resume paths, puts `--` before the resumed media (vlc_getopt ends options there on every platform), Linux relaunch waits at most 120 s; update requests get a whole-request deadline, 5 minutes for the releases list (a package install's list is 2.5 MB uncompressed); trustedUrl takes only /<repo>/releases/download/<tag>/<asset> (all 1,211 real asset URLs pass); Settings: the output device section follows a staged audio output, Reset all settings re-reads the sidebar, folders, Live TV and subtitle languages, "Show minor warnings" kept in redesign/verbose and applied at the interface's start unless -v/--verbose was given (verbose stays volatile in the core); library: the selection's bindings refresh on row changes and the Shift anchor follows its row (checked against 20,000 simulated moves), Folders' grid hands focus out on every edge, Down above a gap goes to the last card, Esc left to the main display, an empty grid is no Tab stop, Home's Favorites leaves the scroll Behavior off, three fades use NumberAnimation (QTBUG-151700), an album's collapse keeps the focus on its card; checked on a build: quit exit 0 three times, saved verbosity reloads the log (command line wins), Folders Down/Esc, no QML warnings.
- ✅ **0.9.7** (2026-12-11, an update release of the desktop apps; Android stays at 0.9.6, the Samsung TV app at 0.9.5): fixes as the issues bring them; #282 waits for its reporter; discussion #300 (a right click that goes through the play queue: seen on 2026-12-11 in a window 400 wide, where the queue lies open over the dimmed page. The dim layer took the left button only, so a right click on a dimmed card opened its menu over the queue, and a right click on the sidebar's strip, which stays above the dim layer, opened "Edit Sidebar…" over the queue as in the report's picture. Fixed: the dim layer takes every button and the strip's menus wait until the queue is closed; a right click on the queue itself never went through, 44 points tried. Its four ideas are in the roadmap). VideoLAN merged up to `901ca6ed24` (2026-12-10, 7 commits: five in VLC's own macOS interface, one line of VideoLAN's own CI file, and one line of the PSMF demuxer (the channel mask of 4-channel ATRAC3plus; this tree's own table of channel counts and its bounds check are untouched); 0 behind; the security check of each range: clean). Two contributions of @dsrsouza taken on 2026-12-11, each read for safety before it was fetched (both clean) and merged with its author's commit: #298, the publisher puts the five Linux packages of each architecture (.deb, .rpm, Flatpak, the two Live TV packages) into every release, each named and required in the checked list of the Linux build; #299, the update check of a copy from a package takes a release only when it has that copy's package by its full name (version and architecture), with a size and a release address of the project, and the Live TV package too when its plugin is installed (`util/redesign_linux_package.hpp`, with a unit test). On top, from their review: the notes keep "The app updates itself" and add one sentence for a copy from a package; a package of the Linux build that the publisher does not name stops the release; the links of the .deb and the .rpm follow `version` (no `full_only`, no step by hand); the release tag is looked at once more where it becomes the address that Download opens. Tried here: the publisher's Linux block on the real lists of 0.9.6 (16 files, 10 of them packages; a missing or an unknown package stops it) and the notes with and without packages. Found on the way and fixed, each seen on 0.9.6 first and gone in a build of the fix: the queue brought back from its own window while the sidebar lay open over a small window was laid over the sidebar; the time of the play bar went on being typed after a press on the video (a press anywhere else ends it now: a handler over the window that only watches, since one that accepts the press took the first click from every button); the length beside the seek bar went away while the time was typed (it copied the colour of the time label, transparent meanwhile); a press moved over a dimmed card beside the open queue picked that card up (the card's drag handler took the press over from the dim layer: the card got selected and the queue stayed open; the layer keeps the press now); and the same through the play bar of the library, in a window of any size: a press on the bar or on one of its buttons that moved past the drag distance picked up the card hidden under the bar, and the button's click was lost. Qt shows a press to the pointer handlers of the items under the one that took it, and a drag handler may take a press over from an item. The drag handlers of the cards, the rows, the artists and the queue items ask who holds the press when it comes (`MainCtx.pressHeldOutside`) and leave it alone when it is not theirs. Esc and the mouse's Back button in a small window with the queue or the wide sidebar open over the page went back in the dimmed page (the keys stayed with the page) and the panel stayed open: Esc closes the panel now, the panel takes the keyboard of the page (`panelOverPage` in MainDisplay.qml; from the page only, never from a dialog, the play bar's time field or the button that opened it, and the sidebar gives it back to the page), the play bar of the library hands Esc to the main display (its own action went straight to the history), and the mouse's Back and Forward buttons close the panel first. Not covered: the two-finger swipe of a touch screen (it cannot be run here), and Esc on a Network or Discover page once the arrow keys have walked the keyboard into the dimmed page (those pages have a cancel action of their own, VideoLAN's). "Next" of the header and the mouse's Forward button opened the current page again instead of the page left with "Back": `historyBack` kept `History.viewPath` itself, a list that follows the property (Qt reads a list property again at each access), so the path kept was that of the page gone back to. An id among the page's properties (a folder of the network, a playlist, an artist) was lost the same way: read in QML it stays tied to the page's property map, which `History.previous()` deletes. `historyBack` keeps copies: the path spread into an array, the properties through `History.viewPropValues()` (new, by value). Esc with the keyboard on the library itself: the library takes the keyboard when no item has it (#124) and when the queue hides, and its key handler sent a cancel key on as a hotkey, so Esc did nothing on a page with no items, on Network after Q closed the queue, and after a dialog closed, until Tab. `Keys.onPressed` of the main display runs `cancel()` for a cancel key no item took, when there is a panel to close or a page to go back to; a text field keeps its keys (Esc in the header's search field is not "back"). A cancel key that is a hotkey stays one (Alt+Left jumps back in the media; Esc leaves the video's fullscreen, when the library is shown fullscreen and when the video is fullscreen in a window of its own), and the repeats of a held key do nothing on the library itself (Esc held while a dialog closes does not go on to leave the page; once the page gone back to has the keyboard, a held key repeats as on any item, VideoLAN's navigation). The window's own fullscreen after a fullscreen video ended by itself: the key filter that lets Esc and F leave it stepped aside whenever the player's fullscreen flag was on, and that flag stays on when the video ends, so the first Esc only cleared the flag (seen: video fullscreen to its end, F11 in the library, Esc twice). The filter steps aside when the video holds the window fullscreen (`WindowStateHolder::holdsFullscreen`, new: with or without a picture, as between two videos or when F is pressed after a video ended) or when a video is fullscreen in a window of its own. A first version tested "a video is shown" in place of the holder and left the window stuck fullscreen after a video ended and F was pressed (Esc, F and F11 dead); the review caught it and a run confirmed it. F11 (`MainCtx::toggleInterfaceFullScreen`) in a fullscreen window now calls `exitFullscreen()`, which releases the video's hold when the VIDEO holder has the window (it tested "a video is embedded" before, false with no picture): F11, the title bar's exit button and a double click on the casting view (the picture is on the TV) leave a fullscreen that the video started; F11 did nothing there, with or without a picture. F11 acts once for a key held down (`autoRepeat: false` on its shortcut): its repeats went in and out of fullscreen. F11's shortcut takes the key before the fullscreen key filter, repeats included (the filter matches the keys bound to toggle-fullscreen and leave-fullscreen, F and Esc by default); the filter's own repeat guard only keeps a repeat of F or Esc, whose press went elsewhere, from leaving the window's own fullscreen.
- ✅ **0.9.6** (2026-12-10, a full release: the desktop apps with every package and Android 0.9.6; the Samsung TV app stays at 0.9.5): fixes as the issues bring them; #282 waits for its reporter.
  2026-12-10: #293 (openSUSE, .rpm 0.9.0, "Couldn't reach GitHub"): the bundled libcurl and GnuTLS are Ubuntu's
  and look for `/etc/ssl/certs/ca-certificates.crt`; openSUSE has `/etc/ssl/ca-bundle.pem` (libcurl answered 77,
  GnuTLS loaded 0 authorities; reproduced in a Tumbleweed container). `modules/misc/ca_bundle.h`
  (`vlc_redesign_ca_bundle`: the first readable of five known files), used by `http_request.cpp`
  (CURLOPT_CAINFO and CURLOPT_PROXY_CAINFO when libcurl's own file is missing) and `gnutls.c` (after a system
  trust that gave nothing); a CI step runs VLC over HTTPS in Fedora without Ubuntu's file. The updater: a copy
  from the .deb, the .rpm (a one-word `package-kind` file beside the program's folders, written by
  linux-packages.sh) or the Flatpak asks for the newest release that carries its package (among 60, not 15)
  and opens that release's page; the report says "Linux package". A release that carries this must be a full
  one (`publish-release.py --full`: .deb, .rpm, Flatpak). #296 (two applications from the AppImage in
  AppManager): VLC's own `share/applications`, `share/kde4` and `share/metainfo` leave the packed bundle (the
  tarball keeps them), with a gate before the packages are made and a check in linux-pkg-test.sh. #295
  (Android, the tracks panel on a phone in landscape): `VLCBottomSheetDialogFragment.applyAnchored` (400 dp or
  half a small screen, the status bar's inset out of the room above the button), `RdSubtitlesPanel` rows wrap
  (a name on two lines, 36 dp at least). Discussion #297: `redesign/volume-pinch` (Settings > Controls >
  Mouse, off): a PinchHandler on VolumeWidget; each control under the pointer tells MainCtx
  (`setVolumePinchOver`), and the place of a pinch is asked against them (`MainCtx.volumePinchAt`): the
  interface-scale pinch leaves a pinch on one of them alone (the place, not the hover alone: a touch can
  leave a hover set). Windows gives a trackpad's pinch as Ctrl + wheel: `MainCtx::wheelKeyAction` asks the
  same place for a wheel that has that key alone (Qt's Control: the Command key on macOS). Checked on Windows
  with Ctrl + wheel; not tried with a real trackpad.
  Shortcuts: the window's shortcuts and hotkeys stayed off until a restart after "Add subtitles to the
  library" was opened from the tracks panel (two popups each kept the switch and wrote it back, and closed
  out of order). `MainCtx::holdGlobalShortcuts(holder, hold)` lists who holds them off; the popups, the
  fork's own text fields (the library header's search, the library panel's search, the time field of the
  player bar) and the system file dialogs use it. A new popup or field must do the same, never keep and
  restore `useGlobalShortcuts` nor write it (VideoLAN's own SearchBox, SpinBoxExt and the network address
  field are holders too: nothing in QML writes the switch any more). A field that is hidden keeps the
  keyboard in Qt: the library panel's search is `enabled: visible`, when the time field's editing ends, the hidden
  field never keeps the bar's focus: it goes to the progress slider, or to the time label when an edit
  started with a key is ended with Enter or Escape (Space was typed into a hidden field; the field took the keyboard back with the window). The release check refuses a QML line that writes the switch (a merge of
  VideoLAN's master can bring one back). The tracks menu closes before that dialog opens. The icon-only header
  buttons of the library (New playlist, Playlist actions, Open media) show their text as a tooltip
  (`showText: false`).
  VideoLAN merged up to
  `13038e68ad` (2026-12-10, 93 commits since 0.9.5, 0 behind; the last one, of the evening, changes only the
  runner tag of VideoLAN's own macOS CI jobs). Its 17 commits that declare the Qt interface's
  types in their classes (QML_ELEMENT, QML_SINGLETON, `qmlRegisterTypesAndRevisions`) gave 13 conflicted
  files, all in modules/gui/qt: VideoLAN's registrations taken for its types, the fork's own types kept beside
  them (mainui.cpp, dialog_types.cpp, player_types.cpp); the toolbar editor's list of players is VideoLAN's
  `ControlbarProfileModel.availableModels`, which now tells QML when the language changes; the folders model
  is `MLFoldersModel` in QML (was `MLFolderModel`, six files of the fork). Checked with a list of every QML
  type name registered before and after the merge. ButtonExt.qml's tooltip `visible` is a bool always (a QML
  warning on the first change of the interface's size, VideoLAN's line). The fork's callers of VideoLAN's menu
  functions follow their new signatures (menus.cpp; the macOS menu bar in qt.cpp, compiled on macOS only).
  Two traps of this merge: VideoLAN's singletons (`Singleton<T>`, `QMLSingleton<T>` in util/singleton.hpp)
  have one non-recursive mutex per class, locked while the instance is created, asked for and destroyed: a
  class's constructor or destructor, and whatever they call, must never ask for its own instance (asking for
  another class's, as MainCtx's constructor does with THEMIM, is fine). The merge commit and the three after
  it do not compile alone: `git bisect skip` them.
  FLATPAK_ID is compared with `VLC_REDESIGN_FLATPAK_ID` (redesign_version.hpp) in the updater, About and the
  report; linux-packages.sh and linux-flatpak.sh read the id from there. VideoLAN's "Chapter %zu" (was
  "Chapter %ld") keeps its translations in the 110 catalogs; the Weblate catalogs exported against
  `9c0729b2db` (2189 texts, 72 languages complete).
- ✅ **0.9.5** (2026-12-07, an update release of every app: desktop, Android 0.9.5, Samsung TV 0.9.5): fixes as the issues bring them. #282 THIRD CAUSE (2026-12-07; the
  reporter wrote on 12-04 that it came back, with a recording: the mouse dead, the keyboard and the drawing
  alive, the seek bar's tool tip moving only when the application comes back): the interface's window was
  marked transparent for input by the first tool tip drawn inside it. ToolTipExt.qml marks a window that is
  not `intfMainWindow`, meant for a tool tip's own window; with the platform compositor (macOS; Windows only
  when started with QT_QUICK_BACKEND=software) `intfMainWindow` is the root window and the interface a child of it, and Qt's
  cocoa view passes every click and move of such a window on. Shown with the released file on Qt 6.8.3 in
  that window layout (the interface no longer takes the mouse), gone with the fix (only a window of the
  tool tip's own, by its type). Also: the compositor takes the mark off at a click that reached the root
  window and when the application comes back; the launch tests of the four platforms show a tool tip inside
  the interface (`VLC_REDESIGN_TEST_TOOLTIP`). Waiting: #282's reporter (two other macOS
  causes fixed in 0.9.4), #266 and discussion #280 for their authors; the Android release starts with
  VideoLAN's latest work merged (587 commits behind on 12-02) and brings PR #32.
- ✅ **0.9.4** (2026-12-02, published 19:58 local, tag v0.9.4 = 4d5bbd0fe4, PR #281 merged as 1eef4c2463, 17
  files; the in-app update 0.9.3 -> 0.9.4 checked on a Windows test copy: "Version 0.9.4 is available",
  Update now, 8 MB, Restart now, 502 files, reopened, About 0.9.4; replies on #282 (open, the reporter asked
  to confirm), #283 and #284 (closed), discussion #285, thanks on #277 and discussion #269; Welcome #7
  updated; an update release of the desktop apps): fixes as the issues bring them. 12-02 (owner: fix all, then one upload):
  #284 OpenDialog::fitHeight (the dialog resized by the change of its sizeHint when the advanced panel or the
  extra-media row shows; reproduced on Windows); #283 DialogsProvider::newWindow (startDetached of the program
  with --no-one-instance; macOS `open -n -a` the bundle; AppImage $APPIMAGE), ⋯ menu + Media menu +
  Ctrl+Shift+N, macos-smoke.sh 6b; #282 (macOS, not reproducible here: reporter chose the OpenGL output
  vout_macosx) CompositorPlatform::keepInterfaceAboveVideo + mac_platform::keepViewAbove (subviews sorted in
  place, logged when it acts). Discussion #285 (glass theme, speed control, auto-hide): answered with what
  exists (Auto-hide the controls: Always; Playback Speed in Customize Player); a glass theme only as a
  Settings option off by default, not built blind (owner 12-02). Discussion #280 awaits its author. VideoLAN merged up to `725c70cd13` (33 commits; conflict in
  channel_mixer/simple.c: ours kept, vlc_channel_mask adopted). po: "New Window" + "Ctrl + Shift + N"
  appended to the 72 catalogs (scratchpad po094.py), potgen, export: 2169 texts, 158,337 Weblate strings
  (limit 160,000: close). D#285: Settings > Interface > Window > Translucent sidebar
  (redesign/glass-sidebar, off; MainCtx.glassSidebar; SideNavigationPane background = AcrylicBackground when
  on and MainCtx.hasAcrylicSurface); its 2 texts in 72 languages (po094b.py): 2171 texts, 158,483 Weblate
  strings (1,517 left: about 21 more texts). REVIEWS (owner 12-02: every change reviewed on its own before
  it goes in): #284 fitHeight added the change twice (setMinimumSize resizes at
  once) and never shrank (the dialog's layout kept its hint: currentHint() calls advancedFrame->updateGeometry),
  destructor now subtracts the hint change, height bounded to the screen; #283 HAVE_DBUS is not defined for
  the Qt plugin (config_GetType("one-instance") instead), autoRepeat spawned copies (1.5 s guard + autoRepeat
  false), $APPIMAGE only under $APPDIR, working folder, the new window 32 px beside the first and its place
  not saved (MainCtx::otherCopyRuns from the recovery lock), macOS update refuses while another copy runs;
  #282 the z-order hypothesis is NOT reachable in Qt 6.8.3 and activeChanged does not fire on return:
  applicationStateChanged + checkInterfaceAfterReturn (debug line; info + requestUpdate when shown but not
  exposed 1 s later), likelier cause = vout "macosx" (NSOpenGLContext on the vout thread vs QMetalLayer's
  display lock): ASK the reporter (Automatic output; Space when stuck; QT_MTL_NO_TRANSACTION=1 --qt-verbose
  -vv; `sample <pid>`), issue stays open; glass: MainDisplay.qml reads sidebar.background.color (the Item
  now has it), useAcrylic honoured, row moved into Window and hidden on macOS, hint without "Needs Windows 11".
  macOS launch test 6b (first run): the second copy ended with 134, "uncaught exception of type
  std::exception": ModelRecoveryAgent threw (recovery file held by the first copy) and MainCtx's catch did not
  get it on macOS -> a State instead of the throw (the real cause of #283 there). Second reviews: the macOS
  update check had a literal backslash-n in place of a line continuation and could never fire (fixed, and the
  launch test now starts a copy from the app and expects apply to exit 6); #282 probe counts the update
  requests the interface gets after it was asked for one (exposed stays true in the suspected state); the new
  window placed with ScreenFit::fitted; Open Media: never lowered by the screen limit, moved up when it grows
  past the bottom; a launch-test note says whether a throw in the interface is caught in the macOS build.
  Windows build d6da8602aa8 checked: Open Media 497 -> 725 -> 760 -> 725 -> 497 px through the toggles,
  New Window 32 px beside the first, no QML warning, the row in Window, off. Third round (the reviews of the
  translations, the sidebar option and Android): 35 corrections in 21 catalogs (each catalog's own words,
  checked by count before written), the hint says "sidebar"; the option's row shows only where the window
  has the system's blurred backdrop; each further window takes its own step (a numbered lock file);
  an unpacked AppImage starts its unpacked program; the macOS update compares the running programs as
  files (-ef). TV (the living room set, the owner's leave): Country list opened with OK, 16 rows down with
  the remote, no thumb, OK picks; the debug app removed after. ROOT CAUSE of #283's crash (launch test's
  throw-and-catch on arm64: exit 134): configure turns -mbranch-protection=standard on for aarch64, every
  function's unwind info then carries DW_CFA_AARCH64_negate_ra_state (27,929 of 27,930 entries of the Qt
  plugin, read from the built dylib), which the unwinder of macOS refuses: no catch ever ran on Apple
  silicon. macos-build.sh now configures with --disable-branch-protection; the check is counted in the
  launch tests of all four platforms (Windows x64/ARM64 and Linux x86_64/aarch64 passed it on f1dcc1ba284).
  Round 4 (the reviews of the probe, the exceptions fix and the New Window follow-ups). #282 HAS A CAUSE
  CANDIDATE read in Qt 6.8.3's source: -[QNSView displayLayer:] returns early outside the main thread without
  giving back QMetalLayer.displayLock (taken in setNeedsDisplayInRect:); the Metal present handler then skips
  every frame (qrhimetal.mm) while input works. Upstream: qtbase ba6380cc446 (QTBUG-147933, 6.11/6.12 only).
  The report's vout (macosx.m) flushes its NSOpenGLContext on its own thread. Done here: the method wrapped
  (mac_integration.mm, Qt < 6.11) to give the lock back on the main thread; the probe now samples the lock
  from another thread and gives a stuck level back (two seconds held, nothing displayed, four times at most).
  The update: asked while other windows are open, it says "Close the other VLC windows first, then update."
  (it closed the window and changed nothing); the macOS script gives the closed window back when it finds a
  copy. Places per copy moved to MainCtx (per user, per installation; XDG_RUNTIME_DIR on Linux); the step
  per axis. Translucent sidebar SEEN in Windows Sandbox with the GPU on (light theme): active = the wallpaper
  blurred through the sidebar, inactive = the default look; the dark theme seen the same way. CONFIRMED on CI
  (f1dcc1ba284): "ok: an exception thrown in the interface is caught" on macOS arm64 and x86_64, Windows
  x64/ARM64 and Linux. Round 5: "Restart now" had no guard for other windows (it keeps the update ready and
  says so); the places' probe tries only files that exist. ANDROID stays 0.9.1 in this release: its tree is
  587 commits behind VideoLAN's (merge base 17fbcc953 of 11-26, a large batch landed since): PR #32 (the
  thumb, now asking the platform's own isFastScrollEnabled) waits for the next Android release, which
  starts with that merge. Round 6. #282 SECOND CAUSE, seen on CI (3676e3ad577, the run with --vout=macosx):
  the log stops at "looking for vout display module matching macosx" then "resized to 905x446" and nothing
  more: vout_Start holds display_lock across the output's Open (video_output.c), macosx.m and caopengllayer.m
  do dispatch_sync(main) there, and the Qt main thread was in vlc_window_ReportSize -> vout_ChangeDisplaySize
  waiting for that lock. VideoSurfaceProvider now tells the size from a one-thread pool on macOS (the main
  thread only notes the newest size; enable/disable take the mutex the report holds). The launch test's note
  samples the threads when the output does not open. The display lock fix compiled and ran on a Mac (wrap in
  place, lock found free, ps shows a folder named in Hebrew). Sidebar row: Windows 11 22H2+ has the backdrop
  whatever "Transparency effects" says, so the row and the look also ask for them and for the contrast theme.
  Update: a window that closes while others are open no longer starts the helper (it held the helper's lock
  and the last window's "Restart now" then reopened nothing); the "close the other windows" line clears by
  itself. PROVEN ON CI (86848c35cb8, arm64): with --vout=macosx the output's Open now returns every time (23 of
  23; it fails there for lack of OpenGL and the default output takes over) and the interface goes on: the
  deadlock is gone. NOT exercised on CI: the display lock's give-back. The made-up display outside the main
  thread ([layer displayIfNeeded] on a queue, the main thread held meanwhile) returns without -[QNSView
  displayLayer:] being called there (arm64 and x86_64: Qt's own warning 0, our count 0), so the two lock runs
  are notes; the wrapper is in place, harmless in every run, and equal to Qt 6.11.3's own change by reading.
  GitHub trouble met: "Failed to CreateArtifact: ENOTFOUND" (run cancelled and restarted) and macOS arm64 jobs
  "not acquired" (re-run the failed jobs once the run has ended). ✅ Android PR #32 (work/0.9.4, f51547b83):
  RdDropdown lists over 12 rows get ListView fast scroll in touch mode (D#269 parity; no search field on
  Android: the device's own language/country lead the list, a keyboard in a popup is clumsy with a remote);
  checked on Pixel 3a API 34. SignPath (12-01): production signing needs approval by hand in SignPath; after
  their review, submit without waiting and fetch later, one request for both architectures.
- ✅ **0.9.3** (2026-11-30, published 20:48 local, tag v0.9.3 = 78fdb76f09, PR #276 merged as 673d28f7ef, 17
  files; the in-app update 0.9.2 -> 0.9.3 checked on a Windows test copy: the banner "Update now · 2.6 MB",
  Restart now, vlc.exe 0.9.3; replies on #277 (closed) and discussion #269; Dependabot #274 and #275 closed by
  the merge; an update release of the desktop apps): ✅ #277 (1 px grey line left of the
  video, maximized, not in screenshots): VideoSurface::synchronize hands the compositors the item's rectangle
  on whole pixels (QRectF::toAlignedRect); the 10 px video inset was 12.5/17.5 px at 125/175 %, and the
  DirectComposition video visual on a hardware (MPO) plane lost the half pixel. ✅ the rows of a Settings page below the first screen made by an
  asynchronous Loader (PR #273: Subtitles 0.57 s -> 0.18 s, Audio 0.28 s -> none). ✅ Discussion #269 again:
  SettingsDropdown's bar is a ScrollBar to drag (a touchpad could not), and a `searchable` box (the TV
  catalog's filters over 12 choices) has a search field above its list. VideoLAN's master merged up to
  `e5aa327883` (29 commits, no conflict: channel mixer and aout filter bounds, MediaCodec AV1, Apple vout
  subpictures in PiP; our `waveform` visualizer entry in src/audio_output/filters.c kept).
- ✅ **0.9.2** (2026-11-30, published 03:29 local, tag v0.9.2 = eb5edafc7c, PR #271 merged as fafee7fc25, 17
  files; the in-app update 0.9.1 -> 0.9.2 checked on a Windows test copy: Check for updates, 3.1 MB, Restart
  now, 0.9.2 running; an update release of the desktop apps): the owner's "make sure nothing freezes the app": a probe pings the window
  every 50 ms (SendMessageTimeout) and takes the interface thread's stack in a stall. 0.9.1 with iptv-org's
  United States (1517 channels, 7 guides) and Pluto TV: an Update held the window 2.2 s (+0.4 + 0.4), the first
  add 1.6 s: QML JavaScript, every guide row making its cells again at each of the guides, all rows in one
  callback. Now: the rows' answers handed out about a frame at a time, the cells kept and changed in place, the
  rows wait 400 ms for the guides to settle; a download's progress shown four times a second at most. (The first
  build showed no shows at all: a repeating QML Timer of 0 ms never fires; the guide test now forbids one.)
  Update All closed the app, in 0.9.1 too: a crash in nettle_memxor3 on "vlc-h2-send" right after a TLS handshake
  (cdb), the TLS False Start race; gnutls.c without it, then 3 Update All under cdb and 2 without: no crash, no
  stall. Settings opened in 1.56 s (each option's plugin loaded to ask its list): the lists now come from a worker
  (0.39 s left, the dialog itself). Leaving the Network page: its media sources let go on a worker. Left for
  0.9.3: the first visit to the Subtitles (0.57 s) and Audio (0.28 s) pages of Settings.
- ✅ **0.9.1** (2026-11-29, published 19:45 local, PR #270 merged as e453e3fe42, tag v0.9.1 = 83d744bcea; the
  in-app update 0.9.0 -> 0.9.1 checked on a Windows test copy: 4.5 MB, restart, What's new 0.9.1; Android update
  checked on the emulator; Android PR #31 merged as 4cf1455997, tag v0.9.1; an update release, desktop PR #268
  before it): the Live TV catalog's
  filters as the design's dropdown (discussion #269: All, the user's own first, names in place of codes);
  VideoLAN's desktop master merged up to `c5d6cdb85e` (32 commits: their clock fix across pause, seek and play
  in place of our vlc_clock_main_now(), our rate points kept); VideoLAN's vlc-android master merged up to `17fbcc953` (44 commits, 0
  behind): their PlaylistManager split into a queue, a navigator, a loader, the persistence, the A-B repeat, the
  expander, the event handler and the playback controller, each of our 16 changes moved into the part it touches;
  then their Kotlin DSL build (our app id, version, media library, minSdk 21 in both convention plugins, signing,
  build host). 232 JVM tests pass (Robolectric/PowerMock ones can't start here, as before); the update check's
  test followed 0.9.0's releases-page rule. Desktop: 0 behind VideoLAN.
- ✅ **0.9.0** (2026-11-28, a full release of every app: desktop, Android, Samsung TV): fixes as the issues
  brought them. A bug hunt of
  11-27 (three read-only reviews: desktop Live TV, Android, Samsung; every finding checked by hand): a provider's
  #EXTVLCOPT:sout wrote a 22 MB file on 0.8.3 (proven; now "unsafe option ignored", no file), guide links from
  network paths, markup in guide texts, logos holding up zapping, the banner's "now", a reminder saved every
  30 s, Android 5/6 crash (contentLengthLong), Samsung waveform memory (900 MB for 44 min), hidden start,
  shared queue, subtitle links saved as a list. Desktop pages, player and Linux AppImage swept: no QML warning.
  Second round (casting, updater, online subtitles): device names quoted in the output chain (VLC 4 pasted them in),
  the firewall rule narrowed to the cast ports and the local subnet, signatures always required, the test server only
  in builds made for it, delta paths checked part by part, the helper never follows junctions, the release-name
  regex (minutes of CPU) replaced, Wikidata/service texts plain, no body on a cross-host 307, Windows device names.
  Then done too: a journal for the helper (a power cut mid-apply is undone; tested on a folder cut half way),
  a list of the staged files with their sizes (a stage missing one is never applied), the installer held open
  from its check to its start, the helper waiting for every VLC of the folder, the settings file private on
  macOS/Linux once subtitle credentials are in it, the cast padding past an hour of pause, GetPosition bounds,
  the start-up busy cursor (#266). Left: the signing certificate pinned by its hash once signing starts;
  VideoLAN's Android playlist rework (44 commits, conflicts with 21 of ours) for 0.9.1. Soak 20 min: +9.6 MB, GDI/USER flat.
- ✅ **0.8.9** (2026-11-27, published 08:18 local, PR #264 merged as 1b1e5f111b, tag v0.8.9 = 3c13874906; the
  in-app update 0.8.8 -> 0.8.9 checked on the Windows test copy: 5.6 MB, signed, restart, What's new 0.8.9): the twenty-two open pull requests of a contributor, merged together after three
  read-only reviews against the code of the day, every finding checked by hand; fixes on top for #245 (an hour
  at most, credentials end the wait), #219 (the filter under the playlist's lock), #190 (the design's scroll
  bar, right to left), #168 (a binding loop at start), #192 (the pointer still hides with pinned controls) and
  #261 (the palette at quit, the design tokens). Run on the merged build: the Windows media session (title,
  artist, album, Playing), quit during a 2× hold (2.1 s, no hang), Folders opened by mouse (no card lit), Home
  rows with no QML warning. The macOS update test on main checks the swap itself and reads the release three
  times.
- ✅ **0.8.8** (2026-11-26): the Android player on a phone held sideways blends its controls into the video (#213,
  the reporter's follow-up: two slimmer rows, a thin seek bar, a dark fade, shown before and after on the phone
  emulator). The macOS build updates an installed copy through the app itself (#117: the
  app's own updater, its helper and the restart, which a shell test could not show); VideoLAN's 562a3049df merged.
- ✅ **0.8.7** (2026-11-26): an update release of the desktop apps and the Android app (the Samsung TV app stays
  0.8.6). Six more pull requests of the same contributor (#249, #250, #252 to #255) read in full, three made to
  reuse texts already translated; the ten of 0.8.6 rebased by their author afterwards (seven the same change,
  three with a follow-up); the three drafts (#237, #245, #251) reviewed with what each needs. VideoLAN merged
  on both: the desktop to c584554672 (colour contexts across popups and windows; this interface's own dialogs
  kept), Android to 6f06739a8 (18 commits, libvlc 3.7.8; the media library stays 0.13.24-rd1, the same as
  their 0.13.25). Implemented ideas closed as resolved in Discussions (#45, #46, #124, #130, #132, #143).
- ✅ **0.8.6** (2026-11-26): an update release of every app. Ten more pull requests of the same contributor
  (#236, #238 to #244, #246, #247) read in full and read together by a reviewer; VideoLAN's 3d86ce421d merged (ten
  commits, their update button of the side pane: ours kept). Two more readers went over the Android app beyond
  the player and over the Samsung TV app as a whole: nine and ten faults, all fixed, the TV ones run in the local
  preview (17 checks, 7 of them passing on 0.8.4) and on the 2017 TV. Not merged: VideoLAN's 18 new Android
  commits, which need their newer player library and our media library built again on it (next).
- ✅ **0.8.5** (published 2026-11-26): an update release of the desktop apps and the Android app (the Samsung TV app stayed
  0.8.4). Before the release three readers went over the branch as a whole and over the Android player: five
  faults of the new floating Play Queue, five where two contributed changes met, and six in the Android
  player (four from 0.8.4's phone change, among them Customize Player's Landscape layout no longer shown on a
  phone held sideways), all fixed.
  Forty-four pull requests of the same contributor taken (#177 to #186, #193 to #203, #205, #206, #208, #209, #214
  to #216, #218, #220 to #234): each read in full, the fault looked for in 0.8.4, shown before and after where it
  can be seen, with our fixes on seven (#180, #184, #202, #206, #209, #228, #229). #204 closed (seven plural
  entries to translate again in 72 languages for one English word); #187 waits for its author's steps (its fault
  did not show on 0.8.3). The floating Play Queue redrawn as the design's queue card in a window of the main
  window's style (the owner's request; seen dark, light and right to left). Four new texts in 72 languages.
- ✅ **0.8.4** (published 2026-11-26, every app; #207, #211 and #213 fixed and closed). Before the release it
  read: update releases of fixes as the issues bring them. Waiting: nine more pull requests of the same
  contributor (#159 to #167: the queue's total length, hidden controls and the playback's ticks, old update files
  removed off the start, the waveform drawn once, local folders sorted on a worker, the TV guide with the
  keyboard, playback options kept in a saved playlist, the 2x hold as a temporary rate in the core, grid cards
  made ahead), each to be read in full first; the update card's lines filtered by platform as What's new does.
  - 2026-11-26, before the release: three new issues read. #207 (no sound from the AppImage on Fedora: the
    bundle's PipeWire library loaded before the system's) and #211 (a second window closed on Settings > Library:
    the folders model registered with a media library that is not there) fixed on the release branch; #213 (a
    more compact Android video player) in the roadmap's list. VideoLAN's 865394f5d5 merged (4 FLAC commits).
    Twenty-five more contributed pull requests (#177 to #187, #193 to #206) shown before and after: twenty-two
    taken for 0.8.5, three wait for a run.
  - 2026-11-25, on the release branch (our own work only): VideoLAN's 0741280a41 merged (14 commits, the
    interface's QML types registered at build time; the Makefile rules carried into the split build files, a build
    of the interface from nothing as CI does it); a review of 0.8.3's own changes and what it found: the update
    card's lines made by one tested function (a wrapped line whole, several systems named together), the macOS
    update helper asked to stop before it is ended (its step's tool ended, the image released, no partial copy);
    Android TV: Play all only where something plays, the played file's row focused again far down a list, the
    Network page's Favorites reached with Up, a folder row one stop; Samsung TV: Back leaves the "deleted or
    moved" box, only "not found" counts as deleted. Checked: unit tests, a tour of every page with the log (no new
    warning), 25 minutes of use (289 to 295 MB, handles and threads flat), the TV app with the remote's keys.
  - From 2026-11-25 a contributed pull request is taken only after the owner saw its before and after and chose
    it: nine ready ones (#159, #161 to #163, #165, #169 to #172) wait on a local branch with their previews;
    eight more are their author's drafts (#160, #164, #166 to #168, #173 to #175).
- 🟢 **0.8.3** published 2026-11-25 09:03 local, every app (tag v0.8.3 on 5968fea83c, PR #158 merged as 867fab712c;
  Android tag v0.8.3 on 0b9a6ffad, PR #24 merged as c79a94dba; Samsung TV app tag v0.8.3 in its repo, its zip added;
  19 files and the signed list, small updates 3.5 MB x64, 2.3 MB ARM64). Before publishing: CI green on every
  platform, pkg_scan 0 hits on the Windows zips, the APK installed over 0.8.2 on the phone, tablet (from 0.5.6) and
  TV emulators, the TV app's signed package installed on the test TV. After: a 0.8.2 portable copy updated itself
  to 0.8.3 (the card, the signed list checked, Restart now, What's new of 0.8.3). #145 closed, #117 answered and
  kept open until the next update goes through on the reporter's Mac, #143 and #132 answered.
  - A real phone (Galaxy S24 class, Android 17), with a debug build whose library held three test clips only:
    Folders (sort, eight choices readable, Play all with subfolders in order), a clip deleted on disk left both
    lists by itself. Found there: the Videos page drew about 125 frames a second at rest (0 on the other pages).
    The play button is anchored to the navigation, which it also dodges as a bottom inset edge; its bottom margin
    made the two disagree before every frame. Without the margin: 0 frames at rest on the phone, the emulator, the
    tablet and the TV; the button 2 px from where it was drawn. Frames at rest (`dumpsys gfxinfo`) is now a check
    of every page.
- 🟢 **0.8.3** (work/0.8.3, 2026-11-25): a full check of issues, PRs and Discussions on both repositories.
  - #117 (macOS update): the reporter's log showed the cause. VLC blocks SIGCHLD (and SIGTERM, SIGINT, SIGPIPE) in all
    its threads (bin/darwinvlc.m), and Qt learns of a child process's end on macOS only from SIGCHLD, so
    QProcess never saw the helper end ("ended with -1 after 362 s"). The child also inherited the blocked SIGTERM, so
    the helper could not stop the watcher of a step that had ended and every step waited out its 120 s. The same
    cause made the waveform always stop at its 60 s watchdog and the plugin cache's generator never finish on macOS.
    Fix: one thread of the Qt interface takes SIGCHLD (qt.cpp HearChildEnds); the update's helper runs through
    vlc_spawn() + waitpid(). The CI never saw it: the smoke and update tests run the helper from a shell; the
    update test now also runs it with VLC's blocked signals (3c).
  - #145 (mute stuck, Windows): PR #147 by a contributor, with ten more of theirs (#148-#157: TV guide resize and
    refresh, channel-number search, latest channel wins, library delete target, network-share breadcrumbs, Resync,
    audio device choice kept and same-name devices, lyrics read off the GUI thread). Each read in full before merging:
    no links, no hidden characters, file deletion now checked against the media's id and path; CI green on each.
  - Cross-device: the eleven are desktop code shared by Windows, Linux and macOS. Android and the Samsung TV app
    have none of these faults: their Live TV tunes at once (no server reply to race), their guides load whole,
    Android reads .lrc on Dispatchers.IO, the TV app lists them asynchronously; mute, output devices, UNC paths and
    Resync have no counterpart there.
  - VLC upstream merged (22 commits, to d3f8b7afff): new FadingEdgeMask/RoundedCornerMask/BackdropBlendItem
    carried into our split build lists; our side bar and corner rounding (right to left) kept; upstream's own
    Chromecast fix taken in place of ours.
  - #117 proved on the CI's Macs (macOS 15 and 26): the helper started with VLC's blocked signals ends with
    "unpack: no answer after 25 s" (exit 7, the reporter's error); with them cleared it stages the update in 6 s.
    The launch tests of both Macs: 0 failures.
  - The earlier issues on every device (owner's rule, 11-23):

    | | Windows | Linux | macOS | Android phone | Android TV | Samsung TV |
    |---|---|---|---|---|---|---|
    | #138 Repeat/Shuffle at once | fixed 0.8.2, tested | same code, tested (AppImage, both ways) | fixed 0.8.2 (CI) | not affected, tested on the emulator both ways | same code as the phone | not affected, 2 tests |
    | #139 Folders in the player's panel | fixed 0.8.2 | same code | same code | no such panel | no such panel | its Videos/Music are folder views |
    | #135 queue into a playlist | 0.8.1 | same code | same code | had it | had it | added 0.8.3 |
    | a deleted file | 0.8.1 | same code | same code | 0.8.1 | same code as the phone | added 0.8.3 |
    | #132 sort, Play all | had it | had it | had it | 0.8.1 | sort had it; Play all added 0.8.3 | had it |
    | #143 scroll bar | 0.8.3 | same code | same code | touch | remote | remote |

  - Android TV, found while checking #132 there with the remote's keys only (0.8.3): in a folder list (several
    columns) Right never left the first column (the row's layout sent Right to its ban button, gone outside
    the storage browser, and the focus search came back to the row); the TV menu called the activity's
    onOptionsItemSelected alone, so an item the page answers did nothing (Play all, Add to / Remove from
    favorites); back from the player the focus went to the window's menu. All three fixed and walked again.
    The TV code of a page follows Settings.showTvUi (the TV interface), not AndroidDevices.isTv (the device).
  - Weblate: a Swedish volunteer's four example addresses pointed at a registered site (exempel.se): put back to
    the reserved example.com with a note for them, the same for Brazilian Portuguese; Slovak's Artists merged.
- 🟢 **0.8.2** published 2026-11-23 20:41 local (tag v0.8.2 on 1d886664c5, PR #140 merged as 938f251085; Android tag
  v0.8.2 on acfafce16, PR #23 merged as 1ec16ea8a6; Samsung TV app tag v0.8.2 00c9cfb in its repo, its zip added; 21
  files, small updates 1.2 MB x64, 0.9 MB ARM64). Before publishing: CI green on every platform (the Intel Mac's
  title-bar check waits for its line now; GitHub stopped one Apple Silicon job, run again), VideoLAN master merged
  (5589a060d4), pkg_scan 0 hits on the 4 zips, the release zip passes t138.py, the APK updated 0.8.1 in place, the TV
  runs 0.8.2. After: a 0.8.1 copy updated itself to 0.8.2 (About: 0.8.2, Also on every platform 0.8.2). #138, #139
  closed; #117 asked to try the first update from the zip (0.8.1 -> 0.8.2).
- 🟢 **0.8.2** (2026-11-23, an update release of every app, the Samsung TV app joining from 0.8.0): Android (work/0.8.2, 215822d3c): dialog lists
  and messages were Material's 60 % of the text colour, grey on the light panel #ABABAA (2.8:1): now the text
  colour itself (#2E2E2E, 5.9:1) as the desktop's dialogs, light and dark (checked on the emulator, sort dialog).
  Samsung TV (vlc-redesign-tizen 7da3532): the library now gives the player the song's cover from the TV's media
  database (thumbnailURIs: the embedded cover the TV extracts), the backdrop dimmed by the desktop's rule (4.5:1
  for white on the cover's bright parts, 90th of 12x12) and the title grey/near white/dark by 3:1. On the test TV
  (TV muted, then restored): bright 0.355, backdrop kept 0.741, title #EAEAEA; the PC preview gives the same.
  #138 (repeat one -> all still repeated once): VLC's core changed repeat/order without updating the media the
  player had queued next (vlc_playlist_UpdateNextMedia); now it does; same in VideoLAN master. qa/audit080/t138.py
  (two 5 s tones, rc "repeat off/loop on"): 0.8.1 Tone B at 10.4 s (A again), fix 5.4 s; all -> one: 0.8.1 B,
  fix A again. #139: the player's panel (CompactLibrary) had a fixed section list without Folders (0.7.4 put it in
  the sidebar only): a Folders section = the library's folders through the panel's LocalFolderModel (roots, as
  FolderDisplay), browsed with "Folders > Videos" crumbs, open-in-library -> ["folders"]; checked on Windows.
  The macOS check (owner 11-23 "super check the macOS version, every line"): the #138 user's log (1,851 lines,
  0.8.0, macOS 26, M4): 1,561 "stale plugins cache" (4 of 9 starts, all 390 plugins; our 0.2.4 change re-saved
  the cache into the signed .app = a broken seal). The cause: macos-build.sh filled the dmg with cp -R (new
  dates for every file), so every install from the dmg was stale once (CI's first, unlogged start re-saved it;
  PR #140's first run, without the re-save, was stale at all 7 starts). Now: the dmg made with ditto, a plugin
  in a Mac app checked by its size (it changes only with the whole app, cache included), the cache never
  written into the app; the smoke test keeps cp -R on purpose and fails on any stale line), 229 auhal errors (stream listeners added again at each device rebuild:
  upstream's "TODO: only register once"; nameless private devices asked their name), the OpenGL 3 probe failing
  at every start on every Mac (CI arm64/x86_64 too) before Metal: Metal first on macOS now. Every macOS-only
  line read (mac_integration.mm, macos_titlebar, open documents, updater, Info.plist, 20 files' blocks): no other
  fault. CI shots: the light library bar = the frosted effect, as on Windows (the idle seek track unseen on both).
- 🟢 **0.8.1** published 2026-11-23 07:37 local (tag v0.8.1 on 6bc0fa4f1b, PR #136 merged as 759fc8273f; Android
  tag v0.8.1 on 0569e02986, PR #22 merged as ca1e2b1efd, APK versionCode 13108010; 20 files, small updates 5.2 MB
  x64, 4.2 MB ARM64, the macOS .app.zip for the first time). Before publishing: pkg_scan 0 hits on the Windows
  zips and both .app.zip, the release zip played, the signed APK updated 0.8.0 in place (What's new 0.8.1). After:
  a 0.8.0 portable copy found 0.8.1 in About, took the small update and restarted as 0.8.1 (Also on: 0.8.1, Samsung
  0.8.0). macOS CI: both builds staged and swapped the app from the dmg and from the .app.zip. #135 closed; #117
  open until its reporter's next update comes through the zip; #132 answered. No Discussions post (owner rule).
- 🟢 **0.8.1** (2026-11-23, an update release; the Samsung TV app stays 0.8.0, follows: 0.8.1): the first fixes after 0.8.0; the Samsung TV app's 0.8.0 (the guide's day) after
  its run on the test TV. The in-app What's new of 0.8.0 listed "The release check reads the Discussions" (a tooling
  line of the changelog's Added): moved to Technical.
  Owner 11-23: a deleted file stayed in the queue and the history and failed at each play ("please be smarter"):
  desktop and Android drop it and say it was deleted or moved (in work). Discussion #132's author asks next for
  sorting (A-Z, newly added, date modified, both ways) in the Video and Music tabs and Play all of a folder
  (with or without its subfolders): Android 0.8.1.
  Done 11-23 (emulator): Folders has Play all, an Include subfolders switch (remembered per Videos/Music) and
  Sort by (name, recently added, modified, length, both ways; folders follow Z-A); every library tab's menu has
  Sort by… (opens Display settings, where the order is). Play all in Series: off = Trailer only, on = Trailer then
  Episode 1. Issue #135 (11-23): the queue's right-click menu has Add queue to playlist (the whole queue, beside
  Save Play Queue to File) and Add to playlist (the selection); checked on Windows: playlist "Queue test" holds
  both songs in queue order. #117 (11-23): the 0.7.5+ log says the image's attach never answered (362 s), no
  permission dialog seen: the next macOS update moves to a zip (no disk image to open).
- 🟢 **0.8.0** published 2026-11-23 03:33 local (tag v0.8.0 on 607148c6b2, PR #133 merged as 1511d02400; Android
  tag v0.8.0 on 8c010b4a4, PR #21 merged as 6900beb076; small updates 2.7 MB x64, 2.0 MB ARM64; 26 files,
  the list signed). Before publishing: CI's AppImage in a container with openbox and real input (full screen:
  minimize, the lit Exit Fullscreen, close; Exit Fullscreen works), the release zip played with About 0.8.0,
  the signed APK updated 0.7.5 in place on the emulator, pkg_scan 0 hits on both zips (the APK's 3 are parts of
  longer words in its channel lists and a German text). The macOS x86_64 job failed once on a GNU mirror's expired certificate (m4's tarball),
  passed when run again.
- 🟢 **0.8.0** (2026-11-23, a full release; the Samsung TV app follows): the full check (owner 11-22: "fully scan every app … every function, option, button, key, window,
  tab … no memory leak and no lags"; "every resolution of videos from 3gp to 8K to 120fps to 240fps"; the
  README's gifs in higher quality; the wiki; the git of the project). Done so far: Windows tours of every page,
  dialog, menu and the 14 Settings pages with the log on (clean after 0.7.8's fixes); the Network page's folder
  click threw (fixed); qmllint over our 323 changed QML files (40 findings, all of the VideoLAN kind: typed
  bindings, var callbacks, a required pair upstream also leaves); compiler warnings of the Qt module (15, none
  ours); 524 wiki links and anchors (none broken); Linux tour in a container with real input (clean). GitHub:
  45 merged branches deleted on the desktop repository and 19 on Android's (main, Weblate's and the open PR
  stay). Edge clips made (qa\matrix-hi: 3GP H.263/AMR and MPEG-4, 64x48, 853x479, 2560x1080, 1080p120,
  720p240, HEVC 1080p240 and 4K120, DCI 4K, H.264/HEVC/VP9 8K, AV1 4K60, vertical 1080x1920 60).
  Keys (qa\audit080\keytest.py: 64 keys, modifiers in the test window's own key state, rc state + shots):
  seeks (arrows, Shift/Alt/Ctrl), volume (Up/Down, Ctrl+Up/Down: 1.00 -> 1.15 -> 1.05, the bar's slider
  follows), mute, rate, B audio and V/Shift+V/Alt+V subtitle cycles, E frames, Shift+S snapshot, A/C/Z/O/D,
  Q, L, F, I, Esc, Ctrl+H, S then Space: all work. Memory: 25 min, ~375 media changes (memsoak on its own rc
  port): private 290 MB after warm-up, 297 -> 300 MB over the last 9 min; handles, threads, GDI, USER flat.
  Playback: the 35 formats of qa\matrix and the 15 edge clips all play (hardware decoding where the GPU has
  it; H.264 8K falls back to software by itself); 120 fps on the 165 Hz screen: 0 late pictures (the late ones
  of the hidden desktop come from its missing vsync); 240 fps drops what the screen can't show.
  Android TV (atvreal emulator, remote keys, every Settings page): after OK on an accent colour, the theme,
  the layout's side, the size or the contrast the window is drawn again and the focus started over at the top
  (fixed: it comes back to that row's choice); the keyboard shortcuts list took 37 stops of plain text (now one
  stop that scrolls); its Hebrew showed two "long forward jump" rows. A scan of every catalog for opposite
  texts translated the same (backwards/forward, up/down, left/right, min/max) found 21 more in 12 desktop
  languages and 2 in Vietnamese on Android: fixed (Bodo and Maithili left for a speaker).
  Found while recording the README clips on 0.8.0 (hidden desktop, PrintWindow): a freeze of 0.5 to 4.6 s about
  20 s after a video starts (the cast search's UPnP module closed on the interface's thread: closed on a thread of
  its own now, desktop and Android; measured 0.46-0.89 s before, 0.00 s after, by WM_NULL pings); the first
  subtitle line after a track switch was lost (an external subtitle file is read ahead of playback by the caching,
  and lines read while its track was off were dropped: the file is read again from what plays, src/input/input.c);
  the player's own messages grew with the subtitle size ("Subtitle position" at 325 % covered the picture);
  the player panel's breadcrumb pushed its buttons out, its menus opened at the mouse pointer; the interface
  languages were in VideoLAN's order (now by name, as Android). Discussion #130: Play all and Shuffle on Tracks.
  Owner's reports 11-22: full screen had no minimize, exit full screen or close at the top (the window buttons
  show there now, Exit Fullscreen lit in place of Maximize; and with the bar hidden Windows still answered
  HTCLOSE where Close had been: a button keeps its hit-test rectangle only while it shows; checked with a real
  mouse in Windows Sandbox); the grey band round the window in their screenshots is the invisible resize border
  as a whole-window capture draws it (transparent on the screen, measured; the 1 px line is the Windows 11
  border). Found while recording the Live TV clips: after Update the guide stayed on "No guide" until the tab
  was left (the rows listened for guideRevisionChanged, a signal that does not exist: guideChanged), and from
  23:15 the guide's day read "Tomorrow" over tonight's shows (desktop and Android). The ten README clips were
  recorded again on 0.8.0 as WebP 960 px 20 fps + 1080p MP4 (films-080); the subtitle-size one again from 100 %
  (the first take still showed the old big messages).
  Later the same night: VideoLAN's master merged to 391a3bf873 (libsmb2 7.0.0; the local Docker build has no
  libsmb2, CI's prebuilt contribs do, x64 and ARM64 archives checked) and vlc-android's to 2066508dd (Remote Access
  0.28.0; build.gradle kept the redesign's versionName); po/vlc.pot's references; Android 0.8.0 (version, What's
  new; on the phone emulator at 23:37 in landscape the guide read Today, the Folders tab worked, no crash); the
  Samsung app's guide had the same day bug (fixed, L.labelTime tested, 0.8.0 version; its run on the test TV waits for
  the daytime). A logged tour of every page, dialog and player panel (qa/audit080/logtour.py): no QML warning.
  Found while recording the wiki clips: Cancel in Effects set every crop value again, "Crop: Default" over the
  picture (fixed: only what changed; checked with real input in Windows Sandbox, a 120 px crop restored). Six wiki
  clips and the README's Android one recorded again on 0.8.0. Release check 59/59, preflight clean (desktop and
  Android); its binary rule no longer takes three random letters in a WebP for a download site.
- 🟢 **0.7.8** published 2026-11-22 12:10 local (tag v0.7.8 on bbe431cfb2, PR #129 merged as 305d49a7ec; small
  updates 1.9 MB x64, 1.1 MB ARM64); a 0.7.7 copy took it from the app (What's new 0.7.8).
- 🟢 **0.7.8** (2026-11-22, an update release of the desktop; Android stays 0.7.5, Samsung 0.6.8, both
  `follows: 0.7.8`). Checked on PR #129's build: the queue panel's edge at the same place empty and with an
  item, the player's queue "1 item - 51 sec", the library panel's Home without "0 items" or "Nothing here
  yet.", no warning at all in the log of a tour ending in Stop. The queue panel's edge moved about 15 px as the queue emptied or filled
  (owner 11-22: "you choose"): its minimum width followed the count of now ("No items", "1 item") and the empty
  state, which a hidden Column measures as 0; now the widest count and the empty state's words, whether shown or
  not. Checked, not a fault: the Android update check reads the ten newest releases and takes the newest with
  an APK since 0.6.6 (a stale local branch, feature/stability-3 from 11-02, made it look like the latest only);
  that branch holds nothing main lacks (its commits are on main, rewritten by the 11-11 cleanup).
  Bug hunt (owner 11-22: "search for more bugs … speed … nothing missing"), a tour of every page, dialog
  and player panel with the log on: the queue's total read "1 item - -1 ms" (an item's length read after
  it was added never reached the total, a removal then subtracted it: recomputed, durationChanged);
  Home in the player's library panel said "Nothing here yet." and "0 items" over the history it shows;
  after Stop, PageLoader.qml:107 threw on "initialIndex" a leaving view had written into Home's saved
  state, and the rest of the load (name, focus) never ran: the stray property is dropped. Left: Qt's own
  "ShaderEffect: Texture t1" warning at the start (no t1 in our shaders). Speed, 0.7.5 against 0.7.7,
  three runs: first frame 0.64 s / 0.58 s; idle 0-0.2 % of a core, 206 MB both (the bar shown costs nothing).
- 🟢 **0.7.7** published 2026-11-22 06:02 local (17 files; tag v0.7.7 on 01e892834e, PR #127 merged as
  788cfa002d; small updates 0.6 MB x64, 1.2 MB ARM64). After publishing: the copy that had taken 0.7.6 from
  the app took 0.7.7 the same way (About › Check for updates, Update now, Restart now; What's new 0.7.7). A CI
  build of 0.7.6 refuses the small update ("a file was changed since it was installed"): only the released
  package is patched, as designed.
- 🟢 **0.7.7** (2026-11-22, an update release of the desktop; Android stays 0.7.5, Samsung 0.6.8, both
  `follows: 0.7.7`): Escape closes the welcome dialog again. A regression of 0.7.6, seen in the in-app update check right after
  publishing: Escape no longer closed the welcome dialog (Onboarding, a Popup that opens at the start): the load
  of MainDisplay gave the library the keyboard unconditionally, after the dialog had it. Now it calls the same
  check as the watcher (only when no item has the keyboard). Checked on PR #127's build: a fresh profile, the
  welcome dialog, Escape closes it (the 0.7.6 build, same steps: it stays); What's new closes with Escape, then
  Q opens the queue, S stops, Space plays again. Left for 0.7.8: the
  queue panel's edge that moved about 15 px between an empty queue and one with items.
- 🟢 **0.7.6** published 2026-11-22 04:12 local (17 files; tag v0.7.6 on 529936f36e, PR #126 merged as
  d102ac20c9; small updates 2.9 MB x64, 1.8 MB ARM64). After publishing: a 0.7.5 copy took the update from
  About › Check for updates and restarted on 0.7.6; discussion #124 answered.
- 🟢 **0.7.6** (2026-11-22): an update release of the desktop (Windows, ARM64, Linux, macOS; Android stays 0.7.5
  and the Samsung TV app 0.6.8, both `follows: 0.7.6`): #124 (PR #125) and the blurred cover art with the software
  renderer (17421a5673: the merge of VideoLAN's volume slider left ArtworkBlur without its break). VideoLAN merged up to `5c415c4ef8` (2026-11-21, 26 commits: Qt use-after-free fixes,
  VA-API, Lua extensions, ggml and nfs, macOS carousels, araw; their Windows installer writes the install folder in
  quotes, which our installer and updater already do). Open: the cause of #117 on the reporter's Mac (asked: where the app is installed, and what
  Privacy & Security › Files and Folders › Removable Volumes reads for it); if it is that permission, the
  update is taken from a .zip of the app in place of a mounted image. The 13 Android languages with almost no
  texts of the redesign are left to volunteers; the songs an older Android version listed as videos are not
  read again yet (desktop only).
- 🟡 **#117, the cause looked for** (owner 11-18: "what can we do about the issue 117? its not bug in our
  code?"). Ours, fixed in 0.7.5: 0.7.2 waited ten minutes for its helper and then said "damaged". Not known:
  the step that never ended on the reporter's Mac (their log has no line of the update). A probe on the macOS
  runners (branch probe/117-from-app, run 44398749801, removed after it) started the installed 0.7.5's helper
  from a stand-in application, signed ad hoc and opened by LaunchServices: staged in 7 to 8 s on macOS 15.8 and
  26.7, as from the shell. It could not decide about macOS's permission for the image: the runners have System
  Integrity Protection off, and macOS asked nothing even for Desktop, Documents and Downloads (no such request
  in TCC's log), so no test on these runners can show a permission question. A developer's report says a
  mounted disk image opened without the Removable Volumes question (weak evidence against that cause). The
  reporter was asked on 11-18 to run the helper by hand under `sh -x`, which names the step. Their trace (11-20):
  every step ended in seconds from Terminal (attach, copy to /Applications, quarantine, signature, bundle id,
  detach), with the 0.7.4-or-older helper, so their installed app is still the old one. The steps work on
  their Mac; only the app as the parent holds one: a permission macOS asks of the app and not of Terminal, or
  security software. Asked 11-20 (issuecomment-7034676442): install 0.7.5 from the image, Save a log, update to
  0.7.6 from the app; the Files and Folders switches; a management profile or endpoint security. The update
  from a .zip still waits for the step's name. The issue was closed by the owner's account 11-20 04:10 UTC,
  before the trace came.
- 🟢 **0.7.5** published 2026-11-18 19:54 local (16 files; tag v0.7.5 on 25e10a2006, PR #118 merged as
  a1faa91962; Android tag v0.7.5 = ce28ccacd1, PR #20 merged as 8712d40664, APK 13107050). After publishing: a
  copy of 0.7.4 took the small update from GitHub and opened on 0.7.5 (About: every program 0.7.5, Samsung TV
  0.6.8); the "macOS update" workflow updated an installed 0.7.2 to the published 0.7.5 with its own, old
  helper; the package scan 0 in both Windows zips; #117 answered and left open (its cause is not known). The
  release notes' Translations item shortened to one headline, the changelog's with it. CI: the macOS arm64
  build was cancelled twice before it started (no runner free on GitHub's side), the third run built.
- 🟢 **0.7.5**, owner 11-18: "release". Before it: **#117** (@xITmasterx, macOS 26.6, 0.7.2): Check for updates
  downloads, stays on "Preparing the update", then "The update is damaged." The app runs
  `vlc-redesign-update.sh stage` (the image attached, its app copied next to the running one, its signature
  checked) and waits ten minutes; every failure but two reads "damaged", and the helper's own words are thrown
  away. The launch test stages an update on macOS 15 only, in a temporary folder: the "macOS update" workflow now
  installs a release in /Applications and updates it with its own helper on macOS 15 and 26, each step timed.
  VideoLAN merged up to `c48b46e97f` (16 commits, their native macOS interface and three small fixes).
  What the workflow showed: on the CI Macs (macOS 15 and 26.7) the released helper updates 0.7.2 to 0.7.4 in ten
  seconds, each step succeeding. So a step was blocked by something of the reporter's Mac (not known from here:
  no Mac to try on, and the CI Macs do not ask what a user's Mac may ask), the app waited its ten minutes, and
  "damaged" was the name of every such end. Fixed what is certain: the helper gives each step two minutes and a
  code of its own (7 no answer, 8 the image open with no application to read), keeps the tools' own words; the
  app closes the helper's input, logs what it said, keeps "damaged" for a broken signature, and for the rest
  says "The update couldn't be prepared on this Mac. Download it from the release page." (72 languages) and
  offers the download. Checks written first and seen failing: an image that never opens (exit 4 after 120 s
  before; exit 7 after 6 s now), one whose application can't be read, one that can't be opened; all pass on
  macOS 15 and 26, with the real update staged and swapped in. A copy of 0.7.4 or older still has the old helper:
  where it is blocked, the update to 0.7.5 is done once from the disk image; the next log names the step.
  Looked for the cause once more before the upload: macOS calls a mounted disk image "Removable, External"
  (diskutil), the kind of volume an app may be asked about or refused; a probe on the CI Macs with those
  permissions reset (tccutil) read the image all the same, a protected folder too, so nothing is proved there.
  Taken from it: the first reading of the image is a step with its limit too (it was the shell's own, with
  none), the shell's "Terminated: 15" for each ended watcher no longer reaches the app's log, and a failure is
  an error in the log (the log of a report keeps errors only: a warning would not have been in it).
  Windows: built after the merge, About 0.7.5, Folders, an .mkv and a song played, no QML warning.
- 🟢 **0.7.5** (2026-11-18): an update release (Windows, ARM64, Linux, macOS, Android; the Samsung TV app
  stays 0.6.8, `follows: 0.7.5`). Owner 11-17: translations and everything checked before a release, one update for all
  of it. Done so far: Weblate's Swedish (#114) merged; the 19 complete languages at 100 % (three texts each) and
  pt_PT's wrong "Discover network shares" fixed; weblate-sync.py keeps Weblate's header (the volunteer's name).
  Then, once approved: the 53 languages at 98 % completed (40 texts each, 2,100 entries in each catalog's own
  words, checked for %1/<b>/the five "|" choices/the URL before writing): all 72 Weblate languages at 100 %;
  msgfmt -c on every catalog; po_safety: 4,336 entries, the only flags Khmer's zero-width spaces (VideoLAN's km.po
  has 34,780).
  Android (left to my judgement; vlc-redesign-android work/0.7.5, 5ced18af6): 41 more languages
  complete, 61 in all have every one of the redesign's 1,005 texts (the 1,327 that come from VLC for Android keep
  VideoLAN's translations: none of the 61 has them all, 37 lack over a hundred, Afrikaans nearly all; seen in the
  signed build in Welsh, where four texts of the Playback page are VLC's and English. The What's new card and the
  release texts said "fully translated" and "complete": reworded before the release). 189-192 texts per language came word for word from
  the desktop catalogs (%N turned into %1$s/%s/%d, escaped for Android), 60 were written per language in the
  plural forms its file uses. The app builds (aapt2), its unit tests pass, and on the emulator the new build in
  Danish shows them (Settings, Playback). Left to volunteers: 13 languages with almost nothing (am, ast, br, co,
  fo, kab, lo, my, sc, sw, tt, uz; en-GB reads English).
- 🟢 **0.7.4** published 2026-11-17 15:59 local (16 files; tag v0.7.4 on 8905c5b527, PR #115 merged as
  f92832d2b0; Android tag v0.7.4 = bd399e20b, PR #19 merged as 8079cd79ac, APK 13107040). After publishing: a copy
  of 0.7.3 took the small update from GitHub and opened on 0.7.4 (About: every program 0.7.4, Samsung TV 0.6.8;
  the Folders row there); the package scan 0 in both Windows zips; #111 and #112 answered and closed. CI: macOS
  Intel's disk image upload failed once on GitHub's side (ENOTFOUND), the job run again.
- 🟢 **0.7.4** (2026-11-17): an update release of #111 and #112, both from @xITmasterx (Windows, ARM64, Linux,
  macOS, Android; the Samsung TV app stays 0.6.8, `follows: 0.7.4`).
  - 🟢 **#112, Folders** (built and tried on Windows): a Folders row in the sidebar after Music opens the library's
    folders (FolderDisplay without a folder, LocalFolderModel `roots`); each opens its folder page, as the design's
    Videos page does ("Shows", "The Wand", "S01"). Tried: the empty page ("The library has no folders yet"), Add
    folder to library from its menu (the page fills at once), a folder and its subfolder ("Folders ▸ media ▸
    shows", the first part back to Folders), list view, the light theme; no QML warning. The Android app already
    walks folders: its Network tab lists the device's storage folder by folder.
  - 🟢 **#111, Home's lists** (built and tried): room under each section's title in list view, songs with their
    own covers (VLCThumbnail.artwork as the folder page), "--:--" for a length not read yet, a video over the
    pictures of the video lists (the note stood there).
  - 🟢 **#111, songs under New Videos** (built and tried): songs indexed before 0.6.2 (#81) stayed videos, the
    library reads a file again only when it changes. Once, each video whose file is a song's kind has its type set
    to Unknown and back: the library then reads it again (Media::setType queues a refresh) and gives it the type
    of its tracks. Tried as users meet it: a library indexed by 0.6.0 (videotrack.m4a a video), the copy updated
    to this build: the song became a song (album track, its album), the real video stayed. Trap: a database edited
    by hand into "a video with an album" makes the library's asserts stop the app (a state no version makes).
    Android: tried with forceRescan on the emulator: forceRescan keeps every media's type, the song stayed a
    video, so not shipped; Android needs a change in its own media library build (a refresh per media), rare
    there (only songs whose picture is a video track).
- 🟢 **0.7.3** published 2026-11-17 11:31 local (16 files; tag v0.7.3 on 6a95b5f21e, PR #110 merged as
  c88de11ebd, the CI build 9a447240bc with the same tree; Android tag v0.7.3 = 068d625e67, PR #18 merged as
  bb02063598, APK 13107030). Small update from 0.7.2: 2.6 MB (ARM64 1.7 MB). After publishing: the copy of 0.7.2
  took the small update from GitHub and opened on 0.7.3 (About: Version 0.7.3, Also on: every other program 0.7.3,
  Samsung TV 0.6.8); the package scan 0 in both Windows zips; #108, #109 and #113 answered and closed. Weblate
  rebased on the merge, unlocked; a Swedish string by a volunteer waits there for its own commit.
- 🟢 **0.7.3** (2026-11-17): an update release of #108, #109 and the faults found by trying every option of
  Settings (Windows, ARM64, Linux, macOS, Android; the Samsung TV app stays 0.6.8, `follows: 0.7.3`).
  - 🟢 **Memory of 0.7.2 on every desktop system** (after its release, 2026-11-17): Windows, 30 minutes of six songs
    looping at four times the speed (covers bright and dark, lyrics timed, plain and none: the music view changes
    its layout at each song): 283 -> 285 MB on average, at most 314, handles 2591 -> 2380, threads 176 -> 139.
    Linux, the released AppImage in a container (Xvfb, the same songs, 30 minutes): it grows to about 385 MB in
    three minutes and stays near 395 MB from the fifteenth to the thirtieth (394 at the end), threads 126 -> 99,
    open files 69 -> 42; the only warning the container's "C" locale. macOS, the launch test of the CI: 370 and
    378 media changes, 211.3 -> 211.4 MB (Apple Silicon) and 150.8 -> 151.2 MB (Intel). Android (the APK on the
    emulator): ten minutes of the same songs with Repeat all, 136 to 161 MB, no crash. No growth on any of them.
  - 🟢 **Every on/off option of Settings, one by one** (desktop, 2026-11-17; qa tool setsweep.py: each switched
    through UI Automation, Settings closed, the saved settings compared, switched back, compared again, the debug
    build's assertion box looked for after each step). Found and fixed: *Start in compact mode* switched the
    window to an empty view (MinimalView.qml: the cone's size was read from itself, 0; it now has its own, at
    most half the view; the menu's Hide UI leaves it); *Submit played tracks to last.fm* switched off hit an
    assertion in VideoLAN's module (audioscrobbler.c: the thread, stopped while idle, left only its wait, unlocked
    a second time and went on to a handshake: an error box without a username, a wait that never ended, and
    Close() with it, with one; `goto out` now; still the same in VideoLAN's master). Expected and left: Night mode
    keeps the values it replaced (to put them back), a keyed subtitle service switched on without its key opens
    as off (it needs the key first). Skipped by the sweep (they move the window under it; tried by hand): window
    decorations, compact mode, the tray and one-instance options.
  - 🟢 **Every drop-down list of Settings** (setsweep.py --combos: opened, another row picked, saved, the first one
    picked again): 46 change their option and come back. Left as they are: the visualizer keeps its last effect and
    post-processing its last level while off (unused while off), the language pickers (a list of their own),
    Interface size (scales the window under the sweep; it works). The rows of the lists had no name for an
    assistive tool (an ItemDelegate takes it from its `text`, never set as the rows draw their own): named in
    SettingsDropdown, ComboBoxExt, the shortcut scope picker, the subtitle associations, folder cards, artist
    rows and TV episodes; the language pickers were named by their value only (now the setting, the language as
    the description). *Default optical drive* listed drives on Windows only: Linux now lists /dev/sr*.
  - 🟢 **Controls an assistive tool cannot name** (noname.py: the 7 views of the sidebar, the 13 pages of Settings,
    the music player): none, but the two password fields (last.fm, proxy), named in QML and by Qt (its sources
    read: qaccessiblequickitem.cpp gives `Accessible.name`, the Windows bridge passes it); the managed UIA client
    reads no name for a password field.
  - 🟢 **#109 (macOS 0.7.2): lyrics without times, no highlight, not at their end as the song ends.** The song's
    lyrics are plain text in its tags (no times: no line can be the one sung; a timed .lrc beside it, or SYLT, gives
    the highlight). Their page moved a step at a time with the song and stayed up to a step short of its end
    (LyricsFlickable.qml: within a step of an end, the end itself). Android showed them still: they now move with
    the song the same way (RdLyricsSheet.followPage, paused 4 s after a touch).
  - 🟢 **#108: episodes grouped by show.** It was there (Videos › sort menu › Group by name; VideoLAN's library
    groups by the start of the names, Android by default): tried with eleven episode files (S01E01, 1x03, Episode
    1/2/10 and a film): three groups and the film. Two faults: a group was named by the shared start ("My Show
    S01E", "Other Show Episode"): shown as the show's name now (MLGroup showName on the desktop, RdShowName on
    Android, bound in the cards as their item changes); the library sorts titles as text (Episode 1, 10, 2): a
    group's videos by title are in their natural order now, in the group and when it is played or queued
    (naturalCompare in mlhelper.cpp, MLVideoModel's loader, medialib.cpp; RdNaturalOrder on Android, in getAll
    and the provider's pages; unit tests RdShowNameTest and RdNaturalOrderTest; the patterns run on the emulator's
    own runtime, as ICU's regex differs). Android's medialibrary is the prebuilt package of Maven: the change lives
    in the app.
  - 🟢 **#113 (macOS): the wheel at the end of the queue changed the volume.** The music view turns any wheel it
    gets into the volume; a list at its end (or too short to scroll) does not take the wheel, which went on to it.
    The queue's card takes every wheel now (`wheelEnabled`, as the lyrics' pane), and the library beside the player
    a wheel its lists leave (20 notches over the queue: the volume kept; over the cover: changed). Also: the bar's
    on/off buttons (Shuffle, Record, the queue, the right sidebar, the library) say their state with their name
    ("Shuffle, On", as Android): a ToolButton exposes checked only when checkable (that would undo the binding to
    the player), and Qt gives a description to UI Automation's FullDescription only. Found by a sweep of the bar's
    buttons, each clicked and looked at: all of them do what they show; the main menu's 13 items too.
  - 📋 **#111** (the list views: room under the header, the covers) and **#112** (the library's folders as a place of
    their own, in the design) arrived while 0.7.3 was built: next, in 0.7.4's roadmap.
- 🟢 **0.7.2** published 2026-11-17 00:32 local (18 files; tag v0.7.2 = e350e2cd3e, PR #106 merged as e81200c869,
  Android #17 as a2d819f9ae; the CI build eb1c47a37b, the tag and main share one tree). Small update from 0.7.1:
  1.7 MB (ARM64 1.2 MB). After publishing: the copy of 0.7.1 took the small update from GitHub and opened on 0.7.2
  (About: Version 0.7.2, Also on: every other program 0.7.2, Samsung TV 0.6.8); the package scan 0 in both Windows
  zips; both Macs of the CI: Report a problem opens its card, 0 failures, and the System theme's arrows without a
  box (light and dark). Soaks of this build before it: Windows 30 minutes of six songs looping at four times the
  speed, 283 -> 285 MB on average, at most 314, handles and threads down, no warning of the interface; Android (the
  0.7.1 APK) ten minutes of the same songs with Repeat all, 136 to 161 MB, flat, no crash.
- 🟢 **0.7.2** (2026-11-16): an update release of three fixes found after 0.7.1 (Windows, ARM64, Linux,
  macOS; Android with no change of its own, as its update check reads only the latest release; the Samsung TV app
  stays 0.6.8, `follows: 0.7.2`).
  - 🟡 **System theme on macOS and Linux:** the screenshots of the Mac's launch test showed a grey box behind
    the library's arrows, and the Linux build in a container the same with the System theme (Windows: none, its
    theme provider leaves the colours to VLC's palettes). The generic system palette gave a tool button at rest
    the system's opaque button colour, at rest and disabled (the arrows while there is no page to go back
    to); now transparent in both, as VLC's palettes and the tab buttons. Seen in the Linux build of the pull request
    in a container: the sort and grid icons lost their box at once, the arrows (disabled) only with the second
    change. To see in this
    pull request's macOS screenshots (main-light, main-dark: the System theme).
  - 🟢 **The lyrics button hid** (found while measuring the memory of the music view): the cover left a fixed
    170 px under it, and the title takes a third of what is left, so with the current line under the title (the
    lyrics not beside the cover), or with Sync lyrics to playback beside them, the row of the lyrics button did not
    fit when the window's height limits the cover, and hid itself: at 1600 x 900 with the bar, the lyrics could not
    be shown again (no menu or key does it). The cover now leaves the room of the rows that will show (from the
    media and the layout, not their place), measured in the place the column is centred in (beside the lyrics it
    starts margin_large lower: Sync lyrics to playback went half under the bar at 1280 x 720). Tried at 1280 x 720,
    1600 x 900 and 1920 x 1080, the lyrics beside the cover and not: the button and the rows in view each time, no
    warning of the interface.
  - 🟢 **The memory taken for a moment by the music view** (the to-do of 0.7.1): only when the lyrics column opens
    (closing it: nothing). The layer of its fading edges is the size of the column, and the column grows over
    300 ms: a new texture a frame, freed later by the driver. The layer now waits for the column to be open: the
    same opening 237 -> 284 MB (was 230 -> 377), back in three seconds as before.
- 🟢 **0.7.1** published 2026-11-16 18:57 UTC (18 files: 16 and the signed list; tag v0.7.1 = 59865f9cdd, PR #104 merged as
  13c13dbac6, Android #16 as 791903909f, tag 002cb0988; the CI build dbc9e8dfff, the tag and main share one tree).
  An update release: Windows, ARM64, Linux, macOS and Android. Small update from 0.7.0: 4.4 MB (ARM64 3.6 MB).
  After publishing: a copy of 0.7.0 on the hidden desktop found 0.7.1, took the small update from GitHub and
  opened again on 0.7.1 (About: Version 0.7.1, Also on: every other program 0.7.1, Samsung TV 0.6.8). The package
  scan for private names: 0 in both Windows zips. Both Macs of the CI: Help › Report a problem opens its card.
  The APK (13107010, the release key) installed over 0.7.0 on the emulator, What's new 0.7.1 shown. Issues #100
  to #103 and #105 answered and closed.
- 🟢 **0.7.1** (2026-11-16): the four reports of the day after 0.7.0, all from one Mac (#100 to #103), and
  what they show on the other programs. An update release (`full: 0.7.0`): Windows, ARM64, Linux, macOS and
  Android; the Samsung TV app stays 0.6.8 (`follows: 0.7.1`) until its own change is tried on a TV. The README's
  Flatpak button still named 0.6.0: it names 0.7.0, the last full release.
  - 🟢 **Texts over a bright cover** (#100, #101). The music view draws the cover blurred behind its texts with no
    tint in the dark theme (the design), so white lyrics and the title sat on a white sky. The backdrop now dims
    itself by the brightness of the cover's bright parts (the tenth brightest of 144 areas of the cover as drawn:
    `MainCtx::imageBrightParts`, from `grabToImage` of the cover, any source and renderer), to where white reads
    at 4.5:1 (a luminance of 0.183), and no further: a dark cover is drawn as before (measured 0.011: no tint; a
    cover with a white sky 0.837: tint 0.50). The title's colour is measured again once the dimming settled.
    Seen on the test copy: bright, medium and dark covers, with and without lyrics.
  - 🟢 **Lyrics without times** (#101). An ID3 USLT text comes as one entry at 0: it was the "current line"
    from the start (the whole text bold, the view centred on its middle, "Sync lyrics to playback" with nothing to
    follow). It is a page now: a line an entry, half a line between two verses, no current line, no seek on a
    click, and "Sync lyrics to playback" moves the page with the song (its top at the start, its end at the end,
    a line at a time). Timed lyrics (an .lrc, SYLT) are as before. `syltLyrics()` returned through an empty value
    when the lyrics went while a view still read them: an empty list now.
  - 🟢 **Repeat one** (#102). The button showed the icon of Repeat all for it: only the tooltip told them apart,
    and "Repeat" seemed to repeat one song at random. Its own icon (the arrows and a 1), and the tooltips name
    the mode that is on (Repeat, Repeat all, Repeat one), on the queue's button too. Checked with three songs:
    Repeat all goes 1, 2, 3, 1; Repeat one stays. macOS: Now Playing is told the repeat and shuffle modes (it
    was left at "off"). Android has the two icons already.
  - 🟢 **Reverse scroll direction** (#103) was the core's "Position control reversed" of a wheel that seeks:
    the volume wheel never turned round, nor the wheel over the seek bar. One option of the interface now
    (`qt-wheel-reverse`), for every plain wheel of the player (the video, the music view, the volume, the seek
    bar, the speed), in `WheelToVLCConverter`; a wheel with a modifier (a shortcut that names its direction) and
    a drag on a touch screen are left as they are. A configuration with the old value is moved at the start
    (seen: `hotkeys-x-wheel-mode=3` became 2 with `qt-wheel-reverse=1`). Checked: the volume over the player and
    over its control, the seek bar, the option kept after a restart.
  - 🟢 **macOS: Help › Report a problem and Suggest an idea** did nothing: the menu bar looked for the object
    among the windows' children, where it never is. `RedesignFeedback::instance()`. The launch test of the CI
    clicks the item and looks for its line in the log (a Mac is needed: checked there).
  - 🟢 **A Settings search names the page of each group** ("General › Appearance", "Subtitles › Appearance"):
    two groups had the same title, and "Text color" did not say it is the subtitles' (#100).
  - 🟢 Android: the same rule for the veil over the blurred cover (`RdBackdrop`, 40 % at least as before, up to
    54 % over a white cover; 5 unit tests). Seen on the emulator in the dark theme: the test song's bright cover
    behind the player, its texts readable, nothing in the log. Its version and "What's new" at the release.
  - 🟢 Checked besides, on the test copy: the light theme (its white veil, as before), a right to left layout (the
    headings of the search read "כללי ‹ מראה"), no warning of the interface in the logs of seven runs.
  - 🟢 **#105, the weekly upstream sync:** VideoLAN pushed 29 commits while 0.7.1 was being released (to
    289ac2b8ee); they met our changes in nine files of the Qt interface. Merged into 0.7.1 rather than after it (a
    commit made after them must have them: the release check), built and tried again. What they bring: VLC 3.0's
    volume slider as a control (`VolumeWidgetLegacy.qml`, `VOLUME_LEGACY`), its colours option
    (`qt-slider-colours`), slider fixes, the lyrics button hidden for a song without lyrics (ours already was),
    and VideoLAN's own macOS interface (History; not in our apps). Resolved: the build lists in buildsystem/ (ours)
    get the three new files; the default profiles keep the design's volume control (VideoLAN's switched to the
    slider); our music view stays (theirs changed one line we already have). **A trap caught:** VideoLAN's slider
    takes id 0x2B, the redesign's Settings button in every saved profile: it is 0x51 here, after Live TV (0x50).
    Our volume widget gives the slider the five parts it draws again (VideoLAN's aliases); the design's value box
    stays out of it (it writes its own), and under it the widget takes VLC's model: the value is the volume, in a
    straight line to the maximum volume (the design's control keeps its curve). Found by trying it: on the design's
    curve the triangle was filled to 65 % at 90 %, and VideoLAN's gradient put its colour stops past the end (a
    warning; clamped in effects_image_provider.cpp, as it was for a maximum volume of 100 %). Its track is known
    once the control is complete (reading the background in a binding made it at once: a binding loop). In Customize Player it is **Classic Volume** (VideoLAN's "Volume Widget
    (Legacy)" was cut in two lines), translated in the 20 complete languages with its option's title. Seen: in the
    palette, dragged into the bar: at 110 % of 200 % it is filled to 55 %, green to 100 % then yellow; its tooltip
    reads the volume under the pointer, the design's box "110 %" over the design's control; a click and the wheel
    move both together. No warning of the interface in the log.
    The release was then stopped once more, by one VideoLAN commit (b970733b26, two lines of the VA-API filters)
    dated an hour before the merge commit and pushed three hours after it: the check counted the commits dated
    before the one uploaded. It now reads the reflog of `origin/master` (when each fetch brought what), so a
    commit that reaches this PC after the uploaded one was made is a note, as intended; b970733b26 merged too.
  - 🟢 Samsung TV: read again, nothing to change. Its music view has the cover and the backdrop in its page and
    styles, but its library passes no cover to the player: the backdrop is black, the grey title reads at 7:1 and
    the lyrics are white on black. The rule belongs to the day the TV app shows covers (a to-do of the roadmap).
  - 🟢 Seen while measuring, in 0.7.0 as well: the app takes 100 to 140 MB more for a few seconds when the music
    view switches between its lyrics layout and the plain one (a song with lyrics after one without, or back;
    the lyrics view off: none), and gives it back (no growth over ten minutes of six songs in a loop,
    each sample back at 250 to 290 MB). Found and cut to a third in 0.7.2: the layer of the lyrics' fading edges,
    made again at each width while the column opened (see 0.7.2 above).
- 🟢 **0.7.0** published 2026-11-16 06:36 UTC (28 files where 0.6.9 had 34: 26 and the signed list; tag v0.7.0 =
  ed6b0bccc2, PR #98 merged as c8a655c373, Android #15 as 0f596f2602, tag 660d922d8; the CI build 39767a8ff8, the
  tag and main share one tree). The first release made by `publish-release.py`: the pull request's 18 checks, its
  builds and their checksums, both Windows packages (pe-check 0), the signed list, the notes, then the tag, the
  merge, the draft's digests against the list, the release and its signature again: no step by hand. The notes
  published without the changelog's Technical part (the script does so from now on). Small update from 0.6.9: 2.4
  MB (ARM64 1.8 MB), each applied to 0.6.9 and compared. After publishing: a copy of 0.6.9 (the old updater) on
  the hidden desktop found 0.7.0, took the small update from GitHub and opened again: About says 0.7.0, 770 of
  771 files = the package (plugins.dat each copy's own). The APK (13107000, the release key) installed over 0.6.9
  on the emulator, What's new 0.7.0 shown. The package scan for private names: 0 in both Windows zips. The macOS
  build with the compiler cache: 97.6 % of 8,100 compiles from it, the Apple Silicon build 46 → 22 minutes (the
  Intel one filled its cache in this run).
- 🟢 **0.7.0** (2026-11-16): the version prepared as 0.6.10, named 0.7.0 at its release. A full release (the updater
  itself changed: docs/RELEASE-CHECKLIST.md): `full: 0.7.0`, the .deb, .rpm and Flatpak again, the first since 0.6.0.
  Windows, ARM64, Linux, macOS and Android; the Samsung TV app stays 0.6.8 (`follows: 0.7.0`). A copy of 0.6.9
  finds `…-0.7.0-delta-from-0.6.9.vrdelta` as before; from 0.7.0 on a copy follows the way of small updates.
- 🟢 **Simple, quick releases** (the rule of 2026-11-16: few files on a release page, a release quick to make,
  updates smart, small and secure):
  - 🟢 One small update a release (from the release before) instead of one for every older version (0.6.9: 18
    files, 25 minutes of bsdiff for each architecture). The app finds its way to the newest release through the
    ones between (`findSteps`, the lightest way among the newest 15 releases), each step checked against its own
    release's signed checksums, staged in order, one restart. Seen on Windows (a debug build, a local test server,
    two test releases): the six requests in order (checksums, signature, update, twice), the second patch applied
    to the file the first staged, a file added then removed left out, one removed then added back kept, the copy
    opened again with the expected files; a wrong signature on the second step and a changed update file each
    refused, no `ready.txt`, the copy untouched. A copy of 0.6.8 or older takes the installer once.
  - 🟢 The update itself: 0.82 MB where 0.6.9's was 4.0 MB (413 binaries changed by 9 or 10 bytes, their version
    and checksum, and 291 of them went whole for being under 64 KB): a direct patch for a file that kept its size,
    made in 48 s.
  - 🟢 Release notes: one table, 54 lines where 0.6.9's were 102. The release check lets pass what VideoLAN
    pushed after the commit was made.
  - 🟢 One command for the rest of a release: `publish-release.py --pr N` (the pull request's builds, both
    Windows packages, the checksums and their signature, the notes; `--publish`: the tag, the merge, the draft, the
    digests, the release). It refuses a pull request whose checks have not passed (seen). 0.7.0 was made with
    it, from the builds to the published release.
  - 🟢 CI: the macOS build with a compiler cache (ccache through VLC's `VLC_CCACHE_BINS_PATH`, a key a week): the
    Intel runner's 70 minutes were the wait of every release. The first run fills it; the next one took 97.6 % of its
    compiles from it: 46 → 22 minutes on Apple Silicon. Seen 2026-12-10: Homebrew lists no ready-made ccache
    for an Intel Mac any more, and the step's `brew install` stood for three hours on the Intel job (most likely
    building it and all it needs from source; its output was hidden), holding the release. The step now takes the
    ready-made package only (`--force-bottle`), shows the install's output, and after 10 minutes at most the job
    goes on without ccache. The Intel job never asks Homebrew: it compiles in full again, about 70 minutes, and
    skips the cache steps. The same day GNU's server (ftp.gnu.org) did not answer the Intel runner for a quarter
    of an hour and the tools step failed on m4 and gettext (VideoLAN's copy does not have these versions); a rerun
    passed. Since 2026-12-11 the build asks which server has the m4 it needs (GNU's own, then mirrors.kernel.org on
    another network, then GNU's redirector ftpmirror.gnu.org, which is in GNU's own network) and takes GNU's files
    from the first that answers: asked before the tools and again before the contribs, and the log names the
    server; every file is checked against the SHA-512 sums of the tree whichever sends it. Since 0.9.10, on
    GitHub's runners, the three are asked up to four times, a minute apart, before the tools (2026-12-17: none
    answered either runner, and the next attempt passed).
- 🟢 Windows launch test, the tool tip line (2026-12-11, the ARM64 install test of the 0.9.7 pull request failed
  once): the machine's first start took 18 s (3 to 4 s in the runs before, 2 s on its next start; the same log
  lines in the same order) and the test told the interface to quit after 10 s, before its line. The test now
  waits up to 70 s for the line, the minute the interface gives its own loading and ten seconds more. Its
  review found why the 10 s ran from the start of the program: the "window" the test waited for was the console
  of the remote-control interface ("window after 0.1 to 0.6 s" in three runs whose own window took 3 to 18 s).
  Runs 1 and 1b now start with --rc-quiet, as the install test's screenshots do, so the window is VLC's and
  "window after N s" in the result is the start-up time; in 1b the 20 s after the quit measure the close alone.
  The macOS launch test had the same short wait (32 s from the start): 70 s there too. On Linux a missing line
  is only said.
- 🟢 About and the daily check (seen in the first dark screenshot of the macOS launch test: "GitHub was asked too
  often from this network" in red, on a runner that asked for nothing): About shows a failed check only when it was
  asked for, as the banner. Seen on Windows against a local server that answers 500: the daily check's request,
  About without a line; Check for updates, the line in red.
- 🟢 The new build's memory (the updater's new code in it), 15 minutes of clips on the hidden desktop: private
  bytes 305 → 324 → 319 MB (rising, then falling in the last quarter, as 0.6.8's 284 → 301), handles, GDI and
  threads level, a clean quit.
- 🟢 **0.6.10** (the name 0.7.0 had while it was made): VideoLAN's three commits that came during 0.6.9's builds (`b607e73df3`, `cffc1352cd`: the
  simple channel mixer's 5.1 LFE; `c13b3f29cd`: the Qt interface's `PlayCover` and `ButtonExt` derive from
  `RoundButton`: seen on Windows: the play cover on hover, its accent when pointed at, a click plays; About's buttons
  as before). 🟡 The macOS smoke test's "dark" screenshot
  has been light since at least 0.6.6: `defaults write -g AppleInterfaceStyle Dark` does not switch the running
  system (its menu bar stays light in the shot): now System Events' appearance preferences, the mode it got noted.
- 🟢 **0.6.9** published 2026-11-16 00:19 UTC (34 files; tag v0.6.9 = 10e7160c5b, PR #96 merged as ccc880b0e2, Android
  #14 as 224e85c776, tag e287314bc; the three CI builds, the tag and main share the tree 09192da27e): every file's
  digest on GitHub = the signed list; the public signature good; the in-app update 0.6.8 -> 0.6.9 on the hidden
  desktop (About › Check for updates › Update now › Restart now: About says 0.6.9; 770 of 771 files = the package,
  plugins.dat each copy's own); on that updated copy two hover sweeps leave the sidebar's edge at 259 px, the line
  shows on the handle, a drag widens it to 319 and back. Small update from 0.6.8: 4.0 MB (ARM64 4.4 MB). VideoLAN
  moved four times during the builds; the release stops at `ed6d4aa119` (decided: release the tested tree, the newer
  commits into 0.7.0; the tag pushed past the release check's VideoLAN line only). The APK (13106090, the release
  key) installed over 0.6.8 on the emulator, What's new 0.6.9 shown. The Samsung TV app stays 0.6.8.
- 🟢 **0.6.9** (update release, 2026-11-15): the pane-edge fault of 0.6.8 and
  the Android More page; VideoLAN merged to `ed6d4aa119` (the MPEG audio demuxer's ID3 chapter bounds check, its
  own macOS interface, Meson options). Windows, ARM64, Linux,
  macOS and Android; the Samsung TV app stays 0.6.8 (`follows: 0.6.9`, nothing of it changed).
  - 🟢 Reported 2026-11-15: pointing at the sidebar's edge resized it without a press. 0.6.8 gave the
    resize handle `hoverEnabled` (its accent line, #45), and a MouseArea with hover sends `positionChanged` for
    every move: HorizontalResizeHandle resized on each one from a press point never set (each pass +a few px; the
    sidebar, the side panel and the artists list). Reproduced on the 0.6.8 package (hidden desktop, hover hook,
    moves only: the edge 216 → 259 px). Fixed: only a pressed drag resizes. The Equalizer's bands and Edit
    Sidebar's rows, the other hover areas with a move handler, already checked `pressed`. Seen on the fixed build
    (hidden desktop, hover hook): two hover sweeps over the edge leave it in place (259 px, left to right; 1399 px,
    right to left), the accent line shows on the handle, a drag still resizes (259 → 319 → 216, the minimum), a
    sweep after the drags changes nothing; qmllint clean. Right to left the handle answers 1-7 px left of the card's
    edge, the mirror of its left-to-right place (1-7 px right of it).
  - 🟢 Android More page: Edit Sidebar's title sat 6 dp left of the other rows (its icon 18 dp, theirs 24 dp):
    the icon now in a 24 dp inset (rd_ic_sidebar_row); the seven titles start at the same pixel (200–202). Its
    dialog said "Drag a page by its handle" (the desktop's text) over rows that move by arrows only: its own
    text "Move a page with the arrows…" in every language (the second sentence kept from each translation), and
    the list starts under the title (24 dp, was 20). Seen on the emulator (Android commit c305cc429).
  - 🟢 The published 0.6.8 APK on the phone emulator (API 34), 2026-11-15: installed over 0.6.3 (What's new
    0.6.8 shown), cold start 0.68–0.88 s (1.46 s the first after the install), warm 0.06–0.15 s. phonewalk.py
    over the 12 Settings pages: 178 rows answer, 41 left out on purpose (erase, sign out, language…); its 6
    "nothing" and 4 "not put back" are the segmented choices (direction, theme, snapshot format, subtitle size
    unit: a second press keeps the choice, and the dump has no colours; after Right to left the page is
    mirrored and the walk's places are off), checked by hand: Left to right and Dark/Light switch at once, Show
    bookmark buttons goes off and on again (flagged since 0.6.1, a false alarm). The light theme's grey
    (#C2C2C1) is the design's `light_bg_b1`.
- 🟢 **0.6.8** published 2026-11-15 from PR #94 (merged as e9b5e5677d, tag v0.6.8 = fbea24f075, the CI build's tree)
  and Android #13 (merged as 7229f9aac6, tag 2451ed2f0), every app (33 files: Windows x64 and ARM64 with the small
  updates from 0.6.0–0.6.7, all 16 applied and compared; Linux; macOS; the APK, installed over 0.6.7; the Samsung TV
  app's zip). The update from 0.6.7 is 7.7 MB (ARM64 7.1 MB): the interface library and the 20 catalogs changed.
  Checked after the release commit: Android's trash on a real phone (API 37): the file renamed
  `.trashed-<30 days>-`, the list updated (a file pushed by adb stays `is_pending` for its owner and is invisible to
  the app until scanned: a test-setup trap, the "can't be moved, delete permanently?" question came then). The TV
  lyrics on the real test TV (a silent song and its `.lrc` pushed to its own Music folder, opened by the remote's OK):
  the lit line right, centred, gone on the next song. Soaks: Windows 20 min ~2000 changes flat at the end; Linux 15
  min 1493 changes, the same as 0.6.7, quit in 1 s; Android 48 rounds, heaps flat, 0 crashes; macOS flat. The TV
  app's zips of 0.5.7, 0.5.8, 0.6.0, 0.6.1 and 0.6.6 replaced by cleaned ones (invented titles, neutral group tags;
  their releases' lists re-signed, notes' hashes updated). The Samsung TV app joins with the `.lrc`
  lyrics in its music view (lyrics.js + test, the column beside the cover, mirrored right to left; preview scenes
  music-lyrics, -side, -he seen). Linux's trash
  checked in the build container: `~/.local/share/Trash/files` with its `.trashinfo`. From the Discussions (answered 2026-11-15): 🟢 Delete File From System moves the file to the
  Recycle Bin / Trash (QFile::moveToTrash; it was QFile::remove; a drive without a Recycle Bin, where Windows would
  delete silently, asks before a permanent delete): seen on Windows, the file in the Recycle Bin with its location,
  Videos 402 -> 401. Android 11+: the system trash (RdTrash, MediaStore IS_TRASHED), seen on the Android 14 emulator:
  the file renamed `.trashed-<30 days>-`, and a file MediaStore did not know asked "can't be moved to the trash,
  delete it permanently?" then deleted; the confirmation's button reads Delete, not Delete forever (#46).
  🟢 `.lrc` lyrics next to the song on the desktop (player/lrc_parser + unit test; it read only an MP3's ID3 SYLT):
  seen on Windows, the lines in order, Hebrew right to left, the current one highlighted and moving (#60).
  🟢 The sidebar's resize edge: 8 dp to grab (was a bare 4 px strip about 13 px right of the card, found only by a
  scan) and an accent line while pointed at or dragged: the drag measured from x 220 to 227, the line seen while
  pressed and while pointed at (the hover hook answers once loaded from an ASR-excluded folder: 1,640 line pixels
  on hover, none away) (#45). Samsung TV: no file deletion (its lyrics came in 0.6.8 too).
  Speed of the published package against 0.6.7, same PC, hidden desktop, rc (playperf.py, 2026-11-15): 35 formats
  all play, the first second of playback reached in a median 1.33–1.36 s for both (rc time is whole seconds);
  seeks to the middle of 1080p, 4K H.264, 4K HEVC 10-bit and a 70-minute file 0.21 s for both, playing on. The one
  "stopped after the seek" was the test file: 6 s of video under a 30 s subtitle track (0.6.7 the same).
- 🟢 **0.6.7** published 2026-11-15 07:15 UTC (30 files: Windows x64 and ARM64, Linux, macOS, the APK; Samsung TV
  stays 0.6.6; GitHub's digests = the signed list, the published signature checked). Tag v0.6.7 = 56742259fa (PR #93
  merged as e97e878058, the same tree as the CI build); Android #12 merged as 43d29282eb, tag v0.6.7 = 91166d2932.
  Small update from 0.6.6: 3.8 MB (ARM64 4.5 MB), each of the 14 applied and compared; pe-check 0 on both, the
  package scan 0. Hide a cast device checked on a real phone through its settings (the row went, "Show 1
  hidden device" brought it back; nothing cast). Weblate catalogs exported (2137 texts, 156k strings).
  🟢 About in a low window (1024x768 Mac, a small window): its buttons scrolled with the
  text under the fade; the dialog is a column now (the text scrolls, the buttons stay under it): seen on PR #93's
  1024x768 Mac, the three buttons whole under the text. 🟢 The macOS smoke has a memory soak (step 7: media
  changes every 0.6 s for 4 minutes): Intel 152.6 -> 153.1 MB, Apple Silicon 211.9 -> 212.0 MB over ~375 changes,
  threads flat. 🟢 The bidi pass: the texts whose first
  letter is Latin (the 231 counted every catalog; 34 are in the interface): 29 Hebrew and 2 Arabic on the desktop,
  10 Hebrew and 4 Arabic on Android (Arabic's headphone virtualization was half English); Android's European
  Portuguese had 29 texts and 5 plurals in English, Traditional Chinese 8. Soaks of the published 0.6.6: Windows,
  ~1200 media changes, private 290 -> 294 MB after the warm-up (about 3 KB a change, the driver's), handles and
  threads down; Linux AppImage in a container, 1489 changes, RSS 414 -> 430 MB in steps then flat, open files and
  threads flat, quit cleanly.
- 🟢 **0.6.6** published 2026-11-14 21:36 UTC with every app (29 files: Windows x64 and ARM64, Linux, macOS, the APK,
  the Samsung TV app's source zip; GitHub's digests = the signed list, the published signature checked). Tag v0.6.6 =
  5a11ea7da7 (PR #92 merged as 09f750c190; its CI artifacts from the merge commit, the same tree); Android #11 merged
  as e02a29e59c, its tag v0.6.6 = ba705137c4 (APK 13106060, the same certificate, installed over 0.6.5 on the
  emulator). Samsung TV 0.6.6 (Live TV reasons) installed and run on a real TV. The macOS arm64 job failed once on a
  GNU mirror (gettext 404/500): run again, 0 failures on both Macs. Small update from 0.6.5: 6.7 MB (ARM64 5.9 MB),
  applied to 0.6.5 and compared. Before that (Android, branch `feature/android-066`, every item checked on the emulator): 🟢 subtitle lines on the
  seek bar (RdSeekCueMarks); 🟢 Add Subtitles › From Link (HTTPS only, 20 MB, the app's own folder, chosen and kept as
  a file opened); 🟢 On-Screen Messages: Show feedback for shortcuts and its duration (RdOsd; notices always show);
  🟢 Increase text contrast (the desktop's colours through the `-highdr` resource qualifier, set by the setting and
  cleared on HDR screens; Android 8+); 🟢 Always show the player bar (the mini player idle: "Nothing is playing", Play
  resumes the last queue or opens files); 🟢 Ignored file extensions (added to the browser's and libvlc's own); 🟢 a
  default Subtitle delay; 🟢 the welcome's Subtitle languages step; 🟢 Keyboard Shortcuts (the player's 34 keys in
  VLC's words); 🟢 Hide a cast device / Show hidden devices (to see on a device with a cast target: the emulator has
  none); 🟢 Add Audio Tracks; the update check reads the 10 newest releases; 🟢 effect presets (RdEffectPresets: save,
  apply, update, rename, delete); 🟢 Lyrics in the music player's menu (an .lrc beside the song, else its ID3
  SYLT/USLT: RdLyrics; synchronized lines in the accent, a tap goes there); 🟢 Customize Player: Stop, Snapshot,
  Effects, A-B repeat, chapters, shuffle, information, Add bookmark, Save Playlist, Favorite (the library started and
  the media added when needed), the long jumps; Clone of a profile, New from the default bar; a bar held upright
  shares its width instead of drawing buttons over each other; 🟢 Repeat (Off, One, All) in Playback › Order;
  🟢 Size values (Relative, Pixels) for the subtitles; 🟢 GitHub's rate limit said as such (403/429, both apps,
  checked with a local server on the desktop). Fixed on the way: a subtitle opened while another was on is chosen;
  the Hebrew "Height" typo; the link error's bidi in Hebrew and Arabic; the tracks panel's Audio options never opened
  (also in the 0.6.5 APK, rebuilt); the delay panel's cut labels; a video took the title of its added sound file.
  Memory: 18 rounds of open, play, panel, close on the emulator: the same file +1.3 MB over 12 rounds, Java heap flat,
  no crash. Desktop: Linux gets the HTTP proxy settings (src/posix/netconf.c, as darwin/netconf.m); the Hebrew
  update-check messages start with a Hebrew word. Found on the TV emulator and fixed on every platform: Live TV said
  why a source could not be loaded in the loaders' English (Android: the system's text with the server's and the
  device's addresses; Samsung: "HTTP 0"): translated now (TvErrors, Iptv.errorText, L.errorText); the TV's
  Channels said audio channels in Chinese (its own context "TV"); What's new on a computer listed the Android lines
  (this system's only now); the TV mini player kept a black picture and the folder for the artist (drawn again when
  the tags come). VideoLAN's master merged at 5ff4fb8562 (the URL query string validated; an HTTP link with a query
  still plays). 📋 Open: 231 Hebrew texts start with a Latin word (a line laid out
  left to right: a bidi pass); Hide a cast device on a real device. Not possible on Android with libvlc 3: audio
  visualizations (Android's Visualizer needs the microphone permission), last.fm (no audioscrobbler in libvlc for
  Android), teletext, HDR output, frame step; the desktop's other video filters are not built for Android.
- 🟢 **0.6.5** published 2026-11-14 (tag v0.6.5 = c063173289, PR #91 merged as c553d63018; Android PR #10 merged as
  6c8b2f8bf7, tag v0.6.5 = 0943525f1): 26 files, GitHub's digests = the signed list. Caught before it shipped: the
  desktop's update check asked for 30 releases, 1.4 MB of JSON over the request's 1 MB limit ("GitHub sent an
  unexpected answer (200)" in the macOS smoke test's About): now 10 releases and 8 MB; checked against GitHub with the
  debug build ("the newest release for this system is 0.6.4"). The Android APK was rebuilt with the Audio options fix.
  The smoke test's "dark" screenshot is light on CI's Macs (0.6.4's too): the runner's appearance does not change.
- 🟢 **0.6.5** (owner 2026-11-14: every app with every option, working, fast, no leak): Android takes the computer's
  options it lacked (the 0.6.0 parity table, `parity-android-060.md`), Android PR on `feature/parity-065`:
  - 🟢 Update check: the releases list, the newest with `vlc-redesign-<tag>-android.apk` (8 tests); the desktop's
    updater too (`redesign_updater.cpp`: the newest release with this system's package; the latest alone offered
    an Android-only release to Windows and Linux).
  - 🟢 About: Check for updates, Also on (a copy of `site/platforms.json`), Suggest an idea, Report a problem (the
    bug form filled in, cut to a QR code's size for a TV without a browser), Source code = this app's repository.
  - 🟢 Settings, checked one by one on the emulator: Playback (default speed, menu language, default audio and
    subtitle tracks, stop after each item, scrub thumbnail, .mkv files, pause on the last frame), Subtitles (enable,
    folders, outline thickness, shadow angle, text direction, alignment, filename time and place), Audio (spatial
    mode, output gain, Dolby Surround, resampling), Network (ciphers, timeout, cast port), Video (aspect ratio,
    snapshots: folder, prefix, format, size, numbering, preview; recordings folder), Controls (very short and medium
    skips), General (layout direction, system accent on Android 12+), Privacy (never remember items matching).
  - 🟢 Player: queue Sort and Add files, Export Playlist, sleep timer Pause playback, Secondary subtitle delay,
    keys Shift/Alt/Ctrl/Ctrl+Alt arrows, Shift+S, Shift+R, Shift+H/J/K.
  - 🟢 Fix: with subtitle files of two languages beside a video, the first file's language was chosen, not the
    preferred one (libvlc 3 gives those tracks no language in the media's list).
  - Not possible with libvlc 3 for Android (no change of the audio filters from the app, no crop, no frame step):
    pitch shift, chorus/flanger, karaoke, crop, next/previous frame. 📋 Next: lyrics, effect presets, Hide player
    UI, subtitle lines on the seek bar, Add Subtitles from a link, the onboarding's subtitle languages, the player
    bar's other buttons, Always show the player bar, Increase text contrast.
- Earlier, during 0.6.2 and 0.6.3: An Indonesian translation from Weblate
  (Arif Budiman) is in; CI's ARM64 screenshots are taken with the Start menu closed (the 0.6.1 ones showed it over
  VLC's window); the notes of an update release name only its own Linux files.
  - 🟡 #81 (2026-11-12, @decider07): .m4a songs whose picture is a video track were listed under Videos; no way
    to take a library folder out. Desktop fixed (cover_track.h in the media library module; Settings › Library
    lists the folders with Remove), checked in Windows Sandbox. To check: Android (phone, tablet, TV) and the
    Samsung TV app, the same songs.
  - 🟢 VideoLAN merged to `623d7b9092` (2026-11-11, 2 commits: Qt patches for Direct3D 11 on Windows 7; a new
    prebuilt contrib archive). Windows x64 built, launch test passed, no QML warning. Android: vlc-android
    merged to `14a7422459` (3 commits; one conflict in the video grid's folder menu, both sides kept). The new
    Windows build also on Direct3D's software adapter (Windows Sandbox, no graphics card): launch test 0
    failures, no QML warning, Home and About drawn right.
  - 🟢 Android feedback page (upstream's, opened after a library error): "Report a bug" opens the project's
    GitHub issues; no mail with logs, a settings file or the library to VideoLAN's support, no VideoLAN forum
    card; the web remote's feedback has no address either. The keys of the subtitle services and Live TV were
    never in that settings file (kept apart under the Android keystore).
  - 🟢 Fixed (2026-11-11): What's new's headlines without issue references (a test, 30 checks); "Unknown Artist"
    translated in 72 languages; a sentence written twice in 14 texts of 12 languages; Android: Home never blank
    without access to the files, a screen reader hears a subtitle service's or language's state; Android TV: the
    focus line in menus, alerts at the design's width; Samsung TV: the catch-up mark clear of the logo (measured:
    16 × 12 px over it in Hebrew before, 12 px clear in both directions after).
  - 🟢 **A close that never ends** on CI's ARM64 install test ("the interface did not end within 20 s", twice on
    2026-11-11, passes on a re-run): not reproduced as it is in 81 local runs (the published 0.6.0 at 11 moments
    of its start, on one core at low priority, and 60 times in a Windows Sandbox without a graphics card). Found
    and fixed: closing waited without a limit for the thread that starts the graphics driver early
    (`endGraphicsDriverWarmUp()`); with a driver simulated to take 30 s (`VLC_REDESIGN_TEST_SLOW_WARMUP`, builds
    with asserts) the close was stuck for 27 s, and now ends in 1.0 s at three moments of the start: the thread
    is let go after 1 s (it drops its device, the module stays loaded). The launch test has that step. Whether
    this was the runner's case is seen at the next CI runs: the test keeps a stuck process's log, thread waits
    and a small dump, and the interface logs each step of its close.
  - 🟢 CI: Windows' first sign-in screen covered every ARM64 screenshot since at least 2026-11-08 (they never
    showed VLC); it is closed before they are taken. To look at after the next upload.
  - 🟢 Android TV, the mini player and the queue (2026-11-11): the remote never reached the mini player. The
    closed music player of the phone layout is under the window's edge there (no bar at the bottom), and its
    buttons took the focus: Down from a page's last row went to Shuffle, the time, a queue row's menu, none of
    them on screen. Closed, it takes no focus now; Down from the last row goes to the mini player's card (OK: the
    player), Down again to its queue button, Up back to the item the focus came from. The queue is a panel over
    the mini player, as wide as it (what plays is checked and focused, OK plays a row, Back closes), not the
    player's full page. In Hebrew and Arabic the card touched the window's edge (the right margin, not the
    end's). Checked on the Android TV emulator with the remote's keys, each step looked at.
  - 🟢 **Every option answers** (2026-11-11), each control of Settings used and read back:
    - Desktop (Windows, 14 pages, through UI Automation: a switch toggled twice, a list opened and closed, a
      slider moved and put back, a text box given a text, a button pressed and what it opened closed again):
      every control answers. Found and fixed on the way: the lists (60) did not open from an assistive tool, only
      from their keys; the sliders told such tools a range of 0 to 0, so no value could be set; the start-up
      volume choice ignored their "toggle"; a list did not tell its current choice; **Rescan plugins** showed
      nothing when it worked (its button now reads "Scanning..." while it scans, a second at least); **Add** and
      **Remove** of Extensions took a press and did nothing with no add-on selected (greyed now, pointing at one
      says what to select). Not faults: the choice already taken changes nothing when pressed again.
    - Samsung TV (the preview at the TV's size, then the same build on the real TV, the remote's keys): 135
      controls of Settings change a setting, open something or show an answer; the focus is visible and on
      screen on 24 pages and dialogs; no arrow is held; a video with its subtitles and a live channel play; 0
      script errors. Found on the way: a guide download cancelled from inside its own reading went on to the
      file's end and told its end (its test passed only while inflating took more than 30 ms: it failed on a
      faster run); fixed, and the test fails on the code as it was.
    - Android tablet layout (emulator, the two panes: the list of pages and the page, 12 pages): 161 rows answer.
      What the walk flagged was looked at by hand and works (the bookmark buttons switch greys and frees the row
      that depends on it, the audio language opens its list, Advanced Options unfolds).
    - Android phone layout (emulator, taps, 12 pages): every row opens its page or its choices, or changes and
      is put back by a second press. What the walk flagged was looked at by hand and works (Remote access and the
      equalizer come back with Back, the shadow switch shows and hides its three rows).
- 🟢 **Smarter automatic subtitles** (every app): a film opened as the
  app starts gets them (the check waits for the picture), a site's advert or forced lines beside the video no
  longer stop the search, the video's own Subs folder is used, Hebrew and Arabic punctuation written for
  left-to-right players shows in its place (93c03f55be, 776d5c8efa; Samsung a6aafb9, f945bcf; Android). 10/10 test
  cases on Windows, English and Hebrew by themselves on a Samsung TV and Android TVs.
- 🟢 **The Subtitles panel the same on every device**: the Samsung TV app's panel rebuilt as the desktop's (2.9 % of
  pixels differ, the fonts' drawing; 2bc9665), Android's opened above its button and being made the same.
- 🟢 **0.5.9 stability round, second part** (desktop): no secret header to another server on a redirect (both HTTP
  backends, 169 checks on local servers), WinHTTP's asynchronous mode (a cancel never closes a handle in use; 1,200
  random cancels), update files synced before ready.txt, Live TV downloads that stall killed after 30 s (a logo
  15 s), the keystore read on the worker, subtitle and updater work off the interface's thread and joined at exit,
  the automatic guide's "TV" names, a long programme around the shorter ones it contains, a service's error page
  shown as its failure (500 checks).
- 🟢 **0.5.9 stability round** (every line reviewed: stability, loading speed,
  memory, bugs), branch `feature/stability-0.5.9`. macOS hung at quit after an
  HTTPS download (SecureTransport kept its lock in a cancelled thread: fixed, 39532a9441 in 0.5.8), Live TV's quit
  bounded and its server calls cancelled (122.8 s to quit with a held call on 0.5.8), the plug-in pinned when a
  thread is let go. Two reviews of every line (Live TV; subtitles, updater, previews) and a fuzz test of 69
  parsers (3 overflows, 9 quadratic paths, a 16 GB XMLTV text): all fixed with tests (iptv-service,
  parsers-fuzz). A sweep of every page with --qt-verbose: 19 kinds of QML warnings, 18 fixed. Start-up: window
  0.6-1.1 s, settled 1.2-1.7 s (first start after an install: an antivirus scan of the new DLLs). Soaks of
  dialogs, frame previews, TV updates and media changes.
- 🟡 **0.5.9** started (an update release): stability, start-up and memory in every app; #72 (keys in full screen
  without the controls).
- ✅ **0.5.8** published 2026-11-08 (an update release; VideoLAN merged to `978212a42d`): SubSource with your own free key (#70, @Elshepl); Android TV: the
  focus after the TV sources close; Weblate has the TV menu's texts.
- 🟡 **Subtitle services** (more free services, each one turned on, off or removed
  in Settings; the spec shared
  by the three apps): on the desktop, branch `feature/subtitle-services`. SubSource, SubDL and OpenSubtitles.com in
  the online search with the user's free key (player/subtitle_services.cpp: their requests and answers by
  themselves, 263 checks with saved answers in unit-tests.sh, both waves; the refusals recorded from the services with a
  made-up key); one credentials model (key, user name, password, email declared per service: the page draws them),
  sealed with DPAPI on Windows, never logged; Settings › Subtitles › *Subtitle services* (switch, Test or Sign in,
  Clear or Sign out, Get a free key, Remove and Add a service, "Key refused: check it" after a search, a service of
  one language asked only with it) and *Languages to search* (on/off, add, remove, order; every other language
  off at first: OpenSubtitles makes no request for every language, a faster search). On at first: OpenSubtitles,
  Wizdom, Addic7ed, YIFY; the keyed ones turn on when their key is tested. The library's OpenSubtitles.com form
  uses the same key. 27 texts in the 72 languages. Checked on the hidden desktop (Sintel he+en, the unnamed
  VID_20241108_201500.mp4 → Breakin' (1984), a guess; wrong keys → Key refused live); the live answers of the
  keyed services wait for their keys. Wave 2 (services with a login: their key, user name and password
  in Settings): Titlovi, Assrt, Jimaku, BetaSeries, Subs.ro, Napisy24 and
  Legendas.net from Bazarr's providers (each checked live with made-up credentials: their refusals are the
  fixtures, and Test / Sign in showed Key refused or Wrong user name or password for each on the hidden desktop),
  signed-in sessions kept for the run; Napisy24 needs an account (no anonymous answer: "login error"), so its
  detail line says so; Ktuvit didn't answer. VideoLAN merged to f94b611735 (2 commits). Next: Android and Samsung.
- 🟡 **Live TV sources** (free guides and free channel lists, and the big paid
  services with a login or a key; the spec
  shared by the three apps): on the desktop, branch `feature/tv-sources` (after `feature/subtitle-services`).
  Accounts: Jellyfin and Emby (sign-in by user or API key, channels and 7 days of guide, the stream resolved at play
  time through PlaybackInfo: direct, else HLS, else the transcode), Tvheadend (Basic/Digest), NextPVR (PIN session),
  Channels DVR, HDHomeRun (lineup without DRM, its free guide), Schedules Direct (token by SHA-1, lineups, stations,
  schedules, programs → a guide for every source), an M3U behind a login; written as the source's playlist.m3u and
  guide.xml. Found on the network: Jellyfin/Emby (UDP 7359), HDHomeRun (UDP 65001 + its cloud), Channels DVR
  (mDNS), sent from the default route's address (Windows used a virtual adapter). Plex left out (Plex Pass and
  transcoder sessions only). The automatic guide (autoguide.cpp: iptv-org's channels.json weekly, compact; tvg-id,
  else folded name + country; "+1" shifted; iptv-epg.org first) with "Guide found for X of Y" and Undo, Find a
  Guide, Guide Id… per channel. Guides tab (on/off, Remove, Update, Edit, where each comes from). Catalog: 460
  sources (iptv-org every country and category from its API, UK as GB), For you, Recommended, daily checks published
  by the website workflow as tv/catalog.json. Tests: iptv-servers 135 checks, iptv-autoguide 47. Live on the hidden
  desktop: a Docker Jellyfin 10.10 with the Demo TV provider as its tuner (made-up user): wrong password refused,
  signed in, 8 channels and 104 programmes, a channel plays; Sign Out, then "Sign-in refused: check it" on its row,
  then signed in again. Schedules Direct's real API refused a made-up account. Discovery answered by made-up
  responders on this PC (a Jellyfin on UDP 7359, a Channels DVR over mDNS); nothing real on this network. The
  automatic guide on iptv-org's public Israel list (no screenshot of its channels): 34 of 34 matched by id,
  iptv-epg.org's guide attached, 7 of 34 with a guide, Undo removed it; Guide Id… wins over the list's id; Find a
  Guide on the made-up list finds nothing. Translations: 43 texts × 72 languages. Next: Android and Samsung.
- ✅ **Release 0.5.7** published 2026-11-08 ([v0.5.7](https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.5.7),
  23 files; Android PR #3 and tag v0.5.7; the Samsung source 0.5.7): an update release. Online
  subtitles in every app (#67) with every free service asked for any file; Live TV in the library next to the
  video; hold for 2× (#64 → #66); Hide UI fixes (#65); the Android Live TV bar on a phone held upright; every
  platform at 0.5.7 in platforms.yml before the build (About's "Also on"), the wiki's Platforms page too.
- 🟡 **Every subtitle service, every file** (all the free subtitle services, in
  every app): the four free services answered
  (checked live: The Matrix on each); YIFY and Wizdom were skipped when the name didn't identify the video, so the
  OpenSubtitles fingerprint answer now names it (identityOfHash: the majority title, a guess otherwise) on the
  desktop, Android and the Samsung TV app, and each service's count shows under the search's title. Podnapisi is
  gone (no DNS), BSPlayer answers over HTTP only and failed, SubDL and SubSource need a key.
- 🟢 **"Also on" in About**: 0.5.6's line named 0.5.5 for the other platforms (platforms.yml was updated after
  the build). `release-check.py --release X.Y.Z` now fails until every platform in platforms.yml is at X.Y.Z, and
  docs/RELEASE-CHECKLIST.md says so (version, date and next of each platform, before the build).
- 🟡 **#67, online subtitles in every app** (every app on every
  platform, and how to get the OpenSubtitles key free): the desktop's search (subtitle_search.cpp,
  subtitle_providers.cpp) ported to Android (OnlineSubtitles.kt, RdOnlineSubtitlesSheet, the automatic search, the
  settings, OnlineSubtitlesTest 11/11; on the Android 16 emulator: Elephants Dream 30 found, one loaded in sync and
  back on replay, Sintel's English loaded by itself; KuchiSofts/vlc-redesign-android#2) and to the Samsung TV app
  (subonline.js, 25 tests; the preview: Sintel 91 found, the Hebrew one loaded by itself); OpenSubtitles.com with the
  user's own key on both; the desktop's From OpenSubtitles says how to get the key (72 languages); the wiki's
  Subtitles page has the steps for every app.
- 🟡 **#66 merged** (hold Space or the video for 2×, every check green, the Linux exit segfault fixed); **#65**
  merged with main (its MinimalView conflict with #66 kept both: the double-click setting and the hold), CI running.
- 🟡 **0.5.7** (an update release): SHR1F's pull requests: #62 merged (the design check on CRLF checkouts), #63
  (the subtitle scan's labels once per folder) after its checks, #64 (hold Space or the video for 2×) rebuilt in the
  interface only: vlc_player_ChangeRate and the rate from before, the saved rate set back when a media is left during
  a hold, the hold ending 2 s before the end, the player's own speed message taken off; holdtest.py 15/15 on the
  hidden desktop; "2× speed" in the 72 languages.
- 🟢 **Release 0.5.6** (2026-11-07, the owner's "upload"): the first update release, with the Windows installers
  (2026-11-07: an install for every user and an old copy update with them). Android: no crash on
  Android 5 to 10 (SubtitleCharset, Settings' window width, subtitle bidi), minSdk 21, RdCompat; a rotated
  screen no longer held by the last message. The in-app update checked end to end on the published 0.5.4 →
  0.5.5 (775 files, all as the zip but plugins.dat and the portable README, now version-free). VideoLAN at
  5e2c7454ec. Android 0.5.6 (versionCode 13105060). After the tag, VideoLAN's 2cb78ca89c (Qt contrib
  without tablet events, a contrib build flag that changes no 0.5.6 binary) merged to main: in 0.5.7. Published 2026-11-07 ([v0.5.6](https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.5.6)):
  23 files, the small updates 4.8 MB (x64) and 4.5 MB (ARM64) from 0.5.5; Linux and macOS from the release PR's
  CI (#61, the same tree as the tag; macOS smoke with the updater: 0 failures on both); SHA256SUMS signed.
- 🟢 **Release 0.5.5** (2026-11-07, the owner's "upload"): the last full release before update releases: macOS
  updates itself, Android TV lighter (the mini player's tick bound to the lifecycle, the header synced once per
  frame, no menu or dialog on a closing page), the library's lists without a time zone per item, every catalog on
  the current texts, VideoLAN at ad11e4bec1. Android on VideoLAN's latest with the version code from the version
  (13105050; 0.5.4 was 13070290: it installs over it, checked on the TV emulator), signed with the release key.
  The Samsung app 0.5.5 (unchanged). From 0.5.6: update releases (platforms.yml full: 0.5.5). Published 2026-11-07
  ([v0.5.5](https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.5.5)): 35 files, the small updates 5.6 MB (x64)
  and 5.7 MB (ARM64) from 0.5.4; the Linux and macOS files from the release PR's CI (#59, the same tree as the tag;
  macOS smoke with the updater's stage and swap: 0 failures on both); SHA256SUMS signed. The Android source tagged
  v0.5.5. Weblate: export run, already current (2,014 texts, no language losing any).
- 🟢 **Update releases** (2026-11-07, the owner's rule): every version is published; fixes and improvements as
  update releases (portable copies + what the apps update from; deltas from every version since the last full
  release; the Windows installers too, from 2026-11-07: an install for every user and an old copy update with them), full releases only for big changes (docs/RELEASE-CHECKLIST.md). make-release.ps1 -Update,
  platforms.yml full: / full_only, render.py keeps the README's buttons in step (they named 0.5.3 after 0.5.4),
  release-notes.py says so with the full release's link. Plan: 0.5.5 one last full release (the macOS updater must
  reach Macs, the Android version code needs an upstream merge), then update releases.
- 🟢 **VideoLAN merged to ad11e4bec1** (2026-11-07): 3 commits: packaging (the NSIS installer's architecture, a Qt
  contrib include) and egl_pbuffer's delete on the right display.
- 🟢 **Memory checked** (2026-11-07, toward 0.5.5): soaks on 0.5.4 (20 min mixed, 45 min minimized, seek-only,
  next-only, 25 min fast = 1,500 changes): threads, handles, GDI flat, clean exits; seeking flat; media changes warm
  up ~10 MB in the first ~100, then creep. A heap walk over 600 changes (after 300): ~2 KB/change in the NVIDIA driver
  (known, the display closed between media), QML objects awaiting the JS GC, and QTimeZone::systemTimeZone() rebuilt
  per library item (a registry read each on Windows): replaced by local time (the strings gone, 100 -> 0).
- 🟢 **macOS updates itself** (2026-11-06, toward 0.5.5, the owner's request with the rule "updates, not releases"):
  the updater takes the release's disk image of this Mac's architecture, checks SHA256SUMS.txt's signature with the
  Security framework (redesign_update_verify.h, loaded at run time like GnuTLS on Linux), and
  Contents/Resources/vlc-redesign-update.sh stages the image's app next to this one (codesign --verify --deep
  --strict, the same bundle identifier) and swaps it in once VLC has quit, then reopens where it was. No new texts
  (the updater's existing ones). The macOS launch test checks the signature on a real Mac (good / changed: bad) and
  stages and swaps the built image. Reaches users from 0.5.5 (0.5.4 and older have no updater on macOS).
- 🟢 **Translations refreshed** (2026-11-06, toward 0.5.5): po/vlc.pot made again from the source (no text lost, 3
  new from VideoLAN, 237 references updated, among them Player.qml -> PlayerView.qml), all 110 catalogs merged
  (89 had stayed on the 10-29/10-31 template), Weblate's translations put back over the merged entries (52), every
  catalog passes msgfmt -c, and po/redesign exported for Weblate (147,022 strings: the volume meter's texts and the
  newer ones are now offered in every language; only "Next: %1 · %2", no longer used, leaves). The Estonian
  translations of #53 kept.
- 🟢 **Release 0.5.4** (2026-11-06, the owner's "upload"): Android TV 1:1 with the Figma frames, checked frame by
  frame on a 1920×1080 TV emulator and a real Android TV 11 image (the window 0.9–2.0 % off, Settings 3.4 %, the
  players 1.3–1.8 %, Open Network Stream 0.91 %, New Playlist 1.94 %, the playlist menu's layout 1 px off), the
  design's menus and dialogs, the playlist and album pages in the window, the list rows, the remote's long OK for
  menus; phones and tablets checked unchanged. VideoLAN merged to da8cf042aa (32 commits; the player page renamed
  PlayerView.qml upstream, the redesign's own panes kept). Weblate PR #53 (Estonian) merged. One version on every
  platform: the Samsung app 0.5.4 too (unchanged). The Android release counter is at its last step on upstream
  3.7.2: the next Android release needs an upstream merge. Published 2026-11-06
  ([v0.5.4](https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.5.4)): 35 files, the small updates 3.6 MB (x64)
  and 4.0 MB (ARM64) from 0.5.3; Windows ARM64 package check, macOS (both, signed ad hoc, 0 failures) and Linux
  builds green; the release smoke test caught upstream's PartialEffect change (effectRect -> effectRects), fixed
  before the tag. The Android source tagged v0.5.4. Weblate: not exported this time: po/et.po lacks the volume
  meter's texts, and an export would remove the three Estonian translations of #53 from Weblate; next: msgmerge the
  catalogs (et first), then export. Next: 0.5.5 (fixes).
- 🟢 **Release 0.5.3** (2026-11-06, everything together, the owner's plan): the desktop on every platform, Android
  with the TV layout in the design (the welcome, Settings, the video and music players, details, search, the folder
  and playlist pages, About), and the first Samsung TV app, *Juxto Media Player* (then named *Redesign Player for TV*; no VLC code, so its own name
  and the designer's cat as its mark; the source and an install guide on the release). In it: the living cat and
  the TV-style information bar on every version, the volume meter, Settings > Video as the design, and three
  pull requests by @SHR1F (#49 the restored full screen held from the start, fixing #48; #50 video without waiting
  for the driver warm-up; #51 Settings lists fonts and drives only when asked), each checked on Windows (the #48
  strips reproduced on 0.5.2 and gone with #49; 35/35 formats; the Settings sweep unchanged). VideoLAN merged to
  1e8e165eb6. Published 2026-11-06 ([v0.5.3](https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.5.3)): 33 files,
  the small updates 7.7 MB (x64) and 15.3 MB (ARM64) from 0.5.0, 0.5.1 and 0.5.2; #48 answered and closed, #49–#51
  thanked; the Android source tagged v0.5.3. Next: 0.5.4 (fixes).
- 🟢 **Roadmap rewritten** (2026-11-03): ROADMAP.md in order (where each program stands, Next, each platform, the
  released versions newest first); 0.4.0's old "in progress" items that shipped folded into its entry, the open
  ones (signing, real-hardware tests) under Next; the README's roadmap paragraph at 0.5.2 / next 0.5.3. Merged
  branches cleaned on GitHub (22), the redundant upstream-sync PR #43 closed (its commit was in 0.5.2).

- 🟢 **The TV's cat and information bar on the desktop** (2026-11-04, in 0.5.3): the idle
  cat lives as on the Samsung TV (eyes, tail, right ear, in whole blocks; timers that run only while it shows) and
  the Live TV banner is the TV's information bar (full width on the control bar or the window's bottom, channel ·
  programme · side; right to left mirrored; the hours start first in Hebrew). Built and checked on Windows with the
  demo provider, LTR and Hebrew, dark and light.
- 🟢 **The volume meter** (2026-11-05, in 0.5.3, the owner's request): the volume's changes show in a card at
  the side of the window (speaker of the level, the bar's wedge, the percentage; 1.5 s) instead of "Volume: n %"
  and "Mouse Wheel Up" on the video; Settings > Audio > Volume indicator (Automatic = right, left in RTL; right
  side, left side, top right, top left). Translated in the 20 complete languages (po/redesign exported).
- 🟢 **Release 0.5.2** (2026-11-02, the owner's go): every desktop platform and the Android APK (0.5.2,
  versionCode 3070270, What's new in 62 languages); VideoLAN merged to 8a47770f63. In it: the Linux AppImage
  updater (PR #41), the Android fixes found by the real-phone and tablet checks (subtitles from Open Network
  Stream, the subtitle font through fontconfig names, a stream's long press, the mini player in right-to-left
  languages) and the first pass of the Android TV layout. Next: 0.5.3 (the Android TV player and pages).
- 🟢 **Release 0.5.1** (2026-11-01): every desktop platform and the Android APK (versionCode 3070260); Customize
  Player by drag and drop checked on a real tablet 2026-11-02.
- 🟩 **Linux VA-API without libEGL** (2026-11-01, merged in PR #38): the UHD 600 server (kuchi now in render) stopped with SIGSEGV in
  glinterop_vaapi (GLX gives an address for eglGetCurrentDisplay); the interop now needs a current EGL context
  (libEGL's eglGetCurrentContext). PR fix/vaapi-glx-crash.
- 🟩 **Thorough test round of 0.5.0** (2026-11-01): Windows (41 files / 35 formats, start 0.7–0.8 s, seek 0.2 s,
  every Settings page and switch), Android on the emulator (start 0.5–0.8 s cold / 0.1–0.2 s warm, onboarding, 35
  files). Found and fixed: the window shrinking at each minimized start; the Settings switches without a state for
  screen readers (PR fix/a11y-checkable).
- 🟩 **Checks after 0.5.0** (2026-11-01): the in-app small update 0.4.1 → 0.5.0 end to end (499 files, identical to
  0.5.0's zip, reopened), the Linux AppImage on the UHD 600 server (H.264/HEVC/VP9/AV1 to the end; VA-API not reachable
  there without the render group), a dialog tour by UI Automation with no QML warning; release-notes.py writes every
  platform's table; the Linux build frees the runner's disk too (a Flatpak export ran out of it). Android: its own update check (vlc-redesign-android c3e576f22), in 0.5.1.
- 🟩 **Release 0.5.0 published** (2026-10-31, tag v0.5.0, 32 files; the next version is 0.5.1): Windows x64 and ARM64, Linux, macOS and the first Android
  APK (signed with the release key, tested on a real phone without the storage permission: start, About, playback,
  pause, seek, end; a link from another app no longer asks for *All files access*). VideoLAN merged to c7834066e2.
- 🟢 **Repository review checked and fixed** (2026-10-31, PR #29): firewall netsh/cmd by full path, no wait for the
  UAC question at quit, updater checks, CI pinned/hashed/least-privilege, signing for both architectures, Tests
  workflow (ASan/UBSan parsers, update signature), Linux RUNPATH instead of LD_LIBRARY_PATH (dbus-launch works),
  20 system libraries out of the bundle, playback without VA-API; the name *VLC Media Player Redesign* after
  reading VideoLAN's trademark policy; private vulnerability reporting on.
- 🟢 **Android: the designer's 7 ideas** (sync timeline, series preset, waveform cache, seek previews, pins with
  Edit Sidebar, profiles, last icons), every new text in every language, the name; tour 0 ANRs / 0 crashes.

- 🟢 **The designer's last ideas on the desktop** (2026-10-31, branch `feature/designer-gaps`): every idea of
  Juxtopposed's video now exists: pinned folders and playlists in the sidebar, online subtitles for a whole
  folder/season/playlist (the player's finder made a per-video engine, `subtitle_search`, shared by both), the
  shortcut under each OSD message, the output device chooser outside Windows; a rare ML assert at quit fixed.
  Tested on screen (hidden desktop): pin/open/unpin/delete, A/Up/F7 messages, the device section with waveout,
  9 videos searched (6 linked and loaded on play); launch test 0 failures; 20 new texts in 72 languages.
  🟡 The same ideas on Android (7: sync timeline, series preset, waveform, seek previews, pins, profiles, icons).

- 🟩 **Issue #30** (2026-10-31): the startup volume stopped at 125 % (mmdevice-volume's range and the settings field);
  both go to 200 % now, fixed through a PR. VideoLAN master merged up to c7834066e2 (AV1 captions).
- 🟡 **Tests on real Linux PCs** (2026-10-30): the released 0.4.1 AppImage on two Intel servers (Iris Xe; UHD 600),
  as a user: version, H.264/HEVC/VP9/AV1 to the end, VA-API (iHD) for H.264/HEVC, Live TV, the Qt interface under
  Xvfb with no QML warning. Found and fixed: on the UHD 600, H.264 stopped VLC (hw_first reloaded with threads and
  tried the hardware again: libavcodec 60's hwaccel_threadsafe assertion) — software once the hardware failed;
  the pipeline cache warning at a first start. The Flatpak is built and tested in the Linux workflow.
- 🟡 **0.5.0 and the Android app** (2026-10-30): the version is 0.5.0; first the Android app to its first release
  (the HTTP/1.0 guide, a leak of three screens, parity of the light theme, borders and icons, 9 languages). The
  roadmap shows the progress of each program, and the wiki has the same on its *Roadmap* page (the upload check
  keeps them alike).
- 🟢 **0.4.1 released with Windows on ARM64** (2026-10-30): a native ARM64 installer and zip for Windows 11 on
  ARM64 (`vlc-redesign-0.4.1-winarm64-setup.exe`, `vlc-redesign-0.4.1-winarm64.zip`), tested on GitHub's ARM64
  runner (every binary ARM64, the plugin cache, the window, a clip to its end, a clean quit; the installer installs,
  starts, plays and uninstalls); not yet run by hand on an ARM64 PC, no small update to it this time. Windows x64
  (small updates from 0.4.0, 0.3.1 and 0.3.0), Linux and macOS numbered 0.4.1. **Next: 0.5.0** (the new features).
- 🟢 **Android: own package name, no VideoLAN nightlies, 61 languages complete** (2026-10-30): the app id is
  `org.kuchisofts.vlcredesign` (was VideoLAN's `org.videolan.vlc`: no install beside VLC, no publishing); the
  nightly updater of VideoLAN (a first-start question, two settings) is off; 1,263 texts of the last rounds
  translated in 61 languages (built, Hebrew checked on the emulator). Left: 14 barely translated languages.
- 🟢 **Android Live TV guide: the day under the buttons** (2026-10-30): on a phone the grid shows half of the hours and
  the day was taken half the full window ahead (after *Now* at 22:40: *Tomorrow*); now the middle of what shows.
  Checked on the emulator at 22:40: Today, Later Today, Later Tomorrow, Now Today.
- 🟢 **Android Live TV: a guide from a server that answers in HTTP/1.0** (2026-10-30, not reproduced since: 10 loads in
  a row against three variants of the HTTP/1.0 test server all succeeded; a failed download now logs its stack in
  debug builds). First seen: the
  download ends with "unexpected end of stream" (38 KB guide; the playlist and the logos of the same server load).
  The server sends it all (raw clients on the emulator get every byte, fast or slow; a lingering close changes
  nothing); HTTP/1.1 works. A retry on a fresh connection did not help and was dropped. Next: the exact exception
  (the client of Android) and a test against a real HTTP/1.0 server.
- 🟢 **Windows on ARM64: cause found and fixed, released in 0.4.1** (2026-10-30): fail-fast 0x26 = FAST_FAIL_INVALID_LONGJUMP_TARGET in Qt's
  rasterizer (QRasterPaintEnginePrivate::rasterize → qgrayraster longjmp, named with a release build and its PDB);
  -mguard=cf makes lld write a longjmp target table llvm-mingw never fills. Linked with --no-guard-longjmp; the
  installer test skips Inno's x86 uninstaller. Passed on the ARM64 runner.
- 🟢 **0.4.1 started and released** (2026-10-30, fixes; the new features stay for 0.5.0): the version is 0.4.1; first Windows on ARM64 (crash at start on a real ARM64
  runner, fail-fast in the Qt plugin after the media library starts; one installer binary not ARM64), then the
  Android fixes of the demo recording and the Flatpak.
- 🟢 **0.4.0 ships on three platforms** (2026-10-30): Windows x64 (setup 59.4 MB, zip 107.8 MB, small updates),
  Linux x86_64 and ARM64 (.deb, .rpm, AppImage, tar.xz, the Live TV packages, `SHA256SUMS-linux-*.txt`; no Flatpak
  yet) and macOS Apple Silicon and Intel (two `.dmg`, signed ad hoc). `platforms.yml` has Windows, Linux and macOS
  released. 🔴 **Windows on ARM64 moved to the next version**: in the 0.4.0 tests on a real ARM64 Windows runner it
  opened its window and stopped a few seconds later (a crash in the Qt interface after the media library started),
  and one of the installer's 400 binaries was not ARM64. Until then the x64 build runs on Windows 11 ARM64 under
  emulation.

- 🟢 **Release 0.4.0 prepared** (2026-10-29): VideoLAN's master merged to `9f393e5719` — **6 commits behind before**
  (HDR static metadata in the swap chain and VideoToolbox, the legacy MinGW check of `d3d11_surface` removed; its
  `CAN_PROCESSOR` guards dropped from our scaler and leak fix too, or they would have compiled out), **0 after**; the
  public `main` (PR #12) and the PR branches #11, #13, #20, #21, #22 merged into `redesign`, so the upload closes
  them; `po/vlc.pot` regenerated, 110 catalogs merged (`msgfmt -c` clean), `po/redesign` 1,991 texts × 72 at 100 %;
  `docs/wiki/Install-and-Update.md` was never in the repository (`.gitignore` `install-*`), now tracked; CHANGELOG
  dated, wiki and `platforms.yml` at 0.4.0. Built and tested on the merge and on the release package: the launch test
  (0 failures, no QML warning), pause, seek while paused and quit on full, video-only and audio-only files (clean
  exit), the d3d11 scaler converting 1080p to 360p; make-release: setup 59.4 MB, zip 107.8 MB, small updates from
  0.3.1 and 0.3.0 (26.1 MB) and 0.2.6 (35.3 MB) applied and checked, SHA256SUMS signed. Left: the upload.

- 🟡 **Desktop polish before 0.4.0** (branch `feature/desktop-polish`, 2026-10-29):
  - 🟢 Icons at 125-200 % (`3673a7a74d`): the QML named them by their old PNG files; Qt 6 draws an image at the
    device pixel ratio only when the URL *as written* ends in `.svg` (the interceptor's `.svg` comes too late), so
    every icon was drawn for 100 % and stretched. Named by their SVG now. Queue icon strokes (coverage per row):
    200 % `19 57 76 76 57 19` → `50 100 100 50` (exact); 100 % unchanged `76 76` = Figma's 75/75 (`#737373` /
    `#4D4D4D`). The 1.9 px of the light-theme audit was the PNG build `g6da8c7cd1a` (before `f637ae1bfa`).
  - 🟢 At 125 and 150 % the strokes sat on fractional device pixels (logical × 1.25/1.5): 150 % `32 81 81 32`.
    Fixed in `feature/integration2` without moving any item: an SVG icon drawn at its size whose size × ratio is
    whole is drawn unfiltered (`smooth: !VLCStyle.redesign.svgExact(width, height, Screen.devicePixelRatio)`,
    69 icon items), so its texture lands 1:1: queue icon 125 % `19 100 69 | 95 95`, 150 % `63 100 63 |
    13 100 100 13` (the SVG as Qt draws it), 100/175/200 % unchanged, dark and light. Not by `source`: an
    IconImage's `source` read in its own binding is not followed once it changes (the bar's icons stayed
    filtered). Image-provider icons (`image://svgcolor`) stay filtered. Settings sidebar and crop link icons at
    100 %: same ink as Figma (sidebar 82/79/120/48/115/78 vs 81/79/121/47/116/78; link 64 vs 66), the link icon
    sits half a pixel higher than in the frame (two 76 % rows where Figma has one full + one partial).
  - 🟢 Classic windows' borders (Open Media, Media Information, Help; Convert = Open Media): DWM border
    `#4C4A48` set in both themes (logged with `DwmSetWindowAttribute` under cdb; Windows does not return it),
    dark mode flag per theme, round corners. Open Network Stream is drawn in QML: 1 px `#4C4A48`, dark and light.
  - 🟢 Cast panel keys (fake Chromecast only): Tab, then the arrows go row by row; Down on *Show the video here
    too* went nowhere, now goes round to the first row; opened from the keyboard the first row has the keyboard.
    With the fake Chromecast chosen, the switch is greyed and skipped, with its note. Opened with the mouse,
    arrows stay VLC's hotkeys until Tab (the interface's rule: keys go to an item with visual focus).
  - 🟢 Quit: 2 of 10 tour runs hit `assert(medialib)` in `MLBaseModel::setMl` on quit (a binding gives the models
    a null `MediaLib` while the interface goes down; debug builds show the CRT assert dialog and never exit). Fixed
    2026-10-30 (`f633907cb6`: the model keeps the library it has); every later quit test exits cleanly.
    46 plain quits (window close, rc quit, `--vout=dummy`, `QT_QUICK_BACKEND=software`, after the library pages,
    light theme) all exited 0. A full dump is kept locally (not in the repository).
  - 🟢 DLNA live channels (`96287f0157`): a restarted picture goes on in the same stream (one stream per channel,
    was two); the first stream of a channel waits up to 3 s for its sound and picture (a cast on a playing channel
    sent both: PIDs 100 + 200, 3 of 3 runs). Fake DLNA TV, Pluto TV.
  - 🟡 A cast started on a playing live channel can stall the adaptive demuxer (seen once on the old build:
    `fakeesout restarting`, nothing sent for 60 s); not seen in 4 runs since. Pluto reports itself seekable, so
    restarting live inputs on a renderer change was dropped (untested path).

- 🟢 **One app icon everywhere: the designer's** (branch `feature/app-icon`, 2026-10-29; Android: its own
  `feature/app-icon`). The owner's rule: every program and app uses Juxtopposed's app icon. The design has no
  separate app-icon frame; its icon is the logo (the orange cone of the Icon set 42:356, Frame 4, also the
  onboarding's), `design/icons/svg/logo.svg` (the Figma export, its SHA-256 checked). Our old icon put that logo
  on a `#191919` card with a `#373737` line, which the design doesn't have: replaced by the logo as drawn.
  - 🟢 `extras/juxtopposed/make-app-icon.py` draws every size from the vector, hinting 16-40 px:
    `vlc.ico` (16, 20, 24, 32, 40, 48, 64, 96, 128, 256 PNG), `macos/AppIcon.icns` (16 ... 512@2x, copied by
    `macos-build.sh`; no more rsvg/sips), hicolor 16, 22, 24, 32, 48, 64, 128, 256, 512 + SVG (installed by
    `share/Makefile.am` and `linux-packages.sh`), the XPMs, the UPnP server's and the web interface's icons, the
    site's `favicon.ico` and touch icon. The installer's `setup.ico` and side mark (was a play glyph) are the
    same icon (`make-art.py` uses the script). The start page, player background and update notice draw the
    logo in place of upstream's cone; the seasonal cones are off (`qt-icon-change` kept, no effect).
  - 🟢 Checks: the vector is pixel-identical to the Figma export at 1024 and 2048; renders match Figma's own
    frames (onboarding 141 px, title bar 24 px) within 0.5/255; vlc.exe's compiled icon resource is
    byte-identical to `vlc.ico` (windres + MinGW of the build image). Contact sheets (dark/light, 100/150/200 %)
    in the QA folder `app-icon/`. A full Docker rebuild waits for disk space on the build drive.
- 🟡 **Issue [#10](https://github.com/KuchiSofts/vlc-redesign/issues/10)** (branch `feature/issue10`, both apps,
  2026-10-29): open state of the buttons (accent icon on an accent tint, no border, 120 ms; `IconToolButton.active`)
  on the player bar, the top bar and Live TV; Ctrl+wheel over the video sizes the subtitles (VLC's steps, 25-500 %,
  toast), elsewhere zooms the interface (new shortcuts `qt-key-intf-zoom-in/out`), Ctrl+0 through the interface,
  Shortcuts takes wheel turns, libass follows the size live. 4 texts in the 72 languages (msgfmt -c passes, the
  xgettext pot matches). Android: done and checked on the emulator (open state, Ctrl + wheel, Ctrl+0, slider,
  Hebrew; ASS keeps its size under libvlc 3). Desktop built in Docker and tested on Windows: Ctrl+wheel over the video 100 > 120 > 200 % with the toast, ASS follows live, over the player's library it zooms the interface (fixed: the library is drawn over the video), Ctrl+0 back to 100 %, Shortcuts shows both pairs and takes a Ctrl+wheel turn (conflict asked), open state on settings, tracks, the menu and the library button in dark, light, Hebrew at zoom 2; no new QML warning.

- 🟡 **macOS and Windows ARM64 ready for 0.4.0** (branch `feature/mac-arm-final`, 2026-10-29):
  - 🟢 macOS unified title bar in code (`maininterface/macos_titlebar.cpp`): the system frame kept, its title bar
    transparent and untitled, the content under it; the top bars start after the traffic lights; no redesign
    window buttons on macOS; `qt-titlebar` off by default there too. Compiled for macOS for syntax only (Qt 6.8.3
    headers, both `objc_msgSend` branches); 🔴 its first run on a Mac is the public CI at the upload.
  - 🟢 macOS app: Live TV add-on required (`-t` without), 20+ translations, README, licences, credits and the fonts'
    OFL in `Resources`, every Mach-O verified signed. `macos-smoke.sh` checks them plus the icon, the About badge,
    the Live TV plugin loaded and the unified title bar, and captures the main window light and dark and About.
  - 🟢 macOS CI: free on the public repository (every pull request and push to main); private only by hand, Apple
    Silicon only, 40 minutes at most (about 150-250 of the 2,000 monthly minutes); none before 1 November.
  - 🟢 Windows ARM64 checked statically (`ci/pe-check.py` on the integration build): 399 binaries all ARM64, every
    import in the package or in Windows (Vulkan's loader from the graphics driver, as on x64), Qt and its QML built
    in, About badge *Windows ARM64*, Live TV add-on, 100 translations, credits; 21 x64-only plugins are upstream's
    (OpenGL, NVDEC/QSV/AMF, x86 SIMD, projectM), 2 ARM64-only (NEON/SVE deinterlace). No 0.4.0 ARM64 installer
    built yet: the `.iss` installs the package's files plus the Live TV component.
  - 🟢 `install-test-arm64` job (public repository, `windows-11-arm`): the installer made and installed silently,
    every file checked, the ARM64 smoke test on the installed copy, screenshots of the main window and About,
    uninstall. 🔴 Runs first at the upload.
- 🟡 **Last desktop issues before 0.4.0** (branch `feature/leftovers`, 2026-10-29): Live TV's keys win over VLC's
  hotkeys while a channel plays (`MainCtx.keysBeforeHotkeys`; Page Up/Down, digits, Backspace, Enter, I; in
  Settings › Shortcuts, group *Live TV*); Backspace with an empty navigation history no longer ends VLC; the
  library panel of the player is made asynchronously (the `Player.qml:85` QML error); the Capture Device lists line
  up; untranslated texts keep their punctuation at their end in right-to-left (left-to-right marks, `.ui` texts
  through the translator). Checked on Windows with posted keys and with real `SendInput` keys in a test window in
  front (Page Up, Page Down, Backspace, digits, a number erased: 5/5 in English, Hebrew and with real keys); the
  real wheel changes the volume over the video and over the slider with the default output (1.0 → 1.1 → 1.0),
  Ctrl+T, Ctrl+P, Ctrl+N open their dialogs. Found in the end-to-end pass and fixed: the guide's
  `original-air-date` shown as the episode (Pluto TV), a QML error when *Open Folder* opened its system dialog from
  the menu (zoom 2). The two items left there are done in `feature/integration` (below). End-to-end pass of 0.4.0:
  [0.4.0-ui-audit.md](qa/0.4.0-ui-audit.md).
- 🟡 **Integration of 0.4.0** (branch `feature/integration`, 2026-10-29, every feature branch merged):
  - 🟢 The `QQuickItem::stackAfter` warning of Customize Player at zoom 1.5/2 came from the bar's customize lines
    (Repeater delegates that reparented themselves), not from `DashedRect`; fixed, none in the zoom 1.5 and 2 tours.
  - 🟢 Translations: `po/vlc.pot` had lost the 375 texts of the `.ui` forms (the classic windows read English in
    every language: *Capture mode*, *Device Selection*, *Show more options*...), and 37 files of the redesign were
    missing from `po/POTFILES.in` (Live TV, Settings › TV, the redesigned dialogs, Edit Sidebar). Both fixed
    (`translations/ui-pot.py`, a release-check test); the 207 new texts translated in the 72 languages, `msgfmt -c`
    clean in all 110 catalogs. `po/redesign` waits for the Weblate export.
  - 🟢 Builds: Windows x64, Windows ARM64 (built, not run) and Linux x86_64 (Qt 6.8.3). Windows x64 checked end to
    end in a portable test copy (tours in English and Hebrew, dark and light, Settings, zoom 1.5/2, About with its
    badge and the designer credit, the TV page with Pluto TV and Plex, a Windows-1255 Hebrew subtitle): no QML
    warning. Linux under Xvfb: start, Home, TV, Settings, About, a clip, quit, no QML warning. macOS not built.
    Details: [0.4.0-ui-audit.md](qa/0.4.0-ui-audit.md#integration-build-branch-featureintegration-2026-10-29).

- 🟡 **Upstream and the audit's leftovers** (branch `feature/upstream-final`, 2026-10-29): VideoLAN's master
  merged to `12023233ef` — **4 commits behind before** (`32b160d9e9` → `e0baa29690` mpg123 1.33.7 and its ARM64
  FPU patch, then `12023233ef` Qt moc include dirs and a medialibrary header), **0 after**, no conflict, nothing of
  ours changed. Fixed: Live TV's *All* counted the hidden adult channels (5,891 vs 5,881); the automatic online
  subtitles load by themselves only for a hash match or a sure title (`silent.mp4` → *Silent Hill* is now only
  listed); a channel address that is a playlist (Plex catch-up parts) left a library entry named by its token
  (`src/playlist/preparse.c`); accessibility (UI Automation sweep: every control named but the Settings search,
  dialogs named by their title, Tab out of multi-line fields); the 303 PNG icons removed (every one had its SVG of
  the same size; the originals stay in `design/icons`); the GPL source archive in `make-release.ps1`
  ([SOURCE.md](SOURCE.md)); the 0.4.0 release notes drafted. Proven on the Windows x64
  build: the 7 UI tours, the IPTV parser test (Qt 6.8.3, Docker: PASS), the subtitle corpus (212/212), the
  pause/seek regressions (0 late, 0 dropped, clean quits), the border sweep, right-to-left captures.
  Details: [0.4.0-ui-audit.md](qa/0.4.0-ui-audit.md#upstream-merge-and-leftovers-branch-featureupstream-final-2026-10-29).

- 🟡 **Subtitle quality** (branch `feature/subs-quality`, for 0.4.0): measured first on Windows (d3d11, 480p,
  720p and 1080p sources in a 1440×1000 window and full screen 2560×1440): SRT and ASS were already rasterised at
  the display size (the same crop whatever the source size), picture subtitles were blocky with the point,
  processor and super resolution upscalers (fixed: a sampler of their own). Encodings: a detector for 28
  encodings (`modules/codec/subs_charset.c`) in the subtitle and WebVTT demuxes, subsdec and the seek bar's cue
  reader, 212/212 corpus files right (glibc and GNU libiconv); in VLC, legacy SRT, ASS and a Matroska track
  in Windows-1255 read right with an English interface. ASS right-to-left lines follow the Unicode bidi algorithm
  (libass base direction from the text). Fonts: every script of a mixed test file drew with the system fallback
  (no empty boxes; emoji in black and white). CPU while playing 1080p with SRT or ASS: 2-5 % of one core, as
  before. Left: Linux and macOS outputs only read in the code
  (OpenGL samples subpictures bilinearly, the macOS sample-buffer display draws them in backing pixels), HiDPI
  above 100 % not run (one 100 % screen here), Android (separate code base) listed in the report.

- 🟢 **macOS builds and runs** (2026-10-29): Apple Silicon (macos-14) and Intel (macos-15-intel) both build, make
  their `.dmg` and pass the 9 launch checks (signature, headless playback, the Qt interface loaded and playing,
  no QML warning, clean quit, no crash report); a screenshot shows the library on macOS. Seven fixes on the way
  (workflow env, configure checks, ncurses, prebuilt SDK paths, Qt SQL drivers, signing of the plugin cache and
  other non-code files, an updater `#else`). Left: the unified title bar (done in code in `feature/mac-arm-final`,
  above) run on a Mac; the Intel job needs more than 75 minutes.
- 🟡 **Window borders** (branch `feature/borders`): every QML dialog, menu, panel, dropdown list, tooltip and card
  over the interface draws the main window's 1 px frame (`Widgets.RedesignWindowBorder`, token
  `color.dark.windowBorder` / `color.light.windowBorder`, `#4C4A48`: what Windows 11 drew around the main window in
  both themes), inside its outline and over a title bar that reaches the edges; the main window, the classic
  windows, the QMenus and the "could not start" window get the same colour as DWMWA_BORDER_COLOR
  (`RedesignMenuStyle::windowBorder`). Where the system draws no frame (Linux X11 and Wayland, macOS with the
  interface's own title bar) the main window draws it itself (`MainInterface.qml`) and the widget menus paint it
  (`PE_FrameMenu`, also on Windows 10). Checked 2026-10-29: Windows build (main window, main menu, sort menu, About,
  Keyboard Shortcuts, Settings: `#4C4A48` in dark and light); Linux Qt 6.8 build under Xvfb/X11 (main window on
  all four sides, main menu, sort menu, tooltips, the welcome card, dark and light). Not run: Wayland (same QML
  path), macOS (CI only). Merged; build 13: the ⋯ menu, Network stream, Keyboard Shortcuts, Customize Player,
  Settings and About framed on all four sides.
- 🟡 **Live TV** (branch `feature/iptv`): an add-on of its own, `modules/misc/iptv` (`libiptv_plugin`, QtCore,
  capability `iptv`, the JSON API of `include/vlc_iptv.h`): M3U, Xtream Codes and XMLTV readers, downloads through
  VLC's access modules, the cache on disk, the guide's descriptions kept on disk, catch-up addresses, the catalog
  (built in, a newer one daily). The interface (`modules/gui/qt/iptv`) only looks the plugin up
  (`module_exists`): the TV page (channels, guide, films and series), the sources dialog with the catalog, the
  player's banner, number entry and channel list, Settings > TV. `iptv-enabled` on by default; the installer's
  *Live TV (IPTV) add-on* component leaves the plugin out. A channel zapped makes no library entry
  (`src/player/medialib.c`: no external media for a `no-save-recentplay` item). Test:
  `extras/juxtopposed/iptv-parsers.cpp`; the catalog (118 playlists, 157 guides, verified 2026-10-28). Merged into
  `redesign` 2026-10-29. Left: a "no sound" report (not reproduced), translations, light/RTL captures.

- 🟡 **Final check before 0.4.0** (2026-10-28): VideoLAN's master merged to its latest then (`32b160d9e9`; now
  `12023233ef`, above), `feature/linux-pkg` and
  `feature/macos` merged; the redrawn tool windows looked at in build 10 (Media Statistics did not load: Canvas,
  fixed; Folder information: native path, no time-zone name); the Visualizer opens from Audio › Visualizations and its
  button over a visualization. Build 11 found Media Statistics still not loading (its graph's `top` clashed with
  Qt Quick's own); build 12 checked: Statistics with its live graph, Folder information, no QML warning.
  Every upload now passes `release-check.py` ([RELEASE-CHECKLIST.md](RELEASE-CHECKLIST.md)). The new texts are
  in the 72 languages (1,790 Weblate texts, all at 100 %); the check passes 22 of 22. Left: the upload.
- 🟡 **macOS** (roadmap step 7, branch `feature/macos`): `macos-build.sh` (prebuilt contribs, Qt 6.8.3, the Qt
  interface only, `VLC Redesign.app`, `vlc-redesign-X.Y.Z-macos-<arch>.dmg`), `build-macos.yml` on Apple Silicon and
  Intel runners with a launch test, macOS fixes in the code (title bar, menu bar, ⌘ hotkeys, fonts, updater)
  ([§9](#macos), `extras/juxtopposed/macos/README.md`). Merged. Left: push, the first CI run and its fixes, decision 3.
- 🟡 **Windows on ARM64** (branch `feature/winarm64`): the package builds (`win64-docker.ps1 -Arch aarch64`, every
  binary ARM64), `make-release.ps1 -Arch aarch64` makes the installer, zip and small updates, the updater keeps
  each architecture to its own files ([§9](#windows-on-arm64)). Left: merge, the ARM64 smoke test of the Windows
  build workflow (`windows-11-arm`), a run on a real ARM64 PC.
- 🟡 **Platforms and website** (roadmap step 5, branch `feature/platforms`): `platforms.yml` rewritten as the single
  source (status, version, date, next, download files, page), `extras/juxtopposed/platforms/render.py` renders it
  into the README's platform bar and table, `site/` (the website: OS detection, every platform, screenshots, the
  design credit), the *Also on* line of the release notes and of About; the Platforms workflow deploys the site.
  Left: merge, enable GitHub Pages (Source: GitHub Actions), check About in a build.
- 🟡 **Roadmap step 6, design tokens** (branch `feature/tokens`): `design/` exported (`design-1.0`: tokens.json,
  icons, fonts, CSS/Android/Swift files) with `design/tools/check_qml.py` in CI, passing. The export found
  differences between §6 and the code (listed in §6); they wait for a decision. Settled 2026-10-28 (branch
  `feature/light`): the light values the colour map overrode (228 calls, [design/light-theme.md](../design/light-theme.md))
  and the classic dialogs' light title bar (`#DEDEDE`, as the QML dialogs).

- 🟡 **0.4.0** (was 0.3.2; renumbered 2026-10-29 for the size of the release): the open issues. [#9](https://github.com/KuchiSofts/vlc-redesign/issues/9): the playback speed and
  teletext buttons never loaded on Windows (`Popup` without its import), so dropped on a bar they left an
  invisible slot; fixed, and a control that fails to load shows a placeholder that can be dragged out.
  [#8](https://github.com/KuchiSofts/vlc-redesign/issues/8): VLC master merged (110 commits; conflicts in mmdevice,
  MainCtx, PIPPlayer resolved). Both checked in the build: the speed button shows "1x" in the bar and dropped from
  Customize Player it lands framed and removable; no QML warning in a full UI tour.
- 🟢 **The review report (105 bugs)**: checked one by one and fixed in four groups (installer and tooling, core,
  Qt C++, QML); see the changelog. Checked in the build: SD colours (red 254,0,0 instead of 239,4,0; HD and HDR
  unchanged), the package check, a UI tour without warnings. Still to test by hand: casting on the real test TV, the
  all-users installer, an update from 0.3.1, the proxy exceptions, Linux builds.
- 🟡 **Weblate**: every language has all 1,723 texts again (7,093 translated, `msgfmt -c` clean in all 110
  catalogs), about 80 wrong catalog translations fixed, the volunteers' Estonian and Swedish merged, 12 texts that
  stay the same in every language flagged `ignore-same`. The lock of 2026-10-27 (Weblate couldn't push: no
  credentials) is gone: the component now goes through the Hosted Weblate GitHub App (vlc-redesign only) and is
  open again. Left: the push of `main`, from which Weblate reads the new files.
- 🟢 **0.3.1, a small update** (build 215, released 2026-10-25): what follows, for the copies of 0.2.4 and later through
  the in-app update (only the changed files).
- 🟢 **Bar panels open above their button**: Effects, VLC Settings and HDR now open above the bar, aligned to
  their button, exactly as the languages and tracks: a click outside or on the button closes them, the video
  doesn't pause or dim (BarPanel, any button of Customize can use it). Checked on build 208: open, close by the
  button, close by a click outside, one after another, the playback state never changed.
- 🟢 **Subtitle languages that learn**: each pick counts (fading x 0.9 a pick), the list orders the picked languages
  first ("Often used"), and a language picked ~3 times becomes the third automatic one. Checked on build 208: after
  German picks, German moved up, was marked, VLC's sub-language became `eng,deu`, and a video without English
  opened with its German track by itself.
- 🟢 **Setup's Languages page**: interface language (English, British English and the 72 others) and default subtitle language, the right-to-left toggle
  for a right-to-left language; `/UILANG=` `/SUBLANG=`. Checked in the wizard (Hebrew: the subtitles followed, the
  toggle showed), cancelled before installing.
- 🟢 **"Subtitl…" fixed**: the tab names of the tracks panel are no longer cut short (build 205).
- 🟢 **README**: a 56 s tour of the smart features (HyperFrames, from real captures; animated WebP + MP4), twelve
  feature pictures, the platforms; the wiki documents every option (33 pages). **Redone 2026-10-30**: download
  buttons for every 0.4.1 file, ten animated highlights, the films of each platform, download table, roadmap, docs
  index, build, credits; checked rendered in light and dark.
- 🟢 **The crash at shutdown on GitHub's runner, found and fixed (2026-10-29, PR #21)**: the launch test ended with
  `0xC000041D` in 4 of the last 5 runs. The dumps showed a `WM_NCHITTEST` reaching `CSDWin32EventHandler` (the title
  bar's native event filter, upstream code) after `MainCtx` and its CSD button model were deleted: the handler is a
  child of the window, which outlives the interface. The runner's mouse rests over the window; here it never did,
  so 110 local runs passed. Named by matching the stripped CI binary against a local unstripped build (the static Qt
  code is identical once call targets are masked). Reproduced on a hidden desktop by sending hit tests while VLC
  quits: 7 of 8 crashed before, 0 of 6 after (`0xC000041D` or heap corruption `0xC0000374`). Fix: the handler is
  deleted with `InterfaceWindowHandlerWin32` and keeps `QPointer`s (here and on main). CI: full dumps instead of
  minidumps, and the symbol maps of the stripped binaries as an artifact (main only: this branch's workflow differs).
- 🟢 **Languages**: 72 languages and British English cover the whole interface: every language the list offers
  (the last 13 done on 2026-10-25; in build 197 and later). VLC's other catalogs follow as "(partial)".
- 🟡 **The direction comes with the language**: choosing a right-to-left language (in Settings, the classic
  settings, or the installer) lays the interface out right to left at once, and *Layout direction* under it still
  changes it. Each catalog says its direction (the "layout direction" entry), so a new translation can be right to
  left. 🟢 Checked on build 196: Arabic chosen in Settings mirrors everything at once with *Right to left* selected,
  kept after a restart; British English then lays it out left to right (its texts: fixed in build 198).
- 🟡 **Translators**: a language file added to `locale\` appears in the language list by itself, and
  [TRANSLATING.md](TRANSLATING.md) explains how to translate, try and send a language. In build 196.
- 🟢 **Subtitles**: the player's subtitle panel gets *Position* and *Size* with − and + (Position in steps of 1 % of the
  picture). Both apply live and are kept. Settings' subtitle font, colours and size now reach the video already playing,
  from its next line; the font is picked in a list of the fonts installed (a field to type a name in before; build
  200). 🟢 Checked on build 196: +5 % and 130 % move and enlarge the subtitles on the video at once and
  are saved (that they came back at the next start was the profile bug below). The menu fades while they are moved
  (it covered them).
- 🟡 **Performance pass**: baseline of build 195 measured (start, menus, Settings, dialogs, the 3,000-song library,
  scrolling). Real costs: Settings froze 115–190 ms at each opening, Keyboard Shortcuts 125–150 ms, Customize 60–85 ms,
  the Tracks page 45–60 ms of layout as it opens. The Artists "stall" of the scroll test is the end of the list
  (nothing to draw), not a freeze. Timing lines in a probe build (never committed) showed where the time goes.
  - 🟢 The two dialogs read their options once as they open, not twice: Shortcuts 142 → 66 ms, Settings 155 → 134 ms
    (medians of A/B runs, build 196 against 197; memory the same).
  - 🟢 Keyboard Shortcuts sorted its rows translating the names of its groups at each comparison: ranked once, the
    dialog opens with a 20 ms freeze (b197: 67 ms, b196: 142 ms).
  - ⚪ Settings: making only the rows of the lists shown (by their visibility) changed nothing measurable (133 vs
    138 ms): reverted. Each part of the dialog timed alone (build 199): the whole dialog ~93 ms, its options model
    ~20, each of its four option lists made its own table of labels (~10 ms each), the rows of the two lists hidden
    on a page ~9 ms each.
  - 🟢 One table of labels for the four lists, and no rows for the hidden lists (an explicit condition): Settings
    112 → 92 ms freeze, 147 → 122 ms settled, 3 MB less (b199 → b200). Full report: [PERFORMANCE.md](PERFORMANCE.md).
- 🟢 **Performance and memory pass 2 (2026-10-29, Live TV, soaks, CPU)**, details in [PERFORMANCE.md](PERFORMANCE.md):
  - 🟢 Live TV guides read once into an index: guide ready 0.5–0.6 s after a start instead of 3.9 (216 MB guide;
    5,891 public channels: 3.8 → 0.6 s), the start's CPU 4.9 → 1.1 s; the description file left at every start
    (13 MB a guide) deleted; sources refreshed together (each guide read once, 6 → 4 readings on a cold start of
    two sources); unreachable logos asked again after an hour.
  - 🟢 The guide crashed VLC moving through the hours (3 of 3 runs): the answers' JavaScript callbacks were copied
    and freed on the worker thread. Fixed; the guide asks for its rows at once, keeps its cells and draws them
    without a clip each (16 moves: 5–6 → 3.4 s of CPU, freeze 220 → 70 ms; scrolling: render thread −25 %).
  - 🟢 Soaks flat: 1 h of playback, 300 channel switches, 800 dialog openings (levels off at +5 MB), 203 page
    switches, 40 theme switches (memory, handles, GDI/USER, threads). Idle CPU ~0 % (0.08–0.23 %); paused 0.9 %
    is upstream's 80 ms redisplay (left). Zapping ~0.95 s is the provider's network (network caching changes nothing).
  - 🟢 Page Up/Down and the digits of the TV banner win over VLC's hotkeys while a channel plays (0.4.0,
    `MainCtx.keysBeforeHotkeys`, checked with real keys). ⚪ Open: the guide's fast scroll still keeps the render
    thread busy (−25 % above).
- 🟢 **Casting (2026-10-25, build 202, fake Chromecast)**: a click on the casting screen plays or pauses (it did
  nothing), a double click toggles fullscreen, the wheel changes the volume (it did nothing); a subtitle changed
  while casting is noted in the top corner where reading starts ("Subtitles on the TV: …", 72 languages). Taking the
  subtitles off no longer makes the TV load the stream again (Chromecast; DLNA already kept it), a subtitle added to
  a converted video goes into the running conversion, and the font, colours, outline, shadow, bold and position of
  the subtitles burnt into a cast follow Settings while the film plays. Limit: a burnt-in subtitle changed while the
  TV holds ~14 s of picture ahead is sent again from where the TV is (VLC's design), not shown instantly; subtitles
  as a separate text track (Chromecast) would switch at once: a larger piece of work, not started.
- 🟢 **Bug found while testing the direction**: choosing a language after another translated one (Arabic, then British
  English) kept the first one's texts; only the layout changed. Fixed (gettext's cache) and checked on build 199:
  Greek then Danish in one session, all of it in Danish.
- 🟡 **Settings kept across restarts and updates**: found while testing the subtitle panel. Every start applied the
  settings saved with the selected player profile over the ones in use, so what was changed outside Settings (the
  subtitle position and size from the player or Shift+Up, the classic preferences, a VLC ended unclosed) went back.
  Fixed and checked on build 199: values written to vlcrc stay after a clean quit, after VLC is killed, and after
  another start (before: all back to their defaults at the first start). Next: an installer update and a portable
  update on top of a changed profile.

## Dashboard

Each square is 10 %: 🟩 done · 🟨 in progress · ⬜ left; squares and percentages are rounded down. Every number is
counted from this document's own tables and checklists (column *From*); ⚪ ideas are not counted.

**Programs and platforms**

| Program         | Progress             | Done    | %     | From                                   |
|-----------------|----------------------|---------|-------|----------------------------------------|
| Windows x64     | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ | 91/97   | 93 %  | [§8](#8-next-release-030) checklists   |
| Linux           | 🟩🟩🟩🟩🟩🟩🟩⬜⬜⬜ | 15/20   | 75 %  | [§9](#linux)                           |
| macOS           | 🟩🟩🟩🟩🟩⬜⬜⬜⬜⬜ | 3/6     | 50 %  | [§9](#macos)                           |
| Windows ARM64   | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 | 5/5     | 100 % | [§9](#windows-on-arm64)                |
| Android         | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 | 8/8     | 100 % | [§9](#android-phones-tablets-tv)       |
| Samsung TV      | 🟩🟩🟩🟩🟩🟩🟩🟩⬜⬜ | 7/9     | 77 %  | [§9](#samsung-smart-tv-tizen)          |
| iPhone / iPad   | ⬜⬜⬜⬜⬜⬜⬜⬜⬜⬜ | 0/3     | 0 %   | [§9](#iphone-ipad-apple-tv)            |

Released on every desktop platform, Android (with TV) and Samsung TV: 0.5.4 on 2026-11-06 ([v0.5.4](https://github.com/KuchiSofts/vlc-redesign/releases/tag/v0.5.4)).
The Windows bar counts the lines of section 8 (the ones left need the owner: SignPath, Discussions); the others
count the 🟢 among the marked lines of their part of section 9.

**Areas**

| Area                    | Progress             | Done    | %     | From                                   |
|-------------------------|----------------------|---------|-------|----------------------------------------|
| Design frames (Figma)   | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 | 103/103 | 100 % | [§5](#5-design-frame-by-frame) tables  |
| Pixel check             | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 | 103/103 | 100 % | [§5](#5-design-frame-by-frame) tables  |
| Light theme and accents | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 | 17/17   | 100 % | [§8.3](#83-light-theme-and-accents)    |
| Settings rows           | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 | 212/212 | 100 % | [§8.5](#85-settings-rows)              |
| Classic dialogs         | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 | 11/11   | 100 % | [§8.6](#86-classic-dialogs)            |
| Popups and menus        | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 | 15/15   | 100 % | [§8.4](#84-popups-and-menus)           |
| Casting                 | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ | 15/16   | 94 %  | [§7](#7-desktop-for-windows-what-is-done) + [§8.7](#87-casting) |
| Languages               | 🟩🟩🟩🟩🟩🟩🟩🟩🟩⬜ | 8/9     | 89 %  | [§12](#12-languages)                   |
| GitHub and community    | 🟩🟩🟩🟩🟩🟩⬜⬜⬜⬜ | 11/18   | 61 %  | [§13.16](#1316-setup-checklist)        |

**Contents**

1. [Principles](#1-principles)
2. [Programs and platforms](#2-programs-and-platforms)
3. [Where we are](#3-where-we-are)
4. [Roadmap sequence](#4-roadmap-sequence)
5. [Design, frame by frame](#5-design-frame-by-frame)
6. [Design tokens](#6-design-tokens)
7. [Desktop for Windows: what is done](#7-desktop-for-windows-what-is-done)
8. [Next release: 0.3.0](#8-next-release-030)
9. [Other platforms](#9-other-platforms)
10. [Other implementations of the design](#10-other-implementations-of-the-design)
11. [Pixel-exact process](#11-pixel-exact-process)
12. [Languages](#12-languages)
13. [GitHub: one project, many repositories](#13-github-one-project-many-repositories)
14. [Quality gates for every release](#14-quality-gates-for-every-release)
15. [Risks](#15-risks)
16. [Definition of done](#16-definition-of-done)
17. [Decisions for the project owner](#17-decisions-for-the-project-owner)

---

## 1. Principles

1. **The design, pixel for pixel.** Every screen follows Juxtopposed's
   [VLC Redesign (Community)](https://www.figma.com/community/file/1691465999134370980) Figma file 1:1: sizes,
   spacing, colours, fonts, icons, states. A screen is done when its capture matches the frame (section 11).
2. **The real VLC.** The same engine, codecs and formats. Only the interface changes; engine fixes stay small,
   are listed in the [changelog](../CHANGELOG.md#differences-from-upstream-vlc) and offered upstream.
3. **English first.** Every program starts in English; the language is chosen in the installer and in the settings.
4. **Smooth on every machine.** No crash, hang or stutter, flat memory, on old and new PCs, every graphics vendor,
   every supported OS version: every release passes the quality gates (section 14).
5. **Users shape it.** Ideas, votes and reports on GitHub set the order of the work; every report gets an answer.
   The program never sends anything by itself.
6. **Every upload brings the whole project up to date.** The changelog, the roadmap, this plan, the README, the
   platforms and the website, the wiki, the translations, VideoLAN's master, the credits and an answer for every
   issue: the pre-push hook and `make-release.ps1` refuse an upload that leaves one behind
   ([RELEASE-CHECKLIST.md](RELEASE-CHECKLIST.md)).
6. **Credit and honesty.** The design credit (CC BY 4.0) is in every program, README, store page and release. Every
   program says it is unofficial; the VLC name and cone are VideoLAN trademarks.
7. **Open source.** Every binary has its source, build scripts and licenses next to it.

## 2. Programs and platforms

| Program            | Platforms                                  | Code base                               | Status                      |
|--------------------|--------------------------------------------|-----------------------------------------|-----------------------------|
| Desktop            | Windows 10/11 x64                          | VLC 4 + Qt 6.8/QML (`vlc-redesign`)     | 🟢 0.6.8                     |
| Desktop            | Windows 11 ARM64                           | same                                    | 🟢 0.6.8 (since 0.4.1)       |
| Desktop            | Linux x86_64, ARM64                        | same                                    | 🟢 0.6.8                     |
| Desktop            | macOS 12+ (Apple Silicon, Intel)           | same                                    | 🟢 0.6.8                     |
| Android            | Android 5+ phones, tablets, Android TV     | fork of VLC for Android (Kotlin)        | 🟢 0.6.8 (APK on GitHub)     |
| Casting            | DLNA TVs (Samsung, LG, Sony…), Chromecast  | part of the desktop program             | 🟢 works on a real TV        |
| TV receiver        | Samsung Tizen TVs (2017+)                  | Tizen web app                           | 🟢 0.6.8 (source zip)        |
| iPhone, iPad, TV   | iOS, iPadOS, tvOS                          | fork of VLC for iOS                     | ⚪ track                     |

The desktop program has version numbers; each other platform gets its own when its first build is published
(section 13.4).

| Platform   | Minimum                                                    | Reason                                         |
|------------|------------------------------------------------------------|------------------------------------------------|
| Windows    | Windows 10 1809, x64                                       | Qt 6.8 and VLC 4 (an older Windows gets a message) |
| Linux      | glibc 2.38 (Ubuntu 24.04, Debian 13, Fedora 39+); Flatpak   | Qt 6.8 and the VLC 4 build image (Ubuntu 24.04) |
| macOS      | 12 Monterey                                                | Qt 6.8                                         |
| Android    | 8.0 (API 26)                                               | keeps blur and rounded clipping cheap          |
| Samsung TV | Tizen 3.0 (2017 models, such as the UE55MU8000)             | web apps with the AVPlay player                |

## 3. Where we are

| Version | Date              | Highlights                                                                                  |
|---------|-------------------|---------------------------------------------------------------------------------------------|
| M0–M3   | 2026-10-12 to 13  | Linux build, first shell and player, library, playlists, subtitles, dialogs, settings (MrDouglax) |
| 0.1.0   | 2026-10-20        | First Windows release: Docker build, text rendered like Figma, three deadlocks fixed         |
| 0.2.0   | 2026-10-20        | Installer, updates from GitHub, About, about 80 audit fixes, VLC 4 merged, CI on every PR     |
| 0.2.1–2 | 2026-10-20        | Fullscreen fixes, fullscreen button in the bar (#1), drops between two controls              |
| 0.2.3   | 2026-10-20        | Installer drawn like the app, file associations, right-click entries, the wiki               |
| 0.2.4   | 2026-10-22        | Small (delta) updates, setup no longer stuck (#2), pause → seek → play freeze fixed          |
| 0.2.5   | 2026-10-22        | Seamless switching of the sound device (#3), English by default                              |
| 0.2.6   | 2026-10-22        | Menu check marks, the Visualizer, right-click on music, *Open Network Stream* links (#4)      |
| 0.3.0   | next              | Section 8                                                                                    |

**Verified so far**

- 🟢 Regression suite (playback, pause/seek, traces, Chromecast and DLNA test devices) on every build
- 🟢 Hardware: NVIDIA RTX 4090, AMD Radeon (integrated), no GPU (Windows Sandbox, 2 GB), weak CPU simulated
- 🟢 A real TV: Samsung UE55MU8000 (2017, Tizen): start, pause, as-is and converted casts
- 🔴 Intel graphics, older PCs, Windows 10 on real hardware, high-DPI multi-monitor, other TV brands

## 4. Roadmap sequence

What comes first, and why. Each step starts when what it needs is done.

| #  | Step                                                                  | Needs first                     | Why in this order                                                   | Status |
|----|-----------------------------------------------------------------------|---------------------------------|---------------------------------------------------------------------|--------|
| 1  | Finish the 0.3.x items (§8): the 6 lines in the app ⏳                 | —                               | Mostly done: finishing costs less than switching                    | 🟡     |
| 2  | Figma references exported, capture script, pixel check of 103 frames  | step 1 (screens stable)         | "Pixel for pixel" needs proof; capturing moving screens is wasted    | 🟢     |
| 3  | Community setup: in-app *Suggest an idea* / *Report a problem* (13.12), hub, Discussions, board | decisions 1 and 9 | Feedback must land in the right place before the announcement | 🟡 |
| 4  | Release 0.3.0 and announce it (0.3.0 and 0.3.1 out 2026-10-25; every version since, 0.6.8 on 2026-11-15) | quality gates, steps 1 and 3 | Users get the fixes; the community side is ready for them        | 🟢     |
| 5  | `platforms.yml`, platform bar, website (built 2026-10-28; Pages to enable) | step 3                     | In place before a second platform exists, so it shows everywhere     | 🟡     |
| 6  | Design tokens exported (`design/`: tokens, icons, fonts) — `design-1.0` and its CI check in (2026-10-28); every icon an SVG from Figma, drawn sharp at every scale and zoom (2026-10-29); left: the sync workflow to the sister repositories, the §6 differences | step 2 (values checked) | Every other platform reads them; no copying errors | 🟡 |
| 7  | Linux, then macOS, then Windows ARM64 (all three released since 0.4.x, built and tested by CI) | CI; decision 3 for macOS        | Same code base: the cheapest new platforms first                     | 🟢     |
| 8  | Android (phones, tablets, Android TV; APK on GitHub since 0.5.0)      | step 6, decision 6              | The largest new audience (phones and Android TV)                     | 🟢     |
| 9  | Samsung TV receiver (source zip with each release since 0.5.3)        | step 6, decision 5              | Builds on the casting work and the real-TV testing                   | 🟢     |
| 10 | iPhone, iPad, Apple TV                                                | step 8, decision 3              | Same approach as Android, reusing its screens                        | 🔴     |

## 5. Design, frame by frame

### 5.1 How to read the tables

- **Source:** the Figma design file `fQSxoEi1zmnD5fQacw0qGs` (a copy of the community file, same node ids): 103
  top-level nodes, 57 screens and 46 component groups, with their texts in
  [`inventory.json`](specs/reference/inventory.json). A node opens with
  `https://www.figma.com/design/fQSxoEi1zmnD5fQacw0qGs?node-id=<id, with - instead of :>`.
- **Size:** the node's width × height in Figma pixels (1 px = 1 app pixel at 100 %).
- **Implemented in:** file names under [`modules/gui/qt/`](../modules/gui/qt) (each name is unique there), checked
  in the code on the date above.
- **Status:** 🟢 every element and state of the frame is implemented · 🟡 implemented with differences (listed under
  the table) · 🔴 not implemented.
- **Pixel:** 🟢 only where a capture was compared with the frame (section 11). Many frames have measured details in
  the code (baselines, sizes), but no full comparison yet.
- Screens without texts in Figma are described from the coverage notes
  ([`m3-coverage-player.md`](specs/m3-coverage-player.md)) and the code comments citing them.

### 5.2 Summary

| Area                  | Frames | 🟢  | 🟡  | 🔴  | Pixel 🟢 | Progress             |
|-----------------------|--------|-----|-----|-----|----------|----------------------|
| Onboarding            | 11     | 11  | 0   | 0   | 11       | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 |
| Player                | 7      | 7   | 0   | 0   | 7        | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 |
| Player - Music        | 2      | 2   | 0   | 0   | 2        | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 |
| Player - customize    | 9      | 9   | 0   | 0   | 9        | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 |
| Player - hide UI      | 1      | 1   | 0   | 0   | 1        | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 |
| Player - Light        | 1      | 1   | 0   | 0   | 1        | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 |
| Add Subtitles         | 4      | 4   | 0   | 0   | 4        | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 |
| Keyboard Shortcuts    | 1      | 1   | 0   | 0   | 1        | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 |
| Open network stream   | 1      | 1   | 0   | 0   | 1        | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 |
| New playlist          | 1      | 1   | 0   | 0   | 1        | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 |
| Settings pages        | 19     | 19  | 0   | 0   | 19       | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 |
| **Screens**           | 57     | 57  | 0   | 0   | 57       | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 |
| **Components**        | 46     | 46  | 0   | 0   | 46       | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 |
| **All**               | 103    | 103 | 0   | 0   | 103      | 🟩🟩🟩🟩🟩🟩🟩🟩🟩🟩 |

### 5.3 Onboarding (11)

Shared: `OnboardingDialog.qml`, `OnboardingButton.qml`, `onboarding.cpp`.

| Node       | Name       | Size (px)   | Status | Pixel | What it is                                                        | Implemented in    |
|------------|------------|-------------|--------|-------|-------------------------------------------------------------------|-------------------|
| 1899:3055  | Onboarding | 1090 × 759  | 🟢     | 🟢    | Step 1, Welcome: title, description, media folder (Browse), Next   | WelcomeStep.qml   |
| 1902:3670  | Onboarding | 1090 × 759  | 🟢     | 🟢    | Step 2: Light / Dark / System over the small player, 9 accents     | ThemeStep.qml     |
| 1902:4020  | Onboarding | 1090 × 759  | 🟢     | 🟢    | Step 2, state 2 of 9: another theme or accent, control bar sample  | ThemeStep.qml     |
| 1902:4325  | Onboarding | 1090 × 759  | 🟢     | 🟢    | Step 2, state 3 of 9                                              | ThemeStep.qml     |
| 1902:4634  | Onboarding | 1090 × 759  | 🟢     | 🟢    | Step 2, state 4 of 9                                              | ThemeStep.qml     |
| 1902:4940  | Onboarding | 1090 × 759  | 🟢     | 🟢    | Step 2, state 5 of 9                                              | ThemeStep.qml     |
| 1902:5245  | Onboarding | 1090 × 759  | 🟢     | 🟢    | Step 2, state 6 of 9                                              | ThemeStep.qml     |
| 1902:5550  | Onboarding | 1090 × 759  | 🟢     | 🟢    | Step 2, state 7 of 9                                              | ThemeStep.qml     |
| 1902:6160  | Onboarding | 1090 × 759  | 🟢     | 🟢    | Step 2, state 8 of 9                                              | ThemeStep.qml     |
| 1902:6465  | Onboarding | 1090 × 759  | 🟢     | 🟢    | Step 2, state 9 of 9                                              | ThemeStep.qml     |
| 1902:6770  | Onboarding | 1090 × 759  | 🟢     | 🟢    | Last step: 12 shortcuts with DM Mono keycaps, Back, Finish         | ShortcutsStep.qml |

Notes: drawn light in the light theme (the dark frames unchanged). Beyond Figma: a subtitle languages step
(`SubtitleLanguagesStep.qml`), keycaps showing the user's real shortcuts, *Cancel* when reopened.

### 5.4 Player (7)

| Node       | Name   | Size (px)   | Status | Pixel | What it is                                                         | Implemented in                                                    |
|------------|--------|-------------|--------|-------|--------------------------------------------------------------------|-------------------------------------------------------------------|
| 187:328    | Player | 1920 × 1080 | 🟢     | 🟢    | Player with the compact library open beside the video              | Player.qml, TopBar.qml, ControlBar.qml, CompactLibrary.qml        |
| 247:445    | Player | 1920 × 1080 | 🟢     | 🟢    | Player alone: the video framed between the bars                    | Player.qml, TopBar.qml, ControlBar.qml                            |
| 970:2703   | Player | 1920 × 1080 | 🟢     | 🟢    | Library shell: sidebar, address bar, a folder's grid, mini player  | MainDisplay.qml, SideNavigationPane.qml, LibraryHeader.qml, VideoGridDisplay.qml |
| 970:3308   | Player | 1920 × 1080 | 🟢     | 🟢    | Library: video grid, the mini player playing                       | VideoGridDisplay.qml, VideoGridItem.qml, LibraryMiniPlayer.qml    |
| 970:3792   | Player | 1920 × 1080 | 🟢     | 🟢    | Library: a folder as a list (rows 406 × 32, 10 apart)               | FolderDisplay.qml, LibraryMiniPlayer.qml                          |
| 970:4028   | Player | 1920 × 1080 | 🟢     | 🟢    | Library: a folder as cards, the Videos icon filled                  | FolderDisplay.qml, SideNavigationPane.qml                         |
| 6261:15078 | Player | 1920 × 1080 | 🟢     | 🟢    | Library Home: Continue Watching, Listen Again, Frequently Visited  | HomeDisplay.qml, HomePage.qml, LibraryMiniPlayer.qml              |

Notes: when nothing plays, the video area shows the frames' pixel cat (`IdleScene.qml`): 17 × 17 blocks of
24.0625 px, wall `#2D2B29`, floor gradient `#272523` → `#2D2B29` from y 785, the cat `#FFFFFF`, `#E0E0E0`,
`#000000`, `#FFD6E4`, drawn as blocks (sharp at any size, no texture). Since 2026-11-04 the cat lives as on the
Samsung TV: the eyes (the single black blocks of row 4) close for 3 % of 6 s, the tail (rows 9+, columns 14+) is a
block up half of 2.4 s, the right ear (rows 0–1, columns 11+) a block up 5 % of 9 s; three timers, stopped while
the scene is hidden or the window minimized.

### 5.5 Player - Music (2)

| Node       | Name           | Size (px)   | Status | Pixel | What it is                                                     | Implemented in                                                       |
|------------|----------------|-------------|--------|-------|----------------------------------------------------------------|----------------------------------------------------------------------|
| 4767:23726 | Player - Music | 1920 × 1080 | 🟢     | 🟢    | Music: artwork (738 × 737) over its blur, waveform, resume card | MusicView.qml, AudioContent.qml, WaveformSlider.qml, ResumeDialog.qml |
| 4778:25123 | Player - Music | 1920 × 1080 | 🟢     | 🟢    | The same with the queue                                        | as above, QueueCard.qml                                              |

Notes: the resume card reads as in Figma: "You've watched till 00:45:08 already." (the media library's saved time)
and one *Continue Watching* button; Escape or 10 s close it (checked in the app 2026-10-24). The bars are solid `#191919` at 95 %
over the artwork backdrop: the design's blur would change them by at most 5 % (5.16, item 6).

### 5.6 Player - customize (9)

Shared: `ToolbarEditorDialog.qml` (the 1048 × 655 panel), `ToolbarEditorButtonList.qml`, `EditorDNDView.qml`,
`EditorDNDDelegate.qml`, `CustomizeDragArea.qml`, `DashedRect.qml`, `controlbar_profile_model.cpp`.

| Node       | Name               | Size (px)   | Status | Pixel | What it is                                                  | Implemented in                                   |
|------------|--------------------|-------------|--------|-------|-------------------------------------------------------------|--------------------------------------------------|
| 2107:5604  | Player - customize | 1920 × 1080 | 🟢     | 🟢    | Customize Player open: profile picker, palette, Cancel, Save | shared                                           |
| 2160:6137  | Player - customize | 1920 × 1080 | 🟢     | 🟢    | The timeline dragged to a row of its own                     | ControlBar.qml, ControlRepeater.qml              |
| 2160:6564  | Player - customize | 1920 × 1080 | 🟢     | 🟢    | A control dragged from the palette onto the bar              | shared, ControlBar.qml                           |
| 2160:7005  | Player - customize | 1920 × 1080 | 🟢     | 🟢    | Controls moved along the bar                                 | shared                                           |
| 2160:7437  | Player - customize | 1920 × 1080 | 🟢     | 🟢    | Library toggle and ⋯ menu moved into the bar                  | LibraryButton.qml, MainMenuButton.qml            |
| 2160:7869  | Player - customize | 1920 × 1080 | 🟢     | 🟢    | The edited bar, ready to save                                | shared                                           |
| 6587:19923 | Player - customize | 1920 × 1080 | 🟢     | 🟢    | Another profile being edited                                 | shared, ProfilesMenu.qml                         |
| 2160:8301  | Player - customize | 1920 × 1080 | 🟢     | 🟢    | The player after editing: the active profile's bar           | ControlBar.qml                                   |
| 2160:8732  | Player - customize | 1920 × 1080 | 🟢     | 🟢    | Saved layout: file name in the bar, two rows, library left   | FileNameWidget.qml, MetadataText.qml, CompactLibrary.qml |

Notes: the bars are compared with a profile of the frame written in the settings (the video area is the demo's 16:9
picture, letterboxed where Figma stretches it); the fullscreen button stays in the bar (issue #1) where these frames
put it in the top bar. Editing the music bar is verified (§8.8).

### 5.7 Player - hide UI (1)

| Node       | Name             | Size (px)   | Status | Pixel | What it is                                             | Implemented in                          |
|------------|------------------|-------------|--------|-------|--------------------------------------------------------|-----------------------------------------|
| 3328:11554 | Player - hide UI | 1920 × 1080 | 🟢     | 🟢    | The video alone in its 10 px frame (Ctrl+\\, right-click) | HideUIAction.qml, MinimalView.qml       |

### 5.8 Player - Light (1)

| Node       | Name           | Size (px)   | Status | Pixel | What it is                                          | Implemented in                                     |
|------------|----------------|-------------|--------|-------|-----------------------------------------------------|----------------------------------------------------|
| 2425:13624 | Player - Light | 1920 × 1080 | 🟢     | 🟢    | The light theme, greys measured from this frame      | VLCStyle.qml (`redesign.color()`), redesign_icon_provider.cpp |

Notes: the whole app was checked in light in build 115 (player, tracks and subtitles window, cast window, ⋯ menu,
classic dialogs). 2026-10-28: the light values the colour map overrode settled
([design/light-theme.md](../design/light-theme.md)); the frame against the app per region within 2.4 per channel;
dark unchanged (33 captures, no pixel over 1 of 255). The last fixes, Settings scroll bar handles and the warning colour, are in the app ⏳ (§8.3).

### 5.9 Add Subtitles (4)

Shared: `SubtitleAssociationsDialog.qml` (1048 × 800, `#0E0E0E` at 95 %), `SubtitleSourceControls.qml`,
`RedesignDialog.qml`. OpenSubtitles needs the user's own API key.

| Node       | Name                             | Size (px)   | Status | Pixel | What it is                                       | Implemented in          |
|------------|----------------------------------|-------------|--------|-------|--------------------------------------------------|-------------------------|
| 1911:7545  | Add Subtitles to Playlist/Folder | 1048 × 800  | 🟢     | 🟢    | To a folder, from the computer: a row per video   | shared                  |
| 3336:11929 | Add Subtitles to Playlist/Folder | 1048 × 800  | 🟢     | 🟢    | The same, several subtitles per video             | shared                  |
| 1919:8707  | Add Subtitles to Playlist/Folder | 1048 × 800  | 🟢     | 🟢    | One subtitle for the folder, origin dropdown      | shared                  |
| 1919:9278  | Add Subtitles to Playlist/Folder | 1048 × 800  | 🟢     | 🟢    | To one file, from OpenSubtitles, English          | shared (SubtitleAssociationsDialog.qml) |

### 5.10 Keyboard Shortcuts (1)

| Node       | Name               | Size (px)   | Status | Pixel | What it is                                                 | Implemented in                                              |
|------------|--------------------|-------------|--------|-------|------------------------------------------------------------|-------------------------------------------------------------|
| 2437:14832 | Keyboard Shortcuts | 1048 × 800  | 🟢     | 🟢    | Search, Action / Hotkey / Global Hotkey by group, Save      | ShortcutsDialog.qml, ShortcutsCapturePopup.qml, shortcuts_model.cpp |

### 5.11 Open network stream (1)

| Node       | Name                | Size (px)   | Status | Pixel | What it is                                                 | Implemented in                               |
|------------|---------------------|-------------|--------|-------|------------------------------------------------------------|----------------------------------------------|
| 6216:13614 | Open network stream | 1048 × 631  | 🟢     | 🟢    | Network URL (several links), Playlist Name (optional), Save | NetworkStreamDialog.qml, RedesignTextArea.qml |

### 5.12 New playlist (1)

| Node       | Name         | Size (px)   | Status | Pixel | What it is                                                | Implemented in                                    |
|------------|--------------|-------------|--------|-------|-----------------------------------------------------------|---------------------------------------------------|
| 6259:14954 | new playlist | 713 × 589   | 🟢     | 🟢    | Title and thumbnail, Select Files (drop zone), Save        | PlaylistCreateDialog.qml, mlplaylistlistmodel.cpp |

Notes: a custom thumbnail, picked or dropped, is saved as a PNG of at most 1024 px in the user data folder and
deleted with the playlist; Save needs only a title, so a playlist can be empty (in the app ⏳).

### 5.13 Settings pages (19)

Shared: `SettingsDialog.qml` (1048 × 865), `SettingsSidebar.qml`, `SettingsOptionList.qml`, `SettingsOptionRow.qml`,
`SettingsPresentation.qml` (every label), `catalog.cpp` and `config_model.cpp` (options per page). Every frame's texts
were checked against the code: all rows are there but one (§8.5). The second frame of a page has *Advanced Options*
open. The design's typo "changew" reads "changes".

| Node       | Name                   | Size (px)   | Status | Pixel | What it is                                                     | Implemented in                    |
|------------|------------------------|-------------|--------|-------|----------------------------------------------------------------|-----------------------------------|
| 999:5047   | Settings - global      | 1048 × 865  | 🟢     | 🟢    | Appearance (language, theme, accent), Startup, Diagnostics      | SettingsAppearance.qml, SettingsLanguageAction.qml, SettingsDeveloperMode.qml |
| 3046:9282  | Settings - global      | 1048 × 865  | 🟢     | 🟢    | Advanced: warnings, command line, log, statistics, reset        | as above                          |
| 3046:10057 | Settings - interface   | 1048 × 865  | 🟢     | 🟢    | Skin, Window, Playback Controls, Notifications, Playlist        | shared                            |
| 3062:11379 | Settings - interface   | 1048 × 865  | 🟢     | 🟢    | Advanced: opacity, minimized, cover art, fullscreen controls     | shared                            |
| 3062:11911 | Settings - privacy     | 1048 × 865  | 🟢     | 🟢    | History, Network (cover art, Last.fm)                           | SettingsPrivacyActions.qml, SettingsLastfm.qml |
| 3062:12552 | Settings - playback    | 1048 × 865  | 🟢     | 🟢    | Startup, Tracks, Order, Seeking, Files & Discs                  | shared                            |
| 3072:13408 | Settings - playback    | 1048 × 865  | 🟢     | 🟢    | Advanced: time-shift buffer                                     | shared                            |
| 3073:14187 | Settings - video       | 1048 × 865  | 🟢     | 🟢    | Output, Picture, Deinterlacing, Framing, Snapshots              | SettingsPicture.qml               |
| 3073:15375 | Settings - video       | 1048 × 865  | 🟢     | 🟢    | Advanced: aspect and crop ratios, pixel aspect ratio            | shared                            |
| 3073:15879 | Settings - audio       | 1048 × 865  | 🟢     | 🟢    | Output, Volume, Loudness, Effects, Tracks, Visualization        | SettingsAudioOutput.qml, SettingsStartupVolume.qml, SettingsEqualizer.qml |
| 3180:17398 | Settings - audio       | 1048 × 865  | 🟢     | 🟢    | Advanced: pass-through, Dolby Surround, resampling, media role  | as above                          |
| 3180:17989 | Settings - subtitles   | 1048 × 865  | 🟢     | 🟢    | Languages, Loading, Appearance, Timing, On-Screen Messages      | SettingsSubtitleLanguages.qml     |
| 6536:13908 | Settings - subtitles   | 1048 × 865  | 🟢     | 🟢    | Advanced: folders, ASS/SSA styling, shadow angle, direction     | as above                          |
| 6536:14482 | Settings - controls    | 1048 × 865  | 🟢     | 🟢    | Shortcuts, skip amounts, mouse, web remote                      | SettingsActionRow.qml             |
| 6542:15251 | Settings - library     | 1048 × 865  | 🟢     | 🟢    | Opening files, folders, metadata, media library                 | shared                            |
| 6543:15649 | Settings - network     | 1048 × 865  | 🟢     | 🟢    | Buffering presets, proxy, certificates, ciphers                 | shared                            |
| 6571:15958 | Settings - performance | 1048 × 865  | 🟢     | 🟢    | Decoding, smooth playback, priority, plugins, developer         | shared                            |
| 6571:16429 | Settings - recording   | 1048 × 865  | 🟢     | 🟢    | Recording, Casting, Streaming                                   | shared                            |
| 6575:17137 | Settings - extensions  | 1048 × 865  | 🟢     | 🟢    | Add-ons list (784 × 194), find more, add, remove, on startup    | SettingsExtensions.qml            |

Differences: Interface (3046:10057, 3062:11379): *Show the playlist as a tree* is the queue under the folders of
its media (VLC 4's queue is flat: the folders are headings, the rows move as they did). Three of the four other
rows added in build 115 are checked in the app (§8.5).

### 5.14 Components (46)

**Icons and buttons**

| Node       | Name         | Size (px)  | Status | Pixel | What it is                                     | Implemented in                               |
|------------|--------------|------------|--------|-------|------------------------------------------------|----------------------------------------------|
| 42:356     | Icon         | 548 × 812  | 🟢     | 🟢    | The icon set: 96 names with their states        | pixmaps/redesign/ (icons, duo), redesign_icon_provider.cpp |
| 177:98     | Icon Wrapper | 72 × 122   | 🟢     | 🟢    | Icon button: default, hover                     | RedesignIconButton.qml                       |
| 500:3063   | Button       | 400 × 140  | 🟢     | 🟢    | Dialog button: neutral, accent                  | RedesignButton.qml, SettingsButton.qml       |
| 848:1712   | play         | 94 × 116   | 🟢     | 🟢    | Play, pause                                     | PlayButton.qml                               |
| 536:1014   | Toggle       | 120 × 194  | 🟢     | 🟢    | ON / OFF                                        | CheckButton.qml, SettingsToggle.qml          |

**Player controls**

| Node       | Name         | Size (px)      | Status | Pixel | What it is                                            | Implemented in                                  |
|------------|--------------|----------------|--------|-------|-------------------------------------------------------|-------------------------------------------------|
| 491:1780   | Controls     | 1960 × 11139   | 🟢     | 🟢    | Control bar and its 15 panel states (queue, tracks…)  | ControlBar.qml, QueueCard.qml, TracksMenu.qml, SubtitleTracksPanel.qml |
| 244:184    | volume       | 130 × 646      | 🟢     | 🟢    | Cone volume, 13 states from 0 to 200 %                | VolumeWidget.qml                                |
| 2245:9805  | audio value  | 121 × 37       | 🟢     | 🟢    | The value shown while the volume changes               | VolumeWidget.qml                                |
| 1904:7238  | Current Time | 114 × 164      | 🟢     | 🟢    | Elapsed time: default, hover, click                    | ControlBar.qml                                  |
| 1905:7312  | Duration     | 114 × 164      | 🟢     | 🟢    | Length: default, click (remaining time)                | ControlBar.qml                                  |
| 2151:9673  | thumbnail    | 272 × 189      | 🟢     | 🟢    | Seek bar frame preview with its time                   | SeekFramePreview.qml                            |
| 970:3091   | Miniplayer   | 431 × 2816.375 | 🟢     | 🟢    | Library mini player, 5 states                          | LibraryMiniPlayer.qml, MiniPlayerQueue.qml      |

**Library**

| Node       | Name            | Size (px)   | Status | Pixel | What it is                                          | Implemented in                               |
|------------|-----------------|-------------|--------|-------|-----------------------------------------------------|----------------------------------------------|
| 848:1996   | sidebar         | 4492 × 1028 | 🟢     | 🟢    | Sections column, 10 states                          | SideNavigationPane.qml, CompactLibrary.qml   |
| 856:2215   | Sorting Options | 265 × 776   | 🟢     | 🟢    | Sort menu                                           | LibraryHeader.qml, RedesignOptionItem.qml    |
| 858:3290   | View Options    | 265 × 104   | 🟢     | 🟢    | Grid or list                                        | LibraryHeader.qml, CompactLibrary.qml        |
| 2404:9167  | media           | 377 × 228   | 🟢     | 🟢    | Video card: watched, unwatched, hover of each       | VideoGridItem.qml                            |
| 2459:9352  | playlist        | 377 × 228   | 🟢     | 🟢    | Playlist card: unwatched, hover                     | PlaylistGridDisplay.qml, VideoGridItem.qml   |

Differences: none open (848:1996: the compact library's Home lists the sections of the library's Home, §5.16 item 3).

**Menus**

| Node       | Name                  | Size (px) | Status | Pixel | What it is                                       | Implemented in                                   |
|------------|-----------------------|-----------|--------|-------|--------------------------------------------------|--------------------------------------------------|
| 6062:13354 | menu                  | 375 × 585 | 🟢     | 🟢    | The ⋯ main menu, with shortcuts                   | MainMenu.qml, RedesignMenu.qml, RedesignMenuItem.qml |
| 6648:20666 | Profiles              | 651 × 633 | 🟢     | 🟢    | Profile submenu: Movies, Shows, Music, Work, New  | MainMenu.qml, ProfilesMenu.qml, defaults.cpp     |
| 6065:13616 | right-click menu      | 292 × 683 | 🟢     | 🟢    | Player right-click menu (Qt menu drawn to frame)  | menus.cpp, redesign_menu_style.cpp               |
| 2107:5903  | context menu          | 265 × 296 | 🟢     | 🟢    | Library item menu                                 | MLContextMenu.qml, RedesignContextMenu.qml       |
| 2139:8935  | folder context menu   | 265 × 296 | 🟢     | 🟢    | Folder menu                                       | FolderDisplay.qml, RedesignContextMenu.qml       |
| 2404:13340 | file context menu     | 265 × 584 | 🟢     | 🟢    | File menu                                         | MLContextMenu.qml, FolderDisplay.qml             |
| 2459:9389  | playlist context menu | 265 × 392 | 🟢     | 🟢    | Playlist menu                                     | MLPlaylistContextMenu.qml                        |
| 2107:5935  | option                | 301 × 292 | 🟢     | 🟢    | Menu row: default, hover, selected                | RedesignOptionItem.qml, RedesignMenuItem.qml     |

The four context menus are the design's cards (`RedesignContextMenu.qml`, build 117): the rows, the watched state and
*Show in File Explorer* as the design lists them.

**Add Subtitles parts**

| Node       | Name              | Size (px) | Status | Pixel | What it is                                      | Implemented in                                 |
|------------|-------------------|-----------|--------|-------|-------------------------------------------------|------------------------------------------------|
| 1915:8397  | subtitle multiple | 519 × 239 | 🟢     | 🟢    | A video with several subtitles: default, hover   | SubtitleAssociationsDialog.qml                 |
| 1919:9121  | subtitle one      | 519 × 239 | 🟢     | 🟢    | A video with one subtitle: default, selected     | SubtitleAssociationsDialog.qml                 |
| 1959:5325  | target            | 240 × 520 | 🟢     | 🟢    | To this folder / file, and its dropdown          | SubtitleAssociationsDialog.qml                 |
| 1963:5465  | origin            | 240 × 525 | 🟢     | 🟢    | From the computer / OpenSubtitles, dropdown      | SubtitleSourceControls.qml, OpenSubtitlesPanel.qml |

**Settings controls**

| Node       | Name             | Size (px) | Status | Pixel | What it is                                        | Implemented in                                 |
|------------|------------------|-----------|--------|-------|---------------------------------------------------|------------------------------------------------|
| 3021:9835  | setting category | 228 × 140 | 🟢     | 🟢    | Sidebar item: selected or not                      | SettingsSidebar.qml                            |
| 2372:8300  | Dropdown         | 406 × 369 | 🟢     | 🟢    | Dropdown: default, open                            | SettingsDropdown.qml, ComboBoxExt.qml          |
| 804:1208   | Values           | 253 × 404 | 🟢     | 🟢    | Segmented choice of 2 or 3 values                  | SettingsSegmented.qml                          |
| 3176:16556 | Values           | 360 × 216 | 🟢     | 🟢    | Vertical values (startup volume)                   | SettingsStartupVolume.qml                      |
| 3178:16769 | EQ               | 824 × 628 | 🟢     | 🟢    | Inline equalizer: closed, open                     | SettingsEqualizerPanel.qml, SettingsEqualizer.qml |
| 2372:8487  | EQ presets       | 406 × 460 | 🟢     | 🟢    | Equalizer preset dropdown                          | SettingsEqualizer.qml, EqualizerPanel.qml      |
| 6456:13892 | sub filename     | 406 × 422 | 🟢     | 🟢    | Subtitle file name matching dropdown               | SettingsDropdown.qml                           |
| 2372:8834  | Setting Preset   | 406 × 412 | 🟢     | 🟢    | A preset dropdown: default, open                   | EffectPresetField.qml, EffectPresets.qml       |
| 2372:8639  | Audio Visualizer | 406 × 369 | 🟢     | 🟢    | Visualizer choice: default, open                   | SettingsDropdown.qml, AudioVisualizationDialog.qml |
| 2372:8733  | HDR Options      | 406 × 422 | 🟢     | 🟢    | Auto, Off, HDR10, HDR10+, Dolby Vision, HLG         | HdrOutputDialog.qml, hdr_output.cpp, HDRButton.qml |

Differences: 2372:8834 is drawn on no screen of the design: it is the presets of the Effects window (New Preset,
⋯ Rename / Update / Delete, Default Preset), its colours and rows identical. 2372:8639 is *Settings › Audio › Visualizer* and the player's
visualizer (VU meter and VLC's other visualizations follow the design's four). 2372:8733: HDR10+ and Dolby Vision
are listed disabled, with the reason under the pointer (Windows offers no way for a player to send them).

**Effects panels**

| Node       | Name                         | Size (px)  | Status | Pixel | What it is                     | Implemented in                                         |
|------------|------------------------------|------------|--------|-------|--------------------------------|--------------------------------------------------------|
| 536:1513   | Audio - Compressor Settings  | 400 × 821  | 🟢     | 🟢    | Collapsed, expanded            | EffectsDialog.qml, FilterPanel.qml, SettingsInlineEffects.qml |
| 6114:13610 | Audio - Equalizer            | 400 × 1623 | 🟢     | 🟢    | Preamp and 10 bands            | EqualizerPanel.qml, SettingsEqualizerPanel.qml         |
| 536:1703   | Audio - Spatializer Settings | 400 × 821  | 🟢     | 🟢    | Collapsed, expanded            | EffectsDialog.qml, FilterPanel.qml                     |
| 612:1223   | Audio - Stereo Widener       | 400 × 821  | 🟢     | 🟢    | Collapsed, expanded            | EffectsDialog.qml, FilterPanel.qml                     |
| 536:1855   | Video - Essential            | 400 × 821  | 🟢     | 🟢    | Collapsed, expanded            | VideoEffectsPanel.qml, VideoFilterSection.qml          |
| 543:990    | Video - Crop                 | 400 × 821  | 🟢     | 🟢    | Collapsed, expanded            | CropPanel.qml, CropInput.qml                           |
| 614:1430   | Video - Colors               | 400 × 888  | 🟢     | 🟢    | Collapsed, expanded            | VideoEffectsPanel.qml, VideoFilterSection.qml          |

### 5.15 Screens outside the Figma file

| Screen                                                          | Implemented in                          | Status |
|-----------------------------------------------------------------|-----------------------------------------|--------|
| About: version, update check, design credit                     | RedesignAboutDialog.qml                 | 🟢     |
| Update card: Update now, Restart now, Later                     | RedesignUpdateBanner.qml, UpdatePane.qml | 🟢     |
| Cast panel: TVs, firewall card                                  | CastButton.qml                          | 🟢     |
| Sleep timer, subtitle series presets                            | SleepTimerMenu.qml, SubtitleSeriesPreset.qml | 🟢 |
| Idle player: the pixel cat (it blinks, its tail and ear move)   | IdleScene.qml                           | 🟢     |
| Live TV information bar (the TV's, like a cable box)            | TvPlayerOverlay.qml                     | 🟢     |
| Volume meter (the wheel, the keys, mute)                        | VolumeMeter.qml                         | 🟢     |
| Player bar with nothing playing (*Always show the player bar*)  | ControlBar.qml, SettingsPresentation.qml | 🟢    |
| Installer: Welcome, Options, installing, Done                   | `extras/juxtopposed/installer/`         | 🟢     |
| Classic dialogs (Open Media, Convert, Media Information…)        | redesign_widget_theme.cpp, qvlcframe.cpp | 🟢 §8.6 |

### 5.16 Open differences

| #  | Difference                                                         | Frames                                   | Status |
|----|--------------------------------------------------------------------|------------------------------------------|--------|
| 1  | *Show the playlist as a tree*: the queue under the folders of its media (headings) | 3046:10057, 3062:11379 | 🟢 |
| 2  | Library context menus are the design's cards (they were native menus) | 2107:5903, 2139:8935, 2404:13340, 2459:9389 | 🟢  |
| 3  | The compact library's Home lists the sections of the library's Home (no play counts of playlists or artists) | 848:1996 | 🟢 |
| 4  | HDR10+ and Dolby Vision disabled with their reason (Windows has no way to send them) | 2372:8733 | 🟢 |
| 5  | Setting Preset is drawn on no screen of the design: the Effects window's presets | 2372:8834 | 🟢 |
| 6  | No background blur: panels solid at 95 % (the music backdrop is blurred); what shows through is at most 5 % (13 grey levels, measured: 4 under the ⋯ menu), under the pixel tolerance, so no blur pass is spent on the GPU | every floating panel | 🟢 |
| 7  | A stray separator line in the Disc tab of Open Media               | outside the file                         | 🟢     |

Fixed in build 115: the light theme leftovers, the accent on every check mark and active icon, four settings rows,
the new playlist's thumbnail and empty playlists, the resume card, the classic dialogs.

## 6. Design tokens

The values the app uses at 100 % (1 px = 1 Figma px; `MainCtx.dp()` scales them). **The source of these values
is [`design/tokens.json`](../design/tokens.json)** (`design-1.0`, W3C Design Tokens format, each token with its
Figma node and the places in the code that hold it); the tables below are its summary. In the code they live in
`modules/gui/qt/style/qml/VLCStyle.qml` (object `redesign`), `menus/redesign_menu_style.cpp`,
`util/redesign_widget_theme.cpp` and the components named; `design/tools/check_qml.py` (CI, every pull request)
fails when the code and `tokens.json` differ. Icons and fonts: `design/icons/`, `design/fonts/`; CSS, Android and
Swift files: `design/build/` (`design/README.md`).

**Differences between these tables and the code** (found by the export, 2026-10-28; `tokens.json` follows the
code, the tables are left as they were until each is decided):

- *Dark/BG/A2* `#1F1F1F` is not "Figma only": it is the hovered row of the widget (right-click) menus
  (`RedesignMenuStyle`), `#9C9C9B` in the light theme.
- *Dark/FG/B1* `#161616` is not "Figma only": onboarding primary button text, ThemeStep, sleep timer, the New
  playlist icon wrapper (light `#B8B8B7` there).
- Scroll bar handle: Settings keeps the Basic style's own colours in the dark theme (not `#6B6B6B`); in the light
  theme the handle is `#6B6B6B` and `#2E2E2E` only when pressed. The classic dialogs: `#404040` dark, `#8E8E8D`
  light, `#6B6B6B` hovered.
- ✅ Dialog title bars, light theme, and the light values the colour map overrode: **settled 2026-10-28**
  ([design/light-theme.md](../design/light-theme.md)). The QML dialogs drew `#DEDEDE` (B2), the classic dialogs
  `#9C9C9B`; both draw `#DEDEDE` now. `color(dark, light)` ignored the light value whenever the map knew the dark
  one: 113 calls with two literal colours, 228 in all (through VLCStyle properties, helpers, dynamic values). A
  light value given now wins over the map, and each of the 228 was checked against *Player - Light* (2425:13624,
  pixel-compared with its dark twin 187:328): wherever the frame draws the colour it is the map's (e.g. *15 items*
  `#6B6B6B`, not the `#7C7C7B` given; the crumb and the times `#2E2E2E`, not `#4D4D4D`), so all 228 now write the
  map's value or leave the light value out: the light theme looks as before, the dark theme is unchanged.
  `check_qml.py` fails on a light value that differs from the map's unless listed. Eight dark values the frame does
  not draw (`#EAEAEA`, `#C6C6C6`, `#969696`, `#0E0E0E`, `#222222`, `#404040`, `#151515`, `#373737`) keep the map's
  value.
- ✅ **The opaque Light styles: decided 2026-10-29, keep the frame's colours.** The file has 24 *Light/* colour
  styles (no variables). The light frame draws its panels as *Light/BG/A3 Transparent* (`#D5D5D5` 75 %) and *B1
  Transparent* (`#E7E7E7` 80 %) over the dark video, which gives the `#ABABAA` and `#C2C2C1` the app draws as solid
  colours; the app stays 1:1 with that frame. The opaque styles are not used: several do not work as a theme (FG/1
  and FG/2 keep their dark values, FG/A4 is darker than FG/A3). [design/light-theme.md](../design/light-theme.md).
- Typography: dialog titles are 14 px (`#8F8F8F`, box 17 in a 32 row), not 16 px at 175 %; 16 px is the Settings
  header title. Widget (right-click) menus are 14 px, not 16. Onboarding: "Welcome to VLC!" is 32 px; some
  onboarding texts are 15 px with a line of 1.3.
- The Inter descender is 0.2421875 em (1.2109375 − 0.96875), not 0.2412.
- Seek preview: the frame is 252 wide in a 272 × 189 card (Figma 2151:9673), radius 12, not 224 and 10.
- Accent red, Bright: `#3B150D` is 0.26 × rounded half up; Qt's float rounding can give `#3A150D` (within the
  1-per-channel rounding the table allows).
- Not in the tables: Home folder cards `#1E1E1E` (light `#ABABAA`), the 95 % B1 over the canvas `#0F0F0F`, the
  modal scrim (black 45 %).

### Colours

The light value is what `VLCStyle.redesign.color()` returns for the dark one (measured from *Player - Light*).

| Figma style           | Dark      | Light     | In the app                                                    |
|-----------------------|-----------|-----------|---------------------------------------------------------------|
| Dark/BG/B1            | `#0E0E0E` | `#C2C2C1` | `windowBackground`; Settings, dialogs, compact library at 95 % |
| Dark/BG/B2            | `#090909` | `#DEDEDE` | `seekBackground`; wells; dialog title bars; settings header    |
| Dark/BG/A1            | `#222222` | `#9C9C9B` | `controlHoverBackground`                                       |
| Dark/BG/A2            | `#1F1F1F` | —         | Figma only                                                     |
| Dark/BG/A3            | `#1B1B1B` | `#ABABAA` | `playerControlBackground`, `playerTopbarBackground`, buttons   |
| Dark/BG/A4            | `#191919` | `#ABABAA` | `sidebarBackground`, `controlBackground`; menus at 95 %        |
| Dark/BG/A5            | `#151515` | `#B5B5B4` | hovered rows                                                   |
| Dark/BG/Accent Bright | `#371F06` | tinted    | `accentBackground` (0.26 × accent); light: `#DEDEDE` + accent 35 % |
| Dark/Accent/Main      | `#D37918` | same      | `accent`                                                       |
| Dark/Accent/DIm       | `#AB6314` | same      | `accentDim` (0.81 × accent)                                    |
| Dark/Accent/Logo      | `#D37918` | same      | `logoColor` (the cone)                                         |
| Dark/FG/1             | `#EAEAEA` | `#2E2E2E` | `textPrimary`                                                  |
| Dark/FG/2             | `#C6C6C6` | `#2E2E2E` | settings section titles                                        |
| Dark/FG/A1            | `#969696` | `#4D4D4D` | `textSecondary`                                                |
| Dark/FG/A2            | `#8F8F8F` | `#2E2E2E` | `textMuted`: menu labels, icons                                |
| Dark/FG/A3            | `#6B6B6B` | `#6B6B6B` | menu shortcuts, dimmed items                                   |
| Dark/FG/A4            | `#404040` | `#929291` | `textDisabled`, placeholders                                   |
| Dark/FG/B1            | `#161616` | —         | Figma only                                                     |
| Dark/Divider/Dim      | `#222222` | `#9C9C9B` | `separator`                                                    |
| Dark/Divider/Bright   | `#373737` | `#8E8E8D` | `border`                                                       |
| (warning, not Figma)  | `#E4A580` | `#7A1414` | settings warnings and errors                                   |
| (scroll bar handle)   | `#6B6B6B` | `#2E2E2E` | scroll bars of Settings                                        |
| bg blur               | blur 50   | —         | 🟢 solid panels at 95 %: a blur changes at most 5 % of a pixel  |
| bg blur + shadow      | + shadow  | —         | 🟢 shadow 0 8, blur 15, `#000000` 46 % · 🟢 solid at 95 %        |

### Accents

`VLCStyle.redesign.accentChoices`, in the onboarding's order. Dim (0.81 ×) and Bright (0.26 ×) are computed, except
the default's (the design's values); rounding may change a channel by 1.

| #  | Accent             | Dim       | Bright    | Bright (light) |
|----|--------------------|-----------|-----------|----------------|
| 1  | `#D37918` orange   | `#AB6314` | `#371F06` | `#DABB99`      |
| 2  | `#E15033` red      | `#B64129` | `#3B150D` | `#DFACA2`      |
| 3  | `#C49D24` yellow   | `#9F7F1D` | `#332909` | `#D5C79D`      |
| 4  | `#18A235` green    | `#13832B` | `#062A0E` | `#99C9A3`      |
| 5  | `#18AAD3` cyan     | `#138AAB` | `#062C37` | `#99CCDA`      |
| 6  | `#185DD4` blue     | `#134BAC` | `#061837` | `#99B1DB`      |
| 7  | `#8E41FF` purple   | `#7335CF` | `#251142` | `#C2A7EA`      |
| 8  | `#F051B5` pink     | `#C24293` | `#3E152F` | `#E4ADD0`      |
| 9  | `#AFAFAF` grey     | `#8E8E8E` | `#2E2E2E` | `#CECECE`      |

**Follow the Windows accent color** (not in the design; `redesign/accent` = `system`, `RedesignAccent` in
`util/redesign_accent.cpp`): a toggle row under the swatches in Settings > Appearance, as Developer mode (42 high,
label 14 px `#8F8F8F`, the Toggle at the end), off by default and shown at once; on, no swatch shows as chosen, and
picking one turns it off (off goes back to the colour chosen before, else the orange). The 9 swatches and the
onboarding's 9 discs stay as Figma draws them. The colour is Qt's
`QPalette::Accent` (Qt 6.6+ reads it from the system), on Windows else
`HKCU\Software\Microsoft\Windows\DWM\AccentColor`; it is read again on `ApplicationPaletteChange`,
`colorSchemeChanged`, `WM_SETTINGCHANGE` "ImmersiveColorSet", `WM_DWMCOLORIZATIONCOLORCHANGED` and
`WM_SYSCOLORCHANGE` (after 250 ms), and if Windows changes the registry without Qt's palette following, the
registry wins. Without a system accent (Linux without one, Qt's default highlight `#308CC6`): the redesign orange.
**Readability rule:** the 9 accents are drawn unchanged on both themes and range in WCAG relative luminance from
0.128 (the blue, 3.3:1 on `#0E0E0E`) to 0.429 (the grey). A system colour outside that range keeps its hue and
saturation and gets the HSL lightness that brings its luminance to the nearest end, so it is never darker than the
blue on the dark theme nor lighter than the grey on the light theme; Dim, Bright and the light tint then come from
it as for the others.

### Buttons on their panels (decided 2026-10-29, the owner's report)

Figma draws the neutral buttons in the fill of the panel they sit on, or one step from it: *Cancel*, *Licenses &
authors*, *GitHub*, *Don't restore* `#1B1B1B` on the dialogs' `#191919` (1.0:1), Settings' *Browse* / *Reset* /
*Edit Keyboard Shortcuts* `#191919` on `#0E0E0E` (1.1:1), the classic dialogs' buttons `#191919`; in the light theme
`#ABABAA` on `#ABABAA`. They melted into the panel. Measured (WCAG relative luminance), dark and light:

| Button | Fill on panel | Text on fill | Decision |
|---|---|---|---|
| Neutral (RedesignButton, RedesignDialog's Cancel, About) | 1.0:1 (both themes) | `#8F8F8F` 5.3:1, light `#2E2E2E` 5.9:1 | 🟢 + 1 px frame `#4C4A48` (the window border token): 2.0:1 on `#191919`, 3.8:1 on `#ABABAA` |
| Settings buttons (SettingsButton) | 1.1:1 | 5.3:1 / 5.9:1 | 🟢 + the same frame |
| Classic dialogs (QPushButton) | 1.0–1.1:1 | 5.3:1 / 5.9:1 | 🟢 + the same frame (`redesign_widget_theme.cpp`); default and checked buttons keep their accent fill, flat ones none |
| Accent buttons of the QML dialogs (Save, Close) | `#371F06` on `#191919`, the same in the light theme | accent 4.8:1 | unchanged |
| Accent fill of the classic dialogs, light theme (default button, selected tab, row, selection) | tint `#DABB99` | accent **1.4–2.7:1** ✗ (orange 1.8) | 🟢 text `accent.darker(220)` (`$(onAccent)`): 5.1–6.4:1 on each of the 9 tints (orange 5.6) |
| Settings ActionButton | `#202020` + `#353535` frame | `#D0D0D0` | already framed: unchanged |
| Icon-only buttons (bar, top bar, sidebar toggles, ×, ⋯, sort/view, chips; icon-only QPushButtons of the classic dialogs) | transparent by design (the glyph is the button) | icons `#8F8F8F` 5.3:1 on `#1B1B1B` | **never a frame** (owner rule): readable by the glyph colour and the design's hover, pressed, active and focus states only |

The frame is the one colour both themes share (the light map keeps `#4C4A48`), so a button reads as one in either
theme and over the video.

### Typography

Inter 3.19 (variable) with every advance one unit wider (Qt truncates advances to 1/64 px), distance-field
rendering, no hinting, greyscale antialiasing. A line is 1.2109 em (ascender 0.96875, descender 0.2412) centred in a
box of whole pixels (17 px for 14 px text), placed with `VLCStyle.redesign.textBaseline()`. Keycaps: DM Mono.

| Use                            | Font                  | Size (px)            | Line       |
|--------------------------------|-----------------------|----------------------|------------|
| Interface text, QML menus      | Inter Regular         | 14 (`fontNormal`)    | box 17     |
| Buttons                        | Inter SemiBold        | 14                   | box 17     |
| Slider scales, small labels    | Inter Regular         | 12 (`fontSmall`)     |            |
| Player control texts           | Inter Regular         | 15 (`fontControl`)   |            |
| Dialog titles                  | Inter                 | 16                   | 175 %      |
| Settings section titles        | Inter, `#C6C6C6`      | 16                   | 19         |
| Widget menus (right-click)     | Inter                 | 16                   |            |
| Music title                    | Inter                 | 24                   | box 29     |
| Onboarding titles / texts      | Inter Light           | 24 / 16              | 175 % / —  |
| Keycaps                        | DM Mono Regular       |                      | 1.302 em   |

### Sizes and spacing (px)

| Element              | Values                                                                       | Source                      |
|----------------------|------------------------------------------------------------------------------|-----------------------------|
| Top bar              | 40 high, padding 6; icons in 28 × 28 boxes, 10 apart; cone in 38 × 28        | `topbarHeight`, TopBar.qml  |
| Control bar          | rows 54; controls 28, centred; 20 from the sides; gaps 20 and 8              | `controlHeight` and others  |
| Play button          | 54 × 28 (a 48 pill while customizing)                                        | `playWidth`, PlayButton.qml |
| Seek bar             | 28 high, handle 8, inset 2                                                   | `seekHeight`, `seekHandleWidth` |
| Volume · time        | 88 × 28 · 76 wide                                                            | `volumeWidth`, `timeWidth`  |
| Video frame          | 10 on the sides, 1 under the top bar, corners 9; none in fullscreen          | Player.qml                  |
| Library sidebar      | 217 wide; rows 32 + gap 14 (46); padding 12 / 16                             | `sidebarWidth`              |
| Compact library      | sections column 50 + panel 377                                               | CompactLibrary.qml          |
| Queue card           | 400 wide, header 50                                                          | QueueCard.qml               |
| Library header       | padding 20, row 34                                                           | LibraryHeader.qml           |
| Home                 | sections padded 20, cards 20 around, 17 between; folder cards `#1E1E1E`      | HomePage.qml                |
| Menus                | 265 wide (⋯ 375, right-click 292), padding 4, rows 48 (padding 2 / 14)       | RedesignMenu.qml            |
| Dialogs              | title bar padding 9, title 32; content 22 / 20, gap 20; footer 72, buttons 100 × 32 | RedesignDialog.qml   |
| Text input           | one line 37 (row 41), several 194; padding 8 / 18 / 8 / 12; 2 border inside  | RedesignTextArea.qml        |
| Settings window      | header 50; sidebar 200 in an 8 margin (titles 33, items 40); page 24 / 20     | SettingsDialog.qml          |
| Settings rows        | 42 toggle, 46 dropdown or field, 55–57 slider                                | SettingsOptionRow.qml       |
| Toggle               | 68 × 32 well, 33 × 26 label, 26 × 26 square                                  | CheckButton.qml             |
| Dropdown · segmented | 320 × 36 well, 2 padding, option 316 × 32 · options 32, gap 2                | SettingsDropdown.qml        |
| Slider               | track 320 × 16, fill 12, handle 8 × 24, labels 12; 57 with labels            | SettingsSlider.qml          |
| Text field · colour  | 36 high, 2 border, text 12 in · 320 × 32, swatch 22 × 22                     | SettingsTextField.qml       |
| Mini player          | padding 8, video 375 × 210.94                                                | LibraryMiniPlayer.qml       |
| Seek preview         | frame 224 wide, height from the video                                        | SeekFramePreview.qml        |
| Music cover          | 738 × 737 at 1920 × 1080; glow `#FFFFFF` 3 %, blur 90.5, spread 64           | AudioContent.qml            |
| Shadows              | menus, dialogs: 0 8, blur 15, 46 % · mini player: 0 0, blur 11.8, 38 %       | RedesignMenu.qml            |

### Corner radii, icon sizes, windows (px)

| Radius | Used for                                                       |
|--------|----------------------------------------------------------------|
| 2      | Advanced Options bar, inline equalizer panel, colour swatch    |
| 3      | toggle label and square                                        |
| 4      | grid covers, small inner fills                                 |
| 6      | controls: buttons, fields, wells, menu rows, sidebar, queue card |
| 9      | the video frame's corners                                      |
| 10     | menus, resume card, seek preview, Sorting Options              |
| 12     | Home folder cards, onboarding theme swatches                   |
| 14     | dialogs, Settings, Customize panel, mini player                |
| 23     | the ring of the chosen theme (onboarding)                      |

| Icon size | Used for                                                              |
|-----------|-----------------------------------------------------------------------|
| 24        | standard glyph (`iconSize`): menus, chevrons, settings sidebar         |
| 28 × 28   | top bar and control bar boxes                                         |
| 32 × 32   | dialog close (around a 12 px cross), settings sidebar box, "add" icon  |
| 22        | the play triangle (between paddings of 17 and 15)                     |

| Window                              | Size                                                       |
|-------------------------------------|------------------------------------------------------------|
| Design frames                       | 1920 × 1080                                                |
| Main window, first start            | 1280 × 720 (at most 80 % of the screen), centred           |
| Minimum width · layout steps        | 500 · small up to 600, medium 1000                         |
| Settings                            | 1048 × 865                                                 |
| Add Subtitles, Keyboard Shortcuts   | 1048 × 800 (content 632)                                   |
| Open network stream                 | 1048 × 631 (content 509)                                   |
| New playlist                        | 713 × 589                                                  |
| Onboarding                          | 1090 × 759                                                 |
| Customize Player panel              | 1048 × 655, 23 above the middle                            |
| Visualizer · HDR popups             | 400 × 400 · 400 × 445                                      |

## 7. Desktop for Windows: what is done

Shipped in 0.1.0 to 0.2.6 ([changelog](../CHANGELOG.md)). Work since 0.2.6 is in section 8.

**Player**

- 🟢 Video framed between the bars, rounded corners; no frame in fullscreen; bars auto-hide in fullscreen
- 🟢 Redesigned top bar; Windows 11 snap layouts; maximize shows a restore icon
- 🟢 Skip ±15 s (±10 s buttons optional); times with hours; a click shows the remaining time
- 🟢 Cone volume up to 200 %; startup volume
- 🟢 Frame previews on the seek bar, decoded ahead and kept (48 MB at most, local files)
- 🟢 Waveform seek bar for music (local, up to 1 GB and 8 minutes); waveform visualisation
- 🟢 Music view: artwork, blurred backdrop, lyrics; Visualizer button; right-click on music
- 🟢 Queue card: Queue, Bookmarks, Chapters; bookmarks added and removed in place
- 🟢 Compact library over the video: sections, breadcrumb, search, sort, progress, play counts
- 🟢 Tracks panel: subtitles by language, external tracks, sync timeline, series presets, *None* video track
- 🟢 Picture-in-picture, mini player with queue, sleep timer, A-B loop, speed, record, snapshot
- 🟢 Hide UI (Ctrl+\\); fullscreen from any view (F, F11, Escape, double-click); fullscreen button in the bar
- 🟢 Right-click and ⋯ menus redrawn; classic menus with two-tone icons
- 🟢 Resume card (or resume always / never); HDR output: Auto, Off, HDR10, HLG (libplacebo)

**Library**

- 🟢 Home: Continue Watching, Listen Again, Frequently Visited Folders
- 🟢 Folder browser with breadcrumbs; network folders listed in the background
- 🟢 Recent and Playlists pages; grouping by name or folder; back and forward
- 🟢 Playlists: create, favourite, shuffle play, export
- 🟢 Video cards: file names, watched dimmed, progress as an accent line

**Customize and themes**

- 🟢 Drag and drop on the player: palette, drops between controls, timeline on its own row
- 🟢 Profiles Default, Movies, Shows, Music, Work; New, Rename, Clone, Delete
- 🟢 About 20 new control bar buttons and widgets (±10 s, PiP, file name, frame rate, HDR, zoom…)
- 🟢 Dark, Light, System themes; 9 accents

**Settings**

- 🟢 One window, 13 sections, search (labels and shortcuts), saved on close, *Advanced Options*
- 🟢 The design's controls, all usable with the keyboard
- 🟢 Many more VLC options; developer mode with *All VLC options*; restart hints; errors shown
- 🟢 Rescan plugins, open the configuration folder, reset all
- 🟢 Shortcuts editor: several keys per action, capture, reset

**Subtitles**

- 🟢 Choices remembered per file and per series; files next to the video load by themselves
- 🟢 Association dialog for a file, folder or playlist; external audio tracks
- 🟢 OpenSubtitles with the user's key; safe archives (16 MB, subtitles only); cache of 500 media

**Casting**

- 🟢 Cast button, DLNA and Chromecast discovery
- 🟢 The firewall asked only when needed, never twice
- 🟢 Conversion when the TV can't play a file, subtitles burned in
- 🟢 Back from the TV: clean picture, playback goes on where the TV was

**Sound**

- 🟢 Seamless switching of the default device while playing (#3)
- 🟢 200 ms WASAPI buffer: no break-up on a busy PC

**Installer and updates**

- 🟢 Installer drawn like the app (English, Hebrew); per user, or for everyone
- 🟢 File associations (about 130 formats) without taking over the user's choices; Explorer entries
- 🟢 Uninstall gives every file type back to the app it had before
- 🟢 Daily update check; small updates (binary deltas), SHA-256 checked, rolled back on failure
- 🟢 Signed checksums (BUG-006, 2026-10-28): `SHA256SUMS.txt.sig` by the project's release key (ECDSA P-256),
  checked with CNG before any checksum is used; required from 0.4.0 on (`FIRST_SIGNED_VERSION`). Key and
  commands: `extras/juxtopposed/signing/release-key.ps1`; `make-release.ps1` signs. Tested: sign/verify round
  trip, openssl cross-check, the C verifier on good, tampered, flipped and wrong-key signatures. Still to test: an
  update from a 0.4.0 build to a signed release.
- 🟢 *Restart now* reopens the media where it was in about two seconds; portable copies update too

**Windows and robustness**

- 🟢 Several copies at once; fast start; quick first start after installing
- 🟢 Three interface/core deadlocks fixed; VLC 4's pause → seek → play freeze fixed
- 🟢 Direct3D 11 device leak fixed: threads and memory flat over playlists
- 🟢 Folders named in other alphabets work (Lua scripts)
- 🟢 English by default
- 🟢 Design credit in About, README, `CREDITS.md` and the package; reproducible Docker build; weekly upstream merge

## 8. Next release: 0.3.0

### 8.1 Release policy

Everything in this section belongs to 0.3.0: no later versions are planned before it ships. What is ready and passes
the quality gates when the owner decides to release ships; the rest stays here for the release after. The version
becomes 1.0 when every frame is pixel-checked, the light theme is complete and VLC 4.0 is released.

### 8.2 Playback, stability and player

- 🟢 Surround: 5.1 and 7.1 no longer jump between speakers; every layout mixed right to stereo; 6.1 rear centre kept
- 🟢 Explorer: a file opened while VLC plays starts at once (0.1 s) and raises the window; a hung VLC can't block it
- 🟢 First start: no firewall prompt (no ports opened), the welcome waits, a file opens in 0.75 s
- 🟢 Memory flat over long sessions (1,400 media changes in 25 minutes)
- 🟢 The player bar shows the current media's name, title and artist
- 🟢 Videos decoded by the processor start quicker (Direct3D device kept)
- 🟢 Conversion: the crash of every audio + video conversion fixed (also in VLC 4); the end kept
- 🟢 Video effects: 6 crashes fixed, 40 effects checked alone and in chains
- 🟢 Damaged files: 148 damaged copies of 35 formats play without a crash or hang
- 🟢 Quitting after a film is quick again
- 🟢 The idle player shows Figma's pixel cat, drawn as blocks
- 🟢 Popups close on a click outside without pausing the video
- 🟢 The seek bar no longer runs its loading animation when nothing plays (it redrew the window without end)
- 🟢 An update keeps the settings, the portable zip too: a new copy starts with those of the copy used last
- 🟢 A big library (3,000 songs, 400 episodes): indexed in 100 s; its pages open with at most 42 ms without an
  answer, fast scrolling at most 10 ms; memory flat at about 200 MB; the library lists start A-Z
- 🟢 Small windows, down to the smallest (320 x 360): the main menu shows that it scrolls, the library panel fits
  and its sections scroll, a narrow bar keeps the same buttons at every start (outer ones last)

### 8.3 Light theme and accents

- 🟢 Player chrome and icons recoloured (Player - Light)
- 🟢 Tracks popup, row hovers included
- 🟢 Subtitles panel
- 🟢 Profiles menu
- 🟢 Onboarding: the six files have a light branch (dark unchanged)
- 🟢 Shortcut capture, reset and restart popups; their errors in the accent
- 🟢 Cast and visualization popups
- 🟢 Mini queue
- 🟢 Language list
- 🟢 Text selection colours
- 🟢 Customize drop zone
- 🟢 Effect sliders follow the accent
- 🟢 Every check mark and active icon follows the accent (cast, visualizer, HDR, subtitle associations, option
  items, crop link, folder play outline, compact library sections, queue sort dot, Recent, *This computer*,
  visualizer icons, side navigation, settings sidebar); the default accent pixel-identical · checked in the app with
  a blue accent (settings sidebar, check marks, the visualizer's two-tone icons)
- 🟢 Settings scroll bar handles visible: `#6B6B6B` dark, `#2E2E2E` light · in the app ⏳
- 🟢 Warning colour readable: `#E4A580` dark, `#7A1414` light · in the app ⏳
- 🟢 The whole app checked in light: player, tracks and subtitles window, cast window, ⋯ menu, classic dialogs
- 🟢 Text contrast measured (WCAG 2.1, 2026-10-23): the texts of the design pass AA (4.5:1) on every panel but its
  dim greys: dark `#6B6B6B` 3.3 to 3.7 and `#5F5F5F` 2.8 to 3.1 (hints, descriptions, watched videos), light
  `#6B6B6B` 2.3 to 3.0 on the panels and `#4D4D4D` 4.1 on lists (the `#5A5A59` measured first was never drawn:
  the colour map won, [design/light-theme.md](../design/light-theme.md)). Kept as the design draws them; *Increase text contrast*
  (Interface › Accessibility, off) draws them `#8A8A8A` (dark) and `#333333` (light), at least 4.6:1 on every panel
  and hover background, and the (i) icons `#707070` / `#575756`, at least 3.1:1 (the 3:1 of icons), in
  `VLCStyle.redesign.color()`

### 8.4 Popups and menus

- 🟢 ⋯ main menu drawn as the frame, opens and closes on its button
- 🟢 Profile submenu
- 🟢 Right-click menu drawn as the frame
- 🟢 Subtitles/tracks popup: opens and closes on its button; a click outside only closes it; the video keeps playing
- 🟢 Cast popup, the same
- 🟢 Sleep timer, the same
- 🟢 Visualizer, the same
- 🟢 HDR, the same
- 🟢 Every Settings dropdown, the same
- 🟢 Language picker, the same
- 🟢 Library Sort, View and More, the same
- 🟢 Library item context menu as the design's card
- 🟢 Folder context menu as a card
- 🟢 File context menu as a card
- 🟢 Playlist context menu as a card

### 8.5 Settings rows

The design's settings frames hold 211 rows (counted from their texts, each page once); the app adds one. All of
them are in the app.

- 🟢 206 rows of the design on the 13 pages
- 🟢 *Show confirmation and error dialogs* (Global, `qt-error-dialogs`): no error popup, questions answered yes;
  deleting a file still asks · checked in the app: a media that cannot open shows its error only with it on
- 🟢 *Additional command line options* (Global, advanced; new core option `extra-options`, read at every start; the
  command line wins; `--help`, `--config` and the like ignored) · checked in the app (`--no-qt-bgcone` from vlcrc)
- 🟢 *Show controls in fullscreen* (Interface, `qt-fs-controller`, live) · in the app ⏳
- 🟢 *When you use a shortcut in full screen* (Interface › Playback Controls, new, `qt-fs-shortcut-feedback`, live,
  #72): *Show the controls* (default, as before) / *Show only the progress* (a 4 px accent line on the bottom edge and
  a message at the top centre: the step of the jumps in a row and the time) / *Show only a message*; the core's OSD
  for that key goes into the message (`intf-key-feedback`, src/video_output/video_text.c, src/player/osd.c); the
  volume keys keep the volume indicator · checked in the app (Windows, hidden desktop: Right ×3 `+30 s`, Space
  *Paused*, `a` *Aspect ratio: 16:9*, mouse and Tab show the bar, windowed unchanged, Hebrew)
- 🟢 *Show cover art in the window when playing audio* (Interface, advanced, `qt-bgcone`) · checked in the app (off: the
  dark placeholder of the theme)
- 🟢 *Show the playlist as a tree* (Interface › Playlist, `playlist-tree`, live): VLC 4's queue is flat, so the queue
  shows its media under the folder (or the host) they come from, as headings; checked in the app
- 🟢 *Always show the player bar* (Interface › Playback Controls, new, default off, live): the bar stays on Home and
  every page with nothing playing (times `--:--`); its cover and the player switch open the empty player with the
  pixel cat; Play starts the queue or opens files

The dashboard counts 211 of 212 rows (the design's 211 and the new one); the 0.3.0 bar counts these 7 lines.

### 8.6 Classic dialogs

All classic windows go through one hook, `redesign_widget_theme.cpp`, applied from `qvlcframe.cpp`
(`QVLCDialog::setWindowTransientParent()`), and follow Dark / Light and the accent live.

- 🟢 The hook, for every `QVLCDialog` and `QVLCFrame` window
- 🟢 Open Media: File, Disc, Network and Capture Device tabs
- 🟢 Convert / Save
- 🟢 Media Information; its bitrate graph readable in dark
- 🟢 Messages; the log colours readable in dark
- 🟢 Bookmarks window
- 🟢 Advanced preferences (*All VLC options*)
- 🟢 EPG, VLM, help, message boxes
- 🟢 The crash it caused at start (the shared menu style wrapped by a dialog's style sheet, 1 start in 2) fixed;
  6 runs clean
- 🟢 Go to time, statistics, plugins list (the same hook) · in the app ⏳
- 🟢 A stray separator line in the Disc tab (removed, build 121)
- 🟢 Go to time, statistics, plugins list and folder information redrawn in QML (2026-10-28, build ⏳):
  `RedesignGoToTimeDialog`, `RedesignStatisticsDialog` (new Tools entry *Media Statistics*, bitrate graph),
  `RedesignPluginsDialog` (plugins and Lua extensions; add-ons stay in Settings ▸ Extensions),
  `RedesignFolderInfoDialog` (the folder menu's Info); data from `redesign_tools.cpp`. The classic windows remain
  for skins; the Statistics tab of Media Information stays · in the app ⏳
- 🟢 No plain Windows or Qt box left (2026-10-28, build ⏳): every message, question and prompt is a redesign
  dialog. In the window: `RedesignMessageDialog.qml` (from `DialogsProvider::showRedesignMessage()`): the play
  queue to restore after a crash (*Restore the play queue?*, *Restore* / *Don't restore*, not blocking), the
  library's confirmations (named actions), rename playlist, paste links, `messageDialog()`. The core's login,
  question and progress dialogs (`Dialogs.qml`) and the error banner. Elsewhere (a classic window asking, no
  interface, the window hidden): `RedesignMessageBox`, frameless, the same sizes and colours. Before Qt
  (`bin/winvlc_message.c`, GDI + DWM): could not start, the Windows version check, the crash report question
- 🟢 The extension and fingerprint windows through the hook too
- ⏳ In the app: the recovery question after a forced kill, a share's login, the start failure (`--foo`
  does not fail libvlc: rename `plugins` in a test copy), light theme, 150 % scale, right to left
- 🟢 The classic windows get the redesign's title bar (`redesign_window_frame.cpp`, from the hook): #090909, Inter
  14 title, the redesign's icons; Windows: native frame kept (snap, resize, shadow, Windows 11 corners), caption
  removed by `WM_NCCALCSIZE`, the bar hit-tested as `HTCAPTION` · in the app ⏳ (Windows 10 has no top border line;
  the snap layouts flyout on the maximize button is not offered; Linux and macOS keep the system bar)

### 8.7 Casting

- 🟢 The TV starts once, with the picture and the sound together
- 🟢 Every film to its last picture (also with a subtitle file, and the next film of a playlist)
- 🟢 Playlists and subtitle files while casting
- 🟢 4K made smaller by the graphics card: four times faster
- 🟢 Lighter: each picture sent at once, half the memory
- 🟢 50/60 fps films at 25/30 on the TV
- 🟢 TVs listed before the panel opens, the last one used at the top
- 🟢 Samsung (UE55MU8000): a paused cast is kept (a trickle of null packets while paused)
- 🟢 Samsung: a film sent as it is goes as MPEG-TS; a TV that stops it gets it converted
- 🟢 The real-TV gate on the 0.3.0 candidate (build 193, 2026-10-25, the real test TV): converted with subtitles: started in
  3.5 s, paused 1 min and 5 min (paused the whole time), resumed, seeked, next file, the last film to its end; sent as
  it is (AVC_TS_NA_ISO): started mid-film in 2.5 s, seeked to 25 s before the end, the TV played to the end and the
  player stayed playing until it had; quit in 0.5 s. Earlier: 2026-10-24 on build 174 (the real test TV, a Samsung): start, pause 1 min and
  5 min (paused the whole time), seek, resume, next file, the end (stopped at 29.3 of 30 s), converted with
  subtitles; and on build 178 a cast sent as-is, started mid-film, seeked to 25 s before the end: the TV played to
  the end and the player stayed playing until it had (the end of a cast mid-film, ff54815d10, d0e1f85b1e, and the
  last frames of MPEG-TS, 95722c717a, fixed with the fake TV first); the same run repeated on build 193 above
- 🟡 Other brands: a real Google Chromecast Ultra checked 2026-10-25 on the release binary (start mid-film with
  subtitles, pause, play, seek, another subtitle, subtitles off: the device stayed PLAYING through the subtitle
  change, no reload, no error); no Android TV, LG or Sony was tested: through
  device reports
- 🟢 **Casting final pass (2026-10-29, `feature/cast-final`, fakes)**: a live TV channel (Pluto TV, HLS) cast to a
  Chromecast crashed VLC at its end (zapping, stop, quit): `DEMUX_GET_LENGTH` without its live argument
  (`52ce2e82fc`); zapping while casting now works, and a stream restarting its picture reloads the TV once
  (`1880587aa0`); quitting while casting took 16.5 s and left the TV playing: 2 s, the TV stopped (same commit);
  the cast list searches as long as it is open, hidden devices stay hidden under both names, no search by itself
  with *Discover cast devices* off, the casting screen on the window background with the file name, the subtitles
  button kept while casting (`59935ee51d`). Checked with the fakes: start, pause, resume, seek, volume, back here,
  a playlist to its end (both films to their last picture), quit; DLNA errors 716 (*couldn't read*), the TV
  stopping by itself (*stopped playing*), with *Try again* / *Play here*.
- 🟢 Memory over 20 cast / back rounds (fake Chromecast, 70-min film, hidden desktop): private 286 → 290 MB,
  threads 242–246, handles 1,510–1,530, the time going on each way; a Hebrew subtitle file burnt into the cast in
  the right order (fake Chromecast's stream checked), VLC 1.2 cores while converting 1080p with subtitles; the
  panel and the casting card in light, Hebrew (dark) and zoom 1.5 and 2.
- 🟡 DLNA and live channels (fake TV, Pluto TV): no crash, zapping works, but a channel's picture restarting just
  after it starts makes the TV get a new stream 3–5 s after the first (two `SetAVTransportURI` per channel), and a
  cast started on a channel already playing went out with the sound only. The DLNA output needs the Chromecast's
  hold-again (`1880587aa0`): not done, no build was possible (Docker stopped for the disk clean-up).
- ⬜ the test TV not re-checked on this branch: the test copy (`qa\app`) has no firewall rule, and casting would
  have shown Windows' administrator prompt. Last real-TV check: build 193.
- 🟡 A TV that keeps its connection but stops answering (the fake's *off* mode) is noticed only after libupnp's
  30 s timeouts (twice), and a quit then waits for the call in flight: a limit of libupnp's blocking SOAP calls.
- 🟢 A *TV compatibility* wiki page fed by the reports (docs/wiki/TV-Compatibility.md, and the issue form
  `.github/ISSUE_TEMPLATE/tv_report.yml` it links to)

Kept as it is: the Samsung TV rejects VLC's `PrepareForConnection` (arguments not in the UPnP order). It does no harm,
and an accepted request made the TV fail after a pause in a test.

### 8.8 Design and library

- 🟢 Resume card as in Figma: the watched time and one *Continue Watching* button (checked in the app)
- 🟢 New playlist with a custom thumbnail (PNG, 1024 px at most, deleted with the playlist) · in the app ⏳
- 🟢 Empty playlists: Save needs only a title (checked in the app: the playlist shows the dark video placeholder)
- 🟢 The compact library's Home with the sections of the library's Home, in its order
- 🟢 Background blur (50 px) behind floating panels: not drawn, the panels are 95 % opaque (at most 13 grey levels
  show through, under the pixel tolerance; no blur pass for weak graphics cards)
- 🟢 HDR10+ and Dolby Vision listed with the reason they cannot be chosen (Windows offers no way to send them)
- 🟢 Geometry, overlay and advanced video filters in the effects panel
- 🟢 Setting Preset and Audio Visualizer compared with 2372:8834 and 2372:8639 (the presets of the Effects window)
- 🟢 Editing the music bar verified: a control dragged from the palette onto it and saved (`$1` of the profile);
  the mini player card keeps the fixed controls of 970:3091, and Customize Player from the library shows the player
  to edit its bars in place
- 🟢 Pixel check of all 103 frames (§11): the two hover states (177:98, 2151:9673) in Windows Sandbox, where real
  mouse input stays inside it: the button's hover box 30 x 32 at white 6 %, the preview's time 15 px
- 🟢 Subtitle cues drawn on the seek bar: the lines of the subtitle file shown (added, found next to the video,
  downloaded), `#6B6B6B` dark / `#5A5A59` light, 4 px high in the middle of the bar, under the played fill, joined
  under 2 px, painted once per width; the line at the hovered time in the frame preview; Settings, Subtitles,
  Timing *Show subtitle lines on the seek bar* (`qt-seek-subtitle-cues`, live). Embedded text tracks: not drawn
  (VLC 4 reads their lines only as they play) · in the app ⏳
- 🟢 A *What's new* card after an update: the first start of a new version (installer, small update, a portable
  copy that took an older one's settings) shows the bold headlines of its *Added*, *Changed* and *Fixed* in
  CHANGELOG.md (carried in the resources), with *Full changelog*; once a version (`redesign/whats-new-seen`), not
  on a new install (the welcome), after the film when VLC opened with one; Settings, General, *Show what's new
  after an update* (on). The notes stay in English · in the app ⏳
- 🟢 The accent following the Windows accent colour (an option): *Follow the Windows accent color* under the
  swatches in Settings > Appearance (`redesign/accent` = `system`), followed live, made readable (§6 Accents) · in the app ⏳

### 8.9 Quality and hardware

- 🟡 Code-signed builds: **SignPath Foundation accepted the project 2026-11-20; nothing signed until the first signed release**; README, wiki and the policy say the
  releases are not code-signed (decision 2: SignPath Foundation, free for open source): the CI jobs, the artifact
  configurations, `CODE_SIGNING_POLICY.md` and the steps (docs/code-signing.md) are ready, and every binary carries
  VLC Redesign's name and version, and the two features that go online are chosen at install (or at the first
  start of a portable copy) with the policy linked. Set up 2026-11-20: the project, its policies and the CI user
  made by SignPath Foundation; the artifact configurations `package` and `installer` added (no `description` on
  `<authenticode-sign>`: refused on their plan; the installer's path takes the platform, win64 or winarm64, which
  the release job now passes); the CI user's token in the secret `SIGNPATH_API_TOKEN`, the organization and the
  project in variables; README has its *Code signing policy* section. First test-signing run 11-20 (44724010810):
  both packages signed once the SignPath GitHub App was installed (required, not optional as the doc said); both
  installers refused, product name "VLC Redesign" and 48 spaces (Inno Setup fills fixed-size fields; SignPath
  Foundation's terms require the name and version checked on every signed file, so the check stays):
  `installer/trim-version-info.py` trims them in place, called by make-release.ps1 and the ARM64 install test (#121).
  Second run 11-20 (44801403406): SignPath signed the package and the installer of both platforms; the release job
  refused the installers' test signature, read by Windows as `UnknownError` (untrusted root), not the `NotTrusted` it
  expected: it now takes that for test-signing when the root is the chain's one fault (tested on the run's signed
  files: a changed byte reads HashMismatch, a file without a signature NotSigned, both refused; #122). Third run 11-20
  (44809587952, from #122's branch): all ten jobs green, four requests completed. SignPath told 11-20 that the setup
  is ready. Next: their review, then the release certificate (`SIGNPATH_CERT_THUMBPRINT` after it). The failed
  second run had turned README's Windows badge red: the four build badges now count only main's pushes
  (`event=push`), and release-check refuses a badge without it.
- 🟢 Automated tests in CI: launch, playback, QML warnings (extras/juxtopposed/ci/launch-test.ps1 and its job in
  build-windows.yml): the Windows build and the launch test passed on GitHub's runners with the 0.3.0 push (2026-10-25)
- 🔴 Intel graphics, older PCs, Windows 10 on real hardware, high-DPI multi-monitor (2026-10-24: the app drawn at
  125, 150, 175 and 200 % has the layout of 100 % on every page checked, with sharp text, and its caption buttons
  and top edge answer Windows where they are drawn; still to do: monitors of different scales, a real one above 100 %)
- 🟡 Our VLC core fixes (pipes, freezes, filters, conversion, casting) offered to VideoLAN: prepared, waiting for
  the owner (2026-10-28): 66 patches on VideoLAN's `master` (0c23b0d4b1) in `~\source\vlc-redesign-upstream\patches`,
  one fix each in VLC's commit style, applying as a series (all but four alone too) and building for win64; the
  README there lists each bug, how to reproduce it and the risk, the redesign-only and mixed commits left out, and
  the merge request steps on code.videolan.org. Nothing sent

### 8.10 Release checklist

- 🟡 Every quality gate green (§14): all but Hardware (no Intel or real Windows 10 here)
- 🟢 `CHANGELOG.md`: *Unreleased* became *0.3.0* · 2026-10-25
- 🟢 Release notes with a screenshot or GIF per highlight (13 images from the running app; the
  last changes of the changelog join them when the date is set)
- 🟢 Wiki: casting pages, new settings rows, *Design check* (docs/wiki, in the wiki's own page names; uploaded with
  the release)
- 🟢 Small updates from 0.2.4, 0.2.5 and 0.2.6 built from the release package (2026-10-25, build 203): 21.8 MB each
  (the 72 new translation files go whole), each applied to its old release and every one of the 524 files checked
  against the package; the check itself had to learn to make the new `locale\` folder
- 🟡 Every fixed issue answered with the release link (#5 and #6, 2026-10-25). Discussions were turned on
  2026-10-28 (with the Ideas category, where *Suggest an idea* now opens a new discussion). The announcement is
  posted with the next release. Also on 2026-10-28: the SignPath application was sent by the owner, and Weblate's
  Libre plan is pending approval.

Counted for the dashboard: 8.2 to 8.10, one line each, ⚪ excluded: 92 🟢, 5 🟡, 1 🔴 (98), of which 6 🟢 are
in the app ⏳. The 🟡 and 🔴 left need the upload (CI, the announcement, the replies), SignPath, or hardware not here.
Languages (§12) and the community (§13) have bars of their own.

## 9. Other platforms

Tracks with checklists; a version number comes with the first published build.

### Linux

- 🟢 **Released with 0.4.0** (2026-10-30), x86_64 and ARM64: the .deb (155 MB), .rpm (156 MB), AppImage (166 MB,
  `.zsync`), tar.xz (126 MB) and the Live TV packages, `SHA256SUMS-linux-x86_64.txt` and `-aarch64.txt`; ARM64 about
  the same sizes. Tested in containers on 7 distributions and by GitHub's x86_64 and ARM64 runners (apt next to the
  system VLC, the AppImage, the .rpm in Fedora, a clip played). Not in it: the Flatpak, an updater in the app, tests
  on real desktops by hand
- 🟢 Built and smoke-tested once before the Windows work (Docker, X11 and Wayland)
- 🟢 The current code builds in Docker (Ubuntu 24.04, Qt 6.8.3, `linux-qt68.sh`) with no warning from the
  redesign's code (2026-10-28); `linux-bundle.sh` makes a self-contained tarball, `linux-wslg.sh` runs it through WSLg
- 🟢 Every player-bar control (59) put in the bar, shown and clicked during playback, on X11 through WSLg with the
  GPU (D3D12): no QML warning; zoom list and theme of the widget dialogs fixed
- 🟡 Video on X11 needs `--gl=glx` in the Docker container through WSLg: EGL finds no DRM device there and draws
  black (upstream code; a PC with /dev/dri uses EGL)
- 🟢 Onboarding, library (a folder indexed, thumbnails), dialogs, Settings, effects, queue, fullscreen, dark/light,
  right to left and 1.5× scale shown through WSLg with no QML warning; idle CPU 0.0 %, paused 3.5 %
- 🟢 VA-API on Intel Iris Xe (Ubuntu 24.04 server, tarball): H.264, HEVC 8/10-bit, VP9 0/2 decode in hardware,
  0.3–0.7 s of CPU for 20 s of 4K instead of 5–19 s; AV1 by VA-API crashed inside FFmpeg 6.1.1 of Ubuntu (its own
  `ffmpeg -hwaccel vaapi` too): below libavcodec 61 dav1d decodes AV1 now, every AV1 file plays
- 🟢 Memory: pages and panels opened 77 times, flat (303→308 MB); switching files grew 90 MB a minute (glibc arenas
  per thread), fixed in `bin/vlc.c` (two arenas): 30 min of files, panels and pages stay near 480–510 MB
- 🟢 Wayland (headless Weston, native client, Qt's Wayland compositor for the video): play, pause, seek, quit, no
  QML warning. The video on Wayland goes through the software `wl_shm` output with Mesa (Intel, AMD) even with a
  GPU: VLC's EGL output needs `EGL_KHR_display_reference`, which Mesa 25.2 lacks (seen on WSLg with the GPU).
  `wl_shm` drew the picture from the left with no bars, the desktop showing through on the right: fixed, the
  picture is centred in a subsurface over black (Weston and WSLg, fullscreen, windowed, next file)
- 🟢 Fullscreen on headless Weston keeps the window where it was and runs off the screen; not VLC: it asks for
  the right geometry and buffer (traced), and a plain Qt 6.8 window does the same there. To see on a real desktop
- 🟢 X11 CSD (openbox): drag the title bar to move, resize from each edge and corner, double-click to maximize
  and restore (an earlier "moved instead of resized" was the test clicking a hidden helper window)
- 🟡 Xvfb (no DRI3) can't show VA-API pictures directly: copied to software (1080p 84 % CPU with llvmpipe)
- 🟢 Docker build in CI: `.github/workflows/build-linux.yml` builds on `ubuntu-24.04` (x86_64) and
  `ubuntu-24.04-arm` (aarch64), makes the bundle and the packages, then on a clean runner installs the .deb with apt
  next to the distribution's `vlc`, runs `vlc-redesign --version` and plays a clip to its end headless (dummy
  interface, video and audio), does the same with the AppImage (`--appimage-extract-and-run`) and with the .rpm in
  Fedora 44 (dnf), and removes the .deb. Runs once the branch is pushed; `linux-qt68.Dockerfile` takes Qt's ARM64
  build (`linux_gcc_arm64`) on aarch64, `linux.sh` has `DEPS_ONLY=1`
- 🟢 Packages (2026-10-28, branch `feature/linux-pkg`): `linux-packages.sh [--arch x86_64|aarch64]` makes from the
  bundle `vlc-redesign-X.Y.Z-ARCH.AppImage` (+ `.zsync`), `vlc-redesign_X.Y.Z_amd64.deb`,
  `vlc-redesign-X.Y.Z-1.x86_64.rpm`, `vlc-redesign-X.Y.Z-linux-ARCH.tar.xz` and `SHA256SUMS-linux-ARCH.txt`, with
  appimagetool 1.9.1 (type2 runtime 20251108) and nfpm 2.47.0, downloaded and checked by SHA-256. The .deb and .rpm
  put VLC in `/opt/vlc-redesign` and the command `/usr/bin/vlc-redesign`, the desktop entry, metainfo and icons as
  `org.kuchisofts.VLCRedesign`: no file of the distribution's `vlc`. Dependencies from the libraries the bundle
  takes from the system (glibc 2.38, libstdc++ of GCC 13, GL/EGL/GBM/DRM, VA-API, VDPAU, udev, systemd); the rpm
  asks for sonames and provides nothing (its bundled Qt doesn't satisfy other packages). x86_64 made and checked
  here (dpkg-deb, rpm in Fedora, the AppImage unpacked): AppImage 165 MB, .deb 155 MB, .rpm 155 MB, tarball 126 MB.
  2026-10-29 (`feature/linux-final`): Live TV is the package `vlc-redesign-livetv` (recommended, removable alone),
  ca-certificates and (rpm) hicolor-icon-theme are dependencies, libwayland comes from the system. Installed, run
  and removed in clean containers (below). 🔴 ARM64 built on GitHub (the workflow runs after the push)
- 🟢 Flatpak: `flatpak/org.kuchisofts.VLCRedesign.yml` written by the script (KDE 6.8 runtime; libebml, libmatroska,
  libdvbpsi, taglib, medialibrary of the contribs; network, Wayland/X11, PulseAudio, DRI, the video and music
  folders, `/media`, screen saver and MPRIS only). 🟢 `linux-flatpak.sh` builds the one-file bundle from the
  tarball (2026-10-29), installed and toured in a container; its plugin cache made with OSTree's file times (it
  was stale at every start). Its runtime pulls `org.freedesktop.Platform.GL.default` 24.08, now marked
  end-of-life: KDE 6.9 or later before Flathub. 🔴 Flathub
- 🟢 glibc 2.38 or later (Ubuntu 24.04, Debian 13, Fedora 39): built on Ubuntu 24.04. On Ubuntu 22.04 and Debian 12
  apt refuses the .deb (libc6 >= 2.38, libstdc++6 >= 13) and the folder and AppImage launcher says "VLC Redesign
  needs glibc 2.38 or later … This system has glibc 2.35" (checked 2026-10-29); no build on an older base planned
- 🟡 X11, Wayland; PipeWire, PulseAudio; VA-API, VDPAU; Intel, AMD, NVIDIA (done: X11 and Wayland, VA-API on Intel UHD 600 and
  Iris Xe, 2026-11-01; left: AMD, NVIDIA, VDPAU)
- 🟡 Updates: the AppImage carries `gh-releases-zsync|KuchiSofts|vlc-redesign|latest|vlc-redesign-*-ARCH.AppImage.zsync`
  (AppImageUpdate); file associations: the desktop entry has VLC's MIME types. 🟢 The in-app updater on Linux
  (2026-11-02, the AppImage: signed SHA256SUMS checked through GnuTLS, the file replaced, VLC reopened where it
  was; verify-test.c passes on Linux with the 0.5.1 signature, a changed file refused). 🔴 Casting firewall notes
- 🟢 Tested on Ubuntu, Fedora, Debian, Arch: 🟢 clean containers (2026-10-29, `linux-pkg-test.sh`): .deb on
  Ubuntu 24.04 and 26.04 and Debian 13, .rpm on Fedora 41 and 43, the AppImage on Arch, the Flatpak; install,
  libraries, UI tour on Xvfb (borders, Pluto TV, Hebrew right to left, the *· AppImage* badge), headless Weston
  13/14/15, Live TV removed alone, nothing left after removal: every check passed
  ([table](qa/0.4.0-ui-audit.md#linux-x86_64-packages-branch-featurelinux-final-2026-10-29)). Weston 14 and 15
  hung VLC at the end of every video (`wl_shm` waited for a buffer Weston keeps until the surface goes): fixed
  (`befa6802a3`). 🔴 VMs and a real PC (GPU, PipeWire, a desktop)
- 🔴 Pixel check of every frame

### macOS

Started 2026-10-28 (branch `feature/macos`); the analysis, decisions and what is left:
[`extras/juxtopposed/macos/README.md`](../extras/juxtopposed/macos/README.md). Built and launched on GitHub's Macs
(2026-10-28).

- 🟢 **Released with 0.4.0** (2026-10-30): `vlc-redesign-0.4.0-macos-arm64.dmg` and `-macos-x86_64.dmg`, signed ad
  hoc. The launch test passed on GitHub's Macs, both architectures: every binary signed, icon, 100 translations, the
  About badge, the designer's credit, Live TV loaded, headless playback to the end, the Qt interface 10 s playing a
  clip, the unified title bar, clean quit, no QML warning, no crash report. 🔴 Never run by hand on a Mac yet
- 🟢 Native build on Apple Silicon and Intel: `extras/juxtopposed/macos-build.sh` (VideoLAN's prebuilt macOS
  contribs of the newest upstream contrib commit, the official Qt 6.8.3 by aqtinstall — the contribs of macOS have
  no Qt —, `--disable-macosx --enable-qt` so the Qt interface is the only one, `VLC Redesign.app` with
  `macdeployqt`, every library found inside the bundle); two disk images, not one universal app (contribs per
  architecture; `lipo` later if wanted). The workflow `build-macos.yml` (`macos-14` arm64, `macos-15-intel`
  x86_64: GitHub retired `macos-13`) builds both on every pull request, uploads the `.dmg` and runs
  `ci/macos-smoke.sh` (the bundle's signatures, icon, translations, Live TV plugin, About badge and credits;
  headless playback, the Qt interface and its unified title bar, no crash report, no QML warning; screenshots light,
  dark and About); free on the public repository, by hand only (Apple Silicon, 40 minutes) on a private one;
  a failed job fails the run since 0.9.10
- 🟢 Bundle `org.kuchisofts.vlcredesign` (its settings, library and caches apart from VLC's), macOS 12+, upstream's
  file types imported with the rank *Alternate*, the icon from the designer's logo (`macos/AppIcon.icns`), the Live TV
  add-on (Settings turns it off: a disk image has no components), the translations, the texts and licences
- 🔴 Signed and notarized (decision 3): ad hoc until then (Gatekeeper: *Open Anyway* in Privacy & Security); the
  script already signs with the hardened runtime and notarizes when given a Developer ID
- 🟡 Menu bar (a minimal native one: About, Preferences, Quit, open, help), a unified title bar (the traffic lights
  in the redesign's top bar, `macos_titlebar.cpp`), ⌘
  hotkeys reach VLC as `Command+`, the CJK fonts of the interface language, the updater shows the release page and
  only for a release with this Mac's disk image (all in code, not run on a Mac); 🟡 0.6.4: media keys, Now Playing
  and the Dock menu (mac_integration.mm, checked by the launch test); 🔴 VideoToolbox and the video in the window
  checked on a Mac, small updates
- 🔴 Pixel check of every frame

### Windows on ARM64

- 🟢 **Fixed in 0.4.1** (released then; small updates since 0.5.0). Before:: in the 0.4.0 tests on a real ARM64 Windows runner it opened its
  window and stopped a few seconds later (a crash in the Qt interface after the media library started), and one of
  the installer's 400 binaries was not ARM64. Both to fix before a release; until then the x64 build runs on
  Windows 11 ARM64 under emulation
- 🟢 Build with VLC's ARM64 toolchain and contribs (2026-10-28, branch `feature/winarm64`):
  `win64-docker.ps1 -Arch aarch64`, llvm-mingw `vlc-debian-llvm-ucrt:20260611225331` (`winarm64.Dockerfile`) with
  the prebuilt contribs of upstream's `win64-arm-llvm` job, UCRT, `-S 0x0A000006`; volume `vlc-winarm64-build`,
  package in `~\source\vlc-redesign-build-arm64`; about 9 minutes. The redesign's code needed no change; every
  binary is ARM64 (`0xAA64`). No OpenGL plugins (none in the ARM64 contribs; Direct3D 11 draws the video)
- 🟢 Installer, zip and updates for ARM64: `make-release.ps1 -Arch aarch64` makes the files of 13.5 and
  `-winarm64-delta-from-` small updates, one `SHA256SUMS.txt` for both architectures; the `.iss` with `/DArm64`
  (`ArchitecturesAllowed=arm64`, the same AppId); the updater takes the files of its own architecture only. Not run
  on ARM64 Windows yet; the package has no plugin cache when made here (made at the first start, or by Setup for an
  install for everyone)
- 🟢 Checked statically (`ci/pe-check.py`, 2026-10-29): every binary ARM64, every import in the package or in
  Windows, Qt and its QML built in, the About badge, the Live TV add-on, the translations, the credits; the
  Windows build runs it on the ARM64 package
- 🟢 Tested on ARM64 Windows: `ci/arm64-smoke.ps1` (binaries, plugin cache, launch test) and
  `ci/arm64-install-test.ps1` (the installer installed, the smoke test on it, screenshots, uninstall) run in the
  Windows build workflow on `windows-11-arm`, public repository only: at the upload

### Android (phones, tablets, TV)

A fork of [VLC for Android](https://code.videolan.org/videolan/vlc-android) (GPL, Kotlin, libVLC) with its screens
redrawn: the desktop's Qt interface is made for a mouse and a big window. The Figma file has desktop frames only, so
phone and TV layouts need frames of their own (decision 6).

- 🟢 **Released with 0.5.0** (2026-10-31), **0.5.1** (2026-11-01) and **0.5.2** (2026-11-02): an APK on this repository's releases, signed
  with the project's key; the source is [vlc-redesign-android](https://github.com/KuchiSofts/vlc-redesign-android)
- 🟢 Built with Gradle and Android Studio's JDK on this PC; signed release (`signedRelease`, the key outside the
  repository); VideoLAN's vlc-android merged (to `b52bd1585`)
- 🟢 Package `org.kuchisofts.vlcredesign` (beside VLC), English by default, 62 languages
- 🟢 The player (the desktop's control bar, seek previews, volume, gestures, Customize Player), the design's Home,
  library, queue, playlists, settings, themes and 9 accents, the tablet layout
- 🟢 Casting with the desktop's fixes (a redesign cast sheet, states, *Try again*, *Play here*), subtitles in every
  script, Live TV, the app's own update check (0.5.1)
- 🟢 Tested: the automatic tour on phone and tablet emulators, a real phone (0.5.0 and 0.5.1 rounds:
  start-up, playback of 12 formats, 5.1 audio mixed down to stereo, About, links), TalkBack reads the switches
- 🟢 A real tablet (2026-11-02: portrait and landscape, Hebrew and English, playback,
  every switch, Customize Player by drag and drop)
- 🟢 Android TV / Google TV layout (remote control): the dark palette, Inter and the accent focus frame (0.5.2);
  every page in the design with the remote (0.5.3): the welcome, Settings, the video and music players, details,
  search, the folder and playlist pages, About. F-Droid (Google Play: not planned, decision 4)

### Samsung Smart TV (Tizen)

Samsung TVs run Tizen; VLC has no Tizen version and native apps are for Samsung partners only, so the engine can't run
on the TV. A Samsung Galaxy phone is Android (track above).

- 🟢 Casting from the PC (DLNA) works on the UE55MU8000: pause kept, as-is in MPEG-TS, converted when stopped
- 🟢 Developer mode is on on the test TV, but bound to 127.0.0.1
- 🟢 Developer mode set to the PC's address (only at the TV: Apps → 1 2 3 4 5) (decision 5)
- 🟢 Tizen Studio, a Samsung certificate tied to the TV, the app installed and debugged through its web inspector
- 🟢 **Juxto Media Player** (0.5.3, named *Redesign Player for TV* until 0.5.5): a stand-alone player inspired by VLC (not VLC), in the design, played by the TV's player (AVPlay): the
  library, the player and its panels, Live TV (M3U, Xtream Codes, the guide, catch-up, films and series), 17
  languages, right to left, the colour keys; every screen compared with its Figma frame (32 scenes, 1.16 % mean)
- 🟢 Its own name and mark (no VLC code: VideoLAN's trademark policy): the designer's pixel cat; About credits
  Juxtopposed, VideoLAN's VLC and its authors
- 🟢 Published as source with a step-by-step install guide (developer mode, a free Samsung certificate)
- 🟢 Tested on the UE55MU8000 (2017, Tizen 3.0): the whole-app round, every language, focus, right to left, every
  player button, every Settings control
- 🔴 A USB drive played on a real TV (no drive at hand)
- 🔴 The desktop finds the TV app and casts to it instead of DLNA (seek, subtitles as text, tracks)
- 🔴 Samsung store submission, if wanted (seller account and review)

### iPhone, iPad, Apple TV

- 🔴 A fork of VLC for iOS (MPL/GPL) built in CI
- 🔴 Screens in the redesign's look, reusing the Android work and the hub's tokens
- 🔴 Apple Developer account and App Store review, where the VLC name may be refused (decision 3)

## 10. Other implementations of the design

[dsojevic/juxtopposed-vlc](https://github.com/dsojevic/juxtopposed-vlc), another VLC 4 fork of the same design (one
author, since 2026-10-13), is ahead on:

| Their feature                                                       | Worth adding | Where here               |
|---------------------------------------------------------------------|--------------|--------------------------|
| Windows, macOS, Linux from one workflow, launch tests of packages   | Yes          | §9 tracks, §8.9 CI       |
| 11 languages, language change without restart                       | Yes          | §12                      |
| Real blur behind floating panels                                    | Yes, carefully | §8.8                   |
| Classic dialogs restyled with one Qt style hook                     | Yes          | §8.6 (done)              |
| Redesigned Go to time, statistics, folder info, plugins list        | Yes          | §8.6 (idea)              |
| Geometry, overlay, advanced video filters in the panel              | Yes          | §8.8                     |
| Subtitle cues on the seek bar                                       | Nice to have | §8.8 (built)             |
| About 85 automated QML and C++ tests                                | Yes          | §8.9                     |

We are ahead on: the installer, delta updates with rollback, casting (a real TV), Windows integration, surround
sound, subtitle providers, weekly upstream merges.

## 11. Pixel-exact process

1. **Reference:** each frame exported 1:1 from Figma at 100 % and 200 % (prototype view:
   `scaling=min-zoom&hide-ui=1&show-proto-sidebar=0`); the frames and their texts are in `inventory.json`.
2. **Capture:** the app in the same state (window size, media, theme, accent), at the same scale, from a fixed demo
   folder.
3. **Compare:** the largest channel difference per pixel (grey levels hide colour fringes). A frame passes when no
   pixel differs beyond a small tolerance, except listed anti-aliased edges.
4. **Record:** result, both captures and the difference image go to the wiki's *Design check* page and to the *Pixel*
   column of section 5; failures become *Design mismatch* issues.
5. **Keep it:** the comparison runs in CI on every pull request.

Text matching needs Inter with the same metrics (distance-field text, no hinting, Figma's line box: section 6).

- 🟢 References and captures of 187:328 (player) and 970:2703 (library shell), compared
- 🟢 Text positions and sizes measured in many other frames (cited in the code)
- 🟢 Captured at 1:1 and compared (tiles of 32 px, best shift of up to 4 px, a pixel differs above 24 levels), 2026-10-23:
  the 18 Settings frames, the onboarding (7 frames), Keyboard Shortcuts, Open network stream and New playlist;
  from the demo library (`<the QA folder>\media\figma`: the media, covers, lengths and playback states of the frames), Home,
  the S01 folder (grid, list, with the mini player), the player (alone, with the library next to it, light, without
  its bars) and the music player (alone, with its folder); Add Subtitles (to a folder, to a file), Customize
  Player, and the file, folder and playlist context menus; 26 components (menus, sort and view options, settings
  controls, the bar's controls, rows, the right-click menu). Fixed from them: the settings dropdown's list (the
  check of the design, 44 px rows, 20 px under the field), the File name matching labels, the submenus 11 px clear
  of their menu, the queue's count, the current time that is typed (1904:7238 state 3). In progress: the effects
  panels, the library panel beside the video (Home rows, Videos and Music levels), the mini player's queue. What is left differs
  by value only (the switches and choices of the test profile), by anti-aliasing, or on purpose:
  - Settings - performance: *Process priority* is a dropdown (Normal, High...), not the number field of the design.
  - Settings - privacy: the design's second "Last.fm username" row is the password (its typo); Settings - recording:
    "include subtitles" reads "Include subtitles".
  - Onboarding, the accent states (1902:4020 to 1902:4940): *Back* stays, as in 1902:3670.
  - Keyboard Shortcuts: an action with several keys shows each (Next track: N, Shift+>, >; the defaults of VLC).
  - Not in the design, after its sections: Subtitles, *Second Language & Online Subtitles*; Interface, *Player Bar*.
  - The fullscreen button is in the control bar, not the title bar (issue #1): the right group of the bar is one
    button further left.
  - The design's mock data: Figma's seek handles are not where their times are (2:10 drawn at 1:57), the title bar
    reads "VLC Media Player" over a playing film, a title has a typo ("The Wand_S01E04").
  - The mini player is where it was put (it is dragged): the design draws it at the left (970:3792) and at the
    right (970:2703, 970:3308); it starts at the left.
  - Player - Light (2425:13624) draws the video to the right edge of the window; its dark frames (187:328, 247:445)
    and the app keep the 10 px frame there.
  - Add Subtitles from OpenSubtitles (1919:9278): its controls row is identical (0 tiles); the answers of the service
    are listed in the rows of 1919:8707 (FileRow). Before the first search VLC asks for the account the service
    requires (API key, username, password), a row the design does not draw.
  - Customize Player: the other eight frames are steps of a drag in the editor (the bars as the user moves items).
- 🟢 Figma references exported: all 103 frames at 1:1 (`<the QA folder>\qa\figma`; the oversized component sheets in tiles
  joined pixel for pixel)
- 🟢 Capture scripts that drive the app into each frame's state: settings, dialogs, onboarding, library and player
  (from the demo library and its playback states), the components, and the hover states in Windows Sandbox
- 🔴 The CI job `pixel-check.yml`: captures, comparison, artifacts, a pull request comment, the wiki page
- 🟢 All 103 frames compared and recorded (2026-10-24, build 175: the last two, hover states, in Windows Sandbox
  with real mouse input inside it, scratchpad hoverrun.py; the preview's time differs in 2 tiles of anti-aliasing
  of the software renderer there, same size, place and colour)

## 12. Languages

- 🟢 English by default in the portable zip and the app, whatever the system language; *Reset all* returns to English
- 🟢 Installer in English and 27 languages (Arabic and Hebrew right to left), each with its license notice
- 🟢 The installer offers the language of Windows (only for a language with a full translation), the app starts in
  it; updates keep it, silent installs never ask (2026-10-24, tested in Windows Sandbox)
- 🟢 *Settings → Global → Appearance → Interface language*, and *Layout direction*: the direction of the language
  chosen (its catalog says it: "layout direction"), changed under it if wanted (2026-10-25, checked on build 196)
- 🟢 The language and the direction change at once, without a restart, everywhere (the welcome and the classic settings
  too; classic dialogs when they open next)
- 🟢 Every string listed for translation: vlc.pot made again from the tree (7,821), the missing files and `tr()` added;
  a word with two meanings has a context (key names, the tracks of Settings), counts are plural entries
- 🟢 Translations compiled into the release build (98 languages, catalogs made again at each build)
- 🔴 Translators' platform (Weblate or Transifex, an account of the project: the owner's step); English and Hebrew first,
  then VLC's languages (decision 7). Until then [TRANSLATING.md](TRANSLATING.md) explains how to translate, try and send
  a language, and a catalog put in `locale\` is listed by itself
- 🟢 72 languages and British spelling complete (2026-10-25), every language of the list, with over 700 corrections of
  the old catalogs. The other catalogs of VLC (Asturian, Kabyle,
  Uzbek...) are listed too, as partial, except those with next to nothing translated (Tagalog, Tetum, Azerbaijani)
- 🟢 Right to left checked page by page (Hebrew, Arabic, and a test language 40 % longer, both directions: no cut, no
  overlap), the playback bar kept left to right as on YouTube
- 🟢 Every complete language captured page by page and reviewed (2026-10-24, builds 191 and 193): the core texts the
  interface shows (settings help and choices, shortcut names, messages on the video, dialogs) translated too, Chinese,
  Japanese and Korean in the fonts of their language, long translations widen or shrink instead of being cut

Android and the TV receiver follow the same rules.

## 13. GitHub: one project, many repositories

The status of every item of this section is in its setup checklist (13.16).

### 13.1 One project or separate repositories?

The desktop program is a fork of `videolan/vlc` (about 113,000 commits). Android would fork `videolan/vlc-android`
(Kotlin, Gradle), iPhone/iPad `videolan/vlc-ios` (Swift, Objective-C), and the TV receiver is a small Tizen web app
of our own.

| Criterion          | One repository, folders                        | Separate repositories                    | Hub and spokes                              |
|--------------------|------------------------------------------------|------------------------------------------|---------------------------------------------|
| Upstream sync      | One upstream only; the others as subtrees: slow, error-prone merges | Each repository merges its own upstream | Same as separate                    |
| Clone size         | Everyone downloads every platform              | Only the platform you work on            | Same as separate                            |
| CI cost and speed  | Path filters; a change can trigger every build | Each builds its own platform             | Same, with shared workflows from the hub    |
| Releases, GPL source | Prefixed tags; one source archive for all    | Each source archive matches its binaries | Same as separate                            |
| Issues, Discussions | One place                                     | Scattered; duplicates                    | One place, in the hub, with platform labels |
| Discoverability    | One page                                       | Several pages to find                    | One entry point: hub README and website     |
| Stars              | One count                                      | Split                                    | Collected on the hub                        |
| Permissions        | Coarse                                         | Per repository                           | Per repository                              |
| Licensing          | GPL, GPL and MPL/GPL mixed in one tree         | Each keeps its upstream's license        | Same as separate                            |
| Verdict            | 🔴                                             | 🟡                                       | 🟢                                          |

**Decision: hub and spokes.**

- **Code** in one repository per upstream fork or platform family: desktop (Windows, Linux and macOS from one code
  base), Android, iOS, TV.
- **One public face**, the hub: either the existing `KuchiSofts/vlc-redesign`, which keeps its stars, or a GitHub
  organization (decision 1). A transfer or a rename keeps stars, issues and redirects old links.
- The hub holds the only Discussions, the only issue tracker for every platform (platform labels; the other
  repositories' `config.yml` has blank issues off and contact links pointing to the hub), the only public roadmap
  (one Projects board across all repositories), the website (GitHub Pages: detects the visitor's OS and offers the
  right download, lists every platform) and the shared design assets (exported once, used by every platform).
- Pull requests stay in the code repositories; an issue that belongs to one moves there with GitHub's transfer.
- The repositories stay plain repositories, not GitHub forks: GitHub search leaves forks out by default. (The hub
  already is one.)
- **Naming and trademark:** an organization name without "VLC" (for example the publisher's) avoids looking
  official; repository names keep `vlc-redesign` and every description says *unofficial*. A request from VideoLAN
  would be met with a rename, and GitHub redirects renamed repositories.

### 13.2 Repositories and their layout

| Repository                        | Content                                                                 |
|-----------------------------------|-------------------------------------------------------------------------|
| `KuchiSofts/vlc-redesign`         | Desktop (Windows, Linux, macOS), and the hub: issues, Discussions, board, website, design assets, wiki |
| `KuchiSofts/vlc-redesign-android` | Android phones, tablets, TV (fork of `videolan/vlc-android`)             |
| `KuchiSofts/vlc-redesign-ios`     | iPhone, iPad, Apple TV (fork of `videolan/vlc-ios`)                      |
| `KuchiSofts/vlc-redesign-tv`      | Samsung TV receiver (Tizen web app)                                     |

```
vlc-redesign/                  desktop code + hub (or the hub alone, in an organization)
├─ modules/gui/qt/             the redesigned interface (QML, C++)
├─ extras/juxtopposed/         build scripts, installer, updater, release scripts
├─ design/                     tokens.json, icons (SVG), fonts: the shared design assets
├─ site/                       the website (GitHub Pages)
├─ platforms.yml               every platform: status, latest version, download link
├─ docs/
│  ├─ MASTER-PLAN.md           this plan
│  ├─ wiki/                    wiki source, synced to the GitHub wiki
│  └─ media/                   screenshots and GIFs
└─ .github/                    issue and discussion forms, labels.yml, workflows

vlc-redesign-android/          fork of videolan/vlc-android
├─ (upstream folders)          kept as they are, merged weekly
├─ redesign/                   our theme and screens, apart from upstream code
├─ design/                     synced from the hub
└─ .github/                    CI, releases, config.yml → hub issues

vlc-redesign-ios/              fork of videolan/vlc-ios
├─ (upstream folders)
├─ Redesign/                   our theme and screens
├─ design/                     synced from the hub
└─ .github/

vlc-redesign-tv/               Tizen web app, our own code
├─ src/                        receiver screens, AVPlay player, remote keys
├─ design/                     tokens as CSS variables, from the hub
├─ config.xml                  Tizen manifest
└─ .github/
```

**Shared design assets** (`design/` in the hub): `tokens.json` (the values of section 6: colours dark and light,
accents, fonts, sizes, radii), icons as SVG, the fonts (OFL). Exported once and checked by the pixel check; desktop CI
compares `VLCStyle.qml` with them; Android, iOS and the TV generate their own files from them; a workflow opens a pull
request in each repository when they change. They have their own version (`design-1.0`), named in every release.
🟡 In place since 2026-10-28 ([`design/README.md`](../design/README.md)): `tokens.json` (203 tokens, 138 of them
checked against 205 places in the code by `design/tools/check_qml.py`, the *Design tokens* job of
`build-windows.yml`), `icons/` (677 files: the 116 glyphs of the Icon set as PNG per state with `@2x` and their
SVG sources, the other raster pieces and their SVGs, the SVG icons, the two-tone menu icons, `index.json` and a
preview), `fonts/` (Inter modified, DM Mono, licenses), `build/` (`tokens.css`, `colors.xml`, `Tokens.swift` from
`design/tools/export.py`). 🟢 Every raster has its SVG from Figma (2026-10-29): the 224 glyph states, cut from
Figma's SVG export of the Icon set by `design/tools/icon_svgs.py` and compared with their PNG in
[`design/tools/icon_svgs_report.md`](../design/tools/icon_svgs_report.md) (51 exact, 131 the same drawing, 42
close), and the 41 other pieces (`design/tools/raster_svgs.json`). The app draws the SVGs at the size shown times the
scale and the zoom (QML, menus, window buttons, message boxes; checked at 100/150/200 % and zoom 3), the PNGs stay
as a fallback; the app icon is a 10-size `.ico` from the vector. The sync workflow comes with the first sister
repository.

### 13.3 Every repository shows every version

- `platforms.yml` in the hub is the single source: name, status, latest version, date, download link, page.
- `extras/juxtopposed/platforms/render.py` (Python, standard library) renders it: the block between
  `<!-- platforms:start -->` and `<!-- platforms:end -->` at the top of the README (the bar, and the table in a
  *details*), `site/platforms.json` and the platform list and download box of `site/index.html` (so the page works
  without JavaScript), `--also-on <id>` for the release notes, `--check` for pull requests, `--build DIR` for Pages.
- The workflow `.github/workflows/platforms.yml` does it on `main` (commits the rendered files back when they
  changed), checks pull requests, and deploys `site/` to GitHub Pages; a pull request in each sister repository
  that replaces the same block comes when the first one exists.
- 🟢 Built 2026-10-28 (Windows 0.3.1 released, 0.4.0 next; Linux in progress; macOS and Windows ARM64 planned;
  Android and Samsung TV research; iPhone/iPad later). After each release: set `version`, `date` and `next` of
  Windows and run the renderer (`release-notes.py` reminds it).
- The platform bar at the top of every README:

```
Windows 0.2.6 · Linux soon · macOS soon · Android soon · Samsung TV soon · iPhone/iPad later
```

| Platform     | Status        | Latest | Get it                 |
|--------------|---------------|--------|------------------------|
| Windows      | 🟢 released   | 0.2.6  | installer · portable   |
| Linux        | 🔴 planned    | —      | coming soon            |
| macOS        | 🔴 planned    | —      | coming soon            |
| Android      | ⚪ research   | —      | coming soon            |
| Samsung TV   | ⚪ research   | —      | coming soon            |
| iPhone/iPad  | ⚪ later      | —      | coming soon            |

- Release notes end with *Also on: …* from the same file (🟢 `release-notes.py` imports the renderer).
- In the app, About and the update card show *Also on: …* from a copy of `platforms.yml` built into each release:
  nothing is fetched for it. 🟡 About: one muted line under *Built on VLC media player by…*
  (`RedesignUpdater.alsoOn`, from `site/platforms.json` in `assets.qrc` as `:/redesign/platforms.json`; About is
  outside the Figma file, §5.15). The update card keeps its three lines for now.

### 13.4 Versions

- Each program has its own SemVer (`MAJOR.MINOR.PATCH`) and tags `vX.Y.Z` in its repository.
- Why not one shared number: programs ship on different days (store reviews, upstream releases); one number would
  force empty releases or hold fixes back, and a number per program tells its users exactly what changed for them.
- The hub shows the matrix: program, latest version, date, upstream base (VLC 4.0-dev commit, VLC for Android
  version…), design assets version.

### 13.5 Releases

| Platform      | Files                                                                                         |
|---------------|-----------------------------------------------------------------------------------------------|
| Windows       | `vlc-redesign-X.Y.Z-win64-setup.exe`, `vlc-redesign-X.Y.Z-win64.zip`, `.vrdelta` small updates, `vlc-redesign-X.Y.Z-files.txt`, `SHA256SUMS.txt`, `SHA256SUMS.txt.sig` |
| Windows ARM64 | `vlc-redesign-X.Y.Z-winarm64-setup.exe`, `vlc-redesign-X.Y.Z-winarm64.zip`, `vlc-redesign-X.Y.Z-winarm64-files.txt` |
| Linux         | `vlc-redesign-X.Y.Z-x86_64.AppImage` (+ `.zsync`), `vlc-redesign_X.Y.Z_amd64.deb`, `vlc-redesign-X.Y.Z-1.x86_64.rpm`, `vlc-redesign-X.Y.Z-linux-x86_64.tar.xz`, `SHA256SUMS-linux-x86_64.txt`; the same for `aarch64` (`arm64` .deb); Flathub |
| macOS         | `vlc-redesign-X.Y.Z-macos-arm64.dmg`, `vlc-redesign-X.Y.Z-macos-x86_64.dmg`                   |
| Android       | `vlc-redesign-X.Y.Z-android-arm64.apk` (and armv7, x86_64), `.aab`                            |
| Samsung TV    | `vlc-redesign-tv-X.Y.Z.wgt`                                                                   |

- Every release: checksums, signed binaries where possible, the source archive (GPL) and exact commit, licenses.
- **Updates inside the app, 0.9.20 (2026-12-25).** 🟢 A small update the daily check finds downloads by itself
  (the card shows its progress, then *Restart now*); the check runs again hourly while VLC stays open. 🟢 A copy in
  Program Files takes small updates: staged in the user's folder with the signed `SHA256SUMS.txt` and the
  release's `-files.txt`; *Restart now* starts the installed helper with `runas` (`--from`), which takes in only
  what the list names, and an unelevated run (`--wait`) opens VLC again. Nothing at a plain quit. The rules of
  both sides are one header (`redesign_update_rights.h`): with rights that were asked for the helper takes in
  only that update, for a copy under Program Files, from a folder of this PC whose names it opens one at a time
  (never through a link), and never opens VLC (a run does one job: `--from`, `--wait` and `--cache` are not taken
  together); the stage is in Local AppData; *Skip* on the ready card drops it; one that waited a week is held back
  at the start until the releases answer, and goes only when the releases name another version; an account that needs an
  administrator's password is offered the update before anything is downloaded; VLC run as administrator, and a
  copy for everyone outside Program Files that the account can't write, take the installer. 🟢 VLC opens
  again on the page, queue, place and state it was closed in. 🟢 An update through Setup shows no wizard.
  Run on the hidden desktop with a test build (a test key, a local release server), 2026-12-26: the automatic
  download with its progress, both kinds of copy through *Restart now* (the paused video comes back at its
  second), a failed download, a plain quit and the next start, a staged file changed after it was prepared
  (refused, VLC opens again), *Skip* (no download when the releases are asked again), a stage a week old (still
  the newest, another version out, the check switched off, asked today already, the server down, About opened
  before the check). Seen on the same builds: the screens that the merge of VideoLAN's master touched (empty
  pages in windows down to 320×360, a search with no result, the tracks menu of the player, the mini player
  at 100 % and 150 %), About's version line, and the Tab order of an empty page (search, **Browse**, sidebar).
  The installer script compiles with the built package, and the release's list tool takes its 770 files.
  Run in Windows Sandbox, 2026-12-26, with the test build's Setup installed for everyone in Program Files and a
  real mouse: the plain update and the taken-in one (*Update now*, the progress, *Restart now*), each with no
  Setup window and no other window, the changed, added and removed files right, the registry's version updated
  and VLC open again on the paused video 2 to 4 seconds later. The same three ways (plain, taken in, the whole
  package) passed on a copy whose folder name has a space and Hebrew letters.
  NOT run: Windows' consent question itself and its No (the Sandbox elevates without asking), VLC started as
  administrator, another account's rights, Windows on ARM64, the taken-in update of a build signed by SignPath.
  🟡 A portable copy with no way of small updates (more than fourteen releases behind, or a changed file) takes
  the release's zip apart in the app (`wholePackage`, `stagePackage`): the signed `-files.txt` says what to stage,
  the list of the version in place says what to remove, the helper is unchanged. Measured on the released zips
  (0.9.19 against nine older versions): 497 of 769 files differ at every release, about 126 of 128.5 MB packed,
  since each binary carries the version; so the whole zip is downloaded (never by itself), and an installed copy
  keeps Setup (71.6 MB). Both lists are read whole before any file of the update is written (a line with a
  control character or a backslash stops the update), a stage that failed is removed at once, and a version in
  place whose list is missing, unsigned or not the signed one sends the session to the release page (no answer,
  a busy server: Retry offers the package again). Run 2026-12-26 with a package written by the release
  script's own calls: 2 files staged and 1 removed out of 770, every file of the copy equal to the release after
  the restart; the checksums of the version in place missing (the release page after Retry) and the server busy
  at that request (the package again after Retry).
  Left: an installed copy more than fourteen releases behind still takes the installer (its small window); no
  service that would update without the one question (a standing administrator part is the owner's decision).
- Channels: GitHub first; then winget, Flathub, F-Droid.
- **Release notes come from the changelog**, built by the release script: a one-line summary and a hero image;
  up to five highlights, each with a screenshot or GIF (MP4 beside it); *Fixed / Changed / Added* with linked issues
  and reporters thanked; the download table with sizes; checksums and source; credits (design, contributors,
  translators, testers); *Also on*; a link to the release's Announcements post.

### 13.6 README (every repository)

1. Platform bar (13.3), title, one-line description, download buttons, demo GIF.
2. Design credit (Juxtopposed, CC BY 4.0) with the video; unofficial notice.
3. Features with screenshots; download and install; updates.
4. *Suggest an idea · Report a problem · Roadmap · Discussions* (all in the hub).
5. Known limitations, build from source, contributing, credits, license.

### 13.7 Discussions (hub)

| Category          | Format                  | For                                              | How it is used                                         |
|-------------------|-------------------------|--------------------------------------------------|--------------------------------------------------------|
| 📣 Announcements  | maintainers post        | Releases, plans, calls for testing               | One post per release; a monthly roadmap summary        |
| 💡 Ideas          | open, with votes        | Suggestions and requests                         | Form: problem, idea, frame; accepted → issue on the board |
| 🙋 Q&A            | question / answer       | How do I…, a file, a TV, a setting               | Answers marked; asked twice → a wiki page              |
| 🖼️ Show and tell  | open                    | Setups, profiles, accent and layout combinations | The best go to the README and notes (with permission)  |
| 🎨 Design         | open                    | Frame talk, phone and TV layouts, mismatches     | Each thread names its node id; Juxtopposed invited     |

Category forms: `.github/DISCUSSION_TEMPLATE/ideas.yml`, `design.yml`, `q-a.yml`.

### 13.8 Issue forms (hub)

Blank issues off; each form asks to search first and sets its labels. *Prefilled* fields come from the app's
*Report a problem* link (13.12).

| Form                    | Status | Fields                                                                                  | Labels                      |
|-------------------------|--------|-----------------------------------------------------------------------------------------|-----------------------------|
| Bug report              | 🟢     | version, install type, Windows (today); to add, prefilled: GPU and driver, screens, video output; steps, media, log, screenshots | `bug`         |
| Feature request         | 🟢     | area, what you can't do, the idea, in the design or new; to add: alternatives            | `suggestion`                |
| Design mismatch         | 🔴     | frame (node id, link), theme, accent, scale, app and Figma screenshots, what differs     | `design`                    |
| TV / device report      | 🔴     | brand, model, year, firmware, DLNA or Chromecast, file; works: start, pause 1/5 min, seek, next, subtitles, as-is, end | `device report` |
| Translation             | 🔴     | language, kind (wrong, missing, new language, join), screen, current and suggested text  | `translation`               |

`config.yml` (🟢 today: official VLC, design video; to add: Q&A, Ideas, security policy). A pull request template asks
for what and why, before/after screenshots, the node id, the tests run, and whether code outside `modules/gui/qt`
changed (then *Differences from upstream VLC* is updated).

### 13.9 Labels

Kept in `.github/labels.yml`, synced to every repository by a workflow.

| Group     | Labels                                                                                              |
|-----------|-----------------------------------------------------------------------------------------------------|
| Type      | `bug`, `suggestion`, `design`, `device report`, `translation`, `docs`, `question`                    |
| Platform  | `platform: windows`, `windows-arm64`, `linux`, `macos`, `android`, `samsung-tv`, `apple`             |
| Area      | `area: player`, `library`, `customize`, `settings`, `subtitles`, `casting`, `audio`, `video`, `installer-updates`, `design`, `translations`, `engine` |
| Priority  | `priority: P0` (crash, data loss, security), `P1` (main feature broken), `P2`, `P3`                  |
| Status    | `status: needs triage`, `needs info`, `accepted`, `in progress`, `in next release`, `upstream`, `duplicate`, `won't do` |
| Community | `good first issue`, `help wanted`                                                                   |

### 13.10 Public roadmap

One public GitHub Projects board, **VLC Redesign roadmap**, across all repositories:

- Fields: Status (⚪ Ideas · 🔴 Planned · 🟡 In progress · 🟢 In the next release · 🚀 Released), Platform, Area,
  Priority, Votes, Release.
- Fed by labels: a workflow adds issues labelled `suggestion`, `design` or `status: accepted`; the board's rules move
  merged fixes to *In the next release* and shipped ones to *Released*.
- Votes: a daily workflow copies each issue's 👍 (and its *Ideas* thread's) into *Votes*, since a board can't sort by
  reactions.
- Views: *Board* (by status), *Most wanted* (by votes), *Next release*, one per platform.
- `ROADMAP.md` stays a short summary linking to the board and to this plan.

### 13.11 Triage and answers

| What                                   | Goal                                                                  |
|----------------------------------------|-----------------------------------------------------------------------|
| First answer to a bug                  | 2 days; crash, data loss or security: 1 day                           |
| First answer to an idea or mismatch    | 7 days                                                                |
| Triage                                 | Every Monday after the upstream sync: type, platform, area, priority  |
| Ideas with 10 👍 or more               | Decided within 14 days: accepted, needs design, later, won't do (with reasons) |
| *Needs info* without reply             | Reminder after 7 days, closed kindly after 14 (reopened on reply)     |
| Fixed                                  | Answered with the release that has the fix; closed when it ships      |

Saved replies keep answers consistent; duplicates are linked to the first report, whose votes grow.

### 13.12 In-app *Suggest an idea* / *Report a problem*

- Two entries at the end of the ⋯ menu (`MainMenu.qml`), and in About.
- *Suggest an idea* opens a new *Ideas* discussion in the hub (`discussions/new?category=ideas`), with the version.
- *Report a problem* opens the bug form (`issues/new?template=bug_report.yml`) prefilled through the link: version
  and commit, install type, Windows edition and build, CPU architecture, GPU and driver, video output and decoding,
  screens (resolution, scale, refresh rate, HDR, count), theme, accent, interface language.
- No personal data: no file names or paths, no user or computer name, no address, no library, no logs (a log is
  attached by the user, from *Settings → Global → Diagnostics → Save a log*).
- A card shows exactly what goes into the link, with *Copy* and *Open GitHub*; the user submits on GitHub; the app
  sends nothing itself. The link stays under 8,000 characters.
- 🟡 Done 2026-10-28 (branch `feature/feedback`, not built yet): `util/redesign_feedback.cpp` (singleton
  `RedesignFeedback`), the card `RedesignReportDialog.qml` (opened from `SetupDialogs.qml`), the two links in About.
  Until Discussions are on, *Suggest an idea* opens `issues/new?template=feature_request.yml` (one constant,
  `ideaForm`); the form got an optional `version` field and the bug form an `environment` field (System
  information) that carries the whole text. The log is under *Settings → General → Diagnostics* (the sidebar has
  no *Global*).

### 13.13 Wiki

- Source in `docs/wiki/` (one Markdown file per page, `_Sidebar.md`, `_Footer.md`), reviewed in pull requests;
  `wiki-sync.yml` pushes it to the GitHub wiki on every merge to `main`; the wiki is read-only for the public; a link
  check runs on pull requests touching `docs/`.
- Pages: Home · Download and install · First run · Player · Music · Library and playlists · Queue · Subtitles ·
  Casting (DLNA, Chromecast, Samsung, TV compatibility) · Customize · Themes and accents · Settings (one page per
  section) · Shortcuts · Languages · Updates · Suggestions and reports · Troubleshooting · Building from source ·
  Design check · Differences from VLC · Release process · Credits.
- **Design check** is generated from the frame tables of section 5 (node id as key): size, status, differences,
  latest capture, Figma reference, difference image, build checked.

### 13.14 Screenshots and GIFs

- The pixel-check job runs the packaged app with the demo media at fixed sizes and states: each pull request gets
  fresh captures as artifacts and a comment listing the frames that changed, with difference thumbnails.
- On `main` the captures refresh `docs/media/` (README screenshots, 9 accents in both themes) through a pull request.
- GIFs with an MP4 each (player, previews, customize, casting, installer, update card), recorded from the real
  program with free demo media at one window size; never personal files. The same set for Android and the TV.

### 13.15 Community files and credits

| File                               | Content                                                                         |
|------------------------------------|---------------------------------------------------------------------------------|
| `CONTRIBUTING.md`                  | Build, where code lives, style and `qmllint`, commits (`area: change`), picking an issue, the design rule (cite the node id), the upstream rule |
| `CODE_OF_CONDUCT.md`               | Contributor Covenant 2.1, with a contact (decision 8)                           |
| `SECURITY.md`                      | Latest release supported; private reports through security advisories; answer in 3 days; scope: updater, installer, casting server, subtitle downloads |
| `.github/pull_request_template.md` | See 13.8                                                                        |
| `CREDITS.md`                       | Design, first implementation (MrDouglax), VideoLAN, fonts; to add: contributors, translators, testers with their TV models |

In an organization, a `.github` repository gives every repository these files by default.

### 13.16 Setup checklist

- 🟢 Issue forms: bug report and feature request; blank issues off; contact links
- 🟢 Windows build of every pull request and of `main`
- 🟢 Weekly upstream sync (pull request, or an issue listing conflicts)
- 🟢 Wiki with every screen and option
- 🟢 `CREDITS.md`
- 🟢 `ROADMAP.md` with 👍 voting
- 🔴 Hub: the existing repository or an organization (decision 1)
- 🟢 `platforms.yml` and the platform bar in the README (2026-10-25; the sister repositories read the same file)
- 🟡 Website on GitHub Pages with OS detection (`site/`, 2026-10-28; the owner enables Pages: Settings → Pages →
  Source: GitHub Actions)
- 🟡 Shared design assets in `design/` (2026-10-28: tokens, icons and their SVG sources, fonts, generated
  CSS/Android/Swift, CI check; left: the sync workflow to the sister repositories)
- 🔴 Discussions on, five categories and their forms
- 🟢 Issue forms: design mismatch, TV report, translation (2026-10-25)
- 🟢 `labels.yml` and its sync workflow (ran on the 0.3.0 push)
- 🔴 Roadmap board across repositories, with the votes workflow
- 🟢 `CONTRIBUTING.md`, `CODE_OF_CONDUCT.md`, `SECURITY.md`, pull request template (2026-10-25; saved replies are a
  GitHub setting of the owner's account)
- 🟡 In-app *Suggest an idea* / *Report a problem* (2026-10-28, branch `feature/feedback`, to build and test)
- 🟢 `docs/wiki/` with its *Design check* and *TV compatibility* pages, and `wiki-sync.yml` (ran on the 0.3.0 push)
- 🟡 Release notes script (`extras/juxtopposed/release/release-notes.py`, 2026-10-25); the pixel-check job with
  automatic screenshots needs a Windows runner with a display: later

## 14. Quality gates for every release

| Gate         | What                                                                              | Status |
|--------------|-----------------------------------------------------------------------------------|--------|
| Build        | Every platform builds in CI; the packaged app starts and plays                    | 🟢 Windows: build and launch test green on GitHub (2026-10-25) |
| Regression   | Playback, pause/seek, traces, Chromecast and DLNA test devices; again 2026-10-24 (builds 164, 170, 174, 179 and 181): clean quits, no dropped picture (one to four shown a few ms late at a start or a seek, as in every build), both casts | 🟢     |
| Real devices | Samsung TV: start, pause 1 and 5 min, seek, next file, subtitles, as-is, end; Chromecast Ultra 2026-10-25 | 🟢     |
| Formats      | Every test file and container; 148 damaged files without crash or hang            | 🟢     |
| Effects      | 40 video effects alone and in chains                                              | 🟢     |
| Conversion   | Every muxer, audio + video, to the last picture                                   | 🟢     |
| Memory       | 25-minute media-change soak and cast soak: flat after warm-up; 2026-10-24 (build 163) the same soak against the 23 October build: +0.27 against +0.34 MB/min at 100 changes a minute (driver), handles, GDI and threads flat; the library panel opened and browsed 60 times: flat | 🟢     |
| Hardware     | NVIDIA, AMD, Intel; no GPU; weak CPU; Windows 10 and 11; high DPI; 2026-10-24 (build 164) the nine graphics setups (D3D11, WARP, OpenGL, Qt software, no hardware decoding, GL and D3D9 outputs, the win7 and dummy compositors) play and quit cleanly; no import newer than Windows 10 1809, AVX only in CPU-dispatched code | 🟡 no Intel, no real Windows 10 |
| Clean PC     | Install and first start on a clean Windows (Sandbox); again 2026-10-24 (build 163): window in 1.24 s, 1080p without a GPU 75 % of one core, quit 0.5 s | 🟢     |
| Updates      | Small updates from the three previous releases, checked file by file; 2026-10-25 from the 0.3.0 package | 🟢     |
| Design       | Pixel check of the frames the release touches; frame table updated                | 🟢 all 103, the 2 hover frames in Windows Sandbox (§8.8) |
| Languages    | English by default; installer offers Windows' language; switch at once, right to left | 🟢 |

## 14b. Rust, for the readers of other people's bytes

Asked by the owner on 2026-12-20: check everything that could and should move to Rust, and start. Qt and QML stay
the interface, C++ the layer that joins things, VLC and FFmpeg the media engine. Nothing is rewritten for its own
sake.

**What the inventory found (2026-12-20, our own files only, read at `506ff49d5b2`).** Most of our code is Qt glue
or hands its bytes to a library (JSON and XML to Qt, inflate to zlib). The code that walks bytes by hand, on data
from other people, is small. The gain there is memory safety by construction; no speed gain was measured or is
claimed (the one number we have: 216 MB of XMLTV read in 3.6 s, bound by the XML library).

| Order | Reader | Where it is today | Input | Why |
|---|---|---|---|---|
| 1 | Zip directory and CRC-32 of subtitle archives | `modules/gui/qt/player/subtitle_services.cpp` | Archives from subtitle sites | Offsets walked by hand; unit and fuzz tests exist to compare with |
| 2 | The update delta decoder (`bspatch`) | `modules/gui/qt/util/redesign_delta.cpp` | Our own signed deltas (Windows) | The one write past the end found so far (`9aad12ac940`) was here |
| 3 | mDNS and HDHomeRun packets, the gzip header of a guide | `modules/misc/iptv/servers.cpp`, `guide.cpp` | The local network, guide servers | Packets walked by hand |
| 4 | Subtitle cue times | `modules/gui/qt/player/subtitle_cues_parser.cpp` | Subtitle files | Plain C++, no Qt; a twin exists in the Android app |
| 5 | Subtitle encoding detection | `modules/codec/subs_charset.c` | Subtitle files | 1,100 lines of C over raw bytes; built into three of VideoLAN's plugins, so it comes last |

**Stays in C++:** the subtitle services and search, the theme parser, the HTTP layer, the signature check (the
system's crypto), the rest of the updater, the Live TV service and its Qt structs, the settings and shortcut
models, thumbnails, the DLNA output. They are Qt objects or library calls; a port would add a boundary and
remove no risk.

**How it is built.** One crate, `extras/juxtopposed/rust/redesign-bytes`: no dependency (nothing to download or
to review from outside), no standard library (no threads, no thread-local data, no unwinding: nothing of the
MinGW thread-exit trouble of 12-13), a C interface (`redesign_bytes.h`), every read checked. A panic aborts.
`--enable-redesign-bytes` links it into the Qt plugin; without it the C++ reader is used, and it stays in the
tree as the reference the tests compare with. VideoLAN's own `--enable-rust` is not used: one of its modules
downloads a crate.

**Steps.** Each one is its own pull request, the C++ kept beside it.
1. ✅ (local, 12-20) The crate with the zip directory and CRC-32: 10 tests (`cargo test`), builds for Linux and
   for `x86_64-pc-windows-gnu` in the Windows image, run from inside the tree as the CI runs it. `unzip()` uses
   it behind the option; the subtitle test passes with it (542 checks) and without it under ASan and UBSan,
   comparing the two readers on every cut of an archive and on 3,000 changed ones, and the fuzz test passes
   with it (269,771 inputs, the two readers compared on each archive). A small DLL links it with MinGW and
   needs nothing but the C library. Found by the review: the root of the tree is the workspace of VideoLAN's
   Rust modules and asks for the nightly toolchain, and `Cargo.lock` is ignored there: the crate is its own
   workspace, its lock file is kept, and every cargo command names the stable toolchain. A few objects of
   Rust's `compiler_builtins` in the Windows library name `rust_eh_personality`, which a library without
   the standard library does not have. On 12-21 the ARM64 build's Qt plugin took its 128-bit division
   (`__udivti3`, `__umodti3`) from the library before llvm-mingw's own, and its link stopped on that name;
   reproduced here with a small C program. The crate now has an empty `rust_eh_personality` where
   panic = "abort" (nothing unwinds, so it is never called).
2. ✅ (12-20, PR #369, released in 0.9.15) The CI: the unit and fuzz tests with the library (cargo on the
   runner), the Windows x86_64 build with the option on (its image has cargo and the target). In the app, that
   build took the same subtitle, byte for byte, out of a real zip archive as a build without the library.
3. ✅ The other targets, one at a time.
   - ✅ (12-21, PR #383) Linux: the build image (`linux-qt68.Dockerfile`) installs Ubuntu 24.04's own `rustc-1.91` and
     `cargo-1.91` (signed by the distribution, no rustup, nothing run from a download), and `linux-qt68.sh` puts
     `/usr/lib/rust-1.91/bin` first in PATH and adds `--enable-redesign-bytes` (configure's target: the
     runner's `-unknown-linux-gnu`; `RUSTUP_TOOLCHAIN` is then unused). The Flatpak is packed from the same
     tarball, so it has the readers too; the Flathub manifest (`linux-packages.sh`), which builds VLC from its
     source, keeps the C++ ones. Each Linux runner (x86_64, ARM64) runs `update-delta-native.c --self`. Tried
     here in the image with the packages added: the crate builds, its 24 tests pass, `--self` passes as the
     image's normal user. In CI: `redesign-bytes: on` and `--self` with 0 wrong on both Linux runners.
   - ✅ (12-21, PR #382) macOS: `macos-build.sh` adds `--enable-redesign-bytes` when rustup's stable toolchain has the
     Mac's target (`aarch64-apple-darwin` on Apple silicon, `x86_64-apple-darwin` on Intel; each runner builds
     its own, so the host target is enough), and fails without it unless `REDESIGN_BYTES=off`. The proof
     program, renamed `update-delta-native.c` (`fseeko`/`ftello` beside Windows' `_fseeki64`/`_ftelli64`), is
     built on each Mac runner after the package and run with `--self`. Tried here: it builds with `-Werror` and
     passes on Linux with cc and on Windows with MinGW. On both Macs (CI): `redesign-bytes: on`, the plugin linked
     against the library, the launch tests, and `--self` with 0 wrong. Trap: upstream's env.build.sh narrows
     PATH, so cargo is located before it is sourced.
   - ✅ (12-21) Windows ARM64: `win64-docker.sh` turns the option on for it too, with configure's target
     `aarch64-pc-windows-gnullvm` (llvm-mingw; stable Rust 1.96 in the image, which has that target). Every
     test of the library ran on x86_64, so the ARM64 build job also builds `update-delta-native.c` against
     the library built for ARM64, and the ARM64 launch job runs it on GitHub's Windows 11 ARM runner with
     `--self`: 4,000 patches the program makes, 1,000 of them with at most three triples (a new file of random bytes; the difference taken against
     the old file's bytes, 0 before its start or past its end; so the file is known before the decoder
     runs), each refused with a byte less or more room and with each part cut, then the small cases. Tried
     here on x64: all pass; with a decoder that subtracts instead of adding, 2,998 of the 3,000 fail and
     two small cases. The program links with `-static` and llvm-mingw's clang with no missing symbol.
4. 🟡 Readers 2 to 5 of the table, in that order, each measured against its C++ before it is switched on.
   - 🟡 Reader 3, the answers of mDNS (12-22): `src/dns.rs` walks a packet's header, questions and records
     (`rd_dns_records`) and reads a name with its pointers (`rd_dns_name`), by the rules of the C++ reader
     (at most 32 jumps, after the 32nd it stops before reading where it lands; 255 bytes of labels; a first
     byte of 0x40 to 0xBF read as a length). `servers.cpp`: `readName` became `dnsNameReference`, the walk
     `dnsRecordsReference`; `dnsRecords`/`dnsName` call the library under `HAVE_REDESIGN_BYTES`, and
     `parseMdnsAnswer` is built on them (the meaning of the records stays in C++). The Live TV plug-in links
     its own copy of the library (modules/misc/Makefile.am, its own cargo folder: the Qt plug-in's make may
     run at the same time). Tested: 13 Rust tests; the C++ test compares the two readers on 1,836 packets
     (every cut and changed byte of the fixtures, chains of 31 and 32 pointers, names of 255 and 256 bytes)
     with and without the library, under ASan and UBSan; with the Rust jump limit put at 33 in a copy, it
     fails. Found by the review and confirmed by a test: Qt drops a byte order mark that starts a label read on
     its own, so a name decoded label by label and one decoded whole differed; the reference now reads the
     joined bytes once, as the Rust path does (the name of a packet keeps such a mark). The fuzz test compares
     them on its 2,447 mDNS inputs. The Rust readers (zip, update, mDNS) are
     in every desktop package; no measure of speed is claimed for a packet of a few hundred bytes.
   - 🟡 Reader 2, the decoder of a small update's patches (12-21: written and compared, then tried
     first in the Windows x86_64 build with the C++ one behind it; see the end of this item). `bspatch` and `block` moved as they are from the updater into `util/redesign_delta.cpp`
     (`RedesignDelta`), and have the first test they ever had, `extras/juxtopposed/update-delta.cpp`: what a
     patch gives, what is refused, the blocks of a delta. The two shapes of patch that wrote past the end
     before `9aad12ac940` are in it (a first triple takes some of the extra or of the difference, so that
     the sums with what was taken wrap round too): with the old comparison put back, the sanitizers
     stop the test. `rd_bspatch` in the crate (`src/bspatch.rs`, 14 tests, among them 4,000
     patches against the rules written the long way with 128-bit numbers): no place is counted or added
     up, each part is a slice that loses what a triple took, so nothing in it can stop the program
     (a panic would abort VLC in the middle of an update; a `false` sends the updater to the installer).
     Compared: the unit test on about 19,700 patches, whole and wrong, each against the same rules written
     the long way in C++ too, with and without the library under ASan and UBSan; the fuzz test (its 70th
     target, where a difference between two readers now fails the run as a crash does: it was a note that
     left the run passed, for the zip reader too); every patch of the published 0.9.14 to 0.9.15 delta
     (493 files, 331 MB of new files) by the C++, by the Rust and by `apply-delta.py`: the same bytes,
     each file matching the checksum the delta holds. Time for all 493, built with -O2: C++ about 0.34 s,
     Rust about 0.30 s (three runs each): the same; no speed is claimed. Switched on the same day, in this
     way: `RedesignDelta::patched()` is what the updater calls for a patched file. In a build with the
     library the Rust decoder is asked first, and its file is kept only when its SHA-256 is the one the
     delta names (the checksum the updater took anyway, now taken once, there). When it refuses the patch
     or makes another file, the C++ `bspatch` is asked, the only decoder up to 0.9.15, and a warning in
     the log names the file and says whether the second decoder made it (a fault of the first) or
     did not either (a fault of the update). Why behind and not instead: the decoder of version N applies the update to
     N+1, and an update cannot mend the decoder it fails in (a portable copy has no installer to fall
     back on). What is left uncovered is the Rust decoder stopping the program or never returning; it has
     no loop but over the triples and the bytes, and nothing in it can panic. Tested with decoders that
     are wrong on purpose in the first place (one that refuses, one that makes other bytes, one that
     makes a file of another size, also one whose checksum is the named one): the C++ file each time,
     and the word that it was used. No test tells which decoder `patched()` puts first: the two never
     differ; that is settled by reading and by the build log's `redesign-bytes: on`. The new lines of
     `stageStep` itself are run by no test.
     Proved on Windows, where every comparison above had linked the library built for Linux: the library
     built for `x86_64-pc-windows-gnu` in the Windows build image, linked into a C program with no Qt
     (`extras/juxtopposed/update-delta-native.c`, the parts unpacked by `release/delta-parts.py`), run
     on Windows 11 over the 493 patches of the published 0.9.14 to 0.9.15 delta: each file byte for byte
     the file of the 0.9.15 package, each refused with one byte less room, the small cases and the
     refusals as on Linux; given the wrong old folder, it fails all 493.
     NOT proved: an update through the app with it. The update check done after each release runs the
     decoder of the version before: with this in 0.9.16, its first run in the app is the update from
     0.9.16 to the version after it, once that one is published. A run before that needs a build that
     takes its list of releases from a local server (`VLC_REDESIGN_UPDATE_TEST_SERVER`, debug builds), and
     the signature of the checksum list has no test branch (`goodSignature`): such a run needs a list
     signed with the release key, or a second key in the app. Neither is taken without the owner's word.
5. 📋 The Android app has its own Kotlin readers; sharing the crate there means a native library in that app,
   and is decided after step 4.

## 15. Risks

**Trademark.** VideoLAN objects to the VLC name or cone.
Mitigation: *unofficial* everywhere; no store listing without their agreement; a neutral fallback name chosen in
advance; renamed repositories keep their links.

**Store policies.** Google Play, the App Store or Samsung refuse the app.
Mitigation: GitHub and F-Droid first; stores only after decision 4; every listing says unofficial and credits the design.

**Upstream changes.** VLC 4.0-dev or Qt breaks the build or a behaviour.
Mitigation: small weekly merges with CI; our changes kept in `modules/gui/qt`; core changes listed and offered
upstream; releases made from a known-good merge.

**Hardware coverage.** Bugs on Intel graphics, old PCs or other TVs that we can't see.
Mitigation: Sandbox and VM tests; the device report form; testers credited; an Intel test machine; release
candidates announced in Discussions a few days before a release.

**Single maintainer.** Work stalls, knowledge is lost.
Mitigation: this plan, `CONTRIBUTING.md` and the release process in the wiki; a script for every release step;
secrets kept in GitHub, not on one PC; a second maintainer with release rights.

**Design source changes.** The community Figma file changes or disappears.
Mitigation: the dated inventory, reference exports in the repository, the exported design assets.

**Update security.** A download is tampered with.
Mitigation: HTTPS from GitHub only and SHA-256 checks (done); the checksums signed by the project's release key
and checked by the app (done, from 0.4.0); code signing (decision 2); `SECURITY.md`.

## 16. Definition of done

**A frame** is done when every element and state is implemented; it works in dark and light, with the 9 accents,
at 100 % and 200 %; it has keyboard and screen-reader names; its pixel check passes and is recorded in *Design
check*: its row reads 🟢 with Pixel 🟢.

**A feature** is done when it works end to end on a clean PC; its settings survive a restart; it is usable with the
keyboard; its strings are listed for translation; it adds no QML warning; the regression suite covers it; the wiki
and the changelog describe it.

**A platform** is done when it builds in CI from a clean checkout; it installs, starts, plays and updates; it starts
in English; it uses the design assets and its frames are pixel-checked; the quality gates are green on it; its
assets, checksums and source are published; it is in `platforms.yml`.

**A release** is done when the quality gates are green; the changelog has its section; the notes have their media;
the assets are named as in 13.5 and the small updates are checked; it is announced; the fixed issues are answered;
`platforms.yml` and the board are updated.

## 17. Decisions for the project owner

1. **Hub:** keep `KuchiSofts/vlc-redesign` as the hub, or create a GitHub organization (name without "VLC").
2. **Code signing:** decided 2026-10-24: SignPath Foundation's free signing for open source (the publisher shown
   is SignPath Foundation); the user applies, the CI signs releases (docs/code-signing.md).
3. **Apple Developer account** (a yearly fee) for a notarized macOS app and any iOS work.
4. **Google Play:** whether to try (the VLC name may be refused); F-Droid and GitHub need no account.
5. **Samsung TV:** setting the PC's address in Developer mode (only at the TV); whether to aim for the Samsung store.
6. **Phone and TV layouts:** ask Juxtopposed for frames, or draw them from the design system (credited, marked derived).
7. **Languages** to ship first after English and Hebrew.
8. **Community contact:** the address for conduct reports, and who answers security reports.
9. **Turning on** Discussions and the public roadmap board.
