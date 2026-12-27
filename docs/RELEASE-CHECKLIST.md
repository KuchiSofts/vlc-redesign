# Every upload, every release

**The rule:** an upload to the public repository brings the whole project up to date: the code, and with it the
changelog, the roadmap, the plan, the README, the platforms and the website, the wiki, the translations, VideoLAN's
master, the credits, and an answer for every issue. Nothing is left for later.

The rule is enforced. `extras/juxtopposed/release/release-check.py` checks the whole project, and two places run it:

- **the pre-push hook**, on every push to `KuchiSofts/vlc-redesign` (not on pushes to the private test repository).
  A branch push is checked as an upload of work in progress; a `vX.Y.Z` tag push is checked as the release of X.Y.Z.
  Once the changelog dates the version, a branch push is also checked as its release;
- **`make-release.ps1`**, before it builds or packages anything (not in the GitHub workflow, whose packages are tests).

If a check fails, nothing is pushed or packaged; the report says what to fix. The hook is installed in
`.git/hooks/pre-push` and calls `extras/juxtopposed/release/pre-push-check.sh`.

```
python extras/juxtopposed/release/release-check.py                  # the upload of work in progress
python extras/juxtopposed/release/release-check.py --release 0.4.0  # the release of 0.4.0
```

## What the check covers

| Area | Every upload | A release X.Y.Z, in addition |
|---|---|---|
| Version | `redesign_version.hpp` is the version being prepared; `platforms.yml` `next:` is that version | `redesign_version.hpp` is X.Y.Z; `platforms.yml`: every platform at `version: X.Y.Z` (About's "Also on" line is built from it), `next:` after it |
| Changelog | When code changed: `[Unreleased]` has entries, and CHANGELOG.md is part of the upload. The developers' lines (version started, VideoLAN merge, CI, Weblate) stand under `### Technical`: the notes and What's new leave that part out | A dated `## [X.Y.Z] · YYYY-MM-DD` section with entries, linked in **Contents**; `[Unreleased]` empty |
| Roadmap and plan | When code changed: `ROADMAP.md` and `docs/MASTER-PLAN.md` are part of the upload; both name the version | `README.md` is part of the upload too |
| README, website | `README.md` names the version; the platform bar and `site/` match `platforms.yml` (`render.py --check`) | |
| Wiki | | `docs/wiki/Home.md`, `docs/wiki/Install-and-Update.md` and `docs/wiki/Platforms.md` name X.Y.Z |
| Design | `design/tools/check_qml.py`: the app uses the values of `design/tokens.json` | |
| Translations | `po/vlc.pot` is newer than the last change to a text of the interface | |
| VideoLAN | VideoLAN's master is fetched and fully merged; the merged commit is named in the changelog or the plan | |
| Issues | Every open issue appears in the changelog of the version, the roadmap or the plan | Every issue the version fixes gets a reply and is closed (listed after the check) |
| Old threads | A new message in any issue, pull request or discussion of both repositories, closed ones too, is listed after the check (`extras/juxtopposed/release/threads.py`): answered by a later reply, by the owner closing the issue or pull request, or by a reaction to a thank-you; a message its writer changed later counts again | None of them is left unanswered, or it has its line in `waiting.txt` |
| Nothing left open | | No release while a request waits: each open issue is in the changelog of X.Y.Z, a user never has the last word in a discussion, no idea of a discussion is still planned in `ROADMAP.md`, no contributor's pull request is open (both repositories). What only its author can answer goes in `extras/juxtopposed/release/waiting.txt`, with the date of the last message read |
| Credits | Everyone whose issue was fixed or closed is in `CREDITS.md` | |
| Users' secrets | The core's logger still hides logins and tokens (`src/misc/log_secrets.c`), and the tests that look for a made-up login are still run: `log-secrets.c` by `unit-tests.sh`, the address with a login by `launch-test.ps1` | |
| Working tree | Everything is committed | |
| Owner's roadmap | The detailed roadmap outside the repository (`source\VLC-Redesign-Roadmap.md`) names the version | |

## Before every upload

1. Merge VideoLAN's master (`git fetch origin master`), build, and test what it touched: the controls of the bar,
   the dialogs, playback, the library, a UI tour without QML warnings. Write down the merged commit. What VideoLAN
   pushes **after** the commit being uploaded was made doesn't stop that upload (the check names those commits):
   they are merged first thing after it. (0.6.9 was stopped four times in a day, a round of CI each.)
2. New or changed texts: a new file with texts goes into `po/POTFILES.in`; `potgen` (xgettext, plus the `.ui`
   forms of `extras/juxtopposed/translations/ui-pot.py` merged by `msgcat --use-first`), `msgmerge` for every
   catalog, translate the 72 languages, `msgfmt -c` for all, then
   `weblate-sync.py export --upstream <merged VideoLAN commit>`.
3. `CHANGELOG.md` `[Unreleased]`: every change, in the user's words, with its issue number (`[#9](…/issues/9)`).
4. `ROADMAP.md`: what moved to done, what is next; `docs/MASTER-PLAN.md`: the **Now** section and the dashboard.
5. `platforms.yml` changed? `python extras/juxtopposed/platforms/render.py` (README bar, table, `site/`).
6. Every open issue: in the changelog when fixed, otherwise in the roadmap or the plan with its state.
7. `CREDITS.md`: everyone who reported, translated or contributed.
8. Users' secrets: for each change, where a login, token, key, cookie or private link can go (log, title, error
   text, report, command line, file, another service). It goes nowhere the user did not send it, and a test looks for
   it ([CONTRIBUTING.md](../CONTRIBUTING.md#pull-requests)). Private security reports in triage are read too.
9. `release-check.py`, then push.

## At the upload: macOS and Windows ARM64

macOS and Windows on ARM64 run only on GitHub's runners, which are free on the public repository. The private test
repository counts macOS minutes ten times (2,000 free a month): there `build-macos.yml` runs only when started by
hand, Apple Silicon only, within 40 minutes (about 150-250 minutes of the month), and the `windows-11-arm` jobs
never run. Nothing is started there before the month's minutes allow it.

After the push to the public repository, before the release is published:

1. **macOS build** (`build-macos.yml`, both architectures): green, and in each `macos-logs-<arch>` artifact
   `result.txt` has 0 failures, among them:
   - `ok: the N binaries are signed` (N ≥ 300), `ok: icon AppIcon.icns`, `ok: N translations` (≥ 20);
   - `ok: Live TV add-on (libiptv_plugin.dylib) loaded`;
   - `ok: About badge "macOS Apple Silicon"` on arm64, `"macOS Intel"` on x86_64;
   - `ok: designer credited (CREDITS.txt)`;
   - `ok: unified title bar: the traffic lights take … px on the left`.
2. **macOS screenshots** (same artifact): `main-light.png` and `main-dark.png` show one bar (the traffic lights at
   the start of the redesign's top bar, the cone and ⋯ after them, nothing over them), the light and the dark
   theme, the window's border and shadow; `about.png` shows About with its *macOS* badge and the Juxtopposed credit
   (a `note:` instead when the runner refused System Events: open About by hand on a Mac then).
3. **macOS disk images**: `vlc-redesign-X.Y.Z-macos-arm64.dmg` and `-macos-x86_64.dmg`, and from 0.8.1 the app's
   update zips `-macos-arm64.app.zip` and `-macos-x86_64.app.zip` (#117), with their `.sha256` in the
   `vlc-redesign-macos-<arch>` artifacts go to the release; the notes say they are signed ad hoc (*Open Anyway*,
   `extras/juxtopposed/macos/README.md` §4) and that Live TV is turned off in Settings, Startup.
4. **macOS by hand, when a Mac is at hand** (the CI can't click): the top bar's buttons under the title bar's band
   answer clicks; dragging the top bar moves the window, a double-click zooms; full screen and back keep one bar; a
   restart keeps the window's size and place; *Show window decorations* brings the system's title bar back.
5. **Windows ARM64 build** (`build-windows.yml`, job `winarm64`): `ARM64 binaries` and `ARM64 package check`
   (`ci/pe-check.py`: every binary ARM64, every import found, Qt and QML built in, the badge, Live TV,
   translations, credits) green.
6. **Windows ARM64 on ARM64 Windows**: `launch-test-arm64` (plugin cache, window, quit, a clip played silently,
   no QML warning) and `install-test-arm64` green; its artifact has `install-result.txt` with 0 failures (every
   file of the package installed, Live TV installed, uninstalled), `main.png` and `about.png` (About with the
   *Windows ARM64* badge and the credit).
7. **Windows ARM64 release files**: `make-release.ps1 -Arch aarch64` on the release PC (`-winarm64.zip`,
   `-winarm64-setup.exe`, `-winarm64-delta-from-*.vrdelta`, `-winarm64-files.txt`, one `SHA256SUMS.txt` for both
   architectures), then
   `ci/pe-check.py <package> --arch arm64` on the package it used.
8. The macOS job's `continue-on-error` is off in `build-macos.yml` since 0.9.10 (1 and 6 had passed; the one of
   its Tools step stays), so a failed macOS job fails its run; the plan, the roadmap and
   `platforms.yml` say macOS and Windows ARM64 run (and which checks were by hand).

## A full release or an update release

The owner's rule (2026-11-07): every version is published, but only a **big** change, or one the apps can't take
by themselves, is a **full release**. Everything else (fixes, improvements, translations) is an **update release**:
the files the apps update from, the portable copies and the Windows installers (a copy installed for every user
that is 0.9.19 or older, or in a folder outside Program Files that its account can't write, and a copy older than
the small updates update with them: owner, 2026-11-07; from 0.9.20 on a copy in Program Files takes the small
update). Linux distribution packages are included in both types because they cannot update themselves.

| | Full release | Update release |
|---|---|---|
| Windows x64 / ARM64 | installer, portable zip, **one** small update (from the release before), the list of the package's files (`-files.txt`) | the same |
| Linux | AppImage (+ .zsync), .deb, .rpm, Flatpak, tar.xz | the same |
| macOS | disk images, update zips | disk images, update zips (the app updates itself from the zip, from 0.8.1; from the disk image before) |
| Android | APK | APK |
| Samsung TV | the source zip | — (the last full release's) |
| Always | source tarball, `SHA256SUMS.txt` and its signature | the same |

When the change needs a full release: the installer or the updater itself changed, a new platform or package, a new
signing key, a new Android version-code scheme, or users of a copy that has no updater (macOS before 0.5.5) must
get the version. From 0.9.7 the two kinds have the same files but for the Samsung source zip: a full release is
the one that takes `--tv-zip` and moves `full:` in `platforms.yml`.

**Few files, quick to make** (the owner's rule, 2026-11-16): a release page names, for each system, its installer or
package and its portable copy, then the source, `SHA256SUMS.txt` and its signature, and **one** small update
(`.vrdelta`) for each Windows architecture, from the release before it, with the list of that package's files
(`-files.txt`, from 0.9.20 on: the update of a copy in Program Files is checked against it). Never one for every older version again
(0.6.9 had 18, half an hour of packaging): from 0.7.0 on the app finds its own way to the newest release through
the ones between (0.7.0 → 0.7.1 → 0.7.2), each step checked against the signed `SHA256SUMS.txt` of its release.
A copy of 0.6.8 or older (its updater takes one small update only) updates with the installer once. The notes are
short: what changed, one table of the files, no hash column (`release-notes.py`).

**One command** once the pull request's checks have passed:
`python extras/juxtopposed/release/publish-release.py --pr N --apk <the signed APK>` does steps 2 to 4 below and
stops with the files and the notes ready to look at; with `--publish` it also tags the commit, merges the pull
request, uploads a draft, compares every file's digest on GitHub with the signed list and publishes. It refuses a
pull request whose checks have not all passed, or whose build is not of this commit's tree.

An update release:
1. `platforms.yml`: `version` the new one, `full:` stays the last full release (no download links there today:
   the .deb and the .rpm follow `version`, every release has them); `render.py` (README's buttons, the table,
   the website).
2. `make-release.ps1 -Update -SkipBuild -Package <folder>` (x64, then `-Arch aarch64`): the installer and the
   zip; the small update from the release before, checked by applying it (about a minute). `<folder>` holds the Windows
   workflow's artifact of the pull request (`vlc-redesign-win64-<sha>`, `vlc-redesign-winarm64-<sha>`): a release
   build. A local `-Quick` build is a debug one, and make-release refuses a Qt plugin that keeps asserts.
3. The Linux AppImages, .deb, .rpm, Flatpak and tarballs (both architectures, including the Live TV packages),
   the disk images and the macOS update zips from the pull request's CI artifacts; the APK; `SHA256SUMS.txt` of all of them, signed.
4. `release-notes.py`: one table of the files, including the distribution packages.
5. Everything else as for a release (below): changelog, roadmap, plan, wiki (its file tables: the Windows
   installers and distribution packages of this version), issues.

## A release X.Y.Z

1. Everything of *Before every upload*.
2. `CHANGELOG.md`: `[Unreleased]` becomes `## [X.Y.Z] · YYYY-MM-DD` with a one-paragraph summary, a new empty
   `[Unreleased]` above it, and the link in **Contents**.
3. `platforms.yml`: `version: X.Y.Z`, `date:`, `next:` the following version for every platform that is out
   (Windows, ARM64, Linux, macOS, Android, Samsung TV); `render.py`. Before the build: the app carries it for the
   "Also on" line of About (0.5.6 named 0.5.5 for the others).
4. `README.md` (what is new, the screenshots), `docs/wiki/Home.md`, `docs/wiki/Install-and-Update.md`, and every
   wiki page whose feature changed.
5. Commit "Release X.Y.Z"; tag it `vX.Y.Z` ("VLC Redesign X.Y.Z"); `make-release.ps1` (runs the check, builds,
   writes `vlc-redesign-X.Y.Z-source.tar.gz` from that commit, signs `SHA256SUMS.txt`). It stops when the tree has
   uncommitted changes or the tag names another commit.
6. Push the branch to `main`, push the tag (the hook checks both).
7. After the push (the check lists them):
   - the GitHub release: setup, zip, the small update and the list of files (`-files.txt`) of each Windows architecture, `vlc-redesign-X.Y.Z-source.tar.gz`, `SHA256SUMS.txt`,
     `SHA256SUMS.txt.sig`, the notes from `release/release-notes.py` (with their *Source code* section);
   - a reply on every issue the release fixes (what was wrong, what changed, the version, how to update), then close it;
   - an announcement in Discussions › Announcements;
   - Weblate: export the texts of the release;
   - check the README, the website and the in-app update on a copy of the previous version;
   - `docs/MASTER-PLAN.md` and `ROADMAP.md`: the version is published, the next one is in progress.
8. Raise `VLC_REDESIGN_VERSION` to the next version as soon as work for it starts.

## Source code (GPL)

Every binary published comes with its source ([SOURCE.md](SOURCE.md)): the source archive of the release on the
same page, the tag on the commit it was made from, and the written offer for the libraries of `contrib/`. A
release without its `-source.tar.gz` is not published. A source request (an issue *Source request X.Y.Z*) is
answered with the contrib tarballs of that release (`make fetch` in `contrib/` of its source).

## Issues

- Every new issue gets a reply, a label (bug, enhancement, translation, question), and a line in the roadmap or
  the plan with its state, before the next upload.
- An issue is closed by the release that fixes it, with a reply that names the version, not before.
- An issue that will not be fixed gets the reason, and stays in the plan as a decision.
- The reporter is credited in `CREDITS.md` and in the changelog entry.
