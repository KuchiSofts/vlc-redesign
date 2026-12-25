# Copyright (C) 2026 VLC authors and VideoLAN
# SPDX-License-Identifier: GPL-2.0-or-later
# Build a VLC Redesign release for Windows into -Dist:
#   vlc-redesign-<version>-win64.zip        portable package
#   vlc-redesign-<version>-win64-setup.exe  installer (Inno Setup 6.7+)
#   vlc-redesign-<version>-source.tar.gz    the source of the commit packaged
#                                            (GPL: the source of every binary, beside them;
#                                            docs/RELEASE-CHECKLIST.md, Source code)
#   SHA256SUMS.txt
#   SHA256SUMS.txt.sig                     its signature by the release key
#                                            (signing/release-key.ps1)
#   vlc-redesign-<version>-delta-from-<old>.vrdelta  small updates from the
#                                            3 latest releases whose zip is in -Dist
#   vlc-redesign-<version>-files.txt        every file of the package with its SHA-256:
#                                            what the update helper checks a copy in
#                                            Program Files against (make-delta.py files)
# -Arch aarch64 makes the Windows on ARM64 files instead (same -Dist):
#   vlc-redesign-<version>-winarm64.zip, vlc-redesign-<version>-winarm64-setup.exe,
#   vlc-redesign-<version>-winarm64-delta-from-<old>.vrdelta,
#   vlc-redesign-<version>-winarm64-files.txt
# from -Package ~\source\vlc-redesign-release-arm64 (volume vlc-winarm64-release).
# SHA256SUMS.txt lists the files of both architectures of <version> that are
# in -Dist: make the x64 and the ARM64 ones, then sign the last one written.
# The version comes from modules/gui/qt/util/redesign_version.hpp unless
# -Version is given. -Update makes an update release (docs/RELEASE-CHECKLIST.md,
# "An update release"): the portable zip, the installer and ONE small update,
# from the release before it (the app finds its way to the newest release
# through the ones between, from 0.7.0 on; the installer for a copy in
# Program Files or one with no way). -Quick only rebuilds what changed; -SkipBuild packages
# the existing -Package folder as it is; -Signed packages a folder whose
# binaries are signed already (the signed package of the Windows build
# workflow, docs/code-signing.md): never built, its binaries never changed.
# Needs Python with bsdiff4 for the small updates (pip install bsdiff4).
# The release key must be on this PC (signing/release-key.ps1): the app takes
# no release from 0.4.0 on without SHA256SUMS.txt.sig. -NoSumsSignature leaves
# it out (the GitHub workflow, which never has the key: SHA256SUMS.txt is
# signed here once the release files are final, docs/code-signing.md).
param(
    [string]$Version,
    [ValidateSet('x86_64', 'aarch64')][string]$Arch = 'x86_64',
    [string]$Package,
    [string]$Dist = "$env:USERPROFILE\source\vlc-redesign-dist",
    [switch]$Quick,
    # an update release: the portable zip, the installer, the small update from the release before it
    [switch]$Update,
    # the last full release (with installers); default: platforms.yml "full:"
    [string]$FullVersion,
    [switch]$SkipBuild,
    [switch]$Signed,
    [switch]$NoSumsSignature,
    # parallel compile jobs of the build (win64-docker.ps1 -Jobs; 0: every CPU)
    [int]$Jobs = 0
)
if ($Signed) { $SkipBuild = $true }
# The name of the architecture in the file names (docs/MASTER-PLAN.md, 13.5)
# and what tells the small updates apart: the x64 ones keep the name they had
# before ARM64, which the copies already installed look for
$platforms = @{ x86_64 = 'win64'; aarch64 = 'winarm64' }
$platform = $platforms[$Arch]
$deltaInfix = @{ win64 = ''; winarm64 = '-winarm64' }
if (-not $Package) {
    $Package = if ($Arch -eq 'aarch64') { "$env:USERPROFILE\source\vlc-redesign-release-arm64" }
               else { "$env:USERPROFILE\source\vlc-redesign-release" }
}
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..\..").Path

if (-not $Version) {
    $header = "$root\modules\gui\qt\util\redesign_version.hpp"
    if (-not (Test-Path $header)) { throw "Give -Version or create $header" }
    $m = Select-String -Path $header -Pattern 'VLC_REDESIGN_VERSION\s+"([^"]+)"'
    if (-not $m) { throw "No VLC_REDESIGN_VERSION in $header" }
    $Version = $m.Matches[0].Groups[1].Value
}
# x.y.z only: configure and meson (the version resources) and Inno Setup's
# VersionInfoVersion take nothing else, and a bad one must stop the release
# before anything is written to -Dist
if ($Version -notmatch '^\d+\.\d+\.\d+$') { throw "Bad version '$Version' (x.y.z)" }
Write-Host "VLC Redesign $Version"

# A release leaves nothing of the project behind (the changelog, roadmap,
# plan, README, platforms, wiki, translations, VideoLAN, credits, issues):
# docs/RELEASE-CHECKLIST.md. Not in the GitHub workflow, whose packages of
# every pull request are tests, not releases.
if (-not $env:GITHUB_ACTIONS) {
    & python "$PSScriptRoot\release\release-check.py" --release $Version
    if ($LASTEXITCODE -ne 0) { throw "The project is not ready for $Version (release-check.py above)" }
}

if (-not $SkipBuild) {
    # named parameters as a hashtable: an array would pass "-Out" as a value
    $buildArgs = @{ Arch = $Arch; Out = $Package; Strip = $true; Jobs = $Jobs
                    Volume = $(if ($Arch -eq 'aarch64') { 'vlc-winarm64-release' } else { 'vlc-win64-release' }) }
    if ($Quick) {
        & "$PSScriptRoot\win64-docker.ps1" @buildArgs -Quick
    } else {
        # -r goes on to build.sh: release mode
        & "$PSScriptRoot\win64-docker.ps1" @buildArgs -r
    }
    if ($LASTEXITCODE) { throw "Build failed ($LASTEXITCODE)" }
}
if (-not (Test-Path "$Package\vlc.exe")) { throw "No package in $Package" }

# A release is built without asserts (build.sh's release mode: --disable-debug,
# NDEBUG). A failed assert shows a message box that waits for a click, and on a
# close it held the interface forever (0.6.3). -Quick reuses the volume's
# configure, which was a debug one: 0.5.8 to 0.6.2 shipped such builds. The
# names of the source files whose asserts are compiled in are in the Qt
# plugin (as UTF-16, _wassert's): a release has none of its own .cpp files.
$qtPlugin = "$Package\plugins\gui\libqt_plugin.dll"
if (Test-Path $qtPlugin) {
    $text = [System.Text.Encoding]::Unicode.GetString([System.IO.File]::ReadAllBytes($qtPlugin))
    $asserted = [regex]::Matches($text, '[\x20-\x7e]*modules/gui/qt/[\x20-\x7e]*?\.cpp') |
        ForEach-Object { $_.Value -replace '^.*modules/gui/qt/', '' } | Sort-Object -Unique
    if ($asserted.Count -gt 0) {
        throw ("The Qt plugin keeps the asserts of $($asserted.Count) files ($(($asserted | Select-Object -First 3) -join ', '), ...): " +
               "not a release build. Package the Windows build workflow's artifact (-SkipBuild -Package <it>) or build without -Quick.")
    }
}

New-Item -ItemType Directory -Force $Dist | Out-Null
$name = "vlc-redesign-$Version-$platform"

# The source of the binaries (GPL v2, section 3): the tree of the commit
# packaged, published beside them, and the tag v<version> on that commit.
# Every file committed (release-check above): what is built is what is in it.
$sourceName = "vlc-redesign-$Version-source.tar.gz"
$commit = (git -C $root rev-parse HEAD).Trim()
if (git -C $root status --porcelain --untracked-files=no) { throw 'Commit everything first: the source archive is the commit packaged' }
$tagged = git -C $root rev-parse -q --verify "refs/tags/v$Version^{commit}"
if ($tagged -and $tagged.Trim() -ne $commit) { throw "v$Version is $($tagged.Trim()), not the commit packaged ($commit)" }
if (-not $tagged) { Write-Warning "No tag v$Version yet: tag $commit as v$Version before publishing" }
git -C $root archive --format=tar.gz --prefix="vlc-redesign-$Version/" -o "$Dist\$sourceName" $commit
if ($LASTEXITCODE) { throw "git archive failed ($LASTEXITCODE)" }
Write-Host "Source: $sourceName ($commit)"
$python = (Get-Command python -ErrorAction SilentlyContinue).Source
if (-not $python) { throw 'Python is needed for the small updates (with pip install bsdiff4)' }

# A binary keeps no build time (PE time stamp 0): the files whose code didn't
# change stay the same from one release to the next, and small updates skip them
if ($Signed) {
    # done before signing (the workflow's sign job): the time stamp is part
    # of what a signature covers. Every binary must carry its signature.
    $checked = @(Get-ChildItem $Package -Recurse -File -Include *.exe, *.dll |
        Where-Object { $_.FullName -notlike "*\portable\*" -and $_.Name -notlike '*.old-*' } |
        ForEach-Object { [pscustomobject]@{ Name = $_.Name; Status = (Get-AuthenticodeSignature -LiteralPath $_.FullName).Status } })
    $bad = @($checked | Where-Object { $_.Status -in 'NotSigned', 'HashMismatch' })
    if ($bad) { throw "Not signed: $(($bad | Select-Object -First 10 | ForEach-Object { "$($_.Name) ($($_.Status))" }) -join ', ')" }
    # (a test certificate: signed, not trusted by Windows)
    $untrusted = @($checked | Where-Object { $_.Status -ne 'Valid' }).Count
    if ($untrusted) { Write-Warning "$untrusted of $($checked.Count) signatures are not trusted by Windows" }
    Write-Host "$($checked.Count) binaries signed"
} else {
    & $python "$PSScriptRoot\release\make-delta.py" normalize $Package
    if ($LASTEXITCODE) { throw "make-delta normalize failed ($LASTEXITCODE)" }
}

# VLC trusts plugins\plugins.dat only if every plugin keeps the time and size
# it had when the cache was made. Zip stores times in steps of 2 s, so give
# every file one even-second time first, then make the cache: an unzipped
# copy then starts without scanning its ~600 plugins. (Zip keeps local
# times: unzipped in another time zone, or across a DST change, the first
# start scans them and saves the cache again, src/modules/bank.c.)
# The working folder of the app's updater, left if the package folder was run:
# never shipped (the zip, the installer and the small updates would carry it)
if (Test-Path "$Package\.update") { Remove-Item "$Package\.update" -Recurse -Force }

$now = Get-Date
$stamp = Get-Date -Year $now.Year -Month $now.Month -Day $now.Day -Hour $now.Hour -Minute $now.Minute `
    -Second ($now.Second - $now.Second % 2) -Millisecond 0
# (a file just copied may be held a moment by the antivirus scanning it: tried again for up to 30 s)
Get-ChildItem $Package -Recurse -File | Where-Object { $_.FullName -notlike "*\portable\*" } |
    ForEach-Object {
        for ($try = 1; ; $try++) {
            try { $_.LastWriteTime = $stamp; break }
            catch { if ($try -ge 60) { throw }; Start-Sleep -Milliseconds 500 }
        }
    }
# An ARM64 vlc-cache-gen only runs on ARM64 Windows. Made elsewhere, the
# package has no cache: an unzipped copy (or a per-user install) makes it
# at its first start, which takes a few seconds longer; an install for
# everyone makes it during Setup (vlc-redesign.iss).
Remove-Item "$Package\plugins\plugins.dat" -ErrorAction SilentlyContinue
if ($Arch -eq 'x86_64' -or $env:PROCESSOR_ARCHITECTURE -eq 'ARM64') {
    & "$Package\vlc-cache-gen.exe" "$Package\plugins"
    if ($LASTEXITCODE) { throw "vlc-cache-gen failed ($LASTEXITCODE)" }
    (Get-Item "$Package\plugins\plugins.dat").LastWriteTime = $stamp
} else {
    Write-Warning 'No plugin cache in the ARM64 package (made on an x64 PC): copies make it at their first start'
}

# Portable zip: everything but the local profile, with an empty portable\
# so VLC keeps its data next to vlc.exe, not in %APPDATA%\vlc
$zip = "$Dist\$name.zip"
if (Test-Path $zip) { Remove-Item $zip }
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem
$archive = [System.IO.Compression.ZipFile]::Open($zip, 'Create')
try {
    $base = (Resolve-Path $Package).Path.TrimEnd('\') + '\'
    Get-ChildItem $Package -Recurse -File | Where-Object {
        $rel = $_.FullName.Substring($base.Length)
        -not ($rel -like 'portable\*') -and -not ($_.Name -like '*.old-*')
    } | ForEach-Object {
        $rel = $_.FullName.Substring($base.Length).Replace('\', '/')
        [void][System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $archive, $_.FullName, "$name/$rel", 'Optimal')
    }
    $note = $archive.CreateEntry("$name/portable/README.txt")
    $w = New-Object System.IO.StreamWriter($note.Open())
    $w.Write("VLC Redesign keeps its settings, library and history in this folder`r`n" +
             "instead of %APPDATA%\vlc, so it never touches an installed VLC.`r`n" +
             "`r`n" +
             "A new version unpacked into another folder starts with the settings of`r`n" +
             "the copy you used last: an update keeps them. To keep this copy apart`r`n" +
             "(its own settings, never passed on), put an empty file named standalone`r`n" +
             "in this folder. To start over, use Reset all settings in the settings.`r`n" +
             "`r`n" +
             "VLC Redesign is free software (GPL v2 or later). The source code of`r`n" +
             "the version you have (Help > About names it) is the file`r`n" +
             "vlc-redesign-<version>-source.tar.gz on that version's release page,`r`n" +
             "and the tag v<version> of https://github.com/KuchiSofts/vlc-redesign`r`n" +
             "(docs/SOURCE.md). (This note isn't changed by the in-app updates, which`r`n" +
             "never touch this folder: it names no version.)`r`n")
    $w.Dispose()
} finally { $archive.Dispose() }

if ($Update -and -not $FullVersion) {
    $line = Select-String -Path "$PSScriptRoot\..\..\platforms.yml" -Pattern '^\s+full:\s*(\S+)' | Select-Object -First 1
    if (-not $line) { throw 'An update release needs the last full release: -FullVersion or platforms.yml "full:"' }
    $FullVersion = $line.Matches[0].Groups[1].Value
}

# Installer, an update release's too: a copy installed for every user (Program
# Files, which the small update can't write) and a copy older than the small
# updates update with it (2026-11-07)
$iscc = @("${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe") |
    Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { throw 'Inno Setup 6.7+ is needed (choco install innosetup)' }
$archDefine = @(if ($Arch -eq 'aarch64') { '/DArm64' })
& $iscc /Q "/DAppVersion=$Version" "/DSourceDir=$((Resolve-Path $Package).Path)" "/DOutputDir=$Dist" `
    @archDefine "$PSScriptRoot\installer\vlc-redesign.iss"
if ($LASTEXITCODE) { throw "Installer build failed ($LASTEXITCODE)" }
# Its version strings without the spaces Inno Setup leaves after them: SignPath
# checks the product name and version exactly (trim-version-info.py)
$setupExe = "$Dist\vlc-redesign-$Version-$platform-setup.exe"
& $python "$PSScriptRoot\installer\trim-version-info.py" $setupExe
if ($LASTEXITCODE) { throw "trim-version-info failed ($LASTEXITCODE)" }
$info = (Get-Item -LiteralPath $setupExe).VersionInfo
if ($info.ProductName -cne 'VLC Redesign' -or $info.ProductVersion -cne $Version) {
    throw "The installer says '$($info.ProductName)' '$($info.ProductVersion)', not 'VLC Redesign' '$Version'"
}

# The release files of one platform of this version in -Dist: zip, installer,
# small updates and the list of the package's files (the x64 ones have no
# platform in their name)
function Get-ReleaseFiles([string]$p) {
    @("vlc-redesign-$Version-$p.zip", "vlc-redesign-$Version-$p-setup.exe",
      "vlc-redesign-$Version$($deltaInfix[$p])-files.txt" |
        Where-Object { Test-Path "$Dist\$_" }) +
    @(Get-ChildItem $Dist -Filter "vlc-redesign-$Version$($deltaInfix[$p])-delta-from-*.vrdelta" |
        ForEach-Object { $_.Name })
}

# The small update from the release before this one (one file: the app finds
# its way to the newest release through the ones between, from 0.7.0 on),
# checked by applying it to that release and comparing every file with this
# package
& $python "$PSScriptRoot\release\make-delta.py" deltas $Package $Version $Dist --keep 1 --platform $platform
if ($LASTEXITCODE) { throw "make-delta deltas failed ($LASTEXITCODE)" }
$deltas = @(Get-ChildItem $Dist -Filter "vlc-redesign-$Version$($deltaInfix[$platform])-delta-from-*.vrdelta" | ForEach-Object { $_.Name })
foreach ($d in $deltas) {
    $old = $d -replace "^vlc-redesign-$([regex]::Escape($Version))$($deltaInfix[$platform])-delta-from-(.+)\.vrdelta$", '$1'
    $tmp = Join-Path ([IO.Path]::GetTempPath()) "vlc-redesign-delta-check-$old"
    if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp }
    [System.IO.Compression.ZipFile]::ExtractToDirectory("$Dist\vlc-redesign-$old-$platform.zip", $tmp)
    & $python "$PSScriptRoot\release\apply-delta.py" "$Dist\$d" "$tmp\vlc-redesign-$old-$platform" --check $Package
    $ok = $LASTEXITCODE -eq 0
    Remove-Item -Recurse -Force $tmp
    if (-not $ok) { throw "The delta from $old doesn't give this release" }
}

# The list of the package's files: with it the update helper takes a small
# update into a copy in Program Files (the files as the zip and the installer
# carry them: after the time stamps are set and the binaries signed)
& $python "$PSScriptRoot\release\make-delta.py" files $Package $Version $Dist --platform $platform
if ($LASTEXITCODE) { throw "make-delta files failed ($LASTEXITCODE)" }

# One SHA256SUMS.txt for the release: these files and those of the other
# architecture of the same version already in -Dist
$files = @(Get-ReleaseFiles 'win64') + @(Get-ReleaseFiles 'winarm64') + @($sourceName)
foreach ($f in @("$name.zip", "$name-setup.exe", "vlc-redesign-$Version$($deltaInfix[$platform])-files.txt")) {
    if ($f -notin $files) { throw "Missing $f in $Dist" }
}
$sums = foreach ($f in $files) {
    '{0}  {1}' -f (Get-FileHash "$Dist\$f" -Algorithm SHA256).Hash.ToLower(), $f
}
[System.IO.File]::WriteAllText("$Dist\SHA256SUMS.txt", ($sums -join "`n") + "`n")
# (never the signature of an earlier SHA256SUMS.txt)
Remove-Item "$Dist\SHA256SUMS.txt.sig" -ErrorAction SilentlyContinue
if ($NoSumsSignature) {
    Write-Warning 'SHA256SUMS.txt is not signed: sign it before publishing (signing\release-key.ps1 sign <file>)'
} else {
    & "$PSScriptRoot\signing\release-key.ps1" sign "$Dist\SHA256SUMS.txt"
    # checked again with the key the app carries
    & "$PSScriptRoot\signing\release-key.ps1" verify "$Dist\SHA256SUMS.txt"
    if ($LASTEXITCODE) { throw 'The signature of SHA256SUMS.txt does not verify' }
}
Get-ChildItem $Dist -File | Where-Object { $_.Name -in $files -or $_.Name -in 'SHA256SUMS.txt', 'SHA256SUMS.txt.sig' } |
    Select-Object Name, @{n = 'MB'; e = { [math]::Round($_.Length / 1MB, 1) } } | Format-Table -AutoSize
