# Copyright (C) 2026 VLC authors and VideoLAN
# SPDX-License-Identifier: GPL-2.0-or-later
#
# The tests of this folder write into the folder of the copy they are given
# (a profile, the plugin cache) and, where the copy is installed for everyone,
# into its user's own settings (src/win32/profile.h). That is fine on a
# runner and on a machine made to be thrown away, never on a person's PC.
# Dot-sourced by launch-test.ps1 and arm64-smoke.ps1 (arm64-install-test.ps1
# runs on CI only and calls those).

# (the AppId of the installer: extras/juxtopposed/installer/vlc-redesign.iss)
$installedCopyKey = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{8F3C2A61-5B7E-4D9A-9C1E-6A2F0B4D7E15}_is1'

# How the copy in $dir was installed: 'everyone', 'user', 'unknown' (an
# uninstaller beside it, nothing in the registry this process reads), or ''
# for a copy that was only unpacked
function Get-InstallKind([string]$dir) {
    $dir = $dir.TrimEnd('\')
    foreach ($hive in @('HKLM:', 'everyone'), @('HKCU:', 'user')) {
        $at = (Get-ItemProperty -LiteralPath "$($hive[0])\$installedCopyKey" -ErrorAction SilentlyContinue).InstallLocation
        if ($at -and $at.TrimEnd('\') -ieq $dir) { return $hive[1] }
    }
    if (Get-ChildItem -LiteralPath $dir -Filter 'unins*.exe' -ErrorAction SilentlyContinue) { return 'unknown' }
    return ''
}

# A runner, or a machine whose owner said so (the Windows Sandbox, a test VM)
function Test-ThrowawayMachine {
    return [bool]$env:GITHUB_ACTIONS -or $env:VLC_REDESIGN_TEST_INSTALLED -eq '1'
}

# Ends the test before it wrote anything when $dir is an installed copy on a
# person's PC; returns how the copy was installed otherwise
function Stop-OnInstalledCopy([string]$dir) {
    $kind = Get-InstallKind $dir
    if ($kind -and -not (Test-ThrowawayMachine)) {
        throw "$dir is an installed copy: this test would write into it and into its user's settings. " +
              "Give it an unpacked copy, or set VLC_REDESIGN_TEST_INSTALLED=1 on a machine made to be thrown away."
    }
    return $kind
}
