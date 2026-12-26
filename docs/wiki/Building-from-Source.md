# Building from source

The Windows build of VLC Redesign is a cross-compile in Docker, with VideoLAN's official build image and its prebuilt
libraries. It runs on Windows, in PowerShell, and on GitHub's Linux runners. Every release links to the exact source
it was built from. This page covers the development build, the release script and its files, the Linux build, the
GitHub workflows, and signing.

## What you need

- [Docker Desktop](https://www.docker.com/products/docker-desktop/) and Git.
- For a release (the installer and the small updates): [Inno Setup](https://jrsoftware.org/isinfo.php) 6.7 or later
  (`choco install innosetup`), and Python with `bsdiff4` (`pip install bsdiff4`).

## Build

```powershell
git clone https://github.com/KuchiSofts/vlc-redesign.git
cd vlc-redesign
# Development build (debug, asserts on) into %USERPROFILE%\source\vlc-win64
.\extras\juxtopposed\win64-docker.ps1
# Release: build, then the portable zip, the installer and SHA256SUMS.txt
.\extras\juxtopposed\make-release.ps1
```

The first build takes a while: it builds the Docker image once (`vlc-win64-redesign`, from VideoLAN's
`registry.videolan.org/vlc-debian-win64-posix` image, the one of VideoLAN's own Windows CI) and downloads VideoLAN's
prebuilt libraries (`contrib`) for the source from `artifacts.videolan.org`. VideoLAN publishes those archives only
for its own commits, so the script takes the newest one among the last 20 commits that touched the build paths. Later builds only rebuild what changed: the objects stay in a Docker volume. The result is
a portable VLC Redesign in the output folder: run its `vlc.exe`. At the end the script also writes the plugin cache
(`plugins\plugins.dat`, with `vlc-cache-gen.exe`), without which every start scans all plugins.

> [!TIP]
> Close a VLC running from the output folder first: the script stops otherwise, since a running VLC
> locks its files. Files still held by a VLC that crashed are renamed aside (`*.old-<time>`) and deleted on a later
> build.

## `win64-docker.ps1`

`extras\juxtopposed\win64-docker.ps1` builds VLC Redesign for Windows x86_64 and puts a portable package in `-Out`.

| Parameter | Default | What it does |
|---|---|---|
| `-Out` | `%USERPROFILE%\source\vlc-win64` | The folder that receives the portable package. |
| `-Cache` | `%USERPROFILE%\source\vlc-cache` | Where the prebuilt library archives are downloaded and kept. |
| `-Quick` | off | Only rebuilds what changed in a tree already configured (skips configure). |
| `-Lint` | off | Only runs `qmllint` on the QML files changed in the working tree, then stops. |
| `-Volume` | `vlc-win64-build` | The Docker volume that holds the build tree. Use another one for a release build, so the debug tree stays configured. |
| `-Strip` | off | Strips the debug information from the packaged files. |
| *other arguments* | | Passed on to VLC's `build.sh`, for example `-r` for a release build. |

## `make-release.ps1`

`extras\juxtopposed\make-release.ps1` builds a release (in its own Docker volume, `vlc-win64-release`, stripped, in
release mode) and makes in `-Dist`:

| File | What it is |
|---|---|
| `vlc-redesign-<version>-win64.zip` | The portable package |
| `vlc-redesign-<version>-win64-setup.exe` | The installer (Inno Setup) |
| `SHA256SUMS.txt` | The SHA-256 of the files |
| `SHA256SUMS.txt.sig` | Its signature by the project's release key (ECDSA P-256), which the app checks before any update from 0.4.0 on. Made with `extras\juxtopposed\signing\release-key.ps1`, whose key exists only on the release PC: without it, `make-release.ps1` stops (or leaves the signature out with `-NoSumsSignature`, and then the app installs none of these files) |
| `vlc-redesign-<version>-delta-from-<old>.vrdelta` | [Small updates](Install-and-Update#small-updates) from the 3 latest releases whose zip is in `-Dist`; each is checked by applying it to the old release |
| `vlc-redesign-<version>-files.txt` | The list of the package's files with their SHA-256 and size, named in `SHA256SUMS.txt`: the small update of a copy in `C:\Program Files` is checked against it |

| Parameter | Default | What it does |
|---|---|---|
| `-Version` | the version in `modules/gui/qt/util/redesign_version.hpp` | The version of the release. |
| `-Package` | `%USERPROFILE%\source\vlc-redesign-release` | The folder the build goes to, and that is packaged. |
| `-Dist` | `%USERPROFILE%\source\vlc-redesign-dist` | The folder that receives the release files. |
| `-Quick` | off | Only rebuilds what changed. |
| `-SkipBuild` | off | Packages the existing `-Package` folder as it is. |
| `-Signed` | off | Packages a folder whose files are signed already (implies `-SkipBuild`): nothing is built, and no file of it is changed. |

### Examples

```powershell
# Rebuild only what changed, after editing QML or C++
.\extras\juxtopposed\win64-docker.ps1 -Quick
# Check the changed QML files with qmllint, without building
.\extras\juxtopposed\win64-docker.ps1 -Lint
# A release from the tree already built, into its own folders
.\extras\juxtopposed\make-release.ps1 -Quick -Dist D:\dist
```

## Linux

The Linux build runs in Docker too, in an image of Ubuntu 24.04 with Qt 6.8.3, for the architecture of the PC (x86_64
or ARM64). It needs Docker and Git. These are the steps of the **Linux build** workflow:

```sh
git clone https://github.com/KuchiSofts/vlc-redesign.git
cd vlc-redesign
# The images: Ubuntu 24.04 with VLC's build dependencies, then Qt 6.8.3 on top
docker build -t vlc-redesign-linux:dev -f extras/juxtopposed/linux.Dockerfile extras/juxtopposed
docker build -t vlc-redesign-linux:qt68 -f extras/juxtopposed/linux-qt68.Dockerfile extras/juxtopposed
# The revision of the source, which the build records
git describe --tags --long --match "?.*.*" --always > src/revision.txt
# The dependencies (medialibrary, wayland-scanner), into build-m0
docker run --rm --user "$(id -u):$(id -g)" -e HOME=/tmp -e DEPS_ONLY=1 -e M0_JOBS="$(nproc)" \
  -v "$PWD:/work" vlc-redesign-linux:qt68 sh extras/juxtopposed/linux.sh
# VLC Redesign, into build-qt68
docker run --rm --user "$(id -u):$(id -g)" -e HOME=/tmp \
  -v "$PWD:/work" vlc-redesign-linux:qt68 sh extras/juxtopposed/linux-qt68.sh
# A folder that runs outside the image, as build-qt68/vlc-redesign-linux-<arch>.tar.xz
docker run --rm --user "$(id -u):$(id -g)" -e HOME=/tmp \
  -v "$PWD:/work" vlc-redesign-linux:qt68 sh extras/juxtopposed/linux-bundle.sh
```

Then unpack it and start it:

```sh
tar -C build-qt68 -xf "build-qt68/vlc-redesign-linux-$(uname -m).tar.xz"
build-qt68/vlc-redesign/vlc
```

After a change, only the last two `docker run` commands are needed: the build tree stays in `build-qt68`, and only
what changed is rebuilt. The output of each step is in `build-m0/logs` and `build-qt68/logs`. `linux-packages.sh`, run
the same way after `linux-bundle.sh`, makes the AppImage, the .deb and the .rpm in `build-qt68/packages`.

> [!NOTE]
> The build refreshes the translation files (`po/*.po`) in the source tree. Before a commit, put them back with
> `git restore po`, unless you changed a translation yourself, and leave `build-m0` and `build-qt68` out.

## On GitHub

| Workflow | When | What it does |
|---|---|---|
| **Windows build** (`build-windows.yml`) | Every push to `main`, every pull request, and by hand | Builds the package in Docker on Ubuntu 24.04, then a *launch test* on Windows Server 2022 starts it and plays a file (keeping crash dumps and logs); the package and the logs are uploaded as artifacts. Run by hand with signing chosen, it has the files signed through SignPath and packages the release from them. |
| **Linux build** (`build-linux.yml`) | Every push to `main` and every pull request, except those that only change the docs or the website, and by hand | Builds the bundle and the packages (AppImage, .deb, .rpm, Flatpak) in Docker on x86_64 and ARM64, then installs them on a clean runner of the same architecture and plays a file with each; the packages are uploaded as artifacts. |
| **Upstream sync** (`upstream-sync.yml`) | Every Monday at 06:00 UTC, and by hand | Tries to merge VideoLAN's VLC into this fork: a pull request when it applies cleanly, an issue listing the conflicting files otherwise. |
| **Wiki** (`wiki-sync.yml`) | A push that changes `docs/wiki` | Copies `docs/wiki` to this wiki. |
| **Labels** (`labels.yml`) | A push that changes `.github/labels.yml`, and by hand | Keeps the issue labels in step with the repository's list. |

## Signed builds

Signing is being set up and not active yet: the files of the releases are unsigned, and their SHA-256 is listed in
`SHA256SUMS.txt`. The Windows files will be signed through [SignPath Foundation](https://signpath.org/)'s free
program for open-source projects, which accepted the project on 2026-11-20. SignPath signs only what this repository's GitHub workflow built, so a package
made on your own PC can't be signed, and builds from source stay unsigned.

In the workflow, the package is built in Docker and tested, its files are signed, and `make-release.ps1 -Signed` makes
the zip, the installer and the small updates from the signed files without changing them; the installer is then
signed too. The details: [docs/code-signing.md](https://github.com/KuchiSofts/vlc-redesign/blob/main/docs/code-signing.md)
and the [code signing policy](https://github.com/KuchiSofts/vlc-redesign/blob/main/CODE_SIGNING_POLICY.md).

## Other systems

macOS is built on a Mac by `extras/juxtopposed/macos-build.sh`; its steps are explained in
[`extras/juxtopposed/macos/README.md`](https://github.com/KuchiSofts/vlc-redesign/blob/main/extras/juxtopposed/macos/README.md).
The interface lives in
[`modules/gui/qt`](https://github.com/KuchiSofts/vlc-redesign/tree/main/modules/gui/qt). Which other systems may come,
and in which order: [Platforms](Platforms).

---

[Install and update](Install-and-Update) · [Platforms](Platforms) · [Credits and license](Credits-and-License) · [Home](Home)
