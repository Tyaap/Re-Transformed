# Not from the original game: automated execution tests of the uncapped frame rate work.
# Runs the built game from the repository (the install is not changed, settings.xml is not touched) in a window,
# once per mode, with the self-test log on (SART_SELFTEST_*, SeApp.cpp), and checks each log:
#   - no crash, no hang (a frame over the hang limit, or the log going quiet), a clean quit on time;
#   - game speed: the clock's 60 Hz steps per second and simulated seconds per second;
#   - capped: about 60 frames a second, no render-only frames;
#   - uncapped: render-only frames happen, more frames than updates, blended re-sends when entities are tracked.
# By default each run goes straight into a single race of AI cars (SART_AUTORACE; -Race "cup,track" picks it, -Race 0 stays
# on the title screen; -Event "pp,n" or "wt,n" races a party play or World Tour event instead, and -EventList names a file
# the tracks and events are listed to, see SartTestHooks.h; -Hud makes the single race's car 0 an idle human car the AI
# takes over, so the race has the player's HUD and camera); -Seconds counts from when the race is set up, so the countdown and the start are in the checks.
# Screenshots of the window are saved for a look. -Capture "4,12" also saves bursts of -CaptureFrames consecutive frames
# from the game itself that many seconds after racing starts, and checks them with analyse_frames.ps1 (contact sheets,
# differences and a stutter map in <mode>\capture\burst_N). Results: build\tests\game\report.txt. Exit code 0 when all pass.
param(
    [string]$GameDir = "C:\Program Files (x86)\Steam\steamapps\common\Sonic & All-Stars Racing Transformed",
    [string]$Exe = "",
    [int]$Seconds = 30,
    [string]$Modes = "capped,uncapped,uncapped144",
    [string]$Window = "640x360",
    [int]$WarmUp = 3,
    [int]$HangSeconds = 10,
    [int]$ShutdownSeconds = 45,
    [int]$ShotEvery = 0,  # seconds between screenshots (0: none; desktop captures of the game window come out blank and can upset tick pacing)
    [string]$Race = "1",
    [string]$Event = "",
    [string]$EventList = "",
    [string]$Capture = "",
    [string]$Car0 = "",  # car 0's character by name (SART_CAR0), e.g. "winter"
    [int]$CaptureFrames = 48,
    [string]$CarsCheck = "judge",  # "show": the cars check is shown, not judged (events whose idle human car the AI cannot take over)
    [switch]$WithIntro,
    [switch]$Hud
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$racing = $Race -ne "0"
if ($Exe -eq "" -and $env:SART_TEST_EXE) { $Exe = $env:SART_TEST_EXE }
if ($Exe -eq "") { $Exe = Join-Path $root "build\PcDx9\Release\ASN_App_PcDx9_Final.exe" }
$outRoot = Join-Path $root "build\tests\game"
New-Item -ItemType Directory -Force $outRoot | Out-Null
if (-not (Test-Path $Exe)) { Write-Host "missing $Exe (run build.bat Release)"; exit 2 }
Write-Host "game: $Exe"
if (-not (Test-Path $GameDir)) { Write-Host "missing game folder $GameDir (pass -GameDir)"; exit 2 }

Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class SartWin {
    [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left, Top, Right, Bottom; }
    [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT rect);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool IsHungAppWindow(IntPtr hWnd);
    [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
}
"@
# window rectangles in real pixels, so the screenshots cover the window when the desktop is scaled
[SartWin]::SetProcessDPIAware() | Out-Null

# mode name -> environment
$modeTable = @{
    "capped"      = @{ SART_UNCAPPED = "0"; SART_VSYNC = "0"; SART_SIMRATE = "60" }
    "uncapped"    = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "0"; SART_VSYNC = "0"; SART_SIMRATE = "60" }
    "uncapped144" = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "144"; SART_VSYNC = "0"; SART_SIMRATE = "60" }
    "uncapped240" = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "240"; SART_VSYNC = "0"; SART_SIMRATE = "60" }
    "uncapped30"  = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "30"; SART_VSYNC = "0"; SART_SIMRATE = "60" }
    # burst mode: a tick waits for the next frame to start (SART_PACED=0), for comparison with paced ticks
    "burst"       = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "0"; SART_VSYNC = "0"; SART_SIMRATE = "60"; SART_PACED = "0" }
    "burst144"    = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "144"; SART_VSYNC = "0"; SART_SIMRATE = "60"; SART_PACED = "0" }
    "burst240"    = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "240"; SART_VSYNC = "0"; SART_SIMRATE = "60"; SART_PACED = "0" }
    # blending off: must fail the frame capture's stutter check (a test of the test)
    "noblend144"  = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "144"; SART_VSYNC = "0"; SART_SIMRATE = "60"; SART_NOBLEND = "1" }
    "noparticleblend144" = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "144"; SART_VSYNC = "0"; SART_SIMRATE = "60"; SART_NOPARTICLEBLEND = "1" }
    # the first car respotted 6 m back at 6 s and 10 s of racing, a burst captured across each respot
    "respot144"   = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "144"; SART_VSYNC = "0"; SART_SIMRATE = "60"; SART_RESPOT = "6,10"; SART_CAPTURE = "5.85,9.85" }
    # Plan A's loop (one update with all its steps; SART_TICKGROUPS=0), for comparison with the tick groups at 60
    "planA"       = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "0"; SART_VSYNC = "0"; SART_SIMRATE = "60"; SART_TICKGROUPS = "0" }
    "planA144"    = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "144"; SART_VSYNC = "0"; SART_SIMRATE = "60"; SART_TICKGROUPS = "0" }
    # the shipped defaults (no SART_SIMRATE: 240 Hz, frames on their own timeline, the settings file's maxfps)
    "default"     = @{ SART_VSYNC = "0" }
    # the settings file alone (SART_SETTINGS names one; nothing overridden)
    "file"        = @{}
    # the fast group at 240 Hz (SART_SIMRATE)
    "sim240"      = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "0"; SART_VSYNC = "0"; SART_SIMRATE = "240" }
    "sim240_144"  = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "144"; SART_VSYNC = "0"; SART_SIMRATE = "240" }
    "sim240nopose" = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "0"; SART_VSYNC = "0"; SART_SIMRATE = "240"; SART_NOPOSEBLEND = "1" }
    "sim120"      = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "0"; SART_VSYNC = "0"; SART_SIMRATE = "120" }
    "respotburst144" = @{ SART_UNCAPPED = "1"; SART_FRAMECAP = "144"; SART_VSYNC = "0"; SART_SIMRATE = "60"; SART_PACED = "0"; SART_RESPOT = "6,10"; SART_CAPTURE = "5.85,9.85" }
}

function Save-Shot($process, $path) {
    $process.Refresh()
    $handle = $process.MainWindowHandle
    if ($handle -eq [IntPtr]::Zero) { return }
    $rect = New-Object SartWin+RECT
    if (-not [SartWin]::GetWindowRect($handle, [ref]$rect)) { return }
    $width = $rect.Right - $rect.Left; $height = $rect.Bottom - $rect.Top
    if ($width -le 0 -or $height -le 0) { return }
    $bitmap = New-Object System.Drawing.Bitmap $width, $height
    $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
    $graphics.CopyFromScreen($rect.Left, $rect.Top, 0, 0, $bitmap.Size)
    $bitmap.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
    $graphics.Dispose(); $bitmap.Dispose()
}

# the log while the game may still hold it open
function Read-Shared($path) {
    if (-not (Test-Path $path)) { return "" }
    try { $stream = [System.IO.File]::Open($path, [System.IO.FileMode]::Open, [System.IO.FileAccess]::Read, [System.IO.FileShare]::ReadWrite) }
    catch { return "" }
    try { $reader = New-Object System.IO.StreamReader($stream); return $reader.ReadToEnd() } finally { $stream.Dispose() }
}

function Read-Log($path) {
    $lines = (Read-Shared $path) -split "`r?`n" | Where-Object { $_ -notmatch "^#" -and $_ -notmatch "^time," -and $_.Trim() -ne "" }
    $rows = @()
    foreach ($line in $lines) {
        $f = $line.Split(",")
        if ($f.Count -lt 10) { continue }
        $rows += [pscustomobject]@{
            Time = [double]$f[0]; Frames = [int]$f[1]; RenderOnly = [int]$f[2]; Updates = [int]$f[3]; Steps = [int]$f[4]
            SimTime = [double]$f[5]; MaxFrameMs = [double]$f[6]; BlendSends = [int]$f[7]; Tracked = [int]$f[8]; Race = [int]$f[9]
        }
    }
    return $rows
}

$report = New-Object System.Collections.Generic.List[string]
$allPass = $true
function Result($mode, $name, $ok, $detail) {
    $script:report.Add(("{0,-12} {1,-5} {2,-22} {3}" -f $mode, ($(if ($ok) { "PASS" } else { "FAIL" })), $name, $detail))
    if (-not $ok) { $script:allPass = $false }
}

foreach ($mode in $Modes.Split(",")) {
    $mode = $mode.Trim()
    if (-not $modeTable.ContainsKey($mode)) { Write-Host "unknown mode $mode"; exit 2 }
    $dir = Join-Path $outRoot $mode
    if (Test-Path $dir) { Remove-Item -Recurse -Force $dir }
    New-Item -ItemType Directory -Force $dir | Out-Null
    $logPath = Join-Path $dir "selftest.csv"
    Write-Host "== $mode ($Seconds s)"

    # the game's console output to files; the settings through the environment (Start-Process inherits it)
    $names = @("SART_UNCAPPED", "SART_FRAMECAP", "SART_VSYNC", "SART_WINDOWED", "SART_SELFTEST_LOG", "SART_SELFTEST_SECONDS", "SART_SKIPINTRO", "SART_AUTORACE", "SART_SELFTEST_RACE", "SART_CAPTURE", "SART_CAPTURE_FRAMES", "SART_CAPTURE_DIR", "SART_NOBLEND", "SART_NOPARTICLEBLEND", "SART_RESPOT", "SART_FRAMETIME_LOG", "SART_PACED", "SART_TICKGROUPS", "SART_SIMRATE", "SART_NOPOSEBLEND", "SART_AUTOEVENT", "SART_EVENTLIST", "SART_AUTOHUD", "SART_CAR0")
    $saved = @{}
    foreach ($name in $names) { $saved[$name] = [Environment]::GetEnvironmentVariable($name, "Process"); [Environment]::SetEnvironmentVariable($name, $null, "Process") }
    foreach ($entry in $modeTable[$mode].GetEnumerator()) { [Environment]::SetEnvironmentVariable($entry.Key, $entry.Value, "Process") }
    [Environment]::SetEnvironmentVariable("SART_WINDOWED", $Window, "Process")
    [Environment]::SetEnvironmentVariable("SART_SELFTEST_LOG", $logPath, "Process")
    [Environment]::SetEnvironmentVariable("SART_SELFTEST_SECONDS", "$Seconds", "Process")
    # per-frame CPU and GPU times (SlFrameProfile.h), and the managers' costs in the log
    [Environment]::SetEnvironmentVariable("SART_FRAMETIME_LOG", (Join-Path $dir "frametimes.csv"), "Process")
    if (-not $WithIntro) { [Environment]::SetEnvironmentVariable("SART_SKIPINTRO", "1", "Process") }
    if ($racing) {
        [Environment]::SetEnvironmentVariable("SART_AUTORACE", $Race, "Process")
        [Environment]::SetEnvironmentVariable("SART_SELFTEST_RACE", "1", "Process")
        if ($Event -ne "") { [Environment]::SetEnvironmentVariable("SART_AUTOEVENT", $Event, "Process") }
        if ($EventList -ne "") { [Environment]::SetEnvironmentVariable("SART_EVENTLIST", $EventList, "Process") }
        if ($Hud) { [Environment]::SetEnvironmentVariable("SART_AUTOHUD", "1", "Process") }
        if ($Car0 -ne "") { [Environment]::SetEnvironmentVariable("SART_CAR0", $Car0, "Process") }
    }
    # a mode can choose its own capture times (respot144)
    $modeCapture = $(if ($modeTable[$mode].SART_CAPTURE) { $modeTable[$mode].SART_CAPTURE } else { $Capture })
    if ($modeCapture -ne "") {
        [Environment]::SetEnvironmentVariable("SART_CAPTURE", $modeCapture, "Process")
        [Environment]::SetEnvironmentVariable("SART_CAPTURE_FRAMES", "$CaptureFrames", "Process")
        [Environment]::SetEnvironmentVariable("SART_CAPTURE_DIR", (Join-Path $dir "capture"), "Process")
    }
    # a build outside the game folder needs steam_api.dll beside it: a copy of the exe started from its own folder
    # (the game's restart path) otherwise leaves a loader error dialog on the desktop that takes the game's focus
    $exeDir = Split-Path -Parent $Exe
    $steamDll = Join-Path $GameDir "steam_api.dll"
    if ((Test-Path $steamDll) -and -not (Test-Path (Join-Path $exeDir "steam_api.dll"))) { Copy-Item $steamDll $exeDir }
    try {
        $process = Start-Process -FilePath $Exe -WorkingDirectory $GameDir -PassThru -WindowStyle Normal `
            -RedirectStandardOutput (Join-Path $dir "stdout.txt") -RedirectStandardError (Join-Path $dir "stderr.txt")
        $null = $process.Handle   # held so the exit code and time can be read later
    } finally {
        foreach ($name in $names) { [Environment]::SetEnvironmentVariable($name, $saved[$name], "Process") }
    }
    $started = Get-Date
    $hang = $null
    $quitAt = $null
    $nextShot = $(if ($racing) { 1.0e9 } else { $WarmUp })   # racing: from the race start
    $raceAt = $null
    $shot = 0
    $focused = $false
    while (-not $process.HasExited) {
        Start-Sleep -Milliseconds 500
        $elapsed = ((Get-Date) - $started).TotalSeconds
        if (-not $focused) {
            $process.Refresh()
            if ($process.MainWindowHandle -ne [IntPtr]::Zero) { [SartWin]::SetForegroundWindow($process.MainWindowHandle) | Out-Null; $focused = $true }
        }
        if ((Test-Path $logPath)) {
            $live = Read-Shared $logPath
            if ($quitAt -eq $null -and $live -match "# quit") { $quitAt = $elapsed }
            if ($racing -and $raceAt -eq $null -and $live -match "# race 1") { $raceAt = $elapsed; $nextShot = $elapsed + 2 }
            $quiet = ((Get-Date) - (Get-Item $logPath).LastWriteTime).TotalSeconds
            if ($quitAt -eq $null -and $quiet -gt $HangSeconds) { $hang = "log quiet for $([int]$quiet) s at $([int]$elapsed) s"; break }
            if ($quitAt -ne $null -and $elapsed - $quitAt -gt $ShutdownSeconds) { $hang = "still running $([int]($elapsed - $quitAt)) s after quitting"; break }
        } elseif ($elapsed -gt 60) { $hang = "no log after 60 s"; break }
        if ($elapsed -gt $Seconds + 130 + $ShutdownSeconds) { $hang = "still running $([int]$elapsed) s after start"; break }
        if ($ShotEvery -gt 0 -and $elapsed -ge $nextShot -and $quitAt -eq $null) {
            try { Save-Shot $process (Join-Path $dir ("shot_{0:D2}.png" -f $shot)) } catch { }
            $shot++; $nextShot += $ShotEvery
        }
    }
    if ($hang -ne $null) {
        try { Save-Shot $process (Join-Path $dir "hang.png") } catch { }
        try { $process.Kill() } catch { }
        $process.WaitForExit(10000) | Out-Null
    }
    $exitCode = $(if ($process.HasExited) { $process.ExitCode } else { "running" })

    $text = Read-Shared $logPath
    $rows = Read-Log $logPath
    Result $mode "no hang" ($hang -eq $null) $(if ($hang) { $hang } else { "" })
    $shutdown = $(if ($quitAt -ne $null -and $process.HasExited) { "{0:F0} s to exit" -f (($process.ExitTime - $started).TotalSeconds - $quitAt) } else { "" })
    # the game ends through SeAppPlatform::Exit, which calls abort() as the original does: exit code 3 is a normal quit
    Result $mode "clean quit" (($text -match "# quit") -and $hang -eq $null -and ("$exitCode" -eq "3" -or "$exitCode" -eq "0")) "exit code $exitCode $shutdown"
    $crash = [regex]::Match($text, "(?ms)^# crash.*?(?=^[^#]|\z)")
    if ($crash.Success) { $report.Add($crash.Value.TrimEnd()) }
    if ($rows.Count -lt 5) { Result $mode "log" $false "only $($rows.Count) lines"; continue }

    $from = 0.0
    if ($racing) {
        $setUp = [regex]::Match($text, "# race 1 ([0-9.]+)"); $clock = [regex]::Match($text, "# race 2 ([0-9.]+)")
        $reached = $clock.Success
        $detail = $(if ($reached) { "set up at {0:F1} s, racing at {1:F1} s" -f $(if ($setUp.Success) { [double]$setUp.Groups[1].Value } else { 0 }), [double]$clock.Groups[1].Value } else { "no race within 120 s" })
        Result $mode "race reached" $reached $detail
        if (-not $reached) { $report.Add(""); continue }
        $from = $(if ($setUp.Success) { [double]$setUp.Groups[1].Value } else { [double]$clock.Groups[1].Value })
        if ($modeTable[$mode].SART_RESPOT) {
            # every respot snapped the racer's nodes and its window's camera ("# respot time respots nodes cameras")
            $wanted = $modeTable[$mode].SART_RESPOT.Split(",").Count
            $last = [regex]::Matches($text, "# respot ([0-9.]+) ([0-9]+) ([0-9]+) ([0-9]+)") | Select-Object -Last 1
            $ok = $last -ne $null -and [int]$last.Groups[2].Value -ge $wanted -and [int]$last.Groups[3].Value -gt 0 -and [int]$last.Groups[4].Value -ge $wanted
            Result $mode "respots snapped" $ok $(if ($last -ne $null) { "{0} respots, {1} nodes and {2} cameras snapped" -f $last.Groups[2].Value, $last.Groups[3].Value, $last.Groups[4].Value } else { "no respot logged" })
        }
    }
    $steady = @($rows | Where-Object { $_.Time -ge $from + $WarmUp })
    if ($steady.Count -lt 3) { $steady = $rows }
    $span = $steady[-1].Time - $steady[0].Time + 1.0
    $frames = ($steady | Measure-Object Frames -Sum).Sum
    $renderOnly = ($steady | Measure-Object RenderOnly -Sum).Sum
    $updates = ($steady | Measure-Object Updates -Sum).Sum
    $steps = ($steady | Measure-Object Steps -Sum).Sum
    $simTime = ($steady | Measure-Object SimTime -Sum).Sum
    $sends = ($steady | Measure-Object BlendSends -Sum).Sum
    $tracked = ($steady | Measure-Object Tracked -Maximum).Maximum
    $worst = ($rows | Measure-Object MaxFrameMs -Maximum).Maximum
    $worstSteady = ($steady | Measure-Object MaxFrameMs -Maximum).Maximum
    $fps = $frames / $span; $ups = $updates / $span; $sps = $steps / $span; $speed = $simTime / $span

    Result $mode "game speed (steps/s)" ([math]::Abs($sps - 60.0) -le 0.75) ("{0:F2} steps/s" -f $sps)
    Result $mode "game speed (sim s/s)" ([math]::Abs($speed - 1.0) -le 0.0125) ("{0:F4}" -f $speed)
    $label = $(if ($racing) { "in the race" } else { "after warm-up" })
    Result $mode "longest frame" ($worst -lt 5000) ("{0:F0} ms overall, {1:F0} ms {2}" -f $worst, $worstSteady, $label)
    if ($modeTable[$mode].SART_UNCAPPED -eq "0") {
        # the original limiter sleeps in system timer steps, so without vsync it settles near 55 fps; one update a frame
        Result $mode "one update a frame" ($updates -eq $frames -and $fps -ge 45.0 -and $fps -le 61.0) ("{0:F1} fps, {1:F1} updates/s" -f $fps, $ups)
        Result $mode "no render-only" ($renderOnly -eq 0) "$renderOnly render-only frames"
        Result $mode "no blending" ($sends -eq 0) "$sends blended sends"
    } else {
        $cap = [int]$modeTable[$mode].SART_FRAMECAP
        if ($cap -gt 60) {
            # held under the cap, and above the capped game's rate (a race may not reach the cap on every machine)
            Result $mode "frame rate" ($fps -gt 66.0 -and $fps -le $cap * 1.03) ("{0:F1} fps (cap {1}), {2:F1} updates/s" -f $fps, $cap, $ups)
        } elseif ($cap -eq 0) {
            Result $mode "frame rate" ($fps -gt 66.0) ("{0:F1} fps (no cap), {1:F1} updates/s" -f $fps, $ups)
        } else {
            Result $mode "frame rate" ($fps -ge 0.9 * $cap) ("{0:F1} fps (cap {1}), {2:F1} updates/s" -f $fps, $cap, $ups)
        }
        if ($cap -eq 0 -or $cap -gt 60) {
            Result $mode "render-only frames" ($renderOnly -gt 0) ("{0} ({1:P0} of frames)" -f $renderOnly, ($renderOnly / [math]::Max(1, $frames)))
            Result $mode "updates at 60 Hz" ([math]::Abs($ups - 60.0) -le 1.5) ("{0:F2} updates/s" -f $ups)
            Result $mode "blending" ($tracked -eq 0 -or $sends -gt 0) ("{0} sends, up to {1} entities tracked" -f $sends, $tracked)
        }
    }
    # where the frame time goes ("# timing" lines, one a second; averages weighted by frames), for information
    $timing = @([regex]::Matches($text, "# timing ([0-9.]+) ([0-9]+)((?: [a-z]+ -?[0-9.]+/-?[0-9.]+){12})") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($timing.Count -gt 0) {
        $sum = @{}; $max = @{}; $count = @{}; $order = @()
        foreach ($m in $timing) {
            $n = [int]$m.Groups[2].Value
            $parts = $m.Groups[3].Value.Trim().Split(" ")
            for ($i = 0; $i -lt $parts.Count; $i += 2) {
                $name = $parts[$i]; $pair = $parts[$i + 1].Split("/"); $avg = [double]$pair[0]; $top = [double]$pair[1]
                if ($order -notcontains $name) { $order += $name; $sum[$name] = 0.0; $max[$name] = 0.0; $count[$name] = 0 }
                if ($avg -ge 0) { $sum[$name] += $avg * $n; $count[$name] += $n; if ($top -gt $max[$name]) { $max[$name] = $top } }
            }
        }
        $avgOf = @{}; foreach ($name in $order) { $avgOf[$name] = $(if ($count[$name] -gt 0) { $sum[$name] / $count[$name] } else { -1 }) }
        $text1 = ($order | ForEach-Object { "{0} {1:F2} ({2:F1})" -f $_, $avgOf[$_], $max[$_] }) -join ", "
        $perUpdate = $(if ($updates -gt 0) { $avgOf["update"] * $frames / $updates } else { 0 })
        # what holds the frame rate: the frame cap when the render thread waits in it; when the game thread waits for the
        # hand-over, the GPU if frames queue for it (gpuqueue 2 or more), else the render thread
        $limit = $(if ($avgOf["limit"] -gt 1.0) { "the frame cap" }
            elseif ($avgOf["sync"] -lt 1.0) { "the game thread" }
            elseif ($avgOf["gpuqueue"] -ge 1.5) { "the GPU (frames queue for it)" }
            else { "the render thread" })
        Result $mode "timing (ms a frame)" $true ("{0}; update {1:F2} ms an update; held by {2}" -f $text1, $perUpdate, $limit)
    }
    # how late ticks start after falling due ("# pacing time ticks onTime averageMs maxMs", one a second): paced ticks
    # should start within 1 ms (99% of them); burst mode is shown for comparison
    $pacing = @([regex]::Matches($text, "# pacing ([0-9.]+) ([0-9]+) ([0-9]+) ([0-9.]+) ([0-9.]+)") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($pacing.Count -gt 0) {
        # render-bound seconds ("# timing t frames main avg/max ... render avg/max ... gpu avg/max"): a frame took longer
        # than a 60 Hz tick to render on the CPU or the GPU, or three quarters of one on average, or the main loop took
        # 90% of a tick per frame. The 60 Hz tick's frame cannot keep up, so the next tick waits for it (the documented
        # limit; the steps are unchanged, only when they run). They are the hitches plan C's target leaves out; the share
        # over every tick is shown too.
        $gpuBound = @{}
        foreach ($m in [regex]::Matches($text, "(?m)^# timing ([0-9.]+) \d+ main ([0-9.]+)/.*? render ([0-9.]+)/([0-9.]+) .*? gpu ([0-9.]+)/([0-9.]+)")) {
            $v = @(2..6 | ForEach-Object { [double]$m.Groups[$_].Value })
            if ($v[0] -gt 15 -or $v[1] -gt 12.5 -or $v[2] -gt 16.7 -or $v[3] -gt 12.5 -or $v[4] -gt 16.7) { $gpuBound[[string][math]::Floor([double]$m.Groups[1].Value)] = 1 }
        }
        $ticks = 0; $onTime = 0; $lateSum = 0.0; $lateMax = 0.0; $allTicks = 0; $allOnTime = 0; $left = 0
        foreach ($m in $pacing) {
            $n = [int]$m.Groups[2].Value; $allTicks += $n; $allOnTime += [int]$m.Groups[3].Value
            if ($gpuBound.ContainsKey([string][math]::Floor([double]$m.Groups[1].Value))) { $left++; continue }
            $ticks += $n; $onTime += [int]$m.Groups[3].Value
            $lateSum += [double]$m.Groups[4].Value * $n; $lateMax = [math]::Max($lateMax, [double]$m.Groups[5].Value)
        }
        $paced = $text -match "# paced=1"
        $share = $onTime / [math]::Max(1, $ticks)
        $detail = "{0:P1} of {1} ticks within 1 ms of due, {2:F2} ms late on average, {3:F1} at most ({4}); {5} render-bound s left out (all ticks: {6:P1})" -f $share, $ticks, ($lateSum / [math]::Max(1, $ticks)), $lateMax, $(if ($paced) { "paced" } else { "burst" }), $left, ($allOnTime / [math]::Max(1, $allTicks))
        Result $mode "tick pacing" ((-not $paced) -or $share -ge 0.99) $detail
    }
    # GPU isolation ("# fast ... <ring waits> <ring wait ms>", fields 11-12): the game thread waiting on a full render
    # command ring, i.e. a render thread stall reaching the ticks; shown, and a failure past 1 ms a second on average
    $ring = @([regex]::Matches($text, "(?m)^# fast ([0-9.]+)(?: [0-9a-f]+){9} ([0-9]+) ([0-9.]+)(?: |\r?$)") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($ring.Count -gt 0) {
        $waits = 0; $waitMs = 0.0
        foreach ($m in $ring) { $waits += [int]$m.Groups[2].Value; $waitMs += [double]$m.Groups[3].Value }
        Result $mode "render ring waits" ($waitMs / $ring.Count -le 1.0) ("{0} waits, {1:F1} ms over {2} s" -f $waits, $waitMs, $ring.Count)
    }
    # the HUD at the frame's time ("# hud <time> <moved> <turned> <scaled> <animated>", once a second, summed over the
    # frames): with -Hud the racing HUD's markers (name tags, reticles) must have been moved; the rest is shown
    $hudLines = @([regex]::Matches($text, "(?m)^# hud ([0-9.]+) ([0-9]+) ([0-9]+) ([0-9]+) ([0-9]+)") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($hudLines.Count -gt 0) {
        $sum = @(0, 0, 0, 0)
        foreach ($m in $hudLines) { for ($i = 0; $i -lt 4; $i++) { $sum[$i] += [int]$m.Groups[$i + 2].Value } }
        $detail = "markers moved {0}, turned {1}, scaled {2}; animations shown {3} (object frames over {4} s)" -f $sum[0], $sum[1], $sum[2], $sum[3], $hudLines.Count
        if ($Hud -and $racing) { Result $mode "HUD at frame time" ($sum[0] -gt 0) $detail } else { $report.Add("    HUD at frame time: " + $detail) }
    }
    # the water's waves at the frame's time ("# water <time> <views> <shifted>", once a second): water drawn while
    # racing must have been moved back to the frame's time some of the time (a frame exactly on a step is not)
    $waterLines = @([regex]::Matches($text, "(?m)^# water ([0-9.]+) ([0-9]+) ([0-9]+)") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($waterLines.Count -gt 0) {
        $views = 0; $shifted = 0
        foreach ($m in $waterLines) { $views += [int]$m.Groups[2].Value; $shifted += [int]$m.Groups[3].Value }
        $detail = "{0} of {1} water views moved to the frame's time over {2} s" -f $shifted, $views, $waterLines.Count
        if ($racing -and $views -gt 0) { Result $mode "water at frame time" ($shifted -gt 0) $detail } else { $report.Add("    water at frame time: " + $detail) }
    }
    # entity colour fades at the frame's time and particle references blended ("# fades <time> <sends> <references>",
    # once a second): shown (a race need not have them)
    $fadeLines = @([regex]::Matches($text, "(?m)^# fades ([0-9.]+) ([0-9]+)(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($fadeLines.Count -gt 0) {
        $sends = 0; $busy = 0; $refs = 0; $vis = 0; $racerFrames = 0; $skidTips = 0; $fillFrames = 0; $lightFrames = 0; $splashFrames = 0; $vehicleFrames = 0; $mapFrames = 0; $camSpans = 0
        foreach ($m in $fadeLines) { $n = [int]$m.Groups[2].Value; $sends += $n; if ($n -gt 0) { $busy++ }; if ($m.Groups[3].Success) { $refs += [int]$m.Groups[3].Value }; if ($m.Groups[4].Success) { $vis += [int]$m.Groups[4].Value }; if ($m.Groups[5].Success) { $racerFrames += [int]$m.Groups[5].Value }; if ($m.Groups[6].Success) { $skidTips += [int]$m.Groups[6].Value }; if ($m.Groups[7].Success) { $fillFrames += [int]$m.Groups[7].Value }; if ($m.Groups[8].Success) { $lightFrames += [int]$m.Groups[8].Value }; if ($m.Groups[9].Success) { $splashFrames += [int]$m.Groups[9].Value }; if ($m.Groups[10].Success) { $vehicleFrames += [int]$m.Groups[10].Value }; if ($m.Groups[11].Success) { $mapFrames += [int]$m.Groups[11].Value }; if ($m.Groups[12].Success) { $camSpans += [int]$m.Groups[12].Value } }
        $report.Add(("    colour fades at frame time: {0} blended sends, in {1} of {2} s; particle references blended: {3}; visibility fades blended: {4}; track racer positions at frame time: {5} frames; skid mark tips: {6}; water fill at frame time: {7} quads; light-set blends at frame time: {8}; screen splashes and portals at frame time: {9}; vehicle lights and tank tracks at frame time: {10}; mini maps at frame time: {11}; cameras over a 60 Hz tick: {12}" -f $sends, $busy, $fadeLines.Count, $refs, $vis, $racerFrames, $skidTips, $fillFrames, $lightFrames, $splashFrames, $vehicleFrames, $mapFrames, $camSpans))
    }
    # every object of the level files registered: a class whose size differs from the file's ("class size mismatch",
    # SeRTTI.cpp) is refused, and its nodes never join the graph (the NiGHTS portals went missing so)
    $stdoutPath = Join-Path $dir "stdout.txt"
    $stdoutText = if (Test-Path $stdoutPath) { Read-Shared $stdoutPath } else { "" }
    $sizeMismatches = @([regex]::Matches($stdoutText, "class size mismatch: ([A-Za-z0-9_]+) is ([0-9]+) bytes, the file's object ([0-9]+)"))
    $sizeDetail = if ($sizeMismatches.Count -eq 0) { "no level file object refused" } else { "refused: " + ((@($sizeMismatches | ForEach-Object { "{0} ({1} bytes, file {2})" -f $_.Groups[1].Value, $_.Groups[2].Value, $_.Groups[3].Value }) | Select-Object -Unique) -join ", ") }
    Result $mode "class sizes" ($sizeMismatches.Count -eq 0) $sizeDetail
    # the cars race ("# feel time racingSecond i:speed,distance,laps,position,lastLap ...", once a racing second): after
    # 5 racing seconds at least half the cars are moving (the race distance gained is shown)
    $feel = @([regex]::Matches($text, "(?m)^# feel ([0-9.]+) ([0-9]+)((?: [0-9]+:-?[0-9.]+,-?[0-9.]+,-?[0-9]+,-?[0-9]+,-?[0-9.]+)+)"))
    if ($racing -and $feel.Count -ge 6) {
        $parse = { param($m) @($m.Groups[3].Value.Trim().Split(" ") | ForEach-Object { $f = $_.Split(":")[1].Split(","); @{ Speed = [double]$f[0]; Dist = [double]$f[1] } }) }
        $first = & $parse $feel[0]; $last = & $parse $feel[$feel.Count - 1]
        $moving = @($last | Where-Object { $_.Speed -gt 5 }).Count
        $gained = 0; for ($i = 0; $i -lt [math]::Min($first.Count, $last.Count); $i++) { if ($last[$i].Dist -gt $first[$i].Dist + 20) { $gained++ } }
        $ok = ($last.Count -gt 0 -and $moving * 2 -ge $last.Count) -or $CarsCheck -eq "show"  # (arena modes keep no race distance: shown only)
        Result $mode "cars racing" $ok ($(if ($CarsCheck -eq "show") { "shown only: " } else { "" }) + "{0} of {1} cars moving after {2} racing s, {3} gained distance" -f $moving, $last.Count, $feel[$feel.Count - 1].Groups[2].Value, $gained)
    } elseif ($racing -and $CarsCheck -ne "show") {
        Result $mode "cars racing" $false ("only {0} racing seconds logged" -f $feel.Count)
    }
    $profile = @([regex]::Matches($text, "(?m)^# profile ([a-z]+) ([0-9.]+) ([0-9.]+) ([0-9]+) (.+)$") | Select-Object -First 12)
    if ($profile.Count -gt 0) {
        $report.Add("    costliest managers (ms an update, render per frame): " + (($profile | ForEach-Object { "{0} {1} {2}" -f $_.Groups[5].Value.Trim(), $_.Groups[1].Value, $_.Groups[2].Value }) -join "; "))
    }
    if ($modeCapture -ne "") {
        $bursts = @(Get-ChildItem -Directory (Join-Path $dir "capture") -ErrorAction SilentlyContinue | Sort-Object Name)
        Result $mode "captures" ($bursts.Count -eq $modeCapture.Split(",").Count) ("{0} of {1} bursts" -f $bursts.Count, $modeCapture.Split(",").Count)
        $flickerSeen = $false
        foreach ($burst in $bursts) {
            try {
                $a = & (Join-Path $PSScriptRoot "analyse_frames.ps1") -Folder $burst.FullName
                $uncappedMode = $modeTable[$mode].SART_UNCAPPED -ne "0"
                if ($modeTable[$mode].SART_NOBLEND -eq "1") {
                    # blending off: the analysis has to see the stutter, or it would miss it in the other modes too
                    $ok = $a.Frames -ge $CaptureFrames -and $a.StutterArea -gt 0.2
                    Result $mode ("stutter seen " + $burst.Name) $ok $a.Summary
                } elseif ($modeTable[$mode].SART_NOPARTICLEBLEND -eq "1") {
                    # particle blending off: the effects on the cars run a tick ahead of them; the analysis has to see
                    # that flicker in at least one burst (an exhaust is not always in view)
                    if ($a.FlickerArea -gt 0.001) { $flickerSeen = $true }
                    Result $mode ("frames " + $burst.Name) ($a.Frames -ge $CaptureFrames) $a.Summary
                } else {
                    # no frame shows an earlier time; uncapped: the time shown keeps to real time (under 1 ms off), no
                    # repeated frame, under 2 % of the screen moving on ticks only, under 0.1 % flickering with the frame type.
                    # Stutter and flicker compare the two kinds of frame: with under 8 render-only frames (a slow run)
                    # they are not judged.
                    $judged = $a.RenderOnly -ge 8
                    # a respot (snap) holds the new pose until the next tick, as the original showed it for a whole
                    # tick: a frame repeating the frame of the cut is not a freeze
                    $frozen = $a.Frozen
                    if ($modeTable[$mode].SART_RESPOT) {
                        $rows = @(Get-Content (Join-Path $burst.FullName "analysis.txt") | Select-Object -Skip 2)
                        $frozen = 0
                        for ($r = 0; $r -lt $rows.Count; $r++) {
                            if ($rows[$r].EndsWith(",FROZEN") -and -not ($r -gt 0 -and $rows[$r - 1].EndsWith(",JUMP"))) { $frozen++ }
                        }
                    }
                    $ok = $a.Frames -ge $CaptureFrames -and $a.Backwards -eq 0 -and
                        (-not $uncappedMode -or ($a.MaxLagMs -lt 1.0 -and $frozen -eq 0 -and
                            (-not $judged -or ($a.StutterArea -lt 0.02 -and $a.FlickerArea -le 0.001))))
                    $detail = $a.Summary
                    if ($uncappedMode -and -not $judged) { $detail += " (too few render-only frames to judge stutter and flicker)" }
                    if (-not $ok) {
                        # kept for a look at the frames (a later run writes over the capture)
                        $kept = Join-Path $PSScriptRoot ("..\build\tests\kept\{0}_{1}_race{2}_{3}" -f (Get-Date -Format "yyyyMMdd-HHmmss"), $mode, ($Race -replace ',', '-'), $burst.Name)
                        New-Item -ItemType Directory -Force (Split-Path $kept) | Out-Null
                        Copy-Item -Recurse $burst.FullName $kept
                        $detail += " (kept: build\tests\kept\" + (Split-Path -Leaf $kept) + ")"
                    }
                    Result $mode ("frames " + $burst.Name) $ok $detail
                }
            } catch {
                Result $mode ("frames " + $burst.Name) $false "$_"
            }
        }
        if ($modeTable[$mode].SART_NOPARTICLEBLEND -eq "1") {
            Result $mode "flicker seen" $flickerSeen ("over 0.1 % of the screen in {0} burst(s)" -f $(if ($flickerSeen) { "some" } else { "no" }))
        }

    }
    $report.Add("")
}

$summary = $(if ($allPass) { "ALL PASSED" } else { "FAILURES" })
$report.Add($summary)
$report | Set-Content -Encoding utf8 (Join-Path $outRoot "report.txt")
$report | ForEach-Object { Write-Host $_ }
Write-Host "logs and screenshots: $outRoot"
if ($allPass) { exit 0 } else { exit 1 }
