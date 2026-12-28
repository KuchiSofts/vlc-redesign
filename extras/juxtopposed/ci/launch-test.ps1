# Copyright (C) 2026 VLC authors and VideoLAN
# SPDX-License-Identifier: GPL-2.0-or-later
#
# Starts a built VLC Redesign package and plays a clip with it: the interface
# must open its window, quit when asked, play a file to its end, and log no
# QML warning. Run by the Windows build workflow (a runner without a GPU or a
# sound card) and by hand:
#   powershell -ExecutionPolicy Bypass -File launch-test.ps1 -VlcDir <package>
# (an unpacked package: an installed copy on a runner or a machine made to be
# thrown away only, installed-copy.ps1)
# The results are in <WorkDir>\vlc-launch-test (logs, result.txt); the exit
# code is the number of failed checks.
param(
    [Parameter(Mandatory = $true)][string]$VlcDir,
    [string]$WorkDir = $env:TEMP
)
$ErrorActionPreference = 'Stop'
$VlcDir = (Resolve-Path $VlcDir).Path
$vlc = Join-Path $VlcDir 'vlc.exe'
# (before anything is written: an installed copy on a person's PC ends the test)
. (Join-Path $PSScriptRoot 'installed-copy.ps1')
$installed = Stop-OnInstalledCopy $VlcDir
$work = Join-Path $WorkDir 'vlc-launch-test'
New-Item -ItemType Directory -Force $work | Out-Null
# a profile of its own: never the one of the user, nor the settings of another
# copy ("standalone")
New-Item -ItemType Directory -Force (Join-Path $VlcDir 'portable') | Out-Null
Set-Content (Join-Path $VlcDir 'portable\standalone') ''
$result = Join-Path $work 'result.txt'
Set-Content $result "launch test of $vlc"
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
function Fail([string]$text) { $script:failures++; Note "FAIL: $text"; Gh-Fail 'launch test' $text }

# A clip VLC reads without a decoder: 2 s of 320 x 240 YUV 4:2:0 at 25 fps
# (Y4M), a bar moving across it
$clip = Join-Path $work 'clip.y4m'
$width = 320; $height = 240; $frames = 50
$stream = [IO.File]::Create($clip)
try {
    $header = [Text.Encoding]::ASCII.GetBytes("YUV4MPEG2 W$width H$height F25:1 Ip A1:1 C420jpeg`n")
    $stream.Write($header, 0, $header.Length)
    $mark = [Text.Encoding]::ASCII.GetBytes("FRAME`n")
    $luma = New-Object byte[] ($width * $height)
    $chroma = New-Object byte[] ($width * $height / 4)
    for ($i = 0; $i -lt $chroma.Length; $i++) { $chroma[$i] = 128 }
    for ($f = 0; $f -lt $frames; $f++) {
        $bar = [int]($f * ($width - 32) / $frames)
        for ($y = 0; $y -lt $height; $y++) {
            $row = $y * $width
            for ($x = 0; $x -lt $width; $x++) {
                $luma[$row + $x] = if ($x -ge $bar -and $x -lt $bar + 32) { 235 } else { 16 }
            }
        }
        $stream.Write($mark, 0, $mark.Length)
        $stream.Write($luma, 0, $luma.Length)
        $stream.Write($chroma, 0, $chroma.Length)
        $stream.Write($chroma, 0, $chroma.Length)
    }
} finally {
    $stream.Dispose()
}

function Start-Vlc([string]$name, [string[]]$arguments) {
    $log = Join-Path $work "$name.log"
    Remove-Item $log -ErrorAction SilentlyContinue
    $all = @('--verbose=2', '--file-logging', "--logfile=`"$log`"", '--no-qt-privacy-ask', '--aout=dummy') + $arguments
    $process = Start-Process -FilePath $vlc -ArgumentList $all -PassThru
    # (the handle kept: the exit code stays readable)
    $null = $process.Handle
    return $process
}

# What a process that does not end was doing, before it is ended: the last
# lines of its log, how its threads wait, and a small dump (the stacks of
# its threads and its modules, no memory) beside the crash dumps, which the
# workflow keeps. On CI only: a dump stays on no one's PC.
function Save-Stuck($process, [string]$name) {
    $log = Join-Path $work "$name.log"
    if (Test-Path $log) {
        Note "  the last lines of $name.log:"
        Get-Content $log -Tail 8 | ForEach-Object { Note "    $_" }
    }
    try {
        $process.Refresh()
        $waits = $process.Threads | Group-Object { "$($_.ThreadState) $(if ($_.ThreadState -eq 'Wait') { $_.WaitReason })".Trim() } |
            ForEach-Object { "$($_.Count) $($_.Name)" }
        Note "  threads: $($process.Threads.Count) ($($waits -join ', '))"
    } catch { Note "  threads: not read ($_)" }
    if (-not $env:CI) { return }
    try {
        if (-not ('Stuck.Dump' -as [type])) {
            Add-Type -Namespace Stuck -Name Dump -MemberDefinition @'
[DllImport("dbghelp.dll", SetLastError = true)]
public static extern bool MiniDumpWriteDump(IntPtr process, uint id, Microsoft.Win32.SafeHandles.SafeFileHandle file,
                                            uint type, IntPtr exception, IntPtr stream, IntPtr callback);
'@
        }
        $dumps = Join-Path $work 'dumps'
        New-Item -ItemType Directory -Force $dumps | Out-Null
        $path = Join-Path $dumps "stuck-$name.dmp"
        $file = [IO.File]::Create($path)
        try {
            # MiniDumpWithUnloadedModules | MiniDumpWithThreadInfo
            $done = [Stuck.Dump]::MiniDumpWriteDump($process.Handle, [uint32]$process.Id, $file.SafeFileHandle,
                                                    0x1020, [IntPtr]::Zero, [IntPtr]::Zero, [IntPtr]::Zero)
        } finally { $file.Dispose() }
        if ($done) { Note "  dump: dumps\stuck-$name.dmp ($([int]((Get-Item $path).Length / 1KB)) KB)" }
        else { Note "  dump: not written (error $([Runtime.InteropServices.Marshal]::GetLastWin32Error()))" }
    } catch { Note "  dump: not written ($_)" }
}

function Wait-Exit($process, [int]$seconds, [string]$what, [string]$name) {
    if (-not $process.WaitForExit($seconds * 1000)) {
        Fail "$what did not end within $seconds s"
        if ($name) { Save-Stuck $process $name }
        try { $process.Kill() } catch { }
        return
    }
    if ($process.ExitCode -ne 0) { Fail "$what ended with exit code $($process.ExitCode)" }
    else { Note "ok: $what ended (exit code 0)" }
}

# 1. The interface: its window, then quit over the rc interface. Meanwhile it
# shows a tool tip inside itself (VLC_REDESIGN_TEST_TOOLTIP, issue #282: where
# the interface is a child window of the main one, the first such tool tip
# left it deaf to the mouse; that layout is run 1a); looked for in the log below
# (--rc-quiet: asked over its port only. Without it the remote-control interface
# opens a console, and that console was the window found below: after 0.6 s in
# a start whose own window took 18 s)
$port = 4212
$env:VLC_REDESIGN_TEST_TOOLTIP = '1'
try {
    $process = Start-Vlc 'interface' @('--extraintf=rc', '--rc-quiet', "--rc-host=127.0.0.1:$port")
} finally {
    Remove-Item Env:VLC_REDESIGN_TEST_TOOLTIP -ErrorAction SilentlyContinue
}
$watch = [Diagnostics.Stopwatch]::StartNew()
$window = $false
while ($watch.Elapsed.TotalSeconds -lt 60 -and -not $process.HasExited) {
    $process.Refresh()
    if ($process.MainWindowHandle -ne [IntPtr]::Zero) { $window = $true; break }
    Start-Sleep -Milliseconds 100
}
if ($window) { Note ("ok: window after {0:N1} s" -f $watch.Elapsed.TotalSeconds) }
else { Fail 'no window within 60 s' }
# (the tool tip is shown a second after the interface loaded and looked at a
# second later. Up to 70 s from its window for the line: the minute the
# interface itself gives its loading, and ten seconds more. With 10 s from the
# console, a first start that took 18 s on a slow ARM64 machine, 12-11, was
# told to quit before its line)
$interfaceLog = Join-Path $work 'interface.log'
$watch.Restart()
while ($watch.Elapsed.TotalSeconds -lt 70 -and -not $process.HasExited) {
    if ($watch.Elapsed.TotalSeconds -ge 3 -and (Test-Path $interfaceLog) -and
        (Select-String -Path $interfaceLog -Pattern 'tool tip test:' -SimpleMatch -Quiet)) { break }
    Start-Sleep -Milliseconds 500
}
try {
    $client = New-Object Net.Sockets.TcpClient('127.0.0.1', $port)
    $writer = New-Object IO.StreamWriter($client.GetStream())
    $writer.Write("quit`n"); $writer.Flush()
    Start-Sleep 1
    $client.Close()
} catch {
    Fail "rc interface: $_"
}
Wait-Exit $process 20 'the interface' 'interface'
$toolTip = if (Test-Path $interfaceLog) { Select-String -Path $interfaceLog -Pattern 'tool tip test:' -SimpleMatch | Select-Object -Last 1 }
if (-not $toolTip) {
    Fail 'the tool tip test: its line is not in the log (interface.log)'
} elseif ($toolTip.Line -like "*shown inside the interface, the interface's window takes the mouse as before*") {
    Note 'ok: a tool tip shown inside the interface leaves it taking the mouse'
} else {
    Fail ("the tool tip test: " + ($toolTip.Line -replace '^.*tool tip test: ', ''))
}
# (the compositor's own guard took the mark off: something marked the interface)
$marked = "the interface's window was marked transparent for input"
if ((Test-Path $interfaceLog) -and (Select-String -Path $interfaceLog -Pattern $marked -SimpleMatch -Quiet)) {
    Fail "the interface: $marked (interface.log)"
}

# 1a. The same where the interface is a child window of the main one, the
# layout of macOS (issue #282): on Windows the software renderer has it
# (QT_QUICK_BACKEND=software, the platform compositor). The released 0.9.4
# fails here: the tool tip marked the interface transparent for input. Where
# this renderer shows no interface, or its line never comes, the run says so
# and counts for nothing: only a marked interface fails it.
$port = 4213
$env:VLC_REDESIGN_TEST_TOOLTIP = '1'
$env:QT_QUICK_BACKEND = 'software'
try {
    $process = Start-Vlc 'interface-child' @('--extraintf=rc', "--rc-host=127.0.0.1:$port")
} finally {
    Remove-Item Env:VLC_REDESIGN_TEST_TOOLTIP -ErrorAction SilentlyContinue
    Remove-Item Env:QT_QUICK_BACKEND -ErrorAction SilentlyContinue
}
$childLog = Join-Path $work 'interface-child.log'
$watch = [Diagnostics.Stopwatch]::StartNew()
while ($watch.Elapsed.TotalSeconds -lt 40 -and -not $process.HasExited) {
    if ($watch.Elapsed.TotalSeconds -ge 3 -and (Test-Path $childLog) -and
        (Select-String -Path $childLog -Pattern 'tool tip test:' -SimpleMatch -Quiet)) { break }
    Start-Sleep -Milliseconds 500
}
try {
    $client = New-Object Net.Sockets.TcpClient('127.0.0.1', $port)
    $writer = New-Object IO.StreamWriter($client.GetStream())
    $writer.Write("quit`n"); $writer.Flush()
    Start-Sleep 1
    $client.Close()
} catch {
    Note "  the interface as a child window: no rc interface ($_)"
}
if (-not $process.WaitForExit(20000)) {
    Note '  the interface as a child window: it did not end within 20 s, ended here'
    try { $process.Kill() } catch { }
}
$toolTip = if (Test-Path $childLog) { Select-String -Path $childLog -Pattern 'tool tip test:' -SimpleMatch | Select-Object -Last 1 }
$child = $toolTip -and $toolTip.Line -like '*(the interface is a child window)*'
if ((Test-Path $childLog) -and (Select-String -Path $childLog -Pattern $marked -SimpleMatch -Quiet)) {
    Fail "the interface as a child window: $marked (interface-child.log)"
} elseif ($toolTip -and $toolTip.Line -like "*no longer takes the mouse*") {
    Fail ("the interface as a child window, the tool tip test: " + ($toolTip.Line -replace '^.*tool tip test: ', ''))
} elseif ($toolTip -and $toolTip.Line -like "*shown inside the interface, the interface's window takes the mouse as before*") {
    Note ("ok: a tool tip shown inside the interface leaves it taking the mouse, the interface " +
          $(if ($child) { 'a child window' } else { 'NOT a child window here (another compositor)' }))
} else {
    Note '  the interface as a child window: the tool tip test gave no line (interface-child.log), not counted'
}

# 1b. The same with a graphics driver that takes long to start: closing must
# not wait for it (the interface once ended only when the driver had started:
# a close that never ended on a runner without a graphics card). A build with
# asserts simulates such a driver (VLC_REDESIGN_TEST_SLOW_WARMUP, in ms); a
# release build ignores the variable and this is one more quit.
$env:VLC_REDESIGN_TEST_SLOW_WARMUP = '30000'
try {
    $port = 4214
    # (--rc-quiet as run 1: the window waited for is VLC's, not the console, so
    # the 20 s after the quit measure the close alone, not the rest of the start)
    $process = Start-Vlc 'slow-driver' @('--extraintf=rc', '--rc-quiet', "--rc-host=127.0.0.1:$port")
    $watch = [Diagnostics.Stopwatch]::StartNew()
    while ($watch.Elapsed.TotalSeconds -lt 60 -and -not $process.HasExited) {
        $process.Refresh()
        if ($process.MainWindowHandle -ne [IntPtr]::Zero) { break }
        Start-Sleep -Milliseconds 100
    }
    Start-Sleep 3
    try {
        $client = New-Object Net.Sockets.TcpClient('127.0.0.1', $port)
        $writer = New-Object IO.StreamWriter($client.GetStream())
        $writer.Write("quit`n"); $writer.Flush()
        Start-Sleep 1
        $client.Close()
    } catch {
        Fail "rc interface (slow driver): $_"
    }
    Wait-Exit $process 20 'the interface, its graphics driver still starting,' 'slow-driver'
    $log = Join-Path $work 'slow-driver.log'
    if ((Test-Path $log) -and (Select-String -Path $log -Pattern 'warm-up did not end within' -SimpleMatch -Quiet)) {
        Note 'ok: the slow driver was let go'
    } else {
        Note 'note: no slow driver simulated (a build without asserts, or no Direct3D 11 warm-up here)'
    }
} finally {
    Remove-Item Env:VLC_REDESIGN_TEST_SLOW_WARMUP -ErrorAction SilentlyContinue
}

# 1c. Quit with the Videos page open (issue #364): its models belong to the QML
# engine alone, and were deleted after the media library they unregister
# through (a crash at quit on a Mac). The library says so in the log when one
# is left (looked for in every run, below); here the page is the start page
$ini = Join-Path $VlcDir 'portable\vlc\vlc-qt-interface.ini'
# (a copy installed for everyone keeps its settings with the user's, whatever
# this test puts in its portable folder; the test got this far with such a
# copy on a runner or a machine made to be thrown away only)
if (-not (Test-Path $ini) -and $installed) {
    $ini = Join-Path $env:APPDATA 'VLC Redesign\vlc\vlc-qt-interface.ini'
}
if (Test-Path $ini) {
    $kept = [IO.File]::ReadAllText($ini)
    $page = $kept -replace '(?m)^start-page=.*\r?\n', ''
    $page = if ($page -match '(?m)^\[redesign\]\r?$') { $page -replace '(?m)^\[redesign\]\r?$', "[redesign]`r`nstart-page=1" }
            else { $page + "`r`n[redesign]`r`nstart-page=1`r`n" }
    [IO.File]::WriteAllText($ini, $page)
    try {
        # (twice: as the PC draws it, and as a child window, which is how a Mac
        # keeps its interface and where the crash was)
        foreach ($run in 'videos', 'videos-child') {
            if ($run -eq 'videos-child') { $env:QT_QUICK_BACKEND = 'software' }
            $process = Start-Vlc $run @('--extraintf=rc', '--rc-quiet', "--rc-host=127.0.0.1:$port")
            $watch = [Diagnostics.Stopwatch]::StartNew()
            while ($watch.Elapsed.TotalSeconds -lt 60 -and -not $process.HasExited) {
                $process.Refresh()
                if ($process.MainWindowHandle -ne [IntPtr]::Zero) { break }
                Start-Sleep -Milliseconds 100
            }
            # (the page and its models, after the window)
            Start-Sleep 8
            # (the window's own picture, for a person to look at: the exit code
            # alone does not say which page had opened. Not the screen's: on the
            # ARM64 runner Windows' first-run screen covered it, and on a
            # person's PC the screen is theirs)
            if ($run -eq 'videos') {
                $picture = $null; $graphics = $null
                try {
                    Add-Type -AssemblyName System.Drawing
                    Add-Type -Namespace Shot -Name Window -MemberDefinition @'
[DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr window, out RECT area);
[DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr window, IntPtr dc, uint flags);
[DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
[StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
'@
                    # (a window that does not answer would hold PrintWindow, and
                    # the quit after it, for as long as the job may run. No
                    # Refresh() here: the window found above is the interface,
                    # a later look can give a 50 pixel helper window instead)
                    if (-not $process.Responding) { throw 'the window does not answer' }
                    # (the window's size in real pixels on a screen above 100 %)
                    [void][Shot.Window]::SetProcessDPIAware()
                    $area = New-Object 'Shot.Window+RECT'
                    if (-not [Shot.Window]::GetWindowRect($process.MainWindowHandle, [ref]$area)) { throw 'no window' }
                    $picture = New-Object Drawing.Bitmap(($area.Right - $area.Left), ($area.Bottom - $area.Top))
                    $graphics = [Drawing.Graphics]::FromImage($picture)
                    $dc = $graphics.GetHdc()
                    # (2, PW_RENDERFULLCONTENT: what Direct3D drew too)
                    try { $drawn = [Shot.Window]::PrintWindow($process.MainWindowHandle, $dc, 2) } finally { $graphics.ReleaseHdc($dc) }
                    if (-not $drawn) { throw 'the window gave no picture' }
                    $picture.Save((Join-Path $work 'videos.png'), [Drawing.Imaging.ImageFormat]::Png)
                } catch {
                    Note "note: no picture of the window with the Videos page ($($_.Exception.Message))"
                } finally {
                    if ($graphics) { $graphics.Dispose() }
                    if ($picture) { $picture.Dispose() }
                }
            }
            try {
                $client = New-Object Net.Sockets.TcpClient('127.0.0.1', $port)
                $writer = New-Object IO.StreamWriter($client.GetStream())
                $writer.Write("quit`n"); $writer.Flush()
                Start-Sleep 1
                $client.Close()
            } catch {
                Fail "rc interface (the Videos page, $run): $_"
            }
            Wait-Exit $process 20 "the interface, opened on the Videos page ($run)," $run
        }
    } finally {
        Remove-Item Env:QT_QUICK_BACKEND -ErrorAction SilentlyContinue
        [IO.File]::WriteAllText($ini, $kept)
    }
} else {
    Fail "the interface's settings are not where the test writes the start page ($ini)"
}

# 2. Playback: the clip to its end. The interface also throws an exception and
# catches it at its start (on Apple silicon none was caught: the same check
# on every platform)
$env:VLC_REDESIGN_TEST_EXCEPTIONS = '1'
try {
    $process = Start-Vlc 'playback' @('--play-and-exit', "`"$clip`"")
    Wait-Exit $process 60 'playback of the clip' 'playback'
} finally {
    Remove-Item Env:VLC_REDESIGN_TEST_EXCEPTIONS -ErrorAction SilentlyContinue
}
$log = Join-Path $work 'playback.log'
if ((Test-Path $log) -and (Select-String -Path $log -Pattern 'exceptions: a throw in the interface is caught' -SimpleMatch -Quiet)) {
    Note 'ok: an exception thrown in the interface is caught'
} else {
    Fail 'an exception thrown in the interface was not caught (playback.log)'
}
foreach ($line in 'Received first picture', 'EOF reached') {
    if ((Test-Path $log) -and (Select-String -Path $log -Pattern $line -SimpleMatch -Quiet)) { Note "ok: $line" }
    else { Fail "the clip did not play: no `"$line`" in the log" }
}

# 2a. No secret of the user leaves the app by itself: a Live TV channel that is
# not there (its login in the path; the older HTTP module tries it too), an
# address without a file name, then a file, each with a login or a token (made
# up). Neither may be in the log at its highest level, in clear or as the
# request sends the login, nor in the title of the window
# (all of its windows: the one .NET calls the main window has no title while a
# video plays)
Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices; using System.Text;
public static class WindowTitles {
    delegate bool Each(IntPtr window, IntPtr unused);
    [DllImport("user32.dll")] static extern bool EnumWindows(Each each, IntPtr unused);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window, out uint process);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr window, StringBuilder text, int size);
    public static string[] Of(int process) {
        var titles = new System.Collections.Generic.List<string>();
        EnumWindows((window, unused) => {
            uint owner; GetWindowThreadProcessId(window, out owner);
            var text = new StringBuilder(1024);
            if (owner == process && GetWindowText(window, text, text.Capacity) > 0) titles.Add(text.ToString());
            return true;
        }, IntPtr.Zero);
        return titles.ToArray();
    }
}
'@
$port = 8093
$login = 'tester:made-up-pw'
$token = 'made-up-token'
$server = Start-Process python -ArgumentList '-m', 'http.server', $port, '--bind', '127.0.0.1', '--directory', "`"$work`"" `
    -PassThru -WindowStyle Hidden
$titles = @()
try {
    for ($i = 0; $i -lt 40; $i++) {
        try { (New-Object Net.Sockets.TcpClient('127.0.0.1', $port)).Dispose(); break } catch { Start-Sleep -Milliseconds 250 }
    }
    $process = Start-Vlc 'login' @('--play-and-exit', "http://127.0.0.1:$port/live/tester/made-up-pw/1.ts",
        "http://127.0.0.1:$port/?token=$token", "http://$login@127.0.0.1:${port}?mail=a@b.example&token=$token",
        "http://$login@127.0.0.1:$port/clip.y4m?token=$token")
    $watch = [Diagnostics.Stopwatch]::StartNew()
    while (-not $process.HasExited -and $watch.Elapsed.TotalSeconds -lt 60) {
        $titles += [WindowTitles]::Of($process.Id)
        Start-Sleep -Milliseconds 100
    }
    Wait-Exit $process 5 'playback from an address with a login' 'login'
} finally {
    try { $server.Kill() } catch { }
}
$log = Join-Path $work 'login.log'
$text = if (Test-Path $log) { [IO.File]::ReadAllText($log) } else { '' }
if ($text.Contains("opening http://127.0.0.1:$port/live/*/*/1.ts") -and $text.Contains("127.0.0.1:$port/?token=*") -and
    $text.Contains("http://*@127.0.0.1:$port/clip.y4m") -and $text.Contains('Received first picture')) {
    Note 'ok: played from an address with a login, after two that cannot be played'
} else {
    Fail 'an address with a login or a token was not tried, or the last one did not play (login.log)'
}
$titles = @($titles | Sort-Object -Unique)
Note "  titles of its windows: $($titles -join ' | ')"
if (-not ($titles -like 'clip.y4m*')) { Fail 'no window was named after the file that played' }
$encoded = [Convert]::ToBase64String([Text.Encoding]::ASCII.GetBytes($login))
foreach ($secret in 'made-up-pw', $encoded, $token) {
    if ($text.Contains($secret)) { Fail "a secret is in the log: $secret (login.log)" }
    elseif (($titles -join ' ').Contains($secret)) { Fail "a secret is in the title of the window: $secret" }
    else { Note "ok: $secret is neither in the log nor in the title of the window" }
}

# 3. No QML warning in either run (a warning of a QML file names it: qrc:;
# Qt logs it as "qt generic warning" or "qt warning: (default)", errors too)
foreach ($name in 'interface', 'slow-driver', 'videos', 'playback', 'login') {
    $log = Join-Path $work "$name.log"
    if (-not (Test-Path $log)) { Fail "no log of the $name run"; continue }
    $warnings = @(Select-String -Path $log -Pattern 'qt (generic )?(warning|error|critical).*qrc:')
    if ($warnings.Count -gt 0) {
        Fail "$($warnings.Count) QML warnings in the $name run"
        $warnings | Select-Object -First 20 | ForEach-Object { Note "  $($_.Line)" }
    } else {
        Note "ok: no QML warning in the $name run"
    }
}
# (issue #364: deleted after the library, a model unregisters through an object
# that is gone; the runs as a child window too)
foreach ($name in 'interface', 'interface-child', 'slow-driver', 'videos', 'videos-child', 'playback', 'login') {
    $log = Join-Path $work "$name.log"
    # (a missing log of the other runs is counted above)
    if (-not (Test-Path $log)) { if ($name -like '*-child') { Fail "no log of the $name run" }; continue }
    $late = Select-String -Path $log -Pattern 'listeners of the media library outlive it' -SimpleMatch | Select-Object -First 1
    if ($late) { Fail "the $name run: $($late.Line -replace '^.*?: ', '')" }
    else { Note "ok: no model of the library outlives it in the $name run" }
}

# 6. The settings file is saved over an existing one: vlc_rename's replacement
# of a file that is there, with the C library of this package (msvcrt on x64,
# UCRT on ARM64). With --reset-config VLC writes the file at start. A line put
# in it must be gone after the second run, and no temporary file left beside
# it. Last, as it resets the settings of the test's copy
if (-not $installed) {
    $rc = Join-Path $VlcDir 'portable\vlcrc'
    $marked = $false
    foreach ($run in 'settings-new', 'settings-over') {
        if ($run -eq 'settings-over' -and (Test-Path $rc)) { Add-Content $rc '# launch-test line'; $marked = $true }
        $process = Start-Vlc $run @('-I', 'dummy', '--dummy-quiet', '--reset-config', 'vlc://quit')
        Wait-Exit $process 60 "VLC ($run)" $run
    }
    $text = if (Test-Path $rc) { [IO.File]::ReadAllText($rc) } else { '' }
    # (not -Filter 'vlcrc.*': that one matches the file "vlcrc" itself)
    $left = @(Get-ChildItem (Split-Path $rc) | Where-Object { $_.Name -like 'vlcrc.?*' })
    if (-not $marked) { Fail 'the first start wrote no settings file' }
    elseif ($text.Length -lt 1000) { Fail 'the settings file is missing or short after a save over it' }
    elseif ($text.Contains('# launch-test line')) { Fail 'the settings file was not replaced by the save' }
    elseif ($left.Count) { Fail "a temporary settings file was left: $($left[0].Name)" }
    else { Note "ok: the settings file is saved over an existing one ($([math]::Round($text.Length / 1KB)) KB)" }
}

Note "failures: $failures"
exit $failures
