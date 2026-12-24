# The scheduler sweep: the game loop (SeApp::RunTickGroupFrame) under artificial loads. A race of Samba Studios
# (race 0,1, the field seeded) steps through every combination of the loads given, in ms: -Render spins the render
# thread at each frame's end, -Build the main thread in each frame's build, -Update in each 60 Hz update and -Tick in
# each tick (SART_LOAD, SeApp.cpp). Each holds -Hold seconds, the first -Settle not measured; at most -PerRun
# points a race (races are cut short by their end otherwise).
#   .\tests\scheduler_sweep.ps1 [-Render "0,2,4,6,8,9,10,11,12,14"] [-Build "0,2"] [-Update "0,2"] [-Tick "0"]
#                               [-Players 0] [-Vulkan] [-Label sweep]
# Each point's frame rate is judged against the most its measured costs allow (bound: a frame a render time, or the
# main thread's time left by its ticks over a frame's build): below -MinEfficiency of that fails, as when the loop
# locks to one frame a 60 Hz update with time to spare. More than -MaxLate of the ticks over 1 ms late fails too,
# unless a build and a tick together take longer than a tick period (-Rate, the tick rate): one thread then cannot
# fit a build between two ticks, some tick waits for it, and the point is marked "limit" (late ticks cost input
# latency there, not smoothness: every tick due runs before a build, and the frame is blended to its build's time).
# The late ticks are put down to what ran just before them: a build, a frame end (the work after a hand-over that
# waits for the render thread to finish the frame before), or ticks. stallMs: the render thread's wait a frame for the
# particles' frame end (left out of the render-time bound).
# -Players 2 to 4 races that many idle human cars, split screen (the harness's -Hud -Players). Every run is at
# <modellevel> 2 (SART_MODELLEVEL). Results: build\tests\sweep\<label>.txt; the exit code is 1 when a point fails.
param(
    [string]$Render = "0,2,4,6,8,9,10,11,12,14",
    [string]$Build = "0,2",
    [string]$Update = "0,2",
    [string]$Tick = "0",
    [double]$Hold = 3.0,
    [double]$Settle = 1.0,
    [int]$PerRun = 30,
    [int]$Players = 0,
    [string]$Window = "1366x768",
    [int]$Seed = 12345,
    [double]$MinEfficiency = 0.85,
    [double]$MaxLate = 0.10,
    [int]$Rate = 240,
    [string]$Label = "sweep",
    [string]$Exe = "",
    [switch]$Vulkan
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$out = Join-Path $root "build\tests\sweep"
New-Item -ItemType Directory -Force $out | Out-Null
$mode = $(if ($Vulkan) { "vulkan" } else { "uncapped" })
$numbers = { param($text) $text.Split(",") | Where-Object { $_.Trim() -ne "" } | ForEach-Object { [double]$_ } }
$points = @()
foreach ($r in & $numbers $Render) { foreach ($b in & $numbers $Build) { foreach ($u in & $numbers $Update) { foreach ($t in & $numbers $Tick) {
    $points += , @($r, $b, $u, $t)
} } } }
$culture = [Globalization.CultureInfo]::InvariantCulture
$results = @()
$problems = @()
for ($first = 0; $first -lt $points.Count; $first += $PerRun) {
    $batch = $points[$first..([math]::Min($first + $PerRun, $points.Count) - 1)]
    $run = [int]($first / $PerRun) + 1
    $log = Join-Path $out "${Label}_run$run.txt"
    Remove-Item $log -ErrorAction SilentlyContinue
    $env:SART_LOAD = ($batch | ForEach-Object { ($_ | ForEach-Object { $_.ToString($culture) }) -join "," }) -join ";"
    $env:SART_LOAD_HOLD = $Hold.ToString($culture)
    $env:SART_LOAD_SETTLE = $Settle.ToString($culture)
    $env:SART_LOAD_LOG = $log
    $env:SART_SEED = "$Seed"
    $env:SART_MODELLEVEL = "2"
    try {
        $harness = @{ Modes = $mode; Seconds = [int]($batch.Count * $Hold + 15); Race = "0,1"; Window = $Window; SpotChecks = 0; NoDlc = $true }
        if ($Players -gt 0) { $harness.Hud = $true; $harness.Players = $Players }
        if ($Exe -ne "") { $harness.Exe = $Exe }
        & (Join-Path $PSScriptRoot "run_game_tests.ps1") @harness *> (Join-Path $out "${Label}_run$run.log")
    } finally {
        Remove-Item Env:SART_LOAD, Env:SART_LOAD_HOLD, Env:SART_LOAD_SETTLE, Env:SART_LOAD_LOG, Env:SART_SEED, Env:SART_MODELLEVEL -ErrorAction SilentlyContinue
    }
    $lines = $(if (Test-Path $log) { Get-Content $log | Where-Object { $_ -notmatch '^#' } } else { @() })
    if ($lines.Count -lt $batch.Count) {
        $crash = Select-String -Path (Join-Path $out "${Label}_run$run.log") -Pattern '^# crash|^#   0x[0-9A-F]+ \S' | Select-Object -First 2 | ForEach-Object { $_.Line.Trim() }
        $problems += "run $run`: $($lines.Count) of $($batch.Count) points measured$(if ($crash) { ': ' + ($crash -join ' ') })"
    }
    foreach ($line in $lines) {
        $f = $line.Split(" ")
        $value = @{}
        for ($i = 4; $i + 1 -lt $f.Count; $i += 2) { $value[$f[$i]] = [double]::Parse($f[$i + 1], $culture) }
        $point = [pscustomobject]@{
            render = [double]::Parse($f[0], $culture); build = [double]::Parse($f[1], $culture)
            update = [double]::Parse($f[2], $culture); tick = [double]::Parse($f[3], $culture)
            fps = $value.fps; bound = $value.bound; renderMs = $value.render; idle = $value.idle; buildMs = $value.build
            ticksMs = $value.ticks; late = $value.late; lateAvg = $value.lateavg; lateMax = $value.latemax; stall = $value.stall
            causes = "{0}/{1}/{2}" -f $value.bybuild, $value.byframeend, $value.byticks
            efficiency = $(if ($value.bound -gt 0) { $value.fps / $value.bound } else { 0 })
            verdict = "ok"
        }
        $why = @()
        if ($point.efficiency -lt $MinEfficiency) { $why += "fps {0:P0} of bound" -f $point.efficiency }
        $limit = $point.buildMs + $point.ticksMs / $Rate -gt 1000.0 / $Rate
        if ($point.late -gt $MaxLate -and -not $limit) { $why += "{0:P1} ticks late" -f $point.late }
        if ($why.Count -gt 0) { $point.verdict = "FAIL " + ($why -join ", ") }
        elseif ($point.late -gt $MaxLate) { $point.verdict = "limit: {0:P1} ticks late, build + tick {1:N2} ms > {2:N2}" -f $point.late, ($point.buildMs + $point.ticksMs / $Rate), (1000.0 / $Rate) }
        $results += $point
    }
}
$header = "scheduler sweep '$Label': $mode, $(if ($Players -gt 0) { "$Players players" } else { 'all AI' }), $Window, $($points.Count) points, $Hold s each, $(Get-Date -Format s)"
$table = $results | Format-Table render, build, update, tick,
    @{ n = "fps"; e = { "{0:N1}" -f $_.fps } }, @{ n = "bound"; e = { "{0:N1}" -f $_.bound } }, @{ n = "eff"; e = { "{0:P0}" -f $_.efficiency } },
    @{ n = "renderMs"; e = { "{0:N2}" -f $_.renderMs } }, @{ n = "idleMs"; e = { "{0:N2}" -f $_.idle } }, @{ n = "buildMs"; e = { "{0:N2}" -f $_.buildMs } },
    @{ n = "ticksMs/s"; e = { "{0:N0}" -f $_.ticksMs } }, @{ n = "late"; e = { "{0:P1}" -f $_.late } }, @{ n = "lateMax"; e = { "{0:N1}" -f $_.lateMax } },
    @{ n = "stallMs"; e = { "{0:N2}" -f $_.stall } }, @{ n = "late by build/frameend/ticks"; e = { $_.causes } },
    verdict -AutoSize | Out-String -Width 220
$failed = @($results | Where-Object { $_.verdict -like "FAIL*" }).Count + $problems.Count
$limited = @($results | Where-Object { $_.verdict -like "limit*" }).Count
$summary = "$($results.Count) points measured, $failed failed, $limited at the single thread's limit"
($header, $table.TrimEnd(), $problems, $summary) | ForEach-Object { $_ } | Set-Content -Encoding utf8 (Join-Path $out "$Label.txt")
$header; $table.TrimEnd(); $problems; $summary
if ($failed -gt 0) { exit 1 }
exit 0
