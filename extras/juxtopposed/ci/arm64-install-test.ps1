# Copyright (C) 2026 VLC authors and VideoLAN
# SPDX-License-Identifier: GPL-2.0-or-later
#
# The Windows on ARM64 installer on ARM64 Windows (the Windows build
# workflow's windows-11-arm runner):
#   1. vlc-redesign-<version>-winarm64-setup.exe installed silently (every
#      component, Live TV too);
#   2. the installed folder holds the package's files, every one of them;
#   3. arm64-smoke.ps1 on the installed copy: every binary ARM64, the plugin
#      cache made (every plugin loaded), the window, quit, a clip played to
#      its end silently (--aout=dummy), no QML warning;
#   4. screenshots (not counted, kept with the logs): the main window, then
#      About (Shift+F1);
#   5. the update from the app goes into that copy, never into a second one,
#      with no wizard on the screen: only the small update window;
#   6. the uninstaller removes the copy.
# Steps 4 types real keys into the window: CI only (-Interactive is refused
# when CI is not set), never on a PC someone uses.
#   pwsh -File arm64-install-test.ps1 -Setup <setup.exe> -Package <package> [-WorkDir <dir>]
# The exit code is the number of failed checks; the results are in
# <WorkDir>\vlc-launch-test.
param(
    [Parameter(Mandatory = $true)][string]$Setup,
    [Parameter(Mandatory = $true)][string]$Package,
    [string]$WorkDir = $env:TEMP,
    [string]$InstallDir = "$env:ProgramFiles\VLC Redesign"
)
$ErrorActionPreference = 'Stop'
$Setup = (Resolve-Path $Setup).Path
$Package = (Resolve-Path $Package).Path
$work = Join-Path $WorkDir 'vlc-launch-test'
New-Item -ItemType Directory -Force $work | Out-Null
$result = Join-Path $work 'install-result.txt'
Set-Content $result "install test of $Setup"
$failures = 0
# On GitHub: every line in the run's summary, a failure also as an error on
# the run's page (both visible without signing in; the log isn't)
function Gh-Note([string]$text) {
    if ($env:GITHUB_STEP_SUMMARY) { Add-Content $env:GITHUB_STEP_SUMMARY "- $text" }
}
function Gh-Fail([string]$title, [string]$text) {
    if ($env:GITHUB_ACTIONS) {
        $escaped = $text.Replace('%', '%25').Replace("`r", '%0D').Replace("`n", '%0A')
        Write-Host "::error title=$title::$escaped"
    }
}
function Note([string]$text) { Add-Content $result $text; Write-Host $text; Gh-Note $text }
function Fail([string]$text) { $script:failures++; Note "FAIL: $text"; Gh-Fail 'ARM64 install test' $text }

$os = [Runtime.InteropServices.RuntimeInformation]::OSArchitecture
if ("$os" -ne 'Arm64') { Fail "this is $os Windows: the ARM64 installer is for ARM64 Windows"; exit $failures }
if (-not $env:CI) { Fail 'CI only: it installs for every user and types into the window'; exit $failures }

# 1. Silent install
$log = Join-Path $work 'setup.log'
$p = Start-Process -FilePath $Setup -PassThru -Wait -ArgumentList @(
    '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', '/NOCANCEL', '/ALLUSERS',
    "/DIR=`"$InstallDir`"", "/LOG=`"$log`"")
if ($p.ExitCode -ne 0) { Fail "setup ended with exit code $($p.ExitCode) (see setup.log)"; exit $failures }
if (-not (Test-Path (Join-Path $InstallDir 'vlc.exe'))) { Fail "no vlc.exe in $InstallDir"; exit $failures }
Note "ok: installed in $InstallDir"
# (it would hide the settings each user has in %APPDATA%: 0.9.18)
function Test-NoProfile([string]$when) {
    if (Test-Path (Join-Path $InstallDir 'portable')) { Fail "a portable folder in $InstallDir after the $when" }
    else { Note "ok: no portable folder after the $when" }
}
Test-NoProfile 'install'
# (an install for every user starts vlc-cache-gen without waiting for it)
Get-Process vlc-cache-gen -ErrorAction SilentlyContinue | ForEach-Object {
    if (-not $_.WaitForExit(660 * 1000)) { Fail 'vlc-cache-gen of the installer did not end within 660 s' }
}

# 2. The same files as the package (the installer adds its uninstaller and
# the plugin cache; the Live TV add-on is a component of its own)
function Get-Files([string]$dir) {
    Get-ChildItem $dir -Recurse -File | ForEach-Object { $_.FullName.Substring($dir.Length + 1) } |
        Where-Object { $_ -notlike 'portable\*' -and $_ -notlike 'unins*' -and $_ -ne 'plugins\plugins.dat' -and $_ -notlike '*.old-*' }
}
$packaged = @(Get-Files $Package)
$installed = @(Get-Files $InstallDir)
$missing = @($packaged | Where-Object { $installed -notcontains $_ })
$extra = @($installed | Where-Object { $packaged -notcontains $_ })
if ($missing) {
    Fail "$($missing.Count) of the package's $($packaged.Count) files not installed"
    $missing | Select-Object -First 20 | ForEach-Object { Note "  $_" }
} else {
    Note "ok: the package's $($packaged.Count) files installed"
}
# (the same bytes too: the update helper takes a small update into a copy for
# everyone only when every file it leaves there is the one the release's list
# names, extras/juxtopposed/updater/vlc-redesign-update.c)
$changed = @($packaged | Where-Object { $installed -contains $_ } | Where-Object {
        (Get-FileHash -LiteralPath (Join-Path $Package $_) -Algorithm SHA256).Hash -ne
        (Get-FileHash -LiteralPath (Join-Path $InstallDir $_) -Algorithm SHA256).Hash
    })
if ($changed) {
    Fail "$($changed.Count) installed files are not the package's, byte for byte"
    $changed | Select-Object -First 20 | ForEach-Object { Note "  $_" }
} else {
    Note "ok: every installed file is the package's, byte for byte"
}
if ($extra) { Note "note: installed and not in the package: $($extra -join ', ')" }
if (Test-Path (Join-Path $InstallDir 'plugins\misc\libiptv_plugin.dll')) { Note 'ok: Live TV add-on installed' }
else { Fail 'the Live TV add-on was not installed (component "livetv")' }

# 3. The smoke test of the package, on the installed copy
& (Join-Path $PSScriptRoot 'arm64-smoke.ps1') -VlcDir $InstallDir -WorkDir $WorkDir
$failures += $LASTEXITCODE

# 4. Screenshots: the main window, About (Shift+F1, GlobalShortcuts.qml)
# Windows' own first sign-in screen ("Choose privacy settings for your
# device") covers the whole desktop of the runner: the screenshots showed it
# and never VLC. Nobody answers it there, so its host is ended first.
$firstSignIn = @(Get-Process WWAHost, UserOOBEBroker -ErrorAction SilentlyContinue)
if ($firstSignIn) {
    $names = ($firstSignIn | ForEach-Object Name | Sort-Object -Unique) -join ', '
    $firstSignIn | Stop-Process -Force -ErrorAction SilentlyContinue
    Start-Sleep 2
    Note "note: Windows' first sign-in screen closed ($names)"
}
# With that screen gone Windows opens the Start menu, over VLC's window (the screenshots of 0.6.1 showed the Start
# menu, VLC behind it). Its host is ended: Windows starts it again by itself, closed.
function Close-StartMenu {
    $menu = @(Get-Process StartMenuExperienceHost -ErrorAction SilentlyContinue)
    if ($menu) {
        $menu | Stop-Process -Force -ErrorAction SilentlyContinue
        Start-Sleep 2
    }
}
Close-StartMenu
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class Input {
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
    public static void Key(byte vk, bool up) { keybd_event(vk, 0, up ? 2u : 0u, UIntPtr.Zero); }
}
'@
function Save-Screen([string]$name) {
    $bounds = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $bitmap = New-Object System.Drawing.Bitmap $bounds.Width, $bounds.Height
    $g = [System.Drawing.Graphics]::FromImage($bitmap)
    try {
        $g.CopyFromScreen($bounds.Location, [System.Drawing.Point]::Empty, $bounds.Size)
        $bitmap.Save((Join-Path $work "$name.png"), [System.Drawing.Imaging.ImageFormat]::Png)
        Note "screenshot: $name.png"
    } catch {
        Note "note: no screenshot $name ($_)"
    } finally { $g.Dispose(); $bitmap.Dispose() }
}
$vlc = Join-Path $InstallDir 'vlc.exe'
$port = 4213
# (the interface throws an exception and catches it at its start: looked for in the log below)
$env:VLC_REDESIGN_TEST_EXCEPTIONS = '1'
$process = Start-Process -FilePath $vlc -PassThru -ArgumentList @(
    # (--rc-quiet: no console of the remote-control interface, which stood in front of VLC's window in the
    # screenshots; it is asked over its port only)
    '--no-qt-privacy-ask', '--aout=dummy', '--extraintf=rc', '--rc-quiet', "--rc-host=127.0.0.1:$port",
    '--verbose=2', '--file-logging', "--logfile=`"$(Join-Path $work 'about.log')`"")
$watch = [Diagnostics.Stopwatch]::StartNew()
while ($watch.Elapsed.TotalSeconds -lt 60 -and -not $process.HasExited -and $process.MainWindowHandle -eq [IntPtr]::Zero) {
    Start-Sleep -Milliseconds 200
    $process.Refresh()
}
if ($process.MainWindowHandle -ne [IntPtr]::Zero) {
    Start-Sleep 4
    Close-StartMenu
    # (Alt pressed and released lets this process bring the window forward)
    [Input]::Key(0x12, $false); [Input]::Key(0x12, $true)
    $null = [Input]::SetForegroundWindow($process.MainWindowHandle)
    Start-Sleep 1
    Save-Screen 'main'
    [Input]::Key(0x10, $false); [Input]::Key(0x70, $false); [Input]::Key(0x70, $true); [Input]::Key(0x10, $true)
    Start-Sleep 3
    Save-Screen 'about'
} else {
    Note 'note: no window for the screenshots'
}
try {
    $client = New-Object Net.Sockets.TcpClient('127.0.0.1', $port)
    $writer = New-Object IO.StreamWriter($client.GetStream())
    $writer.Write("quit`n"); $writer.Flush()
    Start-Sleep 1
    $client.Close()
} catch { }
if (-not $process.WaitForExit(20000)) { try { $process.Kill() } catch { } }
Remove-Item Env:VLC_REDESIGN_TEST_EXCEPTIONS -ErrorAction SilentlyContinue
$aboutLog = Join-Path $work 'about.log'
if ((Test-Path $aboutLog) -and (Select-String -Path $aboutLog -Pattern 'exceptions: a throw in the interface is caught' -SimpleMatch -Quiet)) {
    Note 'ok: an exception thrown in the interface is caught'
} else {
    Fail 'an exception thrown in the interface was not caught (about.log)'
}

# The update from the app ("Update now" of a copy installed for every user, as
# the app up to 0.9.19 starts Setup: /SILENT, no folder, no mode): into the
# same folder, no second copy for the user (what 0.9.18 and before did), and
# nothing of the wizard on the screen, only the small update window (0.9.20),
# without a frame and of the shape the design gives it (300 by 108).
# A file removed first shows that Setup really wrote there.
Add-Type @'
using System; using System.Text; using System.Runtime.InteropServices; using System.Collections.Generic;
public static class SetupWindows {
    delegate bool EnumProc(IntPtr h, IntPtr l);
    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc f, IntPtr l);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr h, StringBuilder s, int n);
    [StructLayout(LayoutKind.Sequential)] struct RECT { public int L, T, R, B; }
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out RECT r);
    [DllImport("user32.dll")] static extern bool GetClientRect(IntPtr h, out RECT r);
    // the classes of the visible top-level windows
    public static List<string> Classes() {
        var r = new List<string>();
        EnumWindows((h, l) => {
            if (IsWindowVisible(h)) { var c = new StringBuilder(256); GetClassName(h, c, 256); r.Add(c.ToString()); }
            return true;
        }, IntPtr.Zero);
        return r;
    }
    // the visible Setup form: its width and height, then those of what is inside its frame; or nothing
    public static string Box() {
        string found = null;
        EnumWindows((h, l) => {
            var c = new StringBuilder(256);
            RECT w, k;
            if (IsWindowVisible(h) && GetClassName(h, c, 256) > 0 && c.ToString() == "TSetupForm"
                && GetWindowRect(h, out w) && GetClientRect(h, out k))
                found = (w.R - w.L) + " " + (w.B - w.T) + " " + (k.R - k.L) + " " + (k.B - k.T);
            return true;
        }, IntPtr.Zero);
        return found;
    }
}
'@
$uninstallKey = 'Software\Microsoft\Windows\CurrentVersion\Uninstall\{8F3C2A61-5B7E-4D9A-9C1E-6A2F0B4D7E15}_is1'
$gone = Join-Path $InstallDir 'THANKS.txt'
Remove-Item $gone
$p = Start-Process -FilePath $Setup -PassThru -ArgumentList '/SILENT', '/SUPPRESSMSGBOXES', '/NORESTART', '/UPDATE'
$wizard = $false
$box = $null
$until = (Get-Date).AddSeconds(300)
while (-not $p.HasExited -and (Get-Date) -lt $until) {
    $classes = [SetupWindows]::Classes()
    if ($classes -contains 'TWizardForm') { $wizard = $true }
    $seen = [SetupWindows]::Box()
    if ($seen) { $box = $seen }
    Start-Sleep -Milliseconds 200
}
if (-not $p.HasExited) { Fail 'the update from the app did not end within 300 s' }
if ($wizard) { Fail 'the update from the app showed the Setup wizard' } else { Note 'ok: no Setup wizard during the update' }
if ($box) {
    $w, $h, $insideW, $insideH = $box -split ' ' | ForEach-Object { [int]$_ }
    if ($w -eq $insideW -and $h -eq $insideH -and [math]::Abs($h - $w * 0.36) -le 2) {
        Note "ok: the small update window showed, $w by $h, no frame"
    } else { Fail "the small update window is $w by $h ($insideW by $insideH inside its frame): not the shape of 300 by 108, or it has a frame" }
} else { Fail 'the update from the app showed no update window' }
if (Test-Path $gone) { Note "ok: the update went into $InstallDir" }
else { Fail "the update from the app did not go into $InstallDir" }
Test-NoProfile 'update'
if ((Test-Path "HKCU:\$uninstallKey") -or (Test-Path "$env:LOCALAPPDATA\Programs\VLC Redesign")) {
    Fail 'the update from the app installed a second copy for the user'
} else { Note 'ok: no second copy after the update' }
$again = $null
for ($i = 0; $i -lt 60 -and -not $again; $i++) {
    Start-Sleep 1
    $again = Get-Process vlc -ErrorAction SilentlyContinue | Where-Object { $_.Path -eq $vlc -and $_.MainWindowHandle -ne [IntPtr]::Zero }
}
if ($again) { Note 'ok: VLC open again after the update' } else { Fail 'VLC did not open again after the update' }
Get-Process vlc -ErrorAction SilentlyContinue | Stop-Process -Force
Get-Process vlc-cache-gen -ErrorAction SilentlyContinue | ForEach-Object { $null = $_.WaitForExit(660 * 1000) }

# 6. Uninstall
$uninstaller = Join-Path $InstallDir 'unins000.exe'
if (Test-Path $uninstaller) {
    $u = Start-Process -FilePath $uninstaller -PassThru -Wait -ArgumentList '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART'
    Start-Sleep 3
    if ($u.ExitCode -ne 0) { Fail "the uninstaller ended with exit code $($u.ExitCode)" }
    elseif (Test-Path (Join-Path $InstallDir 'vlc.exe')) { Fail 'vlc.exe is still there after the uninstaller' }
    else { Note 'ok: uninstalled' }
} else {
    Fail 'no uninstaller (unins000.exe)'
}

Note "failures: $failures"
exit $failures
