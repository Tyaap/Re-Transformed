# Not from the original game: automated execution tests of the uncapped frame rate work.
# Runs the built game from the repository (the install is not changed, settings.xml is not touched) in a window,
# once per mode, with the self-test log on (SART_SELFTEST_*, SeApp.cpp), and checks each log:
#   - no crash, no hang (a frame over the hang limit, or the log going quiet), a clean quit on time;
#   - game speed: the clock's 60 Hz steps per second and simulated seconds per second;
#   - render-only frames happen, more frames than updates, blended re-sends when entities are tracked.
# By default each run goes straight into a single race of AI cars (SART_AUTORACE; -Race "cup,track" picks it, -Race 0 stays
# on the title screen; -Event "pp,n" or "wt,n" races a party play or World Tour event instead, and -EventList names a file
# the tracks and events are listed to, see SartTestHooks.h; -Hud makes the single race's car 0 an idle human car the AI
# takes over, so the race has the player's HUD and camera (-Players 2 to 4: that many, split screen); -Menu goes to the main menu instead and tours its entries,
# -Cursor moves the mouse cursor round a circle); -Seconds counts from when the race is set up, so the countdown and the start are in the checks.
# Screenshots of the window are saved for a look. -Capture "4,12" also saves bursts of -CaptureFrames consecutive frames
# from the game itself that many seconds after racing starts ("350m" at a race distance, "17s" at seconds since the
# game started, "5p" at the -MenuKeys script's fifth step), and checks them with analyse_frames.ps1 (contact sheets,
# differences and a stutter map in <mode>\capture\burst_N). Results: build\tests\game\report.txt. Exit code 0 when all pass.
# The game's random numbers start from -Seed (SART_SEED: the same AI field and choices every run; by default the one
# the caller's SART_SEED gives, else 12345, the benchmarks'); -Seed 0 picks a new one, shown in the report to repeat it.
# Several can run at once (in different modes: each mode has one results folder): every running Vulkan game has a shader
# cache of its own (build\tests\dxvk_cache), as DXVK lets only one game use a cache and the others stall while they load.
param(
    [string]$GameDir = "C:\Program Files (x86)\Steam\steamapps\common\Sonic & All-Stars Racing Transformed",
    [string]$Exe = "",
    [int]$Seconds = 30,
    [string]$Modes = "uncapped,uncapped144",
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
    [string]$AllStar = "",  # racing seconds car 0 is given the all star power at (SART_ALLSTAR), e.g. "8,30"
    [int]$Seed = $(if ($env:SART_SEED) { [int]$env:SART_SEED } else { 12345 }),  # the game's random seed (SART_SEED); 0: a new one, reported
    [int]$CaptureFrames = 48,
    [int]$SpotChecks = 2,  # bursts added at random times (racing seconds, or seconds from the start with -Menu), judged and on the spot check sheet
    [int]$SpotSeed = 0,  # the random times' seed (0: a new one each run, shown in the report to repeat a run)
    [string]$CarsCheck = "judge",  # "show": the cars check is shown, not judged (events whose idle human car the AI cannot take over)
    [switch]$WithIntro,
    [switch]$Hud,
    [int]$Players = 1,  # with -Hud: the idle human cars, 2 to 4 a split screen race (SART_AUTOHUD)
    [switch]$Cursor,  # the mouse cursor moved round a circle, three seconds a turn (SART_TESTCURSOR), not by the mouse
    [switch]$Menu,  # the main menu instead of a race (SART_AUTOMENU): the highlight steps along the entries every 1.5 s; capture with "Ns"
    [string]$MenuKeys = "",  # with -Menu: the presses instead (SART_MENUKEYS, see SartTestHooks.h), listed with their times to menu.txt
    [switch]$MachineGun,  # racing: the first car holds the machine gun and fires it while it flies (SART_MACHINEGUN; pick a race with flying), its tracers' sweeps judged
    [switch]$KeyTaps,  # with -Menu: no scripted presses; short down / up arrow taps made at the keyboard's read (SART_KEYTAPS), each to be taken by the menus
    [switch]$Steam,  # Steam on (SteamAppId set, as steam_appid.txt would): the game is started in its folder, which has none
    [switch]$NoDlc,  # without the downloaded characters and tracks, which the game otherwise has in a test run whoever owns them (SART_DLC; runs up to 600 s)
    [switch]$TexCheck,  # each texture also made by D3DX (d3dx9_43.dll from the DirectX runtime) and compared with the game's (SART_TEXCHECK, SlDdsTexture_Platform.h)
    [switch]$PauseTest,  # with -Hud: Escape (pausing) and Space (resuming) tapped in turn every 2.5 s from 6 s into racing; the pauses and resumes counted and the pauses timed from the press (SART_PAUSETEST, GamePause.cpp)
    [switch]$StuntTest,  # car 0 given a stunt key pressed in the air, held 45 ms then flicked 10 ms in turn, and its stunts' starts timed (SART_STUNTTEST, RaceHandler.cpp)
    [switch]$Save  # the profile from a fresh copy of the Steam account's save (build\tests\save), never the cloud's file (SART_SAVEFILE); Steam stays off unless -Steam, so a race with it pushes nothing
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$racing = $Race -ne "0" -and -not $Menu
# Steam with the real profile would load (and a race save to) the account's cloud save: only with the -Save copy
if ($Steam -and -not $Save) { Write-Host "-Steam needs -Save (the profile copy), so the cloud save is never used"; exit 2 }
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
    // the name of an exe's files in DXVK's shader cache (dxvk_shader_cache.cpp, getDefaultFilePaths): FNV-1a of "\name.exe"
    public static string CacheName(string exe) {
        ulong hash = 0xcbf29ce484222325;
        foreach (byte b in System.Text.Encoding.UTF8.GetBytes("\\" + System.IO.Path.GetFileName(exe))) hash = unchecked((hash ^ b) * 0x100000001b3);
        return hash.ToString("x16");
    }
}
"@
# window rectangles in real pixels, so the screenshots cover the window when the desktop is scaled
[SartWin]::SetProcessDPIAware() | Out-Null

# mode name -> environment
$modeTable = @{
    # frame caps at the default rate (240 Hz)
    "uncapped"    = @{ SART_FRAMECAP = "0"; SART_VSYNC = "0" }
    "uncapped144" = @{ SART_FRAMECAP = "144"; SART_VSYNC = "0" }
    "uncapped240" = @{ SART_FRAMECAP = "240"; SART_VSYNC = "0" }
    "uncapped30"  = @{ SART_FRAMECAP = "30"; SART_VSYNC = "0" }
    "uncapped5"   = @{ SART_FRAMECAP = "5"; SART_VSYNC = "0" }
    # uncapped, the HUD updated with the 60 Hz tick as the original did (SART_HUDFRAME=0), its markers moved along their
    # 60 Hz screen velocity to the frame's time: the draw group's reference
    "hudtick"     = @{ SART_FRAMECAP = "0"; SART_VSYNC = "0"; SART_HUDFRAME = "0" }
    # the first car respotted 6 m back at 6 s and 10 s of racing, a burst captured across each respot
    "respot144"   = @{ SART_FRAMECAP = "144"; SART_VSYNC = "0"; SART_RESPOT = "6,10"; SART_CAPTURE = "5.85,9.85" }
    # the shipped defaults (no SART_SIMRATE: 240 Hz, frames on their own timeline, the settings file's maxfps)
    "default"     = @{ SART_VSYNC = "0" }
    # the settings file alone (SART_SETTINGS names one; nothing overridden)
    "file"        = @{}
    # other tick rates (SART_SIMRATE), no frame cap; sim60_144: one tick to the 60 Hz update (the original's
    # physics), under a 144 cap, the feel test's reference (feel_compare.ps1)
    "sim60_144"   = @{ SART_FRAMECAP = "144"; SART_VSYNC = "0"; SART_SIMRATE = "60" }
    "sim120"      = @{ SART_FRAMECAP = "0"; SART_VSYNC = "0"; SART_SIMRATE = "120" }
    "sim180"      = @{ SART_FRAMECAP = "0"; SART_VSYNC = "0"; SART_SIMRATE = "180" }
    "sim300"      = @{ SART_FRAMECAP = "0"; SART_VSYNC = "0"; SART_SIMRATE = "300" }
    # the rate from a settings file's <settings><physicsrate> (PHYSICSRATE: written to <mode>\settings.xml, named
    # by SART_SETTINGS), not SART_SIMRATE
    "physicsrate120" = @{ SART_FRAMECAP = "0"; SART_VSYNC = "0"; PHYSICSRATE = "2" }
    # a shadow level past the original's 2 (SHADOWLEVEL: <graphics><shadowlevel> in the mode's settings file): 5 asks for
    # 8192 square splits, the most a 16384 texture holds in its 2 by 2 grid
    "shadow5" = @{ SART_FRAMECAP = "0"; SART_VSYNC = "0"; SHADOWLEVEL = "5" }
    # the lowest texture level (TEXTURELEVEL: <graphics><texturelevel>): the files' two largest levels left out
    "texture0" = @{ SART_VSYNC = "0"; TEXTURELEVEL = "0" }
    # Direct3D 9 on Vulkan (DXVK, linked into the game: the <vulkan> setting), uncapped; DXVK's log in the run's folder
    "vulkan" = @{ SART_VULKAN = "1"; SART_FRAMECAP = "0"; SART_VSYNC = "0" }
    # vulkan with the HUD updated with the 60 Hz tick (SART_HUDFRAME=0): the draw group's cost, against vulkan
    "vulkanhudtick" = @{ SART_VULKAN = "1"; SART_FRAMECAP = "0"; SART_VSYNC = "0"; SART_HUDFRAME = "0" }
    # the Vulkan renderer with <resizablebar> off: dynamic buffers in cached memory (DXVK's profile for the game)
    "vulkancached" = @{ SART_VULKAN = "1"; SART_RESIZABLEBAR = "0"; SART_FRAMECAP = "0"; SART_VSYNC = "0" }
    # <lowlatency>: each frame held until the GPU is ready for it, by the game's own method or (vulkanlatencydriver) the
    # driver's, against vulkan; and with vsync
    "vulkanlatencydriver" = @{ SART_VULKAN = "1"; SART_LOWLATENCY = "2"; SART_FRAMECAP = "0"; SART_VSYNC = "0" }
    "vulkanlatency" = @{ SART_VULKAN = "1"; SART_LOWLATENCY = "1"; SART_FRAMECAP = "0"; SART_VSYNC = "0" }
    "vulkanvsync" = @{ SART_VULKAN = "1"; SART_FRAMECAP = "0"; SART_VSYNC = "1" }
    "vulkanvsynclatency" = @{ SART_VULKAN = "1"; SART_LOWLATENCY = "1"; SART_FRAMECAP = "0"; SART_VSYNC = "1" }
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

# a file opened for this process alone, or $null when another has it
function Open-Alone($path) {
    try { return [System.IO.File]::Open($path, [System.IO.FileMode]::OpenOrCreate, [System.IO.FileAccess]::ReadWrite, [System.IO.FileShare]::None) }
    catch [System.IO.IOException] { return $null }
}

# A shader cache folder that no running game uses, kept for the next runs, and the lock that reserves it while the game runs:
# the fullest one free. One that holds less than the player's cache, or than another free one, starts as a copy of that
function Get-ShaderCache($exe) {
    $cacheRoot = Join-Path $root "build\tests\dxvk_cache"
    $name = [SartWin]::CacheName($exe)
    $size = { param($folder) $f = Get-Item (Join-Path $folder "$name.dxvk.lut") -ErrorAction SilentlyContinue; if ($f) { $f.Length } else { 0 } }
    $folders = @(1..16 | ForEach-Object { Join-Path $cacheRoot "$_" })
    $sources = @(Join-Path $env:LOCALAPPDATA "dxvk") + $folders
    foreach ($folder in @($folders | Sort-Object @{ Expression = { & $size $_ }; Descending = $true }, @{ Expression = { [int](Split-Path -Leaf $_) } })) {
        New-Item -ItemType Directory -Force $folder | Out-Null
        $lock = Open-Alone (Join-Path $folder "lock")
        if ($lock -eq $null) { continue }
        $lut = Join-Path $folder "$name.dxvk.lut"; $bin = Join-Path $folder "$name.dxvk.bin"
        if (Test-Path $lut) {
            # (a game can outlive the test run that started it)
            $free = Open-Alone $lut
            if ($free -eq $null) { $lock.Dispose(); continue }
            $free.Dispose()
        }
        foreach ($source in @($sources | Sort-Object { & $size $_ } -Descending)) {
            if ((& $size $source) -le (& $size $folder)) { break }
            $sourceLock = $null
            if ($source -in $folders) {
                $sourceLock = Open-Alone (Join-Path $source "lock")
                if ($sourceLock -eq $null) { continue }
            }
            try {
                # (a cache a game has open cannot be read: found out before this folder's own is replaced)
                Copy-Item (Join-Path $source "$name.dxvk.bin") "$bin.new" -Force -ErrorAction Stop
                Copy-Item (Join-Path $source "$name.dxvk.lut") "$lut.new" -Force -ErrorAction Stop
                Move-Item "$bin.new" $bin -Force -ErrorAction Stop
                Move-Item "$lut.new" $lut -Force -ErrorAction Stop
                break
            } catch { Remove-Item "$bin.new", "$lut.new" -Force -ErrorAction SilentlyContinue }
            finally { if ($sourceLock -ne $null) { $sourceLock.Dispose() } }
        }
        if (-not (Test-Path $lut)) { Write-Host "shader cache $(Split-Path -Leaf $folder) starts empty: this run stalls more while it loads" }
        return @{ Folder = $folder; Lock = $lock }
    }
    throw "no free shader cache in $cacheRoot"
}

$report = New-Object System.Collections.Generic.List[string]
$spotFrames = New-Object System.Collections.Generic.List[object]  # a frame of each burst, for the spot check sheet
if ($SpotSeed -eq 0) { $SpotSeed = Get-Random -Minimum 1 -Maximum 1000000 }
$spotRandom = New-Object System.Random $SpotSeed
$report.Add("spot check seed: $SpotSeed (-SpotSeed $SpotSeed repeats the random capture times)")
if ($Seed -eq 0) { $Seed = Get-Random -Minimum 1 -Maximum 1000000 }
$report.Add("game seed: $Seed (-Seed $Seed repeats the AI field and the game's random choices)")
$allPass = $true
function Result($mode, $name, $ok, $detail) {
    $script:report.Add(("{0,-12} {1,-5} {2,-22} {3}" -f $mode, ($(if ($ok) { "PASS" } else { "FAIL" })), $name, $detail))
    if (-not $ok) { $script:allPass = $false }
}

foreach ($mode in $Modes.Split(",")) {
    $mode = $mode.Trim()
    if (-not $modeTable.ContainsKey($mode)) { Write-Host "unknown mode $mode"; exit 2 }
    $dir = Join-Path $outRoot $mode
    # (the files of a run that just ended can stay open for a few seconds: a crash report, the virus scanner)
    for ($try = 1; Test-Path $dir; ++$try) {
        try { Remove-Item -Recurse -Force $dir -ErrorAction Stop } catch { if ($try -ge 10) { throw }; Start-Sleep -Seconds 1 }
    }
    New-Item -ItemType Directory -Force $dir | Out-Null
    $logPath = Join-Path $dir "selftest.csv"
    Write-Host "== $mode ($Seconds s)"

    # the game's console output to files; the settings through the environment (Start-Process inherits it)
    $names = @("SART_FRAMECAP", "SART_VSYNC", "SART_WINDOWED", "SART_SELFTEST_LOG", "SART_SELFTEST_SECONDS", "SART_SKIPINTRO", "SART_AUTORACE", "SART_SELFTEST_RACE", "SART_CAPTURE", "SART_CAPTURE_FRAMES", "SART_CAPTURE_DIR", "SART_RESPOT", "SART_FRAMETIME_LOG", "SART_SIMRATE", "SART_AUTOEVENT", "SART_EVENTLIST", "SART_AUTOHUD", "SART_CAR0", "SART_ALLSTAR", "SART_AUTOMENU", "SART_TESTCURSOR", "SART_KEYTAPS", "SART_MACHINEGUN", "SART_MENUKEYS", "SART_MENULOG", "SART_SAVEFILE", "SART_TEXCHECK", "SART_VULKAN", "SART_RESIZABLEBAR", "SART_LOWLATENCY", "SART_SEED", "SART_DLC", "SART_HUDFRAME", "SART_STUNTTEST", "SART_PAUSETEST", "DXVK_LOG_PATH", "SteamAppId")
    $saved = @{}
    foreach ($name in $names) { $saved[$name] = [Environment]::GetEnvironmentVariable($name, "Process"); [Environment]::SetEnvironmentVariable($name, $null, "Process") }
    # Vulkan and <lowlatency> are on by default: a mode that does not ask for them runs without, so its results stay
    # comparable with earlier runs; "default" (the shipped defaults) and "file" (the settings file alone) leave it be
    if ($mode -ne "default" -and $mode -ne "file") { [Environment]::SetEnvironmentVariable("SART_VULKAN", "0", "Process"); [Environment]::SetEnvironmentVariable("SART_LOWLATENCY", "0", "Process") }
    foreach ($entry in $modeTable[$mode].GetEnumerator()) { if ($entry.Key -like "SART_*") { [Environment]::SetEnvironmentVariable($entry.Key, $entry.Value, "Process") } }
    [Environment]::SetEnvironmentVariable("SART_SEED", "$Seed", "Process")
    if (-not $NoDlc) { [Environment]::SetEnvironmentVariable("SART_DLC", "1", "Process") }
    # a settings file of the mode's own (only the keys the run needs; the player's settings.xml is not touched)
    $savedSettings = [Environment]::GetEnvironmentVariable("SART_SETTINGS", "Process")
    if ($modeTable[$mode].PHYSICSRATE -or $modeTable[$mode].SHADOWLEVEL -or $modeTable[$mode].TEXTURELEVEL) {
        $settingsPath = Join-Path $dir "settings.xml"
        $xml = "<config>`r`n    <graphics>`r`n"
        if ($modeTable[$mode].SHADOWLEVEL) { $xml += "        <shadowlevel>{0}</shadowlevel>`r`n" -f $modeTable[$mode].SHADOWLEVEL }
        if ($modeTable[$mode].TEXTURELEVEL) { $xml += "        <texturelevel>{0}</texturelevel>`r`n" -f $modeTable[$mode].TEXTURELEVEL }
        $xml += "    </graphics>`r`n    <settings>`r`n        <skipintro>1</skipintro>`r`n"
        if ($modeTable[$mode].PHYSICSRATE) { $xml += "        <physicsrate>{0}</physicsrate>`r`n" -f $modeTable[$mode].PHYSICSRATE }
        $xml += "    </settings>`r`n</config>`r`n"
        [System.IO.File]::WriteAllText($settingsPath, $xml)
        [Environment]::SetEnvironmentVariable("SART_SETTINGS", $settingsPath, "Process")
    }
    [Environment]::SetEnvironmentVariable("SART_WINDOWED", $Window, "Process")
    [Environment]::SetEnvironmentVariable("SART_SELFTEST_LOG", $logPath, "Process")
    [Environment]::SetEnvironmentVariable("SART_SELFTEST_SECONDS", "$Seconds", "Process")
    # DXVK's log (d3d9.log) in the run's folder, not Documents\SART
    [Environment]::SetEnvironmentVariable("DXVK_LOG_PATH", $dir, "Process")
    # per-frame CPU and GPU times (SlFrameProfile.h), and the managers' costs in the log
    [Environment]::SetEnvironmentVariable("SART_FRAMETIME_LOG", (Join-Path $dir "frametimes.csv"), "Process")
    if (-not $WithIntro) { [Environment]::SetEnvironmentVariable("SART_SKIPINTRO", "1", "Process") }
    if ($Menu) {
        [Environment]::SetEnvironmentVariable("SART_AUTOMENU", "1", "Process")
        [Environment]::SetEnvironmentVariable("SART_MENULOG", (Join-Path $dir "menu.txt"), "Process")
        if ($MenuKeys -ne "") { [Environment]::SetEnvironmentVariable("SART_MENUKEYS", $MenuKeys, "Process") }
        if ($KeyTaps) {
            [Environment]::SetEnvironmentVariable("SART_KEYTAPS", "1", "Process")
            if ($MenuKeys -eq "") { [Environment]::SetEnvironmentVariable("SART_MENUKEYS", "W", "Process") }
        }
    }
    if ($Cursor) { [Environment]::SetEnvironmentVariable("SART_TESTCURSOR", "1", "Process") }
    if ($MachineGun) { [Environment]::SetEnvironmentVariable("SART_MACHINEGUN", "1", "Process") }
    $texCheckPath = Join-Path $dir "texcheck.txt"
    if ($TexCheck) { [Environment]::SetEnvironmentVariable("SART_TEXCHECK", $texCheckPath, "Process") }
    if ($Steam) { [Environment]::SetEnvironmentVariable("SteamAppId", (Get-Content (Join-Path $root "steam_appid.txt") -TotalCount 1).Trim(), "Process") }
    if ($Save) {
        # the cloud's file is only read: the game reads and writes the copy
        $steamPath = (Get-ItemProperty "HKCU:\Software\Valve\Steam").SteamPath
        $account = (Get-ItemProperty "HKCU:\Software\Valve\Steam\ActiveProcess").ActiveUser
        $cloudSave = Join-Path $steamPath "userdata\$account\212480\remote\ast_save.bin"
        if ($account -eq 0 -or -not (Test-Path $cloudSave)) {
            # Steam not signed in: the account's save last written
            $found = Get-ChildItem (Join-Path $steamPath "userdata\*\212480\remote\ast_save.bin") -ErrorAction SilentlyContinue | Sort-Object LastWriteTime -Descending | Select-Object -First 1
            if ($found -eq $null) { throw "-Save: no Steam save found under $steamPath\userdata" }
            $cloudSave = $found.FullName
        }
        $saveDir = Join-Path $root "build\tests\save"
        New-Item -ItemType Directory -Force $saveDir | Out-Null
        $saveCopy = Join-Path $saveDir "ast_save.bin"
        Copy-Item $cloudSave $saveCopy -Force
        Set-ItemProperty $saveCopy -Name IsReadOnly -Value $false
        [Environment]::SetEnvironmentVariable("SART_SAVEFILE", $saveCopy, "Process")
    }
    if ($racing) {
        [Environment]::SetEnvironmentVariable("SART_AUTORACE", $Race, "Process")
        [Environment]::SetEnvironmentVariable("SART_SELFTEST_RACE", "1", "Process")
        if ($Event -ne "") { [Environment]::SetEnvironmentVariable("SART_AUTOEVENT", $Event, "Process") }
        if ($EventList -ne "") { [Environment]::SetEnvironmentVariable("SART_EVENTLIST", $EventList, "Process") }
        if ($Hud) { [Environment]::SetEnvironmentVariable("SART_AUTOHUD", "$Players", "Process") }
        if ($Car0 -ne "") { [Environment]::SetEnvironmentVariable("SART_CAR0", $Car0, "Process") }
        if ($AllStar -ne "") { [Environment]::SetEnvironmentVariable("SART_ALLSTAR", $AllStar, "Process") }
        if ($StuntTest) { [Environment]::SetEnvironmentVariable("SART_STUNTTEST", "1", "Process") }
        if ($PauseTest) { [Environment]::SetEnvironmentVariable("SART_PAUSETEST", "1", "Process") }
    }
    # a mode can choose its own capture times (respot144)
    $modeCapture = $(if ($modeTable[$mode].SART_CAPTURE) { $modeTable[$mode].SART_CAPTURE } else { $Capture })
    # spot checks at random times, merged in time order (the game takes the captures in list order): with plain racing
    # seconds, or with -Menu seconds from the start ("Ns"); not with distances or menu steps, whose times are unknown.
    # Each at least 2 s from the others, the list at most 8.
    $spotNote = ""
    if ($SpotChecks -gt 0) {
        $unit = $(if ($Menu) { "s" } else { "" })
        $items = @($modeCapture.Split(",; ".ToCharArray(), [StringSplitOptions]::RemoveEmptyEntries))
        $plain = @($items | Where-Object { $_ -match ('^[0-9.]+' + $unit + '$') })
        if ($plain.Count -eq $items.Count -and ($racing -or $Menu)) {
            $times = New-Object System.Collections.Generic.List[double]
            foreach ($item in $items) { $times.Add([double]($item.TrimEnd('s'))) }
            # (-Seconds counts from the race's set up, about 7 s of countdown before racing)
            $low = $(if ($Menu) { 8.0 } else { 3.0 }); $high = $(if ($Menu) { $Seconds - 3.0 } else { $Seconds - 10.0 })
            $added = @()
            for ($try = 0; $try -lt 50 -and $added.Count -lt $SpotChecks -and $times.Count -lt 8 -and $high -gt $low; $try++) {
                $t = [math]::Round($low + $spotRandom.NextDouble() * ($high - $low), 2)
                if (@($times | Where-Object { [math]::Abs($_ - $t) -lt 2.0 }).Count -eq 0) { $times.Add($t); $added += $t }
            }
            $modeCapture = (@($times | Sort-Object) | ForEach-Object { "{0}{1}" -f $_.ToString([Globalization.CultureInfo]::InvariantCulture), $unit }) -join ","
            $spotNote = "random spot captures at " + (($added | Sort-Object | ForEach-Object { "{0}{1}" -f $_, $unit }) -join ", ")
        } else {
            $spotNote = "no random spot captures (capture list has distances or menu steps)"
        }
    }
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
    # a shader cache of the run's own, unless the caller names one or the mode draws with Direct3D 9 and has no use for it
    # (it would keep the fullest cache from a Vulkan game started meanwhile)
    $savedCache = [Environment]::GetEnvironmentVariable("DXVK_SHADER_CACHE_PATH", "Process")
    $shaderCache = $(if ($savedCache -or ($mode -notin "default", "file" -and $modeTable[$mode].SART_VULKAN -ne "1")) { $null } else { Get-ShaderCache $Exe })
    if ($shaderCache -ne $null) { [Environment]::SetEnvironmentVariable("DXVK_SHADER_CACHE_PATH", $shaderCache.Folder, "Process") }
    try {
        try {
            $process = Start-Process -FilePath $Exe -WorkingDirectory $GameDir -PassThru -WindowStyle Normal `
                -RedirectStandardOutput (Join-Path $dir "stdout.txt") -RedirectStandardError (Join-Path $dir "stderr.txt")
            $null = $process.Handle   # held so the exit code and time can be read later
        } finally {
            foreach ($name in $names) { [Environment]::SetEnvironmentVariable($name, $saved[$name], "Process") }
            [Environment]::SetEnvironmentVariable("SART_SETTINGS", $savedSettings, "Process")
            [Environment]::SetEnvironmentVariable("DXVK_SHADER_CACHE_PATH", $savedCache, "Process")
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
    } finally {
        if ($shaderCache -ne $null) { $shaderCache.Lock.Dispose() }
    }
    $exitCode = $(if ($process.HasExited) { $process.ExitCode } else { "running" })

    $text = Read-Shared $logPath
    $rows = Read-Log $logPath
    Result $mode "no hang" ($hang -eq $null) $(if ($hang) { $hang } else { "" })
    # (a process Steam asserted in at exit can report no exit time: 1601, before the start)
    $shutdown = $(if ($quitAt -ne $null -and $process.HasExited -and $process.ExitTime -gt $started) { "{0:F0} s to exit" -f (($process.ExitTime - $started).TotalSeconds - $quitAt) } else { "" })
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
    # (-PauseTest holds the race paused about half the time: shown, not judged)
    if ($PauseTest -and $racing) { $report.Add("    game speed (sim s/s): {0:F4} (paused by the pause test)" -f $speed) }
    else { Result $mode "game speed (sim s/s)" ([math]::Abs($speed - 1.0) -le 0.0125) ("{0:F4}" -f $speed) }
    $label = $(if ($racing) { "in the race" } else { "after warm-up" })
    Result $mode "longest frame" ($worst -lt 5000) ("{0:F0} ms overall, {1:F0} ms {2}" -f $worst, $worstSteady, $label)
    $cap = [int]$modeTable[$mode].SART_FRAMECAP
    if ($cap -gt 60) {
        # held under the cap, and above the original's 60 Hz (a race may not reach the cap on every machine)
        Result $mode "frame rate" ($fps -gt 66.0 -and $fps -le $cap * 1.03) ("{0:F1} fps (cap {1}), {2:F1} updates/s" -f $fps, $cap, $ups)
    } elseif ($cap -eq 0) {
        Result $mode "frame rate" ($fps -gt 66.0) ("{0:F1} fps (no cap), {1:F1} updates/s" -f $fps, $ups)
    } else {
        # a cap up to 60: a frame may follow several 60 Hz updates, which still all run
        Result $mode "frame rate" ($fps -ge 0.9 * $cap -and $fps -le $cap * 1.03) ("{0:F1} fps (cap {1}), {2:F1} updates/s" -f $fps, $cap, $ups)
        Result $mode "updates at 60 Hz" ([math]::Abs($ups - 60.0) -le 1.5) ("{0:F2} updates/s" -f $ups)
    }
    if ($cap -eq 0 -or $cap -gt 60) {
        Result $mode "render-only frames" ($renderOnly -gt 0) ("{0} ({1:P0} of frames)" -f $renderOnly, ($renderOnly / [math]::Max(1, $frames)))
        Result $mode "updates at 60 Hz" ([math]::Abs($ups - 60.0) -le 1.5) ("{0:F2} updates/s" -f $ups)
        Result $mode "blending" ($tracked -eq 0 -or $sends -gt 0) ("{0} sends, up to {1} entities tracked" -f $sends, $tracked)
    }
    # where the frame time goes ("# timing" lines, one a second; averages weighted by frames), for information
    $timing = @([regex]::Matches($text, "# timing ([0-9.]+) ([0-9]+)((?: [a-z]+ -?[0-9.]+/-?[0-9.]+)+)") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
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
        Result $mode "timing (ms a frame)" $true ("{0}; ticks {1:F2} ms a 60 Hz update; held by {2}" -f $text1, $perUpdate, $limit)
    }
    # how late ticks start after falling due ("# pacing time ticks onTime averageMs maxMs", one a second): ticks
    # should start within 1 ms (99% of them)
    $pacing = @([regex]::Matches($text, "# pacing ([0-9.]+) ([0-9]+) ([0-9]+) ([0-9.]+) ([0-9.]+)") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($pacing.Count -gt 0) {
        # every tick is judged: ticks run apart from frames, so a slow frame does not hold them. Render-bound seconds
        # ("# timing t frames main avg/max ... render avg/max ... gpu avg/max": a frame took longer than a 60 Hz tick to
        # render on the CPU or the GPU, or three quarters of one on average, or the main loop took 90% of a tick per
        # frame) are counted, and the share without them shown, for information. The render thread's wait for the
        # particles' frame end (partwait, a part of render) is the game thread's time, not the render's; a GPU time of
        # -1 is none measured.
        $gpuBound = @{}
        foreach ($m in [regex]::Matches($text, "(?m)^# timing ([0-9.]+) \d+ main ([0-9.]+)/.*? render ([0-9.]+)/([0-9.]+) .*? gpu (-?[0-9.]+)/(-?[0-9.]+)(?:.*? partwait (-?[0-9.]+)/)?")) {
            $v = @(2..6 | ForEach-Object { [double]$m.Groups[$_].Value })
            if ($m.Groups[7].Success -and [double]$m.Groups[7].Value -gt 0) { $v[1] = [math]::Max(0.0, $v[1] - [double]$m.Groups[7].Value) }
            if ($v[0] -gt 15 -or $v[1] -gt 12.5 -or $v[2] -gt 16.7 -or $v[3] -gt 12.5 -or $v[4] -gt 16.7) { $gpuBound[[string][math]::Floor([double]$m.Groups[1].Value)] = 1 }
        }
        $ticks = 0; $onTime = 0; $lateSum = 0.0; $lateMax = 0.0; $allTicks = 0; $allOnTime = 0; $left = 0; $allLateSum = 0.0; $allLateMax = 0.0
        foreach ($m in $pacing) {
            $n = [int]$m.Groups[2].Value; $allTicks += $n; $allOnTime += [int]$m.Groups[3].Value
            $allLateSum += [double]$m.Groups[4].Value * $n; $allLateMax = [math]::Max($allLateMax, [double]$m.Groups[5].Value)
            if ($gpuBound.ContainsKey([string][math]::Floor([double]$m.Groups[1].Value))) { $left++; continue }
            $ticks += $n; $onTime += [int]$m.Groups[3].Value
            $lateSum += [double]$m.Groups[4].Value * $n; $lateMax = [math]::Max($lateMax, [double]$m.Groups[5].Value)
        }
        $share = $allOnTime / [math]::Max(1, $allTicks)
        $detail = "{0:P1} of {1} ticks within 1 ms of due, {2:F2} ms late on average, {3:F1} at most; {4} render-bound s (without them: {5:P1})" -f $share, $allTicks, ($allLateSum / [math]::Max(1, $allTicks)), $allLateMax, $left, ($onTime / [math]::Max(1, $ticks))
        Result $mode "tick pacing" ($share -ge 0.99) $detail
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
    # the menu presses ("<seconds since the start> <button> <scenes>"), for choosing capture times
    $menuLog = Join-Path $dir "menu.txt"
    if (Test-Path $menuLog) { foreach ($line in Get-Content $menuLog) { if ($line -notmatch "^keytaps") { $report.Add("    menu press: " + $line) } } }
    # the key taps ("keytaps <taps> <taken>", after each tap): every tap must reach the menus (a tap's release may fall
    # after the last update, so one short)
    if ($KeyTaps) {
        $tapLine = @(if (Test-Path $menuLog) { Get-Content $menuLog | Where-Object { $_ -match "^keytaps" } }) | Select-Object -Last 1
        $taps = 0; $taken = 0
        if ($tapLine -match "^keytaps ([0-9]+) ([0-9]+)") { $taps = [int]$Matches[1]; $taken = [int]$Matches[2] }
        Result $mode "keyboard taps taken" ($taps -ge 10 -and $taken -ge $taps - 1 -and $taken -le $taps) ("{0} of {1} taps taken by the menus" -f $taken, $taps)
    }
    $hudLines = @([regex]::Matches($text, "(?m)^# hud ([0-9.]+) ([0-9]+) ([0-9]+) ([0-9]+) ([0-9]+)") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($hudLines.Count -gt 0) {
        $sum = @(0, 0, 0, 0)
        foreach ($m in $hudLines) { for ($i = 0; $i -lt 4; $i++) { $sum[$i] += [int]$m.Groups[$i + 2].Value } }
        # (in the draw group the name tags, nav arrows and map icons are placed at each frame through the camera as the
        # frame draws it, "# hudjerk"'s second field, rather than moved along their 60 Hz screen velocity)
        $placed = 0
        foreach ($m in [regex]::Matches($text, "(?m)^# hudjerk ([0-9.]+) ([0-9]+)")) { if ([double]$m.Groups[1].Value -ge $from + $WarmUp) { $placed += [int]$m.Groups[2].Value } }
        $detail = "markers moved {0}, turned {1}, scaled {2}, placed by the frame's camera {5}; animations shown {3} (object frames over {4} s)" -f $sum[0], $sum[1], $sum[2], $sum[3], $hudLines.Count, $placed
        if ($Hud -and $racing) { Result $mode "HUD at frame time" ($sum[0] -gt 0 -or $placed -gt 0) $detail } else { $report.Add("    HUD at frame time: " + $detail) }
    }
    # the HUD markers each frame ("# hud ... <compared> <still>"): a marker moving at the tick and drawn in two frames
    # running must have moved between them (at most 1% held), so the HUD moves every frame however few ticks fall between
    $hudFrames = @([regex]::Matches($text, "(?m)^# hud ([0-9.]+) [0-9]+ [0-9]+ [0-9]+ [0-9]+ ([0-9]+) ([0-9]+)") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($hudFrames.Count -gt 0) {
        $compared = 0; $still = 0
        foreach ($m in $hudFrames) { $compared += [int]$m.Groups[2].Value; $still += [int]$m.Groups[3].Value }
        $detail = "{0} of {1} moving markers held from the frame before ({2:F2}%)" -f $still, $compared, $(if ($compared -gt 0) { 100.0 * $still / $compared } else { 0 })
        if ($Hud -and $racing) { Result $mode "HUD every frame" ($compared -gt 0 -and $still -le $compared / 100) $detail } else { $report.Add("    HUD every frame: " + $detail) }
    }
    # the draw group ("# hudframe <time> <frames> <updates>"): with -Hud, racing, the HUD must have updated at (nearly)
    # every display frame, unless the mode keeps it on the 60 Hz tick (SART_HUDFRAME=0: none); and with about one update
    # a frame, or one a 60 Hz step when frames are longer (a frame splits only into whole steps)
    $hudFrameLines = @([regex]::Matches($text, "(?m)^# hudframe ([0-9.]+) ([0-9]+) ([0-9]+)") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($hudFrameLines.Count -gt 0) {
        $hudFrameCount = 0; $hudUpdates = 0
        foreach ($m in $hudFrameLines) { $hudFrameCount += [int]$m.Groups[2].Value; $hudUpdates += [int]$m.Groups[3].Value }
        $tickHud = $modeTable[$mode].SART_HUDFRAME -eq "0"
        $wanted = $frames * $hudFrameLines.Count / [math]::Max($span, 1.0)
        $mostUpdates = 1.1 * [math]::Max($hudFrameCount, 60 * $hudFrameLines.Count)
        $detail = "{0} frames updated the HUD ({1} updates, {2:F2} a frame; at most {3:F0}) of about {4:F0} drawn" -f $hudFrameCount, $hudUpdates, $(if ($hudFrameCount -gt 0) { $hudUpdates / $hudFrameCount } else { 0 }), $mostUpdates, $wanted
        $ok = $(if ($tickHud) { $hudFrameCount -eq 0 } else { $hudFrameCount -ge 0.9 * $wanted -and $hudUpdates -le $mostUpdates })
        # (the HUD stops while -PauseTest holds the race paused: shown, not judged)
        if ($Hud -and $racing -and -not $PauseTest) { Result $mode "HUD per frame" $ok $detail } else { $report.Add("    HUD per frame: " + $detail) }
    }
    # the name tags ("# hudjerk <time> <placed by the frame's camera> <samples> <sum> <samples> <sum>"): how many markers
    # were placed through the camera as the frame draws it, and the mean change of the tags' screen velocity between
    # frames (screen units a second), between 60 Hz ticks and across one. A tag placed at the tick kinks at each tick (its
    # jitter: several times the change between ticks); one placed at each frame changes as the view does (reported)
    $jerkLines = @([regex]::Matches($text, "(?m)^# hudjerk ([0-9.]+) ([0-9]+) ([0-9]+) ([0-9.]+) ([0-9]+) ([0-9.]+)") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($jerkLines.Count -gt 0) {
        $exact = 0; $n = @(0, 0); $sum = @(0.0, 0.0)
        foreach ($m in $jerkLines) {
            $exact += [int]$m.Groups[2].Value
            $n[0] += [int]$m.Groups[3].Value; $sum[0] += [double]$m.Groups[4].Value
            $n[1] += [int]$m.Groups[5].Value; $sum[1] += [double]$m.Groups[6].Value
        }
        $between = if ($n[0] -gt 0) { $sum[0] / $n[0] } else { 0 }
        $across = if ($n[1] -gt 0) { $sum[1] / $n[1] } else { 0 }
        $report.Add(("    name tags: {0} placed by the frame's camera; velocity change between frames {1:F4} between 60 Hz ticks, {2:F4} across one ({3:F2}x; {4} samples)" -f $exact, $between, $across, $(if ($between -gt 0) { $across / $between } else { 0 }), ($n[0] + $n[1])))
    }
    # the physics rate ("# rate=N"): judged when the mode sets it (SART_SIMRATE, or PHYSICSRATE's settings file);
    # otherwise the settings file's (the player's, or SART_SETTINGS's) is only reported
    $rateMatch = [regex]::Match($text, "(?m)^# rate=([0-9]+)")
    $expectRate = $(if ($modeTable[$mode].SART_SIMRATE) { [int]$modeTable[$mode].SART_SIMRATE } elseif ($modeTable[$mode].PHYSICSRATE) { 60 * [int]$modeTable[$mode].PHYSICSRATE } else { 0 })
    $rateText = $(if ($rateMatch.Success) { "$($rateMatch.Groups[1].Value) Hz" } else { "not logged" })
    if ($expectRate -gt 0) { Result $mode "tick rate" ($rateMatch.Success -and [int]$rateMatch.Groups[1].Value -eq $expectRate) ("{0} (asked for {1} Hz)" -f $rateText, $expectRate) }
    else { $report.Add("    tick rate: $rateText") }
    # the racer services of the input group ("# svcsteps <time> <steps> <60 Hz updates>" for each kStepService_*:
    # boost, slowdown, weapon effects, drift boost, stunt, air shield, targeting, other): racing above 60 Hz, each
    # must advance at the physics steps (boost, slowdown and drift boost at every step of every car) and not in the
    # 60 Hz update
    $svcLines = @([regex]::Matches($text, "(?m)^# svcsteps ([0-9.]+)((?: [0-9]+ [0-9]+)+)") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($svcLines.Count -gt 0) {
        $svcNames = @("boost", "slowdown", "weapon effects", "drift boost", "stunt", "air shield", "targeting", "other")
        $svcSteps = New-Object int[] 8; $svcTicks = New-Object int[] 8
        foreach ($m in $svcLines) {
            $v = @($m.Groups[2].Value.Trim().Split(" ") | ForEach-Object { [int]$_ })
            for ($i = 0; $i -lt 8 -and 2 * $i + 1 -lt $v.Count; ++$i) { $svcSteps[$i] += $v[2 * $i]; $svcTicks[$i] += $v[2 * $i + 1] }
        }
        $rateNow = $(if ($rateMatch.Success) { [int]$rateMatch.Groups[1].Value } else { 0 })
        $parts = @(); $ok = $true
        for ($i = 0; $i -lt 8; ++$i) {
            if ($svcSteps[$i] + $svcTicks[$i] -eq 0) { continue }
            $parts += "{0} {1:F0}/s at steps, {2:F1}/s at 60 Hz" -f $svcNames[$i], ($svcSteps[$i] / $svcLines.Count), ($svcTicks[$i] / $svcLines.Count)
            # (a service switched on in the 60 Hz update, a weapon effect by a hit, has its first update there: up to
            # 0.5 a second allowed, as a race with many hits has 0.3)
            if ($rateNow -gt 0) { if ($svcTicks[$i] -gt [math]::Max(($svcSteps[$i] + $svcTicks[$i]) / 100, 0.5 * $svcLines.Count)) { $ok = $false } }
        }
        # every car's boost, slowdown and drift boost at every step (10 cars, less a few for transforms and finishes)
        if ($rateNow -gt 0) { foreach ($i in 0, 1, 3) { if ($svcSteps[$i] / $svcLines.Count -lt 0.5 * $rateNow * 8) { $ok = $false } } }
        $detail = $(if ($parts.Count -gt 0) { $parts -join "; " } else { "none" })
        if ($racing) { Result $mode "services at steps" $ok $detail } else { $report.Add("    services at steps: " + $detail) }
    }
    # -PauseTest: the pause key's taps ("# pause <time> <presses> <starts> <fast starts> <ends> <latency sum ms> <max
    # ms> <double starts>"). Every other tap pauses and the next resumes: pauses and resumes both near half the taps,
    # never a pause started while paused. Above 60 Hz the pause handler runs at every tick, so the press-to-pause
    # time is on average under half a 60 Hz tick (8.3 ms; at 60 Hz it is about 12 ms); the pauses started between 60 Hz ticks
    # that is not a 60 Hz tick's last are shown
    if ($PauseTest -and $racing) {
        $pLines = @([regex]::Matches($text, "(?m)^# pause [0-9.]+ ([0-9]+) ([0-9]+) ([0-9]+) ([0-9]+) ([0-9.]+) ([0-9.]+) ([0-9]+)"))
        $pPresses = 0; $pStarts = 0; $pFast = 0; $pEnds = 0; $pSum = 0.0; $pMax = 0.0; $pDouble = 0
        foreach ($m in $pLines) { $pPresses += [int]$m.Groups[1].Value; $pStarts += [int]$m.Groups[2].Value; $pFast += [int]$m.Groups[3].Value; $pEnds += [int]$m.Groups[4].Value; $pSum += [double]$m.Groups[5].Value; $pMax = [math]::Max($pMax, [double]$m.Groups[6].Value); $pDouble += [int]$m.Groups[7].Value }
        $half = [math]::Floor($pPresses / 2)
        $ok = $pPresses -ge 6 -and $pStarts -ge $half -and $pEnds -ge $half - 1 -and $pEnds -le $pStarts -and $pDouble -eq 0
        $pMean = $(if ($pStarts -gt 0) { $pSum / $pStarts } else { 0 })
        if ($rateMatch.Success -and [int]$rateMatch.Groups[1].Value -gt 60) { $ok = $ok -and $pMean -lt 500.0 / 60.0 }
        Result $mode "pause key" $ok ("{0} taps, {1} pauses ({2} between 60 Hz ticks), {3} resumes, {4} started while paused; press to pause {5:F1} ms mean, {6:F1} ms most" -f $pPresses, $pStarts, $pFast, $pEnds, $pDouble, $pMean, $pMax)
    }
    # -WithIntro: the movies' speed ("# movie <time> <frames shown> <movie ms> <real ms>", sums: the last line counts)
    $vLines = @([regex]::Matches($text, "(?m)^# movie [0-9.]+ ([0-9]+) ([0-9]+) ([0-9]+)"))
    if ($WithIntro -and $vLines.Count -gt 0) {
        $last = $vLines[$vLines.Count - 1].Groups
        $vReal = [double]$last[3].Value
        $vSpeed = $(if ($vReal -gt 0) { [double]$last[2].Value / $vReal } else { 0 })
        Result $mode "movie speed" ([math]::Abs($vSpeed - 1) -lt 0.02) ("{0:F3} of real time over {1:F1} s, {2} frames" -f $vSpeed, ($vReal / 1000), $last[1].Value)
    }
    # The scene nodes ("# nodes <time> <node updates>"): above 60 Hz every node updates at every tick, so between
    # the 60 Hz ticks too (counted there); at 60 Hz never
    if ($racing) {
        $nLines = @([regex]::Matches($text, "(?m)^# nodes [0-9.]+ ([0-9]+)"))
        if ($nLines.Count -gt 0) {
            $nFast = 0
            foreach ($m in $nLines) { $nFast += [int]$m.Groups[1].Value }
            $fastRate = $rateMatch.Success -and [int]$rateMatch.Groups[1].Value -gt 60
            $ok = $(if ($fastRate) { $nFast -gt 0 } else { $nFast -eq 0 })
            Result $mode "scene nodes" $ok ("{0:F0} updates a second between the 60 Hz ticks" -f ($nFast / $nLines.Count))
        }
    }
    # -StuntTest: the stunt key's presses and the stunts they start ("# stuntin <time> <presses> <starts> <latency sum
    # ms> <max ms>, for a 45 ms hold then a 10 ms flick, <extra starts> <keys: car boat plane>"). Above 60 Hz the stunt
    # stick is read at the physics steps: every press starts its stunt (a few may not, the car landing first), on
    # average within about two steps plus the step itself (6.5 ms), the flicks too, and nothing starts without one;
    # at 60 Hz (the original's read with the 60 Hz input update) only reported
    if ($StuntTest -and $racing) {
        $sLines = @([regex]::Matches($text, "(?m)^# stuntin [0-9.]+ ([0-9]+) ([0-9]+) ([0-9.]+) ([0-9.]+) ([0-9]+) ([0-9]+) ([0-9.]+) ([0-9.]+) ([0-9]+) (-?[0-9]+) (-?[0-9]+) (-?[0-9]+)"))
        $sP = @(0, 0); $sS = @(0, 0); $sSum = @(0.0, 0.0); $sMax = @(0.0, 0.0); $sExtra = 0; $sKeys = "none"
        foreach ($m in $sLines) {
            for ($i = 0; $i -lt 2; ++$i) {
                $sP[$i] += [int]$m.Groups[1 + 4 * $i].Value; $sS[$i] += [int]$m.Groups[2 + 4 * $i].Value
                $sSum[$i] += [double]$m.Groups[3 + 4 * $i].Value; $sMax[$i] = [math]::Max($sMax[$i], [double]$m.Groups[4 + 4 * $i].Value)
            }
            $sExtra += [int]$m.Groups[9].Value; $sKeys = "{0} {1} {2}" -f $m.Groups[10].Value, $m.Groups[11].Value, $m.Groups[12].Value
        }
        $sKinds = @("held", "flick"); $sParts = @(); $ok = $sLines.Count -gt 0
        for ($i = 0; $i -lt 2; ++$i) {
            $mean = $(if ($sS[$i] -gt 0) { $sSum[$i] / $sS[$i] } else { 0 })
            $sParts += "{0}: {1} presses, {2} stunts, {3:F1} ms mean, {4:F1} ms most" -f $sKinds[$i], $sP[$i], $sS[$i], $mean, $sMax[$i]
            if ($rateMatch.Success -and [int]$rateMatch.Groups[1].Value -gt 60) {
                if ($sP[$i] -lt 3 -or $sS[$i] -lt 0.8 * $sP[$i] -or $mean -gt 6.5) { $ok = $false }
            }
        }
        if ($rateMatch.Success -and [int]$rateMatch.Groups[1].Value -gt 60 -and $sExtra -gt 0) { $ok = $false }
        $detail = "{0}; {1} without a press; keys {2}" -f ($sParts -join "; "), $sExtra, $sKeys
        if ($rateMatch.Success -and [int]$rateMatch.Groups[1].Value -gt 60) { Result $mode "stunt input at steps" $ok $detail }
        else { $report.Add("    stunt input: " + $detail) }
    }
    # the shadow texture ("# shadow <time> <size> <columns> <rows> <splits> <farthest>", once a second): a level past 2 must
    # make splits larger than the original's 1024 in a 2 by 2 grid of 3 splits (4 at shadow quality 3); otherwise only reported
    $shadowMatch = [regex]::Matches($text, "(?m)^# shadow [0-9.]+ ([0-9]+) ([0-9]+) ([0-9]+) ([0-9]+) ([0-9]+)") | Select-Object -Last 1
    $shadowText = $(if ($shadowMatch) { "{0} square splits, {1} by {2} grid, {3} splits reaching {4}" -f $shadowMatch.Groups[1].Value, $shadowMatch.Groups[2].Value, $shadowMatch.Groups[3].Value, $shadowMatch.Groups[4].Value, $shadowMatch.Groups[5].Value } else { "not logged" })
    if ($modeTable[$mode].SHADOWLEVEL -and [int]$modeTable[$mode].SHADOWLEVEL -gt 2) {
        $asked = 1024 * [math]::Pow(2, [int]$modeTable[$mode].SHADOWLEVEL - 2)
        $ok = $shadowMatch -and [int]$shadowMatch.Groups[1].Value -gt 1024 -and $shadowMatch.Groups[2].Value -eq "2" -and $shadowMatch.Groups[3].Value -eq "2" -and $shadowMatch.Groups[4].Value -in "3", "4"
        Result $mode "shadow size" $ok ("{0} (asked for {1})" -f $shadowText, $asked)
    }
    else { $report.Add("    shadow: $shadowText") }
    # the scene's shaders compiled at run time ("# shaders <time> <made> <broken>", once a second; bit 0 the SSAO
    # depth-aware blur, 1 the tone mapping's measure, 2 the anti-aliasing, 3 the dithered final picture, 4 the smooth
    # shadows, 5 the horizon occlusion, 6 the water's reflections): none may fail to compile, those not used are only reported
    $shaderMatch = [regex]::Matches($text, "(?m)^# shaders [0-9.]+ ([0-9]+) ([0-9]+)") | Select-Object -Last 1
    if ($shaderMatch) {
        $shaderMade = [int]$shaderMatch.Groups[1].Value; $shaderBroken = [int]$shaderMatch.Groups[2].Value
        $shaderText = (@(@("SSAO blur", 1), @("tone mapping", 2), @("anti-aliasing", 4), @("dither", 8), @("smooth shadows", 16), @("horizon occlusion", 32), @("reflections", 64)) | ForEach-Object {
            "{0} {1}" -f $_[0], $(if ($shaderBroken -band $_[1]) { "FAILED" } elseif ($shaderMade -band $_[1]) { "made" } else { "not used" }) }) -join ", "
        Result $mode "run-time shaders" ($shaderBroken -eq 0) $shaderText
    }
    else { Result $mode "run-time shaders" $false "not logged" }
    # the renderer ("# renderer <time> <asked> <vulkan> <dpiaware>"): a mode that asks for Vulkan, and "default" (Vulkan
    # is the default), has its device made through DXVK, the others the system's Direct3D 9 ("file": whichever the
    # settings file says); the game is DPI aware with either (Windows does not scale it)
    $rendererMatch = [regex]::Matches($text, "(?m)^# renderer [0-9.]+ ([0-9]+) ([0-9]+) ([0-9]+)") | Select-Object -Last 1
    $vulkanAsked = $modeTable.ContainsKey($mode) -and ($modeTable[$mode].SART_VULKAN -eq "1" -or $mode -eq "default")
    if ($rendererMatch) {
        $vulkanUsed = $rendererMatch.Groups[2].Value -ne "0"
        if ($mode -eq "file") { $vulkanAsked = $vulkanUsed }
        $dpiAware = $rendererMatch.Groups[3].Value -ne "0"
        Result $mode "renderer" ($vulkanUsed -eq $vulkanAsked -and $dpiAware) ("{0}, {1}" -f $(if ($vulkanUsed) { "Vulkan (DXVK)" } else { "Direct3D 9" }), $(if ($dpiAware) { "DPI aware" } else { "not DPI aware" }))
    }
    else { Result $mode "renderer" $false "not logged" }
    # -TexCheck: every texture the game made from a file matches D3DX's to the byte ("ok"), or D3DX failed on it too. A
    # block format's levels under 4 pixels a side are the exception ("near<n>": their pixels n of 255 apart at most):
    # D3DX decoded them and encoded them again, a little lossily, where the game now keeps the file's blocks; the
    # largest difference is shown, not judged
    if ($TexCheck) {
        $checks = @((Read-Shared $texCheckPath) -split "\r?\n" | Where-Object { $_ -ne "" })
        $verdicts = @($checks | ForEach-Object { ($_ -split " ")[0] -replace "^near[0-9]+$", "near" })
        $bad = @($checks | Where-Object { $_ -notmatch "^(ok|BOTHFAIL|near[0-9]+) " })
        $counts = ($verdicts | Group-Object | Sort-Object Name | ForEach-Object { "{0} {1}" -f $_.Count, $_.Name }) -join ", "
        $nearMost = ($checks | Where-Object { $_ -match "^near([0-9]+) " } | ForEach-Object { [int]($_ -replace "^near([0-9]+) .*", '$1') } | Measure-Object -Maximum).Maximum
        $detail = if ($checks.Count -eq 0) { "nothing compared" } else { "{0} textures: {1}{2}{3}" -f $checks.Count, $counts, $(if ($nearMost) { " (levels under 4 pixels a side: D3DX's encoding within $nearMost of 255)" } else { "" }), $(if ($bad.Count -gt 0) { "; first: " + $bad[0] } else { "" }) }
        Result $mode "textures as D3DX made them" ($checks.Count -gt 0 -and $bad.Count -eq 0) $detail
    }
    # the water's waves at the frame's time ("# water <time> <views> <shifted> <bodies>", once a second): water drawn
    # while racing must have been moved back to the frame's time some of the time (a frame exactly on a step is not). A
    # race on a track with water (bodies: its water simulations) must draw it at all
    $waterLines = @([regex]::Matches($text, "(?m)^# water ([0-9.]+) ([0-9]+) ([0-9]+)(?: ([0-9]+))?") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($waterLines.Count -gt 0) {
        $views = 0; $shifted = 0; $bodies = 0
        foreach ($m in $waterLines) {
            $views += [int]$m.Groups[2].Value; $shifted += [int]$m.Groups[3].Value
            if ($m.Groups[4].Success) { $bodies = [math]::Max($bodies, [int]$m.Groups[4].Value) }
        }
        $detail = "{0} of {1} water views moved to the frame's time over {2} s" -f $shifted, $views, $waterLines.Count
        if ($racing -and $bodies -gt 0) { Result $mode "water drawn" ($views -gt 0) ("{0} water views over {1} s ({2} water simulations)" -f $views, $waterLines.Count, $bodies) }
        elseif ($racing) { $report.Add("    water drawn: the track has no water ($views views over $($waterLines.Count) s)") }
        if ($racing -and $views -gt 0) { Result $mode "water at frame time" ($shifted -gt 0) $detail } else { $report.Add("    water at frame time: " + $detail) }
    }
    # skid marks and boat water trails ("# marks <time> <skid points> <overwritten> <trail emits> <trail rows>", once a
    # second): shown (a race need not have them). Points a full delta wrote over must stay few: a delta holds a 60 Hz
    # tick's points at every tick rate
    $markLines = @([regex]::Matches($text, "(?m)^# marks ([0-9.]+) ([0-9]+) ([0-9]+) ([0-9]+) ([0-9]+)(?: ([0-9]+) ([0-9]+))?(?: ([0-9]+) ([0-9]+))?") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($markLines.Count -gt 0) {
        $points = 0; $over = 0; $emits = 0; $rows = 0; $sweeps = 0; $sweptUs = 0.0; $shots = 0; $gunHeld = 0
        foreach ($m in $markLines) { $points += [int]$m.Groups[2].Value; $over += [int]$m.Groups[3].Value; $emits += [int]$m.Groups[4].Value; $rows += [int]$m.Groups[5].Value; if ($m.Groups[6].Success) { $sweeps += [int]$m.Groups[6].Value; $sweptUs += [double]$m.Groups[7].Value }; if ($m.Groups[8].Success) { $shots += [int]$m.Groups[8].Value; $gunHeld += [int]$m.Groups[9].Value } }
        $report.Add(("    marks: {0} skid mark points ({1} written over), {2} water trail emits leaving {3} rows, {4} machine-gun sweeps covering {5:N2} s of tracer flight from {6} tracers, over {7} s" -f $points, $over, $emits, $rows, $sweeps, ($sweptUs / 1000000.0), $shots, $markLines.Count))
        # with -MachineGun: the held fire must have launched tracers and their sweeps covered their flight (the flight
        # time swept per tracer should be the same at every tick rate: compare the modes' figures)
        if ($MachineGun -and $racing) {
            $perShot = $(if ($shots -gt 0) { $sweptUs / 1000.0 / $shots } else { 0 })
            Result $mode "machine-gun tracer sweeps" ($gunHeld -gt 0 -and $shots -gt 0 -and $sweeps -gt 0) ("fire held {0} 60 Hz ticks, {1} tracers, {2} sweeps, {3:F1} ms of flight swept per tracer" -f $gunHeld, $shots, $sweeps, $perShot)
        }
    }
    # entity colour fades at the frame's time and particle references blended ("# fades <time> <sends> <references>",
    # once a second): shown (a race need not have them)
    $fadeLines = @([regex]::Matches($text, "(?m)^# fades ([0-9.]+) ([0-9]+)(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?(?: ([0-9]+))?") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($fadeLines.Count -gt 0) {
        $sends = 0; $busy = 0; $refs = 0; $vis = 0; $racerFrames = 0; $skidTips = 0; $fillFrames = 0; $lightFrames = 0; $splashFrames = 0; $vehicleFrames = 0; $mapFrames = 0; $camSpans = 0
        foreach ($m in $fadeLines) { $n = [int]$m.Groups[2].Value; $sends += $n; if ($n -gt 0) { $busy++ }; if ($m.Groups[3].Success) { $refs += [int]$m.Groups[3].Value }; if ($m.Groups[4].Success) { $vis += [int]$m.Groups[4].Value }; if ($m.Groups[5].Success) { $racerFrames += [int]$m.Groups[5].Value }; if ($m.Groups[6].Success) { $skidTips += [int]$m.Groups[6].Value }; if ($m.Groups[7].Success) { $fillFrames += [int]$m.Groups[7].Value }; if ($m.Groups[8].Success) { $lightFrames += [int]$m.Groups[8].Value }; if ($m.Groups[9].Success) { $splashFrames += [int]$m.Groups[9].Value }; if ($m.Groups[10].Success) { $vehicleFrames += [int]$m.Groups[10].Value }; if ($m.Groups[11].Success) { $mapFrames += [int]$m.Groups[11].Value }; if ($m.Groups[12].Success) { $camSpans += [int]$m.Groups[12].Value } }
        $report.Add(("    colour fades at frame time: {0} blended sends, in {1} of {2} s; particle references blended: {3}; visibility fades blended: {4}; track racer positions at frame time: {5} frames; skid mark tips: {6}; water fill at frame time: {7} quads; light-set blends at frame time: {8}; screen splashes and portals at frame time: {9}; vehicle lights and tank tracks at frame time: {10}; mini maps at frame time: {11}; cameras over a 60 Hz tick: {12}" -f $sends, $busy, $fadeLines.Count, $refs, $vis, $racerFrames, $skidTips, $fillFrames, $lightFrames, $splashFrames, $vehicleFrames, $mapFrames, $camSpans))
    }
    # the eye's adaptation where the track blends two light sets' tone mappers ("# adapt <time> <blends> <seconds> <lowest>
    # <highest>", once a second): a second of it a second for each blend a frame, at any frame rate (a frame time left
    # from loading made it another speed each start). Judged for one car's view of a race that is not paused
    $adaptLines = @([regex]::Matches($text, "(?m)^# adapt ([0-9.]+) ([0-9]+) ([0-9.]+) ([0-9.]+) ([0-9.]+)") | Where-Object { [double]$_.Groups[1].Value -ge $from + $WarmUp })
    if ($adaptLines.Count -gt 5 -and @($adaptLines | Where-Object { [int]$_.Groups[2].Value -eq 0 }).Count -eq 0) {
        $adaptSeconds = 0.0
        foreach ($m in ($adaptLines | Select-Object -Skip 1)) { $adaptSeconds += [double]$m.Groups[3].Value }
        $adaptRate = $adaptSeconds / ([double]$adaptLines[$adaptLines.Count - 1].Groups[1].Value - [double]$adaptLines[0].Groups[1].Value)
        $adaptViews = [math]::Max(1, [math]::Round($adaptRate))
        $adaptDetail = "{0:N3} s of adaptation a second, {1} blend(s) a frame" -f $adaptRate, $adaptViews
        if ($racing -and $Players -eq 1 -and -not $PauseTest) {
            Result $mode "light-set adaptation" ([math]::Abs($adaptRate / $adaptViews - 1.0) -le 0.05) $adaptDetail
        } else {
            $report.Add("    light-set adaptation: $adaptDetail")
        }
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
        # (listed as the game reads them: split on commas, semicolons and spaces, at most 8)
        $wanted = [math]::Min(8, @($modeCapture.Split(",; ".ToCharArray(), [StringSplitOptions]::RemoveEmptyEntries)).Count)
        Result $mode "captures" ($bursts.Count -eq $wanted) ("{0} of {1} bursts ({2})" -f $bursts.Count, $wanted, $(if ($spotNote -ne "") { $spotNote } else { "no spot checks" }))
        # the middle frame of each burst on the spot check sheet (looked at after each run: counters miss a missing
        # feature, such as water not drawn)
        foreach ($burst in $bursts) {
            $frames = @(Get-ChildItem (Join-Path $burst.FullName "frame_*.bmp") -ErrorAction SilentlyContinue | Sort-Object Name)
            if ($frames.Count -gt 0) { $spotFrames.Add(@{ Label = "$mode $($burst.Name)"; Path = $frames[$spotRandom.Next($frames.Count)].FullName }) }
        }
        foreach ($burst in $bursts) {
            try {
                $a = & (Join-Path $PSScriptRoot "analyse_frames.ps1") -Folder $burst.FullName
                # no frame shows an earlier time; the time shown keeps to real time (under 1 ms off), no
                # repeated frame, no tick drawn unlike the ticks either side (odd), under 2 % of the screen moving on
                # ticks only, under 0.1 % flickering with the frame type.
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
                        if ($rows[$r] -match "\bFROZEN\b" -and -not ($r -gt 0 -and $rows[$r - 1] -match "\bJUMP\b")) { $frozen++ }
                    }
                }
                $ok = $a.Frames -ge $CaptureFrames -and $a.Backwards -eq 0 -and
                    $a.MaxLagMs -lt 1.0 -and $frozen -eq 0 -and $a.Odd -eq 0 -and
                    (-not $judged -or ($a.StutterArea -lt 0.02 -and $a.FlickerArea -le 0.001))
                $detail = $a.Summary
                if (-not $judged) { $detail += " (too few render-only frames to judge stutter and flicker)" }
                if (-not $ok) {
                    # kept for a look at the frames (a later run writes over the capture)
                    $kept = Join-Path $PSScriptRoot ("..\build\tests\kept\{0}_{1}_race{2}_{3}" -f (Get-Date -Format "yyyyMMdd-HHmmss"), $mode, ($Race -replace ',', '-'), $burst.Name)
                    New-Item -ItemType Directory -Force (Split-Path $kept) | Out-Null
                    Copy-Item -Recurse $burst.FullName $kept
                    $detail += " (kept: build\tests\kept\" + (Split-Path -Leaf $kept) + ")"
                }
                Result $mode ("frames " + $burst.Name) $ok $detail
            } catch {
                Result $mode ("frames " + $burst.Name) $false "$_"
            }
        }

    }
    $report.Add("")
}

# the spot check sheet: a random frame of each burst, two a row at 640 wide, each labelled with its mode and burst
if ($spotFrames.Count -gt 0) {
    $cellW = 640; $cellH = 360; $columns = [math]::Min(2, $spotFrames.Count); $rows = [math]::Ceiling($spotFrames.Count / $columns)
    $sheet = New-Object System.Drawing.Bitmap ($cellW * $columns), ($cellH * $rows)
    $graphics = [System.Drawing.Graphics]::FromImage($sheet)
    $graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBilinear
    $font = New-Object System.Drawing.Font "Arial", 14, ([System.Drawing.FontStyle]::Bold)
    for ($i = 0; $i -lt $spotFrames.Count; $i++) {
        $x = ($i % $columns) * $cellW; $y = [math]::Floor($i / $columns) * $cellH
        $image = [System.Drawing.Image]::FromFile($spotFrames[$i].Path)
        $graphics.DrawImage($image, $x, $y, $cellW, $cellH)
        $image.Dispose()
        $size = $graphics.MeasureString($spotFrames[$i].Label, $font)
        $graphics.FillRectangle([System.Drawing.Brushes]::Black, $x, $y, [int]$size.Width + 8, 24)
        $graphics.DrawString($spotFrames[$i].Label, $font, [System.Drawing.Brushes]::Yellow, $x + 4, $y + 2)
    }
    $spotPath = Join-Path $outRoot "spotcheck.png"
    $sheet.Save($spotPath, [System.Drawing.Imaging.ImageFormat]::Png)
    $graphics.Dispose(); $sheet.Dispose(); $font.Dispose()
    $report.Add("spot check sheet: build\tests\game\spotcheck.png (look at it)")
}

$summary = $(if ($allPass) { "ALL PASSED" } else { "FAILURES" })
$report.Add($summary)
$report | Set-Content -Encoding utf8 (Join-Path $outRoot "report.txt")
$report | ForEach-Object { Write-Host $_ }
Write-Host "logs and screenshots: $outRoot"
if ($allPass) { exit 0 } else { exit 1 }
