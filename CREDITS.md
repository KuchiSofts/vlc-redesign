# Credits

## Design: Juxtopposed

The interface of this build is the work of **Juxtopposed**. This project turns the design into software;
the design itself (layouts, colours, typography, icons, interactions) is theirs.

- ▶ **Video:** [I Redesigned VLC After 25 Years](https://www.youtube.com/watch?v=ERFeOgqk324)
- **Figma file:** [VLC Redesign (Community)](https://www.figma.com/community/file/1691465999134370980)
- **YouTube:** [@juxtopposed](https://www.youtube.com/@juxtopposed)
- **Website:** [juxtopposed.com](https://juxtopposed.com)
- **Figma:** [@juxtopposed](https://www.figma.com/@juxtopposed)
- **X / Twitter:** [@juxtopposed](https://twitter.com/juxtopposed)
- **Bluesky:** [@juxtopposed.bsky.social](https://bsky.app/profile/juxtopposed.bsky.social)
- **Instagram:** [@juxtopposed](https://instagram.com/juxtopposed)
- **GitHub:** [juxtopposed](https://github.com/juxtopposed)

### Attribution (CC BY 4.0)

> The user interface design is based on **"VLC Redesign (Community)" by Juxtopposed**
> (<https://www.figma.com/community/file/1691465999134370980>), licensed under
> **[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)**.
> Changes: the design was implemented in Qt/QML inside VLC 4; icons were redrawn as SVG/PNG and
> modified (two-tone menu icons, light-theme variants); some layouts were adapted to VLC features
> and to window sizes the design doesn't cover. Juxtopposed does not endorse this project.

The same credit is shown in the app, under **⋯ → About VLC**, and in the Credits page of that window.

**App icon:** the icon of every VLC Redesign program and app (Windows, macOS, Linux, Android, the installer, the
site) is Juxtopposed's logo from the same Figma file (the orange cone of the Icon set), used as drawn and only
rendered to each platform's sizes; on Android the launcher puts it on the design's background colour (#0E0E0E).

## Implementation

- **MrDouglax**: the first implementation, [JuxtopposedVLC](https://github.com/SrDouglax/JuxtopposedVLC)
  (milestones M0 to M3: the native shell, player, library, playlists, subtitles, settings, onboarding and
  effects, validated on Linux). This repository keeps that history.
- **This fork**: the Windows build and everything listed under *Unreleased* in the [changelog](CHANGELOG.md).

## Community

Thank you to everyone who tested, reported and translated:

- **Bug reports:**
  - [@Darkdevworker](https://github.com/Darkdevworker): fullscreen ([#1](https://github.com/KuchiSofts/vlc-redesign/issues/1)).
  - [@zaidmonis](https://github.com/zaidmonis): the setup that hung
    ([#2](https://github.com/KuchiSofts/vlc-redesign/issues/2)).
  - [@OldAncient](https://github.com/OldAncient): the audio device switch
    ([#3](https://github.com/KuchiSofts/vlc-redesign/issues/3)) and the library and player bugs
    ([#4](https://github.com/KuchiSofts/vlc-redesign/issues/4)).
  - [@Kinglucas962](https://github.com/Kinglucas962): the missing translations
    ([#5](https://github.com/KuchiSofts/vlc-redesign/issues/5)).
  - [@Brackets124](https://github.com/Brackets124): the playback speed button
    ([#9](https://github.com/KuchiSofts/vlc-redesign/issues/9)).
  - [@MAVIVEHICR](https://github.com/MAVIVEHICR): the startup volume stopped at 125 %
    ([#30](https://github.com/KuchiSofts/vlc-redesign/issues/30)).
  - [@SHR1F](https://github.com/SHR1F): the grey strips after a restart in full screen
    ([#48](https://github.com/KuchiSofts/vlc-redesign/issues/48)).
  - [@decider07](https://github.com/decider07): songs listed as videos, and the library's folders
    ([#81](https://github.com/KuchiSofts/vlc-redesign/issues/81)).
  - [@xITmasterx](https://github.com/xITmasterx): playlists not opened from Finder on macOS
    ([#84](https://github.com/KuchiSofts/vlc-redesign/issues/84)), lyrics without times out of step with the song
    ([#109](https://github.com/KuchiSofts/vlc-redesign/issues/109)), the wheel at the end of the queue changing
    the volume ([#113](https://github.com/KuchiSofts/vlc-redesign/issues/113)), Home's list view and songs under New
    Videos ([#111](https://github.com/KuchiSofts/vlc-redesign/issues/111)), the library's folders as a place of
    their own ([#112](https://github.com/KuchiSofts/vlc-redesign/issues/112)), and the macOS update that never
    finished, with the log that showed why ([#117](https://github.com/KuchiSofts/vlc-redesign/issues/117)).
  - [@georgp85](https://github.com/georgp85): the speaker button that could not bring the sound back
    ([#145](https://github.com/KuchiSofts/vlc-redesign/issues/145)).
  - [@GGQQmax](https://github.com/GGQQmax): no sound from the AppImage on Fedora, with its cause and the way to fix it
    ([#207](https://github.com/KuchiSofts/vlc-redesign/issues/207)).
  - [@Snooooze](https://github.com/Snooooze): the second window that closed on Settings › Library
    ([#211](https://github.com/KuchiSofts/vlc-redesign/issues/211)).
  - [@Dipen425](https://github.com/Dipen425): the mini player's queue that had no scroll bar to drag on a laptop
    ([#259](https://github.com/KuchiSofts/vlc-redesign/issues/259)).
  - [@yamtartunga](https://github.com/yamtartunga): the chosen item of a list that was unreadable in the light theme
    ([#266](https://github.com/KuchiSofts/vlc-redesign/issues/266)).
  - [@fredinGit](https://github.com/fredinGit): the frame-step message that blinked with a jog wheel
    ([#326](https://github.com/KuchiSofts/vlc-redesign/issues/326)), and next frame that failed on a video opened paused
    ([#345](https://github.com/KuchiSofts/vlc-redesign/issues/345)).
  - [@peteruithoven](https://github.com/peteruithoven): long names cut short with no way to read them in full
    ([#342](https://github.com/KuchiSofts/vlc-redesign/issues/342)).
- **Code:**
  - [@SHR1F](https://github.com/SHR1F): the restored full screen held from the start
    ([#49](https://github.com/KuchiSofts/vlc-redesign/pull/49)), video without waiting for the graphics driver's warm-up
    ([#50](https://github.com/KuchiSofts/vlc-redesign/pull/50)) and Settings that lists fonts and drives only when
    asked ([#51](https://github.com/KuchiSofts/vlc-redesign/pull/51)), the design check on Windows checkouts
    ([#62](https://github.com/KuchiSofts/vlc-redesign/pull/62)), the subtitle labels refreshed once a folder scan
    ([#63](https://github.com/KuchiSofts/vlc-redesign/pull/63)), holding Space or the video for 2× speed
    ([#64](https://github.com/KuchiSofts/vlc-redesign/pull/64)), and eleven fixes in 0.8.3: unmuting
    ([#147](https://github.com/KuchiSofts/vlc-redesign/pull/147)), the TV guide on resize and after a refresh
    ([#148](https://github.com/KuchiSofts/vlc-redesign/pull/148),
    [#152](https://github.com/KuchiSofts/vlc-redesign/pull/152)), deleting the file that was picked
    ([#149](https://github.com/KuchiSofts/vlc-redesign/pull/149)), breadcrumbs on network shares
    ([#150](https://github.com/KuchiSofts/vlc-redesign/pull/150)), Resync of the open folder
    ([#151](https://github.com/KuchiSofts/vlc-redesign/pull/151)), channel-number searches
    ([#153](https://github.com/KuchiSofts/vlc-redesign/pull/153)), the output device kept and same-name devices
    ([#154](https://github.com/KuchiSofts/vlc-redesign/pull/154),
    [#155](https://github.com/KuchiSofts/vlc-redesign/pull/155)), lyrics read without holding up the player
    ([#156](https://github.com/KuchiSofts/vlc-redesign/pull/156)) and the latest channel chosen winning
    ([#157](https://github.com/KuchiSofts/vlc-redesign/pull/157)).
  - [@dsrsouza](https://github.com/dsrsouza): the Linux packages in every release
    ([#298](https://github.com/KuchiSofts/vlc-redesign/pull/298)) and the update check that asks for a copy's
    own package by its full name ([#299](https://github.com/KuchiSofts/vlc-redesign/pull/299)).
  - [@JBWortley](https://github.com/JBWortley): two security reports, logins in the debug log and settings taken from
    a folder next to a new copy, both fixed in 0.9.16; a build installed in `/usr/local` named "Built from source" in a
    problem report ([#324](https://github.com/KuchiSofts/vlc-redesign/pull/324)) and why a request or an update
    download failed written to the log ([#325](https://github.com/KuchiSofts/vlc-redesign/pull/325)), and the volume kept
    when the sound device changes on Windows ([#327](https://github.com/KuchiSofts/vlc-redesign/pull/327)), and a
    Windows build from a Windows checkout passing the contribs' checksums ([#332](https://github.com/KuchiSofts/vlc-redesign/pull/332)),
    and Play and Add to Queue for a whole folder on the Folders page ([#335](https://github.com/KuchiSofts/vlc-redesign/pull/335)),
    the words of the TV guide's reminder mark ([#334](https://github.com/KuchiSofts/vlc-redesign/pull/334)) and the
    Flatpak on the wiki's Linux pages ([#331](https://github.com/KuchiSofts/vlc-redesign/pull/331)), and the plugin cache
    made on Windows when an antivirus slows the plugins down ([#346](https://github.com/KuchiSofts/vlc-redesign/pull/346)).
  - [@Adolanium](https://github.com/Adolanium): seven reports with patches for 0.9.20, written again here with
    their tests: saved logins kept when a line of their file is damaged ([#423](https://github.com/KuchiSofts/vlc-redesign/pull/423)), the player
    view opened without a page that is gone ([#424](https://github.com/KuchiSofts/vlc-redesign/pull/424)), names from outside drawn as plain text
    ([#425](https://github.com/KuchiSofts/vlc-redesign/pull/425)), the name of a web address with an `@` in its query or a secret in its last part
    ([#426](https://github.com/KuchiSofts/vlc-redesign/pull/426)), Sign Out of Live TV forgetting a login typed inside the address
    ([#427](https://github.com/KuchiSofts/vlc-redesign/pull/427)), a Live TV playlist that starts with a byte-order mark
    ([#428](https://github.com/KuchiSofts/vlc-redesign/pull/428)) and the release tools on a checkout with CRLF line ends
    ([#429](https://github.com/KuchiSofts/vlc-redesign/pull/429)). Then eleven more, the same way: Addic7ed in every chosen language ([#430](https://github.com/KuchiSofts/vlc-redesign/pull/430)), a redirect with a
    large page ([#431](https://github.com/KuchiSofts/vlc-redesign/pull/431)), the ad of a short subtitle ([#432](https://github.com/KuchiSofts/vlc-redesign/pull/432)), zip downloads known by their end
    ([#433](https://github.com/KuchiSofts/vlc-redesign/pull/433)), a channel logo whose server is gone ([#434](https://github.com/KuchiSofts/vlc-redesign/pull/434)),
    names that do not decode ([#436](https://github.com/KuchiSofts/vlc-redesign/pull/436)), a guide cell whose start moved ([#437](https://github.com/KuchiSofts/vlc-redesign/pull/437)), durations just
    under an hour ([#438](https://github.com/KuchiSofts/vlc-redesign/pull/438)), a theme color edited for one scheme ([#439](https://github.com/KuchiSofts/vlc-redesign/pull/439)) and a color's part
    over 255 ([#440](https://github.com/KuchiSofts/vlc-redesign/pull/440)). [#435](https://github.com/KuchiSofts/vlc-redesign/pull/435) reported a fault in a page of
    VideoLAN's that this interface does not open.
- **Ideas:**
  - [@muhammadali-og](https://github.com/muhammadali-og): buttons that show what is open, and Ctrl + wheel for
    the subtitle size ([#10](https://github.com/KuchiSofts/vlc-redesign/issues/10)).
  - [@Elshepl](https://github.com/Elshepl): subtitles from the internet in the Android app
    ([#67](https://github.com/KuchiSofts/vlc-redesign/issues/67)), now in every app, and SubSource as a subtitle
    service for its Arabic subtitles ([#70](https://github.com/KuchiSofts/vlc-redesign/issues/70)).
  - [@BarbodF](https://github.com/BarbodF): keys in full screen that don't reveal the controls, as in VLC 3
    ([#72](https://github.com/KuchiSofts/vlc-redesign/issues/72)).
  - [@Sagarsantra1](https://github.com/Sagarsantra1): episodes grouped by their show and played in order
    ([#108](https://github.com/KuchiSofts/vlc-redesign/issues/108)), and the page the library opens on
    ([#258](https://github.com/KuchiSofts/vlc-redesign/issues/258)).
  - [@Dipen425](https://github.com/Dipen425): the Live TV catalog's language and country picked from a list
    ([#269](https://github.com/KuchiSofts/vlc-redesign/discussions/269)).
  - [@dsrsouza](https://github.com/dsrsouza): the update check that could not reach GitHub on openSUSE
    ([#293](https://github.com/KuchiSofts/vlc-redesign/issues/293)).
  - [@max5354](https://github.com/max5354): the tracks panel of the Android player on a phone held sideways
    ([#295](https://github.com/KuchiSofts/vlc-redesign/issues/295)).
  - [@xmha97](https://github.com/xmha97): the AppImage listed as two applications
    ([#296](https://github.com/KuchiSofts/vlc-redesign/issues/296)).
  - [@J-patel956](https://github.com/J-patel956): the volume changed with a pinch
    ([#297](https://github.com/KuchiSofts/vlc-redesign/discussions/297)).
  - [@azeriboy23](https://github.com/azeriboy23): the services that had no way in from the library's Network page
    ([#309](https://github.com/KuchiSofts/vlc-redesign/issues/309)).
  - [@aussaili-stack](https://github.com/aussaili-stack): the video area of the Mac app that stayed white
    ([#364](https://github.com/KuchiSofts/vlc-redesign/issues/364)), internet radio on Android and the crash of the
    *Open* window with the file browser inside it
    ([#381](https://github.com/KuchiSofts/vlc-redesign/discussions/381)).
  - [@thisisxhardik](https://github.com/thisisxhardik): each full-screen bar only at its own edge
    ([#388](https://github.com/KuchiSofts/vlc-redesign/discussions/388)).
  - [@theanimatorengineer-boop](https://github.com/theanimatorengineer-boop): the color of the logo in a theme
    ([#397](https://github.com/KuchiSofts/vlc-redesign/issues/397)).
  - [@cipricus](https://github.com/cipricus): a switch in Settings for the classic menu bar
    ([#399](https://github.com/KuchiSofts/vlc-redesign/issues/399)).
  - [@Levi-Stark-17](https://github.com/Levi-Stark-17): the location of the file in the place of its title
    ([#406](https://github.com/KuchiSofts/vlc-redesign/issues/406)).
  - [@B3ton](https://github.com/B3ton): more views in the library, sizes under 100%, a click that selects in folders
    ([#300](https://github.com/KuchiSofts/vlc-redesign/discussions/300)).
  - [@mufleh754](https://github.com/mufleh754): what turns the picture black on Hyprland, and the way round it
    ([#404](https://github.com/KuchiSofts/vlc-redesign/issues/404)).
  - [@fredinGit](https://github.com/fredinGit): a time scale on the seek bar
    ([#371](https://github.com/KuchiSofts/vlc-redesign/issues/371)).
  - [@Y-Harsha-Vardhan](https://github.com/Y-Harsha-Vardhan): catch-up addresses of Live TV playlists
    ([#391](https://github.com/KuchiSofts/vlc-redesign/pull/391),
    [#392](https://github.com/KuchiSofts/vlc-redesign/pull/392)), the frame rate of MicroDVD subtitles on the seek
    bar ([#393](https://github.com/KuchiSofts/vlc-redesign/pull/393)) and the wiki's steps of the Linux build
    ([#390](https://github.com/KuchiSofts/vlc-redesign/pull/390)).
- **Translations:**
  - [@Kinglucas962](https://github.com/Kinglucas962): Brazilian Portuguese
    ([#6](https://github.com/KuchiSofts/vlc-redesign/pull/6)).
  - On [Weblate](https://hosted.weblate.org/projects/vlc-redesign/):
    - Priit Jõerüüt: Estonian.
    - bittin: Swedish.
    - Arif Budiman: Indonesian.

## VLC

VLC media player is made by the volunteers of the [VideoLAN](https://www.videolan.org/) community.
See [AUTHORS](AUTHORS) for the developers and [THANKS](THANKS) for the libraries VLC uses.
*VLC*, *VLC media player* and the cone logo are trademarks of VideoLAN; this is an unofficial build.

## Live TV data

The catalog of free channel lists and guides, and the automatic guide, use the work of these projects (nothing of
theirs is shipped but their addresses; their lists and guides are fetched as you use them):

- [iptv-org](https://github.com/iptv-org): its lists of publicly available channels and its database of channels
  ([API](https://github.com/iptv-org/api), the automatic guide matches channels with it).
- The free guides of [iptv-epg.org](https://iptv-epg.org), [epgshare01](https://epgshare01.online),
  [Open-EPG](https://www.open-epg.com), [EPG.PW](https://epg.pw) and [i.mjh.nz](https://i.mjh.nz), and every other
  list and guide named in the catalog (its `website` fields).
- The APIs of the servers and services you sign in to, as their documentation and open-source clients describe them:
  Jellyfin, Emby, Tvheadend, NextPVR, Channels DVR, HDHomeRun and Schedules Direct.

## Fonts

| Font | Authors | License | File |
|---|---|---|---|
| [Inter](https://github.com/rsms/inter) 3.19, modified (every advance width one unit wider, so Qt matches the design's spacing) | The Inter Project Authors | SIL OFL 1.1 | [LICENSE.txt](modules/gui/qt/pixmaps/fonts/LICENSE.txt) |
| [DM Mono](https://github.com/googlefonts/dm-mono) | The DM Mono Project Authors | SIL OFL 1.1 | [DMMono-OFL.txt](modules/gui/qt/pixmaps/fonts/DMMono-OFL.txt) |

The Windows package ships both licenses in its `licenses` folder.

## Licenses at a glance

| What | License |
|---|---|
| VLC and this fork's code | GNU GPL v2 or later ([COPYING](COPYING)) |
| libVLC | GNU LGPL v2.1 or later ([COPYING.LIB](COPYING.LIB)) |
| Interface design and icons derived from it | CC BY 4.0, by Juxtopposed |
| Inter, DM Mono | SIL Open Font License 1.1 |
| Third-party libraries in the Windows build | Their own licenses, see [THANKS](THANKS) and `contrib/` |
